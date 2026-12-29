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
#include "launcher/windows_desktop.hpp"
#include <shellapi.h>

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
using vimp::Screen;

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
    HWND phase{}, leave{}, retries{};
    bool leaving = false, backgroundClient = false;
    vimp::WindowsLatency::Phase lastPhase = vimp::WindowsLatency::Phase::unknown;
    vimp::Desktop desktop{};
    HWND command{}, logs{}, details{}, diagnostics{};
    UINT dpi = 96;
    ~Launcher() {
        if (client) CloseHandle(client);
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
    if (!launcher.client) {
        launcher.leaving = false;
        launcher.lastPhase = vimp::WindowsLatency::Phase::unknown;
        SetWindowTextW(launcher.phase,L"");
        EnableWindow(launcher.leave,FALSE);
    } else if (launcher.lastPhase == vimp::WindowsLatency::Phase::unknown) {
        SetWindowTextW(launcher.phase,L"Iniciando…");
        EnableWindow(launcher.leave,launcher.roleplay.active() && !launcher.leaving);
    }
    EnableWindow(launcher.quick, ready && launcher.bookmarks.quick().has_value());
    EnableWindow(launcher.localJoin, ready && !launcher.session.token.empty());
    if (launcher.demo)
        EnableWindow(launcher.demo, ready && launcher.session.token.empty() && !launcher.authenticating.valid());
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
    const auto retries = SendMessageW(launcher.retries,CB_GETCURSEL,0,0);
    if (invitation.empty() && retries > 0 && retries <= 5)
        command += L" --reconnect-attempts " + std::to_wstring(retries);
    command += L" --launcher-rtt " + launcher.latency.create();
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    const bool interactive = mode == 1 || mode == 2;
    if (interactive) {
        startup.dwFlags = STARTF_USESHOWWINDOW;
        startup.wShowWindow = SW_SHOWMINNOACTIVE;
    }
    PROCESS_INFORMATION process{};
    const auto directory = executable.parent_path();
    DWORD errorCode = 0;
    {
        JoinEnvironment environment(invitation);
        SecureZeroMemory(invitation.data(), invitation.size() * sizeof(wchar_t));
        if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE,
                            interactive ? CREATE_NEW_CONSOLE : CREATE_NO_WINDOW,
                            nullptr, directory.c_str(), &startup, &process))
            errorCode = GetLastError();
    }
    if (errorCode) {
        const auto message =
            L"No se pudo abrir vimp-client.exe. Código " + std::to_wstring(errorCode) + L".";
        SetWindowTextW(launcher.status, message.c_str());
        return nullptr;
    }
    CloseHandle(process.hThread);
    launcher.backgroundClient = !interactive;
    return process.hProcess;
}

void update_home_counts(const Launcher &launcher) {
    const auto update = [&](int id, const wchar_t *title, std::size_t count) {
        const auto caption = std::wstring(title) + L" (" + std::to_wstring(count) + L")";
        SetDlgItemTextW(launcher.window, id, caption.c_str());
    };
    update(311, L"Favoritos", launcher.bookmarks.favorites().size());
    update(312, L"Recientes", launcher.bookmarks.history().size());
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
        : launcher.backgroundClient ? L"Cliente en segundo plano. Usa Desconectar para salir."
                                    : L"Abre la consola minimizada para usar los controles.");
    try {
        if (const auto entry = vimp::bookmark_entry(host, port)) {
            launcher.bookmarks.remember(*entry);
            update_home_counts(launcher);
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
    EnableWindow(GetDlgItem(launcher.window,316),FALSE);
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

unsigned free_slots(const vimp::DirectoryEntry &entry) {
    return entry.online && entry.players < entry.capacity ? entry.capacity - entry.players : 0;
}

void server_details(const Launcher &launcher) {
    const auto *entry = selected_server(launcher);
    const auto count = SendMessageW(launcher.servers,CB_GETCOUNT,0,0);
    std::wstring summary = count > 0 ? std::to_wstring(count) + L" destinos disponibles. Elige uno para ver sus datos."
                                    : L"Sin resultados. Revisa la lista y los filtros.";
    if (entry) {
        summary = entry->host + L":" + entry->port;
        if (server_view(launcher) == 0) {
            summary += entry->online ? L"    ·    En línea" : L"    ·    Sin conexión";
            if (entry->online && entry->capacity) {
                const auto slots = free_slots(*entry);
                summary += L"   ·   " + std::to_wstring(entry->players) + L"/" +
                           std::to_wstring(entry->capacity) + L"   ·   ";
                if (!slots) summary += L"Completo";
                else summary += std::to_wstring(slots) + (slots == 1 ? L" plaza libre" : L" plazas libres");
            } else if (entry->online) {
                summary += L"   ·   Capacidad desconocida";
            }
            summary += L"\r\n";
            for (const auto *value : {&entry->region,&entry->language,&entry->category})
                if (!value->empty()) summary += std::wstring(value->begin(),value->end()) + L"   ";
            summary += entry->tags;
        } else summary += L"    ·    Destino guardado, estado sin comprobar";
    }
    SetWindowTextW(launcher.details,summary.c_str());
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
    const bool repaint = launcher.desktop.page == Screen::servers;
    if (repaint) SendMessageW(launcher.servers, WM_SETREDRAW, FALSE, 0);
    SendMessageW(launcher.servers, CB_RESETCONTENT, 0, 0);
    SendMessageW(launcher.servers, CB_INITSTORAGE, entries.size(),
                 static_cast<LPARAM>(entries.size() * 96 * sizeof(wchar_t)));
    LRESULT selectedRow = CB_ERR;
    bool selectedOnline = true;
    bool hasVacancies = false;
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
        if (!matches_query(entry.tags.empty() ? entry.label : entry.label + entry.tags, query))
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
        hasVacancies = hasVacancies || free_slots(entry) > 0;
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
    EnableWindow(GetDlgItem(launcher.window,316),hasVacancies && browsing && !launcher.pending.valid());
    if (repaint) SendMessageW(launcher.servers, WM_SETREDRAW, TRUE, 0);
    server_details(launcher);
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
        if (launcher.pendingOrigin != field_text(launcher.directory)) {
            SetWindowTextW(launcher.status,L"Directorio cambiado. Pulsa Consultar de nuevo.");
            return;
        }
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
            SetWindowTextW(launcher.details,L"No se pudo consultar el directorio.");
        }
        SetWindowTextW(launcher.status, L"Directorio inaccesible. Revisa la URL HTTPS o el puerto local y pulsa Consultar.");
    }
}

