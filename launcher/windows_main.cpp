// ROCLIC
#include "engine/core/config.hpp"
#include "engine/core/windows_latency.hpp"
#include "engine/protocol/protocol.hpp"
#include "launcher/windows_bookmarks.hpp"
#include "launcher/windows_directory.hpp"
#include "launcher/windows_update.hpp"
#include "launcher/windows_roleplay.hpp"
#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <future>
#include <optional>
#include <stdexcept>
#include <string>
#include <vimp/version.hpp>
#include <windows.h>
#include <commctrl.h>
#include <objbase.h>
#include <initguid.h>
#include <oleacc.h>
#include "launcher/windows_access.hpp"

namespace {
constexpr wchar_t class_name[] = L"VimpLauncherWindow";
constexpr int connect_button_id = IDOK;
constexpr int refresh_button_id = 106;
constexpr int directory_list_id = 108;
constexpr int directory_filter_id = 110;
constexpr int server_view_id = 111;
constexpr int favorite_button_id = 112;
constexpr LRESULT favorites_view = 1, history_view = 2;
constexpr UINT_PTR client_timer = 1;
constexpr auto window_style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
constexpr int layout_width = 900;
constexpr int account_row = 40;
constexpr int layout_height = 600 + account_row;

struct Accessibility {
    HRESULT initialized = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IAccPropServices *properties{};
    Accessibility() {
        if (SUCCEEDED(initialized))
            CoCreateInstance(CLSID_AccPropServices, nullptr, CLSCTX_INPROC_SERVER,
                             IID_IAccPropServices, reinterpret_cast<void **>(&properties));
    }
    void name(HWND control, const wchar_t *label) const {
        SetWindowSubclass(control, vimp::accessible_control, 1, reinterpret_cast<DWORD_PTR>(label));
        if (properties)
            properties->SetHwndPropStr(control, static_cast<DWORD>(OBJID_CLIENT), CHILDID_SELF,
                                       PROPID_ACC_NAME, label);
    }
    ~Accessibility() {
        if (properties)
            properties->Release();
        if (SUCCEEDED(initialized))
            CoUninitialize();
    }
};

struct Launcher {
    HINSTANCE instance;
    Accessibility accessibility{};
    HWND window{}, host{}, port{}, player{}, mode{}, connect{}, status{};
    HWND directory{}, refresh{}, servers{}, invitation{}, filter{};
    HWND category{}, language{}, quick{}, occupancy{}, view{}, account{}, password{}, login{};
    HWND profiles{}, saveProfile{}, grant{}, activate{}, region{};
    HWND localJoin{}, roleplayJoin{}, demo{};
    vimp::RoleplayWindow roleplay{};
    bool requestedWindow = false, closing = false;
    std::future<std::wstring> requestingTicket{};
    std::wstring requestedPort{};
    std::future<vimp::PlayerProfiles> saving{};
    vimp::PlayerLogin session{};
    std::future<vimp::PlayerLogin> authenticating{};
    std::chrono::steady_clock::time_point expiry{};
    bool signingOut = false, activating = false;
    std::future<std::vector<vimp::DirectoryEntry>> pending{};
    std::vector<vimp::DirectoryEntry> entries{};
    std::wstring pendingOrigin{}, loadedOrigin{};
    std::chrono::steady_clock::time_point nextRefresh{};
    vimp::WindowsBookmarks bookmarks{};
    HANDLE client{};
    HWND ping{};
    vimp::WindowsLatency latency{};
    LONG lastSample = 0;
    HFONT normal{}, title{}, heading{};
    HBRUSH navy = CreateSolidBrush(RGB(14, 32, 55));
    HBRUSH mist = CreateSolidBrush(RGB(235, 241, 247));
    HBRUSH accent = CreateSolidBrush(RGB(28, 218, 184));
    UINT dpi = 96;
    ~Launcher() {
        if (client)
            CloseHandle(client);
        DeleteObject(navy);
        DeleteObject(mist);
        DeleteObject(accent);
        DeleteObject(heading);
        if (title)
            DeleteObject(title);
        if (normal)
            DeleteObject(normal);
    }
    int scale(int value) const { return MulDiv(value, static_cast<int>(dpi), 96); }
};

void filter_servers(const Launcher &launcher, const vimp::DirectoryEntry *selected);

LRESULT server_view(const Launcher &launcher) {
    return SendMessageW(launcher.view, CB_GETCURSEL, 0, 0);
}

const std::vector<vimp::DirectoryEntry> &listed_servers(const Launcher &launcher) {
    switch (server_view(launcher)) {
    case favorites_view:
        return launcher.bookmarks.favorites();
    case history_view:
        return launcher.bookmarks.history();
    default:
        return launcher.entries;
    }
}

HWND add_control(const Launcher &launcher, const wchar_t *kind, const wchar_t *label, DWORD style,
                 int x, int y, int width, int height, int id = 0, DWORD extended = 0) {
    const auto control = CreateWindowExW(
        extended, kind, label, WS_CHILD | WS_VISIBLE | style, launcher.scale(x),
        launcher.scale(y >= 98 ? y + account_row : y),
        launcher.scale(width), launcher.scale(height), launcher.window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), launcher.instance, nullptr);
    if (!control)
        throw std::runtime_error("Control creation failed");
    SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(launcher.normal), FALSE);
    return control;
}

std::wstring field_text(HWND field) {
    std::wstring text(513, L'\0');
    const auto copied = GetWindowTextW(field, text.data(), static_cast<int>(text.size()));
    text.resize(static_cast<std::size_t>(copied));
    return text;
}

std::wstring quote(const std::wstring &value) {
    std::wstring result = L"\"";
    std::size_t backslashes = 0;
    for (const auto character : value) {
        if (character == L'\\') {
            ++backslashes;
            continue;
        }
        result.append(character == L'"' ? 2 * backslashes + 1 : backslashes, L'\\');
        backslashes = 0;
        result += character;
    }
    result.append(2 * backslashes, L'\\');
    result += L'"';
    return result;
}

std::filesystem::path sibling_client() {
    std::wstring module(32768, L'\0');
    const auto copied =
        GetModuleFileNameW(nullptr, module.data(), static_cast<DWORD>(module.size()));
    if (!copied || copied == module.size())
        throw std::runtime_error("Launcher path unavailable");
    module.resize(copied);
    return std::filesystem::path(std::move(module)).parent_path() / L"vimp-client.exe";
}

class JoinEnvironment {
  public:
    explicit JoinEnvironment(const std::wstring &ticket) {
        const auto length = GetEnvironmentVariableW(name, nullptr, 0);
        if (length) {
            previous_.resize(length);
            const auto copied = GetEnvironmentVariableW(name, previous_.data(), length);
            if (copied >= length)
                throw std::runtime_error("Invitation environment unavailable");
            previous_.resize(copied);
        }
        changed_ = !ticket.empty() || !previous_.empty();
        if (changed_ && !SetEnvironmentVariableW(name, ticket.empty() ? nullptr : ticket.c_str()))
            throw std::runtime_error("Could not set the invitation");
    }
    ~JoinEnvironment() {
        if (changed_)
            SetEnvironmentVariableW(name, previous_.empty() ? nullptr : previous_.c_str());
        SecureZeroMemory(previous_.data(), previous_.size() * sizeof(wchar_t));
    }
    JoinEnvironment(const JoinEnvironment &) = delete;
    JoinEnvironment &operator=(const JoinEnvironment &) = delete;

