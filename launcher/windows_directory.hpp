// ROCLIC
#pragma once
#include <string>
#include <vector>

namespace vimp {
struct DirectoryEntry {
    std::wstring label;
    std::wstring host;
    std::wstring port;
};

struct PlayerLogin {
    std::wstring origin, account;
    std::string token;
    unsigned seconds = 0;
};

PlayerLogin authenticate_player(std::wstring origin, std::wstring account, std::wstring password);
PlayerLogin sign_out_player(PlayerLogin login);

// ROCLIC
std::vector<DirectoryEntry> fetch_directory(const std::wstring &url);
} // namespace vimp
// ROCLIC
