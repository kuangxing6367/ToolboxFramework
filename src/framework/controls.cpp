#include "wbui/controls.h"
#include "wbui/iconcache.h"
#include <algorithm>
#include <cmath>

namespace wbui {

static bool PointInRect(int x, int y, const RECT& r) {
    return x >= r.left && x < r.right && y >= r.top && y < r.bottom;
}

// A folder glyph drawn with lines; icon fonts are not available on XP.
static void DrawFolderIcon(const Painter& p, int x, int y) {
    p.Fill(RECT{ x, y + 2, x + 7, y + 5 }, RGB(180, 192, 206));
    p.Fill(RECT{ x + 1, y + 5, x + 15, y + 13 }, RGB(206, 216, 228));
    p.Line(x + 1, y + 13, x + 15, y + 13, RGB(170, 182, 196));
    p.Line(x + 15, y + 5, x + 15, y + 13, RGB(170, 182, 196));
}

// Five-point star drawn as a polygon; filled or outline. Kept independent of
// font glyph coverage so the embedded subset does not need extra characters.
static void DrawStar(const Painter& p, int cx, int cy, int r,
                     COLORREF color, bool filled) {
    POINT pts[5];
    for (int i = 0; i < 5; ++i) {
        double ang = -3.141592653589793 / 2 + i * 2 * 3.141592653589793 / 5;
        pts[i].x = cx + static_cast<LONG>(r * std::cos(ang));
        pts[i].y = cy + static_cast<LONG>(r * std::sin(ang));
    }
    HDC dc = p.DC();
    HBRUSH brush = CreateSolidBrush(color);
    HBRUSH oldBrush = static_cast<HBRUSH>(SelectObject(dc, brush));
    HPEN pen = CreatePen(PS_SOLID, 1, color);
    HPEN oldPen = static_cast<HPEN>(SelectObject(dc, pen));
    POINT order[5] = { pts[0], pts[2], pts[4], pts[1], pts[3] };
    if (filled) {
        // A pentagram reads as a filled star at this size.
        Polygon(dc, order, 5);
    } else {
        // Close the loop explicitly; do not rely on the DC's current position,
        // which belongs to whatever the painter drew last.
        Polyline(dc, order, 5);
        POINT closing[2] = { order[4], order[0] };
        Polyline(dc, closing, 2);
    }
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(pen);
    DeleteObject(brush);
}

// ---------------------------------------------------------------------------
// Button
// ---------------------------------------------------------------------------
Button::Button() : hover_(false), pressed_(false) {}

void Button::UpdateHover() {
    if (fill_.Active()) return;
    fill_.AnimateTo(hover_ ? 255 : 0, 83);
    if (hwnd_) SetTimer(hwnd_, 1, 16, nullptr);
}

void Button::SetText(const std::wstring& text) {
    Text = text;
    Invalidate();
}

void Button::OnPaint(Painter& p) {
    RECT r = ClientRect();
    COLORREF base = Accent ? g_colorAccent : g_colorControl;
    COLORREF hot = Accent ? g_colorAccent : g_colorHover;
    COLORREF fill = Blend(base, hot, fill_.Value());
    if (pressed_) fill = Accent ? g_colorAccentDark : g_colorSubtle;
    COLORREF border = Accent ? g_colorAccent : g_colorBorder;
    p.Rounded(r, 4, fill, border);
    p.Text(r, Text.c_str(), g_fontUI,
           Accent ? g_colorOnAccent : g_colorText,
           DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void Button::OnLButtonDown(int x, int y) {
    if (PointInRect(x, y, ClientRect())) {
        pressed_ = true;
        ::SetCapture(hwnd_);
        Invalidate();
    }
}

void Button::OnLButtonUp(int x, int y) {
    (void)x; (void)y;
    bool clicked = pressed_;
    pressed_ = false;
    if (GetCapture() == hwnd_) ReleaseCapture();
    Invalidate();
    if (clicked && OnClick) OnClick();
}

void Button::OnMouseMove(int x, int y) {
    bool inside = PointInRect(x, y, ClientRect());
    if (inside != hover_) {
        hover_ = inside;
        UpdateHover();
        Invalidate();
    }
}

void Button::OnMouseLeave() {
    hover_ = false;
    pressed_ = false;
    UpdateHover();
    Invalidate();
}

void Button::OnTimer(UINT_PTR id) {
    if (id != 1 || !fill_.Tick()) return;
    if (fill_.Active()) Invalidate();
    else KillTimer(hwnd_, 1);
}

// ---------------------------------------------------------------------------
// CategoryList - NavigationView
// ---------------------------------------------------------------------------
CategoryList::CategoryList() : hover_(-1), scroll_(0) {}

void CategoryList::SetItems(const std::vector<Item>& items) {
    Items = items;
    if (Selected >= static_cast<int>(Items.size())) Selected = -1;
    scroll_ = 0;
    if (Selected >= 0)
        indicator_.Set(Selected * ItemHeight + 6);
    Invalidate();
}

void CategoryList::Select(int index) {
    if (index < -1 || index >= static_cast<int>(Items.size())) return;
    if (Selected == index) return;
    Selected = index;
    if (index >= 0) {
        // 600ms slide between rows.
        indicator_.AnimateTo(index * ItemHeight + 6, 600);
        if (hwnd_) SetTimer(hwnd_, 1, 16, nullptr);
    }
    Invalidate();
    if (OnSelectionChanged) OnSelectionChanged(Selected);
}

int CategoryList::MaxScroll() const {
    RECT r = ClientRect();
    int visible = (r.bottom - r.top) / ItemHeight;
    return std::max(0, static_cast<int>(Items.size()) - visible + 1) * ItemHeight;
}

void CategoryList::OnPaint(Painter& p) {
    RECT r = ClientRect();
    p.Fill(r, g_colorPanel);

    int y = -scroll_;
    for (size_t i = 0; i < Items.size() && y < r.bottom; ++i) {
        if (y + ItemHeight > 0) {
            RECT cell = { 4, y, r.right - 8, y + ItemHeight - 2 };
            bool selected = static_cast<int>(i) == Selected;
            bool hovered = static_cast<int>(i) == hover_;
            if (selected) p.Rounded(cell, 4, g_colorControl, NO_BORDER);
            else if (hovered) p.Rounded(cell, 4, g_colorSubtle, NO_BORDER);

            // NavigationView selection indicator: 3px accent bar that
            // slides between rows over 600ms.
            if (selected) {
                int barY = indicator_.Value() - scroll_;
                if (barY < r.bottom && barY + ItemHeight - 14 > 0) {
                    RECT bar = { 4, barY, 7, barY + ItemHeight - 14 };
                    p.Rounded(bar, 2, g_colorAccent, NO_BORDER);
                }
            }

            if (Compact) {
                // Narrow rail: centre a single glyph, no text or secondary line.
                int cx = (cell.left + cell.right) / 2 - 8;
                DrawFolderIcon(p, cx, y + 11);
                y += ItemHeight;
                continue;
            }

            DrawFolderIcon(p, cell.left + 12, y + 11);

            RECT nameRect = { cell.left + 38, y + 3, cell.right - 40, y + 22 };
            p.Text(nameRect, Items[i].name.c_str(), g_fontUI,
                   g_colorText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

            std::wstring sub = std::to_wstring(Items[i].count) + L" 项";
            if (!Items[i].desc.empty()) sub = Items[i].desc + L"  ·  " + sub;
            RECT subRect = { cell.left + 38, y + 22, cell.right - 8, y + 38 };
            p.Text(subRect, sub.c_str(), g_fontSmall, g_colorMuted,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }
        y += ItemHeight;
    }
}

void CategoryList::OnLButtonDown(int x, int y) {
    (void)x;
    int index = (y + scroll_) / ItemHeight;
    if (index >= 0 && index < static_cast<int>(Items.size())) Select(index);
}

void CategoryList::OnMouseMove(int x, int y) {
    (void)x;
    int index = (y + scroll_) / ItemHeight;
    if (index >= static_cast<int>(Items.size())) index = -1;
    if (index != hover_) {
        hover_ = index;
        Invalidate();
    }
}

void CategoryList::OnMouseLeave() {
    hover_ = -1;
    Invalidate();
}

bool CategoryList::OnMouseWheel(int delta, int, int) {
    scroll_ -= static_cast<int>(delta / 120) * 40;
    scroll_ = std::max(0, std::min(scroll_, MaxScroll()));
    Invalidate();
    return true;
}

void CategoryList::OnSize(int, int) {
    scroll_ = std::max(0, std::min(scroll_, MaxScroll()));
}

void CategoryList::OnTimer(UINT_PTR id) {
    if (id != 1 || !indicator_.Tick()) return;
    if (indicator_.Active()) Invalidate();
    else KillTimer(hwnd_, 1);
}

// ---------------------------------------------------------------------------
// ToolGrid - tool cards
// ---------------------------------------------------------------------------
ToolGrid::ToolGrid()
    : hover_(-1), scroll_(0), cellW_(312), cellH_(108),
      dragging_(false), dragStartY_(0), dragStartScroll_(0) {}

void ToolGrid::SetItems(const std::vector<Item>& items) {
    Items = items;
    if (Selected >= static_cast<int>(Items.size())) Selected = -1;
    scroll_ = 0;
    // NavigationThemeTransition: 24px slide over 400ms, fade over 200ms.
    entrance_.Set(0);
    entrance_.AnimateTo(255, 400);
    if (hwnd_) SetTimer(hwnd_, 1, 16, nullptr);
    Invalidate();
}

void ToolGrid::ResetScroll() {
    scroll_ = 0;
    Invalidate();
}

int ToolGrid::Cols() const {
    RECT r = ClientRect();
    int usable = r.right - r.left - 72;  // 36px page padding on each side
    return std::max(1, usable / cellW_);
}

int ToolGrid::MaxScroll() const {
    RECT r = ClientRect();
    int rows = static_cast<int>((Items.size() + Cols() - 1) / Cols());
    int content = 36 + rows * cellH_ + 36;
    return std::max(0, content - static_cast<int>(r.bottom - r.top));
}

int ToolGrid::HitTest(int x, int y) const {
    int localX = x - 36;
    int localY = y - 36 + scroll_;
    if (localX < 0 || localY < 0) return -1;
    int col = localX / cellW_;
    int row = localY / cellH_;
    if (col < 0 || col >= Cols()) return -1;
    int insideX = localX % cellW_;
    int insideY = localY % cellH_;
    if (insideX >= 300 || insideY >= 96) return -1;
    int index = row * Cols() + col;
    return index < static_cast<int>(Items.size()) ? index : -1;
}

bool ToolGrid::StarHit(int x, int y, int* indexOut) const {
    int index = HitTest(x, y);
    if (index < 0) return false;
    int localX = x - 36;
    int localY = y - 36 + scroll_;
    int insideX = localX % cellW_;
    int insideY = localY % cellH_;
    // Star occupies the top-right 28x28 of the 300x96 card.
    bool hit = insideX >= 300 - 34 && insideX < 300 - 6 &&
               insideY >= 6 && insideY < 34;
    if (hit && indexOut) *indexOut = index;
    return hit;
}

void ToolGrid::DrawScrollbar(Painter& p, int width, int height) const {
    int maxScroll = MaxScroll();
    if (maxScroll <= 0) return;
    RECT track = { width - 6, 4, width - 2, height - 4 };
    p.Fill(track, g_colorSubtle);
    int thumbH = std::max(28, (height - 8) * (height - 8) / (maxScroll + height - 8));
    int range = (height - 8) - thumbH;
    int thumbY = 4 + static_cast<int>(static_cast<double>(scroll_) / maxScroll * range);
    RECT thumb = { width - 5, thumbY, width - 3, thumbY + thumbH };
    p.Rounded(thumb, 2, g_colorMuted, NO_BORDER);
}

void ToolGrid::OnPaint(Painter& p) {
    RECT r = ClientRect();
    int cols = Cols();

    int entranceOffset = (255 - entrance_.Value()) * 24 / 255;

    for (int i = 0; i < static_cast<int>(Items.size()); ++i) {
        int col = i % cols;
        int row = i / cols;
        int x = 36 + col * cellW_ + entranceOffset;
        int y = 36 + row * cellH_ - scroll_;
        if (y > r.bottom || y + 96 < 0) continue;
        RECT card = { x, y, x + 300, y + 96 };

        bool selected = i == Selected;
        bool hovered = i == hover_;
        COLORREF fill = selected ? g_colorControl
                       : hovered ? Blend(g_colorCard, RGB(58, 58, 58),
                                         hoverFill_.Value())
                                 : g_colorCard;
        COLORREF stroke = selected ? g_colorAccent : g_colorCardStroke;
        p.Rounded(card, 8, fill, stroke);

        std::wstring iconPath = Items[i].icon.empty() ? Items[i].path : Items[i].icon;
        HICON icon = IconCache::Get(iconPath, Items[i].iconIndex);
        p.Icon(icon, card.left + 8, card.top + 12, 32);

        // Name, leaving room for the type badge and the favourite star.
        RECT nameRect = { card.left + 52, card.top + 12, card.right - 40, card.top + 34 };
        p.Text(nameRect, Items[i].name.c_str(), g_fontIcon, g_colorText,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        // File-type badge (EXE / CMD / LNK ...), tucked under the name.
        if (!Items[i].badge.empty()) {
            int badgeW = 8 + 6 * static_cast<int>(Items[i].badge.size());
            RECT badge = { card.left + 52, card.top + 36,
                           card.left + 52 + badgeW, card.top + 54 };
            p.Rounded(badge, 3, g_colorSubtle, g_colorBorder);
            RECT badgeText = badge;
            p.Text(badgeText, Items[i].badge.c_str(), g_fontSmall, g_colorMuted,
                   DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        // Description, two lines max.
        if (!Items[i].desc.empty()) {
            RECT descRect = { card.left + 12, card.top + 58, card.right - 12, card.top + 76 };
            p.Text(descRect, Items[i].desc.c_str(), g_fontSmall, g_colorMuted,
                   DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);
        }

        // Source-category tag (global search) or the file name.
        std::wstring foot = Items[i].category.empty()
                          ? wbui::FileName(Items[i].path)
                          : Items[i].category;
        RECT footRect = { card.left + 12, card.top + 76, card.right - 64, card.top + 92 };
        p.Text(footRect, foot.c_str(), g_fontSmall, RGB(128, 128, 128),
               DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        // "Open" affordance on the lower right; fills brighter on hover.
        RECT openRect = { card.right - 58, card.top + 70, card.right - 10, card.top + 90 };
        COLORREF openFill = hovered ? Blend(g_colorControl, g_colorAccent, 70)
                                    : g_colorControl;
        p.Rounded(openRect, 4, openFill, g_colorBorder);
        p.Text(openRect, L"打开", g_fontSmall,
               hovered ? g_colorText : g_colorMuted,
               DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        // Favourite star, top-right. Drawn with lines so it never depends
        // on a glyph being present in the embedded font subset.
        DrawStar(p, card.right - 21, card.top + 19, 8,
                 Items[i].favorite ? RGB(255, 200, 64) : g_colorMuted,
                 Items[i].favorite);
    }
    DrawScrollbar(p, r.right, r.bottom);
}

void ToolGrid::OnLButtonDown(int x, int y) {
    RECT r = ClientRect();
    int maxScroll = MaxScroll();
    if (maxScroll > 0 && x >= r.right - 10) {
        int trackH = r.bottom - 8;
        int thumbH = std::max(28, trackH * trackH / (maxScroll + trackH));
        int range = trackH - thumbH;
        int thumbY = 4 + static_cast<int>(static_cast<double>(scroll_) / maxScroll * range);
        if (y >= thumbY && y <= thumbY + thumbH) {
            dragging_ = true;
            dragStartY_ = y;
            dragStartScroll_ = scroll_;
            ::SetCapture(hwnd_);
        } else {
            scroll_ += (y < thumbY) ? -trackH / 2 : trackH / 2;
            scroll_ = std::max(0, std::min(scroll_, maxScroll));
        }
        Invalidate();
        return;
    }
    int starIndex = -1;
    if (StarHit(x, y, &starIndex)) {
        if (OnToggleFavorite) OnToggleFavorite(starIndex);
        return;
    }
    int hit = HitTest(x, y);
    if (hit >= 0) {
        Selected = hit;
        Invalidate();
    }
}

void ToolGrid::OnLButtonUp(int, int) {
    if (dragging_) {
        dragging_ = false;
        if (GetCapture() == hwnd_) ReleaseCapture();
    }
}

void ToolGrid::OnLButtonDblClk(int x, int y) {
    int hit = HitTest(x, y);
    if (hit >= 0 && OnActivate) OnActivate(hit);
}

void ToolGrid::OnRButtonDown(int x, int y) {
    int hit = HitTest(x, y);
    if (hit >= 0) {
        Selected = hit;
        Invalidate();
        if (OnContext) OnContext(hit, x, y);
    }
}

void ToolGrid::OnMouseMove(int x, int y) {
    if (dragging_) {
        RECT r = ClientRect();
        int maxScroll = MaxScroll();
        int trackH = r.bottom - 8;
        int thumbH = std::max(28, trackH * trackH / (maxScroll + trackH));
        int range = std::max(1, trackH - thumbH);
        scroll_ = dragStartScroll_ + (y - dragStartY_) * maxScroll / range;
        scroll_ = std::max(0, std::min(scroll_, maxScroll));
        Invalidate();
        return;
    }
    int hit = HitTest(x, y);
    if (hit != hover_) {
        hover_ = hit;
        hoverFill_.AnimateTo(hit >= 0 ? 255 : 0, 83);
        if (hwnd_) SetTimer(hwnd_, 2, 16, nullptr);
        Invalidate();
        if (OnHoverChanged) {
            POINT pt = { x, y };
            ClientToScreen(hwnd_, &pt);
            OnHoverChanged(hit, pt.x, pt.y);
        }
    }
}

void ToolGrid::OnMouseLeave() {
    hover_ = -1;
    Invalidate();
    if (OnHoverChanged) OnHoverChanged(-1, 0, 0);
}

bool ToolGrid::OnMouseWheel(int delta, int, int) {
    scroll_ -= static_cast<int>(delta / 120) * 108;
    scroll_ = std::max(0, std::min(scroll_, MaxScroll()));
    Invalidate();
    return true;
}

void ToolGrid::OnKeyDown(UINT vk) {
    int cols = Cols();
    int next = Selected;
    if (vk == VK_DOWN) next += cols;
    else if (vk == VK_UP) next -= cols;
    else if (vk == VK_RIGHT) next += 1;
    else if (vk == VK_LEFT) next -= 1;
    else if (vk == VK_RETURN && Selected >= 0) {
        if (OnActivate) OnActivate(Selected);
        return;
    } else return;

    if (next >= 0 && next < static_cast<int>(Items.size())) {
        Selected = next;
        int top = (next / cols) * cellH_;
        int bottom = top + cellH_;
        int view = ClientRect().bottom;
        if (top < scroll_) scroll_ = top;
        else if (bottom > scroll_ + view) scroll_ = bottom - view;
        Invalidate();
    }
}

void ToolGrid::OnSize(int, int) {
    scroll_ = std::max(0, std::min(scroll_, MaxScroll()));
    Invalidate();
}

void ToolGrid::OnTimer(UINT_PTR id) {
    if (id == 1) {
        if (!entrance_.Tick()) return;
        if (entrance_.Active()) Invalidate();
        else KillTimer(hwnd_, 1);
    } else if (id == 2) {
        if (!hoverFill_.Tick()) return;
        if (hoverFill_.Active()) Invalidate();
        else KillTimer(hwnd_, 2);
    }
}

} // namespace wbui
