// ROCLIC
#include "client/console_input.hpp"
#include <algorithm>
#include <stdexcept>

#if defined(_WIN32)
#include <windows.h>
#else
#include <cerrno>
#include <poll.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace vimp {
#if defined(_WIN32)
namespace {
// Keep non-ASCII input visible to the line validator. Silently dropping a
// character could transform a rejected amount into a different valid price.
constexpr char command_key(wchar_t key) {
    return key > 127 ? '\x01' : static_cast<char>(key);
}
static_assert(command_key(L'\u20ac') == '\x01' && command_key(L'7') == '7' && command_key(0) == 0);
} // namespace
#endif

struct ConsoleInput::State {
#if defined(_WIN32)
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD type = GetFileType(input);
    bool console = false;
#else
    termios original{};
    bool terminal = false;
#endif
    bool exhausted = false;
};

ConsoleInput::ConsoleInput() : state_(std::make_unique<State>()) {
#if defined(_WIN32)
    DWORD mode = 0;
    state_->console = GetConsoleMode(state_->input, &mode) != FALSE;
    if (!state_->console && state_->type != FILE_TYPE_PIPE && state_->type != FILE_TYPE_DISK)
        throw std::runtime_error("Interactive mode requires readable standard input");
#else
    state_->terminal = isatty(STDIN_FILENO) != 0;
    if (state_->terminal) {
        if (tcgetattr(STDIN_FILENO, &state_->original) != 0)
            throw std::runtime_error("Cannot read terminal settings");
        auto settings = state_->original;
        settings.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO);
        settings.c_cc[VMIN] = 1;
        settings.c_cc[VTIME] = 0;
        if (tcsetattr(STDIN_FILENO, TCSANOW, &settings) != 0)
            throw std::runtime_error("Cannot apply terminal settings");
    }
#endif
}

ConsoleInput::~ConsoleInput() {
#if !defined(_WIN32)
    if (state_->terminal)
        tcsetattr(STDIN_FILENO, TCSANOW, &state_->original);
#endif
}

// ROCLIC
bool ConsoleInput::terminal() const {
#ifdef _WIN32
    return state_->console;
#else
    return state_->terminal;
#endif
}

bool ConsoleInput::closed() const { return state_->exhausted; }

std::size_t ConsoleInput::read(std::span<char> keys) {
    if (keys.empty() || state_->exhausted)
        return 0;
#if defined(_WIN32)
    const auto limit = static_cast<DWORD>(std::min<std::size_t>(keys.size(), 32));
    DWORD count = 0;
    if (state_->console) {
        DWORD events = 0;
        if (!GetNumberOfConsoleInputEvents(state_->input, &events) || !events)
            return 0;
        INPUT_RECORD records[32];
        if (!ReadConsoleInputW(state_->input, records, std::min(events, limit), &count))
            return 0;
        std::size_t accepted = 0;
        for (DWORD index = 0; index < count; ++index) {
            const auto &record = records[index];
            if (record.EventType != KEY_EVENT || !record.Event.KeyEvent.bKeyDown)
                continue;
            const auto key = record.Event.KeyEvent.uChar.UnicodeChar;
            if (key != 0)
                keys[accepted++] = command_key(key);
        }
        return accepted;
    }
    DWORD available = limit;
    if (state_->type == FILE_TYPE_PIPE) {
        if (!PeekNamedPipe(state_->input, nullptr, 0, nullptr, &available, nullptr)) {
            state_->exhausted = true;
            return 0;
        }
        if (!available)
            return 0;
    }
    if (!ReadFile(state_->input, keys.data(), std::min(available, limit), &count, nullptr) ||
        !count)
        state_->exhausted = true;
    return count;
#else
    pollfd input{STDIN_FILENO, POLLIN, 0};
    if (poll(&input, 1, 0) <= 0)
        return 0;
    if ((input.revents & POLLIN) == 0) {
        state_->exhausted = true;
        return 0;
    }
    const auto count = ::read(STDIN_FILENO, keys.data(), keys.size());
    if (count <= 0) {
        state_->exhausted = count == 0 || (errno != EINTR && errno != EAGAIN);
        return 0;
    }
    return static_cast<std::size_t>(count);
#endif
}
} // namespace vimp
// ROCLIC
