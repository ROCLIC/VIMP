// ROCLIC
#include "sdk/manifest_audit.hpp"
#include "sdk/lua_analysis.hpp"
#include "engine/core/resource_names.hpp"
#include "engine/resources/resource_manager.hpp"
#include "engine/scripting/script_runtime.hpp"
#include <array>
#include <fstream>
#include <nlohmann/json.hpp>
#include <optional>
#include <ostream>
#include <set>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace vimp::sdk {
namespace {
namespace fs = std::filesystem;
constexpr std::size_t max_audit_bytes = 32 * 1024;

struct Declaration {
    std::string_view name;
    std::size_t line;
    std::vector<std::string_view> values;
};

struct SyntaxIssue {
    std::size_t line;
    std::string_view reason;
};

bool is_letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }

class LiteralManifest {
  public:
    explicit LiteralManifest(std::string_view source) : source_(source) {
        if (source_.starts_with("\xef\xbb\xbf"))
            source_.remove_prefix(3);
    }

    std::optional<Declaration> next() {
        while (consume(';')) {
        }
        if (source_.empty())
            return std::nullopt;
        if (!is_letter(source_.front()))
            throw SyntaxIssue{line_, "expected a directive with literal arguments"};
        const auto size =
            std::ranges::find_if_not(
                source_, [](char c) { return is_letter(c) || (c >= '0' && c <= '9'); }) -
            source_.begin();
        Declaration entry{source_.substr(0, static_cast<std::size_t>(size)), line_, {}};
        source_.remove_prefix(entry.name.size());
        const auto parentheses = consume('(');
        if (consume('{')) {
            while (!consume('}')) {
                entry.values.push_back(string_literal());
                if (consume('}'))
                    break;
                if (!consume(',') && !consume(';'))
                    throw SyntaxIssue{line_, "expected a separator in the literal list"};
            }
        } else {
            entry.values.push_back(string_literal());
        }
        if (parentheses && !consume(')'))
            throw SyntaxIssue{line_, "expected the end of the literal argument"};
        return entry;
    }

  private:
    bool consume(char token) {
        skip_trivia();
        if (!source_.starts_with(token))
            return false;
        source_.remove_prefix(1);
        return true;
    }

    std::string_view string_literal() {
        skip_trivia();
        if (!source_.starts_with('"') && !source_.starts_with('\''))
            throw SyntaxIssue{line_, "only quoted strings and lists of strings are scanned"};
        const auto delimiter = source_.front();
        source_.remove_prefix(1);
        std::size_t length = 0;
        while (length < source_.size() && source_[length] != delimiter) {
            const auto c = source_[length++];
            if (c == '\n' || c == '\r' || c == '\\' || c == '\0')
                throw SyntaxIssue{line_, "string escapes and multiline literals require review"};
        }
        if (length == source_.size())
            throw SyntaxIssue{line_, "unterminated string"};
        const auto value = source_.substr(0, length);
        source_.remove_prefix(length + 1);
        return value;
    }

    void skip_trivia() {
        for (;;) {
            const auto first = source_.find_first_not_of(" \t\r\n\v\f");
            if (first == std::string_view::npos) {
                source_ = {};
                return;
            }
            skip(first);
            if (!source_.starts_with("--"))
                return;
            source_.remove_prefix(2);
            std::size_t equals = 0;
            if (source_.starts_with('[')) {
                while (equals + 1 < source_.size() && source_[equals + 1] == '=')
                    ++equals;
                if (equals + 1 < source_.size() && source_[equals + 1] == '[') {
                    const auto terminator = "]" + std::string(equals, '=') + "]";
                    const auto close = source_.find(terminator, equals + 2);
                    if (close == std::string_view::npos)
                        throw SyntaxIssue{line_, "unterminated block comment"};
                    skip(close + terminator.size());
                    continue;
                }
            }
            const auto end = source_.find_first_of("\r\n");
            skip(end == std::string_view::npos ? source_.size() : end);
        }
    }

