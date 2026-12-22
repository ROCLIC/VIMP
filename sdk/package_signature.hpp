// ROCLIC
#pragma once
#include "engine/resources/resource_manager.hpp"
#include <array>
#include <fstream>
#include <memory>
#include <openssl/evp.h>
#include <openssl/crypto.h>

namespace vimp::sdk {
using EdKey = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>;
using EdContext = std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>;

inline std::string signed_bytes(const ResourcePackage &package) {
    std::string bytes = "VIMP-resource-v1\n";
    for (const auto &[name, data] : package.contents) {
        bytes += std::to_string(name.size()) + ":" + name;
        bytes += std::to_string(data.size()) + ":" + data;
    }
    return bytes;
}

template<std::size_t N>
inline auto read_fixed(const std::filesystem::path &path) {
    namespace fs = std::filesystem;
    if (!fs::is_regular_file(fs::symlink_status(path)) || fs::hard_link_count(path) != 1 ||
        fs::file_size(path) != N)
        throw std::invalid_argument("Invalid key or signature file");
    std::array<unsigned char, N> buffer{};
    std::ifstream input(path, std::ios::binary);
    if (!input.read(reinterpret_cast<char *>(buffer.data()), N) || input.peek() != EOF)
        throw std::runtime_error("Invalid key or signature size");
    return buffer;
}

inline void write_fixed(const std::filesystem::path &path, const auto &buffer) {
    std::ofstream out(path, std::ios::binary | std::ios::noreplace);
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out.write(reinterpret_cast<const char *>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
    out.close();
}

// ROCLIC
inline void sign_package(const std::filesystem::path &source, const std::filesystem::path &seed,
                         const std::filesystem::path &verificationKey,
                         const std::filesystem::path &signature) {
    const auto bytes = signed_bytes(read_resource_package(source));
    auto secret = read_fixed<32>(seed);
    EdKey key(EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519, nullptr, secret.data(), secret.size()),
              EVP_PKEY_free);
    OPENSSL_cleanse(secret.data(), secret.size());
    EdContext ctx(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    std::array<unsigned char, 32> pub{};
    std::array<unsigned char, 64> sig{};
    auto pubSize = pub.size();
    auto size = sig.size();
    if (!key || !ctx || EVP_PKEY_get_raw_public_key(key.get(), pub.data(), &pubSize) != 1 ||
        pubSize != pub.size() ||
        EVP_DigestSignInit(ctx.get(), nullptr, nullptr, nullptr, key.get()) != 1 ||
        EVP_DigestSign(ctx.get(), sig.data(), &size,
                       reinterpret_cast<const unsigned char *>(bytes.data()), bytes.size()) != 1 ||
        size != sig.size())
        throw std::runtime_error("Ed25519 signing failed");
    write_fixed(verificationKey, pub);
    write_fixed(signature, sig);
}

inline ResourcePackage verified_package(const std::filesystem::path &source,
                                        const std::filesystem::path &signature,
                                        const std::array<unsigned char, 32> &pub) {
    auto package = read_resource_package(source);
    const auto bytes = signed_bytes(package);
    const auto sig = read_fixed<64>(signature);
    EdKey key(EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, nullptr, pub.data(), pub.size()),
              EVP_PKEY_free);
    EdContext ctx(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    if (!key || !ctx || EVP_DigestVerifyInit(ctx.get(), nullptr, nullptr, nullptr, key.get()) != 1 ||
        EVP_DigestVerify(ctx.get(), sig.data(), sig.size(),
                         reinterpret_cast<const unsigned char *>(bytes.data()), bytes.size()) != 1)
        throw std::invalid_argument("Invalid package signature");
    package.contents.emplace("vimp.sig", std::string(reinterpret_cast<const char *>(sig.data()), sig.size()));
    return package;
}
} // namespace vimp::sdk
// ROCLIC