  private:
    static constexpr wchar_t name[] = L"VIMP_JOIN_TICKET";
    std::wstring previous_;
    bool changed_ = false;
};

// ROCLIC
void update_join_controls(Launcher &launcher) {
    const bool ready = !launcher.client && !launcher.requestingTicket.valid();
    EnableWindow(launcher.connect, ready);
    EnableWindow(launcher.quick, ready && launcher.bookmarks.quick().has_value());
    EnableWindow(launcher.localJoin, ready && !launcher.session.token.empty());
    if (launcher.demo) {
        const bool guest = launcher.session.token.empty();
        ShowWindow(launcher.demo, guest ? SW_SHOWNA : SW_HIDE);
        ShowWindow(launcher.roleplayJoin, guest ? SW_HIDE : SW_SHOWNA);
        EnableWindow(launcher.demo, ready && guest && !launcher.authenticating.valid());
    }
    if (launcher.roleplayJoin)
        EnableWindow(launcher.roleplayJoin, ready && !launcher.session.token.empty());
}

bool roleplay_ready(Launcher &launcher) {
    if (!launcher.roleplayJoin || SendMessageW(launcher.mode, CB_GETCURSEL, 0, 0) != 0 ||
        GetEnvironmentVariableW(L"VIMP_SCRIPTGUARD_CLIENT_RESOURCES", nullptr, 0)) {
        SetWindowTextW(launcher.status, L"Roleplay local requiere el SDK, modo Observar y recursos sin ScriptGuard.");
        return false;
    }
    return true;
}

HANDLE launch_console(Launcher &launcher, const std::filesystem::path &executable,
                      const std::wstring &host, const std::wstring &port,
                      const std::wstring &player, std::wstring &invitation) {
    auto command = quote(executable.native()) + L" --host " + host + L" --port " + port +
                   L" --name " + quote(player);
    const auto mode = SendMessageW(launcher.mode, CB_GETCURSEL, 0, 0);
    if (mode == 1)
        command += L" --interactive walk";
    if (mode == 2)
        command += L" --interactive drive";
    std::wstring protectedRoot(32768, L'\0');
    const auto size = GetEnvironmentVariableW(L"VIMP_SCRIPTGUARD_CLIENT_RESOURCES",
        protectedRoot.data(), static_cast<DWORD>(protectedRoot.size()));
    if (size) {
        if (size >= protectedRoot.size() ||
            !std::filesystem::path(protectedRoot.substr(0, size)).is_absolute()) {
            SetWindowTextW(launcher.status, L"ScriptGuard: ruta de recursos no válida.");
            return nullptr;
        }
        protectedRoot.resize(size);
        command += L" --resources " + quote(protectedRoot);
    }
    command += L" --launcher-rtt " + launcher.latency.create();
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    const auto directory = executable.parent_path();
    DWORD errorCode = 0;
    {
        JoinEnvironment environment(invitation);
        SecureZeroMemory(invitation.data(), invitation.size() * sizeof(wchar_t));
        if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE,
                            CREATE_NEW_CONSOLE, nullptr, directory.c_str(), &startup, &process))
            errorCode = GetLastError();
    }
    if (errorCode) {
        const auto message =
            L"No se pudo abrir vimp-client.exe. Código " + std::to_wstring(errorCode) + L".";
        SetWindowTextW(launcher.status, message.c_str());
        return nullptr;
    }
    CloseHandle(process.hThread);
    return process.hProcess;
}

void launch_client(Launcher &launcher, std::optional<std::wstring> localTicket = std::nullopt,
                   bool window = false) {
    if (launcher.client || launcher.requestingTicket.valid())
        return;
    const auto host = field_text(launcher.host);
    const auto port = field_text(launcher.port);
    if (localTicket && (host != L"127.0.0.1" || port != launcher.requestedPort ||
                        launcher.session.token.empty() || localTicket->empty() ||
                        std::chrono::steady_clock::now() >= launcher.expiry ||
                        field_text(launcher.directory) != launcher.session.origin ||
                        GetWindowTextLengthW(launcher.invitation))) {
        SetWindowTextW(launcher.status, L"Solicitud cancelada. Revisa tu sesión y el destino local.");
        return;
    }
    const auto player = localTicket ? launcher.session.account : field_text(launcher.player);
    auto invitation = localTicket ? std::move(*localTicket) : field_text(launcher.invitation);
    if (!std::ranges::all_of(host,
                             [](wchar_t c) { return c == L'.' || (c >= L'0' && c <= L'9'); }) ||
        !vimp::is_ipv4(std::string(host.begin(), host.end()))) {
        SetWindowTextW(launcher.status, L"Escribe una dirección IPv4 válida, como 127.0.0.1.");
        SetFocus(launcher.host);
        return;
    }
    const std::string port_ascii(port.begin(), port.end());
    unsigned parsed_port = 0;
    const auto [end, error] =
        std::from_chars(port_ascii.data(), port_ascii.data() + port_ascii.size(), parsed_port);
    if (error != std::errc{} || end != port_ascii.data() + port_ascii.size() || !parsed_port ||
        parsed_port > 65535 ||
        !std::ranges::all_of(port, [](wchar_t c) { return c >= L'0' && c <= L'9'; })) {
        SetWindowTextW(launcher.status, L"El puerto debe estar entre 1 y 65535.");
        SetFocus(launcher.port);
        return;
    }
    try {
        if (!std::ranges::all_of(player, [](wchar_t c) { return c >= 32 && c <= 126; }))
            throw std::invalid_argument("Expected printable ASCII");
        (void)vimp::protocol::encode(
            vimp::protocol::ClientHello{1, std::string(player.begin(), player.end())});
    } catch (const std::invalid_argument &) {
        SetWindowTextW(launcher.status, L"Escribe un nombre de 1 a 32 caracteres ASCII.");
        SetFocus(launcher.player);
        return;
    }
    if (!invitation.empty() &&
        (!std::ranges::all_of(invitation, [](wchar_t c) { return c >= L'0' && c <= L'f'; }) ||
         !vimp::protocol::valid_join_ticket(std::string(invitation.begin(), invitation.end())))) {
        SetWindowTextW(launcher.status, L"Comprueba el código de invitación.");
        SetFocus(launcher.invitation);
        return;
    }
    const auto executable = sibling_client();
    if (!vimp::installed_client(executable.parent_path())) {
        SetWindowTextW(launcher.status, L"Archivo alterado o ausente. Reinicia VIMP para recuperar la versión anterior.");
        return;
    }
    if (window) {
        if (!localTicket || !roleplay_ready(launcher))
            return;
        try {
            JoinEnvironment clear(L"");
            launcher.client = launcher.roleplay.start(executable.parent_path(), port, player,
                                                      launcher.latency.create(), invitation);
        } catch (const std::exception &) {
            launcher.latency.reset();
            SetWindowTextW(launcher.status, L"No se pudo iniciar Roleplay. Comprueba la instalación local del SDK.");
        }
        SecureZeroMemory(invitation.data(), invitation.size() * sizeof(wchar_t));
    } else {
        launcher.client = launch_console(launcher, executable, host, port, player, invitation);
    }
    if (!launcher.client)
        return;
    SetWindowTextW(launcher.invitation, L"");
    update_join_controls(launcher);
    SetWindowTextW(launcher.status, window ? L"Roleplay local. Cierra la ventana de VIMP para salir."
                                          : L"Cliente abierto. La consola muestra el estado de conexión.");
    try {
        if (const auto entry = vimp::bookmark_entry(host, port)) {
            launcher.bookmarks.remember(*entry);
            if (server_view(launcher) == history_view)
                filter_servers(launcher, &*entry);
        }
    } catch (const std::exception &) {
        SetWindowTextW(launcher.status, L"Cliente abierto. No se pudo guardar el historial.");
    }
}

