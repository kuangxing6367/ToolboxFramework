// Application data model: INI parsing, tool scanning, settings, launching.
#ifndef TOOLBOX_MODEL_H
#define TOOLBOX_MODEL_H

#include "wbui/core.h"
#include <map>
#include <vector>

struct ToolItem {
    std::wstring name;
    std::wstring desc;
    std::wstring path;
    std::wstring args;
    std::wstring workdir;
    std::wstring icon;
    int iconIndex = 0;
    std::wstring category;   // owning category, shown on global-search cards
    std::wstring publisher;  // optional, shown in the hover/info tip
};

struct CategoryItem {
    std::wstring name;
    std::wstring desc;
    std::vector<ToolItem> tools;
};

// Minimal INI reader. Handles UTF-8 (with/without BOM), UTF-16LE BOM, and ANSI.
class IniFile {
public:
    bool Load(const std::wstring& path);
    std::wstring Get(const std::wstring& section, const std::wstring& key,
                     const std::wstring& fallback = std::wstring()) const;
    bool HasSection(const std::wstring& section) const;
    std::vector<std::wstring> Keys(const std::wstring& section) const;
    void Set(const std::wstring& section, const std::wstring& key,
             const std::wstring& value);

private:
    std::map<std::wstring, std::map<std::wstring, std::wstring> > data_;
};

// Scan a root directory: each subdirectory becomes a category.
bool ScanTools(const std::wstring& root, std::vector<CategoryItem>& out);

std::wstring AppDir();
std::wstring ReadSetting(const std::wstring& key, const std::wstring& fallback);
void         WriteSetting(const std::wstring& key, const std::wstring& value);

// Favorites are stored as pipe-separated paths in config.ini.
std::vector<std::wstring> ReadFavorites();
bool IsFavorite(const std::vector<std::wstring>& list, const std::wstring& path);
void SaveFavorites(const std::vector<std::wstring>& list);

// Uppercase file-type badge for a tool path (EXE / CMD / BAT / ...).
std::wstring ToolTypeBadge(const std::wstring& path);

bool LaunchTool(const ToolItem& item);
bool OpenFolder(const std::wstring& path);

#endif // TOOLBOX_MODEL_H
