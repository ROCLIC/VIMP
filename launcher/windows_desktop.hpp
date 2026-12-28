// ROCLIC
#pragma once
#include <windows.h>
#include <array>
#include <string>
#include <vector>

namespace vimp {
enum class Screen : int { home = 301, servers, account, settings, console, common };

struct Desktop {
    static constexpr int width = 1056, height = 680;
    struct Widget {
        HWND handle;
        Screen screen;
    };
    Screen page = Screen::home, previous = Screen::home;
    std::vector<Widget> widgets;
    HWND window{}, tips{};
    UINT dpi = 96;
    HBITMAP cover{};
    HFONT normal{}, strong{}, title{}, poster{}, captionFont{}, mono{}, icon{};
    HBRUSH background{}, panel{}, field{};
    bool signedIn = false, portable = false;
    std::wstring initials = L"?";
    int scale(int n) const { return MulDiv(n, static_cast<int>(dpi), 96); }
    // ROCLIC
    Desktop() = default;
    Desktop(const Desktop &) = delete;
    Desktop &operator=(const Desktop &) = delete;
    ~Desktop();
    static HBITMAP loadCover(UINT resolution);
    void prepare(HWND parent, UINT resolution);
    void track(HWND control, Screen screen);
    void tooltip(HWND control, const wchar_t *hint) const;
    void navigate(Screen screen, bool focus = true);
    void paint(HDC dc) const;
    void draw(const DRAWITEMSTRUCT &item) const;
    LRESULT color(HWND control, HDC dc, bool input) const;
};
} // namespace vimp
// ROCLIC
