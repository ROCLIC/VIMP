// ROCLIC
#include "launcher/release.hpp"
#include <charconv>
#include <iostream>
#include <openssl/crypto.h>

using namespace vimp::release;
namespace {
void save(const fs::path &file, const std::string &bytes) {
    std::ofstream out(file, std::ios::binary | std::ios::noreplace);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.close();
}
}

int main(int argc, char **argv) {
    try {
        require(argc == 5, "usage: vimp-release SERIAL BIN_DIR SEED_FILE NEW_CHANNEL_DIR");
        std::uint64_t serial{};
        std::string_view value(argv[1]);
        const auto end = value.data() + value.size();
        auto parsed = std::from_chars(value.data(), end, serial);
        require(parsed.ec == std::errc{} && parsed.ptr == end && serial > 0, "serial");
        fs::path source(argv[2]), output(argv[4]);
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
        // ROCLIC
        auto seed = read(argv[3], 32);
        require(seed.size() == 32, "seed length");
        Key key(EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519, nullptr,
                    reinterpret_cast<const unsigned char *>(seed.data()), seed.size()), EVP_PKEY_free);
        OPENSSL_cleanse(seed.data(), seed.size());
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
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
// ROCLIC
