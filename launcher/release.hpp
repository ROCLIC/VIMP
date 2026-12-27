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
inline Json checked(const std::string &data, const std::string &pub) {
    require(data.size() > 64 && pub.size() == 32, "signature");
    Key key(EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, nullptr,
                reinterpret_cast<const unsigned char *>(pub.data()), pub.size()), EVP_PKEY_free);
    Context context(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    const auto raw = reinterpret_cast<const unsigned char *>(data.data());
    require(key && context && EVP_DigestVerifyInit(context.get(), nullptr, nullptr, nullptr, key.get()) == 1 &&
            EVP_DigestVerify(context.get(), raw, 64, raw + 64, data.size() - 64) == 1, "signature");
    auto payload = data.substr(64);
    require(payload.starts_with(prefix), "format");
    auto json = Json::parse(payload.substr(sizeof(prefix) - 1));
    require(json.at("serial").is_number_unsigned() && json.at("serial") > 0 &&
            json.at("files").size() == names.size(), "manifest");
    for (auto name : names) {
        const auto &file = json.at("files").at(name);
        auto hash = file.at("sha256").get<std::string>();
        require(hash.size() == 64 && hash.find_first_not_of("abcdef0123456789") == std::string::npos &&
                file.at("size").is_number_unsigned() && file.at("size") > 0 && file.at("size") <= limit,
                "manifest");
    }
    return json;
}

} // namespace vimp::release
// ROCLIC
