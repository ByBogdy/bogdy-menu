// Renders the toast cards and the start screen to PNG with the code the mod uses (no game needed), and checks
// the start screen detector against a screenshot. Usage: ui_preview <out dir> <start screen screenshot.png> [src\res]
// Build (VS x64 prompt): cl /nologo /std:c++17 /O2 /EHsc /utf-8 /Isrc tools\ui_preview.cpp /Fobuild\ /Febuild\ui_preview.exe
#define NOMINMAX
#include "startscreen_core.h"

#include <cstdio>
#include <vector>

#include "toast_layout.h"

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "ole32.lib")

using namespace Gdiplus;

static void save(Bitmap& b, const std::wstring& path) {
    CLSID png;
    CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}", &png);
    wprintf(L"%ls: %ls\n", path.c_str(), b.Save(path.c_str(), &png) == Ok ? L"ok" : L"FAILED");
}
static Color col(uint32_t c) { return Color(c & 255, c >> 24, (c >> 16) & 255, (c >> 8) & 255); }

static bool detect(Bitmap& b) {
    const Rect all(0, 0, b.GetWidth(), b.GetHeight());
    BitmapData d;
    b.LockBits(&all, ImageLockModeRead, PixelFormat32bppARGB, &d);
    const bool r = startscreen::looksLikeStartScreen(static_cast<const uint32_t*>(d.Scan0), d.Width, d.Height);
    b.UnlockBits(&d);
    return r;
}

static Bitmap* g_icon = nullptr;  // logo-128.png as the mod hands it to ViceHook (black kept)
static Bitmap* g_logo = nullptr;  // logo-1024.png after unmultiplyBlack, as the start screen draws it

static void toasts(const std::wstring& out, int w, int h) {
    Bitmap bmp(w, h, PixelFormat32bppARGB);
    Graphics g(&bmp);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    LinearGradientBrush bg(Point(0, 0), Point(w, h), Color(255, 74, 104, 128), Color(255, 168, 132, 96));
    g.FillRectangle(&bg, 0, 0, w, h);
    FontFamily fam(L"Segoe UI Semibold");
    StringFormat fmt(StringFormat::GenericTypographic());
    auto wide = [](const std::string& s) {
        wchar_t t[600] = {};
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, t, 599);
        return std::wstring(t);
    };
    toastlayout::Measure m = [&](const std::string& s, float size) {
        Font f(&fam, size, FontStyleRegular, UnitPixel);
        RectF r;
        g.MeasureString(wide(s).c_str(), -1, &f, PointF(0, 0), &fmt, &r);
        return r.Width;
    };
    const char* msgs[] = {
        "Bogdy Menu v0.3.0 listo (basado en Kerosene de ACDevkit): F2 abre el men\xC3\xBA (mando: RB + cruceta izquierda)",
        "Teletransportado al destino",
        "El suelo no carg\xC3\xB3: colocado a la altura del destino",
        "Generado Crr_Snake_Rattlediamondbackeastern_M_00_UnaPalabraLarguisimaSinEspacios"};
    const float u = h / 1080.f, width = toastlayout::cardWidth(float(w), float(h));
    float y = 28 * u, left = 0.9f;
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    for (const char* msg : msgs) {
        const toastlayout::Card c = toastlayout::card(msg, w - width - 28 * u, y, float(w), float(h), left, m);
        for (const auto& r : c.rects) { SolidBrush b(col(r.c)); g.FillRectangle(&b, r.x, r.y, r.w, r.h); }
        if (g_icon) g.DrawImage(g_icon, RectF(c.icon.x, c.icon.y, c.icon.w, c.icon.h));
        // Fit check: every text line must end inside the card's right padding.
        for (const auto& t : c.texts) {
            const float end = t.x + m(t.s, t.size);
            if (end > w - 28 * u - 12 * u) printf("TEXT OVERFLOW %dx%d: %s\n", w, h, t.s.c_str());
        }
        for (const auto& t : c.texts) {
            Font f(&fam, t.size, FontStyleRegular, UnitPixel);
            SolidBrush b(col(t.c));
            g.DrawString(wide(t.s).c_str(), -1, &f, PointF(t.x, t.top), &fmt, &b);
        }
        y += c.height + 12 * u;
        left -= 0.2f;
    }
    save(bmp, out);
}

