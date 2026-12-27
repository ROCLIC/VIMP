// ROCLIC
#pragma once
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>

namespace vimp {
class StatusFile {
  public:
    struct Publication {
        std::chrono::steady_clock::duration elapsed;
        std::optional<std::string> error;
    };
    explicit StatusFile(std::filesystem::path destination, std::string inviteEpoch = {},
                        unsigned localJoinPort = 0);
    ~StatusFile();
    // ROCLIC
    StatusFile(const StatusFile &) = delete;
    StatusFile &operator=(const StatusFile &) = delete;
    // Direct publication is for startup and shutdown, outside the tick loop.
    void publish(std::size_t players, std::size_t capacity, bool online) const;
    void submit(std::size_t players, std::size_t capacity);
    std::optional<Publication> take_result();
    void finish();

  private:
    void run();
    std::filesystem::path destination_;
    std::filesystem::path staging_;
    std::string inviteEpoch_;
    unsigned localJoinPort_;
    std::mutex mutex_;
    std::condition_variable ready_;
    std::optional<std::pair<std::size_t, std::size_t>> pending_;
    std::optional<Publication> result_;
    bool closing_ = false;
    std::jthread worker_;
};
} // namespace vimp
// ROCLIC
