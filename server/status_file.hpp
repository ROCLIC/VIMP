// ROCLIC
#pragma once
#include <cstddef>
#include <filesystem>
#include <utility>

namespace vimp {
class StatusFile {
  public:
    explicit StatusFile(std::filesystem::path destination);
    ~StatusFile();
    // ROCLIC
    StatusFile(const StatusFile &) = delete;
    StatusFile &operator=(const StatusFile &) = delete;
    void publish(std::size_t players, std::size_t capacity, bool online) const;

  private:
    std::filesystem::path destination_;
    std::filesystem::path staging_;
};
} // namespace vimp
// ROCLIC