int wmain(int argc, wchar_t** argv) {
    if (argc < 3) return 2;
    GdiplusStartupInput in;
    ULONG_PTR token;
    GdiplusStartup(&token, &in, nullptr);
    int bad = 0;
    {
        const std::wstring dir = std::wstring(argv[1]) + L"\\";
        if (argc > 3) {
            const std::wstring res = std::wstring(argv[3]) + L"\\";
            g_icon = Bitmap::FromFile((res + L"logo-128.png").c_str());
            Bitmap* big = Bitmap::FromFile((res + L"logo-1024.png").c_str());
            g_logo = startscreen::unmultiplyBlack(big);
            delete big;
            printf("logo: icon %s, start screen %s\n", g_icon && g_icon->GetLastStatus() == Ok ? "ok" : "MISSING",
                   g_logo ? "ok" : "MISSING");
            bad += !g_logo;
        }
        toasts(dir + L"notificaciones-1080p-v15.png", 1920, 1080);
        toasts(dir + L"notificaciones-720p-v15.png", 1280, 720);
        toasts(dir + L"notificaciones-1440p-v15.png", 2560, 1440);
        struct Shot { LANGID id; int w, h; const wchar_t* name; };
        const Shot shots[] = {{0x0C0A, 2560, 1440, L"inicio-es-1440p-v15.png"}, {0x0409, 1920, 1080, L"inicio-en-1080p-v15.png"},
                              {0x040C, 1920, 1080, L"inicio-fr-1080p-v15.png"}, {0x0407, 2560, 1440, L"inicio-de-1440p-v15.png"},
                              {0x0410, 1920, 1080, nullptr},                     {0x0416, 1920, 1080, nullptr},
                              {0x0C0A, 1280, 720, L"inicio-es-720p-v15.png"},   {0x0C0A, 3440, 1440, L"inicio-es-ultrawide-v15.png"}};
        for (const Shot& s : shots) {
            Bitmap bmp(s.w, s.h, PixelFormat32bppARGB);
            {
                Graphics g(&bmp);
                startscreen::paintBackground(g, s.w, s.h, L"V1.5", g_logo);
                startscreen::paintPrompt(g, s.w, s.h, startscreen::prompt(s.id), 1.3);
            }
            if (s.name) save(bmp, dir + s.name);
            if (detect(bmp)) { printf("detector matched our own overlay\n"); ++bad; }
        }
        Bitmap shot(argv[2]);
        const bool hit = detect(shot);
        printf("detector on the screenshot: %s\n", hit ? "match" : "NO MATCH");
        bad += !hit;
        // Negatives: flat colour without prompts, black, and the screenshot with one patch of something else.
        Bitmap flat(2560, 1440, PixelFormat32bppARGB), black(2560, 1440, PixelFormat32bppARGB);
        { Graphics g(&flat); g.Clear(Color(255, 32, 32, 44)); Graphics k(&black); k.Clear(Color(255, 0, 0, 0)); }
        const bool a = detect(flat), b = detect(black);
        { Graphics g(&shot); SolidBrush red(Color(255, 200, 30, 30)); g.FillRectangle(&red, 900, 300, 700, 500); }
        const bool c = detect(shot);
        printf("negatives (flat, black, patched): %d %d %d\n", a, b, c);
        bad += a + b + c;
    }

    // Can Windows hide a layered window from our own screen capture? (The detector depends on it.)
    WNDCLASSW wc{};
    wc.lpfnWndProc = DefWindowProcW;
    wc.lpszClassName = L"BogdyProbe";
    RegisterClassW(&wc);
    HWND win = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
                               wc.lpszClassName, L"", WS_POPUP, 0, 0, 40, 40, nullptr, nullptr, nullptr, nullptr);
    HDC screen = GetDC(nullptr), mem = CreateCompatibleDC(screen);
    HBITMAP bm = CreateCompatibleBitmap(screen, 40, 40);
    SelectObject(mem, bm);
    const bool affinity = SetWindowDisplayAffinity(win, 0x11) != 0;
    RECT all{0, 0, 40, 40};
    HBRUSH magenta = CreateSolidBrush(RGB(255, 0, 255));
    FillRect(mem, &all, magenta);
    POINT at{0, 0}, zero{0, 0};
    SIZE size{40, 40};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, 0};
    const bool painted = UpdateLayeredWindow(win, screen, &at, &size, mem, &zero, 0, &blend, ULW_OPAQUE) != 0;
    HWND under = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"STATIC", L"", WS_POPUP | SS_WHITERECT, 0, 0, 40,
                                 40, nullptr, nullptr, nullptr, nullptr);
    ShowWindow(under, SW_SHOWNOACTIVATE);
    UpdateWindow(under);
    SetWindowPos(win, HWND_TOPMOST, 0, 0, 40, 40, SWP_NOACTIVATE);
    ShowWindow(win, SW_SHOWNOACTIVATE);
    for (int i = 0; i < 20; ++i) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
        Sleep(20);
    }
    BitBlt(mem, 0, 0, 40, 40, screen, 0, 0, SRCCOPY);
    const COLORREF seen = GetPixel(mem, 20, 20);
    printf("capture probe: affinity %d, painted %d, captured %06lx (white window under: ffffff)\n", affinity, painted, seen);
    bad += !affinity || seen != RGB(255, 255, 255);
    DestroyWindow(under);
    DestroyWindow(win);
    delete g_icon;
    delete g_logo;
    GdiplusShutdown(token);
    return bad;
}
