// wbui - a small, dependency-free Win32 GUI framework.
// Target: Windows XP and above. Pure Win32 SDK + GDI, no MFC/.NET/Vista+ APIs.
#ifndef WBUI_CORE_H
#define WBUI_CORE_H

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <windowsx.h>
#include <string>
#include <vector>
#include <functional>

namespace wbui {

// Sentinel for "no border" (CLR_DEFAULT lives in commctrl.h, which we avoid).
const COLORREF NO_BORDER = 0xFFFFFFFFu;

// ---------------------------------------------------------------------------
// Animation - driven by a 16ms WM_TIMER, no Vista+ composition APIs
// ---------------------------------------------------------------------------
// Timings and easing follow the WinUI 3 motion tokens extracted from the
// framework's XAML/C++ in winui3-web: 83ms button fill, 200ms pane, 600ms
// selection indicator, 400ms page entrance.
class Transition {
public:
    Transition() : value_(0), from_(0), to_(0), start_(0), duration_(0) {}

    void Set(int value) {
        value_ = from_ = to_ = value;
        duration_ = 0;
    }
    void AnimateTo(int value, int durationMs) {
        if (value_ == value) return;
        from_ = value_;
        to_ = value;
        start_ = static_cast<DWORD>(GetTickCount());
        duration_ = durationMs;
    }
    bool Tick() {
        if (duration_ == 0) return false;
        DWORD elapsed = GetTickCount() - start_;
        if (elapsed >= static_cast<DWORD>(duration_)) {
            value_ = to_;
            duration_ = 0;
            return true;
        }
        double t = static_cast<double>(elapsed) / duration_;
        // ease-out cubic: fast start, soft landing — close to WinUI's
        // (0.1, 0.9, 0.2, 1) selection-indicator curve.
        double eased = 1.0 - (1.0 - t) * (1.0 - t) * (1.0 - t);
        value_ = from_ + static_cast<int>((to_ - from_) * eased);
        return true;
    }
    bool Active() const { return duration_ != 0; }
    int  Value() const { return value_; }

private:
    int   value_;
    int   from_;
    int   to_;
    DWORD start_;
    int   duration_;
};

inline COLORREF Blend(COLORREF from, COLORREF to, int alpha) {
    alpha = alpha < 0 ? 0 : (alpha > 255 ? 255 : alpha);
    int inv = 255 - alpha;
    return RGB((GetRValue(from) * inv + GetRValue(to) * alpha) / 255,
               (GetGValue(from) * inv + GetGValue(to) * alpha) / 255,
               (GetBValue(from) * inv + GetBValue(to) * alpha) / 255);
}

// ---------------------------------------------------------------------------
// Application
// ---------------------------------------------------------------------------
class Application {
public:
    static void Init(HINSTANCE hInst);
    static int  Run(int nCmdShow);
    static HINSTANCE Instance();
private:
    static HINSTANCE hInstance_;
};

// ---------------------------------------------------------------------------
// String / file helpers
// ---------------------------------------------------------------------------
std::wstring Utf8ToWide(const std::string& bytes);
std::string  WideToUtf8(const std::wstring& text);
bool         ReadFileBytes(const std::wstring& path, std::vector<char>& out);
std::wstring LowerCopy(const std::wstring& text);
std::wstring FileName(const std::wstring& path);
std::wstring ParentDir(const std::wstring& path);
std::wstring JoinPath(const std::wstring& a, const std::wstring& b);

// ---------------------------------------------------------------------------
// GDI painting helpers
// ---------------------------------------------------------------------------
class Painter {
public:
    explicit Painter(HDC dc) : dc_(dc) {}

    void Fill(const RECT& rect, COLORREF color) const;
    void Gradient(const RECT& rect, COLORREF top, COLORREF bottom) const;
    void Rounded(const RECT& rect, int radius, COLORREF fill,
                 COLORREF border = NO_BORDER) const;
    void Frame(const RECT& rect, COLORREF color) const;
    void Line(int x1, int y1, int x2, int y2, COLORREF color) const;
    void Text(const RECT& rect, const wchar_t* text, HFONT font,
              COLORREF color, UINT flags = 0) const;
    void Icon(HICON icon, int x, int y, int size) const;

    HDC DC() const { return dc_; }

private:
    HDC dc_;
};

// Off-screen buffer used to eliminate flicker.
class DoubleBuffer {
public:
    DoubleBuffer(HWND hwnd, const RECT& rect);
    ~DoubleBuffer();

