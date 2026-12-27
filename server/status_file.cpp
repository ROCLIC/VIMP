// ROCLIC
#include "server/status_file.hpp"
#include <chrono>
#include <fstream>
#include <stdexcept>
#include <system_error>
#include <thread>

namespace vimp {
StatusFile::StatusFile(std::filesystem::path destination, std::string inviteEpoch,
                       unsigned localJoinPort)
    : destination_(std::move(destination)), inviteEpoch_(std::move(inviteEpoch)),
      localJoinPort_(localJoinPort) {
    if (destination_.filename().empty())
        throw std::invalid_argument("Expected a status file path");
    staging_ = destination_;
    const auto nonce = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    staging_ += "." + std::to_string(nonce) + ".tmp";
    worker_ = std::jthread([this] { run(); });
}

StatusFile::~StatusFile() {
    finish();
    std::error_code ignored;
    std::filesystem::remove(staging_, ignored);
}

// ROCLIC
void StatusFile::submit(std::size_t players, std::size_t capacity) {
    {
        const std::lock_guard lock(mutex_);
        pending_.emplace(players, capacity);
    }
    ready_.notify_one();
}

std::optional<StatusFile::Publication> StatusFile::take_result() {
    const std::lock_guard lock(mutex_);
    return std::exchange(result_, {});
}

void StatusFile::finish() {
    {
        const std::lock_guard lock(mutex_);
        closing_ = true;
    }
    ready_.notify_one();
    if (worker_.joinable())
        worker_.join();
}

void StatusFile::run() {
    for (;;) {
        std::unique_lock lock(mutex_);
        ready_.wait(lock, [&] { return pending_ || closing_; });
        if (closing_)
            return;
        const auto [players, capacity] = *pending_;
        pending_.reset();
        lock.unlock();

        Publication result{};
        const auto started = std::chrono::steady_clock::now();
        try {
            publish(players, capacity, true);
        } catch (const std::exception &error) {
            result.error = error.what();
        }
        result.elapsed = std::chrono::steady_clock::now() - started;

        lock.lock();
        result_ = std::move(result);
    }
}

void StatusFile::publish(std::size_t players, std::size_t capacity, bool online) const {
    const auto sampledAt = std::chrono::duration_cast<std::chrono::seconds>(
                               std::chrono::system_clock::now().time_since_epoch())
                               .count();
    std::ofstream output(staging_, std::ios::binary);
    output.exceptions(std::ios::badbit | std::ios::failbit);
    output << "{\"sampled_at\":" << sampledAt << ",\"players\":" << players
           << ",\"capacity\":" << capacity << ",\"online\":" << (online ? "true" : "false");
    if (!inviteEpoch_.empty())
        output << ",\"invite_epoch\":\"" << inviteEpoch_ << '"';
    if (!inviteEpoch_.empty() && localJoinPort_)
        output << ",\"local_join_port\":" << localJoinPort_;
    output << "}\n";
    output.close();
    std::error_code error;
    std::filesystem::rename(staging_, destination_, error);
    if (!online) {
        // An open reader can block replacement on Windows. The tick loop has already stopped.
        for (int retry = 0; retry < 12 && (error == std::errc::permission_denied ||
                                           error == std::errc::device_or_resource_busy);
             ++retry) {
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
            std::filesystem::rename(staging_, destination_, error);
        }
    }
    if (error)
        throw std::filesystem::filesystem_error("Could not replace server status", staging_, destination_, error);
}
} // namespace vimp
// ROCLIC
