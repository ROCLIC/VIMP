// ROCLIC
#include "engine/resources/resource_manager.hpp"
#include "engine/resources/script_guard.hpp"
#include "engine/core/resource_event.hpp"
#include "engine/core/resource_version.hpp"
#include <algorithm>
#include <vimp/version.hpp>
#include <chrono>
#include <fstream>
#include <map>
#include <nlohmann/json.hpp>
#include <set>
#include <stdexcept>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__linux__)
#include <time.h>
#endif

namespace {
std::optional<std::uint64_t> thread_cost() noexcept {
#if defined(_WIN32)
    ULONG64 cycles{};
    if (QueryThreadCycleTime(GetCurrentThread(), &cycles))
        return cycles;
#elif defined(__linux__)
    timespec value{};
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &value) == 0)
        return static_cast<std::uint64_t>(value.tv_sec) * 1000000000ULL +
               static_cast<std::uint64_t>(value.tv_nsec);
#endif
    return std::nullopt;
}
} // namespace

namespace vimp {
struct ResourceManifest {
    mutable std::optional<GuardLease> guard;
    std::filesystem::path directory;
    std::string source;
    std::string sharedSource;
    std::optional<std::set<std::string, std::less<>>> uiTopics;
    ScriptPermissions permissions;
    ResourceFiles files;
    std::string uiPage;
    std::string version;
    std::map<std::string, std::string> constraints;
    std::vector<std::string> dependencies;
};

namespace {
constexpr std::size_t max_manifest_size = 4096;
constexpr std::size_t max_resolved_resources = 24;
constexpr std::size_t max_directory_entries = 256;
using Manifest = ResourceManifest;

std::string read_manifest(const std::filesystem::path &file) {
    if (!std::filesystem::is_regular_file(file) || std::filesystem::is_symlink(file))
        throw std::invalid_argument("Expected a regular resource.json file");
    std::ifstream input(file, std::ios::binary);
    std::string text(max_manifest_size + 1, '\0');
    input.read(text.data(), static_cast<std::streamsize>(text.size()));
    if (input.bad() || input.gcount() <= 0 ||
        input.gcount() > static_cast<std::streamsize>(max_manifest_size))
        throw std::runtime_error("Cannot read resource manifest within the size limit");
    text.resize(static_cast<std::size_t>(input.gcount()));
    return text;
}

std::string read_entry(const std::filesystem::path &directory, const std::string &filename) {
    const auto source = directory / filename;
    if (std::filesystem::is_symlink(source) ||
        std::filesystem::canonical(source).parent_path() != directory)
        throw std::invalid_argument("Script must stay within its resource folder");
    return read_script_source(source);
}

Manifest load_manifest(const std::filesystem::path &directory, const std::string &folderName,
                       bool serverSide, bool enforceTarget = true) {
    auto package = open_protected(directory, folderName, serverSide);
    std::set<std::string> keys;
    const auto document = nlohmann::json::parse(
        package ? package->manifest : read_manifest(directory / "resource.json"),
        [&keys](int depth, nlohmann::json::parse_event_t kind, nlohmann::json &value) {
            if (kind == nlohmann::json::parse_event_t::key &&
                (depth != 1 || !keys.insert(value.get<std::string>()).second))
                throw std::invalid_argument("Nested or duplicate manifest key");
            return true;
        });
    if (!document.is_object())
        throw std::invalid_argument("Resource manifest must be an object");
    for (const auto &key : keys) {
        if (key != "name" && key != "script" && key != "clientScript" && key != "sharedScript" &&
            key != "dependencies" && key != "files" && key != "uiPage" && key != "version" &&
            key != "serverPermissions" && key != "clientPermissions" && key != "uiTopics" &&
            key != "requiresVimp")
            throw std::invalid_argument("Unknown resource manifest key: " + key);
    }
    if (document.at("name").get<std::string>() != folderName)
        throw std::invalid_argument("Resource name must match its folder");
    if (!keys.contains("script") && !keys.contains("clientScript"))
        throw std::invalid_argument("Expected script or clientScript");
    for (const auto key : {"script", "clientScript", "sharedScript"}) {
        if (const auto script = document.find(key);
            script != document.end() &&
            (!script->is_string() || !valid_script_file(script->get_ref<const std::string &>())))
            throw std::invalid_argument("Script must be a .lua filename within the resource");
    }
    Manifest result;
    result.directory = directory;
    for (const bool server : {false, true}) {
        const auto values = document.find(server ? "serverPermissions" : "clientPermissions");
        if (values == document.end())
            continue;
        if (!values->is_array() || values->size() > 5)
            throw std::invalid_argument("Invalid permissions list");
        std::set<std::string> allowed;
        for (const auto &item : *values) {
            const auto permission = item.get<std::string>();
            if (!allowed.insert(permission).second ||
                (permission != "network" && permission != "files" &&
                 (!server || (permission != "world" && permission != "storage" && permission != "accounts"))))
                throw std::invalid_argument("Invalid or duplicate permission: " + permission);
        }
        if (server == serverSide)
            result.permissions = {allowed.contains("world"), allowed.contains("storage"),
                                  allowed.contains("network"), allowed.contains("files"),
                                  allowed.contains("accounts")};
    }
    if (document.contains("requiresVimp")) {
        const auto target = ResourceVersion::parse(version.substr(0, version.find(' ')));
        const auto required = document.at("requiresVimp").get<std::string>();
        if (!target.satisfies(required) && enforceTarget)
            throw std::invalid_argument("Incompatible VIMP version: " + required);
    }
    if (document.contains("version")) {
        result.version = document.at("version").get<std::string>();
        ResourceVersion::parse(result.version);
    }
    const auto entry = [&](const std::string &name) {
        if (!package)
            return read_entry(directory, name);
        auto &source = package->files.at(name);
        if (source.empty() || source.size() > max_script_bytes)
            throw std::invalid_argument("Invalid ScriptGuard source length");
        return std::move(source);
    };
    if (package) {
        if (package->lease.version != result.version ||
            !document.contains(serverSide ? "script" : "clientScript"))
            throw std::invalid_argument("ScriptGuard manifest mismatch");
        result.guard = std::move(package->lease);
    }
    if (const auto script = document.find(serverSide ? "script" : "clientScript");
        script != document.end()) {
        result.source = entry(script->get_ref<const std::string &>());
        if (const auto shared = document.find("sharedScript"); shared != document.end())
            result.sharedSource = entry(shared->get_ref<const std::string &>());
    }
    if (const auto files = document.find("files"); files != document.end()) {
        if (!files->is_array() || files->size() > resource_file_count)
            throw std::invalid_argument("Invalid resource file list");
        auto remaining = resource_total_limit;
        for (const auto &item : *files) {
            const auto name = item.get<std::string>();
            if (!package) {
                load_asset(result.files, directory, name);
                continue;
            }
            auto &bytes = package->files.at(name);
            if (!valid_asset_name(name) || result.files.contains(name) ||
                bytes.size() > std::min(remaining, resource_file_limit))
                throw std::invalid_argument("Invalid ScriptGuard asset");
            remaining -= bytes.size();
            result.files.emplace(name, std::move(bytes));
        }
    }
    if (const auto page = document.find("uiPage"); page != document.end()) {
        result.uiPage = page->get<std::string>();
        if (!keys.contains("clientScript") || !result.uiPage.ends_with(".html") ||
            !result.files.contains(result.uiPage))
            throw std::invalid_argument("uiPage requires a declared HTML file and clientScript");
    }
    if (const auto topics = document.find("uiTopics"); topics != document.end()) {
        if (result.uiPage.empty() || !topics->is_array() || topics->size() > 8)
            throw std::invalid_argument("Expected up to eight interface topics with uiPage");
        result.uiTopics.emplace();
        for (const auto &item : *topics) {
            const auto topic = item.get<std::string>();
            if (!valid_resource_name(topic) || !result.uiTopics->insert(topic).second)
                throw std::invalid_argument("Invalid or duplicate interface topic");
        }
    }
    if (const auto dependencies = document.find("dependencies"); dependencies != document.end()) {
        if (!dependencies->is_array() || dependencies->size() >= max_resolved_resources)
            throw std::invalid_argument("Invalid resource dependency list");
        std::set<std::string> unique;
        for (const auto &item : *dependencies) {
            const auto spec = item.get<std::string>();
            const auto at = spec.find('@');
            const auto name = spec.substr(0, at);
            if (at != spec.npos)
                result.constraints.emplace(name, spec.substr(at + 1));
            if (!valid_resource_name(name) || !unique.insert(name).second)
                throw std::invalid_argument("Invalid or duplicate resource dependency");
            result.dependencies.push_back(name);
        }
    }
    return result;
}

void visit(const std::string &name, const std::filesystem::path &root,
           std::map<std::string, Manifest> &manifests, std::set<std::string> &visiting,
           std::vector<std::string> &ordered, bool serverSide) {
    if (visiting.contains(name))
        throw std::invalid_argument("Circular resource dependency: " + name);
    if (manifests.contains(name))
        return;
    if (manifests.size() >= max_resolved_resources)
        throw std::invalid_argument("Too many resources including dependencies");
    const auto directory = root / name;
    if (!std::filesystem::is_directory(directory) || std::filesystem::is_symlink(directory) ||
        std::filesystem::canonical(directory) != directory)
        throw std::invalid_argument("Missing or invalid resource directory: " + name);

    const auto &manifest = [&]() -> const Manifest & {
        try {
            return manifests.emplace(name, load_manifest(directory, name, serverSide)).first->second;
        } catch (const std::exception &error) {
            throw std::invalid_argument(name + "/resource.json: " + error.what());
        }
    }();
    visiting.insert(name);
    for (const auto &dependency : manifest.dependencies) {
        visit(dependency, root, manifests, visiting, ordered, serverSide);
        if (auto it = manifest.constraints.find(dependency); it != manifest.constraints.end()) {
            const auto &installed = manifests.at(dependency).version;
            if (installed.empty() || !ResourceVersion::parse(installed).satisfies(it->second))
                throw std::invalid_argument(name + " requires " + dependency + "@" + it->second +
                                            ", installed " + (installed.empty() ? "unversioned" : installed));
        }
    }
    visiting.erase(name);
    ordered.push_back(name);
}
} // namespace

// ROCLIC
void validate_protected_resource(const std::filesystem::path &directory, bool serverSide) {
    const auto path = std::filesystem::canonical(directory);
    const auto name = path.filename().string();
    if (!valid_resource_name(name))
        throw std::invalid_argument("Invalid resource name");
    const auto manifest = load_manifest(path, name, serverSide);
    if (!manifest.guard)
        throw std::invalid_argument("Expected a protected package");
    validate_script_source(manifest.source, name);
    if (!manifest.sharedSource.empty())
        validate_script_source(manifest.sharedSource, name + "/shared");
}

ResourcePackage read_resource_package(const std::filesystem::path &directory) {
    namespace fs = std::filesystem;
    const auto path = fs::canonical(directory);
    const auto name = path.filename().string();
    if (!valid_resource_name(name) || fs::is_symlink(directory) ||
        fs::hard_link_count(path / "resource.json") != 1)
        throw std::invalid_argument("Invalid package directory or linked manifest");
    auto manifest = load_manifest(path, name, true, false);
    (void)load_manifest(path, name, false, false);
    auto raw = read_manifest(path / "resource.json");
    const auto doc = nlohmann::json::parse(raw);
    if (manifest.version.empty())
        throw std::invalid_argument("Managed packages require a version");
    auto &contents = manifest.files;
    for (const auto key : {"script", "sharedScript", "clientScript"}) {
        if (!doc.contains(key))
            continue;
        const auto file = doc.at(key).get<std::string>();
        if (!valid_script_file(file) || fs::hard_link_count(path / file) != 1)
            throw std::invalid_argument("Invalid script in package");
        auto source = read_entry(path, file);
        validate_script_source(source, name + "/" + file);
        contents.emplace(file, std::move(source));
    }
    contents.emplace("resource.json", std::move(raw));
    return {std::move(manifest.version), std::move(contents)};
}

ResourceInterface read_resource_interface(const std::filesystem::path &directory) {
    const auto path = std::filesystem::canonical(directory);
    const auto name = path.filename().string();
    if (!valid_resource_name(name) || std::filesystem::is_symlink(directory))
        throw std::invalid_argument("Invalid interface resource");
    auto manifest = load_manifest(path, name, false);
    if (manifest.uiPage.empty())
        throw std::invalid_argument("No uiPage declared");
    return {std::move(manifest.uiPage), std::move(manifest.files)};
}

std::vector<std::string> resource_load_order(const std::filesystem::path &root,
                                             std::span<const std::string> selected,
                                             bool serverSide) {
    validate_resource_names(selected);
    const auto directory = std::filesystem::canonical(root);
    std::map<std::string, Manifest> manifests;
    std::vector<std::string> order;
    std::set<std::string> visiting;
    for (const auto &name : selected)
        visit(name, directory, manifests, visiting, order, serverSide);
    return order;
}

ResourceManager::ResourceManager(IGameAdapter &world, LogSink log, ResourceProfiles profiles)
    : ResourceManager(&world, std::move(log), std::move(profiles)) {}
ResourceManager::ResourceManager(IGameAdapter *world, LogSink log, ResourceProfiles profiles)
    : world_(world), log_(std::move(log)), profiles_(std::move(profiles)) {}

void ResourceManager::start(const std::filesystem::path &root) {
    if (!resources_.empty())
        throw std::logic_error("Resources already loaded");
    const auto directory = std::filesystem::canonical(root);
    std::vector<std::string> names;
    std::size_t scanned = 0;
    for (const auto &child : std::filesystem::directory_iterator(directory)) {
        if (++scanned > max_directory_entries)
            throw std::invalid_argument("Too many entries in resource directory");
        if (!child.is_directory())
            continue;
        const auto name = child.path().filename().string();
        if (names.size() >= max_resources || !valid_resource_name(name) || child.is_symlink())
            throw std::invalid_argument("Invalid resource directory: " + name);
        names.push_back(name);
    }
    if (names.empty())
        throw std::invalid_argument("No resource manifests found");
    std::ranges::sort(names);
    start(directory, names);
}

void ResourceManager::start(const std::filesystem::path &root,
                            std::span<const std::string> selected) {
    if (!resources_.empty())
        throw std::logic_error("Resources already loaded");
    validate_resource_names(selected);
    if (selected.empty() && !budgets_.empty())
        throw std::invalid_argument("No resources selected for configured budgets");
    if (selected.empty())
        return;
    const auto directory = std::filesystem::canonical(root);
    std::map<std::string, Manifest> manifests;
    std::vector<std::string> order;
    std::set<std::string> visiting;
    for (const auto &name : selected)
        visit(name, directory, manifests, visiting, order, world_ != nullptr);
    for (const auto &entry : budgets_)
        if (!manifests.contains(entry.first) || manifests.at(entry.first).source.empty())
            throw std::invalid_argument("Budget does not match a selected resource: " + entry.first);

    for (const auto &name : order) {
        const auto &manifest = manifests.at(name);
        if (!manifest.sharedSource.empty())
            validate_script_source(manifest.sharedSource, name + "/shared");
        if (!manifest.source.empty())
            validate_script_source(manifest.source, name + (world_ ? "/server" : "/client"));
    }

    std::map<std::string, std::size_t> indices;
    try {
        for (const auto &name : order) {
            auto &manifest = manifests.at(name);
            if (manifest.source.empty())
                continue;
            const auto index = resources_.size();
            auto &resource = resources_.emplace_back(name, std::vector<std::size_t>{}, nullptr);
            for (const auto &dependency : manifest.dependencies) {
                if (const auto found = indices.find(dependency); found != indices.end())
                    resource.dependencies.push_back(found->second);
            }
            resource.manifest = std::make_shared<Manifest>(std::move(manifest));
            activate(index);
            indices.emplace(name, index);
        }
    } catch (...) {
        stop();
        throw;
    }
}

void ResourceManager::set_budget(std::string name, ResourceBudget budget) {
    if (!resources_.empty() || !valid_resource_name(name) || !budget.valid() ||
        (!budgets_.contains(name) && budgets_.size() >= max_resources))
        throw std::invalid_argument("Set valid budgets before loading resources");
    if (budget.cpuUnitsPerTick && !thread_cost())
        throw std::invalid_argument("Thread CPU accounting unavailable");
    budgets_.insert_or_assign(std::move(name), budget);
}

void ResourceManager::set_permissions(std::string name, ScriptPermissions limit) {
    if (!resources_.empty() || !valid_resource_name(name))
        throw std::invalid_argument("Set permission limits before loading a resource");
    limits_.insert_or_assign(std::move(name), limit);
}

void ResourceManager::activate(std::size_t index) {
    auto &resource = resources_[index];
    const auto &name = resource.name;
    const auto &manifest = *resource.manifest;
    if (manifest.guard)
        manifest.guard->check(true);
    auto &allowed = resource.permissions;
    allowed = manifest.permissions;
    const auto limit = limits_.find(name);
    const auto cap = limit == limits_.end() ? ScriptPermissions{} : limit->second;
    allowed.world = allowed.world && cap.world && world_;
    allowed.storage = allowed.storage && cap.storage && world_ && storage_;
    allowed.network = allowed.network && cap.network;
    allowed.files = allowed.files && cap.files;
    allowed.accounts = world_ && allowed.accounts && (limit == limits_.end() || cap.accounts);
    resource.generation = ++generation_;
    IResourceRuntime::LogSink output;
    if (log_)
        output = [this, name](std::string_view message) { log_(name, message); };
    auto send = [this, index](ScriptEventKind kind, std::string_view target,
                              std::string_view topic,
                              std::optional<ResourceSetting> value, std::uint64_t request) {
        const auto &source = resources_[index];
        const auto destination = std::ranges::find(resources_, target, &Resource::name);
        if (destination == resources_.end() || !destination->runtime)
            return false;
        const auto destinationIndex =
            static_cast<std::size_t>(destination - resources_.begin());
        if (stagingReload_ && destination->generation < stageFirstGeneration_)
            return false;
        const auto isReply = kind == ScriptEventKind::ExportResult;
        const auto &dependencies =
            isReply ? destination->dependencies : source.dependencies;
        const auto dependency = isReply ? index : destinationIndex;
        return std::ranges::find(dependencies, dependency) != dependencies.end() &&
               destination->runtime->enqueue_event(
                   {source.name, std::string(topic), std::move(value), kind, 0, request});
    };
    IResourceRuntime::NetworkSink sendNet;
    if (allowed.network)
        sendNet = [this, name](std::uint64_t peer, std::string_view topic,
                                ResourceSetting value) {
        return !stagingReload_ && networkSender_ && networkSender_(peer, name, topic, std::move(value));
    };
    IResourceRuntime::TransactionSink transactions;
    IResourceRuntime::StorageSink store;
    if (allowed.storage) {
        transactions = [this, name, index](std::span<const StorageChange> changes) {
            if (stagingReload_)
                return std::optional<std::uint64_t>{};
            return storage_->submit_transaction(resources_[index].generation, name, changes);
        };
        store = [this, name, index](StorageOperation operation, std::string_view key,
                             std::optional<ResourceSetting> value) {
            if (stagingReload_)
                return std::optional<std::uint64_t>{};
            return storage_->submit(resources_[index].generation, name, operation, key, std::move(value));
        };
    }
    auto lua = std::make_unique<ScriptRuntime>(
        world_, std::move(output), IResourceRuntime::EventSink{}, std::move(sendNet),
        std::move(store), std::move(send), std::move(transactions));
    if (name == probeName_)
        lua->set_line_probe(probe_);
    resource.runtime = std::move(lua);
    try {
        if (const auto it = budgets_.find(name); it != budgets_.end())
            resource.budget = it->second;
        const auto profile = profiles_.find(name);
        resource.runtime->start(manifest.source,
                                profile == profiles_.end() ? ResourceSettings{}
                                                           : profile->second,
                                manifest.sharedSource, manifest.files, allowed,
                                manifest.uiPage.empty() ? std::string{} : name, resource.budget);
    } catch (const std::exception &error) {
        throw std::runtime_error("Resource " + name + " failed: " + error.what());
    }
}

// ROCLIC
void ResourceManager::reload(const std::filesystem::path &root,
                             std::span<const std::string> selected) {
    if (stagingReload_ || selected.empty() || resources_.empty())
        throw std::logic_error("Reload requires a running group and a nonempty selection");
    const auto cursor = nextResource_;
    std::vector<Resource> previous;
    previous.swap(resources_);
    nextResource_ = 0;
    stageFirstGeneration_ = generation_ + 1;
    stagingReload_ = true;
    try {
        start(root, selected);
        if (resources_.empty())
            throw std::invalid_argument("No scripts for this side");
    } catch (...) {
        stop();
        previous.swap(resources_);
        nextResource_ = cursor;
        stagingReload_ = false;
        throw;
    }
    stagingReload_ = false;
    while (!previous.empty())
        previous.pop_back();
}

bool ResourceManager::receive_network_event(std::uint64_t sender, std::string_view resource,
                                            std::string_view topic, const ResourceSetting &value) {
    const auto found = std::ranges::find(resources_, resource, &Resource::name);
    return found != resources_.end() && found->runtime && found->permissions.network &&
           valid_resource_name(topic) &&
           valid_resource_event_value(value) &&
           found->runtime->enqueue_event(
               {{}, std::string(topic), value, ScriptEventKind::Network, sender});
}

bool ResourceManager::suspend_interface(std::string_view owner, bool suspended) {
    const auto entry = std::ranges::find(resources_, owner, &Resource::name);
    if (world_ || stagingReload_ || entry == resources_.end() || !entry->runtime ||
        entry->manifest->uiPage.empty())
        return false;
    entry->uiSuspended = suspended;
    return true;
}

UiReply ResourceManager::ui_request(std::string_view owner, std::string_view topic,
                                    const ResourceSetting &value) {
    const auto entry = std::ranges::find(resources_, owner, &Resource::name);
    if (world_ || stagingReload_ || entry == resources_.end() || !entry->runtime ||
        entry->manifest->uiPage.empty())
        return {"unavailable", {}, {}};
    if (entry->uiSuspended)
        return {"suspended", {}, {}};
    const auto &topics = entry->manifest->uiTopics;
    if (topics && !topics->contains(topic))
        return {"topic_denied", {}, {}};
    return entry->runtime->ui_request(topic, value);
}

bool ResourceManager::queue_command(std::string_view qualifiedName, std::string_view argument) {
    if (qualifiedName.size() > 65 || argument.size() > max_resource_event_text_bytes)
        return false;
    const auto separator = qualifiedName.find(':');
    if (separator == std::string_view::npos)
        return false;
    const auto name = qualifiedName.substr(0, separator);
    const auto command = qualifiedName.substr(separator + 1);
    if (!valid_resource_name(name) || !valid_resource_name(command))
        return false;
    const auto resource = std::ranges::find(resources_, name, &Resource::name);
    return resource != resources_.end() && resource->runtime &&
           resource->runtime->enqueue_event({{},
                                             std::string(command),
                                             ResourceSetting{std::string(argument)},
                                             ScriptEventKind::Command});
}

std::vector<ResourceFailure> ResourceManager::tick(double elapsedSeconds, PlayerRoster roster) {
    std::vector<ResourceFailure> failures;
    if (storage_) {
        storage_->deliver([this](const StorageResult &result) {
            const auto resource = std::ranges::find(resources_, result.resource, &Resource::name);
            if (resource == resources_.end() || !resource->runtime ||
                result.generation != resource->generation)
                return true;
            return resource->runtime->enqueue_event({std::to_string(result.id), result.status,
                                                     result.value, ScriptEventKind::StorageResult,
                                                     0, 0, result.fault});
        });
    }
    if (resources_.empty())
        return failures;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(5);
    for (auto &resource : resources_) {
        if (resource.runtime) {
            resource.pendingTime = std::min(resource.pendingTime + elapsedSeconds, 0.25);
            resource.runtime->begin_event_batch();
        }
    }
    for (std::size_t remaining = resources_.size(); remaining > 0; --remaining) {
        if (std::chrono::steady_clock::now() >= deadline)
            break;
        const auto index = nextResource_;
        nextResource_ = (nextResource_ + 1) % resources_.size();
        auto &resource = resources_[index];
        if (!resource.runtime)
            continue;
        using Clock = std::chrono::steady_clock;
        const auto tickStarted = profileTicks_ ? Clock::now() : Clock::time_point{};
        const auto cpuLimit = resource.budget.cpuUnitsPerTick;
        const auto cpuStarted = (profileTicks_ || cpuLimit) ? thread_cost() : std::nullopt;
        const auto recordTick = [&] {
            if (!profileTicks_)
                return;
            const auto cpuEnded = thread_cost();
            if (cpuStarted && cpuEnded && *cpuEnded >= *cpuStarted) {
                resource.ticks.threadCost += *cpuEnded - *cpuStarted;
                ++resource.ticks.threadSamples;
            }
            const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
                                     Clock::now() - tickStarted).count();
            const auto ns = static_cast<std::uint64_t>(elapsed);
            ++resource.ticks.count;
            resource.ticks.wallNanoseconds += ns;
            resource.ticks.maxWallNanoseconds = std::max(resource.ticks.maxWallNanoseconds, ns);
        };
        try {
            if (resource.manifest->guard)
                resource.manifest->guard->check();
            resource.runtime->tick(resource.pendingTime, roster);
            if (cpuLimit) {
                const auto end = thread_cost();
                if (!cpuStarted || !end || *end < *cpuStarted)
                    throw std::runtime_error("Thread CPU accounting unavailable");
                if (*end - *cpuStarted > cpuLimit)
                    throw std::runtime_error("Resource CPU budget exceeded");
            }
            resource.pendingTime = 0.0;
        } catch (const std::exception &error) {
            recordTick();
            resource.failure = error.what();
            failures.push_back({resource.name, resource.failure});
            resource.stop();
            for (auto &other : resources_)
                if (other.runtime)
                    other.runtime->discard_sender(resource.name);
            for (auto dependent = index + 1; dependent < resources_.size(); ++dependent) {
                auto &candidate = resources_[dependent];
                const auto isStopped = [&](std::size_t dependency) {
                    return !resources_[dependency].runtime;
                };
                if (candidate.runtime && std::ranges::any_of(candidate.dependencies, isStopped)) {
                    candidate.stop();
                    for (auto &other : resources_)
                        if (other.runtime)
                            other.runtime->discard_sender(candidate.name);
                    candidate.failure = "Dependency stopped";
                    failures.push_back({candidate.name, candidate.failure});
                }
            }
            continue;
        }
        recordTick();
    }
    return failures;
}

