/* Placeholder launcher used by the example bundle.
 * Built from scratch with Win32 SDK only; XP compatible (PE32, _WIN32_WINNT=0x0501).
 * Displays the entry's source and licensing note. It is NOT a third-party tool.
 */
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#ifndef TOOL_NAME
#define TOOL_NAME "Example"
#endif
#ifndef TOOL_PUBLISHER
#define TOOL_PUBLISHER "(unspecified)"
#endif
#ifndef TOOL_CATEGORY
#define TOOL_CATEGORY "Tools"
#endif

static void ToWide(const char* src, wchar_t* dst, int cap) {
    int n = MultiByteToWideChar(CP_UTF8, 0, src, -1, dst, cap);
    if (n <= 0) n = 0;
    dst[n > 0 ? n - 1 : 0] = L'\0';
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmd, int show) {
    (void)hPrev; (void)cmd; (void)show;
    wchar_t name[128], pub[128], cat[128];
    ToWide(TOOL_NAME, name, 128);
    ToWide(TOOL_PUBLISHER, pub, 128);
    ToWide(TOOL_CATEGORY, cat, 128);

    wchar_t text[1024];
    wsprintfW(text,
        L"%s\n\n"
        L"分类：%s\n"
        L"发布者：%s\n\n"
        L"这是框架示例中的占位程序，不是原工具。\n"
        L"示例包不包含任何第三方程序或图标。\n"
        L"工具信息来源于图吧工具箱 WinUI3 版；\n"
        L"请从官方渠道获取该工具并遵守其许可协议。",
        name, cat, pub);

    MessageBoxW(NULL, text, L"示例条目", MB_ICONINFORMATION | MB_OK);
    return 0;
}
