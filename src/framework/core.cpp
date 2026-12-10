#include "wbui/core.h"
#include "../res/resource.h"
#include <algorithm>

namespace wbui {

// ---------------------------------------------------------------------------
// Globals
// ---------------------------------------------------------------------------
HINSTANCE Application::hInstance_ = nullptr;

HFONT   g_fontUI       = nullptr;
HFONT   g_fontSmall    = nullptr;
HFONT   g_fontTitle    = nullptr;
HFONT   g_fontIcon     = nullptr;
HBRUSH  g_brushBg      = nullptr;
HBRUSH  g_brushSidebar = nullptr;
HBRUSH  g_brushHover   = nullptr;
HBRUSH  g_brushSelected= nullptr;

// Dark theme palette, composited onto the solid base colour.
COLORREF g_colorBg         = RGB(32, 32, 32);   // solid base #202020
COLORREF g_colorPanel      = RGB(32, 32, 32);   // navigation pane: same as base
COLORREF g_colorTitle      = RGB(32, 32, 32);
COLORREF g_colorBorder     = RGB(48, 48, 48);   // stroke ~ rgba(255,255,255,.071) on base
COLORREF g_colorText       = RGB(255, 255, 255); // text primary 100%
COLORREF g_colorMuted      = RGB(204, 204, 204); // text secondary 77.3%
COLORREF g_colorAccent     = RGB(76, 194, 255);  // #4CC2FF
COLORREF g_colorAccentDark = RGB(48, 148, 205);
COLORREF g_colorHover      = RGB(50, 50, 50);    // subtle fill on hover
COLORREF g_colorCard       = RGB(38, 38, 38);    // card fill rgba(255,255,255,.051) on base
COLORREF g_colorCardStroke = RGB(39, 39, 39);    // card stroke rgba(0,0,0,.098) on base
COLORREF g_colorControl    = RGB(47, 47, 47);    // control fill rgba(255,255,255,.059) on base
COLORREF g_colorSubtle     = RGB(43, 43, 43);    // subtle fill secondary
COLORREF g_colorInput      = RGB(30, 30, 30);    // input active rgba(30,30,30,.702)
COLORREF g_colorCritical   = RGB(196, 43, 28);   // #C42B1C
COLORREF g_colorOnAccent   = RGB(0, 0, 0);

static bool g_darkTheme = true;

void SetTheme(bool dark) {
    g_darkTheme = dark;
    if (dark) {
        g_colorBg         = RGB(32, 32, 32);
        g_colorPanel      = RGB(32, 32, 32);
        g_colorTitle      = RGB(32, 32, 32);
        g_colorBorder     = RGB(48, 48, 48);
        g_colorText       = RGB(255, 255, 255);
        g_colorMuted      = RGB(204, 204, 204);
        g_colorAccent     = RGB(76, 194, 255);
        g_colorAccentDark = RGB(48, 148, 205);
        g_colorHover      = RGB(50, 50, 50);
        g_colorCard       = RGB(38, 38, 38);
        g_colorCardStroke = RGB(39, 39, 39);
        g_colorControl    = RGB(47, 47, 47);
        g_colorSubtle     = RGB(43, 43, 43);
        g_colorInput      = RGB(30, 30, 30);
        g_colorCritical   = RGB(196, 43, 28);
        g_colorOnAccent   = RGB(0, 0, 0);
    } else {
        g_colorBg         = RGB(243, 243, 243);
        g_colorPanel      = RGB(249, 249, 249);
        g_colorTitle      = RGB(243, 243, 243);
        g_colorBorder     = RGB(225, 225, 225);
        g_colorText       = RGB(27, 27, 27);
        g_colorMuted      = RGB(100, 100, 100);
        g_colorAccent     = RGB(0, 120, 212);
        g_colorAccentDark = RGB(0, 99, 177);
        g_colorHover      = RGB(232, 232, 232);
        g_colorCard       = RGB(255, 255, 255);
        g_colorCardStroke = RGB(230, 230, 230);
        g_colorControl    = RGB(255, 255, 255);
        g_colorSubtle     = RGB(246, 246, 246);
        g_colorInput      = RGB(255, 255, 255);
        g_colorCritical   = RGB(196, 43, 28);
        g_colorOnAccent   = RGB(255, 255, 255);
    }
}

bool IsDarkTheme() { return g_darkTheme; }

// ---------------------------------------------------------------------------
// Application
// ---------------------------------------------------------------------------
void Application::Init(HINSTANCE hInst) { hInstance_ = hInst; }

HINSTANCE Application::Instance() { return hInstance_; }

int Application::Run(int) {
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

// ---------------------------------------------------------------------------
// String / file helpers
// ---------------------------------------------------------------------------
std::wstring Utf8ToWide(const std::string& bytes) {
    if (bytes.empty()) return std::wstring();
    int need = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                   bytes.data(), static_cast<int>(bytes.size()),
                                   nullptr, 0);
    if (need <= 0) {
        need = MultiByteToWideChar(CP_ACP, 0, bytes.data(),
                                   static_cast<int>(bytes.size()), nullptr, 0);
        if (need <= 0) return std::wstring();
        std::wstring out(static_cast<size_t>(need), L'\0');
        MultiByteToWideChar(CP_ACP, 0, bytes.data(),
                            static_cast<int>(bytes.size()), &out[0], need);
        return out;
    }
    std::wstring out(static_cast<size_t>(need), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(),
                        static_cast<int>(bytes.size()), &out[0], need);
    return out;
}

std::string WideToUtf8(const std::wstring& text) {
    if (text.empty()) return std::string();
    int need = WideCharToMultiByte(CP_UTF8, 0, text.data(),
                                   static_cast<int>(text.size()), nullptr, 0,
                                   nullptr, nullptr);
    if (need <= 0) return std::string();
    std::string out(static_cast<size_t>(need), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                        &out[0], need, nullptr, nullptr);
    return out;
}

bool ReadFileBytes(const std::wstring& path, std::vector<char>& out) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD size = GetFileSize(h, nullptr);
    if (size == INVALID_FILE_SIZE || size == 0) {
        CloseHandle(h);
        return false;
    }
    out.resize(size + 1, 0);
    DWORD read = 0;
    BOOL ok = ReadFile(h, out.data(), size, &read, nullptr);
    CloseHandle(h);
    if (!ok) {
        out.clear();
        return false;
    }
    out.resize(read);
    return true;
}

