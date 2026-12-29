// ROCLIC
#include "launcher/windows_bookmarks.hpp"
#include "engine/core/config.hpp"
#include <algorithm>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <windows.h>

namespace vimp {
namespace {
constexpr std::size_t max_entries = 20;
struct Bookmarks {
    std::vector<DirectoryEntry> favorites, history, quick;
    WindowsBookmarks::Preferences choices{};
    int publicRetries{};
};

bool same_endpoint(const DirectoryEntry &left, const DirectoryEntry &right) {
    return left.host == right.host && left.port == right.port;
}

std::filesystem::path settings_file() {
    const auto size = GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);
    if (!size || size > 32768)
        throw std::runtime_error("Local application data directory is unavailable");
    std::wstring folder(size, L'\0');
    const auto length = GetEnvironmentVariableW(L"LOCALAPPDATA", folder.data(), size);
    if (!length || length >= size)
        throw std::runtime_error("Local application data directory is unavailable");
    folder.resize(length);
    return std::filesystem::path(folder) / L"VIMP" / L"launcher-servers.json";
}

class SaveLock {
  public:
    SaveLock() {
        mutex_ = CreateMutexW(nullptr, FALSE, L"Local\\VIMP.Launcher.Servers");
        const auto state = mutex_ ? WaitForSingleObject(mutex_, 500) : WAIT_FAILED;
        if (state != WAIT_OBJECT_0 && state != WAIT_ABANDONED) {
            if (mutex_)
                CloseHandle(mutex_);
            throw std::runtime_error("Launcher settings are busy");
        }
    }
    ~SaveLock() {
        ReleaseMutex(mutex_);
        CloseHandle(mutex_);
    }
    SaveLock(const SaveLock &) = delete;
    SaveLock &operator=(const SaveLock &) = delete;

