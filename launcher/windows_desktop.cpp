// ROCLIC
#include "launcher/windows_desktop.hpp"
#include <objidl.h>
#include <commctrl.h>
#include <shlwapi.h>
#include <gdiplus.h>
#include <algorithm>
#include <cwchar>
#include <stdexcept>

namespace vimp {
namespace {
constexpr COLORREF base = RGB(10,11,19), surface = RGB(22,23,35), line = RGB(51,52,70),
                  input = RGB(34,36,53), bright = RGB(248,246,255), muted = RGB(185,188,209),
                  pink = RGB(255,79,137), coral = RGB(255,122,103), aqua = RGB(72,226,212);
void fill(HDC dc, RECT box, COLORREF color) {
    SetDCBrushColor(dc, color);
    FillRect(dc, &box, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
}

void text(HDC dc, HFONT font, RECT box, const wchar_t *value, COLORREF color, UINT flags = DT_LEFT) {
    auto old = SelectObject(dc, font);
    SetTextColor(dc, color);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, value, -1, &box, flags | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
    SelectObject(dc, old);
}

void tile(HDC dc, RECT box, COLORREF inside, COLORREF outside, int radius) {
    auto brush = SelectObject(dc, GetStockObject(DC_BRUSH));
    auto pen = SelectObject(dc, GetStockObject(DC_PEN));
    SetDCBrushColor(dc, inside);
    SetDCPenColor(dc, outside);
    RoundRect(dc, box.left, box.top, box.right, box.bottom, radius, radius);
    SelectObject(dc, brush);
    SelectObject(dc, pen);
}

HBITMAP artwork(int w, int h) {
    const auto resource = FindResourceW(nullptr, MAKEINTRESOURCEW(401), MAKEINTRESOURCEW(10));
    if (!resource) return nullptr;
    const auto data = LockResource(LoadResource(nullptr, resource));
    if (!data) return nullptr;
    Gdiplus::GdiplusStartupInput init;
    ULONG_PTR key{};
    if (Gdiplus::GdiplusStartup(&key, &init, nullptr) != Gdiplus::Ok) return nullptr;
    HBITMAP bitmap{};
    if (auto *stream = SHCreateMemStream(static_cast<const BYTE *>(data), SizeofResource(nullptr, resource))) {
        {
            Gdiplus::Bitmap source(stream);
            Gdiplus::Bitmap target(w, h, PixelFormat32bppRGB);
            if (source.GetLastStatus() == Gdiplus::Ok) {
                Gdiplus::Graphics painter(&target);
                painter.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
                painter.DrawImage(&source, 0, 0, w, h);
                Gdiplus::LinearGradientBrush shade(Gdiplus::Point(0,0), Gdiplus::Point(w/2,0),
                    Gdiplus::Color(180,10,11,19), Gdiplus::Color(0,10,11,19));
                painter.FillRectangle(&shade, 0, 0, w/2, h);
                painter.Flush();
                target.GetHBITMAP(Gdiplus::Color(10,11,19), &bitmap);
            }
        }
        stream->Release();
    }
    Gdiplus::GdiplusShutdown(key);
    return bitmap;
}

LRESULT CALLBACK hover(HWND control, UINT message, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR) {
    if (message == WM_MOUSEMOVE && !GetPropW(control, L"VimpHover")) {
        TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, control, 0};
        if (TrackMouseEvent(&track)) {
            SetPropW(control, L"VimpHover", control);
            InvalidateRect(control, nullptr, FALSE);
        }
    } else if (message == WM_MOUSELEAVE || message == WM_NCDESTROY) {
        RemovePropW(control, L"VimpHover");
        if (message == WM_NCDESTROY) RemoveWindowSubclass(control, hover, id);
        else InvalidateRect(control, nullptr, FALSE);
    } else if (message == WM_SETCURSOR) {
        SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32649)));
        return TRUE;
    }
    return DefSubclassProc(control, message, wp, lp);
}
} // namespace

