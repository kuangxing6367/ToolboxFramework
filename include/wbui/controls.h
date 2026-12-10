// Custom-drawn reusable controls built on wbui::Window.
// All visuals are painted directly with GDI, with no system theme dependency.
#ifndef WBUI_CONTROLS_H
#define WBUI_CONTROLS_H

#include "wbui/core.h"

namespace wbui {

// ---------------------------------------------------------------------------
// Button - 4px corner radius, animated control fill states
// ---------------------------------------------------------------------------
class Button : public Window {
public:
    Button();
    std::wstring Text;
    bool Accent = false;
    std::function<void()> OnClick;

    void SetText(const std::wstring& text);

protected:
    void OnPaint(Painter& painter) override;
    void OnLButtonDown(int x, int y) override;
    void OnLButtonUp(int x, int y) override;
    void OnMouseMove(int x, int y) override;
    void OnMouseLeave() override;
    void OnTimer(UINT_PTR id) override;

private:
    void UpdateHover();
    bool hover_;
    bool pressed_;
    Transition fill_;   // 83ms button fill
};

// ---------------------------------------------------------------------------
// CategoryList - NavigationView-style single-selection pane
// ---------------------------------------------------------------------------
class CategoryList : public Window {
public:
    CategoryList();
    struct Item {
        std::wstring name;
        std::wstring desc;
        int count = 0;
    };

    std::vector<Item> Items;
    int Selected = -1;
    int ItemHeight = 40;   // navigation item height
    bool Compact = false;  // narrow rail: icon only, no labels
    std::function<void(int)> OnSelectionChanged;

    void SetItems(const std::vector<Item>& items);
    void Select(int index);

protected:
    void OnPaint(Painter& painter) override;
    void OnLButtonDown(int x, int y) override;
    void OnMouseMove(int x, int y) override;
    void OnMouseLeave() override;
    bool OnMouseWheel(int delta, int x, int y) override;
    void OnSize(int width, int height) override;
    void OnTimer(UINT_PTR id) override;

private:
    int MaxScroll() const;
    int hover_;
    int scroll_;
    Transition indicator_;   // 600ms NavigationView selection indicator
};

// ---------------------------------------------------------------------------
// ToolGrid - grid of 300x96 tool cards
// ---------------------------------------------------------------------------
class ToolGrid : public Window {
public:
    ToolGrid();
    struct Item {
        std::wstring name;
        std::wstring desc;
        std::wstring path;
        std::wstring args;
        std::wstring workdir;
        std::wstring icon;
        int iconIndex = 0;
        std::wstring category;   // shown as a tag on global-search cards
        std::wstring badge;      // file-type badge, e.g. EXE
        std::wstring publisher;  // shown in the info tip
        bool favorite = false;
    };

    std::vector<Item> Items;
    int Selected = -1;
    std::function<void(int)> OnActivate;
    std::function<void(int, int, int)> OnContext;
    std::function<void(int)> OnToggleFavorite;
    std::function<void(int, int, int)> OnHoverChanged;  // index, screen x, screen y

    void SetItems(const std::vector<Item>& items);
    void ResetScroll();

protected:
    void OnPaint(Painter& painter) override;
    void OnLButtonDown(int x, int y) override;
    void OnLButtonUp(int x, int y) override;
    void OnLButtonDblClk(int x, int y) override;
    void OnRButtonDown(int x, int y) override;
    void OnMouseMove(int x, int y) override;
    void OnMouseLeave() override;
    bool OnMouseWheel(int delta, int x, int y) override;
    void OnKeyDown(UINT vk) override;
    void OnSize(int width, int height) override;
    void OnTimer(UINT_PTR id) override;

private:
    int  Cols() const;
    int  MaxScroll() const;
    int  HitTest(int x, int y) const;
    bool StarHit(int x, int y, int* indexOut) const;
    void DrawScrollbar(Painter& p, int width, int height) const;

    int  hover_;
    int  scroll_;
    int  cellW_;
    int  cellH_;
    bool dragging_;
    int  dragStartY_;
    int  dragStartScroll_;
    Transition entrance_;   // 400ms page entrance, 24px slide
    Transition hoverFill_;  // 83ms card hover fill
};

} // namespace wbui

#endif // WBUI_CONTROLS_H
