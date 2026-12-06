#include "wbui/iconcache.h"
#include <shellapi.h>

namespace wbui {

std::map<std::wstring, HICON>& IconCache::Map() {
    static std::map<std::wstring, HICON> cache;
    return cache;
}

HICON IconCache::Get(const std::wstring& path, int index) {
    if (path.empty()) return LoadIconW(nullptr, IDI_APPLICATION);
    std::wstring key = LowerCopy(path) + L"#" + std::to_wstring(index);
    std::map<std::wstring, HICON>& cache = Map();
    std::map<std::wstring, HICON>::iterator it = cache.find(key);
    if (it != cache.end()) return it->second;

    HICON large = nullptr;
    HICON small = nullptr;
    UINT extracted = ExtractIconExW(path.c_str(), index, &large, &small, 1);
    HICON result = large ? large : small;
    if (!result || extracted == 0) {
        result = LoadIconW(nullptr, IDI_APPLICATION);
    }
    if (large && large != result) DestroyIcon(large);
    if (small && small != result) DestroyIcon(small);
    cache[key] = result;
    return result;
}

void IconCache::Clear() {
    std::map<std::wstring, HICON>& cache = Map();
    for (std::map<std::wstring, HICON>::iterator it = cache.begin();
         it != cache.end(); ++it) {
        if (it->second) DestroyIcon(it->second);
    }
    cache.clear();
}

} // namespace wbui
