#include "mainwindow.h"
#include "wbui/iconcache.h"
#include <algorithm>
#include <cmath>

using namespace wbui;

namespace {
// Layout metrics: 48px title bar, 320px nav pane, 36px page padding.
const int TITLE_H   = 48;
const int NAV_W     = 320;
const int NAV_RAIL  = 56;    // collapsed navigation width
const int PAGE_PAD  = 36;
const int HEADER_H  = 80;   // 24px margin + title 36 + subtitle 20
const int TOOLBAR_H = 56;
const int STATUS_H  = 32;

const WORD ID_SEARCH  = 3;
const WORD ID_REFRESH = 1001;
const WORD ID_OPEN    = 2001;
const WORD ID_REVEAL  = 2002;
const WORD ID_DETAILS = 2003;

// The native EDIT paints its own background over the parent's frame and
// placeholder. Subclass only WM_PAINT to draw those on top of the text.
// A floating info card shown on hover / right-click details. It is a separate
// topmost tool window so it is never painted over by the tool grid child.
class InfoTip : public wbui::Window {
public:
    const wbui::ToolGrid::Item* Item = nullptr;

    bool Show(HWND owner, int screenX, int screenY) {
        if (!Valid()) {
            if (!Create(L"", L"", WS_POPUP,
                        WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TOPMOST,
                        screenX, screenY, W, H, owner, nullptr)) return false;
        }
        SetWindowPos(hwnd_, HWND_TOPMOST, screenX, screenY, W, H,
                     SWP_NOACTIVATE | SWP_SHOWWINDOW);
        Invalidate();
        return true;
    }
    void Hide() { if (Valid()) ShowWindow(hwnd_, SW_HIDE); }
    static const int W = 348;
    static const int H = 168;

protected:
    void OnPaint(wbui::Painter& p) override {
        RECT r = ClientRect();
        int w = r.right, h = r.bottom;
        p.Rounded(RECT{ 0, 0, w, h }, 8, g_colorControl, g_colorBorder);
        p.Rounded(RECT{ 0, 12, 4, h - 12 }, 2, g_colorAccent, NO_BORDER);
        if (!Item) return;
        int tx = 18;
        RECT title = { tx, 14, w - 16, 40 };
        p.Text(title, Item->name.c_str(), g_fontIcon, g_colorText,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        if (!Item->badge.empty()) {
            int bw = 12 + 7 * static_cast<int>(Item->badge.size());
            RECT badge = { w - 16 - bw, 18, w - 16, 36 };
            p.Rounded(badge, 3, g_colorSubtle, g_colorBorder);
            p.Text(badge, Item->badge.c_str(), g_fontSmall, g_colorMuted,
                   DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        p.Line(16, 44, w - 16, 44, g_colorBorder);
        RECT cap = { tx, 50, w - 16, 70 };
        p.Text(cap, L"这是什么意思：", g_fontSmall, g_colorAccent,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        RECT body = { tx, 72, w - 16, 116 };
        COLORREF oldText = SetTextColor(p.DC(), g_colorText);
        int oldMode = SetBkMode(p.DC(), TRANSPARENT);
        DrawTextW(p.DC(), Item->desc.c_str(), -1, &body,
                  DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX);
        SetBkMode(p.DC(), oldMode);
        SetTextColor(p.DC(), oldText);
        std::wstring meta = L"发布者：";
        meta += Item->publisher.empty() ? L"未标注" : Item->publisher;
        if (!Item->category.empty()) meta += L"   分类：" + Item->category;
        RECT metaRect = { tx, 120, w - 16, 140 };
        p.Text(metaRect, meta.c_str(), g_fontSmall, g_colorMuted,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        RECT foot = { tx, 142, w - 16, h - 8 };
        p.Text(foot, L"信息来源于图吧工具箱 · 示例不含第三方程序",
               g_fontSmall, g_colorMuted,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
};

WNDPROC g_origSearchProc = nullptr;

LRESULT CALLBACK SearchSubclass(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    LRESULT result = CallWindowProcW(g_origSearchProc, hwnd, msg, wp, lp);
    if (msg != WM_PAINT) return result;

    HDC dc = GetDC(hwnd);
    RECT rc;
    GetClientRect(hwnd, &rc);
    HPEN pen = CreatePen(PS_SOLID, 1, g_colorBorder);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
    RoundRect(dc, 0, 0, rc.right, rc.bottom, 8, 8);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(pen);

    if (GetWindowTextLengthW(hwnd) == 0) {
        HFONT oldFont = static_cast<HFONT>(SelectObject(dc, g_fontSmall));
        COLORREF oldColor = SetTextColor(dc, RGB(128, 128, 128));
        int oldMode = SetBkMode(dc, TRANSPARENT);
        RECT text = { 10, 0, rc.right - 8, rc.bottom };
        DrawTextW(dc, L"搜索工具名称或说明", -1, &text,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SetBkMode(dc, oldMode);
        SetTextColor(dc, oldColor);
        SelectObject(dc, oldFont);
    }
    ReleaseDC(hwnd, dc);
    return result;
}
}

MainWindow::MainWindow()
    : tip_(nullptr), search_(nullptr), editBrush_(nullptr), hoverButton_(0),
      categoryIndex_(0), statusToolCount_(0), globalSearch_(false),
      navCollapsed_(false), navHover_(false), navWidth_(NAV_W), navTarget_(NAV_W),
      tipIndex_(-1), tipX_(0), tipY_(0), lastHoverX_(0), lastHoverY_(0) {}

bool MainWindow::Initialize(const std::wstring& rootDir) {
    rootDir_ = rootDir;
    return true;
}

bool MainWindow::OnCreate() {
    tip_ = static_cast<void*>(new InfoTip());
    bool dark = wbui::LowerCopy(ReadSetting(L"Theme", L"dark")) != L"light";
    SetTheme(dark);
    navCollapsed_ = wbui::LowerCopy(ReadSetting(L"NavCollapsed", L"false")) == L"true";
    navWidth_ = navTarget_ = navCollapsed_ ? NAV_RAIL : NAV_W;
    navAnim_.Set(navWidth_);
    favorites_ = ReadFavorites();
    editBrush_ = CreateSolidBrush(g_colorInput);

    RECT r = ClientRect();
    // Search box: 32px tall, 4px corner radius (frame drawn by parent).
    search_ = CreateWindowExW(0, L"EDIT", L"",
                              WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                              NAV_W + PAGE_PAD, TITLE_H + HEADER_H + 12,
                              std::max(120, static_cast<int>(r.right) - NAV_W - 220), 32,
                              hwnd_, reinterpret_cast<HMENU>(ID_SEARCH),
                              instance_, nullptr);
    if (search_) {
        SendMessageW(search_, WM_SETFONT,
                     reinterpret_cast<WPARAM>(g_fontUI), TRUE);
        SendMessageW(search_, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                     MAKELPARAM(10, 8));
        g_origSearchProc = reinterpret_cast<WNDPROC>(
            SetWindowLongPtrW(search_, GWLP_WNDPROC,
                              reinterpret_cast<LONG_PTR>(SearchSubclass)));
    }

    btnRefresh_.Create(L"", L"刷新", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                       0, 0, 0, 88, 32, hwnd_,
                       reinterpret_cast<HMENU>(ID_REFRESH));
    btnRefresh_.Text = L"重新扫描";
    btnRefresh_.OnClick = [this]() { Rescan(); };

    // NavigationView pane: header (hamburger + label) drawn by parent.
    catList_.Create(L"", L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                    0, 0, TITLE_H + 48, NAV_W, 400, hwnd_, 0);
    grid_.Create(L"", L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                 0, NAV_W, TITLE_H + HEADER_H + TOOLBAR_H, 600, 400, hwnd_, 0);

    catList_.OnSelectionChanged = [this](int index) {
        categoryIndex_ = index;
        grid_.ResetScroll();
        ApplyFilter();
        Invalidate();
    };
    grid_.OnActivate = [this](int) {
        const ToolItem* tool = CurrentToolPtr();
        if (!tool) return;
        if (!LaunchTool(*tool)) {
            std::wstring msg = L"无法启动：\n" + tool->path;
            MessageBoxW(hwnd_, msg.c_str(), L"工具箱", MB_ICONERROR | MB_OK);
        }
    };
    grid_.OnContext = [this](int, int x, int y) {
        const ToolItem* tool = CurrentToolPtr();
        if (!tool) return;
        HMENU menu = CreatePopupMenu();
        AppendMenuW(menu, MF_STRING, ID_OPEN,   L"启动工具");
        AppendMenuW(menu, MF_STRING, ID_REVEAL, L"打开文件所在位置");
        AppendMenuW(menu, MF_STRING, ID_DETAILS,L"工具详情");
        POINT pt = { x, y };
        ClientToScreen(hwnd_, &pt);
        TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD,
                       pt.x, pt.y, 0, hwnd_, nullptr);
        DestroyMenu(menu);
    };
    grid_.OnToggleFavorite = [this](int index) { ToggleFavorite(index); };
    grid_.OnHoverChanged = [this](int index, int sx, int sy) {
        if (index < 0) { HideInfoTip(); return; }
        lastHoverX_ = sx; lastHoverY_ = sy;
        ShowInfoTip(index, sx, sy);
    };

    Layout();
    Rescan();
    return true;
}

void MainWindow::OnDestroy() {
    WriteSetting(L"RootDir", rootDir_);
    RECT wr = {};
    GetWindowRect(hwnd_, &wr);
    WriteSetting(L"WinX", std::to_wstring(wr.left));
    WriteSetting(L"WinY", std::to_wstring(wr.top));
    WriteSetting(L"WinW", std::to_wstring(wr.right - wr.left));
    WriteSetting(L"WinH", std::to_wstring(wr.bottom - wr.top));
    WriteSetting(L"NavCollapsed", navCollapsed_ ? L"true" : L"false");
    if (tip_) { static_cast<InfoTip*>(tip_)->Destroy(); delete static_cast<InfoTip*>(tip_); tip_ = nullptr; }
    if (editBrush_) { DeleteObject(editBrush_); editBrush_ = nullptr; }
    PostQuitMessage(0);
}

int MainWindow::NavWidth() const { return navWidth_; }

void MainWindow::Layout() {
    RECT r = ClientRect();
    int w = r.right;
    int h = r.bottom;
    if (w < 200 || h < 200) return;
    int nw = NavWidth();
    catList_.Compact = nw <= NAV_RAIL + 4;
    catList_.SetPos(0, TITLE_H + 48, nw, h - TITLE_H - 48 - STATUS_H);
    if (search_) {
        SetWindowPos(search_, nullptr, nw + PAGE_PAD, TITLE_H + HEADER_H + 12,
                     std::max(120, w - nw - 220), 32, SWP_NOZORDER);
    }
    btnRefresh_.SetPos(std::max(nw + PAGE_PAD, w - 124),
                       TITLE_H + HEADER_H + 12, 88, 32);
    grid_.SetPos(nw, TITLE_H + HEADER_H + TOOLBAR_H, w - nw,
                 h - TITLE_H - HEADER_H - TOOLBAR_H - STATUS_H);
    Invalidate();
}

void MainWindow::OnSize(int, int) { Layout(); }

void MainWindow::OnPaint(wbui::Painter& p) {
    RECT r = ClientRect();
    int w = r.right;
    int h = r.bottom;

    // Title bar: Mica falls back to solid base on XP.
    RECT title = { 0, 0, w, TITLE_H };
    p.Fill(title, g_colorTitle);
    p.Line(0, TITLE_H - 1, w, TITLE_H - 1, g_colorBorder);
    HICON appIcon = IconCache::Get(std::wstring(), 0);
    p.Icon(appIcon, 12, 16, 16);
    RECT titleText = { 36, 10, w - 208, TITLE_H - 10 };
    p.Text(titleText, L"工具箱", g_fontUI, g_colorText,
           DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    // Caption buttons (46px hit targets). Theme toggle sits left of minimize.
    RECT themeBtn = { w - 184, 0, w - 138, TITLE_H };
    RECT minBtn   = { w - 138, 0, w - 92, TITLE_H };
    RECT maxBtn   = { w - 92, 0, w - 46, TITLE_H };
    RECT closeBtn = { w - 46, 0, w, TITLE_H };
    if (hoverButton_ >= 1 && hoverButton_ <= 3) {
        p.Fill(hoverButton_ == 1 ? themeBtn
               : hoverButton_ == 2 ? minBtn : maxBtn,
               Blend(g_colorTitle, g_colorHover, captionFill_.Value()));
    }
    if (hoverButton_ == 4) {
        p.Fill(closeBtn, Blend(g_colorTitle, g_colorCritical, captionFill_.Value()));
    }
    // Theme glyph: crescent for dark, sun for light.
    if (wbui::IsDarkTheme()) {
        p.Frame(RECT{ w - 164, 16, w - 154, 32 }, g_colorText);
        p.Line(w - 167, 20, w - 163, 20, g_colorText);
    } else {
        p.Frame(RECT{ w - 165, 17, w - 157, 31 }, g_colorText);
        for (int i = 0; i < 8; ++i) {
            double a = i * 3.141592653589793 / 4;
            int x1 = w - 161 + static_cast<int>(9 * std::cos(a));
            int y1 = 24 + static_cast<int>(9 * std::sin(a));
            int x2 = w - 161 + static_cast<int>(12 * std::cos(a));
            int y2 = 24 + static_cast<int>(12 * std::sin(a));
            p.Line(x1, y1, x2, y2, g_colorText);
        }
    }
    p.Line(w - 118, 24, w - 110, 24, g_colorText);                 // minimize
    p.Frame(RECT{ w - 76, 19, w - 62, 29 }, g_colorText);          // maximize
    p.Line(w - 32, 19, w - 20, 29, g_colorText);                   // close
    p.Line(w - 20, 19, w - 32, 29, g_colorText);

    // NavigationView header: hamburger (click to collapse/expand) + label.
    int nw = NavWidth();
    RECT navHead = { 0, TITLE_H, nw, TITLE_H + 48 };
    p.Fill(navHead, g_colorPanel);
    int hx = navCollapsed_ ? 20 : 20;
    if (navHover_ && !navCollapsed_) {
        p.Fill(RECT{ 12, TITLE_H + 6, 44, TITLE_H + 42 }, g_colorHover);
    }
    p.Line(hx, TITLE_H + 19, hx + 16, TITLE_H + 19, g_colorText);
    p.Line(hx, TITLE_H + 24, hx + 16, TITLE_H + 24, g_colorText);
    p.Line(hx, TITLE_H + 29, hx + 16, TITLE_H + 29, g_colorText);
    if (!navCollapsed_) {
        RECT navLabel = { 52, TITLE_H + 8, nw - 12, TITLE_H + 40 };
        p.Text(navLabel, L"分类", g_fontUI, g_colorText,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }

    p.Line(nw - 1, TITLE_H, nw - 1, h - STATUS_H, g_colorBorder);

    // Page header: title + subtitle.
    RECT pageTitle = { nw + PAGE_PAD, TITLE_H + 24,
                       w - PAGE_PAD, TITLE_H + 60 };
    std::wstring heading = globalSearch_ ? L"搜索结果" : L"工具箱";
    p.Text(pageTitle, heading.c_str(), g_fontTitle, g_colorText,
           DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    std::wstring subtitle;
    if (globalSearch_) {
        subtitle = L"全部分类  ·  找到 " + std::to_wstring(statusToolCount_) + L" 个工具";
    } else {
        subtitle = L"按目录整理的工具  ·  " +
                   std::to_wstring(categories_.size()) + L" 个分类  ·  " +
                   std::to_wstring(statusToolCount_) + L" 个工具";
    }
    RECT pageSub = { nw + PAGE_PAD, TITLE_H + 60, w - PAGE_PAD, TITLE_H + 80 };
    p.Text(pageSub, subtitle.c_str(), g_fontSmall, g_colorMuted,
           DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    // InfoBar instead of a bare hint when nothing is found.
    if (grid_.Items.empty()) {
        RECT info = { nw + PAGE_PAD, TITLE_H + HEADER_H + TOOLBAR_H + 20,
                      w - PAGE_PAD - 20, TITLE_H + HEADER_H + TOOLBAR_H + 96 };
        p.Rounded(info, 4, g_colorControl, g_colorBorder);
        RECT dot = { info.left + 16, info.top + 18, info.left + 32, info.top + 34 };
        p.Rounded(dot, 8, g_colorAccent, NO_BORDER);
        p.Text(dot, L"i", g_fontSmall, g_colorOnAccent,
               DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        RECT infoTitle = { info.left + 44, info.top + 10, info.right - 12, info.top + 34 };
        p.Text(infoTitle, L"没有可显示的工具", g_fontUI, g_colorText,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        RECT infoBody = { info.left + 44, info.top + 34, info.right - 12, info.bottom - 8 };
        p.Text(infoBody,
               L"在 tools 目录下建立分类文件夹并放入可执行文件，然后按 F5 重新扫描。",
               g_fontSmall, g_colorMuted, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    // Status bar (subtle, secondary text).
    RECT status = { 0, h - STATUS_H, w, h };
    p.Fill(status, g_colorTitle);
    p.Line(0, status.top, w, status.top, g_colorBorder);
    std::wstring info = L"双击打开  /  点星标收藏  /  搜索全部分类  /  F5 刷新";
    RECT statusText = { PAGE_PAD, status.top, w / 2, h };
    p.Text(statusText, info.c_str(), g_fontSmall, g_colorMuted,
           DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT pathText = { w / 2, status.top, w - PAGE_PAD, h };
    p.Text(pathText, rootDir_.c_str(), g_fontSmall, g_colorMuted,
           DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}

void MainWindow::OnCommand(WORD id, WORD code, HWND) {
    if (id == ID_SEARCH && code == EN_CHANGE) {
        wchar_t buffer[256] = {};
        GetWindowTextW(search_, buffer, 256);
        searchText_ = buffer;
        grid_.ResetScroll();
        ApplyFilter();
        Invalidate();
    } else if (id == ID_REFRESH) {
        Rescan();
    } else if (id == ID_OPEN || id == ID_REVEAL || id == ID_DETAILS) {
        const ToolItem* tool = CurrentToolPtr();
        if (!tool) return;
        if (id == ID_OPEN) {
            if (!LaunchTool(*tool)) {
                std::wstring msg = L"无法启动：\n" + tool->path;
                MessageBoxW(hwnd_, msg.c_str(), L"工具箱", MB_ICONERROR | MB_OK);
            }
        } else if (id == ID_REVEAL) {
            OpenFolder(ParentDir(tool->path));
        } else {
            ShowInfoTip(grid_.Selected, lastHoverX_, lastHoverY_);
        }
    }
}

void MainWindow::OnKeyDown(UINT vk) {
    if (vk == VK_ESCAPE && search_ && GetFocus() == search_) {
        SetWindowTextW(search_, L"");
        searchText_.clear();
        ApplyFilter();
    } else if (vk == VK_F5) {
        Rescan();
    }
}

void MainWindow::OnLButtonDown(int x, int y) {
    int w = ClientRect().right;
    if (x >= 12 && x <= 44 && y >= TITLE_H + 6 && y <= TITLE_H + 42) {
        ToggleNav();
        return;
    }
    if (y >= 0 && y < TITLE_H) {
        if (x >= w - 46) { SendMessageW(hwnd_, WM_CLOSE, 0, 0); return; }
        if (x >= w - 92) {
            IsIconic(hwnd_) ? ShowWindow(hwnd_, SW_RESTORE)
                            : ShowWindow(hwnd_, SW_MAXIMIZE);
            return;
        }
        if (x >= w - 138) { ShowWindow(hwnd_, SW_MINIMIZE); return; }
        if (x >= w - 184) { SetDark(!wbui::IsDarkTheme()); return; }
    }
}

void MainWindow::OnMouseMove(int x, int y) {
    int w = ClientRect().right;
    bool overNav = x >= 12 && x <= 44 && y >= TITLE_H + 6 && y <= TITLE_H + 42;
    if (overNav != navHover_) {
        navHover_ = overNav;
        Invalidate();
    }
    int button = 0;
    if (y >= 0 && y < TITLE_H) {
        if (x >= w - 46) button = 4;
        else if (x >= w - 92) button = 3;
        else if (x >= w - 138) button = 2;
        else if (x >= w - 184) button = 1;
    }
    if (button != hoverButton_) {
        hoverButton_ = button;
        captionFill_.AnimateTo(button ? 255 : 0, 83);
        if (hwnd_) SetTimer(hwnd_, 1, 16, nullptr);
        Invalidate();
    }
}

void MainWindow::OnMouseLeave() {
    if (navHover_) {
        navHover_ = false;
        Invalidate();
    }
    if (hoverButton_ != 0) {
        hoverButton_ = 0;
        captionFill_.AnimateTo(0, 83);
        if (hwnd_) SetTimer(hwnd_, 1, 16, nullptr);
        Invalidate();
    }
}

void MainWindow::SetDark(bool dark) {
    wbui::SetTheme(dark);
    WriteSetting(L"Theme", dark ? L"dark" : L"light");
    if (editBrush_) { DeleteObject(editBrush_); editBrush_ = nullptr; }
    editBrush_ = CreateSolidBrush(g_colorInput);
    SyncThemeButton();
    Invalidate();
}

void MainWindow::SyncThemeButton() {
    hoverButton_ = 0;
    captionFill_.Set(0);
    Invalidate();
}

void MainWindow::ToggleNav() {
    navCollapsed_ = !navCollapsed_;
    navTarget_ = navCollapsed_ ? NAV_RAIL : NAV_W;
    navAnim_.Set(navWidth_);
    navAnim_.AnimateTo(navTarget_, 200);
    if (hwnd_) SetTimer(hwnd_, 2, 16, nullptr);
    Invalidate();
}

void MainWindow::ShowInfoTip(int gridIndex, int screenX, int screenY) {
    if (!tip_) return;
    if (gridIndex < 0 || gridIndex >= static_cast<int>(grid_.Items.size())) {
        HideInfoTip();
        return;
    }
    tipIndex_ = gridIndex;
    static_cast<InfoTip*>(tip_)->Item = &grid_.Items[gridIndex];

    // Place next to the cursor in screen coords, flipping near edges.
    RECT wa = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int x = screenX + 18;
    int y = screenY + 18;
    if (x + InfoTip::W > wa.right - 8) x = screenX - InfoTip::W - 18;
    if (y + InfoTip::H > wa.bottom - 8) y = screenY - InfoTip::H - 18;
    if (x < wa.left + 8) x = wa.left + 8;
    if (y < wa.top + 8) y = wa.top + 8;
    static_cast<InfoTip*>(tip_)->Show(hwnd_, x, y);
}

void MainWindow::HideInfoTip() {
    if (tip_) static_cast<InfoTip*>(tip_)->Hide();
    tipIndex_ = -1;
}

void MainWindow::ToggleFavorite(int gridIndex) {
    if (gridIndex < 0 || gridIndex >= static_cast<int>(filteredIndices_.size()) ||
        gridIndex >= static_cast<int>(filteredCats_.size())) return;
    int c = filteredCats_[gridIndex];
    int real = filteredIndices_[gridIndex];
    if (c < 0 || c >= static_cast<int>(categories_.size())) return;
    if (real < 0 || real >= static_cast<int>(categories_[c].tools.size())) return;
    const ToolItem& tool = categories_[c].tools[real];
    if (IsFavorite(favorites_, tool.path)) {
        std::vector<std::wstring> next;
        for (size_t i = 0; i < favorites_.size(); ++i) {
            if (wbui::LowerCopy(favorites_[i]) != wbui::LowerCopy(tool.path))
                next.push_back(favorites_[i]);
        }
        favorites_ = next;
    } else {
        favorites_.push_back(tool.path);
    }
    SaveFavorites(favorites_);
    ApplyFilter();
    Invalidate();
}

void MainWindow::OnTimer(UINT_PTR id) {
    if (id == 2) {
        navAnim_.Tick();
        navWidth_ = navAnim_.Value();
        Layout();
        if (!navAnim_.Active()) KillTimer(hwnd_, 2);
        return;
    }
    if (id != 1 || !captionFill_.Tick()) return;
    if (captionFill_.Active()) Invalidate();
    else KillTimer(hwnd_, 1);
}

LRESULT MainWindow::OnMessage(UINT msg, WPARAM wp, LPARAM lp, bool& handled) {
    if (msg == WM_NCHITTEST) {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(hwnd_, &pt);
        RECT r = ClientRect();
        const int m = 4;
        if (pt.y < TITLE_H) {
            if (pt.x >= r.right - 184) { handled = true; return HTCLIENT; }
            handled = true;
            return HTCAPTION;
        }
        if (pt.x < m && pt.y < m) { handled = true; return HTTOPLEFT; }
        if (pt.x > r.right - m && pt.y < m) { handled = true; return HTTOPRIGHT; }
        if (pt.x < m && pt.y > r.bottom - m) { handled = true; return HTBOTTOMLEFT; }
        if (pt.x > r.right - m && pt.y > r.bottom - m) { handled = true; return HTBOTTOMRIGHT; }
        if (pt.x < m) { handled = true; return HTLEFT; }
        if (pt.x > r.right - m) { handled = true; return HTRIGHT; }
        if (pt.y < m) { handled = true; return HTTOP; }
        if (pt.y > r.bottom - m) { handled = true; return HTBOTTOM; }
        return HTCLIENT;
    }
    if (msg == WM_GETMINMAXINFO) {
        MINMAXINFO* mm = reinterpret_cast<MINMAXINFO*>(lp);
        mm->ptMinTrackSize.x = 900;
        mm->ptMinTrackSize.y = 600;
        handled = true;
        return 0;
    }
    if (msg == WM_CTLCOLOREDIT && editBrush_) {
        HDC dc = reinterpret_cast<HDC>(wp);
        SetTextColor(dc, g_colorText);
        SetBkColor(dc, g_colorInput);
        handled = true;
        return reinterpret_cast<LRESULT>(editBrush_);
    }
    return 0;
}

void MainWindow::Rescan() {
    std::vector<CategoryItem> scanned;
    ScanTools(rootDir_, scanned);
    categories_ = scanned;

    std::vector<CategoryList::Item> items;
    for (size_t i = 0; i < categories_.size(); ++i) {
        CategoryList::Item item;
        item.name = categories_[i].name;
        item.desc = categories_[i].desc;
        item.count = static_cast<int>(categories_[i].tools.size());
        items.push_back(item);
    }
    catList_.SetItems(items);
    int index = categoryIndex_;
    if (index < 0 || index >= static_cast<int>(items.size()))
        index = items.empty() ? -1 : 0;
    categoryIndex_ = index;
    catList_.Select(index);
    ApplyFilter();
    Invalidate();
}

void MainWindow::ApplyFilter() {
    filteredIndices_.clear();
    filteredCats_.clear();
    std::vector<ToolGrid::Item> items;
    std::wstring query = LowerCopy(searchText_);
    globalSearch_ = !query.empty();

    // With a query, search across every category. Otherwise show the selected one.
    int firstCat = globalSearch_ ? 0 : categoryIndex_;
    int lastCat  = globalSearch_ ? static_cast<int>(categories_.size()) - 1
                                 : categoryIndex_;
    for (int c = firstCat; c <= lastCat; ++c) {
        if (c < 0 || c >= static_cast<int>(categories_.size())) continue;
        const std::vector<ToolItem>& tools = categories_[c].tools;
        for (size_t i = 0; i < tools.size(); ++i) {
            if (!query.empty() &&
                LowerCopy(tools[i].name).find(query) == std::wstring::npos &&
                LowerCopy(tools[i].desc).find(query) == std::wstring::npos &&
                LowerCopy(tools[i].category).find(query) == std::wstring::npos) {
                continue;
            }
            ToolGrid::Item gridItem;
            gridItem.name = tools[i].name;
            gridItem.desc = tools[i].desc;
            gridItem.path = tools[i].path;
            gridItem.args = tools[i].args;
            gridItem.workdir = tools[i].workdir;
            gridItem.icon = tools[i].icon;
            gridItem.iconIndex = tools[i].iconIndex;
            gridItem.category = globalSearch_ ? tools[i].category : std::wstring();
            gridItem.publisher = tools[i].publisher;
            gridItem.badge = ToolTypeBadge(tools[i].path);
            gridItem.favorite = IsFavorite(favorites_, tools[i].path);
            items.push_back(gridItem);
            filteredIndices_.push_back(static_cast<int>(i));
            filteredCats_.push_back(c);
        }
    }
    statusToolCount_ = static_cast<int>(items.size());
    grid_.SetItems(items);
}

int MainWindow::CurrentToolIndex() const {
    if (grid_.Selected < 0 ||
        grid_.Selected >= static_cast<int>(filteredIndices_.size())) return -1;
    return filteredIndices_[grid_.Selected];
}

const ToolItem* MainWindow::CurrentToolPtr() const {
    if (grid_.Selected < 0 ||
        grid_.Selected >= static_cast<int>(filteredIndices_.size())) return nullptr;
    if (grid_.Selected >= static_cast<int>(filteredCats_.size())) return nullptr;
    int c = filteredCats_[grid_.Selected];
    int t = filteredIndices_[grid_.Selected];
    if (c < 0 || c >= static_cast<int>(categories_.size())) return nullptr;
    if (t < 0 || t >= static_cast<int>(categories_[c].tools.size())) return nullptr;
    return &categories_[c].tools[t];
}

void MainWindow::ShowToolInfo(int index) {
    if (index < 0 || categoryIndex_ < 0 ||
        categoryIndex_ >= static_cast<int>(categories_.size())) return;
    const ToolItem& tool = categories_[categoryIndex_].tools[index];
    std::wstring detail = L"名称：" + tool.name + L"\n路径：" + tool.path;
    MessageBoxW(hwnd_, detail.c_str(), L"工具详情", MB_ICONINFORMATION | MB_OK);
}
