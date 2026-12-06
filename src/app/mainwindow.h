#ifndef TOOLBOX_MAINWINDOW_H
#define TOOLBOX_MAINWINDOW_H

#include "wbui/core.h"
#include "wbui/controls.h"
#include "model.h"

class MainWindow : public wbui::Window {
public:
    MainWindow();
    bool Initialize(const std::wstring& rootDir);

protected:
    bool OnCreate() override;
    void OnDestroy() override;
    void OnPaint(wbui::Painter& painter) override;
    void OnSize(int width, int height) override;
    void OnCommand(WORD id, WORD code, HWND control) override;
    void OnKeyDown(UINT vk) override;
    void OnLButtonDown(int x, int y) override;
    void OnMouseMove(int x, int y) override;
    void OnMouseLeave() override;
    void OnTimer(UINT_PTR id) override;
    LRESULT OnMessage(UINT msg, WPARAM wp, LPARAM lp, bool& handled) override;

private:
    void Layout();
    void Rescan();
    void ApplyFilter();
    void ShowToolInfo(int index);
    int  CurrentToolIndex() const;

    wbui::Button       btnRefresh_;
    wbui::CategoryList catList_;
    wbui::ToolGrid     grid_;
    HWND               search_;
    HBRUSH             editBrush_;
    int                hoverButton_;   // 0 none, 1 minimize, 2 close
    std::vector<CategoryItem> categories_;
    std::wstring       rootDir_;
    std::wstring       searchText_;
    int                categoryIndex_;
    int                statusToolCount_;
    wbui::Transition   captionFill_;
    std::vector<int>   filteredIndices_;
};

#endif // TOOLBOX_MAINWINDOW_H