void select_server(const Launcher &launcher) {
    server_details(launcher);
    if (const auto *selected = selected_server(launcher)) {
        SetWindowTextW(launcher.host, selected->host.c_str());
        SetWindowTextW(launcher.port, selected->port.c_str());
        if (!launcher.client && !launcher.pending.valid())
            SetWindowTextW(launcher.status, server_view(launcher) != 0 ? L"Destino guardado seleccionado." : selected->online ? L"Servidor seleccionado. Puedes conectar."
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
    update_home_counts(launcher);
    if (server_view(launcher) == favorites_view)
        filter_servers(launcher, &*entry);
    const auto &favorites = launcher.bookmarks.favorites();
    const auto saved = std::ranges::any_of(favorites, [&](const vimp::DirectoryEntry &favorite) {
        return favorite.host == entry->host && favorite.port == entry->port;
    });
    SetWindowTextW(launcher.status,
                   saved ? L"Servidor guardado en Favoritos." : L"Servidor quitado de Favoritos.");
}

void append_log(const Launcher &app, const wchar_t *value) {
    if (!app.logs || !value || !*value) return;
    SYSTEMTIME now{};
    GetLocalTime(&now);
    wchar_t row[640]{};
    swprintf_s(row, 640, L"  %02u:%02u:%02u   %.510s\r\n", static_cast<unsigned>(now.wHour),
               static_cast<unsigned>(now.wMinute), static_cast<unsigned>(now.wSecond), value);
    if (GetWindowTextLengthW(app.logs) > 28000) SetWindowTextW(app.logs, L"");
    SendMessageW(app.logs, EM_SETSEL, static_cast<WPARAM>(-1), -1);
    SendMessageW(app.logs, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(row));
    SendMessageW(app.logs, EM_SCROLLCARET, 0, 0);
}

LRESULT CALLBACK log_status(HWND control, UINT message, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    if (message == WM_SETTEXT) append_log(*reinterpret_cast<Launcher *>(data), reinterpret_cast<const wchar_t *>(lp));
    if (message == WM_NCDESTROY) RemoveWindowSubclass(control, log_status, id);
    return DefSubclassProc(control, message, wp, lp);
}

void diagnose(const Launcher &app) {
    const auto bin = sibling_client().parent_path();
    const auto version = vimp::version;
    std::wstring report = L"  VIMP " + std::wstring(version.begin(), version.end()) + L"  /  Windows x64\r\n";
    for (const auto *file : {L"vimp-client.exe", L"vimp-server.exe", L"vimp-resource.exe", L"updates.json"}) {
        const bool client = std::wstring_view(file) == L"vimp-client.exe";
        const auto path = bin / file;
        std::error_code error;
        const bool regular = std::filesystem::is_regular_file(path, error);
        const auto size = regular ? std::filesystem::file_size(path, error) : 0;
        const bool inaccessible = error && error != std::errc::no_such_file_or_directory;
        if (client) {
            if (inaccessible) report += L"  No se pudo consultar el cliente.";
            else if (!regular) report += L"  Falta el cliente para conectar.";
            else if (!size) report += L"  Cliente incompleto: archivo vacío.";
            else report += L"  Cliente detectado. Integridad sin comprobar.";
            report += L"\r\n\r\n";
        }
        report += L"  " + std::wstring(file) + L"    ·    ";
        if (inaccessible) report += L"sin acceso";
        else if (!regular) report += client ? L"ausente" : L"ausente (opcional)";
        else if (!size) report += L"archivo vacío";
        else report += std::to_wstring(1 + (size - 1) / 1024) + L" KiB";
        report += L"\r\n";
    }
    report += app.desktop.portable ? L"  Roleplay de prueba disponible" : L"  Sin paquete de prueba integrado";
    report += L"\r\n\r\n  Abre Descargas y reparación para elegir el paquete correspondiente.";
    report += L"\r\n\r\n  Carpeta del launcher\r\n  " + bin.wstring();
    const auto panel = vimp::operator_panel(field_text(app.directory));
    SetDlgItemTextW(app.window,329,panel.empty() ? L"Revisa la URL en Servidores." : panel.c_str());
    EnableWindow(GetDlgItem(app.window,328),panel == L"http://127.0.0.1:30201/panel");
    SetWindowTextW(app.diagnostics, report.c_str());
}

void show_page(Launcher &app, Screen page) {
    if (app.desktop.page == Screen::account && page != Screen::account) {
        SetWindowTextW(app.password,L"");
        SetWindowTextW(app.grant,L"");
    }
    if (page == Screen::settings) diagnose(app);
    if (page == Screen::account) {
        const auto &name = app.session.account;
        app.desktop.initials = app.desktop.signedIn ? name.substr(0,2) : L"?";
        SetDlgItemTextW(app.window,215,app.desktop.signedIn ? name.c_str() : L"Invitado");
        const auto origin = field_text(app.directory);
        SetDlgItemTextW(app.window,216,vimp::operator_panel(origin).empty() ? L"Revisa el directorio en Servidores" : origin.c_str());
    }
    app.desktop.navigate(page);
}

void list_view(Launcher &app, int kind) {
    SendMessageW(app.view,CB_SETCURSEL,static_cast<WPARAM>(kind),0);
    SetWindowTextW(app.filter,L"");
    filter_servers(app,nullptr);
    show_page(app,Screen::servers);
}

constexpr wchar_t help_text[] = L"Comandos: ayuda, estado, ping, listas, cuenta, limpiar";
void console_command(Launcher &app) {
    auto cmd = field_text(app.command);
    SetWindowTextW(app.command,L"");
    CharLowerBuffW(cmd.data(),static_cast<DWORD>(cmd.size()));
    if (cmd == L"ayuda") append_log(app,help_text);
    else if (cmd == L"estado") {
        append_log(app,app.client ? field_text(app.phase).c_str() : L"Cliente cerrado");
        append_log(app,app.loadedOrigin.empty() ? L"Sin directorio cargado" : L"Directorio cargado");
    } else if (cmd == L"ping") append_log(app,field_text(app.ping).c_str());
    else if (cmd == L"listas")
        append_log(app,(L"Directorio: " + std::to_wstring(app.entries.size()) + L"   Favoritos: " +
            std::to_wstring(app.bookmarks.favorites().size()) + L"   Recientes: " +
            std::to_wstring(app.bookmarks.history().size())).c_str());
    else if (cmd == L"cuenta")
        append_log(app,app.session.token.empty() ? L"Acceso denegado. Inicia sesión en Cuenta." :
                   (L"Perfiles de la sesión: " + std::to_wstring(app.session.profiles.size())).c_str());
    else if (cmd == L"limpiar") SetWindowTextW(app.logs,L"");
    else append_log(app,L"Comando no permitido. Escribe ayuda.");
    SetFocus(app.command);
}

bool desktop_action(Launcher &app, int id) {
    if (id >= 301 && id <= 305) {
        show_page(app,static_cast<Screen>(id));
        return true;
    }
    const wchar_t *url = nullptr;
    switch (id) {
    case 310: list_view(app,0); return true;
    case 311: list_view(app,1); return true;
    case 312: list_view(app,2); return true;
    case 313: url = L"https://vimp-roclic.pages.dev/puerto/"; break;
    case 314: case 315: show_page(app,Screen::servers); SetFocus(app.host); return true;
    case 316: {
        if (server_view(app) || app.pending.valid() || app.loadedOrigin.empty() ||
            field_text(app.directory) != app.loadedOrigin) {
            SetWindowTextW(app.status,L"Consulta el directorio actual antes de pedir una sugerencia.");
            return true;
        }
        LRESULT best = CB_ERR;
        unsigned players = 0;
        const auto count = SendMessageW(app.servers,CB_GETCOUNT,0,0);
        for (LRESULT row = 0; row < count; ++row) {
            const auto index = SendMessageW(app.servers,CB_GETITEMDATA,static_cast<WPARAM>(row),0);
            const auto &entry = app.entries.at(static_cast<std::size_t>(index));
            if (free_slots(entry) && (best == CB_ERR || entry.players > players)) {
                best = row;
                players = entry.players;
            }
        }
        if (best == CB_ERR) SetWindowTextW(app.status,L"Sin plazas libres confirmadas con estos filtros.");
        else {
            SendMessageW(app.servers,CB_SETCURSEL,static_cast<WPARAM>(best),0);
            select_server(app);
            SetWindowTextW(app.status,L"Sugerencia por ocupación y plazas libres. Revisa el destino antes de conectar.");
        }
        return true;
    }
    case 320: diagnose(app); SetWindowTextW(app.status,L"Se revisó la presencia de los archivos locales."); return true;
    case 322: show_page(app,Screen::console); return true;
    case 323: url = L"https://vimp-roclic.pages.dev/descargas/"; break;
    case 324: url = L"https://vimp-roclic.pages.dev/desarrollo/"; break;
    case 325: url = L"https://vimp-roclic.pages.dev/desarrolladores/"; break;
    case 326: url = L"https://vimp-roclic.pages.dev/documentacion/"; break;
    case 327: {
        auto folder = sibling_client().parent_path();
        if (reinterpret_cast<INT_PTR>(ShellExecuteW(app.window,L"open",folder.c_str(),nullptr,nullptr,SW_SHOWNORMAL)) <= 32)
            SetWindowTextW(app.status,L"No se pudo abrir la carpeta.");
        return true;
    }
    case 328:
        if (vimp::operator_panel(field_text(app.directory)) != L"http://127.0.0.1:30201/panel") return true;
        url = L"http://127.0.0.1:30201/panel";
        break;
    case 333:
        if (!app.client || app.leaving || !IsWindowEnabled(app.leave)) return true;
        app.leaving = true;
        EnableWindow(app.leave,FALSE);
        SetWindowTextW(app.phase,L"Desconectando…");
        if (app.roleplay.active()) app.roleplay.stop();
        else app.latency.request_disconnect();
        SetWindowTextW(app.status,L"Cierre de sesión solicitado al cliente.");
        return true;
    case 331: console_command(app); return true;
    default: return false;
    }
    if (reinterpret_cast<INT_PTR>(ShellExecuteW(app.window,L"open",url,nullptr,nullptr,SW_SHOWNORMAL)) <= 32)
        SetWindowTextW(app.status,L"No se pudo abrir el navegador.");
    return true;
}

void initialize_controls(Launcher &launcher) {
    auto &ui = launcher.desktop;
    ui.prepare(launcher.window, launcher.dpi);
    auto screen = Screen::common;
    const auto add = [&](const wchar_t *kind, const wchar_t *text, DWORD style,
                         int x, int y, int width, int height, int id = 0) {
        const auto control = CreateWindowExW(0, kind, text, WS_CHILD | style,
            ui.scale(x), ui.scale(y), ui.scale(width), ui.scale(height), launcher.window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), launcher.instance, nullptr);
        if (!control) throw std::runtime_error("Control creation failed");
        ui.track(control, screen);
        SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(ui.normal), FALSE);
        return control;
    };
    const auto label = [&](const wchar_t *text, int x, int y, int width, int id = 0, int height = 24) {
        return add(L"STATIC", text, SS_NOPREFIX, x, y, width, height, id);
    };
    const auto edit = [&](const wchar_t *text, int x, int y, int width, int id, int limit,
                          DWORD flags = ES_AUTOHSCROLL) {
        const auto field = add(L"EDIT", text, WS_TABSTOP | flags, x, y, width, 30, id);
        SendMessageW(field, EM_SETLIMITTEXT, static_cast<WPARAM>(limit), 0);
        const int pad = ui.scale(8);
        SendMessageW(field, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(pad,pad));
        return field;
    };
    const auto button = [&](const wchar_t *text, int x, int y, int width, int id, int height = 36) {
        return add(L"BUTTON", text, WS_TABSTOP | BS_OWNERDRAW |
                   ((id == 127 || id == 128 || id == 120) ? WS_DISABLED : 0U),
                   x, y, width, height, id);
    };
    const auto choice = [&](int x, int y, int width, int id, std::initializer_list<const wchar_t *> items) {
        const auto field = add(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST,
                               x, y, width, 230, id);
        for (const auto *item : items)
            SendMessageW(field, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item));
        if (items.size()) SendMessageW(field, CB_SETCURSEL, 0, 0);
        SendMessageW(field, CB_SETITEMHEIGHT, static_cast<WPARAM>(-1), ui.scale(24));
        return field;
    };
    const auto version = vimp::version;
    label(std::wstring(version.begin(), version.end()).c_str(), 152, 26, 102, 202);
    button(L"Inicio", 257, 2, 84, 301, 71);
    button(L"Servidores", 349, 2, 116, 302, 71);
    button(L"Cuenta", 473, 2, 94, 303, 71);
    button(L"Ajustes", 575, 2, 94, 304, 71);
    ui.tooltip(button(L"Consola   F8", 711, 2, 126, 305, 71), L"F8 abre y cierra la consola local.");
    launcher.ping = label(L"Ping sin muestra", 873, 26, 175, 121);
    launcher.status = label(L"Elige una opción para empezar.",51,636,631,105,42);
    launcher.phase = label(L"",699,642,177,334);
    launcher.leave = button(L"Desconectar",882,634,144,333,37);
    EnableWindow(launcher.leave,FALSE);
    const auto bin = sibling_client().parent_path();
    const bool sdk = vimp::RoleplayWindow::configured(bin);
    std::error_code error;
    ui.portable = sdk && std::filesystem::is_regular_file(bin.parent_path() / "runtime/python.exe", error);
    screen = Screen::home;
    if (ui.portable) {
        launcher.demo = button(L"Probar Roleplay", 48, 329, 187, 129, 48);
        ui.tooltip(launcher.demo, L"Partida local para un jugador en modo Observar. Se descarta al cerrar.");
    }
    button(L"Buscar servidores", 48, 329, 187, 310, 48);
    button(L"Conexión directa", 248, 329, 178, 314, 48);
    button(L"Favoritos", 30, 495, 322, 311, 100);
    button(L"Recientes", 367, 495, 322, 312, 100);
    ui.tooltip(button(L"Crear servidor", 704, 495, 322, 313, 100),
               L"Abrir la guía del puerto en la web oficial de VIMP.");

    screen = Screen::servers;
    label(L"Directorio de servidores", 54, 173, 340);
    launcher.directory = edit(L"http://127.0.0.1:30201", 54, 198, 348, 107, 512);
    launcher.refresh = button(L"Consultar", 414, 195, 126, refresh_button_id);
    label(L"Nombre, IP, puerto o etiqueta (F3)", 54, 241, 346);
    launcher.filter = edit(L"", 54, 266, 348, directory_filter_id, 80);
    label(L"Región", 414, 241, 126);
    launcher.region = edit(L"", 414, 266, 126, 124, 2, ES_UPPERCASE | ES_AUTOHSCROLL);
    label(L"Ocupación", 54, 309, 173);
    launcher.occupancy = choice(54,334,177,118,{L"Todas", L"Plazas libres", L"Con jugadores", L"Con gente y sitio"});
    label(L"Idioma", 244,309,140);
    launcher.language = choice(244,334,140,122,{L"Todos", L"Español", L"English", L"Português", L"Français", L"Deutsch"});
    label(L"Categoría", 397,309,143);
    launcher.category = choice(397,334,143,123,{L"Todas", L"Roleplay", L"Carreras", L"Libre"});
    label(L"Mostrar", 54, 378, 180);
    launcher.view = choice(54,403,230,server_view_id,{L"Directorio", L"Favoritos", L"Recientes"});
    button(L"Guardar o quitar favorito", 297, 400, 243, favorite_button_id);
    label(L"Servidor", 54, 450, 200);
    auto suggest = button(L"Sugerir destino",366,441,174,316,30);
    ui.tooltip(suggest,L"Seleccionar el servidor visible con más jugadores y plazas libres.");
    EnableWindow(suggest,FALSE);
    launcher.servers = choice(54,475,486,directory_list_id,{});
    SendMessageW(launcher.servers, CB_SETDROPPEDWIDTH, static_cast<WPARAM>(ui.scale(640)), 0);
    EnableWindow(launcher.servers, FALSE);
    launcher.details = label(L"Consulta un directorio o abre tus listas guardadas.",54,522,486,211,62);
    label(L"Dirección IPv4", 610, 173, 222);
    launcher.host = edit(L"127.0.0.1", 610, 198, 250, 101, 15);
    label(L"Puerto", 874, 173, 125);
    launcher.port = edit(L"30120", 874, 198, 126, 102, 5, ES_NUMBER | ES_AUTOHSCROLL);
    label(L"Jugador", 610, 241, 180);
    launcher.player = edit(L"Player", 610, 266, 198, 103, 32);
    label(L"Modo", 822, 241, 178);
    launcher.mode = choice(822,266,178,104,{L"Observar", L"Caminar", L"Conducir"});
    label(L"Invitación privada  ·  opcional", 610, 309, 390);
    launcher.invitation = edit(L"", 610, 334, 390, 109, vimp::protocol::join_ticket_size,
                               ES_PASSWORD | ES_AUTOHSCROLL);
    launcher.connect = button(L"Conectar",610,389,390,connect_button_id,46);
    launcher.localJoin = button(sdk ? L"Entrar con cuenta" : L"Entrar con cuenta local",
                                610,450,sdk ? 189 : 390,127,41);
    if (sdk) launcher.roleplayJoin = button(L"Roleplay local",811,450,189,128,41);
    ui.tooltip(launcher.localJoin, L"Inicia sesión en Cuenta para solicitar una invitación local.");
    ui.tooltip(button(L"Fijar destino", 610, 533, 189, 119,41), L"Guardar la dirección y el puerto para la conexión rápida.");
    launcher.quick = button(L"Conexión rápida",811,533,189,120,41);

    screen = Screen::account;
    label(L"Cuenta de jugador",54,185,232,204);
    launcher.account = edit(L"",54,213,232,113,32);
    label(L"Contraseña",301,185,236,205);
    launcher.password = edit(L"",301,213,236,114,128,ES_PASSWORD | ES_AUTOHSCROLL);
    launcher.profiles = choice(54,213,232,116,{});
    launcher.saveProfile = button(L"Guardar perfil",301,210,236,117);
    launcher.login = button(L"Iniciar sesión",54,270,483,115,45);
    label(L"Código de alta o recuperación",54,368,480,206);
    launcher.grant = edit(L"",54,397,483,125,43,ES_PASSWORD | ES_AUTOHSCROLL);
    launcher.activate = button(L"Aplicar código",54,445,206,126,40);
    label(L"Para registrarte o recuperar el acceso, completa los tres campos y pulsa Aplicar código.",54,508,480,217,65);
    label(L"Selecciona un perfil para recuperar tu nombre y modo. Guardar perfil conserva los valores de Servidores.",54,364,477,218,86);
    label(L"Invitado",700,212,300,215);
    label(L"",610,274,390,216,44);
    button(L"Abrir Servidores",610,398,213,315,43);

    screen = Screen::settings;
    launcher.diagnostics = add(L"EDIT",L"",ES_MULTILINE | ES_READONLY | WS_VSCROLL | WS_TABSTOP,
                               54,178,484,237,321);
    label(L"Reintentos de conexión pública",54,446,300);
    launcher.retries = choice(361,442,176,335,{L"Desactivados",L"1 intento",L"2 intentos",L"3 intentos",L"4 intentos",L"5 intentos"});
    launcher.accessibility.name(launcher.retries,L"Reintentos de conexión pública");
    ui.tooltip(launcher.retries,L"Tras perder una sesión de consola activa. No se reutilizan invitaciones privadas.");
    button(L"Revisar instalación",54,518,226,320,44);
    button(L"Ver registro",295,518,243,322,44);
    button(L"Descargas y reparación",610,250,390,323,38);
    button(L"Novedades de VIMP",610,299,390,324,38);
    button(L"Desarrollar recursos",610,348,193,325,38);
    button(L"Documentación",814,348,186,326,38);
    button(L"Abrir carpeta de instalación",610,397,390,327,38);
    label(L"Panel del directorio  ·  Ctrl+C para copiar",610,456,393);
    auto endpoint = edit(L"",610,485,390,329,280,ES_READONLY | ES_AUTOHSCROLL);
    launcher.accessibility.name(endpoint,L"Dirección del panel de operador");
    ui.tooltip(button(L"Abrir panel local",610,535,390,328,40),
               L"Requiere un panel local de VIMP en el puerto 30201 y una cuenta de operador.");

    screen = Screen::console;
    launcher.logs = add(L"EDIT",L"",ES_MULTILINE | ES_READONLY | WS_VSCROLL | WS_TABSTOP,
                        54,178,945,325,332);
    launcher.command = edit(L"",54,537,793,330,80);
    button(L"Ejecutar",861,533,138,331,38);
    for (HWND control : {launcher.logs, launcher.command})
        SendMessageW(control,WM_SETFONT,reinterpret_cast<WPARAM>(ui.mono),FALSE);
    launcher.accessibility.name(launcher.command,L"Comando de VIMP");
    launcher.accessibility.name(launcher.logs,L"Registro local de VIMP");
    launcher.accessibility.name(launcher.diagnostics,L"Diagnóstico de la instalación");
    launcher.accessibility.name(launcher.host, L"Dirección IPv4");
    launcher.accessibility.name(launcher.port, L"Puerto");
    launcher.accessibility.name(launcher.player, L"Nombre del jugador");
    launcher.accessibility.name(launcher.mode, L"Modo de juego");
    launcher.accessibility.name(launcher.invitation, L"Invitación para servidor privado");
    launcher.accessibility.name(launcher.directory, L"Directorio de servidores");
    launcher.accessibility.name(launcher.filter, L"Buscar por nombre, dirección, puerto o etiqueta");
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
        SendMessageW(launcher.retries, CB_SETCURSEL, static_cast<WPARAM>(launcher.bookmarks.public_retries()), 0);
        update_home_counts(launcher);
        std::size_t index = 0;
        for (auto control : {launcher.mode, launcher.occupancy, launcher.language, launcher.category}) {
            const auto value = launcher.bookmarks.preferences()[index++];
            SendMessageW(control, CB_SETCURSEL, static_cast<WPARAM>(value), 0);
        }
        EnableWindow(launcher.quick, launcher.bookmarks.quick().has_value());
    } catch (const std::exception &) {
        SetWindowTextW(launcher.status, L"No se pudieron leer los servidores guardados.");
    }
    SetWindowSubclass(launcher.status,log_status,3,reinterpret_cast<DWORD_PTR>(&launcher));
    append_log(launcher,help_text);
    ui.navigate(Screen::home,false);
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
    if (!signedIn && (launcher.signingOut || launcher.desktop.signedIn)) {
        SetWindowTextW(launcher.player, L"Player");
        SetWindowTextW(launcher.invitation, L"");
        SendMessageW(launcher.mode, CB_SETCURSEL, 0, 0);
    }
    launcher.desktop.signedIn = signedIn;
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
    if (launcher.desktop.page == Screen::account) show_page(launcher,Screen::account);
    else launcher.desktop.navigate(launcher.desktop.page,false);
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
    case WM_ERASEBKGND:
        launcher->desktop.paint(reinterpret_cast<HDC>(wparam));
        return TRUE;
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORSTATIC:
        return launcher->desktop.color(reinterpret_cast<HWND>(lparam), reinterpret_cast<HDC>(wparam),
                                       message != WM_CTLCOLORSTATIC || GetDlgCtrlID(reinterpret_cast<HWND>(lparam)) == 332 ||
                                       GetDlgCtrlID(reinterpret_cast<HWND>(lparam)) == 321);
    case WM_DRAWITEM: {
        const auto &item = *reinterpret_cast<DRAWITEMSTRUCT *>(lparam);
        if (item.CtlType != ODT_BUTTON) break;
        launcher->desktop.draw(item);
        return TRUE;
    }
    case DM_GETDEFID:
        if (launcher->desktop.page == Screen::console) return MAKELRESULT(331, DC_HASDEFID);
        if (launcher->desktop.page == Screen::servers) return MAKELRESULT(connect_button_id, DC_HASDEFID);
        if (launcher->desktop.page == Screen::account) return MAKELRESULT(115, DC_HASDEFID);
        return 0;
    case WM_COMMAND:
        if (HIWORD(wparam) == BN_CLICKED && LOWORD(wparam) >= 301 && LOWORD(wparam) <= 333) {
            try {
                if (desktop_action(*launcher,LOWORD(wparam))) return 0;
            } catch (const std::exception &) {
                SetWindowTextW(launcher->status,L"No se pudo completar la acción.");
                return 0;
            }
        }
        if (HIWORD(wparam) == EN_CHANGE && LOWORD(wparam) == 107 && launcher->details &&
            !launcher->loadedOrigin.empty() && launcher->loadedOrigin != field_text(launcher->directory)) {
            launcher->entries.clear();
            launcher->loadedOrigin.clear();
            if (!server_view(*launcher)) {
                SendMessageW(launcher->servers,CB_RESETCONTENT,0,0);
                EnableWindow(launcher->servers,FALSE);
                EnableWindow(GetDlgItem(window,316),FALSE);
                SetWindowTextW(launcher->details,L"Nuevo directorio. Pulsa Consultar para cargar sus servidores.");
            }
        }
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
        if (HIWORD(wparam) == CBN_SELCHANGE && LOWORD(wparam) == 335) {
            try {
                const auto count = SendMessageW(launcher->retries, CB_GETCURSEL, 0, 0);
                launcher->bookmarks.save_public_retries(static_cast<int>(count));
                SetWindowTextW(launcher->status, L"Preferencia de reintentos guardada.");
            } catch (const std::exception &) {
                SendMessageW(launcher->retries, CB_SETCURSEL, static_cast<WPARAM>(launcher->bookmarks.public_retries()), 0);
                SetWindowTextW(launcher->status, L"No se pudo guardar. Se mantiene el ajuste anterior.");
            }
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
        if (launcher->client && launcher->backgroundClient) {
            launcher->closing = true;
            launcher->latency.request_disconnect();
            EnableWindow(window, FALSE);
            SetWindowTextW(launcher->status, L"Cerrando la sesión en segundo plano…");
            return 0;
        }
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
            using Phase = vimp::WindowsLatency::Phase;
            const auto phase = launcher->latency.phase();
            if (!launcher->leaving && phase != launcher->lastPhase) {
                launcher->lastPhase = phase;
                const wchar_t *label = L"Sin confirmación";
                switch (phase) {
                case Phase::connecting: label = L"Conectando…"; break;
                case Phase::negotiating: label = L"Negociando…"; break;
                case Phase::active: label = L"Sesión activa"; break;
                case Phase::reconnecting: label = L"Reconectando…"; break;
                case Phase::closing: label = L"Desconectando…"; break;
                default: break;
                }
                SetWindowTextW(launcher->phase,label);
                EnableWindow(launcher->leave,phase != Phase::unknown && phase != Phase::closing);
                append_log(*launcher,label);
            }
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
            launcher->backgroundClient = false;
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
    // Windows draws the frame at system DPI even when the content must shrink.
    launcher.dpi = GetDpiForSystem();
    RECT frame{};
    if (!AdjustWindowRectExForDpi(&frame, window_style, FALSE, 0, launcher.dpi))
        return 1;
    const auto frameWidth = frame.right - frame.left;
    const auto frameHeight = frame.bottom - frame.top;
    RECT work{};
    const bool hasWorkArea = SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0) != FALSE;
    if (hasWorkArea) {
        const auto fit = std::min((work.right - work.left - frameWidth - 12) * 96 / vimp::Desktop::width,
                                  (work.bottom - work.top - frameHeight - 12) * 96 / vimp::Desktop::height);
        launcher.dpi = std::min(launcher.dpi, static_cast<UINT>(std::max(64L, fit)));
    }
    WNDCLASSW type{};
    type.lpfnWndProc = handle_window;
    type.hInstance = instance;
    type.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    type.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    type.lpszClassName = class_name;
    if (!RegisterClassW(&type))
        return 1;
    const int width = launcher.scale(vimp::Desktop::width) + frameWidth;
    const int height = launcher.scale(vimp::Desktop::height) + frameHeight;
    const int x = hasWorkArea ? work.left + std::max(0L, (work.right - work.left - width) / 2) : CW_USEDEFAULT;
    const int y = hasWorkArea ? work.top + std::max(0L, (work.bottom - work.top - height) / 2) : CW_USEDEFAULT;
    // Decode into a detached bitmap while the UI thread creates the controls.
    auto artwork = std::async(std::launch::async | std::launch::deferred,
                              vimp::Desktop::loadCover, launcher.dpi);
    const auto window = CreateWindowExW(
        0, class_name, L"VIMP", window_style, x, y, width, height, nullptr, nullptr, instance, &launcher);
    launcher.desktop.cover = artwork.get();
    if (!window)
        return 1;
    if (std::string_view(arguments) == "--vimp-health") {
        DestroyWindow(window);
        return 0;
    }
    if (startup.notice)
        SetWindowTextW(launcher.status, startup.notice);
    ShowWindow(window, show);
    launcher.desktop.navigate(Screen::home);
    MSG message{};
    BOOL result = FALSE;
    while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0) {
        if (message.message == WM_KEYDOWN && message.wParam == VK_TAB &&
            (message.hwnd == launcher.logs || message.hwnd == launcher.diagnostics)) {
            SetFocus(GetNextDlgTabItem(window, message.hwnd, GetKeyState(VK_SHIFT) < 0));
            continue;
        }
        if (message.message == WM_KEYDOWN && launcher.desktop.page == Screen::servers &&
            IsWindowEnabled(launcher.filter)) {
            if (message.wParam == VK_F3) {
                SetFocus(launcher.filter);
                SendMessageW(launcher.filter, EM_SETSEL, 0, -1);
                continue;
            }
            if (message.wParam == VK_ESCAPE && message.hwnd == launcher.filter &&
                GetWindowTextLengthW(launcher.filter) > 0) {
                SetWindowTextW(launcher.filter, L"");
                continue;
            }
        }
        if (message.message == WM_KEYDOWN && message.wParam == VK_F8) {
            if (!(message.lParam & (1L << 30))) {
                const auto target = launcher.desktop.page == Screen::console ? launcher.desktop.previous : Screen::console;
                SendMessageW(window,WM_COMMAND,static_cast<WPARAM>(target),0);
            }
            continue;
        }
        if (message.message == WM_KEYDOWN && message.wParam == VK_RETURN) {
            const auto focus = GetFocus();
            wchar_t kind[24]{};
            GetClassNameW(focus,kind,24);
            if (focus && (GetWindowLongPtrW(focus,GWL_STYLE) & WS_VISIBLE) && IsWindowEnabled(focus) && !(message.lParam & (1L << 30))) {
                if (!lstrcmpiW(kind,L"Button")) SendMessageW(focus,BM_CLICK,0,0);
                else if (!lstrcmpiW(kind,L"ComboBox")) SendMessageW(focus,CB_SHOWDROPDOWN,FALSE,0);
                else if (focus == launcher.command) SendMessageW(launcher.window,WM_COMMAND,331,0);
                else if (focus == launcher.directory) SendMessageW(launcher.refresh,BM_CLICK,0,0);
                else if (focus == launcher.password || focus == launcher.account) SendMessageW(launcher.login,BM_CLICK,0,0);
                else if (focus == launcher.grant) SendMessageW(launcher.activate,BM_CLICK,0,0);
                else if (focus == launcher.host || focus == launcher.port || focus == launcher.player ||
                         focus == launcher.invitation) SendMessageW(launcher.connect,BM_CLICK,0,0);
            }
            continue;
        }
        if (!IsDialogMessageW(window, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    return result < 0 ? 1 : static_cast<int>(message.wParam);
}
// ROCLIC