void refresh_directory(Launcher &launcher) {
    if (launcher.pending.valid())
        return;
    if (server_view(launcher) != 0) {
        SendMessageW(launcher.view, CB_SETCURSEL, 0, 0);
        filter_servers(launcher, nullptr);
    }
    auto url = field_text(launcher.directory);
    launcher.pendingOrigin = url;
    launcher.pending = std::async(std::launch::async, vimp::fetch_directory, std::move(url));
    SetTimer(launcher.window, client_timer, 16, nullptr);
    EnableWindow(launcher.refresh, FALSE);
    SetWindowTextW(launcher.status, L"Consultando el directorio…");
}

const vimp::DirectoryEntry *selected_server(const Launcher &launcher) {
    const auto row = SendMessageW(launcher.servers, CB_GETCURSEL, 0, 0);
    if (row == CB_ERR)
        return nullptr;
    const auto index = SendMessageW(launcher.servers, CB_GETITEMDATA, static_cast<WPARAM>(row), 0);
    const auto &entries = listed_servers(launcher);
    if (index < 0 || static_cast<std::size_t>(index) >= entries.size())
        return nullptr;
    return &entries[static_cast<std::size_t>(index)];
}

bool matches_query(const std::wstring &label, std::wstring_view query) {
    while (!query.empty()) {
        const auto separator = query.find(L" + ");
        const auto term = query.substr(0, separator);
        if (!term.empty() &&
            FindNLSStringEx(LOCALE_NAME_INVARIANT, NORM_IGNORECASE | NORM_IGNORENONSPACE,
                            label.c_str(), -1, term.data(), static_cast<int>(term.size()),
                            nullptr, nullptr, nullptr, 0) < 0)
            return false;
        if (separator == query.npos)
            break;
        query.remove_prefix(separator + 3);
    }
    return true;
}

void filter_servers(const Launcher &launcher, const vimp::DirectoryEntry *selected) {
    const auto query = field_text(launcher.filter);
    const bool browsing = server_view(launcher) == 0;
    EnableWindow(launcher.occupancy, browsing);
    EnableWindow(launcher.language, browsing);
    EnableWindow(launcher.category, browsing);
    EnableWindow(launcher.region, browsing);
    const auto region = browsing ? field_text(launcher.region) : std::wstring{};
    const auto category = browsing ? SendMessageW(launcher.category, CB_GETCURSEL, 0, 0) : 0;
    const auto language = browsing ? SendMessageW(launcher.language, CB_GETCURSEL, 0, 0) : 0;
    const auto population = browsing ? SendMessageW(launcher.occupancy, CB_GETCURSEL, 0, 0) : 0;
    const auto &entries = listed_servers(launcher);
    SendMessageW(launcher.servers, WM_SETREDRAW, FALSE, 0);
    SendMessageW(launcher.servers, CB_RESETCONTENT, 0, 0);
    SendMessageW(launcher.servers, CB_INITSTORAGE, entries.size(),
                 static_cast<LPARAM>(entries.size() * 96 * sizeof(wchar_t)));
    LRESULT selectedRow = CB_ERR;
    bool selectedOnline = true;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto &entry = entries[i];
        if (!region.empty() && std::wstring(entry.region.begin(), entry.region.end()) != region)
            continue;
        constexpr std::array categories{"", "rp", "racing", "sandbox"};
        if (category > 0 && entry.category != categories.at(static_cast<std::size_t>(category)))
            continue;
        constexpr std::array languages{"", "es", "en", "pt", "fr", "de"};
        if (language > 0 && entry.language != languages.at(static_cast<std::size_t>(language)))
            continue;
        if (population > 0 && (!entry.online || !entry.capacity ||
            ((population == 1 || population == 3) && entry.players >= entry.capacity) ||
            ((population == 2 || population == 3) && entry.players == 0)))
            continue;
        if (!matches_query(entry.label, query))
            continue;
        std::wstring prefix;
        if (browsing) {
            prefix = entry.online ? L"En línea   " : L"Sin conexión   ";
            if (entry.online && entry.capacity)
                prefix += std::to_wstring(entry.players) + L"/" + std::to_wstring(entry.capacity) + L"   ";
        }
        const auto caption = prefix + entry.label;
        const auto row = SendMessageW(launcher.servers, CB_ADDSTRING, 0,
                                      reinterpret_cast<LPARAM>(caption.c_str()));
        if (row < 0)
            continue;
        const auto rowIndex = static_cast<WPARAM>(row);
        if (SendMessageW(launcher.servers, CB_SETITEMDATA, rowIndex, static_cast<LPARAM>(i)) ==
            CB_ERR) {
            SendMessageW(launcher.servers, CB_DELETESTRING, rowIndex, 0);
            continue;
        }
        if (selected && selectedRow == CB_ERR && entry.host == selected->host &&
            entry.port == selected->port) {
            selectedRow = row;
            selectedOnline = entry.online;
        }
    }
    if (selectedRow != CB_ERR)
        SendMessageW(launcher.servers, CB_SETCURSEL, static_cast<WPARAM>(selectedRow), 0);
    const auto matched = SendMessageW(launcher.servers, CB_GETCOUNT, 0, 0) > 0;
    EnableWindow(launcher.servers, matched);
    SendMessageW(launcher.servers, WM_SETREDRAW, TRUE, 0);
    RedrawWindow(launcher.servers, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME | RDW_ALLCHILDREN);
    if (!launcher.client && !launcher.pending.valid()) {
        if (selectedRow != CB_ERR)
            SetWindowTextW(launcher.status, !selectedOnline
                ? L"El servidor ya no aparece en el directorio." : L"Servidor seleccionado. Puedes conectar.");
        else if (matched)
            SetWindowTextW(launcher.status, L"Selecciona un servidor de la lista.");
        else if (!entries.empty())
            SetWindowTextW(launcher.status, L"No hay coincidencias.");
        else
            SetWindowTextW(launcher.status, server_view(launcher) == 0
                                                ? L"No hay servidores activos."
                                                : L"No hay entradas guardadas.");
    }
}