Desktop::~Desktop() {
    for (auto font : {normal, strong, title, poster, captionFont, mono, icon})
        if (font) DeleteObject(font);
    for (auto brush : {background, panel, field})
        if (brush) DeleteObject(brush);
    if (cover) DeleteObject(cover);
}

void Desktop::prepare(HWND parent, UINT resolution) {
    window = parent;
    dpi = resolution;
    auto font = [&](int size, int weight, const wchar_t *face = L"Segoe UI", bool italic = false) {
        return CreateFontW(-scale(size), 0, 0, 0, weight, italic, FALSE, FALSE,
                            DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, face);
    };
    normal = font(16, FW_NORMAL);
    strong = font(16, FW_SEMIBOLD);
    captionFont = font(14, FW_SEMIBOLD);
    title = font(25, FW_BOLD);
    poster = font(58, FW_HEAVY, L"Impact", true);
    mono = font(16, FW_NORMAL, L"Consolas");
    icon = font(23, FW_NORMAL, L"Segoe MDL2 Assets");
    background = CreateSolidBrush(base);
    panel = CreateSolidBrush(surface);
    field = CreateSolidBrush(input);
    tips = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                           0, 0, 0, 0, window, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (tips) SendMessageW(tips, TTM_SETMAXTIPWIDTH, 0, scale(350));
}

HBITMAP Desktop::loadCover(UINT resolution) {
    const int scaleDpi = static_cast<int>(resolution);
    return artwork(MulDiv(width, scaleDpi, 96), MulDiv(352, scaleDpi, 96));
}

void Desktop::track(HWND control, Screen screen) {
    widgets.push_back({control, screen});
    wchar_t cls[32]{};
    GetClassNameW(control, cls, 32);
    if (!lstrcmpiW(cls, L"Button")) SetWindowSubclass(control, hover, 2, 0);
}

void Desktop::tooltip(HWND control, const wchar_t *hint) const {
    TOOLINFOW info{};
    info.cbSize = sizeof(info);
    info.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    info.hwnd = window;
    info.uId = reinterpret_cast<UINT_PTR>(control);
    info.lpszText = const_cast<wchar_t *>(hint);
    if (tips) SendMessageW(tips, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&info));
}

void Desktop::navigate(Screen screen, bool focus) {
    if (page != screen) previous = page;
    page = screen;
    for (const auto &[control, owner] : widgets) {
        bool visible = owner == page || owner == Screen::common;
        switch (GetDlgCtrlID(control)) {
        case 113: case 114: case 125: case 126: case 206: case 217:
            visible &= !signedIn;
            break;
        case 116: case 117: case 218: visible &= signedIn; break;
        case 128: visible &= !portable || signedIn; break;
        case 129: visible &= !signedIn; break;
        case 310: visible &= !portable || signedIn; break;
        default: break;
        }
        if (visible != ((GetWindowLongPtrW(control, GWL_STYLE) & WS_VISIBLE) != 0))
            ShowWindow(control, visible ? SW_SHOWNA : SW_HIDE);
    }
    if (focus) {
        int target = 301;
        switch (page) {
        case Screen::home: target = portable && !signedIn ? 129 : 310; break;
        case Screen::servers: target = 110; break;
        case Screen::account: target = signedIn ? 116 : 113; break;
        case Screen::settings: target = 320; break;
        case Screen::console: target = 330; break;
        default: break;
        }
        HWND widget = GetDlgItem(window, target);
        SetFocus(IsWindowEnabled(widget) ? widget : GetDlgItem(window, static_cast<int>(page)));
    }
    RedrawWindow(window, nullptr, nullptr, RDW_ERASE | RDW_INVALIDATE | RDW_ALLCHILDREN);
}