std::wstring LowerCopy(const std::wstring& text) {
    std::wstring out = text;
    if (!out.empty()) CharLowerBuffW(&out[0], static_cast<DWORD>(out.size()));
    return out;
}

std::wstring FileName(const std::wstring& path) {
    size_t pos = path.find_last_of(L"\\/");
    return pos == std::wstring::npos ? path : path.substr(pos + 1);
}

std::wstring ParentDir(const std::wstring& path) {
    size_t pos = path.find_last_of(L"\\/");
    if (pos == std::wstring::npos) return std::wstring();
    if (pos == 2 && path.size() > 2 && path[1] == L':') return path.substr(0, 3);
    return path.substr(0, pos);
}

std::wstring JoinPath(const std::wstring& a, const std::wstring& b) {
    if (b.empty()) return a;
    if (b[0] == L'\\' || b[0] == L'/' || (b.size() > 1 && b[1] == L':')) return b;
    if (a.empty()) return b;
    return a + (a.back() == L'\\' ? L"" : L"\\") + b;
}

// ---------------------------------------------------------------------------
// Painter
// ---------------------------------------------------------------------------
void Painter::Fill(const RECT& rect, COLORREF color) const {
    HBRUSH brush = CreateSolidBrush(color);
    ::FillRect(dc_, &rect, brush);
    DeleteObject(brush);
}

