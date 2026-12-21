// playthrough_files.h: the game's story saves and the playthroughs' folders,
// for Start Menu (start_menu.cpp: StartMenu.dll) and Start Menu Progress
// (progress\start_menu_progress.cpp: StartMenuProgress.asi), so both read
// the saves and name the folders the same way. Header only.
//
// The game's saves are VODKA's (larp-hle xgamesave.rs), in
// <data>\7952987A\saves\0009000000000001\<configuration>\, "the game's save
// folder": a folder per container, <name>~<16 hex digits>. SARC0000 and up
// are the manual saves, SARC0015 the autosave: the story saves. A container
// is its newest version, the highest v<N> with a manifest; that version's
// "Save Game Header" blob has the save's Unix time at 0x10 and its title in
// UTF-16 from 0x24 ("(Autosave) First Impressions"). VODKA writes a new
// version as v<N>.new and renames it into place, so a v<N> is always whole.
//
// A playthrough's folder in saves\playthroughs is named for it: its number,
// then the mission of its newest story save and its story %, a whole number
// rounded down: "1 - First Impressions 50%"; "2 - New story" while it has no
// saves; "1 - First Impressions" before a % is known. The number comes first
// and stays: the folder is found by it, whatever the rest says (Start Menu
// 1.3.0's folders, "1" and "2", are found the same way). Characters Windows
// doesn't allow in a name are left out of the mission.

#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>

