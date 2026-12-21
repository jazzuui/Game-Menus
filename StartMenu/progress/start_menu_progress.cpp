// Start Menu Progress 1.1.0 (StartMenuProgress.asi): a VISE plugin for Start
// Menu's playthroughs (StartMenu.dll 1.3.0 and later; named folders with
// 1.4.0 and later).
//
// While the game plays, its scripts hand the engine the completion % of each
// part of the game (STATS::_STATS_UPDATE_COMPLETION_PERCENTAGE: a category's
// hash and its %, about 14 s after a save loads and every 30 s or so after)
// and the overall % (STATS::_STATS_UPDATE_OVERALL_COMPLETION_PERCENTAGE).
// This plugin hears both and writes the story's (category joaat("story"))
// and the overall % to the current playthrough's progress.ini, in its folder:
//   <VODKA's data folder>\7952987A\saves\playthroughs\<its folder>\progress.ini
//   [progress]
//   story=50.49
//   overall=46.64
//   time=<when, Unix seconds>
// which Start Menu shows on its start screen. The current playthrough is the
// one playthroughs.ini names (Start Menu writes it).
//   The folders are named for their playthroughs (Start Menu 1.4.0 and
// later; playthroughs.ini says folders=named): its number, the mission of its
// newest story save and its story %, "1 - First Impressions 50%"
// (playthrough_files.h, shared with Start Menu, which names them at its
// start). While the game plays, the current playthrough's story saves are in
// the game's save folder and its own folder holds only its progress.ini.
// Each time the game sets the % (every 30 s or so) this plugin looks at the
// newest story save there and renames that folder when its mission or % has
// changed; a save's header is read once, when its version is new. A folder
// is found by its number; of two with the same number, the one named as it
// should be; if that can't be told, nothing is written or renamed. Without
// folders=named (Start Menu 1.3.0) the folder is its number alone, as before.
//   Without Start Menu's playthroughs folder it writes nothing. The calls go
// on to the game unchanged; the files are written on a thread of its own,
// progress.ini only when a value has changed.
//
// VODKA's data folder, as VODKA finds it: LARP_DATA_DIR; else a "data"
// folder beside vodka.exe when it isn't inside a VODKA checkout; else
// %LOCALAPPDATA%\larp\data.
//
// The handlers (game 1.0.2.1) and their first bytes, checked by VISE before
// it hooks them:
//   _STATS_UPDATE_COMPLETION_PERCENTAGE          +0x04464B90  (i32 hash, f32 %)
//   _STATS_UPDATE_OVERALL_COMPLETION_PERCENTAGE  +0x04464BE0  (f32 %)
// Both take the game's native call context { u64* args; u64* result; i32
// arg_count; i32 reserved }. If the game changes and the bytes don't match,
// VISE hooks nothing and this plugin does nothing: Start Menu shows no %.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "vise.h"

#include "../playthrough_files.h"   // the story saves and the playthroughs' folders, shared with Start Menu