void Painter::Gradient(const RECT& rect, COLORREF top, COLORREF bottom) const {
    if (rect.bottom <= rect.top) return;
    int h = rect.bottom - rect.top;
    for (int y = rect.top; y < rect.bottom; ++y) {
        double t = static_cast<double>(y - rect.top) / (h > 1 ? h - 1 : 1);
        int r = static_cast<int>(GetRValue(top)  + (GetRValue(bottom)  - GetRValue(top))  * t);
        int g = static_cast<int>(GetGValue(top)  + (GetGValue(bottom)  - GetGValue(top))  * t);
        int b = static_cast<int>(GetBValue(top)  + (GetBValue(bottom)  - GetBValue(top))  * t);
        RECT row = { rect.left, y, rect.right, y + 1 };
        Fill(row, RGB(r, g, b));
    }
}

void Painter::Rounded(const RECT& rect, int radius, COLORREF fill,
                      COLORREF border) const {
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = border == NO_BORDER
        ? static_cast<HPEN>(GetStockObject(NULL_PEN))
        : CreatePen(PS_SOLID, 1, border);
    HBRUSH oldBrush = static_cast<HBRUSH>(SelectObject(dc_, brush));
    HPEN oldPen = static_cast<HPEN>(SelectObject(dc_, pen));
    ::RoundRect(dc_, rect.left, rect.top, rect.right, rect.bottom,
                radius * 2, radius * 2);
    SelectObject(dc_, oldBrush);
    SelectObject(dc_, oldPen);
    DeleteObject(brush);
    if (border != NO_BORDER) DeleteObject(pen);
}

void Painter::Frame(const RECT& rect, COLORREF color) const {
    RECT r = rect;
    Fill(RECT{ r.left, r.top, r.right, r.top + 1 }, color);
    Fill(RECT{ r.left, r.bottom - 1, r.right, r.bottom }, color);
    Fill(RECT{ r.left, r.top, r.left + 1, r.bottom }, color);
    Fill(RECT{ r.right - 1, r.top, r.right, r.bottom }, color);
}

void Painter::Line(int x1, int y1, int x2, int y2, COLORREF color) const {
    HPEN pen = CreatePen(PS_SOLID, 1, color);
    HPEN old = static_cast<HPEN>(SelectObject(dc_, pen));
    MoveToEx(dc_, x1, y1, nullptr);
    LineTo(dc_, x2, y2);
    SelectObject(dc_, old);
    DeleteObject(pen);
}

void Painter::Text(const RECT& rect, const wchar_t* text, HFONT font,
                   COLORREF color, UINT flags) const {
    if (!text || !*text) return;
    HFONT oldFont = static_cast<HFONT>(SelectObject(dc_, font));
    COLORREF oldColor = SetTextColor(dc_, color);
    int oldMode = SetBkMode(dc_, TRANSPARENT);
    RECT r = rect;
    DrawTextW(dc_, text, -1, &r, flags | DT_NOPREFIX);
    SetBkMode(dc_, oldMode);
    SetTextColor(dc_, oldColor);
    SelectObject(dc_, oldFont);
}

void Painter::Icon(HICON icon, int x, int y, int size) const {
    if (!icon) return;
    DrawIconEx(dc_, x, y, icon, size, size, 0, nullptr, DI_NORMAL);
}

// ---------------------------------------------------------------------------
// DoubleBuffer
// ---------------------------------------------------------------------------
DoubleBuffer::DoubleBuffer(HWND hwnd, const RECT& rect) : rect_(rect) {
    HDC screen = GetDC(hwnd);
    mem_ = CreateCompatibleDC(screen);
    bitmap_ = CreateCompatibleBitmap(screen,
                                     rect.right - rect.left,
                                     rect.bottom - rect.top);
    oldBitmap_ = SelectObject(mem_, bitmap_);
    ReleaseDC(hwnd, screen);
}

DoubleBuffer::~DoubleBuffer() {
    SelectObject(mem_, oldBitmap_);
    DeleteObject(bitmap_);
    DeleteDC(mem_);
}

