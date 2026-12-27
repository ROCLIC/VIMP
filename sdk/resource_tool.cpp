// ROCLIC
#include "adapters/mock/mock_game_adapter.hpp"
#include "engine/core/config.hpp"
#include "engine/protocol/protocol.hpp"
#include "engine/resources/resource_manager.hpp"
#include "engine/natives/registry.hpp"
#include "sdk/debugger.hpp"
#include "sdk/nui_host.hpp"
#include "sdk/packages.hpp"
#include "sdk/manifest_audit.hpp"
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vimp/version.hpp>

namespace {
constexpr std::string_view sample = R"lua(-- ROCLIC
local object
local x = 0

function on_start()
    object = world.spawn_object(0, 0, 1)
end

-- ROCLIC
function on_tick(dt)
    if object then
        x = (x + dt) % 5
        world.set_position(object, x, 0, 1)
    end
end
-- ROCLIC
)lua";

void write_file(const std::filesystem::path &path, std::string_view data) {
    std::ofstream output(path, std::ios::binary);
    output.exceptions(std::ios::badbit | std::ios::failbit);
    output.write(data.data(), static_cast<std::streamsize>(data.size()));
    output.close();
}

constexpr std::string_view clientSample = R"lua(-- ROCLIC
local frames = 0
function on_start()
    if world ~= nil then error("Unexpected world access") end
end
-- ROCLIC
function on_tick(dt)
    frames = frames + 1
    if frames == 1 then console.info("Client ready") end
end
-- ROCLIC
)lua";

void scaffold(const std::filesystem::path &root, const std::string &name, std::string_view kind) {
    if (kind != "world" && kind != "client" && kind != "paired")
        throw std::invalid_argument("Expected world, client or paired");
    if (!vimp::valid_resource_name(name))
        throw std::invalid_argument("Resource name must start with a lowercase letter and use "
                                    "1..32 lowercase letters, digits, hyphens or underscores");
    std::filesystem::create_directories(root);
    const auto folder = root / name;
    if (!std::filesystem::create_directory(folder))
        throw std::runtime_error("Resource already exists");

    try {
        nlohmann::json manifest{{"name", name}, {"dependencies", nlohmann::json::array()}};
        if (kind != "client") {
            write_file(folder / "main.lua", sample);
            manifest["script"] = "main.lua";
        }
        if (kind != "world") {
            write_file(folder / "client.lua", clientSample);
            manifest["clientScript"] = "client.lua";
        }
        write_file(folder / "resource.json", manifest.dump(2) + "\n");
    } catch (...) {
        std::error_code error;
        std::filesystem::remove(folder / "main.lua", error);
        std::filesystem::remove(folder / "client.lua", error);
        std::filesystem::remove(folder / "resource.json", error);
        std::filesystem::remove(folder, error);
        throw;
    }
    std::cout << "Created " << folder.string() << '\n';
}

// ROCLIC
int check(vimp::ResourceManager &resources, const std::filesystem::path &root,
          const std::string &entry = {}) {
    if (entry.empty())
        resources.start(root);
    else
        resources.start(root, std::span<const std::string>(&entry, 1));
    for (int tick = 0; tick < 10; ++tick) {
        const auto failures = resources.tick(1.0 / 30.0);
        if (!failures.empty()) {
            for (const auto &failure : failures)
                std::cerr << "[RESOURCE] " << failure.name << ": " << failure.reason << '\n';
            return 1;
        }
    }
    for (const auto &entry : resources.resource_metrics())
        std::cout << "[RESOURCE] Passed " << entry.name
                  << (entry.version.empty() ? "" : "@" + entry.version) << '\n';
    return 0;
}

int inspect_interface(const std::filesystem::path &directory) {
    const auto bundle = vimp::read_resource_interface(directory);
    nlohmann::json result{{"page", bundle.page}, {"files", nlohmann::json::object()}};
    constexpr std::string_view hex = "0123456789abcdef";
    for (const auto &[name, bytes] : bundle.files) {
        std::string encoded;
        encoded.reserve(bytes.size() * 2);
        for (const auto byte : bytes) {
            const auto value = static_cast<unsigned char>(byte);
            encoded.push_back(hex[value >> 4]);
            encoded.push_back(hex[value & 15]);
        }
        result["files"][name] = std::move(encoded);
    }
    std::cout << result.dump() << '\n';
    return 0;
}