void ResourceManager::reload_resource(std::string_view name) {
    const auto found = std::ranges::find(resources_, name, &Resource::name);
    if (found == resources_.end() || stagingReload_)
        throw std::invalid_argument("Unavailable resource for reload");
    const auto previous = found->manifest;
    const auto &path = previous->directory;
    if (std::filesystem::is_symlink(path) || std::filesystem::canonical(path) != path)
        throw std::invalid_argument("Resource directory changed");
    auto next = std::make_shared<Manifest>(load_manifest(path, found->name, world_ != nullptr));
    if (previous->guard && !next->guard)
        throw std::invalid_argument("Cannot downgrade a protected resource");
    if (next->source.empty() || next->dependencies != previous->dependencies ||
        next->constraints != previous->constraints || next->version != previous->version)
        throw std::invalid_argument("Version or graph change requires group reload");
    found->manifest = std::move(next);
    try {
        restart_resource(name);
    } catch (...) {
        found->manifest = previous;
        throw;
    }
}

void ResourceManager::restart_resource(std::string_view name) {
    const auto found = std::ranges::find(resources_, name, &Resource::name);
    if (found == resources_.end() || stagingReload_)
        throw std::invalid_argument("Unavailable resource for restart");
    const auto target = static_cast<std::size_t>(found - resources_.begin());
    for (auto dep : found->dependencies)
        if (!resources_[dep].runtime)
            throw std::logic_error("Start dependencies first");

    // Prepare only the selected runtime and its live dependents.
    std::vector<bool> affected(resources_.size());
    std::vector<Resource> backup(resources_.size());
    for (std::size_t i = target; i < resources_.size(); ++i) {
        const auto &entry = resources_[i];
        affected[i] = i == target || (entry.runtime &&
            std::ranges::any_of(entry.dependencies, [&](auto dep) { return bool(affected[dep]); }));
        if (affected[i])
            backup[i] = Resource{entry.name, entry.dependencies, nullptr, entry.manifest};
    }
    for (std::size_t i = target; i < resources_.size(); ++i)
        if (affected[i])
            std::swap(backup[i], resources_[i]);
    stageFirstGeneration_ = generation_ + 1;
    stagingReload_ = true;
    try {
        for (std::size_t i = target; i < resources_.size(); ++i)
            if (affected[i])
                activate(i);
    } catch (...) {
        for (auto i = resources_.size(); i-- > target;)
            if (affected[i])
                std::swap(backup[i], resources_[i]);
        stagingReload_ = false;
        throw;
    }
    stagingReload_ = false;
    for (auto i = resources_.size(); i-- > target;) {
        if (!affected[i])
            continue;
        backup[i].runtime.reset();
        for (std::size_t j = 0; j < resources_.size(); ++j)
            if (!affected[j] && resources_[j].runtime)
                resources_[j].runtime->discard_sender(resources_[i].name);
    }
}