void DoubleBuffer::Present(HDC target) const {
    BitBlt(target, rect_.left, rect_.top,
           rect_.right - rect_.left, rect_.bottom - rect_.top,
           mem_, 0, 0, SRCCOPY);
}

// ---------------------------------------------------------------------------
// Window
// ---------------------------------------------------------------------------
Window::Window() : hwnd_(nullptr), instance_(nullptr), tracking_(false) {}

Window::~Window() {
    if (hwnd_ && IsWindow(hwnd_)) DestroyWindow(hwnd_);
}

bool Window::EnsureRegistered(HINSTANCE hInst) {
    static bool registered = false;
    if (registered) return true;
    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc   = &Window::WndProc;
    wc.cbClsExtra    = 0;
    wc.cbWndExtra    = 0;
    wc.hInstance     = hInst;
    wc.hIcon         = LoadIconW(hInst, MAKEINTRESOURCEW(1));
    if (!wc.hIcon) wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = g_brushBg ? g_brushBg
                                 : static_cast<HBRUSH>(GetStockObject(DKGRAY_BRUSH));
    wc.lpszClassName = L"WBUIWindowClass";
    if (!RegisterClassExW(&wc)) return false;
    registered = true;
    return true;
}

bool Window::Create(const wchar_t* className, const wchar_t* title, DWORD style,
                    DWORD exStyle, int x, int y, int width, int height,
                    HWND parent, HMENU menu) {
    HINSTANCE inst = Application::Instance() ? Application::Instance() : instance_;
    if (!inst) inst = GetModuleHandleW(nullptr);
    if (!EnsureRegistered(inst)) return false;
    const wchar_t* cls = (className && *className)
                             ? className : L"WBUIWindowClass";
    hwnd_ = CreateWindowExW(exStyle, cls, title, style, x, y, width, height,
                            parent, menu, inst, static_cast<LPVOID>(this));
    return hwnd_ != nullptr;
}

void Window::Destroy() {
    if (hwnd_ && IsWindow(hwnd_)) DestroyWindow(hwnd_);
    hwnd_ = nullptr;
}

void Window::SetPos(int x, int y, int width, int height, bool repaint) {
    if (hwnd_) SetWindowPos(hwnd_, nullptr, x, y, width, height,
                            repaint ? SWP_SHOWWINDOW : SWP_NOZORDER);
}

void Window::SetFocus() { if (hwnd_) ::SetFocus(hwnd_); }

void Window::Invalidate(bool erase) {
    // The parent paints its whole client area, so children must be invalidated
    // as well or their custom drawing gets covered by the parent's background.
    if (hwnd_) {
        RedrawWindow(hwnd_, nullptr, nullptr,
                     RDW_INVALIDATE | RDW_ALLCHILDREN | (erase ? RDW_ERASE : 0));
    }
}

RECT Window::ClientRect() const {
    RECT r = {};
    if (hwnd_) GetClientRect(hwnd_, &r);
    return r;
}

