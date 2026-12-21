// ROCLIC
#pragma once
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>

namespace vimp {
// One scalar per launch. Zero means the client has no observed RTT.
class WindowsLatency {
  public:
    WindowsLatency() = default;
    WindowsLatency(const WindowsLatency &) = delete;
    WindowsLatency &operator=(const WindowsLatency &) = delete;
    ~WindowsLatency() { reset(); }

    void reset() {
        if (view_)
            UnmapViewOfFile(view_);
        if (mapping_)
            CloseHandle(mapping_);
        view_ = nullptr;
        mapping_ = nullptr;
    }

    std::wstring create() {
        reset();
        const auto key = std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(++next_);
        const auto name = L"Local\\VIMP-rtt-" + key;
        mapping_ = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0,
                                      sizeof(LONG), name.c_str());
        if (!mapping_ || GetLastError() == ERROR_ALREADY_EXISTS) {
            reset();
            throw std::runtime_error("Cannot reserve client metrics");
        }
        map();
        return key;
    }

    // ROCLIC
    void connect(const std::string &key) {
        if (key.empty() || key.size() > 32 || key.find_first_not_of("0123456789-") != key.npos)
            throw std::invalid_argument("Invalid launcher metrics identifier");
        const auto name = L"Local\\VIMP-rtt-" + std::wstring(key.begin(), key.end());
        mapping_ = OpenFileMappingW(FILE_MAP_WRITE, FALSE, name.c_str());
        if (mapping_)
            map();
    }

    void publish(std::optional<double> rtt) {
        if (view_) {
            const LONG value = rtt && *rtt >= 0 && *rtt <= 60000
                ? 1 + static_cast<LONG>(*rtt * 10 + 0.5) : 0;
            InterlockedExchange(view_, value);
        }
    }

    LONG sample() const { return view_ ? InterlockedCompareExchange(view_, 0, 0) : 0; }

  private:
    void map() {
        view_ = static_cast<LONG *>(MapViewOfFile(mapping_, FILE_MAP_WRITE, 0, 0, sizeof(LONG)));
        if (!view_) {
            reset();
            throw std::runtime_error("Cannot share client latency");
        }
    }
    HANDLE mapping_{};
    LONG *view_{};
    std::uint64_t next_ = 0;
};
} // namespace vimp
// ROCLIC
