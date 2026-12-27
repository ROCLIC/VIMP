// ROCLIC
#include "server/join_tickets.hpp"
#include "engine/protocol/protocol.hpp"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <fstream>
#include <openssl/crypto.h>
#include <openssl/hmac.h>
#include <openssl/rand.h>
#include <span>
#include <stdexcept>

namespace vimp {
namespace {
constexpr std::size_t expiry_length = 16;
constexpr std::size_t nonce_length = 32;
constexpr std::uint64_t max_age = 300;
constexpr std::size_t max_tickets = 4096;

std::string hex(std::span<const unsigned char> bytes) {
    constexpr std::string_view digits = "0123456789abcdef";
    std::string result;
    result.reserve(bytes.size() * 2);
    for (const auto byte : bytes) {
        result.push_back(digits[byte >> 4]);
        result.push_back(digits[byte & 0x0f]);
    }
    return result;
}
} // namespace

JoinTickets::JoinTickets(const std::filesystem::path &keyFile) {
    if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(keyFile)) ||
        std::filesystem::hard_link_count(keyFile) != 1)
        throw std::runtime_error("Expected a join key file");
#ifndef _WIN32
    using Permissions = std::filesystem::perms;
    const auto exposure = Permissions::group_all | Permissions::others_all;
    if ((std::filesystem::status(keyFile).permissions() & exposure) != Permissions::none)
        throw std::runtime_error("Join key must be private to the owner");
#endif
    std::array<unsigned char, 16> epoch{};
    if (RAND_bytes(epoch.data(), static_cast<int>(epoch.size())) != 1)
        throw std::runtime_error("Cannot initialize join invitations");
    epoch_ = hex(epoch);

    std::ifstream input(keyFile, std::ios::binary);
    std::array<char, 67> buffer{};
    input.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    auto encoded = std::string_view(buffer.data(), static_cast<std::size_t>(input.gcount()));
    if (encoded.ends_with("\r\n"))
        encoded.remove_suffix(2);
    else if (encoded.ends_with('\n'))
        encoded.remove_suffix(1);
    std::array<unsigned char, 32> candidate{};
    bool valid = !input.bad() && encoded.size() == candidate.size() * 2;
    if (valid) {
        for (std::size_t index = 0; index < candidate.size(); ++index) {
            const auto *begin = encoded.data() + index * 2;
            const auto [end, error] = std::from_chars(begin, begin + 2, candidate[index], 16);
            valid = valid && error == std::errc{} && end == begin + 2;
        }
    }
    if (valid)
        key_ = candidate;
    OPENSSL_cleanse(candidate.data(), candidate.size());
    OPENSSL_cleanse(buffer.data(), buffer.size());
    if (!valid)
        throw std::invalid_argument("Join key must be 64 hexadecimal characters");
}

JoinTickets::~JoinTickets() { OPENSSL_cleanse(key_.data(), key_.size()); }

// ROCLIC
bool JoinTickets::accept(std::string_view name, std::string_view ticket, std::uint32_t &accountId) {
    accountId = 0;
    if (!protocol::valid_join_ticket(ticket))
        return false;
    const auto sampled =
        static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::seconds>(
                                       std::chrono::system_clock::now().time_since_epoch())
                                       .count());
    lastSeen_ = std::max(lastSeen_, sampled);
    const auto current = lastSeen_;
    std::uint64_t expiry = 0;
    const auto [end, error] =
        std::from_chars(ticket.data(), ticket.data() + expiry_length, expiry, 16);
    if (error != std::errc{} || end != ticket.data() + expiry_length || expiry <= current ||
        expiry - current > max_age)
        return false;
    const auto payload = ticket.substr(0, expiry_length + nonce_length);
    const auto verify = [&](std::string_view domain) {
        std::string message(domain);
        message.append("\n").append(epoch_).append("\n").append(name).append("\n").append(payload);
        std::array<unsigned char, 32> digest{};
        unsigned int length = 0;
        if (!HMAC(EVP_sha256(), key_.data(), static_cast<int>(key_.size()),
                  reinterpret_cast<const unsigned char *>(message.data()), message.size(),
                  digest.data(), &length) || length != digest.size())
            return false;
        const auto expected = hex(digest);
        return CRYPTO_memcmp(expected.data(), ticket.data() + payload.size(), expected.size()) == 0;
    };
    std::uint32_t bound = 0;
    if (!verify("VIMP-JOIN-1")) {
        if (!verify("VIMP-ACCOUNT-1"))
            return false;
        const auto *first = payload.data() + expiry_length;
        const auto parsed = std::from_chars(first, first + 8, bound, 16);
        if (parsed.ec != std::errc{} || parsed.ptr != first + 8 || !bound || bound > 2147483647U)
            return false;
    }

    std::erase_if(used_, [current](const auto &entry) { return entry.second <= current; });
    if (used_.size() >= max_tickets)
        return false;
    if (!used_.emplace(std::string(payload.substr(expiry_length)), expiry).second)
        return false;
    accountId = bound;
    return true;
}
} // namespace vimp
// ROCLIC