    Painter Painter() const { return wbui::Painter(mem_); }
    void Present(HDC target) const;

private:
    HDC     mem_;
    HBITMAP bitmap_;
    HGDIOBJ oldBitmap_;
    RECT    rect_;
};

// ---------------------------------------------------------------------------
// Window base class
// ---------------------------------------------------------------------------
class Window {
public:
    Window();
    virtual ~Window();

    bool Create(const wchar_t* className, const wchar_t* title, DWORD style,
                DWORD exStyle, int x, int y, int width, int height,
                HWND parent, HMENU menu = nullptr);
    void Destroy();
    void SetPos(int x, int y, int width, int height, bool repaint = true);
    void SetFocus();
    void Invalidate(bool erase = false);

    HWND Handle() const { return hwnd_; }
    bool Valid() const { return hwnd_ != nullptr; }
    RECT ClientRect() const;

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

protected:
    virtual bool OnCreate() { return true; }
    virtual void OnDestroy() {}
    virtual void OnPaint(Painter& painter) { (void)painter; }
    virtual void OnSize(int width, int height) { (void)width; (void)height; }
    virtual void OnLButtonDown(int x, int y) { (void)x; (void)y; }
    virtual void OnLButtonUp(int x, int y) { (void)x; (void)y; }
    virtual void OnLButtonDblClk(int x, int y) { (void)x; (void)y; }
    virtual void OnRButtonDown(int x, int y) { (void)x; (void)y; }
    virtual void OnMouseMove(int x, int y) { (void)x; (void)y; }
    virtual void OnMouseLeave() {}
    virtual bool OnMouseWheel(int delta, int x, int y)
    { (void)delta; (void)x; (void)y; return false; }
    virtual void OnKeyDown(UINT vk) { (void)vk; }
    virtual void OnCommand(WORD id, WORD code, HWND control)
    { (void)id; (void)code; (void)control; }
    virtual void OnTimer(UINT_PTR id) { (void)id; }
    virtual LRESULT OnMessage(UINT msg, WPARAM wp, LPARAM lp, bool& handled)
    { (void)msg; (void)wp; (void)lp; handled = false; return 0; }

    HWND      hwnd_;
    HINSTANCE instance_;

private:
    static bool EnsureRegistered(HINSTANCE hInst);
    bool        tracking_;
};

// ---------------------------------------------------------------------------
// Shared theme resources (initialized by InitTheme)
// ---------------------------------------------------------------------------
// WinUI 3 type ramp, at 96 DPI (from generic.xaml):
// caption 12/16, body 14/20, subtitle 20/28, title 28/36.
extern HFONT   g_fontUI;      // body 14
extern HFONT   g_fontSmall;   // caption 12
extern HFONT   g_fontTitle;   // title 28 semibold
extern HFONT   g_fontIcon;    // body 14 semibold
extern HBRUSH  g_brushBg;
extern HBRUSH  g_brushSidebar;
extern HBRUSH  g_brushHover;
extern HBRUSH  g_brushSelected;

// Load the two RCDATA fonts into this process only; no system install and no
// dependency on the machine's fonts or ClearType setting.
void InitEmbeddedFonts();

void InitTheme();

// WinUI 3 dark palette. Values are the token colours composited onto the
// solid base #202020 (the XP-safe fallback when Mica is unavailable).
extern COLORREF g_colorBg;          // SolidBackgroundFillColorBase, #202020
extern COLORREF g_colorPanel;       // navigation pane, same base
extern COLORREF g_colorTitle;       // title bar base
extern COLORREF g_colorBorder;      // ControlStrokeColorDefault, #303030
extern COLORREF g_colorText;        // TextFillColorPrimary, #FFFFFF
extern COLORREF g_colorMuted;       // TextFillColorSecondary, #CCCCCC
extern COLORREF g_colorAccent;      // AccentFillColorDefault, #4CC2FF
extern COLORREF g_colorAccentDark;  // accent pressed
extern COLORREF g_colorHover;       // ControlFillColorSecondary, #323232
extern COLORREF g_colorCard;        // CardBackgroundFillColorDefault, #2B2B2B
extern COLORREF g_colorCardStroke;  // CardStrokeColorDefault, #303030
extern COLORREF g_colorControl;     // ControlFillColorDefault, #2D2D2D
extern COLORREF g_colorSubtle;      // ControlFillColorTertiary, #272727
extern COLORREF g_colorInput;       // ControlFillColorInputActive, #1E1E1E
extern COLORREF g_colorCritical;    // close button hover, #C42B1C
extern COLORREF g_colorOnAccent;    // TextFillColorInverse, #000000

} // namespace wbui

#endif // WBUI_CORE_H