LRESULT CALLBACK Window::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    Window* self = nullptr;
    if (msg == WM_NCCREATE) {
        CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        self = static_cast<Window*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                          reinterpret_cast<LONG_PTR>(self));
        if (self) {
            self->hwnd_ = hwnd;
            self->instance_ = cs->hInstance;
        }
    } else {
        self = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    if (!self) return DefWindowProcW(hwnd, msg, wp, lp);

    bool handled = false;
    LRESULT result = self->OnMessage(msg, wp, lp, handled);
    if (handled) return result;

    switch (msg) {
    case WM_ERASEBKGND:
        return 1;

    case WM_CREATE:
        return self->OnCreate() ? 0 : -1;

    case WM_DESTROY:
        self->OnDestroy();
        break;

    case WM_SIZE:
        self->OnSize(LOWORD(lp), HIWORD(lp));
        break;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT r;
        GetClientRect(hwnd, &r);
        if (r.right > r.left && r.bottom > r.top) {
            DoubleBuffer buffer(hwnd, r);
            Painter painter = buffer.Painter();
            painter.Fill(r, g_colorBg);
            self->OnPaint(painter);
            buffer.Present(dc);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_LBUTTONDOWN:
        self->OnLButtonDown(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        break;

    case WM_LBUTTONUP:
        self->OnLButtonUp(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        break;

    case WM_LBUTTONDBLCLK:
        self->OnLButtonDblClk(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        break;

    case WM_RBUTTONDOWN:
        self->OnRButtonDown(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        break;

    case WM_MOUSEMOVE: {
        if (!self->tracking_) {
            TRACKMOUSEEVENT tme = {};
            tme.cbSize = sizeof(tme);
            tme.dwFlags = TME_LEAVE;
            tme.hwndTrack = hwnd;
            TrackMouseEvent(&tme);
            self->tracking_ = true;
        }
        self->OnMouseMove(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        break;
    }

    case WM_MOUSELEAVE:
        self->tracking_ = false;
        self->OnMouseLeave();
        break;

    case WM_MOUSEWHEEL: {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(hwnd, &pt);
        if (self->OnMouseWheel(GET_WHEEL_DELTA_WPARAM(wp), pt.x, pt.y))
            return 0;
        break;
    }

    case WM_KEYDOWN:
        self->OnKeyDown(static_cast<UINT>(wp));
        break;

    case WM_COMMAND:
        self->OnCommand(LOWORD(wp), HIWORD(wp),
                        reinterpret_cast<HWND>(lp));
        break;

    case WM_TIMER:
        self->OnTimer(static_cast<UINT_PTR>(wp));
        break;

    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ---------------------------------------------------------------------------
// Theme
// ---------------------------------------------------------------------------
// Type ramp values are pixels at 96 DPI, not points.
static HFONT MakeFontPx(int px, int weight, const wchar_t* face) {
    HDC dc = GetDC(nullptr);
    int height = -MulDiv(px, GetDeviceCaps(dc, LOGPIXELSY), 96);
    ReleaseDC(nullptr, dc);
    return CreateFontW(height, 0, 0, 0, weight, 0, 0, 0,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                       DEFAULT_PITCH | FF_SWISS, face);
}

static bool LoadEmbeddedFont(HINSTANCE inst, WORD resourceId) {
    HRSRC res = FindResourceW(inst, MAKEINTRESOURCEW(resourceId), RT_RCDATA);
    if (!res) return false;
    HGLOBAL data = LoadResource(inst, res);
    if (!data) return false;
    DWORD size = SizeofResource(inst, res);
    void* bytes = LockResource(data);
    if (!bytes || !size) return false;
    DWORD count = 0;
    // Private to this process: not installed, not enumerated by other apps.
    return AddFontMemResourceEx(bytes, size, nullptr, &count) != nullptr && count > 0;
}

void InitEmbeddedFonts() {
    HINSTANCE inst = Application::Instance()
                         ? Application::Instance() : GetModuleHandleW(nullptr);
    LoadEmbeddedFont(inst, IDR_FONT_REGULAR);
    LoadEmbeddedFont(inst, IDR_FONT_SEMIBOLD);
}

void InitTheme() {
    if (g_fontUI) return;

    // Fonts are embedded in the EXE (Noto Sans SC subset, SIL OFL), so the
    // UI never depends on what the machine has installed or on ClearType.
    InitEmbeddedFonts();
    const wchar_t* face = L"Toolbox UI";

    g_fontUI    = MakeFontPx(14, FW_NORMAL,   face); // body
    g_fontSmall = MakeFontPx(12, FW_NORMAL,   face); // caption
    g_fontTitle = MakeFontPx(28, FW_SEMIBOLD, face); // title
    g_fontIcon  = MakeFontPx(14, FW_SEMIBOLD, face); // body, semibold

    g_brushBg       = CreateSolidBrush(g_colorBg);
    g_brushSidebar  = CreateSolidBrush(g_colorPanel);
    g_brushHover    = CreateSolidBrush(g_colorHover);
    g_brushSelected = CreateSolidBrush(g_colorAccentDark);
}

} // namespace wbui
