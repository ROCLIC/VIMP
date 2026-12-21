// ROCLIC
#include "launcher/windows_update.hpp"
#include "launcher/release.hpp"
#include <windows.h>
#include <winhttp.h>
#include <chrono>

namespace vimp {
namespace {
using namespace release;
using Internet = std::unique_ptr<void, decltype(&WinHttpCloseHandle)>;
using Handle = std::unique_ptr<void, decltype(&CloseHandle)>;
using Clock = std::chrono::steady_clock;

void safe(const fs::path &path) {
    auto attributes = GetFileAttributesW(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        require(GetLastError() == ERROR_FILE_NOT_FOUND, "path");
        return;
    }
    require(!(attributes & FILE_ATTRIBUTE_REPARSE_POINT), "link");
    if (!(attributes & FILE_ATTRIBUTE_DIRECTORY))
        regular(path);
}

void directory(const fs::path &path) {
    safe(path);
    fs::create_directory(path);
    require(fs::is_directory(path), "path");
}

void replace(const fs::path &from, const fs::path &to) {
    safe(from);
    safe(to);
    require(MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH),
            "commit");
}

void store(const fs::path &file, const std::string &bytes) {
    auto pending = file;
    pending += L".pending";
    safe(pending);
    std::ofstream out(pending, std::ios::binary);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.close();
    replace(pending, file);
}

template<typename Sink>
void fetch(const std::string &origin, std::wstring path, std::uintmax_t start,
           std::uintmax_t limitBytes, Sink sink) {
    require(origin.size() <= 1024 && origin.find('\0') == std::string::npos, "origin");
    const std::wstring address(origin.begin(), origin.end());
    URL_COMPONENTS url{};
    url.dwStructSize = sizeof(url);
    url.dwHostNameLength = url.dwUrlPathLength = url.dwExtraInfoLength = DWORD(-1);
    require(WinHttpCrackUrl(address.c_str(), 0, ICU_REJECT_USERPWD, &url) && url.dwHostNameLength &&
            !url.dwExtraInfoLength && !url.dwUrlPathLength, "origin");
    const std::wstring host(url.lpszHostName, url.dwHostNameLength);
    bool tls = url.nScheme == INTERNET_SCHEME_HTTPS;
    require(tls || (url.nScheme == INTERNET_SCHEME_HTTP && host == L"127.0.0.1"), "origin");
    Internet session(WinHttpOpen(L"VIMP", WINHTTP_ACCESS_TYPE_NO_PROXY, nullptr, nullptr, 0),
                     WinHttpCloseHandle);
    require(session && WinHttpSetTimeouts(session.get(), 2500, 2500, 3000, 4000), "network");
    Internet connection(WinHttpConnect(session.get(), host.c_str(), url.nPort, 0), WinHttpCloseHandle);
    require(bool(connection), "network");
    Internet request(WinHttpOpenRequest(connection.get(), L"GET", path.c_str(), nullptr, nullptr,
                         nullptr, tls ? WINHTTP_FLAG_SECURE : 0), WinHttpCloseHandle);
    DWORD flags = WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION;
    auto range = L"Range: bytes=" + std::to_wstring(start) + L"-\r\n";
    require(request && WinHttpSetOption(request.get(), WINHTTP_OPTION_DISABLE_FEATURE,
            &flags, sizeof(flags)) && WinHttpSendRequest(request.get(), start ? range.c_str() : nullptr,
            start ? static_cast<DWORD>(range.size()) : 0, nullptr, 0, 0, 0) &&
            WinHttpReceiveResponse(request.get(), nullptr), "network");
    DWORD status{}, length = sizeof(status);
    require(WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            nullptr, &status, &length, nullptr) && status == (start ? 206u : 200u), "network");
    if (start) {
        wchar_t value[128]{};
        length = sizeof(value);
        require(WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_CONTENT_RANGE, nullptr,
                    value, &length, nullptr) &&
                    L"bytes " + std::to_wstring(start) + L"-" + std::to_wstring(limitBytes - 1) +
                    L"/" + std::to_wstring(limitBytes) == value, "range");
    }
    std::array<char, 65536> chunk{};
    auto deadline = Clock::now() + std::chrono::seconds(45);
    for (;;) {
        DWORD bytes{};
        require(Clock::now() < deadline && WinHttpReadData(request.get(), chunk.data(),
                    static_cast<DWORD>(chunk.size()), &bytes), "network");
        if (!bytes)
            break;
        start += bytes;
        require(start <= limitBytes, "size");
        sink(chunk.data(), bytes);
    }
}