    void skip(std::size_t size) {
        for (std::size_t i = 0; i < size; ++i)
            if (source_[i] == '\n' || (source_[i] == '\r' &&
                (i + 1 == size || source_[i + 1] != '\n')))
                ++line_;
        source_.remove_prefix(size);
    }

    std::string_view source_;
    std::size_t line_ = 1;
};

std::string read_manifest(const fs::path &file) {
    if (!fs::is_regular_file(fs::symlink_status(file)))
        throw std::invalid_argument("The audit requires a regular manifest file, without symlinks");
    std::ifstream input(file, std::ios::binary);
    std::string source(max_audit_bytes + 1, '\0');
    input.read(source.data(), static_cast<std::streamsize>(source.size()));
    if (input.bad() || input.gcount() <= 0 ||
        input.gcount() > static_cast<std::streamsize>(max_audit_bytes))
        throw std::runtime_error("The manifest must contain 1..32768 bytes");
    source.resize(static_cast<std::size_t>(input.gcount()));
    return source;
}

// ROCLIC
struct DeclaredValue {
    std::string_view value;
    std::size_t line;
};

constexpr std::string_view compatibility = R"lua(-- ROCLIC
CreateThread = threads.create
function Wait(ms) return threads.wait(ms / 1000) end
-- ROCLIC
function SetTimeout(ms, fn) return timers.after(ms / 1000, fn) end
Citizen = {CreateThread=CreateThread, Wait=Wait, SetTimeout=SetTimeout}
function GetConvar(name, fallback)
    local value = settings.text(name)
    if value == nil then return fallback end
    return value
end
function GetConvarInt(name, fallback)
    local value = settings.number(name)
    if value == nil then return fallback end
    return math.tointeger(value) or fallback
end
function GetConvarBool(name, fallback)
    local value = settings.flag(name)
    if value == nil then return fallback end
    return value
end
function AddEventHandler(topic, handler)
    return events.add(topic, function(peer, name, value)
        local previous = source
        source = peer
        handler(value)
        source = previous
    end)
end
RemoveEventHandler = events.remove
TriggerEvent = events.trigger
function RegisterNetEvent(topic, handler)
    if not net or not net.listen(topic) then return false end
    if handler then return AddEventHandler(topic, handler) end
    return true
end
if state.set then
    RegisterServerEvent = RegisterNetEvent
    function TriggerClientEvent(topic, peer, value) return net.send(peer, topic, value) end
else
    function TriggerServerEvent(topic, value) return net.send("0", topic, value) end
end
do
    local providers = {}
    function RegisterCallback(name, handler)
        exports.declare(name, handler)
        providers[name] = handler
        return true
    end
    function on_export(caller, name, value)
        if providers[name] then return providers[name](caller, value) end
    end
    function TriggerCallback(provider, name, reply, value)
        local accepted = callbacks.call(provider, name, value, function(_, status, result)
            reply(result, status)
        end)
        if not accepted then reply(nil, "rejected") end
        return accepted
    end
end
do
    local handlers = {}
    function RegisterCommand(name, handler, restricted)
        if restricted or handlers[name] or not commands.listen(name) then return false end
        handlers[name] = handler
        return true
    end
    function on_command(name, text)
        if handlers[name] then
            local raw = name
            if text ~= "" then raw = name .. " " .. text end
            handlers[name](0, commands.arguments(text), raw)
        end
    end
end
GlobalState = state.view(
    function(_, key) return state.get(key) end,
    function(_, key, value)
        if state.set then state.set(key, value) end
    end)

print = console.info;
-- ROCLIC
)lua";

void write_new(const fs::path &file, std::string_view contents) {
    std::ofstream out;
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out.open(file, std::ios::binary | std::ios::noreplace);
    out.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    out.close();
}

class ManifestAudit {
  public:
    ManifestAudit(const fs::path &root, std::ostream &report, const fs::path *destination)
        : root_(root), dependencyRoot_(destination ? *destination : root.parent_path()),
          report_(report) {}

