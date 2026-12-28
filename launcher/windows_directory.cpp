// ROCLIC
#include "launcher/windows_directory.hpp"
#include "engine/core/config.hpp"
#include "engine/protocol/protocol.hpp"
#include <array>
#include <algorithm>
#include <chrono>
#include <memory>
#include <nlohmann/json.hpp>
#include <set>
#include <stdexcept>
#include <windows.h>
#include <winhttp.h>

namespace vimp {
namespace {
using InternetHandle = std::unique_ptr<void, decltype(&WinHttpCloseHandle)>;

InternetHandle checked(HINTERNET handle) {
    if (!handle)
        throw std::runtime_error("Could not open HTTP connection");
    return InternetHandle(handle, &WinHttpCloseHandle);
}

std::wstring wide(const std::string &text) {
    if (text.empty() || text.size() > 256)
        throw std::invalid_argument("Invalid directory entry name");
    const auto length = static_cast<int>(text.size());
    std::wstring result(text.size(), L'\0');
    const int copied = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), length,
                                           result.data(), length);
    if (copied == 0)
        throw std::invalid_argument("Invalid directory text encoding");
    result.resize(static_cast<std::size_t>(copied));
    return result;
}

URL_COMPONENTS parse_origin(const std::wstring &address, bool localOnly) {
    URL_COMPONENTS url{};
    url.dwStructSize = sizeof(url);
    url.dwHostNameLength = url.dwUrlPathLength = url.dwExtraInfoLength = DWORD(-1);
    if (!WinHttpCrackUrl(address.c_str(), 0, ICU_REJECT_USERPWD, &url) || !url.dwHostNameLength ||
        url.dwExtraInfoLength ||
        (url.dwUrlPathLength != 0 && (url.dwUrlPathLength != 1 || url.lpszUrlPath[0] != L'/')))
        throw std::invalid_argument("Expected a directory origin");
    const std::wstring host(url.lpszHostName, url.dwHostNameLength);
    if (localOnly && host != L"127.0.0.1")
        throw std::invalid_argument("Local directory required");
    const bool secure = url.nScheme == INTERNET_SCHEME_HTTPS;
    if (!secure && (url.nScheme != INTERNET_SCHEME_HTTP || host != L"127.0.0.1"))
        throw std::invalid_argument("Remote directories require HTTPS");

    return url;
}

std::string download(const std::wstring &address, const wchar_t *path = L"/v1/servers",
                     std::string bodyData = {}, const std::string &token = {},
                     bool localOnly = false) {
    const auto url = parse_origin(address,localOnly);
    const std::wstring host(url.lpszHostName,url.dwHostNameLength);
    const bool secure = url.nScheme == INTERNET_SCHEME_HTTPS;
    auto session = checked(WinHttpOpen(L"VIMP", WINHTTP_ACCESS_TYPE_NO_PROXY, WINHTTP_NO_PROXY_NAME,
                                       WINHTTP_NO_PROXY_BYPASS, 0));
    if (!WinHttpSetTimeouts(session.get(), 2000, 2000, 2000, 2000))
        throw std::runtime_error("Could not set HTTP timeouts");
    auto connection = checked(WinHttpConnect(session.get(), host.c_str(), url.nPort, 0));
    auto request = checked(WinHttpOpenRequest(connection.get(), bodyData.empty() ? L"GET" : L"POST", path, nullptr,
                                              WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                              secure ? WINHTTP_FLAG_SECURE : 0));
    std::wstring headers;
    if (!bodyData.empty())
        headers = L"Content-Type: application/json\r\n";
    if (!token.empty())
        headers += L"Authorization: Bearer " + std::wstring(token.begin(), token.end()) + L"\r\n";
    const auto size = static_cast<DWORD>(bodyData.size());
    DWORD features =
        WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION;
    if (!WinHttpSetOption(request.get(), WINHTTP_OPTION_DISABLE_FEATURE, &features,
                          sizeof(features)) ||
        !WinHttpSendRequest(request.get(), headers.c_str(), static_cast<DWORD>(headers.size()),
                            size ? bodyData.data() : nullptr, size, size, 0) ||
        !WinHttpReceiveResponse(request.get(), nullptr))
        throw std::runtime_error("Could not read the server directory");
    DWORD code = 0;
    DWORD codeSize = sizeof(code);
    if (!WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &code, &codeSize,
                             WINHTTP_NO_HEADER_INDEX) ||
        code != 200)
        throw std::runtime_error("Directory returned an error");

    const std::size_t max_bytes = localOnly ? 1024 : 768 * 1024;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    std::string body;
    std::array<char, 4096> buffer{};
    DWORD count = 0;
    do {
        if (std::chrono::steady_clock::now() >= deadline ||
            !WinHttpReadData(request.get(), buffer.data(), static_cast<DWORD>(buffer.size()),
                             &count) ||
            body.size() + count > max_bytes)
            throw std::runtime_error("Could not read directory response within bounds");
        body.append(buffer.data(), count);
    } while (count);
    return body;
}

