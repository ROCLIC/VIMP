// ROCLIC
#include "launcher/windows_directory.hpp"
#include "engine/core/config.hpp"
#include <array>
#include <chrono>
#include <memory>
#include <nlohmann/json.hpp>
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

std::string download(const std::wstring &address) {
    URL_COMPONENTS url{};
    url.dwStructSize = sizeof(url);
    url.dwHostNameLength = url.dwUrlPathLength = url.dwExtraInfoLength = DWORD(-1);
    if (!WinHttpCrackUrl(address.c_str(), 0, ICU_REJECT_USERPWD, &url) || !url.dwHostNameLength ||
        url.dwExtraInfoLength ||
        (url.dwUrlPathLength != 0 && (url.dwUrlPathLength != 1 || url.lpszUrlPath[0] != L'/')))
        throw std::invalid_argument("Expected a directory origin");
    const std::wstring host(url.lpszHostName, url.dwHostNameLength);
    const bool secure = url.nScheme == INTERNET_SCHEME_HTTPS;
    if (!secure && (url.nScheme != INTERNET_SCHEME_HTTP || host != L"127.0.0.1"))
        throw std::invalid_argument("Remote directories require HTTPS");

    auto session = checked(WinHttpOpen(L"VIMP", WINHTTP_ACCESS_TYPE_NO_PROXY, WINHTTP_NO_PROXY_NAME,
                                       WINHTTP_NO_PROXY_BYPASS, 0));
    if (!WinHttpSetTimeouts(session.get(), 2000, 2000, 2000, 2000))
        throw std::runtime_error("Could not set HTTP timeouts");
    auto connection = checked(WinHttpConnect(session.get(), host.c_str(), url.nPort, 0));
    auto request = checked(WinHttpOpenRequest(connection.get(), L"GET", L"/v1/servers", nullptr,
                                              WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                              secure ? WINHTTP_FLAG_SECURE : 0));
    DWORD features =
        WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION;
    if (!WinHttpSetOption(request.get(), WINHTTP_OPTION_DISABLE_FEATURE, &features,
                          sizeof(features)) ||
        !WinHttpSendRequest(request.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                            WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(request.get(), nullptr))
        throw std::runtime_error("Could not read the server directory");
    DWORD code = 0;
    DWORD codeSize = sizeof(code);
    if (!WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &code, &codeSize,
                             WINHTTP_NO_HEADER_INDEX) ||
        code != 200)
        throw std::runtime_error("Directory returned an error");

    constexpr std::size_t max_bytes = 256 * 1024;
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
} // namespace

// ROCLIC
std::vector<DirectoryEntry> fetch_directory(const std::wstring &url) {
    const auto document = nlohmann::json::parse(download(url), [](int depth, auto, auto &) {
        if (depth > 5)
            throw std::invalid_argument("Unexpected directory nesting");
        return true;
    });
    const auto &entries = document.at("servers");
    if (!entries.is_array() || entries.size() > 500)
        throw std::invalid_argument("Invalid server list");
    std::vector<DirectoryEntry> result;
    for (const auto &entry : entries) {
        const auto host = entry.at("host").get<std::string>();
        const auto &port = entry.at("port");
        if (!is_ipv4(host) || !port.is_number_unsigned() || port < 1 || port > 65535)
            throw std::invalid_argument("Invalid server address");
        auto address = std::wstring(host.begin(), host.end());
        auto portText = std::to_wstring(port.get<unsigned>());
        auto label = wide(entry.at("name").get<std::string>()) + L"  " + address + L":" + portText;
        result.push_back({std::move(label), std::move(address), std::move(portText)});
    }
    return result;
}
} // namespace vimp
// ROCLIC
