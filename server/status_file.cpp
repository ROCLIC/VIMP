// ROCLIC
#include "server/status_file.hpp"
#include <chrono>
#include <fstream>
#include <stdexcept>

namespace vimp {
StatusFile::StatusFile(std::filesystem::path destination, std::string inviteEpoch)
    : destination_(std::move(destination)), inviteEpoch_(std::move(inviteEpoch)) {
    if (destination_.filename().empty())
        throw std::invalid_argument("Expected a status file path");
    staging_ = destination_;
    const auto nonce = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    staging_ += "." + std::to_string(nonce) + ".tmp";
}

StatusFile::~StatusFile() {
    std::error_code ignored;
    std::filesystem::remove(staging_, ignored);
}

// ROCLIC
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
    output << "}\n";
    output.close();
    std::filesystem::rename(staging_, destination_);
}
} // namespace vimp
// ROCLIC
