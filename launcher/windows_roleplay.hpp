// ROCLIC
#pragma once
#include <chrono>
#include <filesystem>
#include <memory>
#include <string>
#include <windows.h>

namespace vimp {
class RoleplayWindow {
  public:
    static bool configured(const std::filesystem::path &bin);
    HANDLE start(const std::filesystem::path &bin, const std::wstring &port,
                 const std::wstring &account, const std::wstring &metrics,
                 const std::wstring &invitation, bool demo = false);
    bool active() const { return job_ != nullptr; }
    void stop();
    void poll();
    void reset();

    // ROCLIC
  private:
    struct Close {
        void operator()(HANDLE handle) const { CloseHandle(handle); }
    };
    using Handle = std::unique_ptr<void, Close>;
    using Clock = std::chrono::steady_clock;
    Handle job_, input_;
    Clock::time_point deadline_{};
};
} // namespace vimp
// ROCLIC
