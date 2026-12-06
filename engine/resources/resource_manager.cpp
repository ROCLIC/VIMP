// ROCLIC
#include "engine/resources/resource_manager.hpp"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <map>
#include <nlohmann/json.hpp>
#include <set>
#include <stdexcept>

namespace vimp {
namespace {
constexpr std::size_t max_resources = 8;
constexpr std::size_t max_manifest_size = 4096;
constexpr std::size_t max_directory_entries = 256;
struct Manifest {
    std::string source;
    std::vector<std::string> dependencies;
};

} // namespace

bool valid_resource_name(std::string_view name) {
    const auto letter = [](char c) { return c >= 'a' && c <= 'z'; };
    return !name.empty() && name.size() <= 32 && letter(name.front()) &&
           std::ranges::all_of(name, [&](char c) {
               return letter(c) || (c >= '0' && c <= '9') || c == '-' || c == '_';
           });
}

namespace {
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

Manifest load_manifest(const std::filesystem::path &directory, const std::string &folderName) {
    std::set<std::string> keys;
    const auto document = nlohmann::json::parse(
        read_manifest(directory / "resource.json"),
        [&keys](int depth, nlohmann::json::parse_event_t kind, nlohmann::json &value) {
            if (kind == nlohmann::json::parse_event_t::key &&
                (depth != 1 || !keys.insert(value.get<std::string>()).second))
                throw std::invalid_argument("Nested or duplicate manifest key");
            return true;
        });
    if (!document.is_object())
        throw std::invalid_argument("Resource manifest must be an object");
    for (const auto &key : keys) {
        if (key != "name" && key != "script" && key != "dependencies")
            throw std::invalid_argument("Unknown resource manifest key: " + key);
    }
    if (document.at("name").get<std::string>() != folderName)
        throw std::invalid_argument("Resource name must match its folder");
    const auto file = document.at("script").get<std::string>();
    const auto stem = std::string_view(file).substr(0, file.size() > 4 ? file.size() - 4 : 0);
    const auto allowed = [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
               c == '-' || c == '_';
    };
    if (!file.ends_with(".lua") || stem.empty() || stem.size() > 60 ||
        !std::ranges::all_of(stem, allowed))
        throw std::invalid_argument("Script must be a .lua filename within the resource");
    const auto source = directory / file;
    if (std::filesystem::is_symlink(source) ||
        std::filesystem::canonical(source).parent_path() != directory)
        throw std::invalid_argument("Script must stay within its resource folder");
    Manifest result{read_script_source(source), {}};
    if (const auto dependencies = document.find("dependencies"); dependencies != document.end()) {
        if (!dependencies->is_array() || dependencies->size() >= max_resources)
            throw std::invalid_argument("Invalid resource dependency list");
        std::set<std::string> unique;
        for (const auto &item : *dependencies) {
            const auto name = item.get<std::string>();
            if (!valid_resource_name(name) || !unique.insert(name).second)
                throw std::invalid_argument("Invalid or duplicate resource dependency");
            result.dependencies.push_back(name);
        }
    }
    return result;
}

void visit(const std::string &name, const std::map<std::string, Manifest> &manifests,
           std::set<std::string> &visiting, std::set<std::string> &finished,
           std::vector<std::string> &ordered) {
    if (finished.contains(name))
        return;
    if (!manifests.contains(name))
        throw std::invalid_argument("Missing resource dependency: " + name);
    if (!visiting.insert(name).second)
        throw std::invalid_argument("Circular resource dependency: " + name);
    for (const auto &dependency : manifests.at(name).dependencies)
        visit(dependency, manifests, visiting, finished, ordered);
    visiting.erase(name);
    finished.insert(name);
    ordered.push_back(name);
}
} // namespace

// ROCLIC
void ResourceManager::start(const std::filesystem::path &root) {
    if (!resources_.empty())
        throw std::logic_error("Resources already loaded");
    const auto directory = std::filesystem::canonical(root);
    std::map<std::string, Manifest> manifests;
    std::size_t scanned = 0;
    for (const auto &child : std::filesystem::directory_iterator(directory)) {
        if (++scanned > max_directory_entries)
            throw std::invalid_argument("Too many entries in resource directory");
        if (!child.is_directory())
            continue;
        const auto name = child.path().filename().string();
        if (manifests.size() >= max_resources || !valid_resource_name(name) || child.is_symlink() ||
            std::filesystem::canonical(child.path()) != child.path())
            throw std::invalid_argument("Invalid resource directory: " + name);
        manifests.emplace(name, load_manifest(child.path(), name));
    }
    if (manifests.empty())
        throw std::invalid_argument("No resource manifests found");
    std::vector<std::string> order;
    std::set<std::string> visiting, finished;
    for (const auto &[name, manifest] : manifests) {
        (void)manifest;
        visit(name, manifests, visiting, finished, order);
    }

    std::map<std::string, std::size_t> indices;
    try {
        for (const auto &name : order) {
            const auto &manifest = manifests.at(name);
            Resource resource{name, {}, std::make_unique<ScriptRuntime>(world_)};
            for (const auto &dependency : manifest.dependencies)
                resource.dependencies.push_back(indices.at(dependency));
            try {
                resource.runtime->start(manifest.source);
            } catch (const std::exception &error) {
                throw std::runtime_error("Resource " + name + " failed: " + error.what());
            }
            indices.emplace(name, resources_.size());
            resources_.push_back(std::move(resource));
        }
    } catch (...) {
        stop();
        throw;
    }
}

std::vector<ResourceFailure> ResourceManager::tick(double elapsedSeconds) {
    std::vector<ResourceFailure> failures;
    if (resources_.empty())
        return failures;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(5);
    for (auto &resource : resources_) {
        if (resource.runtime)
            resource.pendingTime = std::min(resource.pendingTime + elapsedSeconds, 0.25);
    }
    for (std::size_t remaining = resources_.size(); remaining > 0; --remaining) {
        if (std::chrono::steady_clock::now() >= deadline)
            break;
        const auto index = nextResource_;
        nextResource_ = (nextResource_ + 1) % resources_.size();
        auto &resource = resources_[index];
        if (!resource.runtime)
            continue;
        try {
            resource.runtime->tick(resource.pendingTime);
            resource.pendingTime = 0.0;
        } catch (const std::exception &error) {
            failures.push_back({resource.name, error.what()});
            resource.runtime.reset();
            for (auto dependent = index + 1; dependent < resources_.size(); ++dependent) {
                auto &candidate = resources_[dependent];
                const auto isStopped = [&](std::size_t dependency) {
                    return !resources_[dependency].runtime;
                };
                if (candidate.runtime && std::ranges::any_of(candidate.dependencies, isStopped)) {
                    candidate.runtime.reset();
                    failures.push_back({candidate.name, "Dependency stopped"});
                }
            }
        }
    }
    return failures;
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
} // namespace vimp
// ROCLIC