namespace ptf {

inline bool is_folder(const std::wstring& path)
{
    const DWORD a = GetFileAttributesW(path.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) && !(a & FILE_ATTRIBUTE_REPARSE_POINT);
}

inline bool is_file(const std::wstring& path)
{
    const DWORD a = GetFileAttributesW(path.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

// The folders in `folder` (no links), sorted by name; none for no folder.
inline std::vector<std::wstring> folders_in(const std::wstring& folder)
{
    std::vector<std::wstring> out;
    if (folder.empty())
        return out;
    WIN32_FIND_DATAW f{};
    HANDLE h = FindFirstFileExW((folder + L"\\*").c_str(), FindExInfoBasic, &f, FindExSearchLimitToDirectories, nullptr, 0);
    if (h == INVALID_HANDLE_VALUE)
        return out;
    do {
        if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !(f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) &&
            std::wcscmp(f.cFileName, L".") != 0 && std::wcscmp(f.cFileName, L"..") != 0)
            out.push_back(f.cFileName);
    } while (FindNextFileW(h, &f));
    FindClose(h);
    std::sort(out.begin(), out.end());
    return out;
}

// At most `most` bytes of a file (opened shared: VODKA may replace it
// meanwhile); empty if it can't be read.
inline std::string read_file(const std::wstring& file, DWORD most)
{
    std::string out;
    HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return out;
    out.resize(most);
    DWORD got = 0;
    if (!ReadFile(h, out.data(), most, &got, nullptr))
        got = 0;
    out.resize(got);
    CloseHandle(h);
    return out;
}

constexpr wchar_t kTitleFolder[] = L"7952987A";                          // the game's title id
constexpr wchar_t kUserFolder[] = L"0009000000000001";                   // VODKA's only user (xuser.rs XUID)
constexpr wchar_t kConfigFolder[] = L"00000000-0000-0000-0000-00007952987a";   // the game's configuration

// A story save's folder: SARC..., then ~ and 16 hex digits, as VODKA names
// a container's folder (xgamesave versioned_folder). Not VODKA's leftovers
// (.gone, .new).
inline bool story_save_name(const std::wstring& name)
{
    if (name.size() < 4 + 17 || _wcsnicmp(name.c_str(), L"SARC", 4) != 0)
        return false;
    const size_t tilde = name.rfind(L'~');
    if (tilde == std::wstring::npos || name.size() - tilde - 1 != 16)
        return false;
    for (size_t i = tilde + 1; i < name.size(); ++i) {
        const wchar_t c = name[i];
        if (!((c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'f') || (c >= L'A' && c <= L'F')))
            return false;
    }
    return true;
}

inline std::vector<std::wstring> story_saves_in(const std::wstring& folder)
{
    std::vector<std::wstring> out;
    for (const std::wstring& f : folders_in(folder))
        if (story_save_name(f))
            out.push_back(f);
    return out;
}

// The game's save folder: saves\<user>\<configuration>; the game's own
// configuration if it's there, else one with story saves, else the only
// one; empty when the game hasn't made it yet.
inline std::wstring find_game_folder(const std::wstring& saves)
{
    const std::wstring user = saves + L"\\" + kUserFolder;
    const std::vector<std::wstring> configs = folders_in(user);
    for (const std::wstring& c : configs)
        if (_wcsicmp(c.c_str(), kConfigFolder) == 0)
            return user + L"\\" + c;
    for (const std::wstring& c : configs)
        if (!story_saves_in(user + L"\\" + c).empty())
            return user + L"\\" + c;
    return configs.size() == 1 ? user + L"\\" + configs.front() : std::wstring();
}

struct Save {
    std::wstring folder;   // SARC0015~f3ad35e1a05a7da0
    std::wstring title;    // its header's: "(Autosave) First Impressions"
    uint64_t when = 0;     // when it was saved, Unix seconds; 0: not known
    long version = -1;     // its newest version (v<N>); -1: none
};

// A container's newest version: the highest v<N> with a manifest; -1 if none.
inline long newest_version(const std::wstring& container)
{
    long best = -1;
    for (const std::wstring& v : folders_in(container)) {
        if (v.size() < 2 || v.size() > 10 || v[0] != L'v' || v[1] == L'0')
            continue;
        bool digits = true;
        for (size_t i = 1; i < v.size(); ++i)
            digits = digits && v[i] >= L'0' && v[i] <= L'9';
        const long n = digits ? std::wcstol(v.c_str() + 1, nullptr, 10) : -1;
        if (n > best && is_file(container + L"\\" + v + L"\\manifest"))
            best = n;
    }
    return best;
}

// A container's newest version: its title and time from its header (the
// "Save Game Header" blob: the save's Unix time at 0x10, its title in UTF-16
// from 0x24).
inline bool read_save(const std::wstring& container, Save* out)
{
    const long best = newest_version(container);
    out->version = best;
    if (best < 0)
        return false;
    const std::wstring dir = container + L"\\v" + std::to_wstring(best);
    // The manifest: u32-length strings: the name, the display name, then
    // the blobs' names; a blob's file is its place among them (0, 1, 2).
    const std::string manifest = read_file(dir + L"\\manifest", 65536);
    std::vector<std::string> names;
    for (size_t i = 0; i + 4 <= manifest.size();) {
        uint32_t n = 0;
        std::memcpy(&n, manifest.data() + i, 4);
        i += 4;
        if (n > manifest.size() - i)
            break;
        names.push_back(manifest.substr(i, n));
        i += n;
    }
    int header = 1;
    for (size_t b = 2; b < names.size(); ++b)
        if (names[b] == "Save Game Header") {
            header = int(b - 2);
            break;
        }
    const std::string h = read_file(dir + L"\\" + std::to_wstring(header), 4096);
    if (h.size() < 0x18)
        return false;
    uint64_t t = 0;
    std::memcpy(&t, h.data() + 0x10, 8);
    out->when = t < 4102444800ull ? t : 0;   // before 2100, or not a time
    out->title.clear();
    for (size_t i = 0x24; i + 1 < h.size() && out->title.size() < 120; i += 2) {
        const wchar_t c = wchar_t(uint8_t(h[i]) | (uint8_t(h[i + 1]) << 8));
        if (!c)
            break;
        out->title.push_back(c);
    }
    return true;
}

// The story saves in a folder, each with its title and time.
inline std::vector<Save> read_saves(const std::wstring& folder)
{
    std::vector<Save> out;
    for (const std::wstring& f : story_saves_in(folder)) {
        Save s;
        s.folder = f;
        read_save(folder + L"\\" + f, &s);
        out.push_back(s);
    }
    return out;
}

// The newest of them, by when it was saved; null for none.
inline const Save* newest_save(const std::vector<Save>& saves)
{
    const Save* best = nullptr;
    for (const Save& s : saves)
        if (!best || s.when > best->when)
            best = &s;
    return best;
}

// "(Autosave) First Impressions": First Impressions.
inline std::wstring mission_of(const std::wstring& title)
{
    if (!title.empty() && title[0] == L'(') {
        const size_t close = title.find(L") ");
        if (close != std::wstring::npos)
            return title.substr(close + 2);
    }
    return title;
}

// A % as a whole number, rounded down so it says 100 only at 100: 50.49 is
// 50, 99.99 is 99.
inline long whole_percent(double v)
{
    if (!(v > 0))
        return 0;
    if (v >= 100)
        return 100;
    return long(std::floor(v + 1e-6));
}

// Text for a folder's name: what Windows doesn't allow in one (\ / : * ? "
// < > | and control characters) left out, spaces run together, at most 60
// characters, no space or dot at the end.
inline std::wstring folder_text(const std::wstring& text)
{
    std::wstring out;
    for (const wchar_t c : text) {
        if (c < 0x20 || c == 0x7F || std::wcschr(L"\\/:*?\"<>|", c))
            continue;
        if (c == L' ' && (out.empty() || out.back() == L' '))
            continue;
        out.push_back(c);
    }
    if (out.size() > 60) {
        out.resize(60);
        if (out.back() >= 0xD800 && out.back() <= 0xDBFF)   // not half a letter
            out.pop_back();
    }
    while (!out.empty() && (out.back() == L' ' || out.back() == L'.'))
        out.pop_back();
    return out;
}

// A playthrough's folder name: "1 - First Impressions 50%" (its number, the
// mission of its newest story save, its story %); "2 - New story" without
// saves; "1 - First Impressions" while its % isn't known (story < 0).
inline std::wstring folder_name(int id, const Save* newest, double story)
{
    std::wstring rest;
    if (!newest) {
        rest = L"New story";
    } else {
        rest = folder_text(mission_of(newest->title));
        if (story >= 0) {
            if (!rest.empty())
                rest += L' ';
            rest += std::to_wstring(whole_percent(story)) + L"%";
        }
    }
    return rest.empty() ? std::to_wstring(id) : std::to_wstring(id) + L" - " + rest;
}

// The playthrough a folder is named for: the number it starts with, alone
// or before " - " ("12 - Prologue 0%" and "12": 12); 0 if it isn't one.
inline int folder_number(const std::wstring& name)
{
    size_t i = 0;
    long n = 0;
    while (i < name.size() && i < 9 && name[i] >= L'0' && name[i] <= L'9')
        n = n * 10 + (name[i++] - L'0');
    if (i == 0 || name[0] == L'0')
        return 0;
    if (i == name.size())
        return int(n);
    return name.compare(i, 3, L" - ") == 0 ? int(n) : 0;
}

// Of `names` (folders in saves\playthroughs), those of playthrough `id`.
inline std::vector<std::wstring> folders_for(const std::vector<std::wstring>& names, int id)
{
    std::vector<std::wstring> out;
    for (const std::wstring& n : names)
        if (folder_number(n) == id)
            out.push_back(n);
    return out;
}

// One at a time in the game's process: Start Menu and Start Menu Progress
// both move and rename the playthroughs' folders. Held while it lives, if
// it could be had within `wait_ms`.
class FolderTurn {
public:
    explicit FolderTurn(DWORD wait_ms)
    {
        wchar_t name[64];
        swprintf_s(name, L"Local\\StartMenuPlaythroughs-%lu", GetCurrentProcessId());
        h_ = CreateMutexW(nullptr, FALSE, name);
        if (h_) {
            const DWORD r = WaitForSingleObject(h_, wait_ms);
            held_ = r == WAIT_OBJECT_0 || r == WAIT_ABANDONED;
        }
    }
    ~FolderTurn()
    {
        if (held_)
            ReleaseMutex(h_);
        if (h_)
            CloseHandle(h_);
    }
    FolderTurn(const FolderTurn&) = delete;
    FolderTurn& operator=(const FolderTurn&) = delete;
    bool held() const { return held_; }

private:
    HANDLE h_ = nullptr;
    bool held_ = false;
};

}   // namespace ptf
