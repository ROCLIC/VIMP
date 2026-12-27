// ROCLIC
#include "engine/resources/script_guard.hpp"
#include <array>
#include <cstdlib>
#include <memory>
#include <nlohmann/json.hpp>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rsa.h>
#include <openssl/x509.h>
#ifdef _WIN32
#include <windows.h>
#endif

namespace vimp {
namespace {
namespace fs = std::filesystem;
using Json = nlohmann::json;
using Clock = std::chrono::steady_clock;
using Seconds = std::chrono::seconds;
constexpr std::size_t maxPackage = 6 * 1024 * 1024;
constexpr std::string_view leasePrefix = "VIMP-SG-L1\n";
constexpr std::string_view packagePrefix = "VIMP-SG-P1\n";

void ensure(bool ok) {
    if (!ok)
        throw std::runtime_error("ScriptGuard: invalid authorization, identity or package");
}

fs::path home(bool optional = false) {
#ifdef _WIN32
    std::wstring value(32768, L'\0');
    const auto size = GetEnvironmentVariableW(L"VIMP_SCRIPTGUARD_HOME", value.data(),
                                              static_cast<DWORD>(value.size()));
    if (optional && !size)
        return {};
    ensure(size && size < value.size());
    value.resize(size);
#else
    const auto value = std::getenv("VIMP_SCRIPTGUARD_HOME");
    if (optional && !value)
        return {};
    ensure(value != nullptr);
#endif
    fs::path path(value);
    ensure(path.is_absolute() && fs::is_directory(path) && !fs::is_symlink(path));
    return path;
}

const unsigned char *bytes(std::string_view data) {
    return reinterpret_cast<const unsigned char *>(data.data());
}

unsigned char *buffer(std::string &data) { return reinterpret_cast<unsigned char *>(data.data()); }

struct Erase {
    std::string &data;
    ~Erase() { OPENSSL_cleanse(data.data(), data.size()); }
};

std::string unhex(std::string_view text) {
    ensure(text.size() % 2 == 0);
    const auto nibble = [](char c) {
        if (c >= '0' && c <= '9')
            return c - '0';
        ensure(c >= 'a' && c <= 'f');
        return c - 'a' + 10;
    };
    std::string result(text.size() / 2, '\0');
    for (std::size_t i = 0; i < result.size(); ++i)
        result[i] = static_cast<char>(16 * nibble(text[i * 2]) + nibble(text[i * 2 + 1]));
    return result;
}

std::string hash(std::string_view data) {
    std::array<unsigned char, 32> output{};
    unsigned int size{};
    ensure(EVP_Digest(data.data(), data.size(), output.data(), &size, EVP_sha256(), nullptr) == 1 &&
           size == output.size());
    std::string result;
    for (const auto c : output) {
        constexpr std::string_view digits = "0123456789abcdef";
        result += digits[c >> 4];
        result += digits[c & 15];
    }
    return result;
}

std::ifstream open_file(const fs::path &path) {
    ensure(fs::is_regular_file(path) && !fs::is_symlink(path) && fs::hard_link_count(path) == 1);
    std::ifstream input(path, std::ios::binary);
    ensure(input.good());
    return input;
}

std::string take(std::ifstream &input, std::size_t size) {
    std::string data(size, '\0');
    input.read(data.data(), static_cast<std::streamsize>(size));
    ensure(input.good());
    return data;
}

std::string small_file(const fs::path &path) {
    auto input = open_file(path);
    const auto size = fs::file_size(path);
    ensure(size > 0 && size <= 8192);
    return take(input, static_cast<std::size_t>(size));
}

std::string read_lease(std::ifstream &input) {
    const auto raw = take(input, 4);
    std::uint32_t size{};
    for (char c : raw)
        size = size * 256U + static_cast<unsigned char>(c);
    ensure(size > 64 && size <= 8192);
    return take(input, size);
}

using Key = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>;
Json verify(const fs::path &pin, std::string_view data, std::string_view prefix) {
    const auto publicKey = small_file(pin);
    ensure(publicKey.size() == 32 && data.size() > 64 && data.substr(64).starts_with(prefix));
    Key key(EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, nullptr, bytes(publicKey), 32),
            EVP_PKEY_free);
    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> context(EVP_MD_CTX_new(),
                                                                    EVP_MD_CTX_free);
    ensure(key && context &&
           EVP_DigestVerifyInit(context.get(), nullptr, nullptr, nullptr, key.get()) == 1 &&
           EVP_DigestVerify(context.get(), bytes(data), 64, bytes(data) + 64, data.size() - 64) ==
               1);
    return Json::parse(data.substr(64 + prefix.size()));
}

std::int64_t timestamp() {
    return std::chrono::duration_cast<Seconds>(std::chrono::system_clock::now().time_since_epoch())
        .count();
}

Json authorize(GuardLease &lease, const std::string &raw) {
    auto grant = verify(home() / "issuer.pub", raw, leasePrefix);
    const auto issued = grant.at("issued").get<std::int64_t>();
    const auto until = grant.at("until").get<std::int64_t>();
    const auto now = timestamp();
    ensure(grant.at("name") == lease.name && grant.at("identity") == lease.identity &&
           grant.at("hash") == lease.digest && grant.at("side") == lease.side &&
           grant.at("version") == lease.version && issued >= lease.issued && issued <= now &&
           now < until && until - issued <= 604800);
    const auto license = grant.at("license").get<std::string>();
    ensure(license.size() == 32 && (lease.license.empty() || license == lease.license));
    if (lease.license.empty() || issued > lease.issued || until < lease.until)
        lease.deadline = Clock::now() + Seconds(until - now);
    lease.license = license;
    lease.issued = issued;
    lease.until = until;
    lease.nextCheck = Clock::now() + Seconds(1);
    return grant;
}

// ROCLIC
Json decrypt(const Json &fields, const Json &grant, const GuardLease &lease) {
    auto path = home() / "identity.der";
#ifndef _WIN32
    ensure((fs::status(path).permissions() & (fs::perms::group_all | fs::perms::others_all)) ==
           fs::perms::none);
#endif
    auto encoded = small_file(path);
    Erase erasePrivate{encoded};
    auto cursor = bytes(encoded);
    Key key(d2i_AutoPrivateKey(nullptr, &cursor, static_cast<long>(encoded.size())), EVP_PKEY_free);
    ensure(key && cursor == bytes(encoded) + encoded.size() &&
           EVP_PKEY_base_id(key.get()) == EVP_PKEY_RSA && EVP_PKEY_bits(key.get()) == 3072);
    const int length = i2d_PUBKEY(key.get(), nullptr);
    ensure(length > 0 && length < 1024);
    std::string publicKey(static_cast<std::size_t>(length), '\0');
    auto output = buffer(publicKey);
    ensure(i2d_PUBKEY(key.get(), &output) == length && hash(publicKey) == lease.identity);
    std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)> context(
        EVP_PKEY_CTX_new(key.get(), nullptr), EVP_PKEY_CTX_free);
    auto *rsa = context.get();
    ensure(rsa && EVP_PKEY_decrypt_init(rsa) > 0 &&
           EVP_PKEY_CTX_set_rsa_padding(rsa, RSA_PKCS1_OAEP_PADDING) > 0 &&
           EVP_PKEY_CTX_set_rsa_oaep_md(rsa, EVP_sha256()) > 0 &&
           EVP_PKEY_CTX_set_rsa_mgf1_md(rsa, EVP_sha256()) > 0);
    const auto sealed = unhex(grant.at("wrapped").get<std::string>());
    std::string secret(384, '\0');
    Erase eraseKey{secret};
    std::size_t size = secret.size();
    ensure(sealed.size() == size &&
           EVP_PKEY_decrypt(rsa, buffer(secret), &size, bytes(sealed), sealed.size()) > 0 &&
           size == 32);