nlohmann::json parse_directory_json(const std::string &body) {
    using Event = nlohmann::json::parse_event_t;
    std::vector<std::set<std::string>> keys;
    return nlohmann::json::parse(body, [&](int depth, Event event, auto &value) {
        if (depth > 5)
            throw std::invalid_argument("Unexpected directory nesting");
        if (event == Event::object_start)
            keys.emplace_back();
        else if (event == Event::object_end)
            keys.pop_back();
        else if (event == Event::key && !keys.back().insert(value.template get<std::string>()).second)
            throw std::invalid_argument("Duplicate directory field");
        return true;
    });
}
} // namespace

// ROCLIC
PlayerProfiles parse_profiles(const std::string &body, const std::wstring &account) {
    const auto record = nlohmann::json::parse(body);
    if (wide(record.at("name").get<std::string>()) != account)
        throw std::invalid_argument("Wrong account");
    PlayerProfiles result;
    const auto &profiles = record.at("profiles");
    if (!profiles.is_array() || profiles.size() > 12)
        throw std::invalid_argument("Invalid profiles");
    for (const auto &item : profiles) {
        const auto name = wide(item.at("name").get<std::string>());
        const auto &mode = item.at("mode");
        if (name.size() > 32 || !mode.is_number_unsigned() || mode > 2 ||
            !std::ranges::all_of(name, [](wchar_t ch) { return ch >= 32 && ch <= 126; }))
            throw std::invalid_argument("Invalid player profile");
        result.push_back({name, mode.get<unsigned>()});
    }
    return result;
}

PlayerProfiles save_profile(PlayerLogin login, std::wstring name, unsigned mode) {
    if (name.empty() || name.size() > 32 || mode > 2 ||
        !std::ranges::all_of(name, [](wchar_t ch) { return ch >= 32 && ch <= 126; }))
        throw std::invalid_argument("Invalid player profile");
    const nlohmann::json data{{"name", std::string(name.begin(), name.end())}, {"mode", mode}};
    return parse_profiles(download(login.origin, L"/v1/player/profile", data.dump(), login.token),
                          login.account);
}

PlayerLogin authenticate_player(std::wstring origin, std::wstring account, std::wstring password,
                                std::wstring activationCode) {
    if (account.empty() || account.size() > 32 || password.size() < 12 || password.size() > 128)
        throw std::invalid_argument("Invalid login");
    const auto utf8 = [](const std::wstring &value) {
        std::string output(value.size() * 4, '\0');
        const auto n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
                                           static_cast<int>(value.size()), output.data(),
                                           static_cast<int>(output.size()), nullptr, nullptr);
        if (n < 1)
            throw std::invalid_argument("Invalid text");
        output.resize(static_cast<std::size_t>(n));
        return output;
    };
    const auto name = utf8(account);
    nlohmann::json data{{"name", name}, {"password", utf8(password)}};
    SecureZeroMemory(password.data(), password.size() * sizeof(wchar_t));
    if (!activationCode.empty()) {
        if (activationCode.size() != 43)
            throw std::invalid_argument("Invalid player code");
        data["code"] = utf8(activationCode);
        SecureZeroMemory(activationCode.data(), activationCode.size() * sizeof(wchar_t));
        const auto applied = nlohmann::json::parse(download(origin, L"/v1/player/activate", data.dump()));
        if (applied.at("applied") != true)
            throw std::runtime_error("Activation not confirmed");
        return {};
    }
    const auto result = nlohmann::json::parse(download(origin, L"/v1/player/login", data.dump()));
    const auto token = result.at("token").get<std::string>();
    const auto duration = result.at("seconds").get<unsigned>();
    if (token.size() != 43 || token.find_first_not_of(
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-") != token.npos ||
        !duration || duration > 3600 || result.at("name") != name)
        throw std::invalid_argument("Invalid session");
    auto profiles = parse_profiles(download(origin, L"/v1/player/session", "{}", token), account);
    return {std::move(origin), std::move(account), token, duration, std::move(profiles)};
}

std::wstring request_local_invitation(PlayerLogin login, unsigned port) {
    if (login.token.empty() || !port || port > 65535)
        throw std::invalid_argument("Expected a session and local port");
    const auto body = nlohmann::json{{"port", port}}.dump();
    const auto result = parse_directory_json(
        download(login.origin, L"/v1/player/local-invite", body, login.token, true));
    const auto &ticket = result.at("ticket").get_ref<const std::string &>();
    if (result.size() != 3 || !result.at("port").is_number_unsigned() ||
        result.at("port").get<std::uint64_t>() != port ||
        wide(result.at("name").get<std::string>()) != login.account ||
        !protocol::valid_join_ticket(ticket))
        throw std::invalid_argument("Unexpected local invitation");
    return std::wstring(ticket.begin(), ticket.end());
}

PlayerLogin sign_out_player(PlayerLogin login) {
    download(login.origin, L"/v1/player/logout", "{}", login.token);
    return {};
}

