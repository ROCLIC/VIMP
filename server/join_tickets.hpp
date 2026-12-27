// ROCLIC
#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>

namespace vimp {
class JoinTickets {
  public:
    explicit JoinTickets(const std::filesystem::path &keyFile);
    ~JoinTickets();
    JoinTickets(const JoinTickets &) = delete;
    JoinTickets &operator=(const JoinTickets &) = delete;
    // ROCLIC
    const std::string &epoch() const { return epoch_; }
    bool accept(std::string_view name, std::string_view ticket, std::uint32_t &accountId);

  private:
    std::array<unsigned char, 32> key_{};
    std::string epoch_;
    std::unordered_map<std::string, std::uint64_t> used_;
    std::uint64_t lastSeen_ = 0;
};
} // namespace vimp
// ROCLIC