    const auto aad = lease.name + "\n" + lease.version + "\n" + lease.side;
    const auto nonce = unhex(fields.at("nonce").get<std::string>());
    auto cipher = unhex(fields.at("cipher").get_ref<const std::string &>());
    ensure(nonce.size() == 12 && cipher.size() > 16);
    std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)> ctx(EVP_CIPHER_CTX_new(),
                                                                        EVP_CIPHER_CTX_free);
    std::string plain(cipher.size(), '\0');
    Erase erasePlain{plain};
    int count{}, end{};
    ensure(ctx &&
           EVP_DecryptInit_ex(ctx.get(), EVP_aes_256_gcm(), nullptr, bytes(secret), bytes(nonce)) ==
               1 &&
           EVP_DecryptUpdate(ctx.get(), nullptr, &count, bytes(aad),
                             static_cast<int>(aad.size())) == 1 &&
           EVP_DecryptUpdate(ctx.get(), buffer(plain), &count, bytes(cipher),
                             static_cast<int>(cipher.size() - 16)) == 1 &&
           EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_TAG, 16,
                               buffer(cipher) + cipher.size() - 16) == 1 &&
           EVP_DecryptFinal_ex(ctx.get(), buffer(plain) + count, &end) == 1);
    return Json::parse(std::string_view(plain.data(), static_cast<std::size_t>(count + end)));
}
} // namespace

