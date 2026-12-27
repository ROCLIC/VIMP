// ROCLIC
#pragma once
#include "client/console_input.hpp"
#include "engine/resources/ui_exchange.hpp"
#include <array>
#include <iostream>

namespace vimp {
// One inspected resource per local pipe. Dispatch only from the client thread.
class UiChannel {
  public:
    explicit UiChannel(std::string owner) : owner_(std::move(owner)) {
        if (input_.terminal())
            throw std::invalid_argument("The live interface requires a pipe");
    }

    bool poll(ResourceManager &resources, bool active) {
        if (!ready_ && active) {
            write({{"ready", owner_}});
            ready_ = true;
        }
        if (!ready_)
            return true;
        std::array<char, 32> chunk{};
        const auto count = input_.read(chunk);
        for (const auto c : std::span(chunk).first(count)) {
            if (c == '\n') {
                if (!active || rejected_) {
                    write({{"error", active ? "invalid_message" : "unavailable"}});
                } else {
                    try {
                        write(ui_exchange(resources, owner_, line_, sequence_));
                    } catch (const nlohmann::json::exception &) {
                        write({{"error", "invalid_message"}});
                    } catch (const std::invalid_argument &) {
                        write({{"error", "invalid_message"}});
                    }
                }
                line_.clear();
                rejected_ = false;
            } else if (c == '\0' || c == '\r' || line_.size() == 2048 || !active) {
                rejected_ = true;
            } else if (!rejected_) {
                line_.push_back(c);
            }
        }
        return !input_.closed() && std::cout.good();
    }

    // ROCLIC
  private:
    static void write(const nlohmann::json &message) {
        std::cout << message.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace) << std::endl;
    }

    ConsoleInput input_;
    std::string owner_, line_;
    std::uint64_t sequence_ = 1;
    bool ready_ = false, rejected_ = false;
};
} // namespace vimp
// ROCLIC