int native_docs() {
    const auto registry = vimp::natives::catalog();
    auto docs = nlohmann::json::array();
    for (const auto &[id, entry] : registry.entries()) {
        auto args = nlohmann::json::array();
        for (auto type : entry.arguments)
            args.push_back(type_name(type));
        docs.push_back({{"id", id}, {"name", entry.name}, {"arguments", args},
                        {"returns", type_name(entry.result)},
                        {"major", entry.version.major}, {"minor", entry.version.minor},
                        {"change", entry.change},
                        {"origin", entry.origin == vimp::natives::Origin::Core ? "core" : "adapter"},
                        {"context", entry.side == vimp::natives::Side::Server ? "server" :
                                    entry.side == vimp::natives::Side::Client ? "client" : "both"},
                        {"permission", entry.permission == vimp::natives::Permission::World
                            ? "world" : "public"}});
    }
    std::cout << docs.dump(2) << '\n';
    return 0;
}

int native_json(std::string_view raw) {
    if (raw.size() > 2048)
        throw std::invalid_argument("Native input is too large");
    const auto request = nlohmann::json::parse(raw, [](int depth, auto, auto &) {
        if (depth > 1)
            throw std::invalid_argument("Native input must be flat");
        return true;
    });
    if (!request.is_array() || request.size() < 3 || request.size() > 11)
        throw std::invalid_argument("Expected [id,major,minor,...]");
    for (std::size_t i = 0; i < 3; ++i)
        if (!request[i].is_number_unsigned() ||
            request[i].get<std::uint64_t>() > (i == 0 ? 4294967295ULL : 65535ULL))
            throw std::invalid_argument("Invalid native header");
    std::vector<vimp::natives::Value> args;
    for (std::size_t i = 3; i < request.size(); ++i) {
        const auto &item = request[i];
        if (item.is_number())
            args.emplace_back(item.get<double>());
        else if (item.is_boolean())
            args.emplace_back(item.get<bool>());
        else if (item.is_string())
            args.emplace_back(item.get<std::string>());
        else
            throw std::invalid_argument("Unsupported native argument");
    }
    const auto result = vimp::natives::catalog().call(request[0].get<vimp::natives::Id>(), args,
        {false, vimp::natives::Side::Client},
        {request[1].get<std::uint16_t>(), request[2].get<std::uint16_t>()});
    nlohmann::json response;
    if (const auto *failure = std::get_if<vimp::natives::Failure>(&result))
        response["error"] = failure->reason;
    else
        std::visit([&](const auto &value) { response["value"] = value; },
                   std::get<vimp::natives::Value>(result));
    std::cout << response.dump() << '\n';
    return response.contains("error") ? 1 : 0;
}

int check_server(const std::filesystem::path &root, std::size_t capacity) {
    vimp::MockGameAdapter world(true, capacity);
    world.initialize();
    vimp::ResourceManager resources(world);
    return check(resources, root);
}

int profile(const std::filesystem::path &root, std::size_t ticks, bool server,
            const vimp::ResourceBudgets &budgets) {
    std::optional<vimp::MockGameAdapter> world;
    if (server) {
        world.emplace(true, vimp::protocol::max_snapshot_entities);
        world->initialize();
    }
    vimp::ResourceManager resources(world ? &*world : nullptr);
    for (const auto &[name, budget] : budgets)
        resources.set_budget(name, budget);
    resources.enable_tick_profiling();
    resources.start(root);
    auto failures = nlohmann::json::array();
    for (std::size_t tick = 0; tick < ticks; ++tick)
        for (const auto &failure : resources.tick(1.0 / 30.0))
            failures.push_back({{"name", failure.name}, {"reason", failure.reason}});

    auto samples = nlohmann::json::array();
    for (const auto &sample : resources.resource_metrics()) {
        const auto it = budgets.find(sample.name);
        const auto budget = it == budgets.end() ? vimp::ResourceBudget{} : it->second;
        samples.push_back({{"name", sample.name},
                           {"budget", {{"heapKiB", budget.heapKiB},
                                       {"instructionBlocks", budget.instructionBlocks},
                                       {"cpuUnitsPerTick", budget.cpuUnitsPerTick}}},
                           {"active", sample.active},
                           {"version", sample.version},
                           {"dependencies", sample.dependencies},
                           {"failure", sample.failure},
                           {"ticks", sample.ticks.count},
                           {"cpu_samples", sample.ticks.threadSamples},
#ifdef _WIN32
                           {"thread_cpu_cycles", sample.ticks.threadCost},
#else
                           {"thread_cpu_ns", sample.ticks.threadCost},
#endif
                           {"tick_wall_ns", sample.ticks.wallNanoseconds},
                           {"max_tick_wall_ns", sample.ticks.maxWallNanoseconds},
                           {"lua_heap_bytes", sample.heap.bytes},
                           {"lua_peak_heap_bytes", sample.heap.peakBytes}});
    }
    const auto status = failures.empty() ? 0 : 1;
    const nlohmann::json report{{"ticks", ticks}, {"resources", std::move(samples)},
                                {"failures", std::move(failures)}};
    std::cout << report.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace) << '\n';
    return status;
}

