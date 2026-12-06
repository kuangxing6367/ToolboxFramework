#include "wbui/core.h"
#include "wbui/iconcache.h"
#include "mainwindow.h"
#include "model.h"
#include <cstdlib>

static int ToInt(const std::wstring& text, int fallback) {
    if (text.empty()) return fallback;
    return static_cast<int>(wcstol(text.c_str(), nullptr, 10));
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    wbui::Application::Init(hInst);
    wbui::InitEmbeddedFonts();
    wbui::InitTheme();

    std::wstring configured = ReadSetting(L"RootDir", L"");
    std::wstring root;
    if (!configured.empty()) {
        root = configured;
        if (!(root.size() > 1 && root[1] == L':') && root[0] != L'\\')
            root = wbui::JoinPath(AppDir(), root);
    } else {
        // Both layouts are supported: tools next to the EXE, or tools next to
        // the bin/ folder (source-tree layout).
        std::wstring app = AppDir();
        std::wstring candidates[3] = {
            wbui::JoinPath(app, L"tools"),
            wbui::JoinPath(wbui::ParentDir(app), L"tools"),
            L"tools"
        };
        for (int i = 0; i < 3; ++i) {
            if (GetFileAttributesW(candidates[i].c_str()) != INVALID_FILE_ATTRIBUTES) {
                root = candidates[i];
                break;
            }
        }
        if (root.empty()) root = candidates[0];
    }

    int width  = ToInt(ReadSetting(L"WinW", L""), 1180);
    int height = ToInt(ReadSetting(L"WinH", L""), 760);
    int x      = ToInt(ReadSetting(L"WinX", L""), -1);
    int y      = ToInt(ReadSetting(L"WinY", L""), -1);
    if (width < 900) width = 1180;
    if (height < 600) height = 760;
    RECT work = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int workW = work.right - work.left;
    int workH = work.bottom - work.top;
    if (workW > 0 && width > workW - 40) width = workW - 40;
    if (workH > 0 && height > workH - 40) height = workH - 40;
    if (workW <= 0) workW = GetSystemMetrics(SM_CXSCREEN);
    if (workH <= 0) workH = GetSystemMetrics(SM_CYSCREEN);
    if (x < 0 || x + width > workW) x = (workW - width) / 2 + work.left;
    if (y < 0 || y + height > workH) y = (workH - height) / 2 + work.top;

    MainWindow window;
    if (!window.Initialize(root) ||
        !window.Create(nullptr, L"工具箱",
                       WS_POPUP | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                       0, x, y, width, height, nullptr)) {
        MessageBoxW(nullptr, L"无法创建主窗口。", L"工具箱", MB_ICONERROR | MB_OK);
        return 1;
    }

    ShowWindow(window.Handle(), nCmdShow);
    UpdateWindow(window.Handle());
    int result = wbui::Application::Run(nCmdShow);
    wbui::IconCache::Clear();
    return result;
}
