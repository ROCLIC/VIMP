// ROCLIC
#include "engine/core/config.hpp"
#include "engine/protocol/protocol.hpp"
#include "launcher/windows_directory.hpp"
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

namespace {
constexpr wchar_t class_name[] = L"VimpLauncherWindow";
constexpr int connect_button_id = IDOK;
constexpr int refresh_button_id = 106;
constexpr int directory_list_id = 108;
constexpr int directory_filter_id = 110;
constexpr UINT_PTR client_timer = 1;
constexpr auto window_style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
constexpr int layout_width = 488;
constexpr int layout_height = 531;

struct Launcher {
    HINSTANCE instance;
    HWND window{}, host{}, port{}, player{}, mode{}, connect{}, status{};
    HWND directory{}, refresh{}, servers{}, invitation{}, filter{};
    std::future<std::vector<vimp::DirectoryEntry>> pending{};
    std::vector<vimp::DirectoryEntry> entries{};
    HANDLE client{};
    HFONT normal{}, title{};
    UINT dpi = 96;
    ~Launcher() {
        if (client)
            CloseHandle(client);
        if (title)
            DeleteObject(title);
        if (normal)
            DeleteObject(normal);
    }
    int scale(int value) const { return MulDiv(value, static_cast<int>(dpi), 96); }
};

HWND add_control(const Launcher &launcher, const wchar_t *kind, const wchar_t *label, DWORD style,
                 int x, int y, int width, int height, int id = 0, DWORD extended = 0) {
    const auto control = CreateWindowExW(
        extended, kind, label, WS_CHILD | WS_VISIBLE | style, launcher.scale(x), launcher.scale(y),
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
void launch_client(Launcher &launcher) {
    if (launcher.client)
        return;
    const auto host = field_text(launcher.host);
    const auto port = field_text(launcher.port);
    const auto player = field_text(launcher.player);
    auto invitation = field_text(launcher.invitation);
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
    auto command = quote(executable.native()) + L" --host " + host + L" --port " + port +
                   L" --name " + quote(player);
    const auto mode = SendMessageW(launcher.mode, CB_GETCURSEL, 0, 0);
    if (mode == 1)
        command += L" --interactive walk";
    if (mode == 2)
        command += L" --interactive drive";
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
        return;
    }
    CloseHandle(process.hThread);
    SetWindowTextW(launcher.invitation, L"");
    launcher.client = process.hProcess;
    EnableWindow(launcher.connect, FALSE);
    SetWindowTextW(launcher.status, L"Cliente abierto. La consola muestra el estado de conexión.");
}

void refresh_directory(Launcher &launcher) {
    if (launcher.pending.valid())
        return;
    auto url = field_text(launcher.directory);
    launcher.pending = std::async(std::launch::async, vimp::fetch_directory, std::move(url));
    EnableWindow(launcher.refresh, FALSE);
    SetWindowTextW(launcher.status, L"Consultando el directorio…");
}

const vimp::DirectoryEntry *selected_server(const Launcher &launcher) {
    const auto row = SendMessageW(launcher.servers, CB_GETCURSEL, 0, 0);
    if (row == CB_ERR)
        return nullptr;
    const auto index = SendMessageW(launcher.servers, CB_GETITEMDATA, static_cast<WPARAM>(row), 0);
    if (index < 0 || static_cast<std::size_t>(index) >= launcher.entries.size())
        return nullptr;
    return &launcher.entries[static_cast<std::size_t>(index)];
}

void filter_servers(const Launcher &launcher, const vimp::DirectoryEntry *selected) {
    const auto query = field_text(launcher.filter);
    SendMessageW(launcher.servers, CB_RESETCONTENT, 0, 0);
    LRESULT selectedRow = CB_ERR;
    for (std::size_t i = 0; i < launcher.entries.size(); ++i) {
        const auto &entry = launcher.entries[i];
        if (!query.empty() &&
            FindNLSStringEx(LOCALE_NAME_INVARIANT, NORM_IGNORECASE | NORM_IGNORENONSPACE,
                            entry.label.c_str(), -1, query.c_str(), -1, nullptr, nullptr, nullptr,
                            0) < 0)
            continue;
        const auto row = SendMessageW(launcher.servers, CB_ADDSTRING, 0,
                                      reinterpret_cast<LPARAM>(entry.label.c_str()));
        if (row < 0)
            continue;
        const auto rowIndex = static_cast<WPARAM>(row);
        if (SendMessageW(launcher.servers, CB_SETITEMDATA, rowIndex, static_cast<LPARAM>(i)) ==
            CB_ERR) {
            SendMessageW(launcher.servers, CB_DELETESTRING, rowIndex, 0);
            continue;
        }
        if (selected && selectedRow == CB_ERR && entry.host == selected->host &&
            entry.port == selected->port)
            selectedRow = row;
    }
    if (selectedRow != CB_ERR)
        SendMessageW(launcher.servers, CB_SETCURSEL, static_cast<WPARAM>(selectedRow), 0);
    const auto matched = SendMessageW(launcher.servers, CB_GETCOUNT, 0, 0) > 0;
    EnableWindow(launcher.servers, matched);
    if (!launcher.client && !launcher.pending.valid()) {
        if (selectedRow != CB_ERR)
            SetWindowTextW(launcher.status, L"Servidor seleccionado. Puedes conectar.");
        else if (matched)
            SetWindowTextW(launcher.status, L"Selecciona un servidor de la lista.");
        else
            SetWindowTextW(launcher.status, launcher.entries.empty() ? L"No hay servidores activos."
                                                                     : L"No hay coincidencias.");
    }
}

void finish_refresh(Launcher &launcher) {
    if (!launcher.pending.valid() ||
        launcher.pending.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
        return;
    EnableWindow(launcher.refresh, TRUE);
    try {
        auto entries = launcher.pending.get();
        std::optional<vimp::DirectoryEntry> previous;
        if (const auto *selected = selected_server(launcher))
            previous = *selected;
        launcher.entries = std::move(entries);
        filter_servers(launcher, previous ? &*previous : nullptr);
    } catch (const std::exception &) {
        launcher.entries.clear();
        SendMessageW(launcher.servers, CB_RESETCONTENT, 0, 0);
        EnableWindow(launcher.servers, FALSE);
        SetWindowTextW(launcher.status, L"No se pudo consultar el directorio.");
    }
}

void select_server(const Launcher &launcher) {
    if (const auto *selected = selected_server(launcher)) {
        SetWindowTextW(launcher.host, selected->host.c_str());
        SetWindowTextW(launcher.port, selected->port.c_str());
        if (!launcher.client && !launcher.pending.valid())
            SetWindowTextW(launcher.status, L"Servidor seleccionado. Puedes conectar.");
    }
}

void initialize_controls(Launcher &launcher) {
    launcher.normal = CreateFontW(-launcher.scale(16), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    launcher.title = CreateFontW(-launcher.scale(29), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    const auto version = vimp::version;
    const auto heading_text = L"VIMP " + std::wstring(version.begin(), version.end());
    const auto heading = add_control(launcher, L"STATIC", heading_text.c_str(), 0, 24, 20, 440, 40);
    SendMessageW(heading, WM_SETFONT, reinterpret_cast<WPARAM>(launcher.title), FALSE);
    add_control(launcher, L"STATIC", L"Directorio de servidores", 0, 24, 68, 286, 23);
    launcher.directory =
        add_control(launcher, L"EDIT", L"http://127.0.0.1:30201", WS_TABSTOP | ES_AUTOHSCROLL, 24,
                    94, 286, 28, 107, WS_EX_CLIENTEDGE);
    SendMessageW(launcher.directory, EM_SETLIMITTEXT, 512, 0);
    launcher.refresh = add_control(launcher, L"BUTTON", L"Consultar", WS_TABSTOP, 336, 94, 128, 28,
                                   refresh_button_id);
    add_control(launcher, L"STATIC", L"Buscar servidor", 0, 24, 136, 160, 23);
    launcher.filter = add_control(launcher, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, 184, 132,
                                  280, 28, directory_filter_id, WS_EX_CLIENTEDGE);
    SendMessageW(launcher.filter, EM_SETLIMITTEXT, 80, 0);
    launcher.servers = add_control(launcher, L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST, 24,
                                   168, 440, 170, directory_list_id);
    EnableWindow(launcher.servers, FALSE);
    add_control(launcher, L"STATIC", L"Dirección del servidor", 0, 24, 215, 286, 23);
    add_control(launcher, L"STATIC", L"Puerto", 0, 336, 215, 126, 23);
    launcher.host = add_control(launcher, L"EDIT", L"127.0.0.1", WS_TABSTOP | ES_AUTOHSCROLL, 24,
                                241, 286, 28, 101, WS_EX_CLIENTEDGE);
    launcher.port = add_control(launcher, L"EDIT", L"30120", WS_TABSTOP | ES_NUMBER, 336, 241, 128,
                                28, 102, WS_EX_CLIENTEDGE);
    add_control(launcher, L"STATIC", L"Nombre", 0, 24, 288, 230, 23);
    add_control(launcher, L"STATIC", L"Modo", 0, 278, 288, 186, 23);
    launcher.player = add_control(launcher, L"EDIT", L"Player", WS_TABSTOP | ES_AUTOHSCROLL, 24,
                                  314, 230, 28, 103, WS_EX_CLIENTEDGE);
    launcher.mode = add_control(launcher, L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST, 278, 314,
                                186, 132, 104);
    for (const auto *label : {L"Observar", L"Caminar", L"Conducir"})
        SendMessageW(launcher.mode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
    SendMessageW(launcher.mode, CB_SETCURSEL, 0, 0);
    SendMessageW(launcher.host, EM_SETLIMITTEXT, 15, 0);
    SendMessageW(launcher.port, EM_SETLIMITTEXT, 5, 0);
    SendMessageW(launcher.player, EM_SETLIMITTEXT, 32, 0);
    add_control(launcher, L"STATIC", L"Código de invitación (servidores privados)", 0, 24, 360, 440,
                23);
    launcher.invitation =
        add_control(launcher, L"EDIT", L"", WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL, 24, 385, 440,
                    28, 109, WS_EX_CLIENTEDGE);
    SendMessageW(launcher.invitation, EM_SETLIMITTEXT, vimp::protocol::join_ticket_size, 0);
    launcher.connect = add_control(launcher, L"BUTTON", L"Conectar", WS_TABSTOP | BS_DEFPUSHBUTTON,
                                   318, 436, 146, 36, connect_button_id);
    launcher.status = add_control(launcher, L"STATIC", L"", 0, 24, 485, 440, 40, 105);
    if (!SetTimer(launcher.window, client_timer, 200, nullptr))
        throw std::runtime_error("Process timer unavailable");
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
    case DM_GETDEFID:
        return MAKELRESULT(connect_button_id, DC_HASDEFID);
    case WM_COMMAND:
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
        if (LOWORD(wparam) == directory_filter_id && HIWORD(wparam) == EN_CHANGE &&
            launcher->servers) {
            try {
                filter_servers(*launcher, selected_server(*launcher));
            } catch (const std::exception &) {
                SetWindowTextW(launcher->status, L"No se pudo filtrar el directorio.");
            }
            return 0;
        }
        break;
    case WM_TIMER:
        if (wparam == client_timer)
            finish_refresh(*launcher);
        if (wparam == client_timer && launcher->client &&
            WaitForSingleObject(launcher->client, 0) == WAIT_OBJECT_0) {
            DWORD code = 0;
            GetExitCodeProcess(launcher->client, &code);
            CloseHandle(launcher->client);
            launcher->client = nullptr;
            EnableWindow(launcher->connect, TRUE);
            SetWindowTextW(launcher->status, code ? L"El cliente terminó con un error de conexión."
                                                  : L"Sesión cerrada.");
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

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show) {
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