bool ResourceManager::stop_resource(std::string_view name) {
    if (stagingReload_)
        throw std::logic_error("Resource transition in progress");
    std::vector<bool> affected(resources_.size());
    for (std::size_t i = 0; i < resources_.size(); ++i) {
        const auto &entry = resources_[i];
        affected[i] = entry.runtime && (entry.name == name ||
            std::ranges::any_of(entry.dependencies, [&](auto dep) { return bool(affected[dep]); }));
    }
    bool changed = false;
    for (std::size_t i = resources_.size(); i-- > 0;) {
        if (!affected[i])
            continue;
        auto &entry = resources_[i];
        entry.stop();
        for (auto &other : resources_)
            if (other.runtime)
                other.runtime->discard_sender(entry.name);
        changed = true;
    }
    return changed;
}

void ResourceManager::stop() noexcept {
    while (!resources_.empty())
        resources_.pop_back();
    nextResource_ = 0;
}

std::vector<std::string> ResourceManager::active_resources() const {
    std::vector<std::string> names;
    for (const auto &resource : resources_) {
        if (resource.runtime)
            names.push_back(resource.name);
    }
    return names;
}

std::vector<ResourceMetrics> ResourceManager::resource_metrics() const {
    std::vector<ResourceMetrics> samples;
    samples.reserve(resources_.size());
    for (const auto &resource : resources_)
        samples.push_back({resource.name, static_cast<bool>(resource.runtime), resource.ticks,
                           resource.runtime ? resource.runtime->heap_usage() : resource.stoppedHeap,
                           resource.manifest->version, resource.failure,
                           resource.manifest->dependencies});
    return samples;
}
} // namespace vimp
// ROCLIC