void finish_refresh(Launcher &launcher) {
    if (!launcher.pending.valid() ||
        launcher.pending.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
        return;
    SetTimer(launcher.window, client_timer, 200, nullptr);
    EnableWindow(launcher.refresh, TRUE);
    try {
        auto entries = launcher.pending.get();
        if (launcher.loadedOrigin == launcher.pendingOrigin) {
            for (const auto &old : launcher.entries) {
                if (entries.size() == 500)
                    break;
                if (old.online && std::ranges::none_of(entries, [&](const auto &live) {
                        return live.host == old.host && live.port == old.port;
                    })) {
                    auto absent = old;
                    absent.online = false;
                    entries.push_back(std::move(absent));
                }
            }
        }
        launcher.loadedOrigin = launcher.pendingOrigin;
        launcher.nextRefresh = std::chrono::steady_clock::now() + std::chrono::seconds(15);
        std::optional<vimp::DirectoryEntry> previous;
        if (const auto *selected = selected_server(launcher))
            previous = *selected;
        launcher.entries = std::move(entries);
        filter_servers(launcher, previous ? &*previous : nullptr);
    } catch (const std::exception &) {
        launcher.loadedOrigin.clear();
        launcher.entries.clear();
        if (server_view(launcher) == 0) {
            SendMessageW(launcher.servers, CB_RESETCONTENT, 0, 0);
            EnableWindow(launcher.servers, FALSE);
        }
        SetWindowTextW(launcher.status, L"Directorio inaccesible. Revisa la URL HTTPS o el puerto local y pulsa Consultar.");
    }
}

void select_server(const Launcher &launcher) {
    if (const auto *selected = selected_server(launcher)) {
        SetWindowTextW(launcher.host, selected->host.c_str());
        SetWindowTextW(launcher.port, selected->port.c_str());
        if (!launcher.client && !launcher.pending.valid())
            SetWindowTextW(launcher.status, selected->online ? L"Servidor seleccionado. Puedes conectar."
                                                            : L"El servidor ya no aparece en el directorio.");
    }
}

void toggle_favorite(Launcher &launcher) {
    const auto entry = vimp::bookmark_entry(field_text(launcher.host), field_text(launcher.port));
    if (!entry) {
        SetWindowTextW(launcher.status, L"Escribe una dirección IPv4 y un puerto válidos.");
        return;
    }
    launcher.bookmarks.toggle_favorite(*entry);
    if (server_view(launcher) == favorites_view)
        filter_servers(launcher, &*entry);
    const auto &favorites = launcher.bookmarks.favorites();
    const auto saved = std::ranges::any_of(favorites, [&](const vimp::DirectoryEntry &favorite) {
        return favorite.host == entry->host && favorite.port == entry->port;
    });
    SetWindowTextW(launcher.status,
                   saved ? L"Servidor guardado en Favoritos." : L"Servidor quitado de Favoritos.");
}

void initialize_controls(Launcher &launcher) {
    launcher.normal = CreateFontW(-launcher.scale(16), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    launcher.title = CreateFontW(-launcher.scale(29), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    launcher.heading = CreateFontW(-launcher.scale(21), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                    DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    const auto label = [&](const wchar_t *text, int x, int y, int width, int id = 0) {
        return add_control(launcher, L"STATIC", text, SS_NOPREFIX, x, y, width, 24, id);
    };
    const auto edit = [&](const wchar_t *text, int x, int y, int width, int id, int limit,
                          DWORD flags = ES_AUTOHSCROLL) {
        auto field = add_control(launcher, L"EDIT", text, WS_TABSTOP | flags, x, y, width, 30,
                                 id, WS_EX_CLIENTEDGE);
        SendMessageW(field, EM_SETLIMITTEXT, static_cast<WPARAM>(limit), 0);
        return field;
    };
    const auto button = [&](const wchar_t *text, int x, int y, int width, int id) {
        return add_control(launcher, L"BUTTON", text, WS_TABSTOP | BS_OWNERDRAW |
                               ((id == 127 || id == 128 || id == 120) ? WS_DISABLED : 0U),
                           x, y, width, 31, id);
    };
    const auto section = [&](const wchar_t *text, int x, int width) {
        auto control = add_control(launcher, L"STATIC", text, 0, x, 116, width, 32);
        SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(launcher.heading), FALSE);
    };
    const auto version = vimp::version;
    const auto heading = add_control(launcher, L"STATIC", L"VIMP", 0, 42, 17, 90, 44, 201);
    SendMessageW(heading, WM_SETFONT, reinterpret_cast<WPARAM>(launcher.title), FALSE);
    label(std::wstring(version.begin(), version.end()).c_str(), 139, 13, 160, 202);
    launcher.ping = label(L"Ping sin muestra", 139, 39, 166, 121);
    label(L"Cuenta de jugador", 310, 6, 210, 204);
    launcher.account = edit(L"", 310, 32, 180, 113, 32);
    label(L"Contraseña", 504, 6, 200, 205);
    launcher.password = edit(L"", 504, 32, 210, 114, 128, ES_PASSWORD | ES_AUTOHSCROLL);
    launcher.login = button(L"Iniciar sesión", 728, 32, 150, 115);
    label(L"Código de alta o recuperación", 42, 78, 258, 206);
    launcher.grant = edit(L"", 310, 73, 404, 125, 43, ES_PASSWORD | ES_AUTOHSCROLL);
    launcher.activate = button(L"Aplicar código", 728, 73, 150, 126);
    launcher.profiles = add_control(launcher, L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST,
                                    310, 32, 180, 220, 116);
    launcher.saveProfile = button(L"Guardar perfil", 504, 32, 210, 117);
    ShowWindow(launcher.profiles, SW_HIDE);
    ShowWindow(launcher.saveProfile, SW_HIDE);
    section(L"Explorar servidores", 42, 350);
    label(L"Directorio de servidores", 42, 162, 300);
    launcher.directory = edit(L"http://127.0.0.1:30201", 42, 188, 288, 107, 512);
    launcher.refresh = button(L"Consultar", 342, 188, 116, refresh_button_id);
    label(L"Buscar por nombre, dirección o puerto", 42, 232, 320);
    launcher.filter = edit(L"", 42, 258, 320, directory_filter_id, 80);
    label(L"Región", 374, 232, 84);
    launcher.region = edit(L"", 374, 258, 84, 124, 2, ES_UPPERCASE);
    label(L"Mostrar", 42, 302, 180);
    launcher.view = add_control(launcher, L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST,
                                42, 328, 218, 150, server_view_id);
    for (const auto *text : {L"Directorio", L"Favoritos", L"Recientes"})
        SendMessageW(launcher.view, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text));
    SendMessageW(launcher.view, CB_SETCURSEL, 0, 0);
    button(L"Guardar o quitar favorito", 272, 326, 186, favorite_button_id);
    label(L"Servidor", 42, 370, 410);
    launcher.servers = add_control(launcher, L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST,
                                   42, 396, 416, 190, directory_list_id);
    EnableWindow(launcher.servers, FALSE);
    label(L"Ocupación", 42, 435, 130, 203);
    launcher.occupancy = add_control(launcher, L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST,
                                     42, 461, 180, 180, 118);
    for (const auto *text : {L"Todas", L"Plazas libres", L"Con jugadores", L"Con gente y sitio"})
        SendMessageW(launcher.occupancy, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text));
    SendMessageW(launcher.occupancy, CB_SETCURSEL, 0, 0);
    label(L"Idioma", 231, 435, 100);
    launcher.language = add_control(launcher, L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST,
                                    231, 461, 108, 200, 122);
    for (const auto *text : {L"Todos", L"Español", L"English", L"Português", L"Français", L"Deutsch"})
        SendMessageW(launcher.language, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text));
    SendMessageW(launcher.language, CB_SETCURSEL, 0, 0);
    label(L"Categoría", 348, 435, 110);
    launcher.category = add_control(launcher, L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST,
                                    348, 461, 110, 180, 123);
    for (const auto *text : {L"Todas", L"Roleplay", L"Carreras", L"Libre"})
        SendMessageW(launcher.category, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text));
    SendMessageW(launcher.category, CB_SETCURSEL, 0, 0);
    section(L"Conexión", 522, 310);
    label(L"Dirección IPv4", 522, 162, 220);
    launcher.host = edit(L"127.0.0.1", 522, 188, 220, 101, 15);
    label(L"Puerto", 754, 162, 104);
    launcher.port = edit(L"30120", 754, 188, 104, 102, 5, ES_NUMBER);
    label(L"Nombre del jugador", 522, 232, 300);
    launcher.player = edit(L"Player", 522, 258, 336, 103, 32);
    label(L"Modo de juego", 522, 302, 190);
    launcher.mode = add_control(launcher, L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST,
                                522, 328, 336, 132, 104);
    for (const auto *text : {L"Observar", L"Caminar", L"Conducir"})
        SendMessageW(launcher.mode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text));
    SendMessageW(launcher.mode, CB_SETCURSEL, 0, 0);
    label(L"Invitación para servidor privado", 522, 370, 336);
    launcher.invitation = edit(L"", 522, 396, 336, 109, vimp::protocol::join_ticket_size,
                               ES_PASSWORD | ES_AUTOHSCROLL);
    launcher.connect = add_control(launcher, L"BUTTON", L"Conectar", WS_TABSTOP | BS_OWNERDRAW,
                                   522, 438, 336, 35, connect_button_id);
    if (vimp::RoleplayWindow::configured(sibling_client().parent_path())) {
        launcher.localJoin = button(L"Entrar con cuenta", 522, 481, 164, 127);
        launcher.roleplayJoin = button(L"Roleplay local", 694, 481, 164, 128);
        std::error_code error;
        if (std::filesystem::is_regular_file(sibling_client().parent_path().parent_path() /
                                            "runtime/python.exe", error)) {
            ShowWindow(launcher.roleplayJoin, SW_HIDE);
            launcher.demo = button(L"Probar Roleplay", 694, 481, 164, 129);
        }
        EnableWindow(launcher.roleplayJoin, FALSE);
    } else {
        launcher.localJoin = button(L"Entrar con cuenta local", 522, 481, 336, 127);
    }
    EnableWindow(launcher.localJoin, FALSE);
    launcher.status = add_control(launcher, L"STATIC", L"Consulta el directorio o introduce una dirección.",
                                  SS_NOPREFIX, 24, 537, 460, 55, 105);
    button(L"Fijar destino", 522, 548, 152, 119);
    launcher.quick = button(L"Conexión rápida", 686, 548, 172, 120);
    launcher.accessibility.name(launcher.host, L"Dirección IPv4");
    launcher.accessibility.name(launcher.port, L"Puerto");
    launcher.accessibility.name(launcher.player, L"Nombre del jugador");
    launcher.accessibility.name(launcher.mode, L"Modo de juego");
    launcher.accessibility.name(launcher.invitation, L"Invitación para servidor privado");
    launcher.accessibility.name(launcher.directory, L"Directorio de servidores");
    launcher.accessibility.name(launcher.filter, L"Buscar por nombre, dirección o puerto");
    launcher.accessibility.name(launcher.view, L"Mostrar servidores");
    launcher.accessibility.name(launcher.servers, L"Servidor");
    launcher.accessibility.name(launcher.occupancy, L"Ocupación");
    launcher.accessibility.name(launcher.language, L"Idioma");
    launcher.accessibility.name(launcher.category, L"Categoría");
    launcher.accessibility.name(launcher.profiles, L"Perfil de jugador");
    launcher.accessibility.name(launcher.account, L"Cuenta de jugador");
    launcher.accessibility.name(launcher.password, L"Contraseña");
    launcher.accessibility.name(launcher.grant, L"Código de alta o recuperación");
    launcher.accessibility.name(launcher.region, L"Región de dos letras");
    SendMessageW(launcher.region, EM_SETCUEBANNER, FALSE, reinterpret_cast<LPARAM>(L"ES, CO…"));
    EnableWindow(launcher.quick, FALSE);
    try {
        launcher.bookmarks.load();
        std::size_t index = 0;
        for (auto control : {launcher.mode, launcher.occupancy, launcher.language, launcher.category}) {
            const auto value = launcher.bookmarks.preferences()[index++];
            SendMessageW(control, CB_SETCURSEL, static_cast<WPARAM>(value), 0);
        }
        EnableWindow(launcher.quick, launcher.bookmarks.quick().has_value());
    } catch (const std::exception &) {
        SetWindowTextW(launcher.status, L"No se pudieron leer los servidores guardados.");
    }
    if (!SetTimer(launcher.window, client_timer, 200, nullptr))
        throw std::runtime_error("Process timer unavailable");
}