// ROCLIC
void Desktop::paint(HDC dc) const {
    auto box = [&](int x, int y, int w, int h) {
        return RECT{scale(x), scale(y), scale(x+w), scale(y+h)};
    };
    auto label = [&](int x, int y, int w, int h, const wchar_t *s, HFONT font, COLORREF color) {
        text(dc, font, box(x,y,w,h), s, color);
    };
    auto card = [&](int x, int w, const wchar_t *heading) {
        tile(dc, box(x,95,w,507), surface, line, scale(20));
        label(x+26,112,w-52,36,heading,title,bright);
        fill(dc,box(x+26,154,32,3),pink);
    };
    fill(dc,box(0,0,width,height),base);
    fill(dc,box(0,72,width,1),line);
    auto poly = [&](POINT *points, int n, COLORREF color) {
        for (int i=0; i<n; ++i) {
            points[i].x=scale(28)+MulDiv(points[i].x,scale(37),46);
            points[i].y=scale(20)+MulDiv(points[i].y,scale(32),40);
        }
        auto old = SelectObject(dc,GetStockObject(NULL_PEN));
        auto brush = SelectObject(dc,GetStockObject(DC_BRUSH));
        SetDCBrushColor(dc,color);
        Polygon(dc,points,n);
        SelectObject(dc,brush);
        SelectObject(dc,old);
    };
    POINT logo[]{{1,4},{12,4},{18,26},{34,4},{45,4},{20,38},{11,38}};
    POINT accent[]{{16,4},{29,4},{19,18}};
    poly(logo,7,pink);
    poly(accent,3,RGB(255,181,118));
    label(69,16,77,38,L"VIMP",title,bright);
    fill(dc,box(0,624,width,1),line);
    tile(dc,box(30,649,8,8),aqua,aqua,scale(8));
    if (page == Screen::home) {
        if (cover) {
            const auto image = CreateCompatibleDC(dc);
            auto old = SelectObject(image,cover);
            BitBlt(dc,0,scale(73),scale(width),scale(352),image,0,0,SRCCOPY);
            SelectObject(image,old);
            DeleteDC(image);
        }
        label(48,108,390,27,L"V I M P    /    R O L E P L A Y",captionFont,aqua);
        label(43,139,465,68,L"TU CIUDAD.",poster,bright);
        label(43,196,465,68,L"TUS REGLAS.",poster,pink);
        label(48,277,465,29,portable && !signedIn ? L"Prueba una sesión local de Roleplay con Luna." :
              L"Elige un servidor o conecta con tu comunidad.",normal,bright);
        label(31,448,440,31,L"Acceso rápido",title,bright);
        label(898,452,134,24,L"VIMP  /  ROCLIC",captionFont,muted);
    } else if (page == Screen::servers) {
        card(28,538,L"Explorar servidores");
        card(584,444,L"Conexión directa");
    } else if (page == Screen::account) {
        card(28,538,signedIn ? L"Perfiles de jugador" : L"Acceso a tu cuenta");
        card(584,444,L"Identidad");
        tile(dc,box(610,188,72,72),input,line,scale(72));
        text(dc,title,box(610,188,72,72),initials.c_str(),aqua,DT_CENTER);
        label(610,320,395,26,L"Los perfiles se guardan en el directorio elegido.",normal,muted);
        label(610,350,395,26,L"Cambia tu nombre y modo desde Servidores.",normal,muted);
        label(610,488,395,26,L"¿Necesitas un código de acceso?",strong,bright);
        label(610,518,395,26,L"Pídelo al administrador de tu comunidad.",normal,muted);
    } else if (page == Screen::settings) {
        card(28,538,L"Instalación y diagnóstico");
        card(584,444,L"Recursos para tu comunidad");
        label(610,182,390,29,L"Guías y descargas oficiales",strong,bright);
        label(610,214,390,24,L"Se abren en tu navegador predeterminado.",normal,muted);
    } else {
        card(28,1000,L"Consola de desarrollo");
        label(644,117,355,28,L"F8   /   Solo comandos locales de VIMP",captionFont,aqua);
    }
}