std::size_t read_count(std::string_view text, std::size_t max, std::string_view label) {
    std::size_t value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size() || value == 0 || value > max)
        throw std::invalid_argument("Expected " + std::string(label) + " from 1 to " +
                                    std::to_string(max));
    return value;
}
} // namespace

int main(int argc, char **argv) {
    try {
        const std::string_view operation = argc > 1 ? argv[1] : "--help";
        if (argc <= 2 && operation == "--help") {
            std::cout << "vimp-resource init <root> <name> [world|client|paired]\n"
                         "vimp-resource quickstart <root> <name> [world|client|paired]\n"
                         "vimp-resource pack <package> <trusted-key> <signature> <new-archive>\n"
                         "vimp-resource install <previous-root|-> <package> <new-root> <trusted-key> <signature>\n"
                         "vimp-resource update <previous-root> <package> <new-root> <trusted-key> <signature>\n"
                         "vimp-resource uninstall <previous-root> <name> <new-root> <trusted-key>\n"
                         "vimp-resource guard-validate <package> server|client\n"
                         "vimp-resource guard-lint <package>\n"
                         "vimp-resource sign <package> <private-seed> <new-public-key> <new-signature>\n"
                         "vimp-resource natives\n"
                         "vimp-resource native-json <array>\n"
                         "vimp-resource nui-host <resource-directory>\n"
                         "vimp-resource audit <manifest.lua>\n"
                         "vimp-resource inspect-ui <resource-directory>\n"
                         "vimp-resource migrate <manifest.lua> <destination-root>\n"
                         "vimp-resource check <root> [--world-capacity 1.."
                      << vimp::max_simulated_entities
                      << "]\n"
                         "vimp-resource debug[-client] <root> <name> <line>\n"
                         "vimp-resource check <root> --entry <name>\n"
                         "vimp-resource check-client <root> [--entry <name>]\n"
                         "vimp-resource profile <root> [--ticks 1..300] [--budgets server.json]\n"
                         "vimp-resource profile-client <root> [--ticks 1..300] [--budgets server.json]\n"
                         "vimp-resource --version\n"
                         "Exit codes: 0 success, 1 invalid input or execution failure, "
                         "2 manual migration required\n";
            return 0;
        }
        if (argc == 3 && operation == "native-json")
            return native_json(argv[2]);
        if (argc == 2 && operation == "natives")
            return native_docs();
        if (argc == 2 && operation == "--version") {
            std::cout << "VIMP " << vimp::version << '\n';
            return 0;
        }
        if ((argc == 4 || argc == 5) && operation == "quickstart") {
            const std::string_view kind = argc == 5 ? argv[4] : "world";
            scaffold(argv[2], argv[3], kind);
            if (kind != "client") {
                vimp::MockGameAdapter world(true, vimp::protocol::max_snapshot_entities);
                world.initialize();
                vimp::ResourceManager resources(world);
                if (check(resources, argv[2], argv[3]))
                    return 1;
            }
            if (kind != "world") {
                vimp::ResourceManager resources(nullptr);
                return check(resources, argv[2], argv[3]);
            }
            return 0;
        }
        if ((argc == 4 || argc == 5) && operation == "init") {
            scaffold(argv[2], argv[3], argc == 5 ? argv[4] : "world");
            return 0;
        }
        if (operation == "guard-validate" && argc == 4) {
            const std::string_view side = argv[3];
            if (side != "server" && side != "client")
                throw std::invalid_argument("Expected server or client");
            vimp::validate_protected_resource(argv[2], side == "server");
            return 0;
        }
        if (operation == "guard-lint" && argc == 3) {
            (void)vimp::read_resource_package(argv[2]);
            return 0;
        }
        if (operation == "pack" && argc == 6) {
            const auto trusted = vimp::sdk::read_fixed<32>(argv[3]);
            auto package = vimp::sdk::verified_package(argv[2], argv[4], trusted);
            auto signature = package.contents.extract("vimp.sig");
            vimp::sdk::write_fixed(argv[5], signature.mapped() + vimp::sdk::signed_bytes(package));
            return 0;
        }
        if (operation == "sign" && argc == 6) {
            vimp::sdk::sign_package(argv[2], argv[3], argv[4], argv[5]);
            return 0;
        }
        if ((operation == "install" || operation == "update") && argc == 7) {
            vimp::sdk::deploy(operation, argv[2], argv[3], argv[4], argv[5], argv[6]);
            return 0;
        }
        if (operation == "uninstall" && argc == 6) {
            vimp::sdk::deploy(operation, argv[2], argv[3], argv[4], argv[5]);
            return 0;
        }
        if (operation == "nui-host" && argc == 3)
            return vimp::sdk::nui_host(argv[2]);
        if (operation == "inspect-ui" && argc == 3)
            return inspect_interface(argv[2]);
        if (operation == "migrate" && argc == 4)
            return vimp::sdk::migrate_manifest(argv[2], argv[3], std::cout);
        if (operation == "audit" && argc == 3)
            return vimp::sdk::audit_manifest(argv[2], std::cout);
        if ((operation == "check" || operation == "check-client") && argc == 5 &&
            std::string_view(argv[3]) == "--entry") {
            if (!vimp::valid_resource_name(argv[4]))
                throw std::invalid_argument("Expected entry resource");
            vimp::MockGameAdapter world(true, vimp::protocol::max_snapshot_entities);
            world.initialize();
            vimp::ResourceManager resources(operation == "check" ? &world : nullptr);
            return check(resources, argv[2], argv[4]);
        }
        if (operation == "check-client" && argc == 3) {
            vimp::ResourceManager resources(nullptr);
            return check(resources, argv[2]);
        }
        if (operation == "check" && argc == 3)
            return check_server(argv[2], vimp::protocol::max_snapshot_entities);
        if (operation == "check" && argc == 5 && std::string_view(argv[3]) == "--world-capacity")
            return check_server(argv[2], read_count(argv[4], vimp::max_simulated_entities,
                                                   "a world capacity"));
        if ((operation == "debug" || operation == "debug-client") && argc == 5) {
            if (!vimp::valid_resource_name(argv[3]))
                throw std::invalid_argument("Expected resource name");
            vimp::sdk::Debugger debugger(static_cast<int>(read_count(argv[4], 65536, "a line")));
            vimp::MockGameAdapter world(true, vimp::protocol::max_snapshot_entities);
            world.initialize();
            vimp::ResourceManager resources(operation == "debug" ? &world : nullptr);
            resources.set_line_probe(argv[3], [&](auto *vm, auto *location) { debugger.visit(vm, location); });
            const int result = check(resources, argv[2], argv[3]);
            if (!result && !debugger.hit())
                throw std::invalid_argument("Breakpoint not reached");
            return result;
        }
        if ((operation == "profile" || operation == "profile-client") && argc >= 3) {
            std::optional<std::size_t> ticks;
            std::optional<std::filesystem::path> config;
            for (int i = 3; i < argc; i += 2) {
                const std::string_view option = argv[i];
                if (i + 1 >= argc)
                    throw std::invalid_argument("Missing profile option value");
                if (option == "--ticks" && !ticks)
                    ticks = read_count(argv[i + 1], 300, "a tick count");
                else if (option == "--budgets" && !config)
                    config = argv[i + 1];
                else
                    throw std::invalid_argument("Unknown or duplicate profile option");
            }
            vimp::ResourceBudgets budgets;
            if (config) {
                try {
                    budgets = vimp::ServerConfig::load(*config).resourceBudgets;
                } catch (const std::exception &) {
                    // Parser diagnostics can include fragments of private settings.
                    throw std::invalid_argument("Cannot load valid server configuration for --budgets");
                }
                if (budgets.empty())
                    throw std::invalid_argument("Expected nonempty resourceBudgets for --budgets");
            }
            return profile(argv[2], ticks.value_or(10), operation == "profile", budgets);
        }
        throw std::invalid_argument("Run vimp-resource --help");
    } catch (const std::exception &error) {
        std::cerr << "[FATAL] " << error.what() << '\n';
        return 1;
    }
}
// ROCLIC
