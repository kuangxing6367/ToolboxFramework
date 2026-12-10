#include "model.h"
#include <shellapi.h>
#include <algorithm>
#include <cstdlib>
#include <cwctype>

// ---------------------------------------------------------------------------
// IniFile
// ---------------------------------------------------------------------------
static std::wstring Trim(const std::wstring& s) {
    size_t b = s.find_first_not_of(L" \t\r\n");
    if (b == std::wstring::npos) return std::wstring();
    size_t e = s.find_last_not_of(L" \t\r\n");
    return s.substr(b, e - b + 1);
}

static std::vector<std::wstring> Split(const std::wstring& s, wchar_t sep) {
    std::vector<std::wstring> parts;
    size_t start = 0;
    while (true) {
        size_t pos = s.find(sep, start);
        if (pos == std::wstring::npos) {
            parts.push_back(s.substr(start));
            break;
        }
        parts.push_back(s.substr(start, pos - start));
        start = pos + 1;
    }
    return parts;
}

static std::wstring DecodeIniBytes(const std::vector<char>& bytes) {
    if (bytes.empty()) return std::wstring();

    // UTF-16LE with BOM
    if (bytes.size() >= 2 &&
        static_cast<unsigned char>(bytes[0]) == 0xFF &&
        static_cast<unsigned char>(bytes[1]) == 0xFE) {
        std::wstring out;
        out.reserve((bytes.size() - 2) / 2);
        for (size_t i = 2; i + 1 < bytes.size(); i += 2) {
            unsigned short code = static_cast<unsigned char>(bytes[i]) |
                                  (static_cast<unsigned short>(
                                       static_cast<unsigned char>(bytes[i + 1])) << 8);
            out.push_back(static_cast<wchar_t>(code));
        }
        return out;
    }

    size_t offset = 0;
    if (bytes.size() >= 3 &&
        static_cast<unsigned char>(bytes[0]) == 0xEF &&
        static_cast<unsigned char>(bytes[1]) == 0xBB &&
        static_cast<unsigned char>(bytes[2]) == 0xBF) {
        offset = 3;
    }
    std::string raw(bytes.begin() + static_cast<std::ptrdiff_t>(offset), bytes.end());
    return wbui::Utf8ToWide(raw);
}

bool IniFile::Load(const std::wstring& path) {
    std::vector<char> bytes;
    if (!wbui::ReadFileBytes(path, bytes)) return false;
    std::wstring text = DecodeIniBytes(bytes);

    std::wstring section;
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t end = text.find(L'\n', pos);
        if (end == std::wstring::npos) end = text.size();
        std::wstring line = Trim(text.substr(pos, end - pos));
        pos = end + 1;

        if (line.empty() || line[0] == L';' || line[0] == L'#') continue;
        if (line[0] == L'[' && line.back() == L']') {
            section = Trim(line.substr(1, line.size() - 2));
            continue;
        }
        size_t eq = line.find(L'=');
        if (eq == std::wstring::npos || section.empty()) continue;
        std::wstring key = Trim(line.substr(0, eq));
        std::wstring value = Trim(line.substr(eq + 1));
        if (!key.empty()) data_[section][key] = value;
        if (end == text.size()) break;
    }
    return true;
}

std::wstring IniFile::Get(const std::wstring& section, const std::wstring& key,
                          const std::wstring& fallback) const {
    std::map<std::wstring, std::map<std::wstring, std::wstring> >::const_iterator s =
        data_.find(section);
    if (s == data_.end()) return fallback;
    std::map<std::wstring, std::wstring>::const_iterator k = s->second.find(key);
    return k == s->second.end() ? fallback : k->second;
}

bool IniFile::HasSection(const std::wstring& section) const {
    return data_.find(section) != data_.end();
}

std::vector<std::wstring> IniFile::Keys(const std::wstring& section) const {
    std::vector<std::wstring> result;
    std::map<std::wstring, std::map<std::wstring, std::wstring> >::const_iterator s =
        data_.find(section);
    if (s == data_.end()) return result;
    for (std::map<std::wstring, std::wstring>::const_iterator it = s->second.begin();
         it != s->second.end(); ++it) {
        result.push_back(it->first);
    }
    return result;
}

void IniFile::Set(const std::wstring& section, const std::wstring& key,
                  const std::wstring& value) {
    data_[section][key] = value;
}

// ---------------------------------------------------------------------------
// Tool scanning
// ---------------------------------------------------------------------------
static bool IsExecutable(const std::wstring& name) {
    static const wchar_t* exts[] = {
        L".exe", L".com", L".bat", L".cmd", L".msi", L".scr", L".lnk",
        L".url", L".jar", L".vbs", L".ps1", L".reg", L".msc", L".pif", L".app"
    };
    size_t dot = name.find_last_of(L'.');
    if (dot == std::wstring::npos) return false;
    std::wstring ext = wbui::LowerCopy(name.substr(dot));
    for (size_t i = 0; i < sizeof(exts) / sizeof(exts[0]); ++i) {
        if (ext == exts[i]) return true;
    }
    return false;
}

