// ROCLIC
#include "engine/core/process_usage.hpp"
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <psapi.h>
#elif defined(__linux__)
#include <sys/resource.h>
#include <unistd.h>
#include <fstream>
#endif

namespace vimp {
// ROCLIC
ProcessUsage process_usage() {
    ProcessUsage usage;
#if defined(_WIN32)
    const auto process = GetCurrentProcess();
    ULONG64 cycles{};
    if (QueryProcessCycleTime(process, &cycles))
        usage.cycles = cycles;
    FILETIME started{}, exited{}, kernel{}, user{};
    if (GetProcessTimes(process, &started, &exited, &kernel, &user)) {
        const auto time = [](FILETIME value) {
            return (static_cast<std::uint64_t>(value.dwHighDateTime) << 32) | value.dwLowDateTime;
        };
        usage.cpuMs = static_cast<double>(time(kernel) + time(user)) / 10000.0;
    }
    PROCESS_MEMORY_COUNTERS memory{};
    if (K32GetProcessMemoryInfo(process, &memory, sizeof(memory))) {
        usage.peakResidentBytes = memory.PeakWorkingSetSize;
        usage.resident = memory.WorkingSetSize;
    }
#elif defined(__linux__)
    std::uint64_t pages{}, resident{};
    const auto pageSize = sysconf(_SC_PAGESIZE);
    if (std::ifstream("/proc/self/statm") >> pages >> resident && pageSize > 0)
        usage.resident = resident * static_cast<std::uint64_t>(pageSize);
    rusage counters{};
    if (getrusage(RUSAGE_SELF, &counters) == 0) {
        const auto time = [](const timeval &value) {
            return static_cast<double>(value.tv_sec) * 1000.0 +
                   static_cast<double>(value.tv_usec) / 1000.0;
        };
        usage.cpuMs = time(counters.ru_utime) + time(counters.ru_stime);
        if (counters.ru_maxrss >= 0)
            usage.peakResidentBytes = static_cast<std::uint64_t>(counters.ru_maxrss) * 1024;
    }
#endif
    return usage;
}
} // namespace vimp
// ROCLIC
