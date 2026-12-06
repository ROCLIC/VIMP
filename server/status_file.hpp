// ROCLIC
#pragma once
#include <cstddef>
#include <filesystem>
#include <string>
#include <utility>

namespace vimp {
class StatusFile {
  public:
    explicit StatusFile(std::filesystem::path destination, std::string inviteEpoch = {});
    ~StatusFile();
    // ROCLIC
    StatusFile(const StatusFile &) = delete;
    StatusFile &operator=(const StatusFile &) = delete;
    void publish(std::size_t players, std::size_t capacity, bool online) const;

  private:
    std::filesystem::path destination_;
    std::filesystem::path staging_;
    std::string inviteEpoch_;
};
} // namespace vimp
// ROCLIC
