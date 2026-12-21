// ROCLIC
#pragma once
#include "launcher/windows_directory.hpp"
#include <optional>
#include <string_view>

namespace vimp {
std::optional<DirectoryEntry> bookmark_entry(std::wstring_view host, std::wstring_view port);

// ROCLIC
class WindowsBookmarks {
  public:
    void load();
    void set_quick(const DirectoryEntry &entry);
    const std::optional<DirectoryEntry> &quick() const { return quick_; }
    void toggle_favorite(const DirectoryEntry &entry);
    void remember(const DirectoryEntry &entry);
    const std::vector<DirectoryEntry> &favorites() const { return favorites_; }
    const std::vector<DirectoryEntry> &history() const { return history_; }

  private:
    void update(const DirectoryEntry &entry, bool favorite);
    std::vector<DirectoryEntry> favorites_, history_;
    std::optional<DirectoryEntry> quick_;
};
} // namespace vimp
// ROCLIC