void show_profiles(Launcher &launcher) {
    SendMessageW(launcher.profiles, CB_RESETCONTENT, 0, 0);
    const auto player = field_text(launcher.player);
    for (const auto &profile : launcher.session.profiles) {
        const auto row = SendMessageW(launcher.profiles, CB_ADDSTRING, 0,
                                      reinterpret_cast<LPARAM>(profile.name.c_str()));
        if (row >= 0 && profile.name == player)
            SendMessageW(launcher.profiles, CB_SETCURSEL, static_cast<WPARAM>(row), 0);
    }
    EnableWindow(launcher.profiles, !launcher.session.profiles.empty());
}

void display_session(Launcher &launcher, const wchar_t *status) {
    const bool signedIn = !launcher.session.token.empty();
    if (!signedIn && (launcher.signingOut || (GetWindowLongPtrW(launcher.profiles, GWL_STYLE) & WS_VISIBLE))) {
        SetWindowTextW(launcher.player, L"Player");
        SetWindowTextW(launcher.invitation, L"");
        SendMessageW(launcher.mode, CB_SETCURSEL, 0, 0);
    }
    for (auto field : {launcher.account, launcher.password})
        ShowWindow(field, signedIn ? SW_HIDE : SW_SHOW);
    for (auto field : {launcher.profiles, launcher.saveProfile})
        ShowWindow(field, signedIn ? SW_SHOW : SW_HIDE);
    SetDlgItemTextW(launcher.window, 204, signedIn ? L"Mis perfiles" : L"Cuenta de jugador");
    SetDlgItemTextW(launcher.window, 205, signedIn ? launcher.session.account.c_str() : L"Contraseña");
    show_profiles(launcher);
    SetWindowTextW(launcher.login, signedIn ? L"Cerrar sesión" : L"Iniciar sesión");
    EnableWindow(launcher.login, TRUE);
    EnableWindow(launcher.directory, !signedIn);
    EnableWindow(launcher.account, !signedIn);
    EnableWindow(launcher.password, !signedIn);
    EnableWindow(launcher.grant, !signedIn);
    EnableWindow(launcher.activate, !signedIn);
    update_join_controls(launcher);
    SetWindowTextW(launcher.status, status);
}