    void record(const Declaration &entry) {
        auto name = entry.name;
        if (entry.values.empty()) {
            review(entry.line, name, "empty declaration has no literal values");
            return;
        }
        if (name == "server_script" || name == "server_scripts")
            append(scripts_[0], entry);
        else if (name == "client_script" || name == "client_scripts")
            append(scripts_[1], entry);
        else if (name == "shared_script" || name == "shared_scripts")
            append(scripts_[2], entry);
        else if (name == "dependency" || name == "dependencies")
            append(dependencies_, entry);
        else if (name == "name" || name == "author" || name == "description" || name == "version" ||
                 name == "fx_version" || name == "game" || name == "games" || name == "lua54")
            report_ << "[INFO] line " << entry.line << " metadata: " << name << '\n';
        else if (name == "permission" || name == "permissions" || name == "escrow_ignore") {
            security(entry.line, "permission declaration requires explicit host review");
            review(entry.line, name, "do not import external privileges");
        } else if (name == "file" || name == "files")
            append(assets_, entry);
        else if (name == "ui_page")
            append(pages_, entry);
        else if (name == "ui_page_preload" || name == "loadscreen")
            review(entry.line, name, "review interface loading and origin policy");
        else if (name == "export" || name == "exports")
            append(exports_[1], entry);
        else if (name == "server_export" || name == "server_exports")
            append(exports_[0], entry);
        else
            review(entry.line, name, "directive has no manifest mapping");
    }

    void security(std::size_t line, std::string_view reason) {
        report_ << "[SECURITY] " << root_.filename().string() << ':' << line << ' ' << reason << '\n';
    }

    void review(std::size_t line, std::string_view subject, std::string_view reason) {
        report_ << "[CHANGE] " << root_.filename().string() << ':' << line << ' '
                << subject << " - " << reason << '\n';
        ++issues_;
        report_ << "[REVIEW] ";
        if (line)
            report_ << "line " << line << ' ';
        report_ << subject << ": " << reason << '\n';
    }

    int finish() {
        const auto name = root_.filename().string();
        if (valid_resource_name(name))
            report_ << "[MAP] name = " << name << '\n';
        else
            review(0, "name", "use a resource folder with a valid VIMP name");
        if (scripts_[0].empty() && scripts_[1].empty())
            review(0, "entry points", "VIMP requires a server or client entry point");
        constexpr std::array keys{"script", "clientScript", "sharedScript"};
        for (std::size_t i = 0; i < scripts_.size(); ++i)
            inspect_scripts(keys[i], scripts_[i]);
        for (std::size_t side = 0; side < exports_.size(); ++side) {
            std::set<std::string_view> seen;
            for (const auto &[method, line] : exports_[side]) {
                if (scripts_[side].empty() || !valid_resource_name(method) ||
                    !seen.insert(method).second || seen.size() > 8)
                    review(line, method, "adapt exports: require an entry and up to eight unique names per side");
                else
                    report_ << "[MAP] " << keys[side] << " export = " << method << '\n';
            }
        }
        for (const auto &[file, line] : assets_) {
            try {
                load_asset(files_, root_, std::string(file));
            } catch (const std::exception &) {
                security(line, "asset outside allowed file policy");
                review(line, file, "asset packaging requires a local, unique, bounded file");
            }
        }
        if (!pages_.empty()) {
            const auto &[page, line] = pages_.front();
            if (pages_.size() != 1 || !page.ends_with(".html") || !files_.contains(page) ||
                scripts_[1].empty())
                review(line, "ui_page", "interface loading requires one declared HTML page and a client entry");
        }
        inspect_dependencies(name);
        report_ << "[AUDIT] " << (issues_ ? "manual review required" : "literal manifest candidate")
                << " (" << issues_ << " findings)\n";
        return issues_ ? 2 : 0;
    }