Json checked(const std::string &data, const std::string &pub) {
    require(data.size() > 64 && pub.size() == 32, "signature");
    Key key(EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, nullptr,
                reinterpret_cast<const unsigned char *>(pub.data()), pub.size()), EVP_PKEY_free);
    Context context(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    const auto raw = reinterpret_cast<const unsigned char *>(data.data());
    require(key && context && EVP_DigestVerifyInit(context.get(), nullptr, nullptr, nullptr, key.get()) == 1 &&
            EVP_DigestVerify(context.get(), raw, 64, raw + 64, data.size() - 64) == 1, "signature");
    auto payload = data.substr(64);
    require(payload.starts_with(prefix), "format");
    auto json = Json::parse(payload.substr(sizeof(prefix) - 1));
    require(json.at("serial").is_number_unsigned() && json.at("serial") > 0 &&
            json.at("files").size() == names.size(), "manifest");
    for (auto name : names) {
        const auto &file = json.at("files").at(name);
        auto hash = file.at("sha256").get<std::string>();
        require(hash.size() == 64 && hash.find_first_not_of("abcdef0123456789") == std::string::npos &&
                file.at("size").is_number_unsigned() && file.at("size") > 0 && file.at("size") <= limit,
                "manifest");
    }
    return json;
}

bool matches(const fs::path &file, const Json &info) {
    safe(file);
    return fs::exists(file) && fs::file_size(file) == info.at("size") && digest(file) == info.at("sha256").get<std::string>();
}

bool valid(const fs::path &dir, const std::string &pub, std::uint64_t serial, int *issue = nullptr) {
    try {
        safe(dir);
        safe(dir / "release.vimp");
        auto release = checked(read(dir / "release.vimp", 4096), pub);
        if (release.at("serial") != serial)
            return false;
        for (auto name : names) {
            if (!matches(dir / name, release.at("files").at(name))) {
                if (issue)
                    *issue = name == names[0] ? 31 : 32;
                return false;
            }
        }
        return true;
    } catch (...) {
        return false;
    }
}

// ROCLIC
bool run(const fs::path &file, const std::wstring &args, bool probe) {
    if (probe) {
        DWORD type{};
        if (!GetBinaryTypeW(file.c_str(), &type) || type != SCS_64BIT_BINARY)
            return false;
    }
    auto command = L"\"" + file.native() + L"\" " + args;
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(file.c_str(), command.data(), nullptr, nullptr, FALSE,
                        probe ? CREATE_NO_WINDOW : 0, nullptr, file.parent_path().c_str(), &startup, &process))
        return false;
    Handle thread(process.hThread, CloseHandle), child(process.hProcess, CloseHandle);
    if (!probe)
        return true;
    if (WaitForSingleObject(child.get(), 5000) != WAIT_OBJECT_0) {
        TerminateProcess(child.get(), 1);
        return false;
    }
    DWORD code{};
    return GetExitCodeProcess(child.get(), &code) && code == 0;
}

void stage(const fs::path &dir, const fs::path &source, const fs::path &cache,
           const std::string &origin, const char *name, const Json &info) {
    auto file = dir / name;
    if (matches(file, info))
        return;
    const auto hash = info.at("sha256").get<std::string>();
    const auto size = info.at("size").get<std::uintmax_t>();
    auto part = cache / (std::string(name) + ".part");
    auto tag = cache / (std::string(name) + ".tag");
    safe(part);
    safe(tag);
    if (matches(source / name, info)) {
        fs::copy_file(source / name, part, fs::copy_options::overwrite_existing);
    } else {
        if (!fs::exists(tag) || fs::file_size(tag) != 64 || read(tag, 64) != hash ||
            (fs::exists(part) && fs::file_size(part) >= size && !matches(part, info))) {
            store(part, "");
            store(tag, hash);
        }
        auto start = fs::exists(part) ? fs::file_size(part) : 0;
        if (start < size) {
            std::ofstream out(part, std::ios::binary | std::ios::app);
            out.exceptions(std::ios::badbit | std::ios::failbit);
            fetch(origin, L"/" + file.filename().native(), start, size,
                  [&](const char *bytes, DWORD count) { out.write(bytes, count); });
            out.close();
        }
    }
    require(fs::file_size(part) >= size, "network");
    require(matches(part, info), "integrity");
    replace(part, file);
    if (fs::exists(tag))
        store(tag, "");
}