void authenticate(Launcher &launcher, bool activate) {
    if (launcher.authenticating.valid() || (activate && !launcher.session.token.empty()))
        return;
    launcher.activating = activate;
    launcher.signingOut = !launcher.session.token.empty();
    if (launcher.signingOut) {
        launcher.requestedPort.clear();
        launcher.roleplay.stop();
        EnableWindow(launcher.localJoin, FALSE);
        if (launcher.roleplayJoin)
            EnableWindow(launcher.roleplayJoin, FALSE);
        launcher.authenticating = std::async(std::launch::async, vimp::sign_out_player,
                                             std::move(launcher.session));
        launcher.session = {};
    } else {
        auto code = field_text(launcher.grant);
        if (activate != !code.empty()) {
            SetWindowTextW(launcher.status, activate ? L"Introduce el código que te dio el administrador."
                : L"Usa Aplicar código o borra el código para iniciar sesión.");
            return;
        }
        SetWindowTextW(launcher.grant, L"");
        auto password = field_text(launcher.password);
        SetWindowTextW(launcher.password, L"");
        launcher.authenticating = std::async(std::launch::async, vimp::authenticate_player,
            field_text(launcher.directory), field_text(launcher.account), std::move(password), std::move(code));
    }
    for (HWND field : {launcher.directory, launcher.account, launcher.password, launcher.login,
                       launcher.grant, launcher.activate})
        EnableWindow(field, FALSE);
    SetWindowTextW(launcher.status, L"Comprobando la sesión con el directorio…");
}

void join_with_account(Launcher &launcher, bool window) {
    if (window && !roleplay_ready(launcher))
        return;
    if (launcher.client || launcher.requestingTicket.valid() || launcher.authenticating.valid() ||
        launcher.session.token.empty() || std::chrono::steady_clock::now() >= launcher.expiry)
        return;
    const auto port = field_text(launcher.port);
    const auto target = vimp::bookmark_entry(field_text(launcher.host), port);
    if (!target || target->host != L"127.0.0.1" ||
        field_text(launcher.directory) != launcher.session.origin) {
        SetWindowTextW(launcher.status, L"Usa 127.0.0.1 y el puerto del servidor privado local.");
        return;
    }
    if (GetWindowTextLengthW(launcher.invitation)) {
        SetWindowTextW(launcher.status, L"Usa Conectar o borra la invitación manual antes de entrar con cuenta.");
        return;
    }
    launcher.requestedWindow = window;
    launcher.requestedPort = port;
    launcher.requestingTicket = std::async(std::launch::async, vimp::request_local_invitation,
                                          launcher.session, static_cast<unsigned>(std::stoul(target->port)));
    update_join_controls(launcher);
    SetWindowTextW(launcher.status, L"Solicitando acceso con la cuenta local…");
}

void poll_session(Launcher &launcher) {
    using Clock = std::chrono::steady_clock;
    if (launcher.authenticating.valid() &&
        launcher.authenticating.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        try {
            launcher.session = launcher.authenticating.get();
            launcher.expiry = Clock::now() + std::chrono::seconds(launcher.session.seconds);
            display_session(launcher, launcher.activating
                ? L"Cuenta actualizada. Inicia sesión con tu nueva contraseña."
                : launcher.signingOut ? L"Sesión de jugador cerrada."
                                                        : L"Cuenta de jugador verificada.");
        } catch (const std::exception &) {
            launcher.session = {};
            display_session(launcher, launcher.activating
                ? L"Revisa el directorio, la cuenta, el código y la contraseña de 12 a 128 caracteres."
                : launcher.signingOut
                ? L"Sesión local cerrada. No se pudo confirmar el cierre remoto."
                : L"No se pudo iniciar sesión. Revisa la cuenta, contraseña y directorio.");
        }
    }
    if (launcher.saving.valid() && launcher.saving.wait_for(std::chrono::seconds(0)) ==
                                      std::future_status::ready) {
        EnableWindow(launcher.login, TRUE);
        EnableWindow(launcher.saveProfile, TRUE);
        try {
            auto profiles = launcher.saving.get();
            if (!launcher.session.token.empty()) {
                launcher.session.profiles = std::move(profiles);
                show_profiles(launcher);
                SetWindowTextW(launcher.status, L"Perfil guardado en tu cuenta.");
            }
        } catch (const std::exception &) {
            SetWindowTextW(launcher.status, L"Revisa la sesión, el nombre y el límite de 12 perfiles.");
        }
    }
    if (!launcher.session.token.empty() && Clock::now() >= launcher.expiry) {
        launcher.requestedPort.clear();
        launcher.roleplay.stop();
        launcher.session = {};
        display_session(launcher, L"Tu sesión ha caducado. Vuelve a iniciar sesión.");
    }
    if (launcher.requestingTicket.valid() &&
        launcher.requestingTicket.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        try {
            auto ticket = launcher.requestingTicket.get();
            launch_client(launcher, std::move(ticket), launcher.requestedWindow);
        } catch (const std::exception &) {
            SetWindowTextW(launcher.status, L"Acceso local fallido. Revisa el directorio, el vínculo de cuenta y el puerto.");
        }
        launcher.requestedPort.clear();
        update_join_controls(launcher);
    }
}

