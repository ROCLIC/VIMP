// ROCLIC
#pragma once
#include "server/server.hpp"
#include "engine/core/process_usage.hpp"
#include "engine/resources/resource_manager.hpp"
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <nlohmann/json.hpp>
#include <optional>
#include <thread>

namespace vimp {
// Only available under a supervisor lease. The worker owns filesystem I/O,
// and only the engine thread can observe or change application state.
class PanelBridge {
    using Json = nlohmann::json;
    using Time = std::chrono::steady_clock;
    struct Frame {
        std::vector<PlayerSession> roster;
        std::vector<ResourceMetrics> resources;
        std::uint64_t sequence{};
        bool accepted{};
        std::uint64_t received{}, sentBytes{};
        double interval{};
    };
    std::filesystem::path directory_;
    std::mutex lock_;
    std::condition_variable frameReady_;
    std::optional<Json> request_;
    std::optional<Frame> frame_;
    Time::time_point next_{};
    std::uint64_t sequence_{};
    bool accepted_{};
    Time::time_point previous_{Time::now()};
    std::uint64_t received_{}, sentBytes_{};
    std::jthread worker_;

    void publish(const Frame &frame, CpuMeter &meter) const {
        const auto usage = process_usage();
        const auto cores = meter.observe(Time::now(), usage.cpuMs);
        Json metrics{{"interval_s", frame.interval}, {"messages", frame.received},
                     {"world_bytes", frame.sentBytes}};
        if (cores)
            metrics["cpu_cores"] = *cores;
        if (usage.resident)
            metrics["rss_bytes"] = usage.resident;
        if (usage.peakResidentBytes)
            metrics["peak_rss_bytes"] = *usage.peakResidentBytes;
        Json players = Json::array();
        for (const auto &player : frame.roster) {
            Json row{{"session", player.id}, {"name", player.name}};
            if (player.pingMs)
                row["ping_ms"] = *player.pingMs;
            players.push_back(std::move(row));
        }
        Json resources = Json::array();
        for (const auto &item : frame.resources) {
            resources.push_back({{"name", item.name}, {"active", item.active},
                                 {"version", item.version}, {"dependencies", item.dependencies},
                                 {"heap_bytes", item.heap.bytes}, {"failed", !item.failure.empty()}});
        }
        auto staging = directory_ / "panel.pending";
        std::ofstream out(staging, std::ios::binary | std::ios::trunc);
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out << Json{{"sequence", frame.sequence}, {"accepted", frame.accepted},
                    {"metrics", std::move(metrics)},
                    {"resources", std::move(resources)}, {"roster", std::move(players)}}.dump();
        out.close();
        std::filesystem::rename(staging, directory_ / "panel.json");
    }

    void exchange(std::stop_token stop) {
        CpuMeter meter;
        std::uint64_t latest = 0;
        const auto path = directory_ / "request.json";
        while (!stop.stop_requested()) {
            std::optional<Frame> frame;
            {
                const std::lock_guard guard(lock_);
                frame = std::exchange(frame_, {});
            }
            if (frame) {
                try {
                    publish(*frame, meter);
                } catch (const std::exception &) {
                    // The next sample retries publication including the last acknowledgement.
                }
            }
            // ROCLIC
            try {
                if (std::filesystem::is_regular_file(std::filesystem::symlink_status(path)) &&
                    std::filesystem::file_size(path) <= 1024) {
                    std::ifstream in(path, std::ios::binary);
                    std::string data(1025, '\0');
                    in.read(data.data(), static_cast<std::streamsize>(data.size()));
                    const auto size = in.gcount();
                    const bool complete = in.eof() && size > 0;
                    // Release the Windows file handle before parsing or acknowledging.
                    in.close();
                    if (complete) {
                        data.resize(static_cast<std::size_t>(size));
                        auto message = Json::parse(data, nullptr, false);
                        if (message.is_object() && message.contains("sequence") &&
                            message.at("sequence").is_number_unsigned()) {
                            auto seq = message.at("sequence").get<std::uint64_t>();
                            const std::lock_guard guard(lock_);
                            if (seq > latest && !request_) {
                                latest = seq;
                                request_ = std::move(message);
                            }
                        }
                    }
                }
            } catch (const std::exception &) {
                // The supervisor may be replacing its bounded request file.
            }
            // Poll the request file on idle intervals, but publish a pending acknowledgement immediately.
            std::unique_lock guard(lock_);
            frameReady_.wait_for(guard, std::chrono::milliseconds(50), [this] { return frame_.has_value(); });
        }
    }

  public:
    explicit PanelBridge(std::filesystem::path directory)
        : directory_(std::move(directory)), worker_([this](std::stop_token stop) { exchange(stop); }) {}

    void poll(Server &server, ResourceManager &resources) {
        std::optional<Json> message;
        {
            const std::lock_guard guard(lock_);
            message = std::exchange(request_, {});
        }
        const auto now = Time::now();
        if (!message && now < next_)
            return;
        if (message) {
            const auto &command = *message;
            sequence_ = command.at("sequence").get<std::uint64_t>();
            accepted_ = command.size() == 3 && command.contains("action") &&
                        command.at("action") == "kick" && command.contains("session") &&
                        command.at("session").is_number_unsigned() &&
                        server.dismiss(command.at("session").get<std::uint64_t>());
            if (command.size() == 4 && command.contains("action") && command.at("action") == "command" &&
                command.contains("name") && command.at("name").is_string() &&
                command.contains("argument") && command.at("argument").is_string()) {
                accepted_ = resources.queue_command(command.at("name").get<std::string>(),
                                                     command.at("argument").get<std::string>());
            }
            if (command.size() == 3 && command.contains("resource") &&
                command.at("resource").is_string() && command.contains("action")) {
                const auto name = command.at("resource").get<std::string>();
                const auto &action = command.at("action");
                const auto active = resources.active_resources();
                const bool running = std::ranges::find(active, name) != active.end();
                try {
                    if (action == "stop")
                        accepted_ = resources.stop_resource(name);
                    else if ((action == "restart" && running) || (action == "start" && !running)) {
                        resources.restart_resource(name);
                        accepted_ = true;
                    }
                } catch (const std::exception &) {
                    accepted_ = false;
                }
            }
        }
        next_ = now + std::chrono::milliseconds(500);
        const auto roster = server.player_roster().sessions;
        const auto &stats = server.stats();
        Frame sample{{roster.begin(), roster.end()}, resources.resource_metrics(), sequence_, accepted_,
                     stats.receivedMessages - received_, stats.worldFragmentBytes - sentBytes_,
                     std::chrono::duration<double>(now - previous_).count()};
        received_ = stats.receivedMessages;
        sentBytes_ = stats.worldFragmentBytes;
        previous_ = now;
        {
            const std::lock_guard guard(lock_);
            frame_ = std::move(sample);
        }
        frameReady_.notify_one();
    }
};
} // namespace vimp
// ROCLIC
