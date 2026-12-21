// ROCLIC
#pragma once
#include <array>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <nlohmann/json.hpp>
#include <openssl/evp.h>

namespace vimp::release {
namespace fs = std::filesystem;
using Json = nlohmann::json;
using Key = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>;
using Context = std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>;
inline constexpr std::array names{"vimp-client.exe", "vimp-launcher.exe"};
inline constexpr std::uintmax_t limit = 128 * 1024 * 1024;
inline constexpr char prefix[] = "VIMP-win64-v1\n";

inline void require(bool condition, const char *reason) {
    if (!condition)
        throw std::runtime_error(reason);
}

inline void regular(const fs::path &file) {
    require(fs::is_regular_file(fs::symlink_status(file)) && fs::hard_link_count(file) == 1,
            "file");
}

inline std::string read(const fs::path &file, std::size_t maximum) {
    regular(file);
    auto size = fs::file_size(file);
    require(size && size <= maximum, "size");
    std::ifstream in(file, std::ios::binary);
    std::string bytes(static_cast<std::size_t>(size), '\0');
    require(in.read(bytes.data(), static_cast<std::streamsize>(size)) && in.peek() == EOF, "read");
    return bytes;
}

// ROCLIC
inline std::string digest(const fs::path &file) {
    regular(file);
    std::ifstream input(file, std::ios::binary);
    Context hash(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    require(hash && EVP_DigestInit_ex(hash.get(), EVP_sha256(), nullptr) == 1, "hash");
    std::array<char, 65536> block{};
    std::uintmax_t total = 0;
    while (input) {
        input.read(block.data(), block.size());
        auto size = static_cast<std::size_t>(input.gcount());
        total += size;
        require(total <= limit && EVP_DigestUpdate(hash.get(), block.data(), size) == 1, "size");
    }
    std::array<unsigned char, 32> result{};
    require(input.eof() && !input.bad() && total && total == fs::file_size(file) &&
                EVP_DigestFinal_ex(hash.get(), result.data(), nullptr) == 1, "hash");
    constexpr char hex[] = "0123456789abcdef";
    std::string text;
    for (auto byte : result) {
        text += hex[byte >> 4];
        text += hex[byte & 15];
    }
    return text;
}
} // namespace vimp::release
// ROCLIC