LRESULT CALLBACK handle_window(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_NCCREATE) {
        const auto &creation = *reinterpret_cast<CREATESTRUCTW *>(lparam);
        SetWindowLongPtrW(window, GWLP_USERDATA,
                          reinterpret_cast<LONG_PTR>(creation.lpCreateParams));
    }
    auto *launcher = reinterpret_cast<Launcher *>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (!launcher)
        return DefWindowProcW(window, message, wparam, lparam);
    switch (message) {
    case WM_CREATE:
        launcher->window = window;
        try {
            initialize_controls(*launcher);
        } catch (const std::exception &) {
            return -1;
        }
        return 0;
    case WM_ERASEBKGND: {
        auto dc = reinterpret_cast<HDC>(wparam);
        auto fill = [&](int x, int y, int right, int bottom, HBRUSH brush) {
            RECT area{launcher->scale(x), launcher->scale(y), launcher->scale(right),
                      launcher->scale(bottom)};
            FillRect(dc, &area, brush);
        };
        fill(0, 0, layout_width, layout_height, launcher->mist);
        fill(0, 0, layout_width, 76 + account_row, launcher->navy);
        fill(23, 25, 30, 53, launcher->accent);
        fill(20, 98 + account_row, 480, 520 + account_row, GetSysColorBrush(COLOR_WINDOW));
        fill(500, 98 + account_row, 880, 520 + account_row, GetSysColorBrush(COLOR_WINDOW));
        return TRUE;
    }
    case WM_CTLCOLORSTATIC: {
        auto dc = reinterpret_cast<HDC>(wparam);
        const int id = GetDlgCtrlID(reinterpret_cast<HWND>(lparam));
        const bool header = id == 201 || id == 202 || id == 204 || id == 205 || id == 206 || id == 121;
        SetTextColor(dc, header ? (id == 201 ? RGB(255,255,255) : RGB(141,239,222))
                                : (id == 105 ? RGB(22,50,77) : GetSysColor(COLOR_WINDOWTEXT)));
        SetBkMode(dc, TRANSPARENT);
        return reinterpret_cast<LRESULT>(header ? launcher->navy : id == 105 ? launcher->mist
                                                                             : GetSysColorBrush(COLOR_WINDOW));
    }
    case WM_DRAWITEM: {
        const auto &item = *reinterpret_cast<DRAWITEMSTRUCT *>(lparam);
        if (item.CtlType != ODT_BUTTON)
            break;
        const bool primary = item.CtlID == connect_button_id;
        RECT area = item.rcItem;
        const bool disabled = item.itemState & ODS_DISABLED;
        const bool pressed = item.itemState & ODS_SELECTED;
        const auto background = disabled ? launcher->mist : pressed ? launcher->navy :
                                primary ? launcher->accent : launcher->mist;
        FillRect(item.hDC, &area, background);
        SetTextColor(item.hDC, pressed ? RGB(255,255,255) : disabled ? RGB(77,92,110) : RGB(14,32,55));
        SetBkMode(item.hDC, TRANSPARENT);
        const auto old = SelectObject(item.hDC, primary ? launcher->heading : launcher->normal);
        wchar_t caption[96]{};
        GetWindowTextW(item.hwndItem, caption, 96);
        DrawTextW(item.hDC, primary && disabled ? L"Cliente abierto" : caption, -1, &area,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(item.hDC, old);
        if (item.itemState & ODS_FOCUS) {
            InflateRect(&area, -4, -4);
            DrawFocusRect(item.hDC, &area);
        }
        return TRUE;
    }
    case DM_GETDEFID:
        return MAKELRESULT(connect_button_id, DC_HASDEFID);
    case WM_COMMAND:
        if (HIWORD(wparam) == EN_CHANGE && launcher->requestingTicket.valid() &&
            (LOWORD(wparam) == 101 || LOWORD(wparam) == 102 || LOWORD(wparam) == 107 ||
             LOWORD(wparam) == 109))
            launcher->requestedPort.clear();
        if (LOWORD(wparam) == 129 && HIWORD(wparam) == BN_CLICKED) {
            if (!launcher->demo || launcher->client || launcher->requestingTicket.valid() ||
                launcher->authenticating.valid() || !launcher->session.token.empty() ||
                !roleplay_ready(*launcher))
                return 0;
            try {
                JoinEnvironment clear(L"");
                launcher->client = launcher->roleplay.start(sibling_client().parent_path(), L"", L"",
                                                            launcher->latency.create(), L"", true);
                update_join_controls(*launcher);
                SetWindowTextW(launcher->status, L"Prueba local temporal. Los datos se descartan al salir.");
            } catch (const std::exception &) {
                launcher->latency.reset();
                SetWindowTextW(launcher->status, L"Comprueba que has extraído el ZIP completo en una carpeta nueva.");
            }
            return 0;
        }
        if ((LOWORD(wparam) == 127 || LOWORD(wparam) == 128) && HIWORD(wparam) == BN_CLICKED) {
            try {
                join_with_account(*launcher, LOWORD(wparam) == 128);
            } catch (const std::exception &) {
                SetWindowTextW(launcher->status, L"No se pudo solicitar la invitación local.");
            }
            return 0;
        }
        if (HIWORD(wparam) == EN_CHANGE && launcher->password &&
            (LOWORD(wparam) == 107 || LOWORD(wparam) == 113) &&
            (GetWindowTextLengthW(launcher->password) ||
             (launcher->grant && GetWindowTextLengthW(launcher->grant)))) {
            if (launcher->grant)
                SetWindowTextW(launcher->grant, L"");
            SetWindowTextW(launcher->password, L"");
            SetWindowTextW(launcher->status, L"Directorio o cuenta cambiados. Introduce la contraseña de nuevo.");
            return 0;
        }
        if (HIWORD(wparam) == EN_CHANGE && launcher->invitation &&
            (LOWORD(wparam) == 101 || LOWORD(wparam) == 102 || LOWORD(wparam) == 103) &&
            GetWindowTextLengthW(launcher->invitation)) {
            SetWindowTextW(launcher->invitation, L"");
            SetWindowTextW(launcher->status, L"Destino o jugador cambiado. Introduce de nuevo la invitación.");
            return 0;
        }
        if (HIWORD(wparam) == CBN_SELCHANGE && (LOWORD(wparam) == 104 || LOWORD(wparam) == 118 ||
                LOWORD(wparam) == 122 || LOWORD(wparam) == 123)) {
            try {
                vimp::WindowsBookmarks::Preferences choices{};
                std::size_t index = 0;
                for (auto control : {launcher->mode, launcher->occupancy, launcher->language, launcher->category})
                    choices[index++] = static_cast<int>(SendMessageW(control, CB_GETCURSEL, 0, 0));
                launcher->bookmarks.save_preferences(choices);
            } catch (...) {
                SetWindowTextW(launcher->status, L"Revisa los permisos para guardar tus preferencias.");
                return 0;
            }
            if (LOWORD(wparam) == 104)
                return 0;
        }
        if (LOWORD(wparam) == 119 && HIWORD(wparam) == BN_CLICKED) {
            try {
                const auto target = vimp::bookmark_entry(field_text(launcher->host), field_text(launcher->port));
                if (!target)
                    throw std::invalid_argument("Invalid destination");
                launcher->bookmarks.set_quick(*target);
                update_join_controls(*launcher);
                SetWindowTextW(launcher->status, (L"Conexión rápida a " + target->label).c_str());
            } catch (const std::exception &) {
                SetWindowTextW(launcher->status, L"Revisa la dirección y el puerto para fijar el destino.");
            }
            return 0;
        }
        if (LOWORD(wparam) == 120 && HIWORD(wparam) == BN_CLICKED) {
            const auto &target = launcher->bookmarks.quick();
            if (!target || launcher->client || launcher->requestingTicket.valid())
                return 0;
            try {
                const bool changed = field_text(launcher->host) != target->host ||
                                     field_text(launcher->port) != target->port;
                const bool requireTicket = changed && GetWindowTextLengthW(launcher->invitation);
                if (changed) {
                    SetWindowTextW(launcher->host, target->host.c_str());
                    SetWindowTextW(launcher->port, target->port.c_str());
                }
                if (requireTicket) {
                    SetWindowTextW(launcher->invitation, L"");
                    SetWindowTextW(launcher->status, L"Destino cambiado. Introduce su invitación antes de conectar.");
                    return 0;
                }
                launch_client(*launcher);
            } catch (const std::exception &) {
                SetWindowTextW(launcher->status, L"No se pudo iniciar la conexión rápida.");
            }
            return 0;
        }
        if (LOWORD(wparam) == 116 && HIWORD(wparam) == CBN_SELCHANGE) {
            const auto row = SendMessageW(launcher->profiles, CB_GETCURSEL, 0, 0);
            if (row >= 0 && static_cast<std::size_t>(row) < launcher->session.profiles.size()) {
                const auto &profile = launcher->session.profiles[static_cast<std::size_t>(row)];
                SetWindowTextW(launcher->player, profile.name.c_str());
                SendMessageW(launcher->mode, CB_SETCURSEL, profile.mode, 0);
                SetWindowTextW(launcher->invitation, L"");
                SetWindowTextW(launcher->status, L"Perfil seleccionado.");
            }
            return 0;
        }
        if (LOWORD(wparam) == 117 && HIWORD(wparam) == BN_CLICKED) {
            if (launcher->session.token.empty() || launcher->saving.valid())
                return 0;
            try {
                const auto mode = SendMessageW(launcher->mode, CB_GETCURSEL, 0, 0);
                launcher->saving = std::async(std::launch::async, vimp::save_profile,
                    launcher->session, field_text(launcher->player), static_cast<unsigned>(mode));
                EnableWindow(launcher->saveProfile, FALSE);
                EnableWindow(launcher->login, FALSE);
            } catch (const std::exception &) {
                SetWindowTextW(launcher->status, L"No se pudo iniciar el guardado del perfil.");
            }
            return 0;
        }
        if ((LOWORD(wparam) == 115 || LOWORD(wparam) == 126) && HIWORD(wparam) == BN_CLICKED) {
            try {
                authenticate(*launcher, LOWORD(wparam) == 126);
            } catch (const std::exception &) {
                display_session(*launcher, L"No se pudo procesar la sesión.");
            }
            return 0;
        }
        if (LOWORD(wparam) == connect_button_id && HIWORD(wparam) == BN_CLICKED) {
            try {
                launch_client(*launcher);
            } catch (const std::exception &) {
                SetWindowTextW(launcher->status, L"No se pudo preparar el cliente.");
            }
            return 0;
        }
        if (LOWORD(wparam) == refresh_button_id && HIWORD(wparam) == BN_CLICKED) {
            try {
                refresh_directory(*launcher);
            } catch (const std::exception &) {
                SetWindowTextW(launcher->status, L"No se pudo iniciar la consulta.");
            }
            return 0;
        }
        if (LOWORD(wparam) == directory_list_id && HIWORD(wparam) == CBN_SELCHANGE) {
            select_server(*launcher);
            return 0;
        }
        if (LOWORD(wparam) == server_view_id && HIWORD(wparam) == CBN_SELCHANGE) {
            try {
                filter_servers(*launcher, nullptr);
            } catch (const std::exception &) {
                SetWindowTextW(launcher->status, L"No se pudo mostrar la lista de servidores.");
            }
            return 0;
        }
        if (LOWORD(wparam) == favorite_button_id && HIWORD(wparam) == BN_CLICKED) {
            try {
                toggle_favorite(*launcher);
            } catch (const std::exception &) {
                SetWindowTextW(launcher->status, L"No se pudo guardar la lista de favoritos.");
            }
            return 0;
        }
        if ((((LOWORD(wparam) == directory_filter_id || LOWORD(wparam) == 124) && HIWORD(wparam) == EN_CHANGE) ||
             ((LOWORD(wparam) == 118 || LOWORD(wparam) == 122 || LOWORD(wparam) == 123) && HIWORD(wparam) == CBN_SELCHANGE)) && launcher->occupancy) {
            try {
                filter_servers(*launcher, selected_server(*launcher));
            } catch (const std::exception &) {
                SetWindowTextW(launcher->status, L"No se pudo filtrar el directorio.");
            }
            return 0;
        }
        break;
    case WM_CLOSE:
        if (launcher->roleplay.active()) {
            launcher->closing = true;
            launcher->roleplay.stop();
            EnableWindow(window, FALSE);
            SetWindowTextW(launcher->status, L"Cerrando Roleplay…");
            return 0;
        }
        break;
    case WM_TIMER:
        launcher->roleplay.poll();
        poll_session(*launcher);
        if (wparam == client_timer) {
            finish_refresh(*launcher);
            if (!launcher->pending.valid() && !launcher->loadedOrigin.empty() &&
                std::chrono::steady_clock::now() >= launcher->nextRefresh && server_view(*launcher) == 0) {
                try {
                    if (launcher->loadedOrigin == field_text(launcher->directory))
                        refresh_directory(*launcher);
                } catch (const std::exception &) {
                    launcher->loadedOrigin.clear();
                }
            }
        }
        if (wparam == client_timer && launcher->client) {
            const LONG sample = launcher->latency.sample();
            if (sample != launcher->lastSample) {
                launcher->lastSample = sample;
                wchar_t label[48]{};
                if (sample > 0 && sample <= 600001)
                    swprintf_s(label, 48, L"Ping %ld,%ld ms", (sample - 1) / 10, (sample - 1) % 10);
                SetWindowTextW(launcher->ping, label[0] ? label : L"Ping sin muestra");
            }
        }
        if (wparam == client_timer && launcher->client &&
            WaitForSingleObject(launcher->client, 0) == WAIT_OBJECT_0) {
            DWORD code = 0;
            GetExitCodeProcess(launcher->client, &code);
            CloseHandle(launcher->client);
            launcher->client = nullptr;
            const bool roleplay = launcher->roleplay.active();
            launcher->roleplay.reset();
            if (launcher->closing) {
                DestroyWindow(window);
                return 0;
            }
            launcher->latency.reset();
            launcher->lastSample = 0;
            SetWindowTextW(launcher->ping, L"Ping sin muestra");
            update_join_controls(*launcher);
            const auto *failure = roleplay ? L"Error de Roleplay. Revisa el servidor, el SDK y WebView2."
                                           : L"Conexión fallida. Comprueba IP, puerto e invitación y vuelve a conectar.";
            SetWindowTextW(launcher->status, code ? failure : L"Sesión cerrada.");
        }
        return 0;
    case WM_DESTROY:
        KillTimer(window, client_timer);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}
} // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR arguments, int show) {
    const auto startup = vimp::update(sibling_client().parent_path(), arguments);
    if (startup.finished)
        return startup.code;
    SetProcessDPIAware();
    Launcher launcher{instance};
    launcher.dpi = GetDpiForSystem();
    WNDCLASSW type{};
    type.lpfnWndProc = handle_window;
    type.hInstance = instance;
    type.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    type.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    type.lpszClassName = class_name;
    if (!RegisterClassW(&type))
        return 1;
    RECT size{0, 0, launcher.scale(layout_width), launcher.scale(layout_height)};
    AdjustWindowRectExForDpi(&size, window_style, FALSE, 0, launcher.dpi);
    const auto window = CreateWindowExW(
        0, class_name, L"VIMP", window_style, CW_USEDEFAULT, CW_USEDEFAULT, size.right - size.left,
        size.bottom - size.top, nullptr, nullptr, instance, &launcher);
    if (!window)
        return 1;
    if (std::string_view(arguments) == "--vimp-health") {
        DestroyWindow(window);
        return 0;
    }
    if (startup.notice)
        SetWindowTextW(launcher.status, startup.notice);
    ShowWindow(window, show);
    SetFocus(launcher.host);
    MSG message{};
    BOOL result = FALSE;
    while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0) {
        if (!IsDialogMessageW(window, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    return result < 0 ? 1 : static_cast<int>(message.wParam);
}
// ROCLIC
