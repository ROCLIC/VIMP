// ROCLIC
#include "launcher/release.hpp"
#include <charconv>
#include <iostream>
#include <openssl/crypto.h>
#include <openssl/rand.h>
#include <windows.h>
#include <wincrypt.h>

using namespace vimp::release;
namespace {
void save(const fs::path &file, const std::string &bytes) {
    std::ofstream out(file, std::ios::binary | std::ios::noreplace);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.close();
}

struct PrivateBuffer {
    DATA_BLOB data{};
    ~PrivateBuffer() {
        if (data.pbData) {
            SecureZeroMemory(data.pbData, data.cbData);
            LocalFree(data.pbData);
        }
    }
};

Key privateKey(const unsigned char *seed) {
    Key key(EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519, nullptr, seed, 32), EVP_PKEY_free);
    require(key != nullptr, "private key");
    return key;
}

std::string publicKey(const Key &key) {
    std::string pub(32, '\0');
    auto size = pub.size();
    require(EVP_PKEY_get_raw_public_key(key.get(), reinterpret_cast<unsigned char *>(pub.data()),
                                        &size) == 1 && size == pub.size(), "public key");
    return pub;
}

void initialize(const fs::path &folder) {
    struct Seed {
        std::array<unsigned char, 32> bytes{};
        ~Seed() { OPENSSL_cleanse(bytes.data(), bytes.size()); }
    } seed;
    require(RAND_priv_bytes(seed.bytes.data(), 32) == 1, "entropy");
    DATA_BLOB clear{32, seed.bytes.data()};
    PrivateBuffer encrypted;
    require(CryptProtectData(&clear, L"VIMP release key", nullptr, nullptr, nullptr,
                             CRYPTPROTECT_UI_FORBIDDEN, &encrypted.data) != FALSE, "protect key");
    require(fs::create_directory(folder), "use a new key directory");
    save(folder / "release.dpapi", std::string(reinterpret_cast<char *>(encrypted.data.pbData),
                                               encrypted.data.cbData));
    save(folder / "update.pub", publicKey(privateKey(seed.bytes.data())));
}

Key protectedKey(const fs::path &folder) {
    auto bytes = read(folder / "release.dpapi", 8192);
    DATA_BLOB encrypted{static_cast<DWORD>(bytes.size()), reinterpret_cast<BYTE *>(bytes.data())};
    PrivateBuffer clear;
    require(CryptUnprotectData(&encrypted, nullptr, nullptr, nullptr, nullptr,
                               CRYPTPROTECT_UI_FORBIDDEN, &clear.data) != FALSE &&
            clear.data.cbData == 32, "unlock key");
    auto key = privateKey(clear.data.pbData);
    require(publicKey(key) == read(folder / "update.pub", 32), "key pair mismatch");
    return key;
}

// ROCLIC
void verify(const fs::path &channel, const fs::path &pin, std::uint64_t serial) {
    const auto pub = read(pin, 32);
    require(!fs::equivalent(channel / "update.pub", pin), "use a separate trusted public key");
    require(read(channel / "update.pub", 32) == pub, "untrusted channel key");
    const auto manifest = checked(read(channel / "release.vimp", 4096), pub);
    require(manifest.at("serial") == serial, "unexpected serial");
    for (auto name : names) {
        const auto &info = manifest.at("files").at(name);
        auto file = channel / name;
        regular(file);
        require(fs::file_size(file) == info.at("size") && digest(file) == info.at("sha256").get<std::string>(),
                "executable mismatch");
    }
    for (const auto &entry : fs::directory_iterator(channel)) {
        auto name = entry.path().filename();
        require(name == "release.vimp" || name == "update.pub" || name == names[0] ||
                name == names[1], "unexpected channel content");
    }
}
}

int main(int argc, char **argv) {
    try {
        const std::string_view action = argc > 1 ? argv[1] : "";
        if (action == "--init-protected" && argc == 3) {
            initialize(argv[2]);
            return 0;
        }
        const bool secure = action == "--sign-protected";
        const bool verifyOnly = action == "--verify";
        require(argc == (secure ? 6 : 5),
                "usage: vimp-release SERIAL BIN_DIR SEED_FILE NEW_CHANNEL_DIR | "
                "--init-protected NEW_KEY_DIR | --sign-protected SERIAL BIN_DIR KEY_DIR NEW_CHANNEL_DIR | "
                "--verify SERIAL CHANNEL_DIR TRUSTED_PUBLIC_KEY");
        std::uint64_t serial{};
        std::string_view value(argv[secure || verifyOnly ? 2 : 1]);
        const auto end = value.data() + value.size();
        auto parsed = std::from_chars(value.data(), end, serial);
        require(parsed.ec == std::errc{} && parsed.ptr == end && serial > 0, "serial");
        if (verifyOnly) {
            verify(argv[3], argv[4], serial);
            return 0;
        }
        fs::path source(argv[secure ? 3 : 2]), output(argv[secure ? 5 : 4]);
        Key key(nullptr, EVP_PKEY_free);
        if (secure) {
            key = protectedKey(argv[4]);
        } else {
            auto seed = read(argv[3], 32);
            require(seed.size() == 32, "seed length");
            key.reset(EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519, nullptr,
                reinterpret_cast<const unsigned char *>(seed.data()), seed.size()));
            OPENSSL_cleanse(seed.data(), seed.size());
        }
        require(fs::create_directory(output), "use a new channel directory");
        Json files;
        for (auto name : names) {
            auto file = output / name;
            regular(source / name);
            require(fs::file_size(source / name) <= limit, "size");
            fs::copy_file(source / name, file);
            files[name] = {{"sha256", digest(file)}, {"size", fs::file_size(file)}};
        }
        const std::string data = prefix + Json{{"serial", serial}, {"files", files}}.dump();
        Context context(EVP_MD_CTX_new(), EVP_MD_CTX_free);
        std::string pub(32, '\0'), signature(64, '\0');
        auto keySize = pub.size(), size = signature.size();
        require(key && context && EVP_PKEY_get_raw_public_key(key.get(),
                    reinterpret_cast<unsigned char *>(pub.data()), &keySize) == 1 &&
                    keySize == pub.size() &&
                    EVP_DigestSignInit(context.get(), nullptr, nullptr, nullptr, key.get()) == 1 &&
                    EVP_DigestSign(context.get(), reinterpret_cast<unsigned char *>(signature.data()),
                        &size, reinterpret_cast<const unsigned char *>(data.data()), data.size()) == 1 &&
                    size == signature.size(), "signature");
        save(output / "update.pub", pub);
        save(output / "release.vimp", signature + data);
        if (secure)
            verify(output, fs::path(argv[4]) / "update.pub", serial);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
// ROCLIC