    void migrate(const fs::path &destination) const {
        const auto name = root_.filename().string();
        const auto target = fs::weakly_canonical(fs::absolute(destination)) / name;
        for (auto parent = target; ; parent = parent.parent_path()) {
            if (parent == root_ || (fs::exists(parent) && fs::equivalent(parent, root_)))
                throw std::invalid_argument("Destination must be outside the source resource");
            if (parent == parent.root_path())
                break;
        }
        if (fs::exists(target))
            throw std::invalid_argument("Destination already exists");
        nlohmann::json manifest{{"name", name}, {"sharedScript", "shared.lua"},
                                {"dependencies", nlohmann::json::array()}};
        for (const auto &dep : dependencies_)
            manifest["dependencies"].push_back(std::string(dep.value));
        if (!dependencies_.empty()) {
            const auto names = manifest.at("dependencies").get<std::vector<std::string>>();
            for (bool serverSide : {true, false}) {
                const auto order = resource_load_order(dependencyRoot_, names, serverSide);
                if (order.size() >= max_resources)
                    throw std::invalid_argument("Too many resources including dependencies");
            }
        }
        constexpr std::array keys{"script", "clientScript", "sharedScript"};
        constexpr std::array files{"server.lua", "client.lua", "shared.lua"};
        std::array<std::string, 3> sources;
        sources[2] = compatibility;
        for (std::size_t i = 0; i < scripts_.size(); ++i) {
            if (scripts_[i].empty())
                continue;
            for (const auto &script : scripts_[i]) {
                const auto path = root_ / std::string(script.value);
                if (fs::canonical(path).parent_path() != root_ || fs::is_symlink(path))
                    throw std::invalid_argument("Invalid script location");
                auto code = read_script_source(path);
                if (code.starts_with("\xef\xbb\xbf"))
                    code.erase(0, 3);
                if (code.empty() || code.front() == '\x1b' || code.find('\0') != std::string::npos)
                    throw std::invalid_argument("Expected Lua source text");
                if (scripts_[i].size() == 1 && (i == 2 || exports_[i].empty()))
                    sources[i] += code;
                else
                    sources[i] += "-- " + std::string(script.value) + "\n(function(...)\n" +
                                  code + "\nend)();\n";
                if (sources[i].size() > max_script_bytes)
                    throw std::invalid_argument("Migrated entry point exceeds 65536 bytes");
            }
            if (i < exports_.size() && !exports_[i].empty()) {
                auto &entry = sources[i];
                entry += "\nlocal previous, methods = on_export, {}\n";
                for (const auto &decl : exports_[i]) {
                    const auto key = "'" + std::string(decl.value) + "'";
                    entry += "methods[" + key + "] = _ENV[" + key + "]\n";
                    entry += "exports.declare(" + key + ", methods[" + key + "])\n";
                }
                entry += R"lua(function on_export(source, method, value)
    local fn = methods[method]
    if fn then return fn(value) end
    if previous then return previous(source, method, value) end
end
)lua";
                if (entry.size() > max_script_bytes)
                    throw std::invalid_argument("Export bindings exceed entry limit");
            }
            manifest[keys[i]] = files[i];
        }
        for (const auto &[file, bytes] : files_)
            manifest["files"].push_back(file);
        if (!pages_.empty())
            manifest["uiPage"] = std::string(pages_.front().value);
        if (manifest.dump(2).size() + 1 > 4096)
            throw std::invalid_argument("Migrated manifest exceeds 4096 bytes");
        fs::create_directories(target.parent_path());
        if (!fs::create_directory(target))
            throw std::invalid_argument("Destination already exists");
        for (std::size_t i = 0; i < sources.size(); ++i)
            if (!sources[i].empty())
                write_new(target / files[i], sources[i]);
        for (const auto &[file, bytes] : files_) {
            fs::create_directories((target / file).parent_path());
            write_new(target / file, bytes);
        }
        write_new(target / "resource.json", manifest.dump(2) + "\n");
        report_ << "[MIGRATE] Created " << target.string() << '\n';
    }

  private:
    static void append(std::vector<DeclaredValue> &target, const Declaration &entry) {
        for (const auto value : entry.values)
            target.push_back({value, entry.line});
    }

    void inspect_scripts(std::string_view key, const std::vector<DeclaredValue> &entries) {
        if (entries.size() > 16) {
            review(entries.front().line, key, "at most 16 scripts per entry point");
            return;
        }
        if (entries.size() > 1)
            report_ << "[MAP] " << key << ": combine multiple files in declaration order\n";
        for (const auto &[value, line] : entries) {
            if (!valid_script_file(value)) {
                security(line, "unsafe or unsupported script path");
                review(line, key, "expected a local .lua filename without directories or globs");
                continue;
            }
            const auto file = root_ / std::string(value);
            std::error_code error;
            if (!fs::is_regular_file(fs::symlink_status(file, error)) ||
                fs::hard_link_count(file, error) != 1 || error) {
                security(line, "script location must be regular and unlinked");
                review(line, value, "script is missing, unreadable or linked");
                continue;
            }
            const auto size = fs::file_size(file, error);
            if (error || !size || size > max_script_bytes) {
                review(line, value, "script must contain 1..65536 bytes");
                continue;
            }
            if (analyzed_.insert(value).second &&
                !analyze_lua(read_script_source(file), root_.filename().string(), value, report_))
                review(line, value, "review unsupported or privileged script calls before migration");
            if (entries.size() == 1)
                report_ << "[MAP] " << key << " = " << value << '\n';
        }
    }

    void inspect_dependencies(std::string_view name) {
        if (dependencies_.size() >= max_resources)
            review(0, "dependencies", "VIMP allows at most seven direct dependencies");
        std::set<std::string_view> seen;
        for (const auto &[value, line] : dependencies_) {
            if (!valid_resource_name(value) || value == name || !seen.insert(value).second) {
                review(line, "dependencies", "expected a unique, valid sibling resource name");
                continue;
            }
            const auto sibling = dependencyRoot_ / std::string(value);
            std::error_code error;
            if (!fs::is_directory(fs::symlink_status(sibling, error))) {
                report_ << "[MISSING] " << name << ':' << line << " requires " << value << '\n';
                review(line, value, "sibling dependency was not found as a local directory");
                continue;
            }
            if (!fs::is_regular_file(fs::symlink_status(sibling / "resource.json", error))) {
                report_ << "[MISSING] " << name << ':' << line << " requires " << value << '\n';
                review(line, value, "sibling dependency needs a regular VIMP resource.json");
                continue;
            }
            report_ << "[MAP] dependencies += " << value << '\n';
        }
    }

    const fs::path &root_;
    fs::path dependencyRoot_;
    std::ostream &report_;
    std::array<std::vector<DeclaredValue>, 3> scripts_;
    std::vector<DeclaredValue> dependencies_, assets_, pages_;
    ResourceFiles files_;
    std::array<std::vector<DeclaredValue>, 2> exports_;
    std::set<std::string_view> analyzed_;
    unsigned issues_ = 0;
};
} // namespace

static int process_manifest(const fs::path &manifest, std::ostream &report,
                            const fs::path *destination) {
    const auto source = read_manifest(manifest);
    const auto root = fs::canonical(manifest).parent_path();
    LiteralManifest reader(source);
    ManifestAudit audit(root, report, destination);
    try {
        while (const auto entry = reader.next())
            audit.record(*entry);
    } catch (const SyntaxIssue &error) {
        audit.review(error.line, "scan stopped", error.reason);
    }
    const int status = audit.finish();
    if (!status && destination)
        audit.migrate(*destination);
    return status;
}

int audit_manifest(const fs::path &manifest, std::ostream &report) {
    return process_manifest(manifest, report, nullptr);
}

int migrate_manifest(const fs::path &manifest, const fs::path &destination, std::ostream &report) {
    return process_manifest(manifest, report, &destination);
}
} // namespace vimp::sdk
// ROCLIC
