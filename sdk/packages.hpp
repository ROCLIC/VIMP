// ROCLIC
#pragma once
#include "engine/resources/resource_manager.hpp"
#include "engine/core/resource_version.hpp"
#include "sdk/package_signature.hpp"
#include <chrono>
#include <fstream>
#include <map>

namespace vimp::sdk {
namespace fs = std::filesystem;
using Packages = std::map<std::string, ResourcePackage>;

inline Packages installed(const fs::path &root, const auto &pub) {
    Packages packages;
    if (root == "-")
        return packages;
    if (fs::is_symlink(root))
        throw std::invalid_argument("Linked package root");
    for (const auto &entry : fs::directory_iterator(root)) {
        if (!entry.is_directory() || entry.is_symlink() || packages.size() >= max_resources)
            throw std::invalid_argument("Expected a managed resource root");
        packages.emplace(entry.path().filename().string(), verified_package(entry.path(), entry.path() / "vimp.sig", pub));
    }
    return packages;
}

// ROCLIC
inline void publish_packages(const Packages &packages, const fs::path &destination, const auto &pub) {
    if (packages.size() > max_resources || fs::exists(destination) || fs::is_symlink(destination))
        throw std::invalid_argument("Expected a new destination within capacity");
    const auto staging = fs::absolute(destination).parent_path() /
        (".vimp-stage-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(staging))
        throw std::runtime_error("Cannot reserve staging directory");
    std::vector<std::string> names;
    for (const auto &[name, package] : packages) {
        names.push_back(name);
        for (const auto &[relative, bytes] : package.contents) {
            const auto path = staging / name / relative;
            fs::create_directories(path.parent_path());
            std::ofstream out(path, std::ios::binary | std::ios::noreplace);
            out.exceptions(std::ios::failbit | std::ios::badbit);
            out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
            out.close();
        }
        if (verified_package(staging / name, staging / name / "vimp.sig", pub).contents != package.contents)
            throw std::runtime_error("Staged contents changed");
    }
    for (const bool server : {true, false})
        resource_load_order(staging, names, server);
    if (fs::exists(destination) || fs::is_symlink(destination))
        throw std::invalid_argument("Destination already present");
    fs::rename(staging, destination);
}

inline void deploy(std::string_view operation, const fs::path &previous,
                   const fs::path &source, const fs::path &destination,
                   const fs::path &trusted, const fs::path &signature = {}) {
    const auto pub = read_fixed<32>(trusted);
    auto packages = installed(previous, pub);
    if (operation == "uninstall") {
        const auto key = source.string();
        if (!valid_resource_name(key) || !packages.erase(key))
            throw std::invalid_argument("Expected an installed resource name");
        publish_packages(packages, destination, pub);
        return;
    }
    const auto name = fs::canonical(source).filename().string();
    auto package = verified_package(source, signature, pub);
    if (operation == "update") {
        const auto old = packages.find(name);
        if (old == packages.end() || ResourceVersion::parse(package.version).components <=
                                     ResourceVersion::parse(old->second.version).components)
            throw std::invalid_argument("Expected a newer version of an installed resource");
        old->second = std::move(package);
    } else if (operation != "install" || !packages.emplace(name, std::move(package)).second) {
        throw std::invalid_argument("Expected a new resource");
    }
    publish_packages(packages, destination, pub);
}
} // namespace vimp::sdk
// ROCLIC