  private:
    HANDLE mutex_{};
};

std::vector<DirectoryEntry> read_entries(const nlohmann::json &values) {
    if (!values.is_array() || values.size() > max_entries)
        throw std::runtime_error("Invalid launcher server list");
    std::vector<DirectoryEntry> entries;
    for (const auto &value : values) {
        const auto host = value.at("host").get<std::string>();
        const auto port = value.at("port").get<std::string>();
        if (host.size() > 15 || port.size() > 5)
            throw std::runtime_error("Invalid saved server endpoint");
        auto entry = bookmark_entry(std::wstring(host.begin(), host.end()),
                                    std::wstring(port.begin(), port.end()));
        if (!entry || std::ranges::any_of(entries, [&](const auto &existing) {
                return same_endpoint(existing, *entry);
            }))
            throw std::runtime_error("Invalid or duplicate saved server endpoint");
        entries.push_back(std::move(*entry));
    }
    return entries;
}

Bookmarks read_settings(const std::filesystem::path &file) {
    if (!std::filesystem::exists(file))
        return {};
    std::ifstream input(file, std::ios::binary);
    std::string text(8193, '\0');
    input.read(text.data(), static_cast<std::streamsize>(text.size()));
    if (input.bad() || input.gcount() < 1 || input.gcount() > 8192)
        throw std::runtime_error("Invalid launcher settings file size");
    text.resize(static_cast<std::size_t>(input.gcount()));
    const auto parsed = nlohmann::json::parse(text, [](int depth, auto, auto &) {
        if (depth > 4)
            throw std::invalid_argument("Launcher settings are nested too deeply");
        return true;
    });
    if (parsed.at("version") != 1)
        throw std::runtime_error("Unsupported launcher settings version");
    auto quick = read_entries(parsed.value("quick", nlohmann::json::array()));
    if (quick.size() > 1)
        throw std::runtime_error("Invalid Quick Join target");
    Bookmarks result{read_entries(parsed.at("favorites")), read_entries(parsed.at("history")), std::move(quick)};
    if (const auto value = parsed.find("publicRetries"); value != parsed.end() &&
        value->is_number_unsigned() && value->get<std::uint64_t>() <= 5)
        result.publicRetries = value->get<int>();
    if (parsed.contains("choices")) {
        const auto &values = parsed.at("choices");
        constexpr std::array maxima{2, 3, 5, 3};
        if (values.is_array() && values.size() == maxima.size()) {
            for (std::size_t i = 0; i < maxima.size(); ++i) {
                if (values[i].is_number_integer() && values[i] >= 0 && values[i] <= maxima[i])
                    result.choices[i] = values[i].get<int>();
            }
        }
    }
    return result;
}

nlohmann::json write_entries(const std::vector<DirectoryEntry> &entries) {
    auto result = nlohmann::json::array();
    for (const auto &entry : entries) {
        result.push_back({{"host", std::string(entry.host.begin(), entry.host.end())},
                          {"port", std::string(entry.port.begin(), entry.port.end())}});
    }
    return result;
}

// ROCLIC
void write_settings(const std::filesystem::path &file, const Bookmarks &settings) {
    std::filesystem::create_directories(file.parent_path());
    const nlohmann::json data{{"version", 1}, {"choices", settings.choices}, {"quick", write_entries(settings.quick)},
                              {"publicRetries", settings.publicRetries},
                              {"favorites", write_entries(settings.favorites)},
                              {"history", write_entries(settings.history)}};
    const auto bytes = data.dump(2) + '\n';
    if (bytes.size() > 8192)
        throw std::runtime_error("Launcher settings exceed the read limit");

    // Create exclusively so a recycled process ID never truncates an interrupted save.
    const auto prefix = file.wstring() + L"." + std::to_wstring(GetCurrentProcessId());
    for (unsigned attempt = 0; attempt < 32; ++attempt) {
        const auto temporary = prefix + (attempt ? L"." + std::to_wstring(attempt) : L"") + L".tmp";
        const auto output = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                        FILE_ATTRIBUTE_NORMAL, nullptr);
        if (output == INVALID_HANDLE_VALUE) {
            if (GetLastError() == ERROR_FILE_EXISTS)
                continue;
            throw std::runtime_error("Could not create launcher settings");
        }
        DWORD written{};
        const auto size = static_cast<DWORD>(bytes.size());
        const bool saved = WriteFile(output, bytes.data(), size, &written, nullptr) &&
                           written == size && FlushFileBuffers(output);
        const bool closed = CloseHandle(output) != FALSE;
        if (saved && closed && MoveFileExW(temporary.c_str(), file.c_str(),
                                           MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            return;
        DeleteFileW(temporary.c_str());
        throw std::runtime_error("Could not commit launcher settings");
    }
    throw std::runtime_error("No free launcher settings temporary file");
}
} // namespace

std::optional<DirectoryEntry> bookmark_entry(std::wstring_view host, std::wstring_view port) {
    if (host.empty() || host.size() > 15 || port.empty() || port.size() > 5 ||
        !std::ranges::all_of(host,
                             [](wchar_t c) { return c == L'.' || (c >= L'0' && c <= L'9'); }) ||
        !std::ranges::all_of(port, [](wchar_t c) { return c >= L'0' && c <= L'9'; }))
        return std::nullopt;
    const std::string ipv4(host.begin(), host.end()), portText(port.begin(), port.end());
    unsigned number = 0;
    const auto [end, error] =
        std::from_chars(portText.data(), portText.data() + portText.size(), number);
    if (!is_ipv4(ipv4) || error != std::errc{} || end != portText.data() + portText.size() ||
        number == 0 || number > 65535)
        return std::nullopt;
    const auto canonicalPort = std::to_wstring(number);
    return DirectoryEntry{std::wstring(host) + L":" + canonicalPort, std::wstring(host),
                          canonicalPort};
}

void WindowsBookmarks::load() {
    auto saved = read_settings(settings_file());
    preferences_ = saved.choices;
    publicRetries_ = saved.publicRetries;
    favorites_ = std::move(saved.favorites);
    history_ = std::move(saved.history);
    quick_ = saved.quick.empty() ? std::optional<DirectoryEntry>{} : saved.quick.front();
}

void WindowsBookmarks::save_public_retries(int retries) {
    if (retries < 0 || retries > 5)
        throw std::invalid_argument("Invalid public retry count");
    const SaveLock lock;
    const auto file = settings_file();
    auto saved = read_settings(file);
    saved.publicRetries = retries;
    write_settings(file, saved);
    publicRetries_ = retries;
}

void WindowsBookmarks::save_preferences(const Preferences &choices) {
    const SaveLock lock;
    const auto file = settings_file();
    auto saved = read_settings(file);
    saved.choices = choices;
    write_settings(file, saved);
    preferences_ = choices;
}

void WindowsBookmarks::set_quick(const DirectoryEntry &entry) {
    const SaveLock lock;
    const auto file = settings_file();
    auto saved = read_settings(file);
    saved.quick = {entry};
    write_settings(file, saved);
    quick_ = entry;
}

void WindowsBookmarks::toggle_favorite(const DirectoryEntry &entry) { update(entry, true); }
void WindowsBookmarks::remember(const DirectoryEntry &entry) { update(entry, false); }

void WindowsBookmarks::update(const DirectoryEntry &entry, bool favorite) {
    const SaveLock lock;
    const auto file = settings_file();
    auto saved = read_settings(file);
    auto &entries = favorite ? saved.favorites : saved.history;
    const auto existing = std::ranges::find_if(
        entries, [&](const auto &candidate) { return same_endpoint(candidate, entry); });
    const auto hadEntry = existing != entries.end();
    if (hadEntry)
        entries.erase(existing);
    if (!favorite || !hadEntry) {
        if (entries.size() == max_entries) {
            if (favorite)
                throw std::runtime_error("Favorite server limit reached");
            entries.pop_back();
        }
        entries.insert(entries.begin(), entry);
    }
    write_settings(file, saved);
    favorites_ = std::move(saved.favorites);
    history_ = std::move(saved.history);
}
} // namespace vimp
// ROCLIC
