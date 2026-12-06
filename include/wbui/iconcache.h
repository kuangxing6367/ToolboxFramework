// Process-wide icon cache. Icons stay alive until application exit.
#ifndef WBUI_ICONCACHE_H
#define WBUI_ICONCACHE_H

#include "wbui/core.h"
#include <map>

namespace wbui {

class IconCache {
public:
    static HICON Get(const std::wstring& path, int index = 0);
    static void  Clear();

private:
    static std::map<std::wstring, HICON>& Map();
};

} // namespace wbui

#endif // WBUI_ICONCACHE_H
