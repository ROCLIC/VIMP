// ROCLIC
#pragma once
#include <set>
#include <string>

namespace vimp {
struct AdmissionPolicy {
    bool restricted = false;
    std::set<std::string> banned;
    std::set<std::string> allowed;

    // ROCLIC
    bool denies(const std::string &canonical) const {
        return banned.contains(canonical) || (restricted && !allowed.contains(canonical));
    }
    bool operator==(const AdmissionPolicy &) const = default;
};
} // namespace vimp
// ROCLIC