std::wstring operator_panel(std::wstring address) {
    if (address.ends_with(L'/')) address.pop_back();
    if (address.empty() || address.size() > 254 ||
        address.find_first_not_of(L"abcdefghijklmnopqrstuvwxyz0123456789.:/-") != std::wstring::npos)
        return {};
    try {
        const auto url = parse_origin(address,false);
        const std::wstring host(url.lpszHostName,url.dwHostNameLength);
        if (!url.nPort || host.front() == L'.' || host.back() == L'.' ||
            host.find(L"..") != std::wstring::npos ||
            host.find_first_not_of(L"abcdefghijklmnopqrstuvwxyz0123456789.-") != std::wstring::npos)
            return {};
        const auto scheme = url.nScheme == INTERNET_SCHEME_HTTPS ? L"https://" : L"http://";
        const auto origin = scheme + host;
        if (address != origin && address != origin + L":" + std::to_wstring(url.nPort))
            return {};
        return address + L"/panel";
    } catch (const std::invalid_argument &) {
        return {};
    }
}

std::vector<DirectoryEntry> fetch_directory(const std::wstring &url) {
    const auto document = parse_directory_json(download(url));
    const auto &entries = document.at("servers");
    if (!entries.is_array() || entries.size() > 500)
        throw std::invalid_argument("Invalid server list");
    std::set<std::pair<std::string, unsigned>> endpoints;
    std::set<std::string> identifiers;
    std::vector<DirectoryEntry> result;
    for (const auto &entry : entries) {
        const auto host = entry.at("host").get<std::string>();
        const auto &port = entry.at("port");
        if (!is_ipv4(host) || !port.is_number_unsigned() || port < 1 || port > 65535)
            throw std::invalid_argument("Invalid server address");
        const auto firstOctet = std::stoi(host.substr(0, host.find('.')));
        if (host == "0.0.0.0" || (firstOctet >= 224 && firstOctet <= 239) ||
            !endpoints.emplace(host, port.get<unsigned>()).second)
            throw std::invalid_argument("Ambiguous or invalid directory endpoint");
        if (entry.contains("id")) {
            const auto id = entry.at("id").get<std::string>();
            if (id.empty() || id.size() > 32 || id.front() < 'a' || id.front() > 'z' ||
                id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-") != std::string::npos ||
                !identifiers.insert(id).second)
                throw std::invalid_argument("Invalid or duplicate directory ID");
        }
        const auto name = wide(entry.at("name").get<std::string>());
        if (name.find_first_not_of(L' ') == std::wstring::npos ||
            std::ranges::any_of(name, [](wchar_t c) {
                return c < 0x20 || (c >= 0x7f && c <= 0x9f) || c == 0x061c ||
                       (c >= 0x200b && c <= 0x200f) || (c >= 0x2028 && c <= 0x202e) ||
                       (c >= 0x2060 && c <= 0x206f) || c == 0xfeff;
            }))
            throw std::invalid_argument("Ambiguous directory display name");
        auto address = std::wstring(host.begin(), host.end());
        auto portText = std::to_wstring(port.get<unsigned>());
        auto label = name + L"  " + address + L":" + portText;
        DirectoryEntry item{std::move(label), std::move(address), std::move(portText)};
        if (entry.contains("players") || entry.contains("capacity")) {
            const auto &players = entry.at("players");
            const auto &capacity = entry.at("capacity");
            if (!players.is_number_unsigned() || !capacity.is_number_unsigned() ||
                players > capacity || capacity > 65535)
                throw std::invalid_argument("Invalid directory occupancy");
            item.players = players.get<unsigned>();
            item.capacity = capacity.get<unsigned>();
        }
        item.online = entry.value("online", true);
        item.language = entry.value("language", "");
        if (!item.language.empty() && (item.language.size() != 2 ||
            item.language.find_first_not_of("abcdefghijklmnopqrstuvwxyz") != std::string::npos))
            throw std::invalid_argument("Invalid language tag");
        item.region = entry.value("region", "");
        if (!item.region.empty() && (item.region.size() != 2 ||
            item.region.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ") != std::string::npos))
            throw std::invalid_argument("Invalid region");
        item.category = entry.value("category", "");
        if (item.category.size() > 32 || item.category.find_first_not_of(
                "abcdefghijklmnopqrstuvwxyz0123456789_-") != std::string::npos)
            throw std::invalid_argument("Invalid category");
        if (entry.contains("tags")) {
            const auto &tags = entry.at("tags");
            if (!tags.is_array() || tags.size() > 8) throw std::invalid_argument("Invalid tags");
            std::vector<std::string> seen;
            for (const auto &value : tags) {
                const auto tag = value.get<std::string>();
                if (tag.empty() || tag.size() > 20 || tag.front() == '-' ||
                    tag.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") != std::string::npos ||
                    std::ranges::find(seen,tag) != seen.end())
                    throw std::invalid_argument("Invalid directory tag");
                seen.push_back(tag);
                item.tags += L" #" + std::wstring(tag.begin(),tag.end());
            }
        }
        result.push_back(std::move(item));
    }
    return result;
}
} // namespace vimp
// ROCLIC
