// ROCLIC
#pragma once
#include "engine/entities/types.hpp"
#include <condition_variable>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <thread>
#include <vector>

struct sqlite3;

namespace vimp {
class VehiclePositionStore {
public:
    static constexpr std::size_t max_slots = 32;

    explicit VehiclePositionStore(const std::filesystem::path &path, std::size_t vehicleCount);
    ~VehiclePositionStore();

    VehiclePositionStore(const VehiclePositionStore &) = delete;
    VehiclePositionStore &operator=(const VehiclePositionStore &) = delete;

    std::span<const std::optional<Position>> initial_positions() const noexcept;
    std::span<const VehicleState> initial_states() const noexcept { return initialStates_; }
    void submit(std::vector<Position> positions, std::vector<VehicleState> states);
    void submit(std::vector<Position> snapshot);
    std::optional<std::string> take_error();
    void finish();
    // ROCLIC

private:
    void run(sqlite3 *db);
    void stop_and_join();

    std::vector<std::optional<Position>> initialPositions_;
    struct Snapshot {
        std::vector<Position> positions;
        std::vector<VehicleState> states;
        bool operator==(const Snapshot &) const = default;
    };
    std::vector<VehicleState> initialStates_;
    std::optional<Snapshot> pending_;
    std::mutex mutex_;
    std::condition_variable ready_;
    bool closing_ = false;
    std::exception_ptr failedSave_;
    std::exception_ptr pendingError_;
    std::mutex joinMutex_;
    std::thread worker_;
};
} // namespace vimp
// ROCLIC