void GuardLease::check(bool force) {
    if (force || Clock::now() >= nextCheck || timestamp() >= until || Clock::now() >= deadline) {
        try {
            auto input = open_file(path);
            const auto raw = read_lease(input);
            authorize(*this, raw);
            if (force) {
                const auto size = fs::file_size(path);
                ensure(size > raw.size() + 4 && size <= maxPackage + raw.size() + 4);
                ensure(hash(take(input, static_cast<std::size_t>(size) - raw.size() - 4)) ==
                       digest);
                ensure(input.peek() == std::char_traits<char>::eof());
            }
        } catch (const std::exception &) {
            throw std::runtime_error("ScriptGuard: authorization changed, invalid or expired");
        }
    }
    ensure(Clock::now() < deadline && timestamp() >= issued && timestamp() < until);
}

std::optional<ProtectedResource> open_protected(const fs::path &directory, const std::string &name,
                                                bool server) {
    const auto path = directory / "scriptguard.vsg";
    if (!fs::exists(fs::symlink_status(path))) {
        const auto root = home(true);
        if (!root.empty() && directory.parent_path() == fs::weakly_canonical(root / "resources"))
            throw std::runtime_error("ScriptGuard: missing protected package in managed root");
        return std::nullopt;
    }
    try {
        ensure(!fs::exists(directory / "resource.json"));
        auto input = open_file(path);
        const auto raw = read_lease(input);
        const auto size = fs::file_size(path);
        ensure(size > raw.size() + 4 && size <= maxPackage + raw.size() + 4);
        auto package = take(input, static_cast<std::size_t>(size) - raw.size() - 4);
        ensure(input.peek() == std::char_traits<char>::eof());
        const auto overridePin = home() / "authors" / (name + ".pub");
        const auto pin =
            fs::exists(fs::symlink_status(overridePin)) ? overridePin : home() / "author.pub";
        const auto fields = verify(pin, package, packagePrefix);
        ProtectedResource result;
        auto &lease = result.lease;
        lease.path = path;
        lease.name = name;
        lease.side = server ? "server" : "client";
        lease.digest = hash(package);
        lease.identity = hash(small_file(home() / "identity.pub"));
        lease.version = fields.at("version").get<std::string>();
        ensure(fields.at("name") == name && fields.at("side") == lease.side);
        const auto grant = authorize(lease, raw);
        const auto payload = decrypt(fields, grant, lease);
        result.manifest = payload.at("manifest").get<std::string>();
        ensure(!result.manifest.empty() && result.manifest.size() <= 4096);
        const auto &files = payload.at("files");
        ensure(files.is_object() && files.size() <= resource_file_count + 2);
        for (const auto &[file, value] : files.items())
            result.files.emplace(file, unhex(value.get_ref<const std::string &>()));
        return result;
    } catch (const std::exception &) {
        throw std::runtime_error("ScriptGuard: cannot verify or decrypt protected resource");
    }
}
} // namespace vimp
// ROCLIC