static std::wstring Stem(const std::wstring& name) {
    size_t dot = name.find_last_of(L'.');
    return dot == std::wstring::npos ? name : name.substr(0, dot);
}

bool ScanTools(const std::wstring& root, std::vector<CategoryItem>& out) {
    out.clear();
    std::wstring pattern = wbui::JoinPath(root, L"*");
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return false;

    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
        std::wstring dirName = fd.cFileName;
        if (dirName == L"." || dirName == L"..") continue;

        std::wstring dir = wbui::JoinPath(root, dirName);
        CategoryItem category;
        category.name = dirName;

        IniFile descriptor;
        std::map<std::wstring, ToolItem> overrides;
        if (descriptor.Load(wbui::JoinPath(dir, L"list.ini"))) {
            category.name = descriptor.Get(L"category", L"name", dirName);
            category.desc = descriptor.Get(L"category", L"desc", L"");
            bool onlyListed = wbui::LowerCopy(
                descriptor.Get(L"category", L"onlylisted", L"false")) == L"true";

            std::vector<std::wstring> keys = descriptor.Keys(L"files");
            for (size_t i = 0; i < keys.size(); ++i) {
                std::vector<std::wstring> fields = Split(
                    descriptor.Get(L"files", keys[i]), L'|');
                ToolItem item;
                for (size_t j = 0; j < fields.size(); ++j) {
                    if (j == 0) item.name = Trim(fields[j]);
                    else if (j == 1) item.desc = Trim(fields[j]);
                    else if (j == 2) item.args = Trim(fields[j]);
                    else if (j == 3) {
                        std::wstring iconValue = Trim(fields[j]);
                        // Relative icon paths resolve against the tool folder;
                        // absolute paths (drive letter or UNC) are kept as-is.
                        if (!iconValue.empty() &&
                            !(iconValue.size() > 1 && iconValue[1] == L':') &&
                            iconValue.compare(0, 2, L"\\\\") != 0) {
                            iconValue = wbui::JoinPath(dir, iconValue);
                        }
                        item.icon = iconValue;
                    }
                    else if (j == 4) item.iconIndex = std::atoi(
                        wbui::WideToUtf8(Trim(fields[j])).c_str());
                    else if (j == 5) item.publisher = Trim(fields[j]);
                }
                overrides[wbui::LowerCopy(keys[i])] = item;
            }

            std::wstring filePattern = wbui::JoinPath(dir, L"*");
            WIN32_FIND_DATAW fileData;
            HANDLE fh = FindFirstFileW(filePattern.c_str(), &fileData);
            if (fh != INVALID_HANDLE_VALUE) {
                do {
                    if (fileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                    std::wstring fileName = fileData.cFileName;
                    if (!IsExecutable(fileName)) continue;

                    std::wstring key = wbui::LowerCopy(fileName);
                    std::map<std::wstring, ToolItem>::const_iterator ov =
                        overrides.find(key);
                    if (ov == overrides.end() && onlyListed) continue;

                    ToolItem tool;
                    if (ov != overrides.end()) tool = ov->second;
                    if (tool.name.empty()) tool.name = Stem(fileName);
                    tool.path = wbui::JoinPath(dir, fileName);
                    tool.workdir = dir;
                    category.tools.push_back(tool);
                } while (FindNextFileW(fh, &fileData));
                FindClose(fh);
            }
            // Include descriptors that list tools by name even if the file
            // cannot be enumerated (e.g. hidden by policy).
            for (std::map<std::wstring, ToolItem>::const_iterator it = overrides.begin();
                 it != overrides.end(); ++it) {
                bool present = false;
                for (size_t i = 0; i < category.tools.size(); ++i) {
                    if (wbui::LowerCopy(wbui::FileName(category.tools[i].path)) == it->first) {
                        present = true;
                        break;
                    }
                }
                if (!present) {
                    ToolItem tool = it->second;
                    if (tool.name.empty()) tool.name = it->first;
                    tool.path = wbui::JoinPath(dir, it->first);
                    tool.workdir = dir;
                    category.tools.push_back(tool);
                }
            }
        } else {
            std::wstring filePattern = wbui::JoinPath(dir, L"*");
            WIN32_FIND_DATAW fileData;
            HANDLE fh = FindFirstFileW(filePattern.c_str(), &fileData);
            if (fh != INVALID_HANDLE_VALUE) {
                do {
                    if (fileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                    std::wstring fileName = fileData.cFileName;
                    if (!IsExecutable(fileName)) continue;
                    ToolItem tool;
                    tool.name = Stem(fileName);
                    tool.path = wbui::JoinPath(dir, fileName);
                    tool.workdir = dir;
                    category.tools.push_back(tool);
                } while (FindNextFileW(fh, &fileData));
                FindClose(fh);
            }
        }

        std::sort(category.tools.begin(), category.tools.end(),
                  [](const ToolItem& a, const ToolItem& b) {
                      return wbui::LowerCopy(a.name) < wbui::LowerCopy(b.name);
                  });
        for (size_t i = 0; i < category.tools.size(); ++i) {
            category.tools[i].category = category.name;
        }
        out.push_back(category);
    } while (FindNextFileW(h, &fd));
    FindClose(h);

    std::sort(out.begin(), out.end(),
              [](const CategoryItem& a, const CategoryItem& b) {
                  return wbui::LowerCopy(a.name) < wbui::LowerCopy(b.name);
              });
    return true;
}

// ---------------------------------------------------------------------------
// Settings / launching
// ---------------------------------------------------------------------------
static std::wstring ConfigPath() {
    return wbui::JoinPath(AppDir(), L"config.ini");
}

std::wstring AppDir() {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    return wbui::ParentDir(std::wstring(path));
}

std::wstring ReadSetting(const std::wstring& key, const std::wstring& fallback) {
    wchar_t buffer[1024] = {};
    DWORD n = GetPrivateProfileStringW(L"General", key.c_str(), fallback.c_str(),
                                       buffer, 1024, ConfigPath().c_str());
    return std::wstring(buffer, n);
}

void WriteSetting(const std::wstring& key, const std::wstring& value) {
    WritePrivateProfileStringW(L"General", key.c_str(), value.c_str(),
                               ConfigPath().c_str());
}

// ---------------------------------------------------------------------------
// Favorites
// ---------------------------------------------------------------------------
std::vector<std::wstring> ReadFavorites() {
    std::wstring raw = ReadSetting(L"Favorites", L"");
    std::vector<std::wstring> result;
    std::vector<std::wstring> parts = Split(raw, L'|');
    for (size_t i = 0; i < parts.size(); ++i) {
        if (!parts[i].empty()) result.push_back(parts[i]);
    }
    return result;
}

bool IsFavorite(const std::vector<std::wstring>& list, const std::wstring& path) {
    std::wstring key = wbui::LowerCopy(path);
    for (size_t i = 0; i < list.size(); ++i) {
        if (wbui::LowerCopy(list[i]) == key) return true;
    }
    return false;
}

void SaveFavorites(const std::vector<std::wstring>& list) {
    std::wstring raw;
    for (size_t i = 0; i < list.size(); ++i) {
        if (i) raw += L'|';
        raw += list[i];
    }
    WriteSetting(L"Favorites", raw);
}

std::wstring ToolTypeBadge(const std::wstring& path) {
    size_t dot = path.find_last_of(L'.');
    if (dot == std::wstring::npos) return L"FILE";
    std::wstring ext = wbui::LowerCopy(path.substr(dot + 1));
    if (ext == L"exe") return L"EXE";
    if (ext == L"cmd") return L"CMD";
    if (ext == L"bat") return L"BAT";
    if (ext == L"lnk") return L"LNK";
    if (ext == L"ps1") return L"PS1";
    if (ext == L"vbs") return L"VBS";
    if (ext == L"msi") return L"MSI";
    if (ext == L"msc") return L"MSC";
    if (ext == L"reg") return L"REG";
    if (ext == L"url") return L"URL";
    if (ext == L"jar") return L"JAR";
    if (ext == L"com") return L"COM";
    if (ext == L"scr") return L"SCR";
    if (ext == L"app") return L"APP";
    if (ext == L"pif") return L"PIF";
    std::wstring upper = ext;
    for (size_t i = 0; i < upper.size(); ++i) {
        upper[i] = static_cast<wchar_t>(:: towupper(upper[i]));
    }
    return upper.empty() ? L"FILE" : upper;
}

bool LaunchTool(const ToolItem& item) {
    SHELLEXECUTEINFOW info = {};
    info.cbSize       = sizeof(info);
    info.lpVerb       = L"open";
    info.lpFile       = item.path.c_str();
    info.lpParameters = item.args.empty() ? nullptr : item.args.c_str();
    info.lpDirectory  = item.workdir.empty() ? nullptr : item.workdir.c_str();
    info.nShow        = SW_SHOWNORMAL;
    return ShellExecuteExW(&info) != FALSE;
}

bool OpenFolder(const std::wstring& path) {
    return reinterpret_cast<INT_PTR>(ShellExecuteW(
        nullptr, L"explore", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) > 32;
}
