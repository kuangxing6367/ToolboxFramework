// Console smoke test for the scanner / INI layer.
// Build: make test   Run: bin/scanner-test.exe tools
#include "wbui/core.h"
#include "../src/app/model.h"
#include <cstdio>

int main(int argc, char** argv) {
    wbui::Application::Init(GetModuleHandleW(nullptr));
    wbui::InitTheme();

    std::wstring root = argc > 1
        ? wbui::Utf8ToWide(argv[1])
        : wbui::JoinPath(AppDir(), L"tools");
    std::vector<CategoryItem> categories;
    if (!ScanTools(root, categories)) {
        std::wprintf(L"FAILED to scan: %s\n", root.c_str());
        return 1;
    }
    std::printf("root: %s\n", wbui::WideToUtf8(root).c_str());
    for (size_t i = 0; i < categories.size(); ++i) {
        std::printf("[%s] %s (%d)\n",
                    wbui::WideToUtf8(categories[i].name).c_str(),
                    wbui::WideToUtf8(categories[i].desc).c_str(),
                    static_cast<int>(categories[i].tools.size()));
        for (size_t j = 0; j < categories[i].tools.size(); ++j) {
            const ToolItem& t = categories[i].tools[j];
            std::printf("  - %s | %s | %s\n",
                        wbui::WideToUtf8(t.name).c_str(),
                        wbui::WideToUtf8(t.desc).c_str(),
                        wbui::WideToUtf8(t.path).c_str());
        }
    }
    return categories.empty() ? 2 : 0;
}