namespace {

constexpr char kName[] = "Start Menu Progress";
constexpr char kVersion[] = "1.1.0";
constexpr char kAuthor[] = "jazzuui";

struct NativeCtx {
    uint64_t* args;
    uint64_t* result;
    int32_t arg_count;
    int32_t reserved;
};
using Handler = void (*)(NativeCtx*);

constexpr uint64_t kCategoryRva = 0x04464B90;
constexpr uint64_t kOverallRva = 0x04464BE0;
// push rsi; push rdi; sub rsp,28h; cmp dword [rcx+10h],0; mov rsi,rcx; js +2Ch / +29h
const uint8_t kCategoryStart[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x2C};
const uint8_t kOverallStart[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x29};

const vise_host_api_v1* g_host = nullptr;
Handler g_category = nullptr;
Handler g_overall = nullptr;

// The latest values, in hundredths of a per cent; -1: not heard yet.
std::atomic<int32_t> g_story{-1};
std::atomic<int32_t> g_all{-1};
HANDLE g_wake = nullptr;      // a value came
HANDLE g_worker = nullptr;
std::atomic<bool> g_stop{false};
std::atomic<long> g_heard{0};

vise_str_view_t view(const char* s)
{
    return vise_str_view_t{s, std::strlen(s)};
}

void say(vise_log_level_t level, const char* fmt, ...)
{
    if (!g_host || !g_host->log)
        return;
    char line[600];
    va_list ap;
    va_start(ap, fmt);
    const int n = std::vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (n <= 0)
        return;
    g_host->log(g_host->ctx, level, vise_str_view_t{line, size_t(n < int(sizeof line) ? n : int(sizeof line) - 1)});
}

// The game's hash of a name: Jenkins' one-at-a-time over its lower case.
uint32_t joaat(const char* s)
{
    uint32_t h = 0;
    for (; *s; ++s) {
        const char c = (*s >= 'A' && *s <= 'Z') ? char(*s + 32) : *s;
        h += uint8_t(c);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

const uint32_t kStory = joaat("story");   // 0xAE6E9C22 (-1368482782)

float as_float(uint64_t cell)
{
    float f = 0.0f;
    const uint32_t bits = uint32_t(cell);
    std::memcpy(&f, &bits, sizeof f);
    return f;
}

// 0..100 in hundredths; -1 if it isn't a %.
int32_t hundredths(float v)
{
    if (!(v >= 0.0f && v <= 100.0f))
        return -1;
    return int32_t(std::lround(double(v) * 100.0));
}

void detour_category(NativeCtx* ctx)
{
    if (ctx && ctx->args && ctx->arg_count >= 2 && uint32_t(ctx->args[0]) == kStory) {
        const int32_t v = hundredths(as_float(ctx->args[1]));
        if (v >= 0) {
            g_story.store(v);
            g_heard.fetch_add(1);
            if (g_wake)
                SetEvent(g_wake);
        }
    }
    g_category(ctx);
}

void detour_overall(NativeCtx* ctx)
{
    if (ctx && ctx->args && ctx->arg_count >= 1) {
        const int32_t v = hundredths(as_float(ctx->args[0]));
        if (v >= 0) {
            g_all.store(v);
            if (g_wake)
                SetEvent(g_wake);
        }
    }
    g_overall(ctx);
}

// ------------------------------------------------------------- the files --

std::wstring env_var(const wchar_t* name)
{
    std::wstring v(32768, L'\0');
    const DWORD n = GetEnvironmentVariableW(name, v.data(), DWORD(v.size()));
    v.resize(n < v.size() ? n : 0);
    return v;
}

using ptf::is_file;
using ptf::is_folder;

std::string utf8(const std::wstring& text)
{
    if (text.empty())
        return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0, nullptr, nullptr);
    std::string out(size_t(n > 0 ? n : 0), '\0');
    if (n > 0)
        WideCharToMultiByte(CP_UTF8, 0, text.data(), int(text.size()), out.data(), n, nullptr, nullptr);
    return out;
}

std::wstring folder_of(const std::wstring& path)
{
    const size_t slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? std::wstring() : path.substr(0, slash);
}

std::wstring exe_path()
{
    std::wstring p(32768, L'\0');
    const DWORD n = GetModuleFileNameW(nullptr, p.data(), DWORD(p.size()));
    p.resize(n < p.size() ? n : 0);
    return p;
}

bool in_checkout(std::wstring dir)
{
    while (!dir.empty()) {
        if (is_file(dir + L"\\.larp-root"))
            return true;
        const size_t slash = dir.find_last_of(L"\\/");
        if (slash == std::wstring::npos)
            break;
        dir.resize(slash);
    }
    return false;
}

std::wstring larp_data_folder()
{
    const std::wstring set = env_var(L"LARP_DATA_DIR");
    if (!set.empty())
        return set;
    const std::wstring beside = folder_of(exe_path()) + L"\\data";
    if (is_folder(beside) && !in_checkout(beside))
        return beside;
    const std::wstring local = env_var(L"LOCALAPPDATA");
    return local.empty() ? std::wstring() : local + L"\\larp\\data";
}

std::string read_small(const std::wstring& file, size_t most)
{
    std::string out;
    HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return out;
    LARGE_INTEGER size{};
    if (GetFileSizeEx(h, &size) && size.QuadPart > 0 && uint64_t(size.QuadPart) <= most) {
        out.resize(size_t(size.QuadPart));
        DWORD got = 0;
        if (!ReadFile(h, out.data(), DWORD(out.size()), &got, nullptr))
            got = 0;
        out.resize(got);
    }
    CloseHandle(h);
    return out;
}

std::string trimmed(const std::string& s)
{
    const size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}

// playthroughs.ini's [state] current= (a whole number), or 0; *switching: a
// switch under way (Start Menu is moving saves: write nothing); *named:
// folders=named (Start Menu 1.4.0 and later names the folders).
int current_playthrough(const std::string& index, bool* switching, bool* named)
{
    *switching = false;
    *named = false;
    int current = 0;
    bool in_state = false;
    size_t at = index.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
    while (at < index.size()) {
        size_t end = index.find('\n', at);
        if (end == std::string::npos)
            end = index.size();
        const std::string line = trimmed(index.substr(at, end - at));
        at = end + 1;
        if (line.empty() || line[0] == ';' || line[0] == '#')
            continue;
        if (line.front() == '[') {
            in_state = line == "[state]";
            continue;
        }
        const size_t eq = line.find('=');
        if (!in_state || eq == std::string::npos)
            continue;
        const std::string key = trimmed(line.substr(0, eq)), value = trimmed(line.substr(eq + 1));
        if (key == "switching" && !value.empty())
            *switching = true;
        if (key == "folders" && value == "named")
            *named = true;
        if (key == "current" && !value.empty() && value.size() <= 9 &&
            value.find_first_not_of("0123456789") == std::string::npos)
            current = std::atoi(value.c_str());
    }
    return current;
}

// 5049: "50.49" (a dot, whatever the language).
std::string decimal(int32_t hundredths)
{
    char text[32];
    std::snprintf(text, sizeof text, "%d.%02d", int(hundredths / 100), int(hundredths % 100));
    return text;
}

bool write_whole(const std::wstring& file, const std::string& text)
{
    const std::wstring part = file + L".new";
    HANDLE h = CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    DWORD done = 0;
    const bool ok = WriteFile(h, text.data(), DWORD(text.size()), &done, nullptr) && done == text.size() &&
                    FlushFileBuffers(h);
    CloseHandle(h);
    if (ok && MoveFileExW(part.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return true;
    DeleteFileW(part.c_str());
    return false;
}

uint64_t unix_now()
{
    FILETIME ft{};
    GetSystemTimeAsFileTime(&ft);
    const uint64_t t = (uint64_t(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
    return t / 10000000ull - 11644473600ull;
}

// The game's story saves as last seen: a save's header is read again only
// when its container's newest version has changed (once per save). A header
// that can't be read is tried again the next times, 3 times at most (then
// that save is left out); meanwhile the folder isn't renamed.
struct Seen {
    std::wstring container;
    long version = -1;
    bool read = false;   // its header read
    int failed = 0;      // times it couldn't be
    ptf::Save save;
};

// The newest story save in the game's save folder: *any (there is one) and
// *out. False if a save's header can't be read now: tried again next time.
bool newest_story_save(const std::wstring& saves, std::vector<Seen>& seen, ptf::Save* out, bool* any)
{
    const std::wstring game = ptf::find_game_folder(saves);
    std::vector<Seen> now;
    bool sure = true;
    for (const std::wstring& c : ptf::story_saves_in(game)) {
        const std::wstring dir = game + L"\\" + c;
        const long v = ptf::newest_version(dir);
        if (v < 0)
            continue;   // no whole version of it yet (being written)
        Seen s;
        for (const Seen& o : seen)
            if (o.container == c && o.version == v)
                s = o;
        if (s.container.empty() || (!s.read && s.failed < 3)) {
            const int failed = s.container.empty() ? 0 : s.failed;
            s = Seen{};
            s.container = c;
            s.save.folder = c;
            s.read = ptf::read_save(dir, &s.save);
            s.version = s.read ? s.save.version : v;
            s.failed = s.read ? 0 : failed + 1;
            if (!s.read && s.failed < 3)
                sure = false;
        }
        now.push_back(s);
    }
    seen.swap(now);
    const ptf::Save* best = nullptr;
    for (const Seen& s : seen)
        if (s.read && (!best || s.save.when > best->when))
            best = &s.save;
    *any = best != nullptr;
    if (best)
        *out = *best;
    return sure;
}

// After a value comes, waits half a second for the rest of the batch (the
// game sets them all at once), then: the current playthrough's folder (found
// by its number), its progress.ini when a value has changed, and the
// folder's name when its newest save's mission or its % has changed.
DWORD WINAPI worker(void*)
{
    const std::wstring data = larp_data_folder();
    const std::wstring saves = data.empty() ? std::wstring() : data + L"\\7952987A\\saves";
    const std::wstring home = saves.empty() ? std::wstring() : saves + L"\\playthroughs";
    int32_t wrote_story = -2, wrote_all = -2;
    int wrote_for = 0;
    std::wstring folder;   // the current playthrough's folder (its name), as last found or named
    int folder_of = 0;     // whose
    std::vector<Seen> seen;
    bool told_none = false, told_fail = false, told_two = false, told_busy = false, told_rename = false;
    while (!g_stop.load()) {
        WaitForSingleObject(g_wake, INFINITE);
        if (g_stop.load())
            break;
        Sleep(500);
        if (g_stop.load())
            break;
        const int32_t story = g_story.load(), all = g_all.load();
        if (story < 0 || home.empty())
            continue;   // the overall alone isn't written
        // Start Menu moves and renames folders only at its start screen;
        // one at a time all the same.
        const ptf::FolderTurn turn(1000);
        if (!turn.held()) {
            if (!told_busy) {
                say(VISE_LOG_WARN, "%s: the playthroughs' folders are busy: tried again next time", kName);
                told_busy = true;
            }
            continue;
        }
        const std::string index = read_small(home + L"\\playthroughs.ini", 1 << 20);
        bool switching = false, named = false;
        const int current = index.empty() ? 0 : current_playthrough(index, &switching, &named);
        if (!current || switching) {
            if (!told_none) {
                say(VISE_LOG_INFO, "%s: no playthroughs (Start Menu 1.3.0 or later makes them): nothing written",
                    kName);
                told_none = true;
            }
            continue;
        }
        // Its folder's name as it should be now (named folders only); not
        // sure while a save's header can't be read.
        std::wstring want;
        bool sure = true;
        if (named) {
            ptf::Save newest;
            bool any = false;
            sure = newest_story_save(saves, seen, &newest, &any);
            want = ptf::folder_name(current, any ? &newest : nullptr, story / 100.0);
        }
        // Its folder: the one used last while it's there; else the only one
        // with its number; else the one named as it should be; none: made.
        std::wstring use;
        if (!named) {
            use = std::to_wstring(current);
        } else {
            const std::vector<std::wstring> mine = ptf::folders_for(ptf::folders_in(home), current);
            if (folder_of == current && std::find(mine.begin(), mine.end(), folder) != mine.end())
                use = folder;
            else if (mine.size() == 1)
                use = mine.front();
            else if (mine.empty())
                use = want;
            else if (std::count(mine.begin(), mine.end(), want) == 1)
                use = want;
            if (use.empty()) {
                if (!told_two) {
                    say(VISE_LOG_WARN, "%s: %zu folders have playthrough %d's number and can't be told apart: nothing "
                                       "written until one of them goes",
                        kName, mine.size(), current);
                    told_two = true;
                }
                continue;
            }
            told_two = false;
        }
        const std::wstring dir = home + L"\\" + use;
        if (!is_folder(dir))
            CreateDirectoryW(dir.c_str(), nullptr);
        folder = use;
        folder_of = current;
        bool written = true;
        if (story != wrote_story || all != wrote_all || current != wrote_for) {
            std::string text = "; Start Menu Progress: the story % the game last set in this playthrough.\r\n[progress]\r\n";
            text += "story=" + decimal(story) + "\r\n";
            if (all >= 0)
                text += "overall=" + decimal(all) + "\r\n";
            text += "time=" + std::to_string(unix_now()) + "\r\n";
            if (write_whole(dir + L"\\progress.ini", text)) {
                if (story != wrote_story || current != wrote_for)
                    say(VISE_LOG_INFO, "%s: playthrough %d: story %s%%, overall %s%%", kName, current,
                        decimal(story).c_str(), all >= 0 ? decimal(all).c_str() : "?");
                wrote_story = story;
                wrote_all = all;
                wrote_for = current;
                told_fail = false;
            } else {
                written = false;
                if (!told_fail) {
                    say(VISE_LOG_WARN, "%s: playthrough %d's progress.ini can't be written (error %lu)", kName, current,
                        GetLastError());
                    told_fail = true;
                }
            }
        }
        // Renamed once its progress.ini has the % its name says.
        if (named && sure && written && use != want) {
            if (MoveFileExW(dir.c_str(), (home + L"\\" + want).c_str(), MOVEFILE_WRITE_THROUGH)) {
                say(VISE_LOG_INFO, "%s: playthrough %d's folder is now \"%s\"", kName, current, utf8(want).c_str());
                folder = want;
                told_rename = false;
            } else if (!told_rename) {
                const DWORD error = GetLastError();
                say(VISE_LOG_WARN, "%s: playthrough %d's folder \"%s\" can't be renamed \"%s\" now (error %lu): tried "
                                   "again next time",
                    kName, current, utf8(use).c_str(), utf8(want).c_str(), error);
                told_rename = true;
            }
        }
    }
    return 0;
}

bool hook(uint64_t rva, void* detour, Handler* original, const uint8_t* start, uint32_t len, const char* what)
{
    vise_hook_desc_v1 desc{};
    desc.size = sizeof desc;
    desc.target_rva = rva;
    desc.detour = detour;
    desc.original = reinterpret_cast<void**>(original);
    desc.expected = start;
    desc.expected_len = len;
    vise_handle_t handle{};
    const vise_status_t status = g_host->register_hook(g_host->ctx, &desc, &handle);
    if (status != VISE_OK)
        say(VISE_LOG_WARN, "%s: %s at +0x%08llx can't be hooked (%s): no story %%", kName, what,
            static_cast<unsigned long long>(rva), vise_status_name(status));
    return status == VISE_OK;
}

}   // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info)
{
    if (!info || !vise_host_compatible(host))
        return VISE_ERR_ABI_MISMATCH;
    info->size = sizeof *info;
    info->abi_major = VISE_ABI_MAJOR;
    info->abi_minor = VISE_ABI_MINOR;
    info->name = view(kName);
    info->version = view(kVersion);
    info->author = view(kAuthor);
    g_host = host;
    int32_t present = 0;
    if (!host->query_capability || host->query_capability(host->ctx, view("hooks"), &present) != VISE_OK || !present) {
        say(VISE_LOG_WARN, "%s: this VISE can't hook the game's functions: no story %%", kName);
        return VISE_OK;
    }
    g_wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!g_wake)
        return VISE_OK;
    const bool category = hook(kCategoryRva, reinterpret_cast<void*>(&detour_category), &g_category, kCategoryStart,
                               sizeof kCategoryStart, "_STATS_UPDATE_COMPLETION_PERCENTAGE");
    if (category)
        hook(kOverallRva, reinterpret_cast<void*>(&detour_overall), &g_overall, kOverallStart, sizeof kOverallStart,
             "_STATS_UPDATE_OVERALL_COMPLETION_PERCENTAGE");
    if (category)
        g_worker = CreateThread(nullptr, 0, &worker, nullptr, 0, nullptr);
    say(VISE_LOG_INFO, "%s %s: %s", kName, kVersion,
        category ? "listening for the story %" : "the game's % function isn't the one expected: nothing to do");
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1*)
{
    g_stop.store(true);
    if (g_wake)
        SetEvent(g_wake);
    if (g_worker) {
        WaitForSingleObject(g_worker, 2000);
        CloseHandle(g_worker);
        g_worker = nullptr;
    }
}