const wchar_t *notice(int code) {
    switch (code) {
    case 0: return nullptr;
    case 3: return L"Versión dañada. Se recuperó la instalación anterior. Solicita una nueva serie.";
    case 4: return L"Firma de actualización inválida. Verifica update.pub con el distribuidor.";
    case 5: return L"Descarga interrumpida. Revisa la red y reinicia VIMP para reanudar.";
    case 6: return L"Archivo incorrecto. Reinicia para descargarlo de nuevo y verifica el canal.";
    case 7: return L"La actualización no arrancó. Conserva esta versión y avisa al distribuidor.";
    default: return L"Revisa updates.json, la serie publicada y los permisos de escritura.";
    }
}

struct State {
    std::uint64_t active{}, previous{}, highest{};
    void save(const fs::path &path) const {
        store(path, Json{{"active", active}, {"previous", previous}, {"highest", highest}}.dump());
    }
};

void apply(const fs::path &base, const fs::path &cache, const std::string &pub,
           const std::string &origin, State &state) {
    std::string data;
    fetch(origin, L"/release.vimp", 0, 4096,
          [&](const char *bytes, DWORD count) { data.append(bytes, count); });
    auto manifest = checked(data, pub);
    auto serial = manifest.at("serial").get<std::uint64_t>();
    if (serial == state.active && serial == state.highest) {
        require(read(cache / std::to_string(serial) / "release.vimp", 4096) == data, "serial");
        return;
    }
    require(serial > state.highest, "serial");
    auto dir = cache / std::to_string(serial);
    directory(dir);
    auto source = state.active ? cache / std::to_string(state.active) : base;
    for (auto name : names)
        stage(dir, source, cache, origin, name, manifest.at("files").at(name));
    store(dir / "release.vimp", data);
    require(valid(dir, pub, serial), "integrity");
    require(run(dir / names[0], L"--version", true) &&
            run(dir / names[1], L"--vimp-health", true), "startup");
    State next{serial, state.active, serial};
    next.save(cache / "state.json");
    state = next;
}
} // namespace

bool installed_client(const fs::path &root) {
    if (root.parent_path().filename() != ".vimp-updates")
        return true;
    auto pub = read(root.parent_path().parent_path() / "update.pub", 32);
    return valid(root, pub, std::stoull(root.filename().string()));
}

Startup update(const fs::path &root, std::string_view args) {
    const bool verify = args == "--verify-only";
    const bool test = args == "--update-only" || verify;
    if (args == "--vimp-health")
        return {};
    const auto policy = root / "updates.json";
    const auto cache = root / ".vimp-updates";
    try {
        if (!fs::exists(policy)) {
            constexpr std::string_view status = "--vimp-status-";
            if (args.starts_with(status) && args.size() == status.size() + 1)
                return {0, false, notice(args.back() - '0')};
            return {test ? 2 : 0, test};
        }
        auto config = Json::parse(read(policy, 2048));
        const bool automatic = config.at("automatic").get<bool>();
        auto pub = read(root / "update.pub", 32);
        directory(cache);
        auto lock = cache / "busy";
        safe(lock);
        auto raw = CreateFileW(lock.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, 0, nullptr);
        require(raw != INVALID_HANDLE_VALUE, "busy");
        Handle guard(raw, CloseHandle);
        State state;
        auto file = cache / "state.json";
        safe(file);
        if (fs::exists(file)) {
            auto current = Json::parse(read(file, 512));
            state = {current.at("active").get<std::uint64_t>(), current.at("previous").get<std::uint64_t>(),
                     current.at("highest").get<std::uint64_t>()};
            require(state.active <= state.highest && state.previous <= state.active, "state");
        }
        int code = 0;
        int issue = 3;
        if (state.active && !valid(cache / std::to_string(state.active), pub, state.active, &issue)) {
            if (verify)
                return {issue, true};
            state.active = state.previous && valid(cache / std::to_string(state.previous), pub,
                                                  state.previous) ? state.previous : 0;
            state.previous = 0;
            state.save(file);
            code = 3;
        }
        if (verify)
            return {state.active ? 0 : 2, true};
        if (automatic && !code) {
            try {
                apply(root, cache, pub, config.at("origin").get<std::string>(), state);
            } catch (const std::exception &error) {
                const std::string_view reason(error.what());
                code = reason == "signature" ? 4 : reason == "network" || reason == "range" ? 5 :
                       reason == "integrity" ? 6 : reason == "startup" ? 7 : 8;
            }
        }
        if (test)
            return {code, true};
        if (state.active && run(cache / std::to_string(state.active) / names[1],
                                L"--vimp-status-" + std::to_wstring(code), false))
            return {0, true};
        return {0, false, notice(state.active && !code ? 7 : code)};
    } catch (...) {
        if (test)
            return {8, true};
    }
    return {0, false, L"Actualización fallida. Revisa updates.json, la clave y la conexión."};
}
} // namespace vimp
// ROCLIC