void Desktop::draw(const DRAWITEMSTRUCT &item) const {
    const auto id = item.CtlID;
    const auto dc = item.hDC;
    RECT r = item.rcItem;
    const bool nav = id >= 301 && id <= 305;
    const bool active = nav && id == static_cast<unsigned>(page);
    const bool primary = id == IDOK || id == 129 || id == 310 || id == 115 || id == 331;
    const bool disabled = (item.itemState & ODS_DISABLED) != 0;
    const bool hot = !disabled && (GetPropW(item.hwndItem,L"VimpHover") ||
                                   (item.itemState & ODS_FOCUS));
    const bool pressed = (item.itemState & ODS_SELECTED) != 0;
    const bool shortcut = id >= 311 && id <= 313;
    const bool top = id == 333 || nav || shortcut || id == 129 || id == 310 || id == 314;
    const auto bg = disabled ? input : pressed ? coral : primary ? (hot ? RGB(255,136,140) : RGB(255,95,132))
                    : hot ? RGB(46,46,68) : shortcut ? surface : input;
    wchar_t caption[128]{};
    GetWindowTextW(item.hwndItem, caption, 128);
    fill(dc,r,top ? base : surface);
    if (nav) {
        fill(dc,{0,r.bottom-scale(1),r.right,r.bottom},line);
        if (active) fill(dc,{scale(9),r.bottom-scale(3),r.right-scale(9),r.bottom},pink);
        text(dc,strong,r,caption,active ? pink : hot ? bright : muted,DT_CENTER);
    } else {
        tile(dc,r,bg,hot && !primary ? pink : primary && !disabled ? bg : line,scale(shortcut ? 20 : 12));
        if (shortcut) {
            const unsigned k = id - 311;
            constexpr const wchar_t *descriptions[]{L"Tus servidores guardados",L"Volver a un destino",L"Guía de configuración"};
            constexpr const wchar_t *symbols[]{L"\uE734",L"\uE81C",L"\uE968"};
            constexpr COLORREF colors[]{pink,aqua,coral};
            text(dc,icon,{scale(20),0,scale(54),r.bottom},symbols[k],colors[k],DT_CENTER);
            // Keep the native name intact for assistive technology. Split only the paint buffer.
            auto titleRight = r.right - scale(34);
            if (k < 2) {
                auto *open = std::wcschr(caption, L'(');
                auto *close = std::wcschr(caption, L')');
                if (open && close && open < close) {
                    *open = *close = 0;
                    const RECT badge{r.right-scale(86),scale(22),r.right-scale(42),scale(48)};
                    tile(dc,badge,base,colors[k],scale(18));
                    text(dc,strong,badge,open+1,colors[k],DT_CENTER);
                    titleRight = badge.left - scale(6);
                }
            }
            text(dc,strong,{scale(68),scale(19),titleRight,scale(51)},caption,bright);
            text(dc,captionFont,{scale(68),scale(47),r.right-scale(32),scale(76)},descriptions[k],muted);
            text(dc,strong,{r.right-scale(32),0,r.right,r.bottom},k == 2 ? L"↗" : L"→",muted);
        } else {
            text(dc,strong,r,caption,disabled ? RGB(146,148,168) : primary || pressed ? base : bright,DT_CENTER);
        }
    }
    if (item.itemState & ODS_FOCUS) {
        InflateRect(&r,-scale(4),-scale(4));
        DrawFocusRect(dc,&r);
    }
}

LRESULT Desktop::color(HWND control, HDC dc, bool edit) const {
    const int id = GetDlgCtrlID(control);
    const bool common = id == 334 || id == 105 || id == 121 || id == 202 || id == 201;
    const bool isField = edit || (GetWindowLongPtrW(control,GWL_EXSTYLE) & WS_EX_CLIENTEDGE) != 0;
    const auto color = id == 334 || id == 121 || id == 202 || id == 211 || id == 216 ? aqua
                       : edit || id == 105 || id == 215 ? bright : muted;
    SetTextColor(dc,color);
    SetBkColor(dc,isField ? input : common ? base : surface);
    SetBkMode(dc,OPAQUE);
    return reinterpret_cast<LRESULT>(isField ? field : common ? background : panel);
}
} // namespace vimp
// ROCLIC
