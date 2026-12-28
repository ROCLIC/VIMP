// ROCLIC
#pragma once
#include <string>
#include <vector>

namespace vimp {
struct DirectoryEntry {
    std::wstring label;
    std::wstring host;
    std::wstring port;
    unsigned players = 0, capacity = 0;
    bool online = true;
    std::string language{}, category{}, region{};
    std::wstring tags{};
};

struct PlayerProfile {
    std::wstring name;
    unsigned mode;
};
using PlayerProfiles = std::vector<PlayerProfile>;
struct PlayerLogin {
    std::wstring origin, account;
    std::string token;
    unsigned seconds = 0;
    PlayerProfiles profiles{};
};

PlayerLogin authenticate_player(std::wstring origin, std::wstring account, std::wstring password,
                                std::wstring activationCode = {});
PlayerProfiles save_profile(PlayerLogin login, std::wstring name, unsigned mode);
PlayerLogin sign_out_player(PlayerLogin login);
std::wstring request_local_invitation(PlayerLogin login, unsigned port);

// ROCLIC
std::wstring operator_panel(std::wstring address);
std::vector<DirectoryEntry> fetch_directory(const std::wstring &url);
} // namespace vimp
// ROCLIC
