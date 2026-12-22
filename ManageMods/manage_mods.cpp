// ManageMods.asi: the pause menu's "Manage Mods" page. A VISE native plugin
// for GTA VI (1.0.2.1) running under VODKA. (Mod Settings before 3.0.0.)
//
// Adds a "Manage Mods" row to the game's pause menu, below Settings (a VISE
// pause entry: VISE copies the Settings row for it). The row is added at the
// plugin's first script tick, once the game has loaded, not when VISE loads
// the plugin. While a plugin row is there, VISE (0.7.0 to 0.9.0 at least)
// also copies it into any list shaped like the pause list, and a list the game
// reads while it starts has that shape: the copy doubled the dark pill behind
// the app names on the phone's home screen. The game reads the pause list
// itself each time the pause menu opens, so a row added later is there all the
// same. Without a script tick the row is added at once.
//
// The page (3.0.0), drawn on VISE's overlay over the pause menu:
//  - Every mod installed, on the left: the ones turned on first, then the ones
//    turned off, each group A to Z; its version beside its name, a switch at
//    the end of its bar. X (Space), left or right, or a click on the switch
//    turns it on or off, and it moves to its group.
//  - About the highlighted mod, on the right: what it is, its version, who
//    made it, what it is to VISE or VODKA, its settings, the mod it needs, its
//    GitHub page (Y, or a click, opens it in the browser).
//  - A (Enter), or a click on a mod, opens a window with its settings, read
//    from its own settings file: a key (pick it, press the new one), one of a
//    few values or a number (left and right), on or off. Ok keeps what was
//    changed there, Cancel drops it.
//  - Nothing is saved until the page is left: with changes, B (Backspace)
//    asks first: Ok (save them), Save & Restart (save them and start the game
//    again) or Cancel (drop them). A mod turned on or off, or a setting
//    changed, takes effect when the game restarts, and the page says so.
//  - The mouse: the highlight follows it, the left button presses what it
//    points at, the right one is B. The wheel moves the list in front a row a
//    notch, and a list that doesn't all fit has a scrollbar at its right to
//    drag (3.1.0). Nothing hands a plugin the wheel, so while the page is up a
//    hook on the game window's thread counts its turns (WH_GETMESSAGE; it
//    changes no message), removed once the page closes.
//  - VODKA's own settings (F10) answer the keys, the pad and, from VODKA 0.8
//    on, the mouse. While they are open VODKA keeps a window of the class
//    VodkaSettingsInput over the game's window (when another window
//    procedure, VISE's, sits on it), and the page takes no keys, mouse or pad
//    (3.1.0) and isn't drawn: VISE draws over VODKA's own pictures, so the
//    page would hide them (3.1.1). It comes back as it was once they close;
//    what is held as they close counts once let go.
// While the page is up the pause menu's own commands go to the page alone
// (VISE's on_command) and the game stays paused. The Menu button (Start; Esc
// under VODKA) is not one of those commands: the game closes its pause menu on
// it even with the page up, so it closes the page as well, and what was
// changed is kept, not saved, for the next time the page opens. The script
// tick watches the game's frame count while the page is up (it stands still
// in the pause menu) and closes the page if the game goes on behind it anyway.
//
// Turning a mod off moves its files where the game doesn't load them, as
// VODKA's and VISE's own launchers do: a VODKA mod's file gets ".disabled"
// after its name (Achievements.dll.disabled), a VISE plugin or script goes
// into the ".disabled" folder of its folder (plugins\.disabled\X.asi), the
// Phone Kit apps of a mod into Phone Kit's apps\.disabled. Turning it on moves
// them back. A file renamed ".off" counts as turned off too. A mod's helper
// plugin goes with it (3.5.3: ViceLiving's ViceLivingLink.asi). A mod turned
// off runs on until the game restarts: when it puts one of its files back
// meanwhile (ViceLiving does, once the game has loaded, after the start menu's
// page turned it off), the script tick turns that file off again.
//
// Save & Restart: once saved, rundll32 runs this plugin's RestartGameW, which
// waits (a minute at most) for the game to end and starts it again as it was
// started (AmericasLauncher's command, else the game's own command line), and
// the game's window is asked to close (VODKA ends the game then, its pending
// saves written).
//
// A/Enter on other screens. VISE remembers which of its pause rows has the
// focus and lets go of it only when the row loses it: when the game closes its
// pause menu with the row highlighted, the row keeps it, and VISE then gives
// the row each Accept that goes through the game's UI router, the phone's apps
// included (until the pause menu opens again). The script tick reads the frame
// count at every tick, and a pick while it moved within the last 0.3 s (the
// game runs: no pause menu) goes on to the game.
//
// Street Scene. Its settings were on the phone, in the app of its
// street_scene_settings.luau. With that script gone from the scripts folder
// they are on this page, kept where the script kept them (VISE's storage of
// it, scripts\.data\street_scene_settings.json), and they go to the race
// script, street_scene.luau, on its own events: street_race:settings when
// saved and whenever the race script asks (street_race:hello, as it loads),
// street_race:call when the phone's Call for a Race tile is tapped (a tile
// this plugin puts on the phone's home while the race script runs: 3.3.0;
// before, a row of its settings). Its rep is shown as the race script
// last sent it (street_race:rep). With street_scene_settings.luau still there,
// its app has the settings and the page leaves them be.
//
// Mods, looked for each time the page opens: VODKA's (the .dll and .asi files
// in the mods folder, LARP_MODS_DIR or %LOCALAPPDATA%\larp\mods, and in the
// mods folder beside vodka.exe), VISE's plugins (plugins\*.asi, not VISE's
// own) and VISE's scripts (scripts\*.luau), and the ones turned off. Whether
// the game has each loaded, and why VISE refused one (its log). A mod's
// version: its modsettings.ini, its file's version resource, the size of a
// release this page knows, its script's VERSION, or the version written after
// its name in its file or its log. A mod's settings: the keys its
// modsettings.ini lists (a folder of the mods folder named after it:
// modsettings.hpp), and every setting of its settings file, found by its name
// beside it, in a folder of its name, or in the larp folder. The notes above
// a setting say what it is: a key, one of a few values, a number and its
// range, on or off; anything else is shown, not changed. A change is written
// into that one line of the file (the rest of the file stays as it was, its
// spaces and comments too); a copy of the file from before the page first
// changed it is kept (Undo changes) under the mods folder's
// ManageMods\backups.
//
// Save & Quit (3.2.0): a second row, right below Manage Mods, that saves the
// game where the player is, then closes it. While the game can't save (the
// police after the player, a fight, a mission, a cutscene, the player dead
// or being arrested) it says so and why instead, with what to do: "Move to
// a peaceful area to be able to save". The Save & Quit part, before the
// plugin's own code, says how it goes.
//
// Keys: the ones modsettings.hpp lists (what a settings file can name, the
// arrows too since 3.1.0 and Space since 3.1.1), and for a mod not made for
// the page the names its file's notes use (PageUp, F11, NumPad5, 0x7A,
// Ctrl+Shift+A). Not VODKA's F5-F10 and [ ], VISE's Insert and F4 or
// ViceHook's Scroll Lock (3.5.2: nor the keys VISE's settings give its menu
// and ViceHook's reload), nor a key a settings file has no name for (Enter,
// Tab ...: VODKA's controller keys).
// VODKA's key bindings (bindings.ini, beside the plugins folder) say which
// game control a key also is; the page says so when a key is set to one (not
// for a key its modsettings.ini marks alone=1: where it works the mod holds
// the keys and the game gets none), and names another mod with that key. Two
// keys of one mod are never one key: a key another of the mod's keys has is
// swapped with it. A modsettings.ini key whose default= is empty has no key
// by default: Default (X) takes its key away (3.1.2).
//
// Input: the page reads the keyboard through VISE's key callback, pads
// through XInput itself (the pause menu's commands name only Accept) and the
// mouse itself (the cursor VODKA shows on menus). The key that closes the
// page has to be let go before the pause menu takes commands again, so the
// same press does not go back in the pause menu as well.
//
// Build: build.cmd (MSVC, x64), with vise.h and modsettings.hpp.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objbase.h>
#include <psapi.h>
#include <shellapi.h>
#include <xinput.h>

#include <vise.h>
#include <vise/game_ui.hpp>
#include <modsettings.hpp>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <tuple>
#include <utility>
#include <vector>

namespace {

using namespace modsettings;

constexpr const char* kVersion = "3.5.3";
constexpr char kRowLabel[] = "Manage Mods";
constexpr char kTitle[] = "MANAGE MODS";
constexpr wchar_t kOwnFolder[] = L"ManageMods";   // under the mods folder: backups, the restart's log

// ------------------------------------------------------------- files ----

std::wstring env_var(const wchar_t* name)
{
    std::wstring value(32767, L'\0');
    const DWORD n = GetEnvironmentVariableW(name, value.data(), static_cast<DWORD>(value.size()));
    if (n == 0 || n >= value.size())
        return {};
    value.resize(n);
    return trim(value);
}

std::optional<std::string> read_file(const std::wstring& path, DWORD max_bytes = 256 * 1024)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return std::nullopt;
    LARGE_INTEGER size{};
    std::optional<std::string> out;
    if (GetFileSizeEx(file, &size) && size.QuadPart >= 0 && size.QuadPart <= max_bytes) {
        std::string bytes(static_cast<std::size_t>(size.QuadPart), '\0');
        DWORD got = 0;
        if (bytes.empty() ||
            (ReadFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &got, nullptr) && got == bytes.size()))
            out = std::move(bytes);
    }
    CloseHandle(file);
    return out;
}

// Writes beside and renames, so a reader never sees half a file. A reader
// holding it open without sharing the rename makes it wait a moment.
bool write_file(const std::wstring& path, const std::string& bytes, std::string* error = nullptr)
{
    const auto part = path + L".part";
    HANDLE file = CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        if (error)
            *error = "can't write beside it (error " + std::to_string(GetLastError()) + ")";
        return false;
    }
    DWORD wrote = 0;
    const bool ok =
        WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &wrote, nullptr) && wrote == bytes.size();
    CloseHandle(file);
    if (ok) {
        for (int attempt = 0; attempt < 4; ++attempt) {
            if (MoveFileExW(part.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
                return true;
            Sleep(10);
        }
    }
    if (error)
        *error = "can't replace it (error " + std::to_string(GetLastError()) + ")";
    DeleteFileW(part.c_str());
    return false;
}

std::wstring mods_root()
{
    auto mods = env_var(L"LARP_MODS_DIR");
    if (mods.empty()) {
        const auto local = env_var(L"LOCALAPPDATA");
        if (local.empty())
            return {};
        mods = local + L"\\larp\\mods";
    }
    while (!mods.empty() && (mods.back() == L'\\' || mods.back() == L'/'))
        mods.pop_back();
    return mods;
}

std::wstring parent(const std::wstring& path)
{
    const auto slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? std::wstring{} : path.substr(0, slash);
}

std::wstring leaf(const std::wstring& path)
{
    const auto slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? path : path.substr(slash + 1);
}

bool is_full_path(const std::wstring& path)
{
    return (path.size() > 2 && path[1] == L':') || (path.size() > 1 && path[0] == L'\\' && path[1] == L'\\');
}

// The first `max_bytes` of a file (VISE's log, which grows while the game
// runs: what it says of the plugins is at its start); empty without one.
std::string read_head(const std::wstring& path, DWORD max_bytes)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return {};
    std::string bytes(max_bytes, '\0');
    DWORD got = 0;
    if (!ReadFile(file, bytes.data(), max_bytes, &got, nullptr))
        got = 0;
    CloseHandle(file);
    bytes.resize(got);
    return bytes;
}

// The names in a folder, and whether each is a folder; none when it isn't there.
std::vector<std::pair<std::wstring, bool>> list_folder(const std::wstring& folder)
{
    std::vector<std::pair<std::wstring, bool>> out;
    if (folder.empty())
        return out;
    WIN32_FIND_DATAW found{};
    HANDLE search = FindFirstFileExW((folder + L"\\*").c_str(), FindExInfoBasic, &found, FindExSearchNameMatch,
                                     nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (search == INVALID_HANDLE_VALUE)
        return out;
    do {
        const std::wstring name = found.cFileName;
        if (name == L"." || name == L"..")
            continue;
        out.emplace_back(name, (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0);
    } while (out.size() < 4096 && FindNextFileW(search, &found));
    FindClose(search);
    return out;
}

// A file's version, from its version resource: "1.5.2" (1.2.0.0 is "1.2.0");
// empty without one.
std::string file_version(const std::wstring& path)
{
    DWORD unused = 0;
    const DWORD size = GetFileVersionInfoSizeW(path.c_str(), &unused);
    if (size == 0)
        return {};
    std::vector<uint8_t> data(size);
    if (!GetFileVersionInfoW(path.c_str(), 0, size, data.data()))
        return {};
    VS_FIXEDFILEINFO* info = nullptr;
    UINT length = 0;
    if (!VerQueryValueW(data.data(), L"\\", reinterpret_cast<void**>(&info), &length) || !info ||
        length < sizeof(VS_FIXEDFILEINFO) || info->dwSignature != 0xFEEF04BDu)
        return {};
    const unsigned parts[4] = {HIWORD(info->dwFileVersionMS), LOWORD(info->dwFileVersionMS),
                               HIWORD(info->dwFileVersionLS), LOWORD(info->dwFileVersionLS)};
    if (!parts[0] && !parts[1] && !parts[2] && !parts[3])
        return {};
    std::string out = std::to_string(parts[0]) + "." + std::to_string(parts[1]) + "." + std::to_string(parts[2]);
    if (parts[3])
        out += "." + std::to_string(parts[3]);
    return out;
}

// The last `max_bytes` of a file (a mod's log, its latest lines); empty
// without one.
std::string read_tail(const std::wstring& path, DWORD max_bytes)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return {};
    LARGE_INTEGER size{};
    std::string bytes;
    if (GetFileSizeEx(file, &size) && size.QuadPart > 0) {
        const LONGLONG take = std::min<LONGLONG>(size.QuadPart, max_bytes);
        LARGE_INTEGER at{};
        at.QuadPart = size.QuadPart - take;
        DWORD got = 0;
        bytes.resize(static_cast<std::size_t>(take));
        if (!SetFilePointerEx(file, at, nullptr, FILE_BEGIN) ||
            !ReadFile(file, bytes.data(), static_cast<DWORD>(take), &got, nullptr))
            got = 0;
        bytes.resize(got);
    }
    CloseHandle(file);
    return bytes;
}

bool path_exists(const std::wstring& path)
{
    return !path.empty() && GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

// A file's size; 0 without one.
uint64_t file_size(const std::wstring& path)
{
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (path.empty() || !GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data) ||
        (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        return 0;
    return (static_cast<uint64_t>(data.nFileSizeHigh) << 32) | data.nFileSizeLow;
}

// Whether two files hold the same bytes; false for a folder or an empty file.
bool same_file(const std::wstring& a, const std::wstring& b)
{
    const uint64_t size = file_size(a);
    if (size == 0 || size != file_size(b))
        return false;
    const auto open = [](const std::wstring& path) {
        return CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    };
    const HANDLE x = open(a), y = open(b);
    bool same = x != INVALID_HANDLE_VALUE && y != INVALID_HANDLE_VALUE;
    std::string p(65536, '\0'), q(65536, '\0');
    for (uint64_t left = size; same && left > 0;) {
        const DWORD want = static_cast<DWORD>(std::min<uint64_t>(left, p.size()));
        DWORD got_x = 0, got_y = 0;
        same = ReadFile(x, p.data(), want, &got_x, nullptr) && ReadFile(y, q.data(), want, &got_y, nullptr) &&
               got_x == want && got_y == want && std::memcmp(p.data(), q.data(), want) == 0;
        left -= want;
    }
    for (const HANDLE file : {x, y}) {
        if (file != INVALID_HANDLE_VALUE)
            CloseHandle(file);
    }
    return same;
}

// Moves a file or a folder, making the folder it goes to. On one drive it is
// a rename, so a mod the game has loaded moves too. Never over another one:
// false, and `error` says why. The same file there already, byte for byte, is
// not another one (3.5.3: a mod can put a file of its back, as ViceLiving
// does): one of the two goes.
bool move_path(const std::wstring& from, const std::wstring& to, std::string* error)
{
    if (path_exists(to)) {
        // This one takes the other's place. When the game has the other one
        // loaded it can't be replaced: this one goes then.
        if (same_file(from, to) &&
            (MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ||
             DeleteFileW(from.c_str())))
            return true;
        if (error)
            *error = "there is a " + utf8(leaf(to)) + " there already";
        return false;
    }
    if (!path_exists(from)) {
        if (error)
            *error = "it isn't there any more";
        return false;
    }
    CreateDirectoryW(parent(to).c_str(), nullptr);
    if (MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_WRITE_THROUGH))
        return true;
    if (error)
        *error = "Windows refused to move it (error " + std::to_string(GetLastError()) + ")";
    return false;
}

// ------------------------------------------------------ VODKA's controls ----

// A key VODKA turns into a game control (bindings.ini).
struct Control {
    uint32_t vk = 0;
    std::string action;   // "Look left", "A button"
    std::wstring name;    // bindings.ini's name for it, in lower case: "lookleft", "a"
};

// A key as bindings.ini names it; 0: not a key (a mouse button, a number, a word).
uint32_t vodka_vk(const std::wstring& text)
{
    const auto name = lower(trim(text));
    if (name.size() == 1) {
        const wchar_t c = name[0];
        if (c >= L'a' && c <= L'z')
            return 'A' + static_cast<uint32_t>(c - L'a');
        if (c >= L'0' && c <= L'9')
            return '0' + static_cast<uint32_t>(c - L'0');
        if (c == L'[')
            return VK_OEM_4;
        if (c == L']')
            return VK_OEM_6;
        return 0;
    }
    if ((name.size() == 2 || name.size() == 3) && name[0] == L'f') {
        const int n = _wtoi(name.c_str() + 1);
        if (n >= 1 && n <= 24 && std::to_wstring(n) == name.substr(1))
            return VK_F1 + static_cast<uint32_t>(n - 1);
    }
    static const struct {
        const wchar_t* name;
        uint32_t vk;
    } named[] = {{L"shift", VK_SHIFT},    {L"lshift", VK_SHIFT},     {L"rshift", VK_SHIFT},
                 {L"ctrl", VK_CONTROL},   {L"control", VK_CONTROL},  {L"lctrl", VK_CONTROL},
                 {L"rctrl", VK_CONTROL},  {L"alt", VK_MENU},         {L"lalt", VK_MENU},
                 {L"ralt", VK_MENU},      {L"enter", VK_RETURN},     {L"return", VK_RETURN},
                 {L"backspace", VK_BACK}, {L"space", VK_SPACE},      {L"tab", VK_TAB},
                 {L"esc", VK_ESCAPE},     {L"escape", VK_ESCAPE},    {L"up", VK_UP},
                 {L"down", VK_DOWN},      {L"left", VK_LEFT},        {L"right", VK_RIGHT},
                 {L"capslock", VK_CAPITAL}, {L"insert", VK_INSERT},  {L"delete", VK_DELETE},
                 {L"home", VK_HOME},      {L"end", VK_END},          {L"pageup", VK_PRIOR},
                 {L"pagedown", VK_NEXT}};
    for (const auto& k : named) {
        if (name == k.name)
            return k.vk;
    }
    return 0;
}

// "LookLeft" -> "Look left", "A" -> "A button", "DpadUp" -> "D-pad up".
std::string action_words(const std::wstring& name)
{
    const auto n = lower(name);
    if (n == L"a" || n == L"b" || n == L"x" || n == L"y")
        return utf8(upper(name)) + " button";
    if (n == L"menu" || n == L"view")
        return utf8(name.substr(0, 1)) + utf8(lower(name.substr(1))) + " button";
    if (n == L"moveup")
        return "Move forward";
    if (n == L"movedown")
        return "Move back";
    bool all_caps = true;
    for (wchar_t c : name)
        all_caps = all_caps && !(c >= L'a' && c <= L'z');
    if (all_caps)
        return utf8(name);   // LB, RS, LT ...
    std::wstring words;
    for (std::size_t i = 0; i < name.size(); ++i) {
        const wchar_t c = name[i];
        if (i > 0 && c >= L'A' && c <= L'Z') {
            words += L' ';
            words += static_cast<wchar_t>(c - L'A' + L'a');
        } else {
            words += c;
        }
    }
    std::string out = utf8(words);
    if (out.compare(0, 4, "Dpad") == 0)
        out = "D-pad" + out.substr(4);
    return out;
}

std::vector<Control> read_controls(const std::string& bytes)
{
    // Settings of VODKA's that are not keys.
    static const wchar_t* const not_keys[] = {L"sensitivity", L"nativeaim", L"aimsensitivity", L"inverty",
                                              L"menumouse",   L"prompts",   L"autopadlayout",  L"keyboarddriving",
                                              L"vehicleautocenter", L"nativeactions", L"wheelweaponswitch",
                                              L"sprintmode",  L"enabled"};
    std::vector<Control> controls;
    std::string text = bytes;
    if (starts_with_bom(text))
        text.erase(0, 3);
    std::size_t start = 0;
    while (start <= text.size()) {
        auto end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        const auto line = trim(line_text(text.substr(start, end - start)));
        start = end + 1;
        if (line.empty() || line[0] == L'#' || line[0] == L';' || line[0] == L'[')
            continue;
        const auto eq = line.find(L'=');
        if (eq == std::wstring::npos)
            continue;
        const auto name = trim(line.substr(0, eq));
        const auto key = lower(name);
        if (std::any_of(std::begin(not_keys), std::end(not_keys), [&](const wchar_t* n) { return key == n; }))
            continue;
        for (const auto& item : split_list(line.substr(eq + 1))) {
            if (const uint32_t vk = vodka_vk(item))
                controls.push_back({vk, action_words(name), key});
        }
    }
    return controls;
}

// The game controls VODKA makes of a key: "Look left", "X button and Handbrake".
std::string controls_of(const std::vector<Control>& controls, uint32_t vk)
{
    std::vector<std::string> names;
    for (const Control& c : controls) {
        if (c.vk == vk && std::find(names.begin(), names.end(), c.action) == names.end())
            names.push_back(c.action);
    }
    std::string out;
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (i > 0)
            out += i + 1 == names.size() ? " and " : ", ";
        out += names[i];
    }
    return out;
}

// --------------------------------------------------------- the page ----

enum Tone { kPlain = 0, kGood, kWarn };

// kAlt: the Y button. kClose: the Menu button (Start; Esc under VODKA). The
// game closes its pause menu on it even while the page is up, so the page
// closes at once too.
enum Act { kUp = 0, kDown, kLeft, kRight, kAccept, kBack, kExtra, kAlt, kClose };

// When a mod takes a changed setting: at once, when the game starts again,
// when the game goes on from the pause menu (a script: Street Scene), or its
// notes don't say.
enum class Takes { kUnknown = 0, kAtOnce, kAtStart, kOnResume };

// How a key setting of a mod that isn't made for this page is written: by a
// name its notes give keys (PageUp, HOME ...), F1 to F<n>, number pad keys as
// NumPad5 or Num5, a letter as itself, a hex code (0x4A), keys held together
// (Ctrl+Shift+A).
struct KeyStyle {
    bool hex = false;
    bool combos = false;
    bool chars = false;
    int f_max = 0;
    std::wstring numpad;
    std::vector<std::wstring> words;   // the words of its notes, as written
};

// A row of a mod's settings on the page. kInfo: a line to read (`text` at
// the right, if any; `about` below); kAction: does something on A (`id`
// says what, `hint` names it in the button hints).
struct Row {
    enum Kind { kHeading, kKey, kChoice, kNumber, kText, kDefaults, kUndo, kInfo, kAction };
    Kind kind = kText;
    std::string label;             // as the page shows it
    std::string about;             // what it does: its notes, or modsettings.ini's about
    std::string hint;              // kAction: what A does ("Call")
    std::vector<std::wstring> notes;
    std::wstring section;          // its [section] in the file, as written ("" before any)
    std::wstring id;               // its name in the file
    std::wstring text;             // its value now, as the file has it
    bool declared = false;         // a key modsettings.ini lists: it has a default, set_lines writes it
    // A key:
    uint32_t vk = 0;               // 0: none, or a key the page has no name for (then `text` is shown)
    uint32_t held = 0;             // Ctrl, Shift and Alt held with it (VISE_KEY_MOD_*)
    std::wstring default_text;
    uint32_t default_vk = 0;
    std::vector<uint32_t> refuse;
    bool alone = false;            // modsettings.ini's alone=1: where the key works the game gets no keys
    KeyStyle style;
    // One of `choices`:
    std::vector<std::wstring> choices;
    // A number:
    bool has_min = false, has_max = false;
    double min = 0.0, max = 0.0, step = 1.0;
    int decimals = 0;
};

// What a mod is to the game: VODKA loads it, VISE loads it, VISE runs it.
enum ModKind { kVodkaMod = 0, kVisePlugin, kViseScript };

// A file (or a folder) of a mod: where it is with the mod turned on and with
// it turned off.
struct ModFile {
    std::wstring on_path;
    std::wstring off_path;
    bool on = true;                // where it is now
    bool folder = false;           // a folder: a Phone Kit app of the mod
};

struct ModRow {
    std::string name;
    std::string version;
    std::string about;
    std::string state;             // "Running", "Not running: ...", "A VISE script", "Off"
    std::string why;               // why VISE didn't load it, as its log says
    bool running = true;
    int kind = kVodkaMod;          // its own file's (ModKind)
    std::wstring key;              // its name to match by (match_name)
    std::vector<ModFile> files;    // its files, its own first; none: only its modsettings.ini was found
    bool on = true;                // turned on, as found (its own file in place)
    bool want_on = true;           // turned on once saved: its switch
    int group = 0;                 // its group in the list, as sorted when the page opened (sort_mods)
    bool turned = false;           // turned on or off by the page while the game runs: the game has it as it started
    std::string link;              // its GitHub page: "github.com/owner/repo"
    std::string needs;             // the mod it needs, by name
    std::wstring folder;           // its folder in the mods folder, when that has a modsettings.ini
    std::wstring file;             // its settings file ("": none)
    bool street = false;           // Street Scene's: `file` is its script storage (JSON), and a change goes to its race script too
    Takes takes = Takes::kUnknown; // when it takes a change to that file
    bool live = true;              // modsettings.ini: it takes a changed key at once
    std::vector<KeyInfo> declared; // modsettings.ini's keys
    std::optional<std::string> disk;   // its settings file as found (none: there is none yet)
    std::optional<std::string> draft;  // its settings file as changed here, not saved yet
    std::vector<std::string> edits;    // what was changed here, for the log ("move_left_key=H")
    std::vector<Row> rows;         // its settings (headings between), Restore default keys, Undo changes
    std::string note;              // where else its settings are
    std::string problem;           // why it has no settings here
};

// What the page shows: the list with the highlighted mod's info, the list
// with that mod's settings in the info panel (its Settings tab; "the window"
// in the code), or the question asked on the way out.
enum Mode { kList = 0, kWindow, kLeave };

// The info panel's tabs under a mod's name: its info, its settings.
enum PanelTab { kNoTab = 0, kTabInfo, kTabSettings };

// The buttons of that question, left to right.
enum LeaveButton { kLeaveOk = 0, kLeaveRestart, kLeaveCancel };

// The lists' scrollbars: the mods', the window's settings'.
enum Scroller { kNoBar = 0, kModBar, kRowBar };

struct Page {
    std::vector<ModRow> mods;
    std::vector<HKL> layouts;      // the keyboard's, for naming keys
    std::wstring root;             // the mods folder
    int mod = 0;                   // the mod highlighted
    int mode = kList;              // a Mode
    int row = 0;                   // the window: its setting highlighted
    bool on_buttons = false;       // the window: the highlight is on its Ok and Cancel
    int button = 0;                // the window: 0 Ok, 1 Cancel; the question: a LeaveButton
    ModRow before;                 // the window's mod as it was when the window opened (Cancel)
    bool capture = false;          // waiting for a key for `row`
    int repeats = 0;               // left or right held this many steps: bigger steps for a number
    std::string status;            // the last thing done, or what to do now
    Tone tone = kPlain;
    bool close = false;            // the page asks to be closed
    bool restart = false;          // closed by Save & Restart: the game is restarting
    std::string back_key = "Esc";  // the keyboard's Back key, as the page names it (Backspace when Esc is Menu)
    std::string alt_key;           // the keyboard's key for Y, as the page names it ("F"); empty: none
    bool pad = false;              // a pad is what is used now: its buttons are named, else the keyboard's
    int mod_top = 0;               // the first row shown, when a list scrolls
    int row_top = 0;
    // The window's row the list was last moved for. Keys move the highlight
    // and the list follows (a heading right above it shows with it); the
    // mouse moves the list and picks a row in sight, the list staying put.
    int row_fit = -1;
    int drag = kNoBar;             // the scrollbar the mouse holds (a Scroller)
    double drag_grab = 0.0;        // where on its thumb it was taken, from the thumb's top (the overlay's pixels)
    int bar_hover = kNoBar;        // the scrollbar the mouse is over
    int tab_hover = kNoTab;        // the info panel's tab under the mouse (a PanelTab): the one not shown brightens
    // Opened from the start menu (3.4.0: Start Menu's Manage Mods row),
    // before the game has loaded: the way out goes back to that menu.
    bool start = false;
    // The key hints at the foot. 3.5.0: Start Menu can ask for none (Open's
    // flag 2); the game's page always has them.
    bool hints = true;
};

// A file of a mod the page turned off while the game runs (3.5.3). The mod
// runs on until the game restarts, and may put the file back (keep_off).
struct OffFile {
    std::string mod;               // the mod's name
    std::wstring own;              // the mod's own file, where it is with the mod on
    std::wstring on_path;          // this file, where it is with the mod on ...
    std::wstring off_path;         // ... and with it off
    int tries = 0;                 // times it was back and couldn't be turned off again
};

// Those files: the page adds them, the script tick looks after them.
struct OffFiles {
    std::mutex mutex;
    std::vector<OffFile> files;
};

// What the page works with: the keyboard's layouts, VODKA's controls, files.
struct Env {
    std::vector<HKL> layouts;
    std::vector<Control> controls;
    std::function<std::optional<std::string>(const std::wstring&)> read;
    std::function<bool(const std::wstring&, const std::string&, std::string*)> write;
    std::function<void(const std::string&)> log;
    // A folder's names (true: a folder), whether the game has a file loaded,
    // a file's version (its version resource), its size, its first bytes,
    // its last ones.
    std::function<std::vector<std::pair<std::wstring, bool>>(const std::wstring&)> list;
    std::function<bool(const std::wstring&)> loaded;
    std::function<std::string(const std::wstring&)> version;
    std::function<uint64_t(const std::wstring&)> size;
    std::function<std::string(const std::wstring&, DWORD)> head;
    std::function<std::string(const std::wstring&, DWORD)> tail;
    // Moves a mod's file or folder (turning it on or off); false: `error` says why.
    std::function<bool(const std::wstring&, const std::wstring&, std::string*)> move;
    // Copies of settings files as they were before the page first changed
    // them while the game runs (Undo changes): their folder, and the files
    // copied (lower case).
    std::wstring backups;
    std::shared_ptr<std::vector<std::wstring>> backed_up = std::make_shared<std::vector<std::wstring>>();
    // The mods the page turned on or off while the game runs: their own
    // files, where they are with the mod on (lower case).
    std::shared_ptr<std::vector<std::wstring>> turned = std::make_shared<std::vector<std::wstring>>();
    // The other files of the mods it turned off (3.5.3), for keep_off.
    std::shared_ptr<OffFiles> off = std::make_shared<OffFiles>();
    // VISE's events: one sent to the scripts (name, JSON payload; they get it
    // once the game goes on), and Street Scene's rep and next tier as its race
    // script last sent them (empty: not yet).
    std::function<void(const std::string&, const std::string&)> emit;
    std::function<std::pair<std::string, std::string>()> street_rep;
    // Opens a web page in the browser ("https://github.com/..."); false: it couldn't.
    std::function<bool(const std::string&)> open_link;
    // Starts the game again: it closes, and starts once it has ended. False:
    // `error` says why not (the game goes on).
    std::function<bool(std::string*)> restart;
    // VISE's own keys (vise_own_keys) as its settings were when the page
    // opened: no mod can have them (3.5.2). Empty: none known (the tests).
    std::vector<std::pair<uint32_t, std::string>> vise_keys;
};

// VISE's own keys that no mod can have (3.5.2), with what each does, as VISE
// 0.9.7 reads its settings (its menu's as 0.9.1 did):
//  - its menu (`menu`: vise-menu.asi is there, turned on) opens with the key
//    vise-menu-settings.json's toggle_vk names, if VISE allows that one
//    (Insert, F4, F5, F8, F9 or Home), else with Insert; with Insert also F4,
//    unless Kerosene.asi is beside it (`kerosene`); with F4 also Insert;
//  - ViceHook (`hook`: ViceHook.dll is beside vodka.exe) reloads its mods
//    with [keys] reload_key in ViceHook.ini, a number as GetPrivateProfileIntW
//    reads it (0x: hex): Insert when it names none, a key ViceHook can't
//    take, or ~; 0 there: no key.
std::vector<std::pair<uint32_t, std::string>> vise_own_keys(const std::optional<std::string>& menu_settings,
                                                            bool kerosene, bool menu,
                                                            const std::optional<std::string>& hook_ini, bool hook)
{
    std::vector<std::pair<uint32_t, std::string>> keys;
    const auto add = [&keys](uint32_t vk, const char* what) {
        if (!vk)
            return;
        for (const auto& k : keys) {
            if (k.first == vk)
                return;
        }
        keys.emplace_back(vk, what);
    };
    if (menu) {
        uint32_t toggle = 0;
        const std::string text = menu_settings ? *menu_settings : std::string{};
        const auto at = text.find("\"toggle_vk\"");
        const auto colon = at == std::string::npos ? std::string::npos : text.find(':', at);
        if (colon != std::string::npos) {
            std::size_t i = colon + 1;
            while (i < text.size() && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n'))
                ++i;
            uint32_t n = 0;
            std::size_t digits = 0;
            for (; i < text.size() && text[i] >= '0' && text[i] <= '9' && digits < 4; ++i, ++digits)
                n = n * 10 + static_cast<uint32_t>(text[i] - '0');
            if (digits && (n == VK_INSERT || n == VK_F4 || n == VK_F5 || n == VK_F8 || n == VK_F9 || n == VK_HOME))
                toggle = n;
        }
        const uint32_t vk = toggle ? toggle : VK_INSERT;
        add(vk, "opens VISE's menu");
        if (vk == VK_INSERT && !kerosene)
            add(VK_F4, "opens VISE's menu");
        if (vk == VK_F4)
            add(VK_INSERT, "opens VISE's menu");
    }
    if (hook) {
        int reload = VK_INSERT;
        if (hook_ini) {
            for (const auto& [key, value] : read_pairs(*hook_ini)) {
                if (key != L"reload_key" || value.empty())
                    continue;
                const bool hex = value.size() > 1 && value[0] == L'0' && (value[1] == L'x' || value[1] == L'X');
                reload = static_cast<int>(std::wcstol(value.c_str(), nullptr, hex ? 16 : 10));
                break;
            }
            // ViceHook's valid_hook_key (no mouse buttons, no pad keys 0xC3 to 0xDA), and not ~.
            const bool valid = reload == 0 || reload == VK_CANCEL ||
                               (reload > VK_XBUTTON2 && reload < 255 && (reload < 0xC3 || reload > 0xDA));
            if (!valid || reload == VK_OEM_3)
                reload = VK_INSERT;
        }
        add(static_cast<uint32_t>(reload), "reloads ViceHook");
    }
    return keys;
}

// vise_own_keys for the game: `runner` is vodka.exe's folder (ViceHook.dll,
// ViceHook.ini), `plugins` VISE's plugins folder (vise-menu.asi, its settings).
std::vector<std::pair<uint32_t, std::string>> vise_own_keys_in(const std::wstring& runner, const std::wstring& plugins)
{
    const bool menu = !plugins.empty() && path_exists(plugins + L"\\vise-menu.asi");
    const bool hook = !runner.empty() && path_exists(runner + L"\\ViceHook.dll");
    return vise_own_keys(menu ? read_file(plugins + L"\\vise-menu-settings.json") : std::nullopt,
                         menu && path_exists(plugins + L"\\Kerosene.asi"), menu,
                         hook ? read_file(runner + L"\\ViceHook.ini") : std::nullopt, hook);
}

// ----------------------------------------------------------- words ----

bool ends_with(const std::wstring& s, const std::wstring& end)
{
    return s.size() >= end.size() && s.compare(s.size() - end.size(), end.size(), end) == 0;
}

bool starts_with(const std::wstring& s, const std::wstring& start)
{
    return s.size() >= start.size() && s.compare(0, start.size(), start) == 0;
}

bool has(const std::wstring& s, const std::wstring& part)
{
    return s.find(part) != std::wstring::npos;
}

bool listed(const std::vector<std::wstring>& list, const std::wstring& item)
{
    return std::find(list.begin(), list.end(), item) != list.end();
}

bool ident(wchar_t c)
{
    return iswalnum(c) || c == L'_';
}

std::string lower_ascii(std::string text)
{
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
    }
    return text;
}

// A name to match mods by: lower case, its letters and digits only
// (phone-kit, phone_kit and PhoneKit are one).
std::wstring match_name(const std::wstring& name)
{
    std::wstring out;
    for (wchar_t c : lower(name)) {
        if (iswalnum(c))
            out += c;
    }
    return out;
}

std::wstring first_up(std::wstring text)
{
    if (!text.empty())
        text[0] = static_cast<wchar_t>(towupper(text[0]));
    return text;
}

std::wstring paragraph(const std::vector<std::wstring>& lines)
{
    std::wstring out;
    for (const std::wstring& n : lines) {
        if (n.empty())
            continue;
        if (!out.empty())
            out += L' ';
        out += n;
    }
    return out;
}

// A key setting's name in words: key_next_weather is "next weather",
// gallery_key "gallery".
std::wstring key_words(const std::wstring& key)
{
    std::wstring k = lower(trim(key));
    if (starts_with(k, L"key_"))
        k = k.substr(4);
    else if (ends_with(k, L"_key"))
        k = k.substr(0, k.size() - 4);
    else if (k == L"key")
        k.clear();
    for (wchar_t& c : k) {
        if (c == L'_' || c == L'-')
            c = L' ';
    }
    return trim(k);
}

bool key_setting(const std::wstring& id)
{
    const std::wstring k = lower(trim(id));
    return k == L"key" || k == L"hotkey" || ends_with(k, L"_key") || ends_with(k, L"-key") || starts_with(k, L"key_") ||
           ends_with(k, L"_hotkey");
}

// A setting's name as the page shows it: spell_hours_min is "Spell hours
// min", key_next_weather "Next weather key".
std::string label_of(const std::wstring& key)
{
    if (key_setting(key)) {
        const std::wstring words = key_words(key);
        return words.empty() ? std::string("Key") : utf8(first_up(words)) + " key";
    }
    std::wstring out;
    for (wchar_t c : trim(key)) {
        const wchar_t d = c == L'_' || c == L'.' ? L' ' : c;
        if (d == L' ' && (out.empty() || out.back() == L' '))
            continue;
        out += d;
    }
    return utf8(first_up(trim(out)));
}

// A number as a settings file writes it: 12, -3, 0.72.
bool is_number(const std::wstring& text)
{
    std::size_t i = 0;
    if (i < text.size() && (text[i] == L'-' || text[i] == L'+'))
        ++i;
    bool digits = false, dot = false;
    for (; i < text.size(); ++i) {
        if (iswdigit(text[i])) {
            digits = true;
        } else if (text[i] == L'.' && !dot) {
            dot = true;
        } else {
            return false;
        }
    }
    return digits;
}

int decimals_of(const std::wstring& number)
{
    const auto dot = number.find(L'.');
    return dot == std::wstring::npos ? 0 : static_cast<int>(number.size() - dot - 1);
}

// `value` written with `decimals` decimals (never "-0").
std::wstring number_text(double value, int decimals)
{
    wchar_t buffer[64];
    std::swprintf(buffer, 64, L"%.*f", std::clamp(decimals, 0, 6), value);
    std::wstring out = buffer;
    if (!out.empty() && out[0] == L'-' && out.find_first_not_of(L"-0.") == std::wstring::npos)
        out.erase(0, 1);
    return out;
}

// Whether `text` names `key` as a word of its own.
bool mentions(const std::wstring& text, const std::wstring& key)
{
    const std::wstring t = lower(text), k = lower(trim(key));
    if (k.empty())
        return false;
    for (std::size_t at = t.find(k); at != std::wstring::npos; at = t.find(k, at + 1)) {
        const std::size_t end = at + k.size();
        if ((at == 0 || !ident(t[at - 1])) && (end >= t.size() || !ident(t[end])))
            return true;
    }
    return false;
}

// How much two keys share at their start, up to an '_' ("spell_hours_" of
// spell_hours_min and spell_hours_max).
std::size_t shared_prefix(const std::wstring& a, const std::wstring& b)
{
    const std::wstring x = lower(a), y = lower(b);
    std::size_t n = 0, last = 0;
    while (n < x.size() && n < y.size() && x[n] == y[n]) {
        if (x[n] == L'_')
            last = n + 1;
        ++n;
    }
    return last;
}

// ------------------------------------------- any mod's settings file ----
//
// The settings file of a mod that isn't made for this page, read the way a
// person reads it: key = value lines under [sections], and the notes above
// them (';' or '#' lines). An entry right below another shares its notes
// when they name it, or when the two start alike (spell_hours_min,
// spell_hours_max); within shared notes each entry has the part that starts
// with its name ("theme: own, xbox or playstation", "walk_motion=1 (test):
// ..."). A note that is a setting put aside ("# language=en") is no part of
// them, nor one naming the file itself (its title).

struct Entry {
    std::wstring section;              // its [section], as written ("" before any)
    std::wstring key;                  // as written
    std::wstring value;                // without quotes round it or a comment after it
    std::vector<std::wstring> notes;   // its own notes
    std::wstring block;                // all the notes it shares, as one paragraph
};

struct IniFile {
    std::vector<Entry> entries;
    std::wstring comments;             // all its notes, lower case
};

bool is_aside(const std::wstring& note)
{
    const auto eq = note.find(L'=');
    if (eq == std::wstring::npos || eq == 0)
        return false;
    for (std::size_t i = 0; i < eq; ++i) {
        const wchar_t c = note[i];
        if (!(iswalnum(c) || c == L'_' || c == L'-' || c == L'.' || c == L' '))
            return false;
    }
    if (has(trim(note.substr(0, eq)), L" "))
        return false;
    return !has(trim(note.substr(eq + 1)), L" ");
}

// The value after '=': without quotes round it, or a comment after it
// (" ; ..." or " # ...").
std::wstring value_of(const std::wstring& rest)
{
    const std::wstring v = trim(rest);
    if (!v.empty() && (v[0] == L'"' || v[0] == L'\'')) {
        const auto close = v.find(v[0], 1);
        return close == std::wstring::npos ? v : v.substr(1, close - 1);
    }
    for (std::size_t i = 1; i < v.size(); ++i) {
        if ((v[i] == L';' || v[i] == L'#') && (v[i - 1] == L' ' || v[i - 1] == L'\t'))
            return trim(v.substr(0, i));
    }
    return v;
}

std::wstring section_name(const std::wstring& line)
{
    std::wstring name = line;
    while (!name.empty() && name[0] == L'[')
        name.erase(0, 1);
    const auto close = name.find(L']');
    return trim(close == std::wstring::npos ? name : name.substr(0, close));
}

// Where in shared notes an entry's own part starts: a line that starts with
// its name and ':', '=' or '(' ("theme: own ...", "walk_motion=1 (test):
// ..."), or with its name in words and ':' ("next weather: ..." for
// key_next_weather); within a line, its name right after ". ", "; " or ": ",
// and '=', ':' or " (" after it ("... on the body. teeth_tuck (test): ...").
struct Anchor {
    std::size_t line = 0, pos = 0, skip = 0, key = 0;
};

std::vector<Anchor> anchors_of(const std::vector<std::wstring>& lines, const std::vector<std::wstring>& keys)
{
    std::vector<Anchor> out;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::wstring low = lower(lines[i]);
        for (std::size_t k = 0; k < keys.size(); ++k) {
            const std::wstring& key = keys[k];
            if (key.empty())
                continue;
            for (std::size_t at = low.find(key); at != std::wstring::npos; at = low.find(key, at + 1)) {
                if (at > 0 && !(at >= 2 && low[at - 1] == L' ' && std::wcschr(L".;:", low[at - 2])))
                    continue;
                const std::size_t end = at + key.size();
                if (end >= low.size() || ident(low[end]))
                    continue;
                if (low[end] == L':') {
                    out.push_back({i, at, key.size() + 1, k});
                } else if (low[end] == L'=' || (at == 0 && low[end] == L'(') ||
                           (low[end] == L' ' && end + 1 < low.size() && low[end + 1] == L'(')) {
                    out.push_back({i, at, 0, k});
                }
            }
            const std::wstring words = key_words(key);
            if (!words.empty() && words != key && starts_with(low, words)) {
                std::size_t j = words.size();
                while (j < low.size() && low[j] == L' ')
                    ++j;
                if (j < low.size() && low[j] == L':')
                    out.push_back({i, 0, j + 1, k});
            }
        }
    }
    std::sort(out.begin(), out.end(), [](const Anchor& a, const Anchor& b) {
        return a.line != b.line ? a.line < b.line : a.pos < b.pos;
    });
    out.erase(std::unique(out.begin(), out.end(),
                          [](const Anchor& a, const Anchor& b) { return a.line == b.line && a.pos == b.pos; }),
              out.end());
    return out;
}

// The notes of key number `k` among the entries sharing `lines`: its own
// parts; with none, what comes before any key's own part.
std::vector<std::wstring> notes_of(const std::vector<std::wstring>& lines, const std::vector<Anchor>& anchors,
                                   std::size_t k)
{
    std::vector<std::wstring> out;
    // From (line, pos) to (end_line, end_pos), the end not included.
    const auto take = [&](std::size_t line, std::size_t pos, std::size_t end_line, std::size_t end_pos) {
        for (std::size_t i = line; i < lines.size() && i <= end_line; ++i) {
            const std::size_t from = i == line ? std::min(pos, lines[i].size()) : 0;
            std::size_t to = lines[i].size();
            if (i == end_line)
                to = std::min(to, end_pos);
            if (to <= from)
                continue;
            std::wstring piece = trim(lines[i].substr(from, to - from));
            if (!piece.empty())
                out.push_back(std::move(piece));
        }
    };
    bool own = false;
    for (std::size_t a = 0; a < anchors.size(); ++a) {
        if (anchors[a].key != k)
            continue;
        own = true;
        const bool last = a + 1 == anchors.size();
        take(anchors[a].line, anchors[a].pos + anchors[a].skip, last ? lines.size() : anchors[a + 1].line,
             last ? 0 : anchors[a + 1].pos);
    }
    if (own)
        return out;
    if (anchors.empty())
        return lines;
    take(0, 0, anchors[0].line, anchors[0].pos);
    return out;
}

// `file_name`: the file's own name, so a note naming it (its title) is left out.
IniFile read_ini(const std::string& bytes, const std::wstring& file_name = {})
{
    std::string text = bytes;
    if (starts_with_bom(text))
        text.erase(0, 3);
    IniFile ini;
    struct Block {
        std::vector<std::wstring> lines;
        std::vector<std::size_t> entries;
    };
    std::vector<Block> blocks;
    std::vector<std::wstring> lines;    // notes since a blank line, a [section] or an entry
    std::wstring section;
    bool after_entry = false;           // the line above is an entry
    std::ptrdiff_t shared = -1;         // the notes the entry above has, for the one below it
    const std::wstring own_name = lower(trim(file_name));
    std::size_t start = 0;
    while (start <= text.size()) {
        auto end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        const std::wstring line = trim(line_text(text.substr(start, end - start)));
        start = end + 1;
        if (line.empty()) {
            lines.clear();
            after_entry = false;
            shared = -1;
            continue;
        }
        if (line[0] == L';' || line[0] == L'#') {
            std::wstring note = line;
            while (!note.empty() && (note[0] == L';' || note[0] == L'#'))
                note = trim(note.substr(1));
            ini.comments += lower(note) + L"\n";
            if (is_aside(note))
                lines.clear();
            else if (!note.empty() && (own_name.empty() || !has(lower(note), own_name)))
                lines.push_back(note);
            after_entry = false;
            shared = -1;
            continue;
        }
        if (line[0] == L'[') {
            section = section_name(line);
            lines.clear();
            after_entry = false;
            shared = -1;
            continue;
        }
        const auto eq = line.find(L'=');
        if (eq == std::wstring::npos || eq == 0) {
            lines.clear();
            after_entry = false;
            shared = -1;
            continue;
        }
        Entry e;
        e.section = section;
        e.key = trim(line.substr(0, eq));
        e.value = value_of(line.substr(eq + 1));
        const std::size_t index = ini.entries.size();
        if (!lines.empty()) {
            blocks.push_back({lines, {index}});
            shared = static_cast<std::ptrdiff_t>(blocks.size()) - 1;
        } else if (after_entry && shared >= 0) {
            Block& b = blocks[static_cast<std::size_t>(shared)];
            if (mentions(paragraph(b.lines), e.key) || shared_prefix(ini.entries.back().key, e.key) >= 4)
                b.entries.push_back(index);
            else
                shared = -1;
        }
        lines.clear();
        after_entry = true;
        ini.entries.push_back(std::move(e));
    }
    for (const Block& b : blocks) {
        std::vector<std::wstring> keys;
        for (std::size_t i : b.entries)
            keys.push_back(lower(trim(ini.entries[i].key)));
        const auto anchors = anchors_of(b.lines, keys);
        const std::wstring all = paragraph(b.lines);
        for (std::size_t k = 0; k < b.entries.size(); ++k) {
            Entry& e = ini.entries[b.entries[k]];
            e.notes = notes_of(b.lines, anchors, k);
            e.block = all;
        }
    }
    return ini;
}

std::string ansi(const std::wstring& text)
{
    if (text.empty())
        return {};
    const int n = WideCharToMultiByte(CP_ACP, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr,
                                      nullptr);
    std::string out(static_cast<std::size_t>(std::max(n, 0)), '\0');
    if (n > 0)
        WideCharToMultiByte(CP_ACP, 0, text.data(), static_cast<int>(text.size()), out.data(), n, nullptr, nullptr);
    return out;
}

// `bytes` (a settings file) with the entry `key` of [section] set to `value`:
// only the value changes; the spaces, the quotes round it and a comment after
// it stay, and so does every other byte. Written as UTF-8, unless the file is
// in the ANSI code page. Nothing when no line of [section] has the key.
std::optional<std::string> set_entry(const std::string& bytes, const std::wstring& section, const std::wstring& key,
                                     const std::wstring& value)
{
    const bool bom = starts_with_bom(bytes);
    const std::string body = bom ? bytes.substr(3) : bytes;
    const bool is_ansi =
        !body.empty() &&
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, body.data(), static_cast<int>(body.size()), nullptr, 0) == 0;
    const std::string written = is_ansi ? ansi(value) : utf8(value);
    const std::wstring want_section = lower(trim(section)), want_key = lower(trim(key));
    std::wstring at_section;
    std::size_t start = 0;
    while (start < body.size()) {
        auto end = body.find('\n', start);
        if (end == std::string::npos)
            end = body.size();
        std::string line = body.substr(start, end - start);
        const std::size_t line_start = start;
        start = end + 1;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        const std::wstring t = trim(line_text(line));
        if (t.empty() || t[0] == L';' || t[0] == L'#')
            continue;
        if (t[0] == L'[') {
            at_section = lower(section_name(t));
            continue;
        }
        const auto eq_text = t.find(L'=');
        if (eq_text == std::wstring::npos || eq_text == 0 || at_section != want_section ||
            lower(trim(t.substr(0, eq_text))) != want_key)
            continue;
        const std::size_t eq = line.find('=');
        std::size_t from = eq + 1;
        while (from < line.size() && (line[from] == ' ' || line[from] == '\t'))
            ++from;
        std::size_t to = line.size();
        if (from < line.size() && (line[from] == '"' || line[from] == '\'')) {
            const auto close = line.find(line[from], from + 1);
            if (close != std::string::npos) {
                ++from;
                to = close;
            }
        } else {
            for (std::size_t i = from + 1; i < line.size(); ++i) {
                if ((line[i] == ';' || line[i] == '#') && (line[i - 1] == ' ' || line[i - 1] == '\t')) {
                    to = i;
                    break;
                }
            }
            while (to > from && (line[to - 1] == ' ' || line[to - 1] == '\t'))
                --to;
        }
        const std::string out = body.substr(0, line_start + from) + written + body.substr(line_start + to);
        return bom ? std::string("\xEF\xBB\xBF") + out : out;
    }
    return std::nullopt;
}

// When a mod takes a change, as its notes say: "no restart needed", "read
// again", "reload" (at once); "restart the game", "read at game start" (when
// it starts again).
Takes takes_of(const std::wstring& comments)
{
    for (const wchar_t* at_once : {L"no restart", L"read again", L"reload", L"at once", L"without restart",
                                   L"while playing", L"while you play"}) {
        if (has(comments, at_once))
            return Takes::kAtOnce;
    }
    for (const wchar_t* at_start : {L"restart", L"at game start", L"at start", L"when the game starts", L"next start",
                                    L"game starts again"}) {
        if (has(comments, at_start))
            return Takes::kAtStart;
    }
    return Takes::kUnknown;
}

// ------------------------------------------- what a setting can be ----

std::wstring without_brackets(const std::wstring& text)
{
    std::wstring out;
    int depth = 0;
    for (wchar_t c : text) {
        if (c == L'(')
            ++depth;
        else if (c == L')' && depth > 0)
            --depth;
        else if (depth == 0)
            out += c;
    }
    return out;
}

// Splits on any of `marks`, and after a '.' that ends a sentence; the pieces
// trimmed, empty ones left out.
std::vector<std::wstring> pieces(const std::wstring& text, const wchar_t* marks)
{
    std::vector<std::wstring> out;
    std::wstring piece;
    for (std::size_t i = 0; i <= text.size(); ++i) {
        const bool cut = i == text.size() || std::wcschr(marks, text[i]) != nullptr ||
                         (text[i] == L'.' && (i + 1 == text.size() || text[i + 1] == L' '));
        if (!cut) {
            piece += text[i];
            continue;
        }
        piece = trim(piece);
        if (!piece.empty())
            out.push_back(piece);
        piece.clear();
    }
    return out;
}

bool same_word(const std::wstring& a, const std::wstring& b)
{
    return lower(trim(a)) == lower(trim(b));
}

bool is_in(const std::vector<std::wstring>& list, const std::wstring& value)
{
    return std::any_of(list.begin(), list.end(), [&](const std::wstring& item) { return same_word(item, value); });
}

// "own, xbox or playstation", "...: auto, top, bottom (auto: ...)": the words
// after the notes' last ':' (or all of them), each short.
std::vector<std::wstring> listed_words(const std::wstring& notes)
{
    std::wstring t = without_brackets(notes);
    const auto colon = t.rfind(L':');
    if (colon != std::wstring::npos)
        t = t.substr(colon + 1);
    t = trim(t);
    while (!t.empty() && (t.back() == L'.' || t.back() == L';'))
        t.pop_back();
    std::vector<std::wstring> items;
    for (const std::wstring& part : split_list(t)) {
        std::wstring rest = part;
        for (;;) {
            const auto o = lower(rest).find(L" or ");
            if (o == std::wstring::npos) {
                items.push_back(trim(rest));
                break;
            }
            items.push_back(trim(rest.substr(0, o)));
            rest = rest.substr(o + 4);
        }
    }
    std::vector<std::wstring> out;
    for (std::wstring item : items) {
        if (starts_with(lower(item), L"or "))
            item = trim(item.substr(3));
        if (item.empty())
            continue;
        const auto words = std::count(item.begin(), item.end(), L' ') + 1;
        if (item.size() > 30 || words > 4 || has(item, L"=") || has(item, L":"))
            return {};
        if (!is_in(out, item))
            out.push_back(item);
    }
    return out;
}

// "low = ...", "1 = on, 0 = off", "0: ... 1: ...": the word before '=' (or a
// number before ':') that starts a piece of the notes; not a setting of the
// file ("force = Hurricane").
std::vector<std::wstring> named_words(const std::vector<std::wstring>& notes, const std::vector<std::wstring>& keys)
{
    std::vector<std::wstring> out;
    for (const std::wstring& note : notes) {
        for (const std::wstring& piece : pieces(note, L",;")) {
            const auto eq = piece.find(L'=');
            std::wstring word;
            if (eq != std::wstring::npos && eq > 0 && eq + 1 < piece.size()) {
                word = trim(piece.substr(0, eq));
                if (trim(piece.substr(eq + 1)).empty())
                    word.clear();
            } else {
                std::size_t i = 0;
                while (i < piece.size() && iswdigit(piece[i]))
                    ++i;
                if (i > 0 && i < piece.size() && piece[i] == L':')
                    word = piece.substr(0, i);
            }
            if (word.empty() || word.size() > 20 || listed(keys, lower(word)) ||
                std::any_of(word.begin(), word.end(),
                            [](wchar_t c) { return !(iswalnum(c) || c == L'-' || c == L'_'); }))
                continue;
            if (!is_in(out, word))
                out.push_back(word);
        }
    }
    return out;
}

// "0 off, 1 after captured pictures, 2 first": numbers that start a piece of
// the notes, a word after them ("2 to 15" and "3 hours" don't count).
std::vector<std::wstring> numbered_words(const std::wstring& notes)
{
    static const wchar_t* const not_names[] = {
        L"to",    L"or",      L"and",    L"of",     L"in",      L"s",       L"ms",      L"seconds",
        L"second", L"minutes", L"minute", L"hours",  L"hour",    L"days",    L"day",     L"real",
        L"game",  L"percent", L"times",  L"px",     L"pixels",  L"x",       L"buttons", L"keys"};
    std::vector<std::wstring> out;
    for (const std::wstring& piece : pieces(notes, L",;():")) {
        std::size_t i = 0;
        while (i < piece.size() && iswdigit(piece[i]))
            ++i;
        if (i == 0 || i > 2 || i >= piece.size() || piece[i] != L' ')
            continue;
        std::size_t w = i + 1;
        std::wstring word;
        while (w < piece.size() && iswalpha(piece[w]))
            word += piece[w++];
        if (word.empty() || std::any_of(std::begin(not_names), std::end(not_names),
                                        [&](const wchar_t* n) { return lower(word) == n; }))
            continue;
        if (!is_in(out, piece.substr(0, i)))
            out.push_back(piece.substr(0, i));
    }
    return out;
}

// The few values the notes name for a setting whose value is `value`, when
// it is one of them (in the notes' order; numbers in order). `keys`: the
// file's settings, lower case.
std::vector<std::wstring> choices_of(const std::vector<std::wstring>& notes, const std::wstring& value,
                                     const std::vector<std::wstring>& keys)
{
    const std::wstring v = trim(value);
    if (v.empty())
        return {};
    const std::wstring all = paragraph(notes);
    const auto only = [](std::vector<std::wstring> list, bool numbers) {
        list.erase(std::remove_if(list.begin(), list.end(),
                                  [numbers](const std::wstring& s) { return is_number(s) != numbers; }),
                   list.end());
        return list;
    };
    if (!is_number(v)) {
        if (auto list = only(listed_words(all), false); list.size() >= 2 && is_in(list, v))
            return list;
        if (auto list = only(named_words(notes, keys), false); list.size() >= 2 && is_in(list, v))
            return list;
        static const wchar_t* const pairs[][2] = {
            {L"true", L"false"}, {L"on", L"off"}, {L"yes", L"no"}, {L"enabled", L"disabled"}};
        const std::wstring low = lower(v);
        for (const auto& pair : pairs) {
            for (int i = 0; i < 2; ++i) {
                if (low != pair[i])
                    continue;
                // The other word, in the value's case: True / False, ON / OFF.
                std::wstring other = pair[1 - i];
                if (v == upper(v))
                    other = upper(other);
                else if (iswupper(v[0]))
                    other = first_up(other);
                return i == 0 ? std::vector<std::wstring>{v, other} : std::vector<std::wstring>{other, v};
            }
        }
        return {};
    }
    if (has(v, L".") || has(lower(all), L"add up"))
        return {};
    std::vector<std::wstring> list = only(listed_words(all), true);
    if (list.size() < 2 || !is_in(list, v)) {
        list = only(named_words(notes, keys), true);
        for (const std::wstring& n : numbered_words(all)) {
            if (!is_in(list, n))
                list.push_back(n);
        }
    }
    if (list.size() < 2 || !is_in(list, v))
        return {};
    std::sort(list.begin(), list.end(),
              [](const std::wstring& a, const std::wstring& b) { return _wtof(a.c_str()) < _wtof(b.c_str()); });
    return list;
}

// What the notes say a value means: "2 to 6 hours" for "high = 2 to 6
// hours", "clothes" for "1 clothes".
std::wstring meaning_of(const std::vector<std::wstring>& notes, const std::wstring& value)
{
    const std::wstring v = lower(trim(value));
    if (v.empty())
        return {};
    for (const std::wstring& note : notes) {
        for (const std::wstring& piece : pieces(note, L",;()")) {
            const std::wstring p = lower(piece);
            if (!starts_with(p, v))
                continue;
            std::size_t i = v.size();
            if (i < p.size() && ident(p[i]))
                continue;
            while (i < p.size() && p[i] == L' ')
                ++i;
            if (i < p.size() && (p[i] == L'=' || p[i] == L':'))
                ++i;
            std::wstring rest = trim(piece.substr(i));
            while (!rest.empty() && (rest.back() == L'.' || rest.back() == L';' || rest.back() == L','))
                rest.pop_back();
            if (!rest.empty() && rest.size() <= 60)
                return rest;
        }
    }
    return {};
}

struct Range {
    bool has_min = false, has_max = false;
    double min = 0.0, max = 0.0;
    int decimals = 0;
};

// A number written at `at` in `text` (-3, 0.6); `end` is where it ends.
bool number_at(const std::wstring& text, std::size_t at, double& value, std::size_t& end, int& decimals)
{
    std::size_t i = at;
    if (i < text.size() && text[i] == L'-')
        ++i;
    const std::size_t digits = i;
    while (i < text.size() &&
           (iswdigit(text[i]) || (text[i] == L'.' && i + 1 < text.size() && iswdigit(text[i + 1]))))
        ++i;
    if (i == digits)
        return false;
    const std::wstring number = text.substr(at, i - at);
    value = _wtof(number.c_str());
    decimals = decimals_of(number);
    end = i;
    return true;
}

// The number that ends right before `at` in `text`, spaces between.
bool number_before(const std::wstring& text, std::size_t at, double& value, int& decimals)
{
    std::size_t end = at;
    while (end > 0 && text[end - 1] == L' ')
        --end;
    std::size_t begin = end;
    while (begin > 0 && (iswdigit(text[begin - 1]) || text[begin - 1] == L'.' || text[begin - 1] == L'-'))
        --begin;
    std::size_t stop = 0;
    return begin < end && number_at(text, begin, value, stop, decimals) && stop == end;
}

// The range the notes give a number: "0 to 100", "0.6 to 2.0", "up to 2048",
// "between 1 and 5".
Range range_of(const std::wstring& notes)
{
    Range r;
    const std::wstring t = lower(notes);
    for (std::size_t at = t.find(L" to "); at != std::wstring::npos; at = t.find(L" to ", at + 1)) {
        double hi = 0.0, lo = 0.0;
        int hd = 0, ld = 0;
        std::size_t end = 0;
        if (!number_at(t, at + 4, hi, end, hd))
            continue;
        if (number_before(t, at, lo, ld) && lo < hi) {
            r.has_min = r.has_max = true;
            r.min = lo;
            r.max = hi;
            r.decimals = std::max(ld, hd);
            return r;
        }
        if (at >= 2 && t.compare(at - 2, 2, L"up") == 0) {
            r.has_max = true;
            r.max = hi;
            r.decimals = hd;
            return r;
        }
    }
    for (std::size_t at = t.find(L"between "); at != std::wstring::npos; at = t.find(L"between ", at + 1)) {
        double lo = 0.0, hi = 0.0;
        int ld = 0, hd = 0;
        std::size_t end = 0, end2 = 0;
        if (number_at(t, at + 8, lo, end, ld) && t.compare(end, 5, L" and ") == 0 &&
            number_at(t, end + 5, hi, end2, hd) && lo < hi) {
            r.has_min = r.has_max = true;
            r.min = lo;
            r.max = hi;
            r.decimals = std::max(ld, hd);
            return r;
        }
    }
    return r;
}

// The words of `text` (letters and digits), as written.
std::vector<std::wstring> words_of(const std::wstring& text)
{
    std::vector<std::wstring> out;
    std::wstring word;
    for (std::size_t i = 0; i <= text.size(); ++i) {
        if (i < text.size() && iswalnum(text[i])) {
            word += text[i];
            continue;
        }
        if (!word.empty() && !listed(out, word))
            out.push_back(word);
        word.clear();
    }
    return out;
}

KeyStyle key_style(const std::wstring& notes, const std::wstring& value)
{
    KeyStyle s;
    const std::wstring low = lower(notes), v = lower(trim(value));
    s.hex = has(low, L"0x") || has(low, L"hex") || has(low, L"virtual-key") || has(low, L"virtual key") ||
            starts_with(v, L"0x");
    s.combos = has(low, L"ctrl+") || has(low, L"shift+") || has(low, L"alt+") || has(low, L"held together") ||
               (v.size() > 1 && has(v, L"+"));
    s.chars = s.combos || has(low, L"letter") || has(low, L"a to z") || has(low, L"character") ||
              trim(value).size() == 1;
    for (const wchar_t* range : {L"f1 to f", L"f1-f", L"f1 - f"}) {
        const auto at = low.find(range);
        if (at == std::wstring::npos)
            continue;
        const int n = _wtoi(low.c_str() + at + std::wcslen(range));
        s.f_max = std::max(s.f_max, std::clamp(n, 0, 24));
    }
    if (v.size() >= 2 && v.size() <= 3 && v[0] == L'f' && iswdigit(v[1]))
        s.f_max = std::max(s.f_max, 24);
    if (has(low, L"numpad") || starts_with(v, L"numpad"))
        s.numpad = L"NumPad";
    else if (has(low, L"num0") || has(low, L"num1") || has(low, L"num 0") || starts_with(v, L"num"))
        s.numpad = L"Num";
    s.words = words_of(notes);
    return s;
}

// A key setting's value: F11, PageUp, NumPad5, Ö, 0x21, Ctrl+Shift+A ...; the
// key, and the keys held with it. False: not a key the page can name.
bool read_key(const std::wstring& text, const std::vector<HKL>& layouts, uint32_t& vk, uint32_t& held)
{
    vk = 0;
    held = 0;
    std::wstring t = trim(text);
    if (t.empty())
        return false;
    // Ctrl+, Shift+, Alt+ before the key (a key of its own named "+" stays).
    for (;;) {
        const auto plus = t.find(L'+');
        if (plus == std::wstring::npos || plus == 0 || plus + 1 >= t.size())
            break;
        const std::wstring mod = lower(trim(t.substr(0, plus)));
        if (mod == L"ctrl" || mod == L"control")
            held |= VISE_KEY_MOD_CTRL;
        else if (mod == L"shift")
            held |= VISE_KEY_MOD_SHIFT;
        else if (mod == L"alt")
            held |= VISE_KEY_MOD_ALT;
        else
            break;
        t = trim(t.substr(plus + 1));
    }
    if (const uint32_t k = key_code(t, layouts)) {
        vk = k;
        return true;
    }
    const std::wstring n = lower(t);
    if (n.size() >= 2 && n.size() <= 3 && n[0] == L'f' && iswdigit(n[1])) {
        const int f = _wtoi(n.c_str() + 1);
        if (f >= 1 && f <= 24)
            vk = VK_F1 + static_cast<uint32_t>(f - 1);
    } else if (n.size() == 7 && starts_with(n, L"numpad") && iswdigit(n[6])) {
        vk = VK_NUMPAD0 + static_cast<uint32_t>(n[6] - L'0');
    } else if (starts_with(n, L"0x") && n.size() > 2 && n.size() <= 4) {
        const unsigned long code = std::wcstoul(n.c_str() + 2, nullptr, 16);
        if (code > 0 && code < 0xFF)
            vk = static_cast<uint32_t>(code);
    } else {
        static const struct {
            const wchar_t* name;
            uint32_t vk;
        } named[] = {{L"insert", VK_INSERT},     {L"ins", VK_INSERT},     {L"pause", VK_PAUSE},
                     {L"scrolllock", VK_SCROLL}, {L"scroll", VK_SCROLL},  {L"del", VK_DELETE},
                     {L"prior", VK_PRIOR},       {L"next", VK_NEXT},      {L"space", VK_SPACE},
                     {L"tab", VK_TAB},           {L"enter", VK_RETURN},   {L"backspace", VK_BACK},
                     {L"esc", VK_ESCAPE},        {L"escape", VK_ESCAPE}};
        for (const auto& k : named) {
            if (n == k.name)
                vk = k.vk;
        }
    }
    return vk != 0;
}

// A key and the keys held with it, as the page names them: Ctrl+Shift+A.
std::string combo_cap(uint32_t vk, uint32_t held, const std::vector<HKL>& layouts)
{
    std::string out;
    if (held & VISE_KEY_MOD_CTRL)
        out += "Ctrl+";
    if (held & VISE_KEY_MOD_SHIFT)
        out += "Shift+";
    if (held & VISE_KEY_MOD_ALT)
        out += "Alt+";
    return out + key_cap(vk, layouts);
}

// ----------------------------------------------------- a mod's rows ----

// A setting's notes as the page shows them: a capital first, unless they
// start with a setting's name as written ("copy_any_sex=1 (experimental)
// ..."); no ';' or ',' at the end.
std::wstring about_text(const std::wstring& notes)
{
    std::wstring t = trim(notes);
    while (!t.empty() && (t.back() == L';' || t.back() == L','))
        t.pop_back();
    std::size_t i = 0;
    while (i < t.size() && ident(t[i]))
        ++i;
    return t.substr(0, i).find(L'_') != std::wstring::npos ? t : first_up(t);
}

// `text` ending as a sentence, so another can follow it.
std::string sentence(std::string text)
{
    while (!text.empty() && text.back() == ' ')
        text.pop_back();
    if (!text.empty() && !std::strchr(".!?:", text.back()))
        text += '.';
    return text;
}

// A setting of a mod's settings file as a row: a key, one of a few values, a
// number, or text the page can't change. `keys`: the file's settings, lower
// case.
Row row_of(const Entry& e, const std::vector<std::wstring>& keys, const std::vector<HKL>& layouts)
{
    Row r;
    r.section = e.section;
    r.id = e.key;
    r.text = e.value;
    r.label = label_of(e.key);
    r.notes = e.notes;
    const std::wstring para = paragraph(e.notes);
    r.about = utf8(about_text(para));
    const std::wstring v = trim(e.value);
    if (key_setting(e.key)) {
        r.kind = Row::kKey;
        r.style = key_style(e.block.empty() ? para : e.block, v);
        read_key(v, layouts, r.vk, r.held);
        return r;
    }
    if (auto choices = choices_of(e.notes, v, keys); choices.size() >= 2) {
        r.kind = Row::kChoice;
        r.choices = std::move(choices);
        return r;
    }
    if (is_number(v)) {
        const Range range = range_of(para);
        if (!range.has_min && !range.has_max && (v == L"0" || v == L"1") && !has(lower(para), L"add up")) {
            r.kind = Row::kChoice;
            r.choices = {L"0", L"1"};
            return r;
        }
        r.kind = Row::kNumber;
        const double now = _wtof(v.c_str());
        r.decimals = std::max(decimals_of(v), range.decimals);
        if (r.decimals > 0) {
            r.step = std::pow(10.0, -r.decimals);
        } else {
            const double size = std::max(std::fabs(now), range.has_max ? std::fabs(range.max) : 0.0);
            r.step = size >= 5000 ? 100.0 : size >= 500 ? 10.0 : 1.0;
        }
        r.has_min = range.has_min;
        r.min = range.min;
        r.has_max = range.has_max;
        r.max = range.max;
        if (!r.has_min && now >= 0.0) {
            r.has_min = true;
            r.min = 0.0;
        }
        return r;
    }
    r.kind = Row::kText;
    return r;
}

bool selectable(const Row& r)
{
    return r.kind != Row::kHeading;
}

bool has_rows(const ModRow& m)
{
    return std::any_of(m.rows.begin(), m.rows.end(), selectable);
}

// Where the copy of a settings file is kept: its name, and a short sum of its
// full path (two mods' config.ini apart).
std::wstring backup_path(const Env& env, const std::wstring& file)
{
    uint32_t hash = 2166136261u;
    for (wchar_t c : lower(file))
        hash = (hash ^ static_cast<uint32_t>(c)) * 16777619u;
    wchar_t tail[16];
    std::swprintf(tail, 16, L"-%08x", hash);
    return env.backups + L"\\" + leaf(file) + tail;
}

bool backed_up(const Env& env, const std::wstring& file)
{
    return !env.backups.empty() && !file.empty() && env.backed_up && listed(*env.backed_up, lower(file));
}

// --------------------------------------------- Street Scene's settings ----
//
// Street Scene (a VISE script) kept its settings in VISE's storage of its
// phone app's script, street_scene_settings.luau: a JSON object, "set_" and
// a name its race script's street_race:settings event gives, each a number
// (one of a few choices, counted from 1) or true / false. The page keeps
// them there and sends them on that event (top of this file).

using JsonMembers = std::vector<std::pair<std::string, std::string>>;

// A JSON string's text, from its quotes as written. Nothing: it isn't one.
std::optional<std::string> json_text(const std::string& raw)
{
    if (raw.size() < 2 || raw.front() != '"' || raw.back() != '"')
        return std::nullopt;
    std::string out;
    const auto put = [&](uint32_t c) {
        if (c < 0x80) {
            out += static_cast<char>(c);
        } else if (c < 0x800) {
            out += static_cast<char>(0xC0 | (c >> 6));
            out += static_cast<char>(0x80 | (c & 0x3F));
        } else if (c < 0x10000) {
            out += static_cast<char>(0xE0 | (c >> 12));
            out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (c & 0x3F));
        } else {
            out += static_cast<char>(0xF0 | (c >> 18));
            out += static_cast<char>(0x80 | ((c >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (c & 0x3F));
        }
    };
    const auto hex4 = [&](std::size_t at, uint32_t& v) {
        if (at + 4 > raw.size() - 1)
            return false;
        v = 0;
        for (std::size_t k = at; k < at + 4; ++k) {
            const char h = raw[k];
            v = v * 16 + static_cast<uint32_t>(h >= '0' && h <= '9'   ? h - '0'
                                               : h >= 'a' && h <= 'f' ? h - 'a' + 10
                                               : h >= 'A' && h <= 'F' ? h - 'A' + 10
                                                                      : 99);
            if (v >= 0x10000)
                return false;
        }
        return true;
    };
    for (std::size_t i = 1; i + 1 < raw.size(); ++i) {
        const char c = raw[i];
        if (c == '"')
            return std::nullopt;
        if (c != '\\') {
            out += c;
            continue;
        }
        if (++i + 1 >= raw.size() + 0 && i >= raw.size() - 1)
            return std::nullopt;
        switch (raw[i]) {
        case '"': out += '"'; break;
        case '\\': out += '\\'; break;
        case '/': out += '/'; break;
        case 'b': out += '\b'; break;
        case 'f': out += '\f'; break;
        case 'n': out += '\n'; break;
        case 'r': out += '\r'; break;
        case 't': out += '\t'; break;
        case 'u': {
            uint32_t v = 0;
            if (!hex4(i + 1, v))
                return std::nullopt;
            i += 4;
            if (v >= 0xD800 && v < 0xDC00 && i + 6 < raw.size() && raw[i + 1] == '\\' && raw[i + 2] == 'u') {
                uint32_t low = 0;
                if (hex4(i + 3, low) && low >= 0xDC00 && low < 0xE000) {
                    v = 0x10000 + ((v - 0xD800) << 10) + (low - 0xDC00);
                    i += 6;
                }
            }
            put(v);
            break;
        }
        default: return std::nullopt;
        }
    }
    return out;
}

// A JSON number's value. Nothing: it isn't one.
std::optional<double> json_number(const std::string& raw)
{
    if (raw.empty() || !(raw[0] == '-' || (raw[0] >= '0' && raw[0] <= '9')))
        return std::nullopt;
    char* end = nullptr;
    const double v = std::strtod(raw.c_str(), &end);
    if (end != raw.c_str() + raw.size() || !std::isfinite(v))
        return std::nullopt;
    return v;
}

// A JSON object's members as written: each name, and its value's text (a
// string with its quotes, a number, true, false, null, an object, a list).
// Nothing: the text isn't one object.
std::optional<JsonMembers> json_members(const std::string& text)
{
    std::size_t i = starts_with_bom(text) ? 3 : 0;
    const auto space = [&] {
        while (i < text.size() && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n'))
            ++i;
    };
    // Past the string whose quote is at `at`; npos: it doesn't end.
    const auto past_string = [&](std::size_t at) -> std::size_t {
        for (std::size_t j = at + 1; j < text.size(); ++j) {
            if (text[j] == '\\')
                ++j;
            else if (text[j] == '"')
                return j + 1;
        }
        return std::string::npos;
    };
    space();
    if (i >= text.size() || text[i] != '{')
        return std::nullopt;
    ++i;
    JsonMembers out;
    space();
    bool closed = i < text.size() && text[i] == '}';
    if (closed)
        ++i;
    while (!closed) {
        space();
        if (i >= text.size() || text[i] != '"')
            return std::nullopt;
        const std::size_t name_end = past_string(i);
        if (name_end == std::string::npos)
            return std::nullopt;
        const auto name = json_text(text.substr(i, name_end - i));
        if (!name)
            return std::nullopt;
        i = name_end;
        space();
        if (i >= text.size() || text[i] != ':')
            return std::nullopt;
        ++i;
        space();
        const std::size_t start = i;
        if (i < text.size() && text[i] == '"') {
            i = past_string(i);
            if (i == std::string::npos)
                return std::nullopt;
        } else if (i < text.size() && (text[i] == '{' || text[i] == '[')) {
            int depth = 0;
            while (i < text.size()) {
                const char c = text[i];
                if (c == '"') {
                    i = past_string(i);
                    if (i == std::string::npos)
                        return std::nullopt;
                    continue;
                }
                if (c == '{' || c == '[')
                    ++depth;
                else if ((c == '}' || c == ']') && --depth == 0) {
                    ++i;
                    break;
                }
                ++i;
            }
            if (depth != 0)
                return std::nullopt;
        } else {
            while (i < text.size() && text[i] != ',' && text[i] != '}' && text[i] != ']' && text[i] != ' ' &&
                   text[i] != '\t' && text[i] != '\r' && text[i] != '\n')
                ++i;
        }
        if (i == start)
            return std::nullopt;
        out.emplace_back(*name, text.substr(start, i - start));
        space();
        if (i < text.size() && text[i] == ',') {
            ++i;
            continue;
        }
        if (i >= text.size() || text[i] != '}')
            return std::nullopt;
        ++i;
        closed = true;
    }
    space();
    if (i != text.size())
        return std::nullopt;
    return out;
}

// Members back as a JSON object, as VISE writes its storage (no spaces).
std::string json_object_text(const JsonMembers& members)
{
    std::string out = "{";
    for (const auto& [name, raw] : members) {
        if (out.size() > 1)
            out += ',';
        out += '"';
        for (const char c : name) {
            if (c == '"' || c == '\\')
                out += '\\';
            out += c;
        }
        out += "\":" + raw;
    }
    return out + "}";
}

const std::string* member(const JsonMembers& members, const std::string& name)
{
    for (const auto& m : members) {
        if (m.first == name)
            return &m.second;
    }
    return nullptr;
}

// Street Scene's settings, as its phone app showed them: each one's name in
// the race script's event (and "set_" before it in the file), its choices
// ('|' between; none: on or off), the one it has without the file saying
// (counted from 1; 1 = on), and a heading above it.
struct StreetSetting {
    const char* name;
    const char* label;
    const char* heading;
    const char* choices;
    int fallback;
    const char* about;
};

const StreetSetting kStreet[] = {
    {"spots", "Race Spots", "Race Spots", "Off|Rare|Normal|Often", 3,
     "How often a street race starts somewhere near you. At night they come more often."},
    {"rivals", "Rivals", nullptr, "1|Up to 2|Up to 3", 3,
     "How many rivals at a race spot or when you call for a race."},
    {"accept", "Drivers Accept", "Racing", "Rarely|Sometimes|Often|Always", 2,
     "How often a driver you honk at takes the race. Same-class cars say yes more often."},
    {"cops", "Cops", nullptr, "Off|Low|Normal|High", 3,
     "The chance the cops notice a race and you get a wanted level."},
    {"rubber", "Rubber Banding", nullptr, nullptr, 1,
     "Rivals slow down when far ahead of you and speed up when behind."},
    {"sound", "Sounds", nullptr, "Off|Quiet|Normal|Loud|Max", 3,
     "How loud the countdown, race spot chime and win / lose sounds are."},
};

constexpr char kStreetApp[] = "street_scene_settings.luau";   // the phone app's script
constexpr char kStreetAppNote[] = "Its settings are on the phone: the Street Scene app on the home screen.";

std::wstring street_file(const std::wstring& scripts)
{
    return scripts + L"\\.data\\street_scene_settings.json";
}

std::vector<std::wstring> street_choices(const StreetSetting& s)
{
    if (!s.choices)
        return {L"0", L"1"};
    std::vector<std::wstring> out;
    std::string part;
    for (const char* c = s.choices;; ++c) {
        if (*c == '|' || *c == '\0') {
            out.push_back(from_utf8(part));
            part.clear();
            if (*c == '\0')
                break;
        } else {
            part += *c;
        }
    }
    return out;
}

// What the file says of `s`: its choice (from 1), or 1 / 0 for on / off.
int street_value(const JsonMembers& members, const StreetSetting& s)
{
    const std::string* raw = member(members, std::string("set_") + s.name);
    if (!s.choices)   // on unless it's false (the phone app's way)
        return raw && *raw == "false" ? 0 : raw ? 1 : s.fallback;
    const int count = static_cast<int>(street_choices(s).size());
    const auto v = raw ? json_number(*raw) : std::nullopt;
    if (v && *v == std::floor(*v) && *v >= 1 && *v <= count)
        return static_cast<int>(*v);
    return s.fallback;
}

// The race script's street_race:settings payload, from the file's text (its
// defaults for what it doesn't say, or for a file that isn't JSON).
std::string street_payload(const std::string& file_text)
{
    const JsonMembers members = json_members(file_text).value_or(JsonMembers{});
    std::string out = "{";
    for (const StreetSetting& s : kStreet) {
        const int v = street_value(members, s);
        out += (out.size() > 1 ? ",\"" : "\"") + std::string(s.name) +
               "\":" + (s.choices ? std::to_string(v) : std::string(v ? "true" : "false"));
    }
    return out + "}";
}

// The Rep and Next rows' text, from the race script's street_race:rep
// payload, as its phone app wrote them. Empty: it isn't one.
std::pair<std::string, std::string> street_rep_texts(const std::string& payload)
{
    const auto members = json_members(payload);
    if (!members)
        return {};
    std::string tier = "?", next_name;
    double rep = 0.0, next_at = 0.0;
    bool boss = false;
    for (const auto& [name, raw] : *members) {
        if (name == "tier")
            tier = json_text(raw).value_or(raw);
        else if (name == "rep")
            rep = json_number(raw).value_or(0.0);
        else if (name == "boss")
            boss = raw == "true";
        else if (name == "next_name")
            next_name = json_text(raw).value_or("");
        else if (name == "next_at")
            next_at = json_number(raw).value_or(0.0);
    }
    const std::string rep_text = tier + "  (" + std::to_string(std::llround(rep)) + ")";
    const std::string next_text = boss                ? std::string("A boss racer wants you")
                                  : !next_name.empty() ? next_name + " at " + std::to_string(std::llround(next_at))
                                                       : std::string("Top tier");
    return {rep_text, next_text};
}

// A mod's settings file as the page has it now: as changed here, else as
// found; none: there is none (yet).
std::optional<std::string> settings_text(const ModRow& m)
{
    return m.draft ? m.draft : m.disk;
}

// Whether the page changed the mod's settings (not saved yet).
bool settings_changed(const ModRow& m)
{
    return m.draft && (!m.disk || *m.draft != *m.disk);
}

// Street Scene's rows: its rep, its settings and how to race, as its phone
// app had them, then Undo changes (once changed). Call for a Race is a tile
// on the phone's home (3.3.0), not a row here.
void street_rows(ModRow& m, const Env& env)
{
    m.rows.clear();
    m.takes = Takes::kOnResume;
    JsonMembers members;
    if (const auto bytes = settings_text(m)) {
        if (auto parsed = json_members(*bytes))
            members = std::move(*parsed);
        else if (env.log && !m.draft)
            env.log("Street Scene: '" + utf8(m.file) + "' isn't the JSON it should be; the page shows its settings' "
                    "defaults");
    }
    const auto heading = [&](const char* label) {
        Row h;
        h.kind = Row::kHeading;
        h.label = label;
        m.rows.push_back(std::move(h));
    };
    const auto info = [&](const char* label, const std::string& text, const char* about) {
        Row r;
        r.kind = Row::kInfo;
        r.label = label;
        r.text = from_utf8(text);
        r.about = about;
        m.rows.push_back(std::move(r));
    };
    const auto rep = env.street_rep ? env.street_rep() : std::pair<std::string, std::string>{};
    heading("Street Rep");
    info("Rep", rep.first.empty() ? "-" : rep.first, "Win races to earn rep. Losing costs a little.");
    info("Next", rep.second.empty() ? "-" : rep.second,
         "Each tier brings quicker rivals. At the top, a boss racer shows up every few wins.");
    for (const StreetSetting& s : kStreet) {
        if (s.heading)
            heading(s.heading);
        Row r;
        r.kind = Row::kChoice;
        r.id = from_utf8(std::string("set_") + s.name);
        r.label = s.label;
        r.about = s.about;
        r.choices = street_choices(s);
        const int v = street_value(members, s);
        r.text = s.choices ? r.choices[static_cast<std::size_t>(v - 1)] : std::wstring(v ? L"1" : L"0");
        m.rows.push_back(std::move(r));
    }
    heading("How To Race");
    info("Honk Races", "", "Pull up next to a car and hold the horn. With no waypoint, you pick who sets the finish.");
    info("Race Spots", "",
         "A pop-up and a map dot show where a race is starting. Drive there and pull up next to the rival.");
    info("Car Meets", "",
         "Now and then your phone pings about a car meet and it shows on the map. Stop next to a parked car in your "
         "own car to race it.");
    if (backed_up(env, m.file)) {
        Row u;
        u.kind = Row::kUndo;
        u.label = "Undo changes";
        m.rows.push_back(std::move(u));
    }
}

// The rows of `m`: modsettings.ini's keys first, then the rest of its
// settings file (a heading for each [section]), then Restore default keys
// (modsettings.ini's) and Undo changes (once the page changed the file).
void build_rows(ModRow& m, const Env& env)
{
    if (m.street) {
        street_rows(m, env);
        return;
    }
    m.rows.clear();
    const std::optional<std::string> bytes = settings_text(m);
    const IniFile ini = bytes ? read_ini(*bytes, leaf(m.file)) : IniFile{};
    m.takes = bytes ? takes_of(ini.comments) : Takes::kUnknown;
    std::vector<std::wstring> keys;
    for (const Entry& e : ini.entries)
        keys.push_back(lower(trim(e.key)));
    std::vector<std::wstring> shown_keys;   // modsettings.ini's (lower case)
    for (const KeyInfo& ki : m.declared) {
        Row r;
        r.kind = Row::kKey;
        r.declared = true;
        r.id = from_utf8(ki.id);
        r.label = ki.name;
        r.about = ki.about;
        r.default_text = ki.default_text;
        r.default_vk = key_code(ki.default_text, env.layouts);
        r.text = ki.default_text;
        for (const Entry& e : ini.entries) {
            if (same_word(e.key, r.id))
                r.text = e.value;
        }
        r.vk = key_code(r.text, env.layouts);
        for (const auto& name : ki.refuse) {
            if (const uint32_t vk = key_code(name, env.layouts))
                r.refuse.push_back(vk);
        }
        r.alone = ki.alone;
        shown_keys.push_back(lower(r.id));
        m.rows.push_back(std::move(r));
    }
    std::wstring section = L"\x01";   // none shown yet
    bool heading = m.rows.empty();    // the settings below have a heading (or need none)
    for (const Entry& e : ini.entries) {
        if (listed(shown_keys, lower(trim(e.key))))
            continue;
        if (lower(e.section) != lower(section)) {
            section = e.section;
            if (!e.section.empty()) {
                Row h;
                h.kind = Row::kHeading;
                h.label = label_of(e.section);
                m.rows.push_back(std::move(h));
                heading = true;
            }
        }
        if (!heading) {
            // After modsettings.ini's keys: the rest of the file under a heading.
            Row h;
            h.kind = Row::kHeading;
            h.label = "More settings";
            m.rows.push_back(std::move(h));
            heading = true;
        }
        m.rows.push_back(row_of(e, keys, env.layouts));
    }
    // A heading with no setting under it goes.
    for (std::size_t i = m.rows.size(); i-- > 0;) {
        if (m.rows[i].kind == Row::kHeading && (i + 1 == m.rows.size() || m.rows[i + 1].kind == Row::kHeading))
            m.rows.erase(m.rows.begin() + static_cast<std::ptrdiff_t>(i));
    }
    if (!m.declared.empty()) {
        Row d;
        d.kind = Row::kDefaults;
        d.label = "Restore default keys";
        m.rows.push_back(std::move(d));
    }
    if (backed_up(env, m.file)) {
        Row u;
        u.kind = Row::kUndo;
        u.label = "Undo changes";
        m.rows.push_back(std::move(u));
    }
}

// Reads the mod's settings file as it is now, and its rows from it (what was
// changed here is dropped).
void load_settings(ModRow& m, const Env& env)
{
    m.disk = m.file.empty() || !env.read ? std::nullopt : env.read(m.file);
    m.draft.reset();
    m.edits.clear();
    build_rows(m, env);
}

// ------------------------------------------------- finding the mods ----
//
// Each time the page opens, every mod there is, turned on or off: VODKA's
// (the .dll and .asi files in the mods folder and in the mods folder beside
// vodka.exe; one file of a name), VISE's plugins (plugins\*.asi, not VISE's
// own nor this one) and VISE's scripts (scripts\*.luau; a script whose name
// starts with a mod's is that mod's, as phone_kit_runtime is Phone Kit's). A
// plugin that is a mod's helper (kParts: ViceLivingLink.asi is ViceLiving's)
// is that mod's too (3.5.3).
// Turned off: X.dll.disabled (or .off) beside them, or plugins\.disabled\X.asi
// and scripts\.disabled\X.luau. A mod's Phone Kit apps (scripts\phone_kit\
// apps: an app whose app.json names a file in the mod's folder, mods\<name>\
// or plugins\<name>\) are its files too. Whether the game has each loaded;
// why VISE didn't load one, from its
// log. A mod's settings file: the one its modsettings.ini names, else
// <name>.ini (or .toml) beside it, in a folder of its name there, in the mods
// folder, in VODKA's data folder (LARP_DATA_DIR, which the launcher sets:
// Achievements keeps achievements\config.ini there then), in the larp folder
// (%LOCALAPPDATA%\larp\achievements: its place without LARP_DATA_DIR), or
// in the folder above the mods folder.

struct Places {
    std::wstring user_mods;              // the mods folder: LARP_MODS_DIR, or %LOCALAPPDATA%\larp\mods
    std::wstring runner_mods;            // the mods folder beside vodka.exe
    std::wstring plugins;                // VISE's plugins folder
    std::wstring scripts;                // VISE's scripts folder
    std::wstring self;                   // this plugin's file name (left out)
    std::vector<std::wstring> vise_own;  // VISE's own plugins' file names, lower case (left out)
    std::string vise_log;                // VISE's log, as far as it was read
    // Folders where a mod keeps a folder of its name with its settings, apart
    // from the mods folders (settings_homes: VODKA's data folder, the larp
    // folder). 3.3.0: the mods folder the launcher hands over can be the one
    // beside vodka.exe, with no larp folder above it.
    std::vector<std::wstring> homes;
    // Files the page turned on or off while the game runs (lower case, where
    // they are with the mod on): the game has them as it started.
    std::vector<std::wstring> turned;
};

// The folder a turned-off file goes into (VISE's plugins and scripts), and
// what a turned-off file's name ends with (VODKA's mods).
constexpr wchar_t kParkFolder[] = L".disabled";
constexpr wchar_t kParkSuffix[] = L".disabled";

// What the page says of the mods it knows: their names, what they are, where
// else their settings are, their GitHub page, the mod they need.
struct Known {
    const wchar_t* key;   // match_name of its file's name
    const char* name;
    const char* about;
    const char* note;
    const char* link;
    const char* needs;
    // match_name of a file of the mod's own with which it doesn't need that
    // one (3.5.3).
    const wchar_t* needless = nullptr;
};

const Known kKnown[] = {
    {L"achievements", "Achievements", "Achievements to unlock, with a toast for each and a list of them all.",
     "Its list has these settings too: open the list, then Settings.", "github.com/Sumo1433/SumoNoir-Achievements",
     nullptr},
    {L"framedvi", "FramedVI",
     "Your camera photos as the phone's wallpaper, and a lock screen with the game's time, the weather and the "
     "phone's reminders.",
     nullptr, "github.com/jazzuui/FramedVI", nullptr},
    {L"modmee", "ModMee", "Gives Lucia the look of another person, picked in its editor.", nullptr,
     "github.com/Modmee/modmee-character-editor", nullptr},
    {L"phonekit", "Phone Kit", "Lets mods add apps of their own to the phone.", nullptr,
     "github.com/dazacode/phone-kit", nullptr},
    {L"streetscene", "Street Scene", "Street races against rivals in free roam.", nullptr,
     "github.com/null-pointer-it/vise-street-scene", nullptr},
    {L"variableweather", "VarIable Weather Everywhere",
     "Spells of clouds, rain, thunder and storms between the game's own weather.", nullptr,
     "github.com/Adstar123/VarIable-Weather-Everywhere", nullptr},
    {L"vipresence", "VI-Presence", "Shows what you're doing in the game on your Discord profile.", nullptr,
     "github.com/IkBrian/VI-Presence", nullptr},
    {L"viradio", "vi_radio", "A radio station of its own, playing Spotify or your own music.", nullptr,
     "github.com/c4k3ss/GTA-VI-Spotify-Radio", nullptr},
    {L"viceliving", "ViceLiving", "Homes, businesses, cars and furniture to buy through its apps on the phone.",
     nullptr, "github.com/pictoe/vice-living", "Phone Kit", L"vicelivingphone"},   // 1.16 on: a phone of its own
    {L"viceunbound", "ViceUnbound", "No altitude limit and no map limit.", nullptr,
     "github.com/paulohenriquekavasouza/viceunbound", nullptr},
};

const Known* known(const std::wstring& key)
{
    for (const Known& k : kKnown) {
        if (key == k.key)
            return &k;
    }
    return nullptr;
}

// Plugins that are part of another mod: a helper the mod puts beside its own
// plugin (3.5.3). Its files too: one row, one switch for them all.
struct KnownPart {
    const wchar_t* key;     // match_name of the helper's file's name
    const wchar_t* owner;   // the mod's key
};

const KnownPart kParts[] = {
    // Its side of VISE's events (1.13 on), and its phone's program (1.16 on).
    {L"vicelivinglink", L"viceliving"},
};

// The key of the mod the plugin `key` is a helper of; nullptr: a mod of its own.
const wchar_t* part_of(const std::wstring& key)
{
    for (const KnownPart& p : kParts) {
        if (key == p.key)
            return p.owner;
    }
    return nullptr;
}

// Releases of mods that say their version nowhere the page can read it: the
// size of the mod's file in a release, and the release's version.
struct KnownRelease {
    const wchar_t* key;
    uint64_t size;
    const char* version;
};

const KnownRelease kReleases[] = {
    {L"achievements", 2665472, "3.2.0"},   {L"streetscene", 170816, "1.3.0"},
    {L"variableweather", 360960, "0.1.1"}, {L"variableweather", 405504, "0.2.2"},
    {L"variableweather", 413696, "0.2.3"}, {L"viceliving", 1227776, "1.9.2"},
    {L"viceliving", 2373120, "1.13"},      {L"viceliving", 2729472, "1.17"},
    {L"viceunbound", 138240, "1.0.0"},     {L"viceunbound", 141824, "1.0.1"},
    {L"vipresence", 189952, "1.0.0"},      {L"vipresence", 188416, "1.1.0"},
    {L"vipresence", 189440, "1.2.0"},      {L"vipresence", 218112, "1.3.0"},
    {L"vipresence", 244224, "1.4.0"},      {L"viradio", 1083904, "0.3.2"},
    {L"viradio", 1144320, "0.3.3"},
};

// A file's name without its folder or its last extension.
std::wstring stem_of(const std::wstring& path)
{
    const std::wstring name = leaf(path);
    const auto dot = name.rfind(L'.');
    return dot == std::wstring::npos || dot == 0 ? name : name.substr(0, dot);
}

// A name for a mod the page doesn't know: its file's, my_mod as "My mod", napping as "Napping".
std::string name_of(const std::wstring& stem)
{
    if (stem == lower(stem)) {
        std::wstring out;
        for (wchar_t c : stem)
            out += c == L'_' || c == L'-' ? L' ' : c;
        return utf8(first_up(trim(out)));
    }
    return utf8(stem);
}

// VISE's own plugins (vise-bundle.json's bundled_plugins), file names in
// lower case, with the ones VISE 0.7.0 comes with.
std::vector<std::wstring> vise_own_plugins(const std::optional<std::string>& bundle)
{
    std::vector<std::wstring> out = {L"vise-luau.asi", L"vise-menu.asi", L"vise-mnk.asi", L"vise-vfs.asi",
                                     L"vise-console.asi", L"hello.asi"};
    if (!bundle)
        return out;
    const std::string& text = *bundle;
    const auto at = text.find("\"bundled_plugins\"");
    if (at == std::string::npos)
        return out;
    const auto open = text.find('[', at), close = text.find(']', at);
    if (open == std::string::npos || close == std::string::npos || close < open)
        return out;
    for (std::size_t q = text.find('"', open); q != std::string::npos && q < close; q = text.find('"', q + 1)) {
        const auto end = text.find('"', q + 1);
        if (end == std::string::npos || end > close)
            break;
        const std::wstring name = lower(leaf(from_utf8(text.substr(q + 1, end - q - 1))));
        if (!name.empty() && !listed(out, name))
            out.push_back(name);
        q = end;
    }
    return out;
}

// Why VISE didn't load the plugin `file`, as its log says (the last warning
// or error that names it); empty: the log doesn't say.
std::string plugin_reason(const std::string& log, const std::wstring& file)
{
    const std::string name = lower_ascii("plugin '" + utf8(file) + "'");
    std::string why;
    std::size_t start = 0;
    while (start < log.size()) {
        auto end = log.find('\n', start);
        if (end == std::string::npos)
            end = log.size();
        const std::string line = log.substr(start, end - start);
        start = end + 1;
        if (line.find("[ERROR]") == std::string::npos && line.find("[WARN]") == std::string::npos)
            continue;
        const auto at = lower_ascii(line).find(name);
        if (at == std::string::npos)
            continue;
        why = line.substr(at + name.size());
        while (!why.empty() && (why.back() == '\r' || why.back() == ' ' || why.back() == '.'))
            why.pop_back();
        while (!why.empty() && why.front() == ' ')
            why.erase(0, 1);
    }
    return why;
}

// Where mods keep a folder of their name with their settings, apart from the
// mods folders: VODKA's data folder while LARP_DATA_DIR is set (the launcher
// sets it; Achievements keeps its config.ini in <data>\achievements then),
// then the larp folder (%LOCALAPPDATA%\larp: Achievements' place without
// LARP_DATA_DIR).
std::vector<std::wstring> settings_homes()
{
    std::vector<std::wstring> homes;
    std::wstring data = env_var(L"LARP_DATA_DIR");
    while (!data.empty() && (data.back() == L'\\' || data.back() == L'/'))
        data.pop_back();
    if (!data.empty())
        homes.push_back(data);
    const auto local = env_var(L"LOCALAPPDATA");
    if (!local.empty())
        homes.push_back(local + L"\\larp");
    return homes;
}

// The settings file of the mod `path` (where its file is with it turned on);
// empty: none found.
std::wstring settings_file(const std::wstring& path, const Places& at, const Env& env)
{
    const std::wstring dir = parent(path), stem = stem_of(path);
    std::vector<std::wstring> tries = {dir + L"\\" + stem + L".ini", dir + L"\\" + stem + L".toml"};
    const auto folder = [&](const std::wstring& base) {
        if (base.empty())
            return;
        for (const std::wstring& name : {stem + L".ini", std::wstring(L"config.ini"), std::wstring(L"settings.ini")})
            tries.push_back(base + L"\\" + stem + L"\\" + name);
    };
    folder(dir);
    if (!at.user_mods.empty() && lower(at.user_mods) != lower(dir))
        folder(at.user_mods);
    for (const std::wstring& home : at.homes)
        folder(home);
    if (!at.user_mods.empty())
        folder(parent(at.user_mods));
    for (const std::wstring& t : tries) {
        if (!env.read(t))
            continue;
        // Its name as its folder has it (config.ini, not Config.ini).
        if (env.list) {
            for (const auto& [name, is_folder] : env.list(parent(t))) {
                if (!is_folder && lower(name) == lower(leaf(t)))
                    return parent(t) + L"\\" + name;
            }
        }
        return t;
    }
    return {};
}

bool runtime_file(const std::wstring& low)
{
    for (const wchar_t* name : {L"xinput1_4.dll", L"vise_core.dll", L"vicehook.dll", L"mfgunlocker.dll"}) {
        if (low == name)
            return true;
    }
    for (const wchar_t* start : {L"nvngx_", L"libxess", L"sl.", L"amd_fidelityfx_"}) {
        if (starts_with(low, start))
            return true;
    }
    return false;
}

// ------------------------------------------------------- its version ----

bool digit(char c)
{
    return c >= '0' && c <= '9';
}

bool alnum(char c)
{
    return digit(c) || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

// A version written at `at` ("1.2.3", "v0.37.1" without its v), with at least
// `dots` dots; empty: none.
std::string version_at(const std::string& text, std::size_t at, int dots)
{
    std::size_t i = at;
    if (i < text.size() && (text[i] == 'v' || text[i] == 'V'))
        ++i;
    const std::size_t start = i;
    int seen = 0;
    while (i < text.size()) {
        if (digit(text[i])) {
            ++i;
        } else if (text[i] == '.' && i > start && digit(text[i - 1]) && i + 1 < text.size() && digit(text[i + 1])) {
            ++seen;
            ++i;
        } else {
            break;
        }
    }
    if (seen < dots || i == start || (i < text.size() && alnum(text[i])) || (start > 0 && digit(text[start - 1])))
        return {};
    return text.substr(start, i - start);
}

// The version written after one of `names` in `text` (any case): the name,
// then up to `gap` characters (none a letter or digit, unless `words`: words
// between, "modmee core 0.37.1"), then the version. The first one found, or
// the last (a log: the latest).
std::string version_after(const std::string& text, const std::vector<std::string>& names, std::size_t gap,
                          bool words, bool last, int dots)
{
    const std::string low = lower_ascii(text);
    std::string found;
    for (const std::string& raw : names) {
        const std::string name = lower_ascii(raw);
        if (name.size() < 3)
            continue;
        for (std::size_t at = low.find(name); at != std::string::npos; at = low.find(name, at + 1)) {
            const std::size_t after = at + name.size();
            for (std::size_t g = 0; g <= gap && after + g < low.size(); ++g) {
                const char c = low[after + g];
                if (digit(c) || ((c == 'v') && after + g + 1 < low.size() && digit(low[after + g + 1]))) {
                    const bool spaced = g == 0 || !alnum(low[after + g - 1]);
                    const std::string v = spaced ? version_at(text, after + g, dots) : std::string{};
                    if (!v.empty()) {
                        if (!last)
                            return v;
                        found = v;
                    }
                    break;
                }
                if (c == '\n' || c == '\r' || (!words && alnum(c)) || (words && !alnum(c) && c != ' '))
                    break;
            }
        }
    }
    return found;
}

// A script's VERSION = "0.3.0"; empty: none.
std::string script_version(const std::string& text)
{
    const std::string low = lower_ascii(text);
    for (std::size_t at = low.find("version"); at != std::string::npos; at = low.find("version", at + 1)) {
        if (at > 0 && (alnum(low[at - 1]) || low[at - 1] == '_' || low[at - 1] == '.' || low[at - 1] == '"'))
            continue;
        std::size_t i = at + 7;
        while (i < low.size() && low[i] == ' ')
            ++i;
        if (i >= low.size() || low[i] != '=')
            continue;
        ++i;
        while (i < low.size() && low[i] == ' ')
            ++i;
        if (i >= low.size() || (low[i] != '"' && low[i] != '\''))
            continue;
        const std::string v = version_at(text, i + 1, 1);
        if (!v.empty() && i + 1 + v.size() < text.size() && text[i + 1 + v.size()] == text[i])
            return v;
    }
    return {};
}

// A log's lines about an update check: "up to date (0.3.2; ...", or a newer
// release put in the mod's place: "update: v0.3.3 downloaded" (the file is
// that release from then on; the game loads it at its next start). The last
// of them counts. Empty: none.
std::string update_check_version(const std::string& log)
{
    const std::string low = lower_ascii(log);
    const std::string current = "up to date (", fetched = "update: v", done = " downloaded";
    const auto at_current = low.rfind(current);
    std::size_t at_fetched = std::string::npos;
    std::string v_fetched;
    for (std::size_t from = low.size(); from > 0;) {
        const auto at = low.rfind(fetched, from - 1);
        if (at == std::string::npos)
            break;
        const std::size_t v_at = at + fetched.size() - 1;   // at the v
        const std::string v = version_at(log, v_at, 1);
        if (!v.empty() && low.compare(v_at + 1 + v.size(), done.size(), done) == 0) {
            at_fetched = at;
            v_fetched = v;
            break;
        }
        from = at;
    }
    if (!v_fetched.empty() && (at_current == std::string::npos || at_fetched > at_current))
        return v_fetched;
    return at_current == std::string::npos ? std::string{} : version_at(log, at_current + current.size(), 1);
}

// The mod's version, as far as the page can tell: its own file's version
// resource, a release of it the page knows by its file's size, its scripts'
// VERSION, a version after its name in its file, a version in its log.
// Empty: none of these say. (modsettings.ini's version comes over this one.)
// A known release comes before what the mod says elsewhere, which can be
// older: VarIable Weather 0.2.2 logs 0.1.1, and the script of ViceLiving
// 1.17's phone says 1.16 (3.5.3).
std::string find_version(const ModRow& m, const Env& env)
{
    if (m.files.empty())
        return {};
    const ModFile& own = m.files[0];
    const std::wstring path = own.on ? own.on_path : own.off_path;
    if (m.kind != kViseScript && env.version) {
        if (std::string v = env.version(path); !v.empty())
            return v;
    }
    if (env.size) {
        const uint64_t size = env.size(path);
        for (const KnownRelease& r : kReleases) {
            if (m.key == r.key && size == r.size)
                return r.version;
        }
    }
    for (const ModFile& f : m.files) {
        if (f.folder || lower(f.on_path).find(L".luau") == std::wstring::npos || !env.head)
            continue;
        if (std::string v = script_version(env.head(f.on ? f.on_path : f.off_path, 64 * 1024)); !v.empty())
            return v;
    }
    const std::string stem = utf8(stem_of(own.on_path));
    std::vector<std::string> names = {stem};
    if (!m.name.empty() && lower_ascii(m.name) != lower_ascii(stem))
        names.push_back(m.name);
    if (m.kind != kViseScript && env.head) {
        if (std::string v = version_after(env.head(path, 8u << 20), names, 12, false, false, 2); !v.empty())
            return v;
    }
    if (env.tail) {
        // Its log, beside it with the mod on: the last version it wrote.
        const std::wstring log_path = parent(own.on_path) + L"\\" + stem_of(own.on_path) + L".log";
        if (const std::string log = env.tail(log_path, 512u << 10); !log.empty()) {
            if (std::string v = version_after(log, names, 20, true, true, 1); !v.empty())
                return v;
            if (std::string v = update_check_version(log); !v.empty())
                return v;
        }
    }
    return {};
}

// "github.com/owner/repo" from what a modsettings.ini or the table says:
// with or without https://, a trailing / or .git. Empty: not a GitHub page.
std::string github_page(const std::string& text)
{
    std::string t = utf8(trim(from_utf8(text)));
    for (const char* start : {"https://", "http://"}) {
        if (lower_ascii(t).compare(0, std::strlen(start), start) == 0)
            t = t.substr(std::strlen(start));
    }
    if (lower_ascii(t).compare(0, 4, "www.") == 0)
        t = t.substr(4);
    while (!t.empty() && t.back() == '/')
        t.pop_back();
    if (t.size() > 4 && lower_ascii(t.substr(t.size() - 4)) == ".git")
        t.resize(t.size() - 4);
    if (lower_ascii(t).compare(0, 11, "github.com/") != 0)
        return {};
    const std::string rest = t.substr(11);
    const auto slash = rest.find('/');
    if (slash == std::string::npos || slash == 0 || slash + 1 >= rest.size())
        return {};
    for (char c : rest) {
        if (!(alnum(c) || c == '-' || c == '_' || c == '.' || c == '/'))
            return {};
    }
    return "github.com/" + rest;
}

// Who made the mod: the owner of its GitHub page. Empty: no page.
std::string maker_of(const std::string& link)
{
    if (link.size() <= 11)
        return {};
    const std::string rest = link.substr(11);
    return rest.substr(0, rest.find('/'));
}

// ------------------------------------------------------ the mods there ----

// A file of a mod, found where it is with the mod on (`name` in `folder`).
ModFile file_on(const std::wstring& folder, const std::wstring& name, int kind)
{
    ModFile f;
    f.on = true;
    f.on_path = folder + L"\\" + name;
    f.off_path = kind == kVodkaMod ? f.on_path + kParkSuffix : folder + L"\\" + kParkFolder + L"\\" + name;
    return f;
}

// The name a turned-off file has with its mod on ("X.dll" for "X.dll.off");
// empty: it isn't one.
std::wstring unparked_name(const std::wstring& name)
{
    for (const wchar_t* end : {L".disabled", L".off"}) {
        const std::wstring e = end;
        if (name.size() > e.size() + 1 && ends_with(lower(name), e))
            return name.substr(0, name.size() - e.size());
    }
    return {};
}

// The Phone Kit apps of the mod whose file is `path` (as it is with the mod
// on): apps in scripts\phone_kit\apps (or apps\.disabled) whose app.json
// names a file in the folder of the mod's name: mods\<name>\, or
// plugins\<name>\, where VISE 0.9.1's installer moves the runner's .asi
// mods with their folders (3.2.1). The name must be whole: /mods/Living/
// isn't /mods/LivingRoom/.
std::vector<ModFile> phone_apps(const std::wstring& path, const Places& at, const Env& env)
{
    std::vector<ModFile> out;
    if (at.scripts.empty() || !env.list || !env.read)
        return out;
    const std::string stem = lower_ascii(utf8(stem_of(path)));
    if (stem.size() < 3)
        return out;
    // As app.json writes them: with slashes, or with backslashes (\\ in JSON).
    std::vector<std::string> marks;
    for (const char* folder : {"mods", "plugins"}) {
        marks.push_back(std::string("/") + folder + "/" + stem + "/");
        marks.push_back(std::string("\\\\") + folder + "\\\\" + stem + "\\\\");
    }
    const std::wstring apps = at.scripts + L"\\phone_kit\\apps", parked = apps + L"\\" + kParkFolder;
    for (const bool on : {true, false}) {
        const std::wstring folder = on ? apps : parked;
        for (const auto& [name, is_folder] : env.list(folder)) {
            if (!is_folder || name.empty() || name[0] == L'.')
                continue;
            const auto manifest = env.read(folder + L"\\" + name + L"\\app.json");
            if (!manifest)
                continue;
            const std::string text = lower_ascii(*manifest);
            if (std::none_of(marks.begin(), marks.end(),
                             [&](const std::string& mark) { return text.find(mark) != std::string::npos; }))
                continue;
            ModFile f;
            f.folder = true;
            f.on = on;
            f.on_path = apps + L"\\" + name;
            f.off_path = parked + L"\\" + name;
            if (std::none_of(out.begin(), out.end(), [&](const ModFile& o) { return lower(o.on_path) == lower(f.on_path); }))
                out.push_back(f);
        }
    }
    return out;
}

// Whether `m` has unsaved changes: turned on or off, or its settings.
bool toggle_changed(const ModRow& m)
{
    return m.want_on != m.on;
}

bool changed(const ModRow& m)
{
    return toggle_changed(m) || settings_changed(m);
}

// A mod's group in the list (as its switch is now): turned on, or turned
// off. (3.3.0 had mods with settings apart for a while; the Settings tab under
// a mod's name says it now.)
int group_of(const ModRow& m)
{
    return m.want_on ? 0 : 1;
}

// The page's order, when it opens: the groups in turn, each by name (letters
// and digits only, any case: VI-Presence after ViceUnbound). The groups are
// kept on the mods: while the page is up a mod turned on or off stays where
// it is, and goes to its group the next time the page opens.
void sort_mods(std::vector<ModRow>& mods)
{
    for (ModRow& m : mods)
        m.group = group_of(m);
    std::stable_sort(mods.begin(), mods.end(), [](const ModRow& a, const ModRow& b) {
        if (a.group != b.group)
            return a.group < b.group;
        const std::wstring x = match_name(from_utf8(a.name)), y = match_name(from_utf8(b.name));
        if (x != y)
            return x < y;
        return lower(from_utf8(a.name)) < lower(from_utf8(b.name));
    });
}

// The mods there are, in their groups, by name.
std::vector<ModRow> find_mods(const Places& at, const Env& env)
{
    struct Found {
        ModFile file;
        int kind;
        std::wstring name;   // its file's name with the mod on
    };
    std::vector<Found> found;
    const auto wanted = [](const std::wstring& low, int kind) {
        return kind == kViseScript   ? ends_with(low, L".luau")
               : kind == kVisePlugin ? ends_with(low, L".asi")
                                     : ends_with(low, L".dll") || ends_with(low, L".asi");
    };
    const auto left_out = [&](const std::wstring& low) {
        return low == lower(at.self) || low == L"modsettings.asi" || low == L"managemods.asi" ||
               listed(at.vise_own, low) || runtime_file(low);
    };
    // A folder's mods: in place, then turned off beside them (X.dll.disabled)
    // and in its .disabled folder (VISE's plugins and scripts).
    const auto scan = [&](const std::wstring& folder, int kind) {
        std::vector<Found> out;
        if (folder.empty() || !env.list)
            return out;
        auto entries = env.list(folder);
        std::sort(entries.begin(), entries.end(),
                  [](const auto& a, const auto& b) { return lower(a.first) < lower(b.first); });
        for (const auto& [name, is_folder] : entries) {
            if (is_folder)
                continue;
            const std::wstring low = lower(name);
            if (wanted(low, kind)) {
                if (!left_out(low))
                    out.push_back({file_on(folder, name, kind), kind, name});
                continue;
            }
            const std::wstring base = unparked_name(name);
            if (base.empty() || !wanted(lower(base), kind) || left_out(lower(base)))
                continue;
            ModFile f = file_on(folder, base, kind);
            f.on = false;
            f.off_path = folder + L"\\" + name;
            out.push_back({f, kind, base});
        }
        if (kind != kVodkaMod) {
            auto parked = env.list(folder + L"\\" + kParkFolder);
            std::sort(parked.begin(), parked.end(),
                      [](const auto& a, const auto& b) { return lower(a.first) < lower(b.first); });
            for (const auto& [name, is_folder] : parked) {
                const std::wstring low = lower(name);
                if (is_folder || !wanted(low, kind) || left_out(low))
                    continue;
                ModFile f = file_on(folder, name, kind);
                f.on = false;
                out.push_back({f, kind, name});
            }
        }
        return out;
    };
    // One file of a name: the one in place, else the first turned off (VODKA
    // loads one file of a name, the mods folder's first).
    const auto pick = [&](const std::vector<Found>& all) {
        std::vector<std::wstring> names;
        for (const bool on : {true, false}) {
            for (const Found& f : all) {
                if (f.file.on != on || listed(names, lower(f.name)))
                    continue;
                names.push_back(lower(f.name));
                found.push_back(f);
            }
        }
    };
    {
        std::vector<Found> vodka = scan(at.user_mods, kVodkaMod);
        if (lower(at.runner_mods) != lower(at.user_mods)) {
            const auto more = scan(at.runner_mods, kVodkaMod);
            vodka.insert(vodka.end(), more.begin(), more.end());
        }
        pick(vodka);
        pick(scan(at.plugins, kVisePlugin));
        pick(scan(at.scripts, kViseScript));
    }

    std::vector<ModRow> mods;
    const bool scripts_run = env.loaded && env.loaded(at.plugins + L"\\vise-luau.asi");
    const auto make = [&](const Found& f) {
        ModRow m;
        const std::wstring stem = stem_of(f.name);
        m.key = match_name(stem);
        m.kind = f.kind;
        m.files.push_back(f.file);
        const Known* k = known(m.key);
        m.name = k ? k->name : name_of(stem);
        m.about = k && k->about ? k->about : "";
        m.note = k && k->note ? k->note : "";
        m.link = k && k->link ? k->link : "";
        m.needs = k && k->needs ? k->needs : "";
        m.on = m.want_on = f.file.on;
        m.turned = listed(at.turned, lower(f.file.on_path));
        const bool loaded = f.kind != kViseScript && env.loaded && env.loaded(f.file.on_path);
        if (!m.on) {
            m.running = loaded;
            m.state = loaded ? "Off: it runs until the game restarts" : "Off";
        } else if (f.kind == kViseScript) {
            m.running = scripts_run;
            m.state = scripts_run ? "Running" : "Not running: VISE's scripts plugin isn't loaded";
        } else if (loaded) {
            m.state = "Running";
        } else {
            m.running = false;
            m.state = m.turned                 ? "On: it starts when the game restarts"
                      : f.kind == kVisePlugin ? "Not running: VISE didn't load it"
                                               : "Not running: VODKA didn't load it";
            if (f.kind == kVisePlugin && !m.turned)
                m.why = plugin_reason(at.vise_log, f.name);
        }
        m.file = settings_file(f.file.on_path, at, env);
        return m;
    };
    std::vector<Found> parts;   // plugins that are a mod's helpers
    for (const Found& f : found) {
        if (f.kind == kVisePlugin && part_of(match_name(stem_of(f.name))))
            parts.push_back(f);
        else if (f.kind != kViseScript)
            mods.push_back(make(f));
    }
    // The mod another file is part of. One turned on before one turned off: a
    // mod can be in two folders, turned off in one (ViceLiving's installer
    // leaves it so).
    const auto owner_of = [&](const std::function<bool(const ModRow&)>& its) {
        const auto on = std::find_if(mods.begin(), mods.end(), [&](const ModRow& m) { return m.on && its(m); });
        return on != mods.end() ? on : std::find_if(mods.begin(), mods.end(), its);
    };
    // A helper plugin is its mod's; without that mod it is one of its own.
    for (const Found& f : parts) {
        const std::wstring key = part_of(match_name(stem_of(f.name)));
        const auto owner = owner_of([&](const ModRow& m) { return m.key == key; });
        if (owner == mods.end()) {
            mods.push_back(make(f));
            continue;
        }
        owner->files.push_back(f.file);
        // VISE didn't load the helper of a mod that runs: the mod says why.
        if (owner->running && owner->on && f.file.on && owner->why.empty() && env.loaded && !env.loaded(f.file.on_path)) {
            if (const std::string why = plugin_reason(at.vise_log, f.name); !why.empty())
                owner->why = utf8(f.name) + ": " + why;
        }
    }
    // Scripts, shortest names first: street_scene_settings joins street_scene.
    std::vector<Found> scripts;
    for (const Found& f : found) {
        if (f.kind == kViseScript)
            scripts.push_back(f);
    }
    std::stable_sort(scripts.begin(), scripts.end(),
                     [](const Found& a, const Found& b) { return stem_of(a.name).size() < stem_of(b.name).size(); });
    for (const Found& f : scripts) {
        const std::wstring key = match_name(stem_of(f.name));
        const auto owner = owner_of([&](const ModRow& m) { return m.key.size() >= 4 && starts_with(key, m.key); });
        if (owner != mods.end())
            owner->files.push_back(f.file);
        else
            mods.push_back(make(f));
    }
    // A mod that has with it what it needed another one for (3.5.3).
    for (ModRow& m : mods) {
        const Known* k = known(m.key);
        if (k && k->needless && std::any_of(m.files.begin(), m.files.end(), [&](const ModFile& f) {
                return match_name(stem_of(f.on_path)) == k->needless;
            }))
            m.needs.clear();
    }
    // A mod's Phone Kit apps.
    for (ModRow& m : mods) {
        if (m.kind == kViseScript)
            continue;
        for (ModFile& app : phone_apps(m.files[0].on_path, at, env))
            m.files.push_back(std::move(app));
    }
    // Street Scene: its settings here, in its script storage, unless its phone
    // app's script is still there to show them.
    for (ModRow& m : mods) {
        if (m.key != L"streetscene" || at.scripts.empty())
            continue;
        const bool app = std::any_of(found.begin(), found.end(), [](const Found& f) {
            return f.kind == kViseScript && f.file.on && lower(f.name) == from_utf8(kStreetApp);
        });
        if (app) {
            m.note = kStreetAppNote;
        } else {
            m.street = true;
            m.file = street_file(at.scripts);
        }
    }
    // A folder of the mods folder with a modsettings.ini: that mod's keys.
    if (!at.user_mods.empty() && env.list) {
        for (const auto& [name, is_folder] : env.list(at.user_mods)) {
            if (!is_folder)
                continue;
            const std::wstring folder = at.user_mods + L"\\" + name;
            const auto bytes = env.read(folder + L"\\modsettings.ini");
            if (!bytes)
                continue;
            const ModInfo info = read_mod_info(*bytes);
            const std::wstring key = match_name(name), info_key = match_name(from_utf8(info.name));
            auto it = std::find_if(mods.begin(), mods.end(), [&](const ModRow& m) {
                return m.key == key || (!info_key.empty() && m.key == info_key);
            });
            if (it == mods.end()) {
                ModRow m;
                m.key = key;
                m.name = utf8(name);
                m.running = false;
                m.state = "Its plugin wasn't found";
                if (const Known* k = known(key)) {
                    m.name = k->name;
                    m.link = k->link ? k->link : "";
                }
                mods.push_back(std::move(m));
                it = mods.end() - 1;
            }
            ModRow& m = *it;
            m.folder = folder;
            if (!info.name.empty())
                m.name = info.name;
            if (!info.version.empty())
                m.version = info.version;
            if (!info.about.empty())
                m.about = info.about;
            if (const std::string page = github_page(info.link); !page.empty())
                m.link = page;
            m.live = info.live;
            if (!info.file.empty()) {
                m.file = is_full_path(info.file) ? info.file : folder + L"\\" + info.file;
                m.declared = info.keys;
            } else if (!info.keys.empty()) {
                m.problem = "Its modsettings.ini names no settings file, so its keys can't be set here.";
            }
        }
    }
    for (ModRow& m : mods) {
        if (m.version.empty())
            m.version = find_version(m, env);
        if (m.problem.empty())
            load_settings(m, env);
        if (has_rows(m) || !m.problem.empty())
            continue;
        if (!m.note.empty())
            m.problem = m.note;
        else if (m.file.empty())
            m.problem = "It has no settings file the page can find.";
        else
            m.problem = "Its settings file, " + utf8(leaf(m.file)) + ", has no settings in it.";
    }
    sort_mods(mods);
    return mods;
}

// ----------------------------------------------------- changing them ----
//
// Nothing is saved while the page is up: a changed setting changes the mod's
// settings file as the page keeps it (its draft), a switch the mod's
// want_on. Leaving the page with Ok (or Save & Restart) writes the files and
// moves the mods' files; Cancel drops it all.

void say(Page& page, std::string text, Tone tone)
{
    page.status = std::move(text);
    page.tone = tone;
}

int wrap_index(int i, int n)
{
    return n <= 0 ? 0 : (i % n + n) % n;
}

bool is_toggle(const Row& r)
{
    return r.kind == Row::kChoice && r.choices.size() == 2 && r.choices[0] == L"0" && r.choices[1] == L"1";
}

// How the page names a row's value: a key's cap, On or Off, the number, the text.
std::string shown(const Row& r, const std::vector<HKL>& layouts)
{
    switch (r.kind) {
    case Row::kKey:
        if (r.vk)
            return r.held ? combo_cap(r.vk, r.held, layouts) : r.declared ? key_name(r.text, r.vk) : key_cap(r.vk, layouts);
        return trim(r.text).empty() ? std::string("None") : utf8(trim(r.text));
    case Row::kChoice:
        if (is_toggle(r))
            return trim(r.text) == L"1" ? "On" : trim(r.text) == L"0" ? "Off" : utf8(trim(r.text));
        return utf8(trim(r.text));
    case Row::kNumber:
    case Row::kText:
        return trim(r.text).empty() ? std::string("None") : utf8(trim(r.text));
    case Row::kInfo:
        return utf8(trim(r.text));
    default:
        return {};
    }
}

// "A", "A and B", "A, B and C".
std::string and_list(const std::vector<std::string>& items)
{
    std::string out;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i > 0)
            out += i + 1 == items.size() ? " and " : ", ";
        out += items[i];
    }
    return out;
}

// When the mod takes its changed settings once they are saved.
std::string takes_text(const ModRow& m)
{
    const bool keys_only = !m.rows.empty() && std::all_of(m.rows.begin(), m.rows.end(), [](const Row& r) {
        return r.kind != Row::kChoice && r.kind != Row::kNumber && r.kind != Row::kText &&
               !(r.kind == Row::kKey && !r.declared);
    });
    const Takes takes = keys_only ? (m.live ? Takes::kAtOnce : Takes::kAtStart) : m.takes;
    switch (takes) {
    case Takes::kAtOnce: return m.name + " takes changes as soon as they are saved.";
    case Takes::kAtStart: return m.name + " takes changes when the game starts again.";
    case Takes::kOnResume: return m.name + " takes changes when you're back in the game.";
    default: return m.name + " may take changes only when the game starts again.";
    }
}

// Keeps a copy of a mod's settings file as it was before the page first
// changed it while the game runs (Undo changes).
void keep_backup(const Env& env, ModRow& m, const std::string& before)
{
    if (env.backups.empty() || m.file.empty() || !env.backed_up || listed(*env.backed_up, lower(m.file)))
        return;
    CreateDirectoryW(parent(env.backups).c_str(), nullptr);
    CreateDirectoryW(env.backups.c_str(), nullptr);
    std::string error;
    if (!env.write(backup_path(env, m.file), before, &error)) {
        env.log("couldn't keep a copy of '" + utf8(m.file) + "' for Undo changes: " + error);
        return;
    }
    env.backed_up->push_back(lower(m.file));
}

// Sends Street Scene's settings, as `file_text` (its storage file) has them,
// to its race script (it gets them once the game goes on).
void street_send(const Env& env, const std::string& file_text)
{
    if (env.emit)
        env.emit("street_race:settings", street_payload(file_text));
}

// What was changed, for the log: the setting's latest value only.
void note_edit(ModRow& m, const std::string& id, const std::string& value)
{
    const std::string head = id + "=";
    m.edits.erase(std::remove_if(m.edits.begin(), m.edits.end(),
                                 [&](const std::string& e) { return e.compare(0, head.size(), head) == 0; }),
                  m.edits.end());
    m.edits.push_back(head + value);
}

// New values for Street Scene's rows, in its storage file as the page keeps
// it (its other members as they were; a file that isn't JSON is replaced).
bool street_save(ModRow& m, const std::vector<std::pair<int, std::wstring>>& values, std::string& error)
{
    const auto before = settings_text(m);
    JsonMembers members;
    if (before) {
        if (auto parsed = json_members(*before))
            members = std::move(*parsed);
    }
    std::vector<std::string> raws;
    for (const auto& [index, value] : values) {
        const Row& r = m.rows[static_cast<std::size_t>(index)];
        std::string raw;
        if (is_toggle(r)) {
            raw = trim(value) == L"1" ? "true" : "false";
        } else {
            int at = 0;
            for (std::size_t i = 0; i < r.choices.size(); ++i) {
                if (same_word(r.choices[i], value))
                    at = static_cast<int>(i) + 1;
            }
            if (!at) {
                error = utf8(value) + " isn't one of " + r.label + "'s choices";
                return false;
            }
            raw = std::to_string(at);
        }
        const std::string name = utf8(r.id);
        auto it = std::find_if(members.begin(), members.end(), [&](const auto& mb) { return mb.first == name; });
        if (it != members.end())
            it->second = raw;
        else
            members.emplace_back(name, raw);
        raws.push_back(raw);
    }
    m.draft = json_object_text(members);
    for (std::size_t i = 0; i < values.size(); ++i) {
        Row& r = m.rows[static_cast<std::size_t>(values[i].first)];
        r.text = values[i].second;
        note_edit(m, utf8(r.id), raws[i]);
    }
    return true;
}

// New values for rows of `m`, in its settings file as the page keeps it: a
// key of modsettings.ini by set_lines, any other setting in its own line.
// False: `error` says why not.
bool save_rows(ModRow& m, const std::vector<std::pair<int, std::wstring>>& values, std::string& error)
{
    if (m.street)
        return street_save(m, values, error);
    const auto before = settings_text(m);
    if (!before && std::any_of(values.begin(), values.end(), [&](const auto& v) {
            return !m.rows[static_cast<std::size_t>(v.first)].declared;
        })) {
        error = "it can't be read";
        return false;
    }
    std::string text = before ? *before : std::string{};
    std::vector<Change> declared;
    for (const auto& [index, value] : values) {
        const Row& r = m.rows[static_cast<std::size_t>(index)];
        if (r.declared) {
            declared.push_back({utf8(r.id), utf8(value)});
            continue;
        }
        const auto changed_text = set_entry(text, r.section, r.id, value);
        if (!changed_text) {
            error = utf8(r.id) + " isn't in it any more";
            return false;
        }
        text = *changed_text;
    }
    if (!declared.empty())
        text = set_lines(text, declared);
    m.draft = text;
    for (const auto& [index, value] : values) {
        Row& r = m.rows[static_cast<std::size_t>(index)];
        r.text = value;
        note_edit(m, utf8(r.id), utf8(value));
    }
    return true;
}

// The way `vk` (with `held`) is written for key row `r`; empty: it can't be,
// and `why` says why.
std::wstring key_for(const Row& r, uint32_t vk, uint32_t held, const Env& env, std::string& why)
{
    const std::string cap = key_cap(vk, env.layouts);
    if (const std::string v = vodka_key(vk, env.layouts); !v.empty()) {
        why = v;
        return {};
    }
    // 3.5.2: VISE's own keys as its settings say (Env::vise_keys): F4 opens its menu too.
    for (const auto& [key, what] : env.vise_keys) {
        if (key == vk) {
            why = cap + " " + what + ".";
            return {};
        }
    }
    const std::wstring ours = key_text(vk, env.layouts);
    if (ours.empty()) {
        const std::string game = controls_of(env.controls, vk);
        why = game.empty() ? cap + " can't be a mod's key." : cap + " is the game's " + game + " under VODKA.";
        return {};
    }
    if (r.declared)
        return ours;
    const KeyStyle& s = r.style;
    std::wstring name;
    // The name its notes give the key, as they write it.
    std::vector<std::wstring> names = {ours};
    if (vk == VK_PRIOR)
        names = {L"PageUp", L"PgUp", L"Prior"};
    else if (vk == VK_NEXT)
        names = {L"PageDown", L"PgDn", L"Next"};
    else if (vk == VK_DELETE)
        names = {L"Delete", L"Del"};
    else if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9)
        names = {L"NumPad" + std::to_wstring(vk - VK_NUMPAD0), L"Num" + std::to_wstring(vk - VK_NUMPAD0)};
    for (const std::wstring& n : names) {
        for (const std::wstring& w : s.words) {
            if (name.empty() && same_word(w, n) && (ours.size() > 1 || w == ours))
                name = w;
        }
    }
    if (name.empty()) {
        if (vk >= VK_F1 && vk <= VK_F24 && static_cast<int>(vk - VK_F1 + 1) <= s.f_max) {
            name = ours;
        } else if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9 && !s.numpad.empty()) {
            name = s.numpad + std::to_wstring(vk - VK_NUMPAD0);
        } else if (ours.size() == 1 && s.chars) {
            name = ours;
        } else if (s.hex) {
            wchar_t code[8];
            std::swprintf(code, 8, L"0x%02X", vk & 0xFFu);
            name = code;
        } else {
            name = ours;
        }
    }
    if (s.combos && held) {
        std::wstring prefix;
        if (held & VISE_KEY_MOD_CTRL)
            prefix += L"Ctrl+";
        if (held & VISE_KEY_MOD_SHIFT)
            prefix += L"Shift+";
        if (held & VISE_KEY_MOD_ALT)
            prefix += L"Alt+";
        name = prefix + name;
    }
    return name;
}

// Other mods with the key `vk` (and `held`): " ModMee uses it too (Editor key)."
std::string others_with(const Page& page, const ModRow& m, uint32_t vk, uint32_t held)
{
    std::string out;
    for (const ModRow& o : page.mods) {
        if (&o == &m || o.key == m.key || !o.want_on)
            continue;
        for (const Row& r : o.rows) {
            if (r.kind == Row::kKey && same_key(r.vk, vk) && r.held == held) {
                out += " " + o.name + " uses it too (" + r.label + ").";
                break;
            }
        }
    }
    return out;
}

// Sets key row `index` of `m` to `vk` (with `held`). False: refused (the
// page says why and still waits for a key).
bool bind(Page& page, ModRow& m, int index, uint32_t vk, uint32_t held, Env& env)
{
    Row& k = m.rows[static_cast<std::size_t>(index)];
    if (!k.style.combos || k.declared)
        held = 0;
    const std::string cap = held ? combo_cap(vk, held, env.layouts) : key_cap(vk, env.layouts);
    std::string why;
    const std::wstring text = key_for(k, vk, held, env, why);
    if (text.empty()) {
        say(page, why + " Pick another key.", kWarn);
        return false;
    }
    if (std::any_of(k.refuse.begin(), k.refuse.end(), [&](uint32_t r) { return same_key(r, vk); })) {
        say(page, m.name + " can't use " + cap + " for " + k.label + ". Pick another key.", kWarn);
        return false;
    }
    if (same_key(k.vk, vk) && k.held == held) {
        say(page, k.label + " is " + cap + " already.", kPlain);
        return true;
    }
    // A key another of the mod's keys has: that one takes this one's key.
    int other = -1;
    for (std::size_t j = 0; j < m.rows.size(); ++j) {
        const Row& o = m.rows[j];
        if (static_cast<int>(j) != index && o.kind == Row::kKey && o.declared == k.declared && same_key(o.vk, vk) &&
            o.held == held) {
            other = static_cast<int>(j);
            break;
        }
    }
    const uint32_t old_vk = k.vk, old_held = k.held;
    std::wstring old_text = k.text;
    if (other >= 0 && old_vk) {
        std::string unused;
        const std::wstring again = key_for(m.rows[static_cast<std::size_t>(other)], old_vk, old_held, env, unused);
        if (!again.empty())
            old_text = again;
    }
    std::vector<std::pair<int, std::wstring>> values{{index, text}};
    if (other >= 0)
        values.emplace_back(other, old_vk ? old_text : std::wstring{});
    std::string error;
    if (!save_rows(m, values, error)) {
        say(page, "Couldn't change " + utf8(leaf(m.file)) + ": " + error + ".", kWarn);
        return true;
    }
    Row& now = m.rows[static_cast<std::size_t>(index)];
    now.vk = vk;
    now.held = held;
    std::string message = now.label + " is now " + cap + ".";
    if (other >= 0) {
        Row& o = m.rows[static_cast<std::size_t>(other)];
        o.vk = old_vk;
        o.held = old_held;
        message += old_vk ? " " + o.label + " took " + shown(o, env.layouts) + "." : " " + o.label + " has no key now.";
    }
    if (const std::string game = controls_of(env.controls, vk); !game.empty() && !held && !now.alone)
        message += " The game also uses " + key_cap(vk, env.layouts) + " for " + game + " under VODKA.";
    message += others_with(page, m, vk, held);
    say(page, message, kGood);
    return true;
}

void give_default(Page& page, ModRow& m, int index, Env& env)
{
    Row& k = m.rows[static_cast<std::size_t>(index)];
    if (k.declared && trim(k.default_text).empty()) {
        // modsettings.ini's default= is empty: the key is none by default, so
        // Default takes the row's key away, as Restore default keys does (3.1.2).
        if (!k.vk && trim(k.text).empty()) {
            say(page, k.label + " already has its default: no key.", kPlain);
            return;
        }
        const std::vector<std::pair<int, std::wstring>> values{{index, std::wstring{}}};
        std::string error;
        if (!save_rows(m, values, error)) {
            say(page, "Couldn't change " + utf8(leaf(m.file)) + ": " + error + ".", kWarn);
            return;
        }
        k.vk = 0;
        k.held = 0;
        say(page, k.label + " is back to its default: no key.", kGood);
        return;
    }
    if (!k.declared || !k.default_vk) {
        say(page, k.label + " has no default here.", kPlain);
        return;
    }
    if (k.vk == k.default_vk) {
        say(page, k.label + " has its default, " + key_name(k.default_text, k.default_vk) + ", already.", kPlain);
        return;
    }
    bind(page, m, index, k.default_vk, 0, env);
}

void restore_defaults(Page& page, ModRow& m)
{
    std::vector<std::pair<int, std::wstring>> values;
    for (std::size_t i = 0; i < m.rows.size(); ++i) {
        if (m.rows[i].declared)
            values.emplace_back(static_cast<int>(i), m.rows[i].default_text);
    }
    std::string error;
    if (!save_rows(m, values, error)) {
        say(page, "Couldn't change " + utf8(leaf(m.file)) + ": " + error + ".", kWarn);
        return;
    }
    for (Row& r : m.rows) {
        if (r.declared) {
            r.vk = r.default_vk;
            r.held = 0;
        }
    }
    say(page, "All " + std::to_string(values.size()) + " keys of " + m.name + " are back to their defaults.", kGood);
}

int first_row(const ModRow& m)
{
    for (std::size_t i = 0; i < m.rows.size(); ++i) {
        if (selectable(m.rows[i]))
            return static_cast<int>(i);
    }
    return 0;
}

int last_row(const ModRow& m)
{
    for (std::size_t i = m.rows.size(); i-- > 0;) {
        if (selectable(m.rows[i]))
            return static_cast<int>(i);
    }
    return 0;
}

// The next row up (-1) or down (+1) that can be highlighted, round the ends.
int next_row(const ModRow& m, int from, int dir)
{
    const int n = static_cast<int>(m.rows.size());
    for (int step = 1; step <= n; ++step) {
        const int i = wrap_index(from + dir * step, n);
        if (selectable(m.rows[static_cast<std::size_t>(i)]))
            return i;
    }
    return from;
}

// The mod's settings file back as it was before the page first changed it
// while the game runs (saved with the rest).
void undo(Page& page, ModRow& m, Env& env)
{
    const auto copy = env.read(backup_path(env, m.file));
    if (!copy) {
        say(page, "The copy of " + utf8(leaf(m.file)) + " from before is gone.", kWarn);
        return;
    }
    m.draft = *copy;
    note_edit(m, "(all)", "as before the page changed it");
    build_rows(m, env);
    page.row = std::clamp(page.row, 0, std::max(0, static_cast<int>(m.rows.size()) - 1));
    if (!m.rows.empty() && !selectable(m.rows[static_cast<std::size_t>(page.row)]))
        page.row = next_row(m, page.row, 1);
    say(page, utf8(leaf(m.file)) + " is as it was before the page changed it.", kGood);
}

// A row that does something (kAction): Street Scene's Call for a Race. It is
// done at once, not saved.
void do_action(Page& page, ModRow& m, const Row& r, Env& env)
{
    if (!(m.street && r.id == L"call"))
        return;
    if (!m.on || !m.running) {
        say(page, m.name + " isn't running (" + m.state + ").", kWarn);
        return;
    }
    if (env.emit)
        env.emit("street_race:call", std::string());
    env.log(m.name + ": Call for a Race sent to its race script");
    say(page, "Racers pull up right behind you once you're back in the game. Hold the horn to start.", kGood);
}

// A step left (-1) or right (+1) on a row of a few values or a number.
void change(Page& page, ModRow& m, int index, int dir, Env& env)
{
    Row& r = m.rows[static_cast<std::size_t>(index)];
    std::wstring value;
    if (r.kind == Row::kChoice) {
        int at = -1;
        for (std::size_t i = 0; i < r.choices.size(); ++i) {
            if (same_word(r.choices[i], r.text))
                at = static_cast<int>(i);
        }
        value = r.choices[static_cast<std::size_t>(
            wrap_index(at < 0 ? 0 : at + dir, static_cast<int>(r.choices.size())))];
    } else if (r.kind == Row::kNumber) {
        const double step = r.step * (page.repeats >= 20 ? 10.0 : 1.0);
        double v = _wtof(trim(r.text).c_str()) + dir * step;
        // On the step's grid (0.64 + 0.01, not 0.6500000001).
        v = std::round(v / r.step) * r.step;
        if (r.has_min)
            v = std::max(v, r.min);
        if (r.has_max)
            v = std::min(v, r.max);
        value = number_text(v, r.decimals);
        if (_wtof(value.c_str()) == _wtof(trim(r.text).c_str())) {
            say(page, r.label + " is at its " + (dir < 0 ? "lowest" : "highest") + ", " + shown(r, env.layouts) + ".",
                kPlain);
            return;
        }
    } else {
        return;
    }
    std::string error;
    if (!save_rows(m, {{index, value}}, error)) {
        say(page, "Couldn't change " + utf8(leaf(m.file)) + ": " + error + ".", kWarn);
        return;
    }
    const Row& now = m.rows[static_cast<std::size_t>(index)];
    std::string message = now.label + " is now " + shown(now, env.layouts);
    if (now.kind == Row::kChoice && !is_toggle(now)) {
        if (const std::wstring meaning = meaning_of(now.notes, value); !meaning.empty())
            message += " (" + utf8(meaning) + ")";
    }
    say(page, message + ".", kGood);
}

// ------------------------------------------------------ on and off ----

// The mod the page has as `name`'s; nullptr: none.
const ModRow* mod_named(const Page& page, const std::string& name)
{
    const std::wstring key = match_name(from_utf8(name));
    for (const ModRow& m : page.mods) {
        if (match_name(from_utf8(m.name)) == key)
            return &m;
    }
    return nullptr;
}

// Turns the mod `index` on or off (its switch: saved on the way out). It
// moves to its group, and the highlight goes with it.
void set_on(Page& page, int index, bool on)
{
    if (index < 0 || index >= static_cast<int>(page.mods.size()))
        return;
    ModRow& m = page.mods[static_cast<std::size_t>(index)];
    if (m.want_on == on)
        return;
    if (m.files.empty()) {
        say(page, m.name + " has no file here to turn " + (on ? "on" : "off") + ": " + m.state + ".", kWarn);
        return;
    }
    m.want_on = on;
    std::string message;
    if (m.want_on == m.on)
        message = m.name + (on ? " stays on." : " stays off.");
    else if (m.kind == kViseScript)
        message = m.name + (on ? " starts" : " stops") + " once saved, when you're back in the game.";
    else
        message = m.name + (on ? " turns on" : " turns off") + " when the game restarts.";
    Tone tone = kGood;
    if (on && !m.needs.empty()) {
        const ModRow* need = mod_named(page, m.needs);
        if (!need || !need->want_on) {
            message += " It needs " + m.needs + (need ? ", which is off." : ", which isn't installed.");
            tone = kWarn;
        }
    }
    if (!on) {
        std::vector<std::string> users;
        for (const ModRow& o : page.mods) {
            if (&o != &m && o.want_on && !o.needs.empty() && match_name(from_utf8(o.needs)) == match_name(from_utf8(m.name)))
                users.push_back(o.name);
        }
        if (!users.empty()) {
            message += " " + and_list(users) + (users.size() == 1 ? " needs it." : " need it.");
            tone = kWarn;
        }
    }
    // It stays where it is (and the highlight with it): the list goes into
    // its groups again the next time the page opens.
    say(page, message, tone);
}

// Moves the mod's files where they go with it on or off. A file that can't
// move takes the ones moved before it back. False: `error` says what failed.
bool switch_files(ModRow& m, bool on, Env& env, std::string& error)
{
    std::vector<std::pair<std::wstring, std::wstring>> moved;
    for (const ModFile& f : m.files) {
        if (f.on == on)
            continue;
        const std::wstring& from = on ? f.off_path : f.on_path;
        const std::wstring& to = on ? f.on_path : f.off_path;
        std::string why;
        if (!env.move || !env.move(from, to, &why)) {
            for (auto it = moved.rbegin(); it != moved.rend(); ++it) {
                std::string unused;
                if (!env.move(it->second, it->first, &unused))
                    env.log(m.name + ": couldn't move '" + utf8(it->second) + "' back to '" + utf8(it->first) +
                            "': " + unused);
            }
            error = utf8(leaf(from)) + ": " + (env.move ? why : std::string("no way to move files"));
            return false;
        }
        moved.emplace_back(from, to);
    }
    for (const auto& [from, to] : moved)
        env.log(m.name + ": '" + utf8(from) + "' moved to '" + utf8(to) + "'");
    for (ModFile& f : m.files)
        f.on = on;
    return true;
}

// After the mod `m` was turned on or off: its files after its own, when it is
// off, are what keep_off looks after (3.5.3). Not its phone apps' folders.
void note_off(const ModRow& m, Env& env)
{
    if (!env.off || m.files.empty())
        return;
    const std::wstring own = lower(m.files[0].on_path);
    std::lock_guard<std::mutex> lock(env.off->mutex);
    auto& files = env.off->files;
    files.erase(std::remove_if(files.begin(), files.end(), [&](const OffFile& f) { return lower(f.own) == own; }),
                files.end());
    if (m.on)
        return;
    for (std::size_t i = 1; i < m.files.size(); ++i) {
        if (!m.files[i].folder)
            files.push_back({m.name, m.files[0].on_path, m.files[i].on_path, m.files[i].off_path});
    }
}

// Turns a file off again that is back though the page turned its mod off
// (3.5.3; the script tick calls it every 2 seconds). A mod turned off runs on
// until the game restarts, and ViceLiving, once the game has loaded, puts its
// phone's two files back when they aren't there: turned off in the start menu,
// it would be half on at the next start. Each file once: a mod that keeps
// putting one back has it. None when the mod's own file is back too: someone
// put the mod there.
void keep_off(OffFiles& off, const std::function<void(const std::string&)>& log)
{
    std::lock_guard<std::mutex> lock(off.mutex);
    for (auto f = off.files.begin(); f != off.files.end();) {
        if (!path_exists(f->on_path)) {
            ++f;
            continue;
        }
        if (!path_exists(f->own)) {
            std::string why;
            if (move_path(f->on_path, f->off_path, &why)) {
                log(f->mod + ": '" + utf8(f->on_path) + "' was back after the mod was turned off: turned off again");
            } else if (++f->tries < 5) {
                ++f;   // held for a moment, maybe (VISE reads a script as it comes)
                continue;
            } else {
                log(f->mod + ": '" + utf8(f->on_path) + "' is back after the mod was turned off, and can't be turned "
                             "off again: " + why);
            }
        }
        f = off.files.erase(f);
    }
}

// Whether the page has anything not saved.
bool any_changes(const Page& page)
{
    return std::any_of(page.mods.begin(), page.mods.end(), [](const ModRow& m) { return changed(m); });
}

// How many changes there are not saved: a mod turned on or off is one, a
// mod's settings changed another.
int change_count(const Page& page)
{
    int n = 0;
    for (const ModRow& m : page.mods)
        n += (toggle_changed(m) ? 1 : 0) + (settings_changed(m) ? 1 : 0);
    return n;
}

// "You turned off Street Scene and vi_radio, turned on ModMee, and changed
// the settings of Phone Wallpaper."
std::string changes_words(const Page& page)
{
    std::vector<std::string> off, on, edited;
    for (const ModRow& m : page.mods) {
        if (toggle_changed(m))
            (m.want_on ? on : off).push_back(m.name);
        if (settings_changed(m))
            edited.push_back(m.name);
    }
    std::vector<std::string> parts;
    if (!off.empty())
        parts.push_back("turned off " + and_list(off));
    if (!on.empty())
        parts.push_back("turned on " + and_list(on));
    if (!edited.empty())
        parts.push_back("changed the settings of " + and_list(edited));
    if (parts.empty())
        return "Nothing was changed.";
    std::string joined;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i > 0)
            joined += i + 1 == parts.size() ? ", and " : ", ";
        joined += parts[i];
    }
    return "You " + joined + ".";
}

// Saves what the page changed: settings files written (a copy of each kept
// first, for Undo changes; Street Scene's race script told), mods' files
// moved. False: something couldn't be done; the page says what, and that is
// still to save.
bool commit(Page& page, Env& env)
{
    std::vector<std::string> failed;
    for (ModRow& m : page.mods) {
        if (settings_changed(m)) {
            std::string error;
            const auto now = env.read(m.file);
            if (now)
                keep_backup(env, m, *now);
            if (m.street)
                CreateDirectoryW(parent(m.file).c_str(), nullptr);
            if (env.write(m.file, *m.draft, &error)) {
                env.log(m.name + ": " + and_list(m.edits) + " saved in '" + utf8(m.file) + "'");
                if (m.street)
                    street_send(env, *m.draft);
                m.disk = m.draft;
                m.draft.reset();
                m.edits.clear();
                build_rows(m, env);
            } else {
                env.log(m.name + ": couldn't save '" + utf8(m.file) + "': " + error);
                failed.push_back(m.name + "'s " + utf8(leaf(m.file)) + " (" + error + ")");
            }
        }
        if (toggle_changed(m)) {
            std::string error;
            if (switch_files(m, m.want_on, env, error)) {
                m.on = m.want_on;
                if (env.turned && !m.files.empty() && !listed(*env.turned, lower(m.files[0].on_path)))
                    env.turned->push_back(lower(m.files[0].on_path));
                m.turned = true;
                note_off(m, env);
                env.log(m.name + (m.on ? ": turned on" : ": turned off") +
                        (m.kind == kViseScript ? " (VISE takes it when the game goes on)" : " (from the next start)"));
            } else {
                env.log(m.name + ": couldn't turn it " + (m.want_on ? "on: " : "off: ") + error);
                failed.push_back(m.name + " (" + error + ")");
            }
        }
    }
    if (!failed.empty()) {
        say(page, "Couldn't save " + and_list(failed) + ". The rest is saved.", kWarn);
        return false;
    }
    return true;
}

// Drops what the page changed.
void drop_changes(Page& page, Env& env)
{
    for (ModRow& m : page.mods) {
        m.want_on = m.on;
        if (m.draft) {
            m.draft.reset();
            m.edits.clear();
            build_rows(m, env);
        }
    }
}

// What the page changed and didn't save, kept when it closes on the Menu
// button (the game closes its pause menu), for the next time it opens.
struct Pending {
    std::wstring key;
    std::wstring first;                 // its own file, where it is with the mod on (lower case)
    bool on = true, want_on = true;
    std::optional<std::string> disk, draft;
    std::vector<std::string> edits;
};

std::vector<Pending> pending_of(const Page& page)
{
    std::vector<Pending> out;
    for (const ModRow& m : page.mods) {
        if (!changed(m))
            continue;
        Pending p;
        p.key = m.key;
        p.first = m.files.empty() ? std::wstring{} : lower(m.files[0].on_path);
        p.on = m.on;
        p.want_on = m.want_on;
        p.disk = m.disk;
        if (settings_changed(m)) {
            p.draft = m.draft;
            p.edits = m.edits;
        }
        out.push_back(std::move(p));
    }
    return out;
}

// Puts them back on the mods found again, where nothing changed since:
// how many.
int apply_pending(Page& page, const std::vector<Pending>& pending, const Env& env)
{
    int applied = 0;
    for (const Pending& p : pending) {
        for (ModRow& m : page.mods) {
            const std::wstring first = m.files.empty() ? std::wstring{} : lower(m.files[0].on_path);
            if (m.key != p.key || first != p.first || m.on != p.on || m.disk != p.disk)
                continue;
            m.want_on = p.want_on;
            if (p.draft) {
                m.draft = p.draft;
                m.edits = p.edits;
                build_rows(m, env);
            }
            ++applied;
            break;
        }
    }
    sort_mods(page.mods);
    return applied;
}

// ------------------------------------------------------- the buttons ----

// Opens the highlighted mod's GitHub page in the browser.
void open_page(Page& page, const ModRow& m, Env& env)
{
    if (m.link.empty()) {
        say(page, "The page knows no GitHub page of " + m.name + ".", kPlain);
        return;
    }
    if (!env.open_link || !env.open_link("https://" + m.link)) {
        say(page, "Couldn't open " + m.link + ".", kWarn);
        return;
    }
    env.log(m.name + ": opened https://" + m.link);
    say(page, m.link + " opens in your browser.", kGood);
}

// A mod's settings, shown in the info panel (its Settings tab; "the window"
// in the code): its mod as it is now, kept for Cancel.
void open_window(Page& page)
{
    ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
    if (!has_rows(m)) {
        say(page, m.problem, kPlain);
        return;
    }
    page.before = m;
    page.mode = kWindow;
    page.row = first_row(m);
    page.row_top = 0;
    page.row_fit = -1;
    page.drag = kNoBar;
    page.on_buttons = false;
    page.button = 0;
    page.capture = false;
    page.status.clear();
}

// Whether the window changed its mod's settings.
bool window_changed(const Page& page)
{
    const ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
    return settings_text(m) != settings_text(page.before);
}

void close_window(Page& page, bool keep)
{
    ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
    const bool edited = window_changed(page);
    if (!keep)
        m = page.before;
    page.before = ModRow{};
    page.mode = kList;
    page.capture = false;
    page.on_buttons = false;
    if (!edited)
        page.status.clear();
    else if (keep)
        say(page, m.name + "'s settings are changed. They're saved when you leave Manage Mods.", kGood);
    else
        say(page, "The changes to " + m.name + "'s settings are dropped.", kPlain);
}

// B, or the list's Back: out of the page, asking first when something
// changed.
void leave(Page& page)
{
    if (!any_changes(page)) {
        page.close = true;
        return;
    }
    page.mode = kLeave;
    page.button = kLeaveOk;
    page.status.clear();
}

// A button of the question on the way out.
void press_leave(Page& page, int button, Env& env)
{
    if (button == kLeaveCancel) {
        env.log("left with Cancel: " + changes_words(page) + " Dropped.");
        drop_changes(page, env);
        page.close = true;
        return;
    }
    env.log(std::string("left with ") + (button == kLeaveRestart ? "Save & Restart: " : "Ok: ") + changes_words(page));
    if (!commit(page, env)) {
        page.mode = kList;
        return;
    }
    if (button == kLeaveRestart) {
        std::string error;
        if (!env.restart || !env.restart(&error)) {
            page.mode = kList;
            say(page, "Saved. The game couldn't restart (" + (error.empty() ? std::string("no way to") : error) +
                          "): restart it yourself.",
                kWarn);
            return;
        }
        page.restart = true;
    }
    page.close = true;
}

void list_act(Page& page, Act act, Env& env)
{
    if (page.mods.empty()) {
        if (act == kBack)
            page.close = true;
        return;
    }
    page.mod = wrap_index(page.mod, static_cast<int>(page.mods.size()));
    ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
    page.status.clear();
    switch (act) {
    case kUp:
    case kDown: page.mod = wrap_index(page.mod + (act == kUp ? -1 : 1), static_cast<int>(page.mods.size())); break;
    case kLeft: set_on(page, page.mod, false); break;
    case kRight: set_on(page, page.mod, true); break;
    case kExtra: set_on(page, page.mod, !m.want_on); break;
    case kAccept: open_window(page); break;
    case kAlt: open_page(page, m, env); break;
    case kBack: leave(page); break;
    default: break;
    }
}

void window_act(Page& page, Act act, Env& env, double now)
{
    (void)now;
    ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
    if (page.capture) {
        const Row& k = m.rows[static_cast<std::size_t>(page.row)];
        if (act == kBack) {
            page.capture = false;
            say(page, k.label + " stays " + shown(k, env.layouts) + ".", kPlain);
        } else {
            say(page, "Press a key on the keyboard for " + k.label + ". " + (page.pad ? std::string("B") : page.back_key) +
                          " cancels.", kPlain);
        }
        return;
    }
    if (page.on_buttons) {
        switch (act) {
        case kLeft:
        case kRight: page.button = 1 - page.button; break;
        case kUp:
            page.on_buttons = false;
            page.row = last_row(m);
            break;
        case kDown:
            page.on_buttons = false;
            page.row = first_row(m);
            page.row_top = 0;
            break;
        case kAccept: close_window(page, page.button == 0); break;
        case kBack: close_window(page, false); break;
        default: break;
        }
        return;
    }
    page.status.clear();
    page.row = std::clamp(page.row, 0, static_cast<int>(m.rows.size()) - 1);
    if (!selectable(m.rows[static_cast<std::size_t>(page.row)]))
        page.row = next_row(m, page.row, 1);
    const Row& r = m.rows[static_cast<std::size_t>(page.row)];
    switch (act) {
    case kUp:
        if (page.row == first_row(m)) {
            page.on_buttons = true;
            page.button = 0;
        } else {
            page.row = next_row(m, page.row, -1);
        }
        break;
    case kDown:
        if (page.row == last_row(m)) {
            page.on_buttons = true;
            page.button = 0;
        } else {
            page.row = next_row(m, page.row, 1);
        }
        break;
    case kBack:
        if (window_changed(page)) {
            page.on_buttons = true;
            page.button = 0;
            say(page, "Keep the changes? Ok keeps them, Cancel drops them.", kPlain);
        } else {
            close_window(page, false);
        }
        break;
    case kLeft:
    case kRight:
        if (r.kind == Row::kChoice || r.kind == Row::kNumber)
            change(page, m, page.row, act == kRight ? 1 : -1, env);
        break;
    case kAccept:
        switch (r.kind) {
        case Row::kKey:
            page.capture = true;
            say(page, "Press a key for " + r.label + ". " + (page.pad ? std::string("B") : page.back_key) + " cancels.",
                kPlain);
            break;
        case Row::kChoice: change(page, m, page.row, 1, env); break;
        case Row::kNumber: say(page, "Left and right change " + r.label + ".", kPlain); break;
        case Row::kText:
            say(page, "The page can't type text: " + r.label + " can be changed in " + utf8(leaf(m.file)) + ".",
                kPlain);
            break;
        case Row::kDefaults: restore_defaults(page, m); break;
        case Row::kUndo: undo(page, m, env); break;
        case Row::kAction: do_action(page, m, r, env); break;
        default: break;
        }
        break;
    case kExtra:
        if (r.kind == Row::kKey)
            give_default(page, m, page.row, env);
        break;
    default: break;
    }
}

void leave_act(Page& page, Act act, Env& env)
{
    switch (act) {
    case kLeft:
    case kUp: page.button = (page.button + 2) % 3; break;
    case kRight:
    case kDown: page.button = (page.button + 1) % 3; break;
    case kAccept: press_leave(page, page.button, env); break;
    case kBack:
        page.mode = kList;
        page.status.clear();
        break;
    default: break;
    }
}

// A button or a key's action on the page (not a key pressed for a key setting).
void page_act(Page& page, Act act, Env& env, double now)
{
    if (act == kClose) {
        page.capture = false;
        page.close = true;
        return;
    }
    if (page.mods.empty()) {
        if (act == kBack)
            page.close = true;
        return;
    }
    page.mod = wrap_index(page.mod, static_cast<int>(page.mods.size()));
    if (page.mode == kLeave)
        leave_act(page, act, env);
    else if (page.mode == kWindow)
        window_act(page, act, env, now);
    else
        list_act(page, act, env);
}

// Whether holding `act` repeats it: up and down in the list and the window,
// left and right on a number.
bool repeats(const Page& page, Act act)
{
    if (page.mode == kLeave || page.capture)
        return false;
    if (act == kUp || act == kDown)
        return true;
    if ((act != kLeft && act != kRight) || page.mode != kWindow || page.on_buttons || page.mods.empty())
        return false;
    const ModRow& m = page.mods[static_cast<std::size_t>(wrap_index(page.mod, static_cast<int>(page.mods.size())))];
    return page.row >= 0 && page.row < static_cast<int>(m.rows.size()) &&
           m.rows[static_cast<std::size_t>(page.row)].kind == Row::kNumber;
}

bool is_modifier(uint32_t vk)
{
    switch (vk) {
    case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT:
    case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL:
    case VK_MENU: case VK_LMENU: case VK_RMENU:
        return true;
    default:
        return false;
    }
}

// A key pressed on the keyboard while the page waits for one; `held`: Ctrl,
// Shift and Alt held with it (VISE_KEY_MOD_*).
void page_key(Page& page, uint32_t vk, uint32_t held, Env& env)
{
    if (!page.capture || page.mode != kWindow || page.mods.empty())
        return;
    ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
    if (page.row < 0 || page.row >= static_cast<int>(m.rows.size()) ||
        m.rows[static_cast<std::size_t>(page.row)].kind != Row::kKey) {
        page.capture = false;
        return;
    }
    const Row& k = m.rows[static_cast<std::size_t>(page.row)];
    if (vk == VK_ESCAPE) {
        page.capture = false;
        say(page, k.label + " stays " + shown(k, env.layouts) + ".", kPlain);
        return;
    }
    // Ctrl, Shift or Alt alone: the key held with them is still to come.
    if (is_modifier(vk))
        return;
    if (bind(page, m, page.row, vk, held & (VISE_KEY_MOD_CTRL | VISE_KEY_MOD_SHIFT | VISE_KEY_MOD_ALT), env))
        page.capture = false;
}

// ------------------------------------------------- the game's palms ----
// The palm trees at the foot of the game's Settings page, as its frames show
// them (palms.py; the middle palm's crown top, hidden behind the controller
// picture in those frames, is the right palm's moved over: fill2.py): where
// they stand on a 1920 x 1080 screen (x from its right edge, as the game keeps
// them there), their ink and how much of it each pixel takes (0 to 15:
// fifteenths of kPalmAlpha), in runs: a count, then a value.
constexpr double kPalmX = 809, kPalmY = 522;      // the top left, on the 1920 x 1080 screen
constexpr double kPalmScale = 1.084961;              // the screen's pixels one of theirs covers
constexpr uint32_t kPalmW = 1024, kPalmH = 515;
constexpr uint8_t kPalmInk[3] = {67, 43, 79};
constexpr float kPalmAlpha = 1.0000f;
const uint8_t kPalmRuns[] = {
    1,2,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,51,0,2,1,255,0,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,
    255,0,255,0,255,0,255,0,115,0,1,1,1,2,255,0,255,0,255,0,255,0,1,0,1,1,2,5,1,1,255,0,
    255,0,255,0,255,0,1,3,1,5,1,4,1,1,255,0,255,0,255,0,255,0,1,3,1,5,1,4,1,1,255,0,
    255,0,255,0,255,0,1,3,1,5,1,4,1,1,255,0,255,0,255,0,255,0,1,4,1,5,1,4,1,1,255,0,
    255,0,255,0,255,0,1,4,1,5,1,4,1,1,255,0,255,0,255,0,255,0,1,1,1,6,1,4,1,1,255,0,
    255,0,255,0,255,0,1,0,2,4,1,1,255,0,255,0,255,0,255,0,1,0,1,2,1,4,1,1,255,0,255,0,
    255,0,255,0,1,0,2,1,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,96,0,1,1,1,2,12,0,2,1,255,0,255,0,
    255,0,243,0,1,2,1,4,1,1,11,0,1,5,1,4,255,0,255,0,255,0,243,0,1,1,1,6,1,3,11,0,
    1,7,1,5,255,0,255,0,255,0,243,0,1,1,1,7,1,5,11,0,1,9,1,5,255,0,255,0,255,0,244,0,
    1,9,1,6,10,0,1,1,1,9,1,5,255,0,255,0,255,0,244,0,1,10,1,7,10,0,1,2,1,10,1,4,
    255,0,255,0,255,0,244,0,1,10,1,7,10,0,1,4,1,12,1,4,255,0,255,0,255,0,244,0,2,10,10,0,
    1,5,1,13,1,3,158,0,2,1,255,0,255,0,255,0,84,0,1,9,1,12,1,2,9,0,1,6,1,14,1,3,
    154,0,1,1,1,2,1,3,3,4,1,1,255,0,255,0,255,0,83,0,1,9,1,14,1,3,9,0,1,6,1,14,
    1,2,152,0,1,1,1,3,3,5,1,2,255,0,255,0,255,0,86,0,1,9,1,15,1,5,9,0,1,7,1,14,
    1,3,152,0,1,3,1,4,1,2,1,1,255,0,255,0,255,0,88,0,1,9,1,15,1,4,9,0,1,9,1,13,
    1,3,7,0,2,2,143,0,1,1,255,0,255,0,255,0,91,0,1,8,1,15,1,6,9,0,1,9,1,14,1,3,
    7,0,1,6,1,7,255,0,255,0,255,0,234,0,1,1,1,9,1,15,1,9,1,1,7,0,1,1,1,10,1,13,
    1,3,7,0,1,8,1,11,1,1,144,0,1,3,1,4,1,1,255,0,201,0,1,2,255,0,139,0,1,1,1,9,
    1,15,1,11,1,2,7,0,1,2,1,11,1,13,1,3,6,0,1,1,1,10,1,14,1,4,142,0,1,2,1,4,
    1,3,1,1,255,0,255,0,255,0,87,0,1,2,1,11,1,14,1,13,1,3,7,0,1,3,1,12,1,13,1,3,
    6,0,1,2,1,12,1,15,1,9,142,0,1,4,1,2,1,1,11,0,1,2,1,1,255,0,255,0,255,0,75,0,
    1,2,1,11,1,14,1,15,1,4,7,0,1,3,1,12,1,14,1,4,6,0,1,2,1,13,1,14,1,12,1,3,
    141,0,1,1,1,2,1,4,1,3,1,1,5,0,1,2,1,5,1,8,1,9,1,11,2,10,1,8,1,5,1,2,
    255,0,255,0,255,0,71,0,1,2,1,11,1,14,1,15,1,6,7,0,1,3,1,13,1,14,1,4,6,0,1,3,
    1,14,1,13,1,15,1,6,145,0,1,3,1,4,2,1,1,5,1,8,1,9,2,10,2,11,2,12,2,13,2,14,
    1,13,1,9,1,6,1,2,3,1,255,0,255,0,255,0,63,0,1,2,1,11,1,14,1,15,1,7,7,0,1,4,
    2,14,1,4,6,0,1,3,1,15,1,13,1,15,1,11,1,2,145,0,1,1,1,5,2,8,2,9,2,10,2,11,
    2,12,3,13,6,14,1,10,1,6,1,2,255,0,255,0,255,0,62,0,1,2,1,11,2,14,1,10,1,1,6,0,
    1,4,2,14,1,4,6,0,1,3,1,15,2,14,1,15,1,5,143,0,1,1,1,4,2,7,2,8,2,9,2,10,
    1,11,2,10,1,9,1,7,1,4,1,2,5,1,2,3,1,2,255,0,255,0,255,0,63,0,1,2,1,11,2,14,
    1,12,1,2,6,0,1,5,1,15,1,14,1,4,6,0,1,6,1,15,2,14,1,15,1,10,1,1,140,0,1,1,
    1,3,3,6,1,7,2,8,3,9,1,8,1,6,1,2,255,0,255,0,255,0,76,0,1,2,1,11,3,14,1,3,
    6,0,1,4,1,15,1,14,1,4,5,0,1,1,1,9,4,14,1,15,1,3,139,0,1,1,1,4,3,5,1,6,
    1,7,3,8,1,6,1,3,1,1,255,0,255,0,255,0,78,0,1,1,1,10,1,15,1,13,1,15,1,3,6,0,
    1,4,2,15,1,5,5,0,1,1,1,12,4,14,1,15,1,7,1,1,138,0,1,4,3,5,1,6,3,7,1,5,
    1,2,255,0,255,0,255,0,81,0,1,1,1,10,1,15,1,13,1,15,1,5,6,0,1,5,1,14,1,15,1,5,
    5,0,1,1,1,13,5,14,1,15,1,2,138,0,1,4,2,5,2,6,1,7,1,5,1,2,255,0,213,0,2,1,
    255,0,123,0,1,1,1,9,1,15,1,14,1,15,1,8,6,0,1,7,2,15,1,5,5,0,1,2,6,14,1,15,
    1,6,138,0,1,4,2,5,2,6,1,3,255,0,255,0,255,0,86,0,1,8,1,15,2,14,1,11,1,1,5,0,
    1,7,1,15,1,14,1,5,5,0,1,2,1,15,6,14,1,13,1,1,137,0,1,4,3,5,1,1,255,0,255,0,
    255,0,87,0,1,6,1,15,2,14,1,13,1,2,5,0,1,8,2,15,1,5,5,0,1,4,1,15,6,14,1,15,
    1,5,137,0,1,4,1,5,1,3,255,0,171,0,2,1,28,0,1,2,28,0,2,1,28,0,1,2,255,0,72,0,
    2,1,9,0,1,5,1,15,2,14,1,15,1,2,4,0,1,1,1,9,1,14,1,15,1,7,5,0,1,7,7,14,
    1,15,1,11,137,0,1,4,1,2,255,0,255,0,255,0,59,0,1,1,1,4,1,3,1,2,2,1,9,0,1,7,
    1,11,6,13,1,7,7,0,1,5,3,14,1,15,1,4,4,0,1,1,1,9,1,14,1,15,1,8,5,0,1,9,
    6,14,2,15,1,14,1,2,19,0,1,1,116,0,1,1,255,0,255,0,255,0,62,0,1,3,1,8,1,12,2,13,
    1,12,1,11,1,10,1,7,1,5,1,3,1,9,4,14,1,15,3,14,2,15,1,8,6,0,1,4,3,14,1,15,
    1,7,4,0,1,2,1,11,1,14,1,15,1,8,5,0,1,11,6,14,3,15,1,6,16,0,1,1,1,3,1,10,
    1,11,1,1,255,0,255,0,255,0,182,0,1,6,1,10,1,12,1,13,3,15,3,14,1,13,1,10,1,12,3,14,
    3,15,1,2,5,0,1,4,1,13,3,14,1,9,4,0,1,3,1,13,1,14,1,15,1,9,1,1,3,0,1,1,
    1,13,5,14,4,15,1,9,14,0,1,1,1,4,1,10,1,12,1,4,131,0,1,1,2,2,1,5,2,7,1,2,
    255,0,255,0,255,0,49,0,1,4,1,8,1,11,1,13,3,14,1,13,1,4,1,0,1,8,3,14,2,15,1,7,
    5,0,1,3,1,12,3,14,1,12,1,1,3,0,1,3,2,14,1,15,1,10,1,1,3,0,1,1,6,14,4,15,
    1,11,13,0,1,3,1,10,1,11,1,5,131,0,1,1,1,4,1,8,1,11,1,12,2,13,1,14,1,12,1,3,
    255,0,255,0,255,0,39,0,2,1,10,0,1,3,1,13,3,14,1,9,1,0,1,1,1,9,1,15,1,14,2,15,
    1,11,5,0,1,2,1,11,1,15,3,14,1,1,3,0,1,3,2,14,1,15,1,10,1,1,3,0,1,2,1,15,
    5,14,4,15,1,8,11,0,1,2,1,8,1,12,1,6,131,0,1,2,1,5,1,10,2,11,2,12,2,13,2,14,
    1,13,1,4,255,0,255,0,255,0,36,0,1,3,1,7,2,9,2,8,1,4,1,1,7,0,1,11,2,14,1,15,
    1,11,1,1,1,0,1,5,1,15,1,14,2,15,1,14,1,1,4,0,1,2,1,11,1,15,2,14,1,15,1,1,
    3,0,1,4,1,15,2,14,1,11,1,2,3,0,1,5,5,14,5,15,1,4,10,0,1,3,2,12,1,3,130,0,
    1,2,1,5,1,9,2,10,2,11,2,12,2,13,2,14,1,15,1,14,1,6,255,0,255,0,255,0,33,0,1,4,
    1,8,1,13,5,15,1,14,1,10,1,3,6,0,1,8,3,14,1,13,1,4,1,0,1,3,1,12,1,14,3,15,
    1,10,4,0,1,1,1,10,1,15,2,14,1,15,1,2,3,0,1,6,1,15,2,14,1,12,1,2,3,0,1,7,
    5,14,4,15,1,14,1,1,9,0,1,6,1,14,1,11,1,2,129,0,1,1,1,4,1,7,2,9,2,10,2,11,
    2,12,2,13,2,14,3,15,1,9,1,8,1,6,1,3,255,0,255,0,255,0,27,0,1,2,1,8,1,11,2,12,
    1,13,1,15,4,14,1,15,1,11,1,3,5,0,1,4,1,13,3,14,1,7,1,0,1,1,1,10,5,15,1,4,
    4,0,1,8,1,15,3,14,1,5,3,0,1,6,1,15,2,14,1,13,1,3,3,0,1,10,4,14,5,15,1,10,
    1,2,7,0,1,1,1,8,1,15,1,10,1,1,129,0,1,3,1,6,2,8,2,9,2,10,2,11,2,12,2,13,
    2,14,6,15,1,13,1,9,1,4,255,0,139,0,1,1,28,0,2,1,255,0,110,0,1,1,1,5,1,3,1,2,
    1,3,1,4,1,7,5,14,1,15,1,10,1,2,4,0,1,1,1,12,2,14,1,15,1,10,2,0,1,8,1,15,
    1,14,3,15,1,12,4,0,1,7,1,15,3,14,1,6,3,0,1,6,1,15,2,14,1,12,1,2,3,0,1,12,
    5,14,4,15,1,9,1,4,6,0,1,1,1,10,1,15,1,9,1,1,21,0,1,2,106,0,1,2,1,4,2,7,
    2,8,2,9,2,10,2,11,2,12,2,13,2,14,8,15,1,13,1,8,1,1,255,0,137,0,1,1,255,0,147,0,
    1,3,1,13,4,14,1,15,1,6,5,0,1,10,2,14,1,15,1,12,1,3,1,0,1,7,2,14,4,15,1,6,
    3,0,1,7,1,15,3,14,1,8,3,0,1,7,1,15,2,14,1,11,1,2,2,0,1,2,5,14,6,15,1,13,
    1,12,1,11,1,10,1,5,1,0,1,1,1,10,1,15,1,11,1,1,22,0,1,8,1,6,104,0,1,3,1,5,
    1,6,2,7,2,8,2,9,2,10,2,11,2,12,2,13,2,14,10,15,1,12,1,5,255,0,255,0,255,0,30,0,
    1,2,1,13,4,14,1,12,1,3,4,0,1,6,4,14,1,6,1,0,1,5,1,13,1,14,4,15,1,12,1,0,
    1,1,1,0,1,7,1,15,3,14,1,10,3,0,1,8,1,15,1,14,1,15,1,10,1,1,2,0,1,5,5,14,
    4,15,1,13,1,10,4,15,1,14,2,12,1,15,1,12,1,2,5,0,1,7,3,11,1,5,13,0,1,11,1,13,
    102,0,1,1,1,4,1,5,2,6,2,7,2,8,2,9,2,10,2,11,2,12,2,13,2,14,11,15,1,14,1,6,
    255,0,255,0,255,0,30,0,1,10,4,14,1,15,1,6,4,0,1,1,1,13,2,14,1,15,1,8,1,0,1,3,
    1,12,1,14,4,15,1,14,1,5,2,0,1,6,4,14,1,13,3,0,1,8,1,15,1,14,1,15,1,10,1,1,
    2,0,1,9,5,14,4,15,1,9,2,1,1,4,1,11,5,15,1,14,1,10,1,1,2,0,1,4,1,12,5,15,
    1,12,1,6,11,0,1,10,1,15,1,3,101,0,1,4,2,5,2,6,2,7,2,8,2,9,2,10,2,11,2,12,
    2,13,1,11,1,9,1,7,1,5,3,4,1,5,1,8,1,13,5,15,1,8,255,0,255,0,255,0,29,0,1,13,
    5,14,1,13,1,3,4,0,1,11,2,14,1,15,1,10,2,1,1,11,6,15,1,10,2,0,1,5,5,14,2,0,
    1,1,1,9,1,15,1,14,1,15,1,10,1,1,2,0,1,11,4,14,5,15,1,5,4,0,1,4,1,12,5,15,
    1,14,1,8,1,7,4,15,1,12,1,11,1,14,2,15,1,13,1,7,1,4,1,3,7,0,1,9,1,15,1,10,
    101,0,1,4,2,5,2,6,2,7,2,8,2,9,2,10,2,11,1,12,1,9,1,4,1,1,9,0,1,2,1,10,
    5,15,1,9,255,0,255,0,255,0,27,0,1,9,6,14,1,15,1,7,4,0,1,6,3,14,1,13,1,4,1,0,
    1,9,6,15,1,13,2,1,1,6,1,13,4,14,2,0,1,1,1,10,2,14,1,15,1,9,1,1,1,0,1,2,
    1,12,4,14,5,15,1,2,4,0,1,3,2,15,1,14,9,15,1,12,1,1,2,0,1,2,1,4,1,7,1,10,
    1,13,1,8,1,2,6,0,1,8,1,15,1,14,1,2,100,0,1,4,2,5,2,6,2,7,2,8,2,9,3,10,
    1,8,1,2,14,0,1,7,2,14,1,13,2,15,1,10,255,0,255,0,255,0,25,0,1,2,1,13,7,14,1,13,
    1,3,3,0,1,1,1,15,2,14,1,15,1,7,1,0,1,9,7,15,1,7,1,0,1,4,1,13,4,14,1,2,
    1,0,1,2,1,12,2,14,1,15,1,8,2,0,1,5,4,14,5,15,1,11,1,1,3,0,1,3,1,14,1,15,
    1,11,1,3,1,10,7,15,1,14,1,5,8,0,2,2,6,0,1,7,2,15,1,9,100,0,1,4,2,5,2,6,
    2,7,2,8,3,9,1,7,1,1,1,0,1,1,1,2,1,3,1,4,1,5,1,3,1,2,1,1,8,0,1,3,
    3,13,2,15,1,10,1,1,255,0,167,0,1,1,255,0,110,0,1,10,8,14,1,15,1,9,3,0,1,1,1,12,
    2,14,1,15,1,10,1,0,1,8,2,14,5,15,1,10,1,0,1,4,1,12,4,14,1,5,1,0,1,2,1,13,
    2,14,1,15,1,8,1,0,1,1,1,8,4,14,5,15,1,6,3,0,1,1,1,12,1,15,1,14,1,4,1,0,
    1,1,1,8,1,14,5,15,1,11,1,1,16,0,1,6,2,15,1,14,1,1,25,0,1,5,1,7,1,1,71,0,
    1,4,2,5,2,6,2,7,2,8,1,9,1,7,1,4,1,1,1,2,1,5,1,9,1,12,2,13,3,14,1,9,
    9,0,1,2,1,10,4,15,1,10,1,1,255,0,136,0,2,1,28,0,1,1,255,0,105,0,4,1,1,3,1,12,
    9,14,1,15,1,4,3,0,1,7,1,15,2,14,1,13,1,2,1,5,2,14,5,15,1,12,1,1,1,2,1,12,
    4,14,1,6,1,0,1,2,1,13,2,14,1,15,1,7,2,0,1,10,3,14,6,15,1,4,3,0,1,9,2,15,
    1,7,1,0,1,1,1,0,1,1,1,12,6,15,1,10,1,1,15,0,1,6,1,14,2,15,1,7,24,0,1,6,
    1,15,1,14,1,11,1,5,1,1,5,0,1,1,1,2,7,3,1,2,1,1,53,0,1,4,2,5,2,6,2,7,
    3,8,1,3,1,5,1,10,2,11,2,12,2,13,2,14,2,15,1,5,10,0,1,8,4,15,1,9,255,0,255,0,
    228,0,1,1,1,2,3,3,1,1,36,0,1,5,1,8,1,9,3,10,1,13,11,14,1,11,3,0,1,3,1,15,
    2,14,1,15,1,5,1,2,1,13,1,14,6,15,1,6,1,1,1,11,1,15,3,14,1,7,1,0,1,2,3,14,
    1,15,1,7,1,0,1,1,1,12,3,14,5,15,1,13,1,2,2,0,1,6,2,15,1,11,4,0,1,6,1,14,
    7,15,1,10,1,1,14,0,1,3,1,14,2,15,1,13,1,1,1,2,1,1,9,0,1,2,1,4,2,5,1,7,
    1,4,5,0,1,8,1,13,1,6,1,5,1,7,1,8,2,2,2,5,1,4,1,6,1,9,1,11,3,13,2,14,
    2,13,1,11,1,10,1,7,1,5,1,4,1,3,1,1,48,0,1,4,2,5,2,6,2,7,3,8,1,9,2,10,
    2,11,2,12,2,13,2,14,2,15,1,14,1,3,10,0,1,7,1,14,3,15,1,5,255,0,255,0,227,0,1,2,
    1,3,2,4,1,5,1,6,1,7,2,8,1,6,1,5,1,4,2,3,1,2,2,1,24,0,1,4,6,15,12,14,
    1,15,1,4,2,0,1,2,1,13,2,14,1,15,1,8,1,0,1,11,7,15,1,8,1,0,1,10,1,15,3,14,
    1,8,1,0,1,2,3,14,1,15,1,6,1,0,1,4,1,13,2,14,6,15,1,7,2,0,1,2,1,14,1,15,
    1,14,1,3,3,0,1,3,1,13,9,15,1,10,1,1,11,0,1,1,1,4,1,7,1,14,3,15,1,11,1,10,
    1,7,1,2,5,0,1,1,1,6,1,7,1,11,1,13,3,15,1,7,4,0,1,7,1,15,1,9,5,0,1,3,
    1,13,1,15,1,14,2,15,9,14,3,15,1,14,1,12,1,9,1,7,1,4,1,2,2,5,6,6,1,5,1,4,
    1,2,34,0,1,4,2,5,2,6,2,7,2,8,2,9,2,10,2,11,2,12,2,13,2,14,3,15,1,11,11,0,
    1,5,1,13,2,15,1,12,1,1,255,0,255,0,231,0,1,3,1,6,1,8,1,10,1,14,2,15,1,13,1,12,
    2,11,1,10,1,9,2,8,1,4,19,0,1,2,1,12,19,14,1,12,2,0,1,1,1,8,1,15,2,14,1,13,
    1,1,1,9,7,15,1,11,1,1,1,10,1,15,3,14,1,9,1,0,1,3,1,15,2,14,1,15,1,6,1,0,
    1,7,3,14,6,15,1,5,2,0,1,11,2,15,1,6,4,0,1,10,11,15,1,9,1,1,6,0,1,1,1,3,
    1,7,1,8,1,11,1,14,5,15,1,13,1,5,1,4,1,2,3,0,1,2,1,7,1,11,3,15,2,14,1,13,
    1,14,1,4,3,0,1,4,1,15,1,14,1,6,1,0,2,1,1,0,1,3,1,9,1,13,10,14,3,15,1,14,
    1,13,2,11,1,13,2,15,1,13,1,12,1,13,1,14,5,15,2,14,1,13,1,11,1,8,2,7,1,6,1,2,
    29,0,1,4,2,5,2,6,2,7,2,8,2,9,2,10,2,11,2,12,2,13,2,14,4,15,1,6,11,0,1,3,
    1,12,2,15,1,6,255,0,149,0,1,1,29,0,1,1,255,0,55,0,1,3,1,5,1,9,1,14,7,15,1,13,
    1,9,1,5,17,0,1,3,1,15,19,14,1,15,1,6,2,0,1,3,1,15,2,14,1,15,1,3,1,8,7,15,
    1,14,1,3,1,8,1,15,3,14,1,10,1,0,1,5,1,15,2,14,1,15,1,6,1,0,1,10,1,15,1,14,
    6,15,1,14,1,4,1,0,1,8,2,15,1,11,4,0,1,4,1,14,4,15,1,4,1,8,6,15,1,7,4,0,
    1,2,1,8,1,11,1,13,3,15,1,12,1,8,1,14,3,15,1,12,5,0,1,6,1,12,2,15,6,14,1,12,
    1,3,3,0,1,12,1,14,1,12,1,1,3,0,1,4,1,13,1,15,9,14,1,15,1,13,1,9,1,5,2,4,
    1,3,1,1,1,6,1,13,3,14,1,15,10,14,4,15,1,14,1,12,1,9,1,7,1,5,1,1,25,0,1,4,
    2,5,2,6,2,7,2,8,2,9,2,10,2,11,2,12,2,13,2,14,4,15,1,14,1,3,11,0,1,3,1,10,
    2,13,1,3,255,0,148,0,1,1,29,0,1,1,255,0,58,0,1,3,1,6,1,11,6,14,1,15,1,13,1,10,
    1,5,16,0,1,6,1,15,19,14,1,13,2,0,1,2,1,13,2,14,1,15,1,5,1,7,1,14,7,15,1,5,
    1,6,1,15,3,14,1,11,1,0,1,5,1,15,2,14,1,15,1,5,1,0,1,12,1,15,1,14,6,15,1,10,
    1,1,1,3,1,14,1,15,1,14,1,2,3,0,1,2,1,11,4,15,1,9,1,0,1,1,1,11,5,15,1,14,
    1,4,1,0,1,4,1,10,1,13,3,15,1,13,1,8,1,4,1,2,1,0,1,12,4,15,1,7,1,0,1,1,
    1,0,1,6,2,15,7,14,1,15,1,9,1,1,2,0,1,3,2,14,1,10,1,0,1,1,1,0,1,4,1,13,
    1,15,8,14,1,15,1,13,1,5,1,3,1,1,3,0,1,1,1,9,1,12,11,14,2,15,1,14,1,12,4,10,
    1,11,1,13,2,14,1,13,1,11,1,8,1,3,23,0,1,4,2,5,2,6,2,7,2,8,2,9,2,10,2,11,
    2,12,2,13,2,14,5,15,1,11,12,0,1,1,1,4,1,15,1,12,1,2,255,0,255,0,238,0,1,1,1,4,
    1,9,6,14,1,15,1,13,1,11,1,4,14,0,1,1,1,10,1,15,19,14,1,6,1,0,1,1,1,9,1,15,
    1,14,1,15,1,10,1,6,1,13,7,15,2,7,1,15,3,14,1,12,1,0,1,7,1,15,2,14,1,15,1,4,
    1,2,1,13,2,14,6,15,1,7,1,0,1,11,2,15,1,8,4,0,1,7,4,15,1,14,1,2,2,0,1,2,
    1,14,5,15,1,13,1,11,1,14,3,15,1,13,1,11,1,3,4,0,1,12,4,15,1,10,2,0,1,1,1,12,
    1,15,8,14,1,15,1,6,3,0,1,9,2,14,1,5,2,0,1,2,1,12,1,15,8,14,1,15,1,11,1,3,
    5,0,1,6,1,13,1,14,1,15,10,14,1,11,1,7,1,4,1,2,6,1,2,2,1,4,1,8,1,11,1,13,
    1,14,1,7,22,0,1,4,2,5,2,6,2,7,2,8,2,9,2,10,2,11,2,12,2,13,2,14,6,15,1,7,
    13,0,1,5,1,15,1,11,1,1,255,0,255,0,240,0,1,2,1,9,1,13,7,14,1,10,1,2,5,0,1,1,
    1,3,1,2,5,0,1,3,1,13,19,14,1,12,2,0,1,5,1,15,3,14,1,5,1,12,7,15,1,10,1,8,
    4,14,1,12,1,0,1,8,1,15,2,14,1,15,1,4,1,5,2,14,7,15,1,4,1,6,2,15,1,13,1,1,
    3,0,1,3,5,15,1,3,4,0,1,4,9,15,1,11,1,4,1,2,1,10,1,6,4,0,1,11,4,15,1,12,
    1,2,1,0,1,5,1,14,1,15,9,14,1,5,3,0,1,12,1,15,1,12,2,0,1,1,1,9,1,15,9,14,
    1,9,1,1,4,0,1,1,1,9,11,14,1,13,1,10,1,4,1,1,13,0,2,1,1,3,1,2,22,0,1,4,
    2,5,2,6,2,7,2,8,2,9,2,10,2,11,2,12,2,13,2,14,6,15,1,14,1,4,13,0,1,7,1,15,
    1,8,1,3,255,0,255,0,241,0,1,2,1,9,1,13,6,14,1,13,1,6,4,0,1,8,2,14,1,13,3,12,
    1,7,1,0,1,5,1,15,19,14,1,7,1,0,1,4,3,14,1,15,1,4,1,11,7,15,1,13,1,10,1,13,
    3,14,1,12,1,0,1,9,3,14,1,15,1,4,1,7,1,15,1,14,6,15,1,12,1,5,1,12,2,15,1,6,
    3,0,1,1,1,10,4,15,1,10,6,0,1,8,6,15,1,13,1,4,3,0,1,9,1,11,4,0,1,11,5,15,
    1,7,1,0,1,7,2,15,8,14,1,13,1,4,2,0,1,5,2,14,1,10,2,0,1,4,1,15,8,14,1,15,
    1,10,5,0,1,2,1,11,11,14,1,11,1,4,42,0,1,4,2,5,2,6,2,7,2,8,2,9,2,10,3,11,
    1,9,1,7,1,6,1,7,1,8,1,11,1,13,5,15,1,12,13,0,1,2,2,9,1,7,1,1,255,0,255,0,
    242,0,1,3,1,10,7,14,1,12,1,4,1,0,1,2,1,12,1,15,1,12,4,14,1,13,1,5,1,0,1,8,
    18,14,1,15,1,12,1,1,1,2,1,11,2,14,1,15,1,9,1,11,1,14,6,15,1,14,1,11,1,13,3,14,
    1,12,1,0,1,11,3,14,1,15,1,3,1,9,8,15,2,8,2,15,1,12,4,0,1,4,4,15,1,13,1,2,
    5,0,1,2,1,11,6,15,1,14,1,5,1,7,2,0,1,5,1,15,1,5,3,0,1,10,5,15,1,9,1,0,
    1,10,2,15,7,14,1,15,1,11,1,2,2,0,1,11,1,15,1,14,1,4,1,0,1,2,1,11,9,14,1,12,
    1,2,4,0,1,3,1,13,1,15,9,14,1,13,1,8,44,0,1,4,2,5,2,6,2,7,2,8,4,9,1,7,
    1,3,8,0,1,2,1,7,1,13,1,14,2,15,1,8,255,0,211,0,1,2,255,0,47,0,1,1,1,0,1,4,
    1,12,1,14,1,15,5,14,1,6,1,5,1,14,1,12,1,0,1,8,4,14,1,13,1,3,1,1,1,11,1,15,
    18,14,1,9,1,0,1,8,1,15,2,14,1,12,1,9,1,13,7,15,2,13,3,14,1,12,1,0,1,11,4,14,
    1,5,1,10,8,15,1,10,1,12,2,15,1,5,2,2,1,4,1,8,1,14,4,15,1,5,4,0,1,1,1,7,
    11,15,1,5,1,0,1,3,1,15,1,9,3,0,1,9,5,15,1,12,1,3,1,10,2,15,7,14,1,15,1,9,
    1,1,1,0,1,2,1,13,1,15,1,13,2,0,1,6,1,15,9,14,1,5,4,0,1,5,1,13,10,14,1,12,
    1,4,45,0,1,4,2,5,2,6,2,7,3,8,1,6,1,2,14,0,1,4,1,12,1,15,1,14,1,4,255,0,
    255,0,255,0,7,0,1,8,1,12,1,15,5,14,1,13,1,15,1,6,2,0,1,7,3,14,1,15,1,12,1,2,
    1,4,1,13,17,14,1,15,1,13,1,1,1,4,1,15,3,14,1,10,1,13,7,15,5,14,1,12,1,1,1,12,
    3,14,1,13,1,8,1,12,7,15,1,14,1,13,2,15,1,14,1,13,9,15,1,12,1,6,1,2,1,0,1,3,
    1,12,4,15,1,11,1,14,6,15,1,12,1,0,1,2,1,11,1,15,1,4,2,0,1,8,5,15,1,14,1,8,
    1,12,2,15,7,14,1,15,1,7,2,0,1,7,2,14,1,9,1,0,1,1,1,12,9,14,1,10,4,0,1,6,
    11,14,1,11,1,2,46,0,1,4,2,5,2,6,1,7,2,6,1,3,19,0,1,6,1,14,1,10,255,0,203,0,
    1,1,255,0,59,0,1,2,1,9,1,13,6,14,1,7,1,2,2,0,1,6,1,13,1,14,1,13,1,15,1,8,
    1,0,1,9,1,15,18,14,1,7,1,3,1,13,5,14,8,15,4,14,1,12,1,3,1,12,3,14,1,12,1,10,
    1,13,24,15,1,13,1,7,4,15,1,13,1,6,1,2,1,11,6,15,1,14,1,3,1,0,1,8,1,15,1,9,
    1,1,1,0,1,7,6,15,1,13,1,14,2,15,7,14,1,15,1,6,2,0,1,10,1,15,1,14,1,3,1,0,
    1,6,1,15,8,14,1,13,1,2,3,0,1,5,11,14,1,9,1,1,47,0,1,4,2,5,1,6,1,5,1,4,
    1,1,22,0,1,5,1,13,1,3,255,0,180,0,1,1,20,0,2,1,255,0,61,0,1,5,1,13,1,15,1,14,
    1,13,1,14,1,13,1,15,1,6,1,2,2,0,1,5,1,13,1,14,1,15,1,7,1,0,1,9,1,15,18,14,
    1,6,1,2,1,9,1,15,4,14,9,15,3,14,1,12,1,2,1,12,2,14,1,15,1,12,1,11,1,14,10,15,
    2,14,17,15,1,11,1,3,1,4,1,13,8,15,1,9,1,0,1,7,1,15,1,14,1,3,1,0,1,7,10,15,
    7,14,1,13,1,5,1,0,1,4,1,13,1,15,1,12,2,0,1,13,9,14,1,7,3,0,1,4,1,13,9,14,
    1,15,1,8,49,0,1,4,1,5,1,4,1,2,25,0,1,3,1,11,1,5,255,0,180,0,2,1,255,0,55,0,
    1,1,1,0,2,1,24,0,1,4,1,11,1,9,1,11,1,14,2,13,1,10,1,11,1,6,2,0,1,3,1,12,
    1,14,1,10,1,7,1,11,18,14,1,10,1,3,1,1,1,7,1,13,1,12,4,14,10,15,1,14,1,13,1,4,
    1,12,3,13,2,12,10,15,1,14,1,7,1,4,1,6,1,8,1,14,13,15,1,12,1,3,1,8,3,15,1,11,
    1,14,5,15,1,12,1,1,1,5,2,15,1,8,1,1,1,5,10,15,6,14,1,15,1,12,1,3,1,0,1,8,
    1,15,1,14,1,7,1,0,1,4,1,15,8,14,1,13,1,1,2,0,1,4,1,13,10,14,1,7,25,0,1,1,
    24,0,1,3,1,2,27,0,1,1,1,9,1,5,255,0,189,0,2,1,28,0,1,1,255,0,16,0,1,3,1,4,
    1,1,2,3,1,1,23,0,1,1,1,8,1,6,1,11,1,15,2,13,1,14,1,15,1,14,2,8,1,7,1,11,
    1,13,1,14,1,15,1,14,1,11,1,7,1,14,2,15,13,14,1,8,2,5,1,7,1,9,1,8,1,13,3,14,
    10,15,2,14,1,7,1,11,3,12,1,13,1,14,10,15,1,9,3,0,1,1,1,14,13,15,1,12,1,11,2,15,
    1,12,1,6,1,1,1,9,6,15,1,5,1,2,1,13,1,15,1,14,1,2,1,3,11,15,5,14,1,15,1,10,
    1,1,1,2,1,11,1,15,1,14,1,2,1,0,1,12,9,14,1,7,2,0,1,3,1,13,9,14,1,15,1,7,
    23,0,1,4,1,6,1,3,1,1,29,0,1,1,24,0,1,8,1,7,255,0,190,0,1,1,28,0,1,1,2,0,
    1,1,255,0,12,0,1,3,1,8,1,7,1,0,1,1,1,2,1,1,1,0,1,1,1,4,1,7,5,6,1,3,
    1,0,1,5,1,8,1,4,1,1,1,2,1,1,6,0,1,1,1,3,1,2,1,4,1,11,1,14,1,13,3,14,
    3,15,3,14,1,13,2,14,1,3,1,9,1,11,1,10,1,12,12,14,1,13,1,11,1,13,1,8,2,3,1,10,
    1,15,2,14,9,15,2,14,1,13,1,6,1,11,1,10,1,12,2,14,10,15,1,14,1,4,1,0,1,1,1,0,
    1,10,17,15,1,9,1,2,2,0,1,2,1,13,5,15,1,10,1,0,1,10,2,15,1,7,1,3,1,14,10,15,
    5,14,1,15,1,9,1,0,1,6,2,14,1,12,1,1,1,3,9,14,1,13,1,2,1,0,1,2,1,12,1,15,
    8,14,1,15,1,8,21,0,1,2,1,7,1,9,1,6,1,3,1,1,26,0,1,1,2,3,3,5,1,2,22,0,
    2,7,1,0,1,1,4,0,1,5,1,9,1,11,1,7,1,3,10,4,1,3,128,0,1,1,1,2,12,0,2,1,
    255,0,56,0,1,1,255,0,12,0,1,7,1,12,1,11,1,10,4,11,1,12,1,13,3,14,3,12,1,11,1,10,
    1,13,1,14,1,13,3,12,1,10,1,8,1,3,7,0,1,6,1,12,1,10,5,14,1,12,2,4,1,9,1,15,
    2,14,1,12,1,1,1,0,1,1,1,9,14,14,1,15,1,10,1,6,1,7,1,8,3,11,9,15,3,14,1,9,
    1,14,1,13,1,14,12,15,1,9,1,1,2,3,1,7,17,15,1,14,1,4,1,0,1,1,2,0,1,7,5,15,
    1,14,1,3,1,7,2,15,1,13,1,3,1,14,10,15,5,14,1,15,1,8,1,0,1,9,1,15,1,14,1,7,
    1,0,1,11,8,14,1,15,1,8,2,0,1,11,1,15,9,14,1,9,1,1,18,0,1,1,1,6,2,11,1,7,
    1,4,1,1,27,0,1,3,1,4,1,5,2,6,3,7,1,6,1,5,20,0,2,7,3,0,1,5,1,10,1,11,
    1,14,3,15,1,13,8,14,3,13,1,10,1,1,126,0,1,2,1,4,1,1,11,0,1,5,1,4,255,0,255,0,
    63,0,1,3,2,6,1,8,1,11,1,10,1,13,8,15,4,14,1,13,3,12,4,14,4,15,1,14,1,13,1,10,
    2,4,1,3,3,0,1,3,2,8,1,10,3,14,1,15,1,11,2,0,1,1,1,10,2,14,1,15,1,10,1,9,
    1,10,1,12,15,14,1,13,3,12,1,11,1,10,1,12,9,15,3,14,1,10,1,15,1,14,13,15,1,13,1,12,
    2,14,19,15,1,12,1,3,4,0,1,12,5,15,1,9,1,6,3,15,1,6,1,13,10,15,6,14,1,5,1,2,
    1,13,1,14,1,15,1,3,1,2,10,14,1,2,1,0,1,10,1,15,9,14,1,11,1,1,17,0,1,4,1,10,
    2,13,1,7,1,3,30,0,1,4,2,5,2,6,2,7,2,8,1,9,1,8,3,7,1,8,1,5,1,1,13,0,
    1,5,1,7,1,6,1,12,1,13,1,14,19,15,1,10,1,1,125,0,1,1,1,6,1,3,11,0,1,7,1,5,
    255,0,60,0,2,1,114,0,1,4,1,9,1,1,1,0,1,2,1,1,4,0,1,3,1,0,1,2,1,3,83,0,
    1,2,1,8,1,11,1,6,3,0,1,1,1,7,1,5,23,0,2,1,2,0,3,1,5,0,1,7,1,13,18,14,
    2,12,1,13,11,14,1,13,1,14,1,12,1,3,3,1,1,4,1,3,1,6,1,13,3,14,1,12,1,2,2,1,
    1,8,1,15,25,14,1,12,1,13,1,14,9,15,3,14,1,12,3,14,36,15,1,12,1,2,3,1,1,3,5,15,
    1,14,1,8,1,12,2,15,2,14,10,15,4,14,1,15,1,13,1,2,1,5,2,15,1,12,1,1,1,10,8,14,
    1,15,1,10,1,1,1,9,1,15,9,14,1,12,1,1,9,0,1,1,2,0,4,1,1,8,1,13,1,14,1,13,
    1,6,3,1,1,0,17,1,2,2,2,1,3,0,4,1,1,13,16,15,1,14,1,11,1,3,9,0,1,4,1,10,
    2,14,24,15,1,10,1,1,124,0,1,1,1,7,1,5,11,0,1,9,1,5,255,0,177,0,1,1,1,0,1,1,
    1,5,1,4,3,0,1,5,1,8,86,0,1,6,1,12,1,7,1,1,3,0,1,6,1,5,24,0,1,2,1,3,
    1,1,1,0,1,2,1,3,1,2,2,0,1,4,2,5,1,9,3,13,15,14,1,15,1,9,1,6,1,8,13,14,
    1,15,1,12,2,6,1,5,1,3,1,1,2,0,1,11,3,14,1,12,1,6,1,8,1,12,29,14,9,15,3,14,
    1,13,3,14,25,15,2,14,10,15,1,11,4,3,1,10,5,15,1,11,1,12,14,15,4,14,1,15,1,12,1,3,
    1,9,2,15,1,6,1,3,1,13,8,14,1,15,1,3,1,6,11,14,1,2,1,0,1,2,10,0,1,3,2,4,
    1,12,3,15,1,5,4,3,1,1,19,3,1,2,3,0,1,2,5,3,20,15,1,11,1,2,4,0,1,5,1,11,
    1,14,13,15,12,14,4,15,1,10,1,1,124,0,1,9,1,6,10,0,1,1,1,9,1,5,255,0,255,0,17,0,
    1,4,1,12,1,7,1,1,3,0,1,4,1,3,25,0,1,3,1,4,1,1,1,0,1,3,2,5,1,4,1,9,
    2,11,2,12,1,11,2,12,2,13,7,12,6,13,1,14,3,5,15,14,1,15,1,12,1,10,1,9,1,2,1,0,
    1,1,1,2,2,8,1,9,1,13,4,14,1,12,1,13,8,14,1,15,17,14,9,15,7,14,10,15,1,12,2,5,
    1,10,11,15,1,5,1,8,11,15,1,9,3,5,1,3,1,14,20,15,4,14,1,15,1,9,1,5,2,14,1,15,
    1,5,1,7,8,14,1,15,1,10,1,5,1,13,10,14,1,3,12,0,1,2,1,7,1,14,3,15,1,12,5,5,
    1,4,18,5,1,3,2,0,1,1,1,3,7,5,21,15,1,14,1,6,1,4,1,11,1,14,13,15,1,14,1,11,
    1,7,1,3,8,2,1,1,1,3,1,11,5,15,1,10,1,1,123,0,1,10,1,7,10,0,1,2,1,10,1,4,
    255,0,30,0,1,2,240,0,1,2,1,10,1,7,1,1,3,0,2,2,25,0,1,1,1,5,1,4,2,0,1,4,
    1,7,2,9,1,10,1,9,2,10,5,6,1,5,3,0,1,2,9,6,1,7,3,6,1,5,1,15,14,14,1,12,
    1,11,1,14,1,11,1,6,5,7,1,15,4,14,1,12,1,7,1,12,2,13,5,14,2,15,18,14,7,15,7,14,
    10,15,1,8,3,7,10,15,1,13,1,12,13,15,2,7,1,6,1,2,1,6,20,15,4,14,1,15,2,7,1,15,
    1,14,1,11,1,7,1,11,1,15,7,14,1,15,1,8,1,12,1,15,9,14,1,4,11,0,1,2,1,8,5,15,
    1,9,10,7,1,10,1,14,1,10,10,7,1,5,1,2,1,0,1,1,1,4,9,7,12,15,1,14,1,13,1,11,
    1,10,1,13,18,15,1,14,1,13,1,9,1,6,1,2,11,0,1,1,1,11,7,15,1,10,1,1,122,0,1,10,
    1,7,10,0,1,4,1,12,1,4,255,0,94,0,1,2,1,3,175,0,1,8,1,7,32,0,1,1,1,7,1,4,
    1,0,1,1,1,4,1,8,1,5,1,4,1,3,1,1,1,2,1,8,4,7,1,8,1,3,2,0,1,1,1,7,
    9,8,1,7,1,4,1,3,2,1,1,14,3,15,14,14,1,15,6,8,1,15,6,14,1,10,1,9,1,10,1,12,
    2,13,1,14,3,15,18,14,7,15,7,14,9,15,1,13,3,8,1,14,26,15,1,8,1,6,1,3,1,8,1,13,
    19,15,4,14,1,13,1,8,1,10,1,14,1,15,2,8,9,14,2,13,9,14,1,15,1,6,10,0,1,1,1,7,
    1,14,4,15,1,13,7,8,1,9,1,13,1,14,5,15,9,8,1,4,2,1,1,4,3,8,1,12,1,14,3,15,
    1,14,1,11,1,8,10,15,1,13,1,9,1,4,1,2,1,0,1,2,1,6,15,15,1,14,1,11,1,8,1,5,
    1,1,13,0,1,2,1,11,9,15,1,9,122,0,2,10,10,0,1,5,1,13,1,3,255,0,94,0,1,3,1,5,
    174,0,1,6,1,7,33,0,1,1,1,9,1,4,1,2,1,5,1,6,1,9,1,1,3,0,1,4,5,9,1,7,
    1,1,2,0,1,6,7,9,1,10,1,8,1,5,1,1,2,0,1,3,1,8,1,10,1,11,1,10,1,12,1,15,
    13,14,1,15,6,10,1,14,1,13,8,14,1,12,2,11,1,13,3,15,18,14,7,15,7,14,9,15,4,10,15,15,
    1,14,1,10,10,15,1,13,1,5,1,8,2,10,19,15,3,14,1,15,1,12,1,10,3,14,2,10,1,15,19,14,
    1,10,1,5,1,1,8,0,1,5,1,11,5,15,1,12,5,10,1,12,1,14,9,15,1,12,6,10,1,7,1,2,
    1,1,1,5,1,9,1,10,1,11,4,15,1,13,4,10,1,9,1,14,6,15,1,14,1,10,1,7,1,3,1,2,
    1,5,1,7,1,11,1,14,13,15,1,12,1,9,1,8,1,4,10,0,6,1,1,2,1,11,10,15,1,14,1,4,
    121,0,1,9,1,12,1,2,9,0,1,6,1,14,1,3,255,0,255,0,14,0,1,4,1,8,1,1,33,0,1,2,
    1,10,1,5,1,1,1,2,1,6,1,7,1,1,3,0,1,5,1,11,1,10,3,11,1,3,2,0,1,2,8,11,
    1,7,1,2,2,0,1,3,1,7,1,12,4,11,1,12,1,9,1,13,1,15,12,14,3,15,2,13,1,11,2,5,
    1,8,7,14,1,13,4,14,2,15,19,14,6,15,4,14,2,13,1,14,8,15,1,14,3,12,16,15,3,12,10,15,
    1,10,4,12,18,15,4,14,2,12,2,15,2,12,1,13,18,14,1,15,3,12,1,10,1,5,5,0,1,3,1,9,
    7,15,2,12,1,13,15,15,4,12,1,9,1,4,1,2,1,5,1,10,2,12,4,15,6,12,1,11,1,12,5,15,
    1,12,1,10,1,8,2,6,1,9,1,14,14,15,1,12,1,7,1,5,4,0,1,1,1,2,1,3,2,4,2,5,
    1,6,1,8,7,9,1,13,11,15,1,14,1,7,121,0,1,9,1,14,1,3,9,0,1,6,1,14,1,2,255,0,
    255,0,14,0,1,6,1,1,34,0,1,3,1,11,1,4,2,0,1,8,1,6,3,0,1,1,1,7,3,12,1,13,
    1,9,1,1,2,0,1,10,7,12,1,7,2,0,1,2,1,6,1,12,1,13,3,12,1,13,1,12,1,7,1,1,
    1,4,1,8,1,13,1,15,4,14,1,15,9,14,1,15,1,12,2,0,1,4,1,12,11,14,2,15,18,14,7,15,
    4,14,2,12,1,13,1,14,7,15,1,13,1,9,2,13,8,15,1,13,1,14,7,15,3,13,10,15,4,13,19,15,
    3,14,2,13,2,15,2,13,1,15,8,14,2,15,8,14,6,13,1,9,1,3,1,0,1,1,1,6,1,13,26,15,
    1,14,2,13,1,7,1,4,1,5,1,11,2,13,4,15,10,13,3,15,1,14,1,12,1,11,1,9,1,12,13,15,
    1,14,1,12,1,14,2,15,1,12,1,2,1,4,1,5,1,7,2,8,1,10,1,11,1,13,1,14,24,15,1,14,
    1,6,121,0,1,9,1,15,1,5,9,0,1,7,1,14,1,3,255,0,255,0,13,0,1,4,1,2,35,0,1,3,
    1,11,1,3,2,0,1,10,1,4,3,0,1,1,1,9,2,13,2,14,1,4,2,0,1,2,2,13,4,14,1,15,
    1,8,2,0,1,6,1,11,1,15,4,14,1,15,1,10,1,4,3,0,1,2,5,14,3,15,1,12,1,8,1,6,
    1,3,6,0,1,4,1,9,1,14,11,15,1,13,2,10,1,8,3,7,1,13,9,15,1,14,1,7,2,0,1,1,
    1,0,1,3,1,8,1,9,1,12,1,14,1,13,1,11,1,8,1,3,4,0,1,3,1,8,2,15,1,11,1,4,
    1,0,2,1,1,11,29,15,1,11,10,15,2,8,1,14,23,15,1,10,1,4,5,0,1,3,1,5,1,6,1,9,
    1,13,11,15,1,13,1,7,5,0,1,4,24,15,1,12,2,8,1,12,21,15,2,14,13,15,1,13,1,11,1,10,
    2,9,1,14,3,15,1,13,1,14,16,15,1,14,1,13,1,14,13,15,1,14,1,6,121,0,1,9,1,15,1,4,
    9,0,1,9,1,13,1,3,7,0,2,2,255,0,255,0,4,0,1,2,36,0,1,4,1,10,1,1,2,0,1,10,
    1,3,4,0,1,8,3,14,1,10,1,1,2,0,1,9,5,14,1,15,1,10,1,0,1,3,1,10,1,14,1,15,
    3,14,1,15,1,13,1,6,1,1,4,0,1,10,4,14,1,15,1,14,1,8,1,5,1,3,4,0,1,1,2,0,
    1,3,1,10,1,13,11,15,1,12,1,6,1,3,2,1,4,0,1,3,1,7,1,14,7,15,1,13,1,1,3,0,
    1,7,1,13,3,15,1,14,1,12,1,14,1,15,1,13,1,11,1,9,1,8,1,3,2,0,1,6,2,15,1,13,
    1,5,2,0,1,2,1,12,27,15,1,14,11,15,1,12,23,15,1,14,1,6,1,1,10,0,1,3,1,5,1,9,
    1,14,10,15,1,10,1,3,2,0,1,1,1,12,23,15,1,12,2,11,38,15,1,14,2,12,1,13,1,14,21,15,
    1,14,2,13,14,15,1,14,1,6,121,0,1,8,1,15,1,6,9,0,1,9,1,14,1,3,7,0,1,6,1,7,
    255,0,82,0,1,2,1,10,33,0,1,2,178,0,1,4,1,11,1,1,2,0,1,10,1,3,4,0,1,7,1,15,
    1,13,1,14,1,8,1,1,1,0,1,1,1,13,1,15,3,14,1,15,1,12,1,2,1,6,1,13,1,15,4,14,
    1,15,1,10,1,3,5,0,1,4,2,14,1,15,2,14,1,15,1,7,8,0,1,2,1,9,1,13,11,15,1,14,
    1,7,1,2,10,0,1,3,1,9,1,14,6,15,1,11,1,1,1,2,1,11,13,15,1,13,1,11,1,7,1,0,
    1,3,1,14,1,15,1,14,1,6,2,0,1,2,1,13,61,15,1,9,1,3,14,0,1,1,1,3,1,5,1,12,
    9,15,1,13,1,6,1,0,1,7,24,15,1,14,66,15,1,13,1,12,1,14,14,15,1,14,1,6,120,0,1,1,
    1,9,1,15,1,9,1,1,7,0,1,1,1,10,1,13,1,3,7,0,1,8,1,11,1,1,255,0,81,0,1,1,
    1,3,212,0,1,4,1,10,1,1,2,0,1,9,1,3,4,0,1,5,3,14,1,8,1,0,1,1,1,8,1,13,
    5,14,2,9,6,14,1,13,1,6,1,1,6,0,1,11,4,14,1,15,1,11,1,1,6,0,1,1,1,8,1,13,
    12,15,1,12,1,4,13,0,1,4,1,14,7,15,1,12,1,11,17,15,1,12,1,5,1,2,1,13,1,15,1,14,
    1,5,2,0,1,4,1,14,58,15,1,12,1,6,19,0,1,1,1,4,1,10,8,15,1,14,1,9,1,13,91,15,
    2,14,15,15,1,14,1,6,120,0,1,1,1,9,1,15,1,11,1,2,7,0,1,2,1,11,1,13,1,3,6,0,
    1,1,1,10,1,14,1,4,255,0,109,0,2,1,184,0,1,4,1,9,3,0,1,9,1,3,4,0,1,4,2,14,
    1,15,1,6,2,0,1,11,5,14,2,13,6,14,1,10,1,1,7,0,1,3,1,13,2,14,1,15,1,14,1,15,
    1,9,4,0,1,1,1,0,1,6,1,13,13,15,1,11,1,1,14,0,1,9,29,15,1,10,1,6,1,13,1,15,
    1,14,1,5,2,0,1,6,57,15,1,9,1,1,22,0,1,1,1,4,1,10,117,15,1,14,1,6,120,0,1,2,
    1,11,1,14,1,13,1,3,7,0,1,3,1,12,1,13,1,3,6,0,1,2,1,12,1,15,1,9,255,0,255,0,
    40,0,1,4,1,9,3,0,1,6,1,4,4,0,1,3,3,14,1,5,1,0,1,3,1,13,11,14,1,13,1,6,
    9,0,1,10,1,15,3,14,1,15,1,13,1,3,4,0,1,5,1,13,6,15,2,14,6,15,1,13,1,2,14,0,
    1,3,1,13,1,15,1,14,1,7,1,14,26,15,1,13,1,11,2,15,1,14,1,4,2,0,1,9,54,15,1,14,
    1,4,27,0,1,4,1,11,96,15,2,14,2,13,2,12,2,11,1,9,2,8,1,7,1,6,1,5,1,9,1,14,
    5,15,1,11,1,3,118,0,1,2,1,11,1,14,1,15,1,4,7,0,1,3,1,12,1,14,1,4,6,0,1,2,
    1,13,1,14,1,12,1,3,255,0,255,0,39,0,1,6,1,9,3,0,1,4,1,1,4,0,1,3,3,14,1,5,
    1,0,1,8,11,14,1,12,1,1,10,0,1,11,1,15,3,14,1,15,1,10,2,0,1,1,1,4,1,12,6,15,
    1,14,1,11,1,6,1,12,6,15,1,4,15,0,1,6,1,15,1,13,1,2,1,0,1,4,1,13,30,15,1,14,
    1,4,2,0,1,11,52,15,1,10,1,2,14,0,5,1,1,3,1,4,1,5,1,7,1,9,1,10,1,8,1,6,
    1,5,1,4,1,3,1,6,1,13,83,15,1,13,1,11,1,9,2,8,1,7,1,6,1,5,2,4,2,3,1,1,
    13,0,1,2,1,8,1,14,4,15,1,14,1,6,117,0,1,2,1,11,1,14,1,15,1,6,7,0,1,3,1,13,
    1,14,1,4,6,0,1,3,1,14,1,13,1,15,1,6,255,0,74,0,2,1,218,0,1,3,1,8,3,0,1,3,
    1,1,4,0,1,3,3,14,1,5,1,0,1,11,1,15,9,14,1,10,1,1,10,0,1,6,6,14,1,5,1,1,
    1,4,1,11,6,15,1,14,1,10,1,4,1,0,1,7,6,15,1,9,15,0,1,1,1,11,1,14,1,2,3,0,
    1,4,32,15,1,4,1,0,1,2,1,13,49,15,1,14,1,5,10,0,1,1,1,2,1,3,1,6,1,8,1,10,
    1,11,1,13,1,14,13,15,2,14,53,15,1,14,29,15,1,13,1,10,1,8,1,6,1,4,2,2,1,1,20,0,
    1,1,1,8,1,12,4,15,1,8,116,0,1,2,1,11,1,14,1,15,1,7,7,0,1,4,2,14,1,4,6,0,
    1,3,1,15,1,13,1,15,1,11,1,2,255,0,255,0,38,0,1,2,1,6,1,1,8,0,1,2,2,14,1,13,
    2,3,1,12,7,14,1,15,1,13,1,6,12,0,1,9,1,15,2,14,2,15,1,13,1,3,1,10,6,15,1,14,
    1,11,1,4,2,0,1,3,1,14,6,15,1,2,15,0,1,6,1,15,1,3,4,0,1,7,33,15,1,4,1,0,
    1,3,1,14,47,15,1,11,1,2,8,0,1,2,1,3,1,4,1,9,1,14,112,15,1,14,1,10,1,7,1,4,
    1,3,1,2,18,0,1,8,1,12,3,15,1,9,1,1,114,0,1,2,1,11,2,14,1,10,1,1,6,0,1,4,
    2,14,1,4,6,0,1,3,1,15,2,14,1,15,1,5,255,0,255,0,39,0,1,2,1,1,8,0,1,2,1,13,
    1,14,1,12,1,2,1,6,1,13,6,14,1,15,1,13,1,4,12,0,1,2,1,11,1,15,2,14,2,15,1,14,
    7,15,1,10,1,4,4,0,1,7,6,15,1,12,15,0,1,1,1,11,1,10,4,0,1,3,35,15,1,4,1,0,
    1,7,45,15,1,14,1,9,6,0,1,2,1,4,1,5,1,8,1,13,121,15,1,12,1,8,1,5,1,3,1,1,
    16,0,1,9,1,12,2,15,1,11,1,2,113,0,1,2,1,11,2,14,1,12,1,2,6,0,1,5,1,15,1,14,
    1,4,6,0,1,6,1,15,2,14,1,15,1,10,1,1,255,0,67,0,1,3,235,0,1,2,1,11,1,14,1,12,
    1,1,1,8,6,14,1,15,1,11,1,3,13,0,1,6,1,14,1,15,1,14,1,15,1,14,7,15,1,11,1,6,
    5,0,1,2,1,13,6,15,1,7,15,0,1,3,1,13,1,5,3,0,1,2,1,14,11,15,1,10,6,8,1,9,
    1,14,16,15,1,5,1,0,1,9,43,15,1,11,1,3,2,0,1,1,1,2,1,4,1,5,1,8,1,12,129,15,
    1,11,1,8,1,5,1,3,14,0,1,2,1,8,1,13,1,15,1,13,1,4,112,0,1,2,1,11,3,14,1,3,
    6,0,1,4,1,15,1,14,1,4,5,0,1,1,1,9,4,14,1,15,1,3,255,0,66,0,1,1,1,3,235,0,
    1,1,1,10,1,14,1,10,1,3,1,11,1,15,5,14,1,9,1,2,14,0,1,9,1,15,2,14,7,15,1,13,
    1,7,1,1,6,0,1,5,7,15,1,2,15,0,1,5,1,12,1,1,3,0,1,11,12,15,1,11,7,0,1,3,
    1,10,16,15,1,7,1,2,1,11,40,15,1,14,1,9,1,3,1,4,2,7,1,10,1,12,99,15,1,14,1,12,
    1,13,34,15,1,13,1,9,1,5,1,1,13,0,1,3,1,8,1,14,1,15,1,6,111,0,1,1,1,10,1,15,
    1,13,1,15,1,3,6,0,1,4,2,15,1,5,5,0,1,1,1,12,4,14,1,15,1,7,1,1,255,0,68,0,
    2,1,13,0,2,1,131,0,1,1,85,0,1,1,1,10,1,14,1,8,1,5,1,13,5,14,1,9,15,0,1,2,
    1,11,1,15,2,14,6,15,1,9,1,3,7,0,1,1,1,10,6,15,1,14,16,0,1,8,1,10,1,0,1,1,
    1,0,1,7,14,15,1,10,1,0,2,1,2,0,2,5,1,9,17,15,1,10,1,8,1,14,39,15,1,14,1,10,
    1,12,104,15,1,14,1,10,1,6,1,3,1,5,1,8,1,9,1,11,1,12,1,14,30,15,1,11,1,5,14,0,
    1,4,1,10,1,15,1,9,110,0,1,1,1,10,1,15,1,13,1,15,1,5,6,0,1,5,1,14,1,15,1,5,
    5,0,1,1,1,13,5,14,1,15,1,2,255,0,69,0,1,1,13,0,1,1,132,0,1,1,85,0,1,1,1,8,
    1,15,2,6,1,15,4,14,1,11,1,1,15,0,1,6,4,14,4,15,1,12,1,5,9,0,1,2,7,15,1,12,
    1,3,14,0,1,2,1,10,1,4,2,0,1,3,1,14,7,15,1,9,1,4,1,13,5,15,1,7,2,0,1,7,
    1,11,1,14,20,15,1,14,148,15,1,14,1,12,1,8,1,3,2,0,1,1,1,2,1,3,1,4,1,7,1,8,
    1,10,1,13,13,15,1,14,1,9,1,7,1,12,9,15,1,14,1,9,1,1,13,0,1,1,1,4,1,11,1,2,
    109,0,1,1,1,9,1,15,1,14,1,15,1,8,6,0,1,7,2,15,1,5,5,0,1,2,6,14,1,15,1,6,
    255,0,255,0,48,0,1,7,1,15,1,6,1,7,1,15,3,14,1,13,1,2,16,0,1,8,1,15,1,14,5,15,
    1,9,1,2,10,0,1,5,7,15,1,8,1,1,14,0,1,1,1,2,3,0,1,10,7,15,1,7,1,1,1,0,
    1,3,1,13,4,15,1,14,1,8,1,11,175,15,1,14,1,11,1,4,6,0,1,1,1,2,1,3,1,6,1,9,
    1,12,10,15,1,12,1,8,1,5,1,2,1,5,1,9,1,13,7,15,1,11,1,2,14,0,2,1,110,0,1,8,
    1,15,2,14,1,11,1,1,5,0,1,7,1,15,1,14,1,5,5,0,1,2,1,15,6,14,1,13,1,1,255,0,
    79,0,2,1,221,0,1,6,1,15,1,8,1,10,1,15,3,14,1,2,16,0,1,2,1,12,1,15,2,14,2,15,
    1,14,1,4,11,0,1,1,1,10,7,15,1,4,19,0,1,6,1,14,6,15,1,7,4,0,1,5,1,14,31,15,
    1,14,123,15,2,14,1,13,1,12,1,11,1,10,1,9,3,8,2,7,2,8,1,9,2,10,1,11,1,13,1,14,
    8,15,1,14,1,11,1,4,8,0,1,1,1,2,1,3,1,6,1,11,1,14,8,15,1,13,1,10,1,2,1,0,
    1,1,1,2,1,5,1,10,1,14,4,15,1,12,1,2,125,0,1,6,1,15,2,14,1,13,1,2,5,0,1,8,
    2,15,1,5,5,0,1,4,1,15,6,14,1,15,1,5,255,0,255,0,47,0,1,4,1,14,1,9,1,11,1,15,
    1,14,1,15,1,6,17,0,1,8,5,15,1,14,1,1,12,0,1,1,1,13,7,15,1,2,18,0,1,2,1,12,
    6,15,1,7,6,0,1,7,85,15,1,14,1,12,1,10,1,7,1,3,1,1,2,2,1,1,1,4,1,5,1,6,
    1,8,1,9,1,10,1,12,46,15,2,14,1,13,1,11,1,8,1,6,1,4,1,2,6,1,10,0,1,2,1,7,
    1,4,1,1,1,2,1,1,1,5,1,11,6,15,1,14,1,9,1,1,10,0,2,1,1,4,1,10,1,14,7,15,
    1,14,1,9,1,2,2,0,2,1,1,3,1,9,1,14,2,15,1,12,1,1,113,0,2,1,9,0,1,5,1,15,
    2,14,1,15,1,2,4,0,1,1,1,9,1,14,1,15,1,7,5,0,1,7,7,14,1,15,1,11,255,0,255,0,
    47,0,1,4,1,14,1,11,1,13,1,14,1,15,1,10,1,1,15,0,1,1,1,9,2,14,4,15,1,2,13,0,
    1,2,7,15,1,13,1,1,18,0,1,6,6,15,1,7,8,0,1,9,6,15,1,14,1,13,2,11,1,12,1,14,
    67,15,2,14,1,10,1,6,1,3,16,0,1,4,1,13,37,15,3,14,1,12,1,9,1,6,1,3,2,1,22,0,
    1,9,1,8,6,0,1,1,1,6,1,13,5,15,1,13,1,2,13,0,1,1,1,4,1,9,1,14,7,15,1,7,
    5,0,1,1,1,8,1,14,1,15,1,10,93,0,1,1,1,4,1,3,1,2,2,1,9,0,1,7,1,11,6,13,
    1,7,7,0,1,5,3,14,1,15,1,4,4,0,1,1,1,9,1,14,1,15,1,8,5,0,1,9,6,14,2,15,
    1,14,1,2,19,0,1,1,255,0,105,0,2,1,174,0,1,4,1,14,1,13,2,14,1,12,1,2,15,0,1,1,
    1,10,1,15,2,14,3,15,1,6,14,0,1,5,7,15,1,11,1,1,17,0,1,2,1,12,5,15,1,9,8,0,
    1,1,1,11,5,15,1,14,1,5,6,0,1,6,1,12,1,14,61,15,1,14,1,10,1,2,20,1,1,0,1,1,
    1,9,35,15,1,12,1,6,2,1,27,0,1,4,1,13,1,4,9,0,1,3,1,11,1,14,3,15,1,14,1,2,
    16,0,1,4,1,10,1,14,5,15,1,13,1,2,5,0,1,1,1,11,1,15,1,6,94,0,1,3,1,8,1,12,
    2,13,1,12,1,11,1,10,1,7,1,5,1,3,1,9,4,14,1,15,3,14,2,15,1,8,6,0,1,4,3,14,
    1,15,1,7,4,0,1,2,1,11,1,14,1,15,1,8,5,0,1,11,6,14,3,15,1,6,16,0,1,1,1,3,
    1,10,1,11,1,1,255,0,255,0,25,0,1,4,1,15,3,14,1,2,15,0,1,2,1,11,4,14,2,15,1,11,
    1,1,14,0,1,8,7,15,1,9,18,0,1,6,5,15,1,11,8,0,1,1,1,12,7,15,1,12,1,2,7,0,
    1,3,1,12,1,14,57,15,1,14,1,13,2,11,1,12,2,13,2,14,6,15,2,14,1,15,2,14,3,13,2,12,
    2,11,1,9,1,13,37,15,1,13,1,10,1,6,1,4,2,2,1,1,20,0,1,2,1,12,1,11,12,0,1,2,
    1,10,1,14,2,15,1,13,1,2,18,0,1,6,1,13,5,15,1,7,1,1,5,0,1,9,1,14,1,2,97,0,
    1,6,1,10,1,12,1,13,3,15,3,14,1,13,1,10,1,12,3,14,3,15,1,2,5,0,1,4,1,13,3,14,
    1,9,4,0,1,3,1,13,1,14,1,15,1,9,1,1,3,0,1,1,1,13,5,14,4,15,1,9,14,0,1,1,
    1,4,1,10,1,12,1,4,255,0,255,0,27,0,1,4,1,14,1,13,1,15,1,7,15,0,1,2,1,11,1,14,
    2,15,1,14,1,15,1,14,1,15,1,4,15,0,1,10,7,15,1,6,17,0,1,1,1,11,4,15,1,13,8,0,
    1,1,1,11,2,15,1,13,1,8,1,13,4,15,1,10,9,0,1,5,1,12,126,15,1,14,1,13,1,12,1,7,
    1,3,1,2,1,1,15,0,1,1,1,11,1,15,1,5,14,0,1,4,1,11,2,15,1,12,1,2,18,0,1,1,
    1,9,1,13,4,15,1,10,1,2,5,0,1,12,1,11,100,0,1,4,1,8,1,11,1,13,3,14,1,13,1,4,
    1,0,1,8,3,14,2,15,1,7,5,0,1,3,1,12,3,14,1,12,1,1,3,0,1,3,2,14,1,15,1,10,
    1,1,3,0,1,1,6,14,4,15,1,11,13,0,1,3,1,10,1,11,1,5,255,0,255,0,29,0,1,3,3,13,
    1,3,14,0,1,2,1,11,3,14,1,13,1,15,2,14,1,11,1,1,15,0,1,12,7,15,1,4,17,0,1,5,
    4,15,1,14,1,3,7,0,1,1,1,10,2,15,1,13,1,4,1,0,1,5,5,15,1,7,9,0,1,1,1,9,
    1,14,110,15,1,13,18,15,1,13,1,9,1,6,1,4,1,1,12,0,1,10,1,15,1,11,1,1,16,0,1,7,
    1,14,1,15,1,11,1,1,19,0,1,1,1,8,1,13,3,15,1,12,1,3,4,0,1,8,1,15,1,5,90,0,
    2,1,10,0,1,3,1,13,3,14,1,9,1,0,1,1,1,9,1,15,1,14,2,15,1,11,5,0,1,2,1,11,
    1,15,3,14,1,1,3,0,1,3,2,14,1,15,1,10,1,1,3,0,1,2,1,15,5,14,4,15,1,8,11,0,
    1,2,1,8,1,12,1,6,255,0,255,0,31,0,1,3,1,12,1,15,1,8,1,1,13,0,1,1,1,10,2,14,
    1,13,1,7,1,12,1,15,1,14,1,15,1,5,15,0,1,1,1,13,6,15,1,14,1,2,16,0,1,1,1,10,
    4,15,1,7,7,0,1,1,1,9,2,15,1,12,1,3,3,0,1,8,4,15,1,14,1,4,10,0,1,6,1,13,
    108,15,1,14,1,9,1,6,1,7,1,11,1,12,1,13,1,14,16,15,1,11,1,8,1,4,1,2,8,0,1,8,
    1,15,1,14,1,8,18,0,1,4,1,12,1,15,1,8,21,0,1,2,1,10,3,15,1,13,1,3,3,0,1,1,
    1,14,1,11,88,0,1,3,1,7,2,9,2,8,1,4,1,1,7,0,1,11,2,14,1,15,1,11,1,1,1,0,
    1,5,1,15,1,14,2,15,1,14,1,1,4,0,1,2,1,11,1,15,2,14,1,15,1,1,3,0,1,4,1,15,
    2,14,1,11,1,2,3,0,1,5,5,14,5,15,1,4,10,0,1,3,2,12,1,3,255,0,255,0,32,0,1,3,
    1,14,1,13,1,4,14,0,1,8,3,14,1,4,1,3,2,15,1,14,1,12,1,2,15,0,1,1,1,14,6,15,
    1,13,1,2,16,0,1,3,4,15,1,11,1,1,7,0,1,6,2,15,1,12,1,2,5,0,1,10,4,15,1,12,
    6,0,1,1,2,5,1,1,1,0,1,3,1,11,108,15,1,13,1,7,1,2,1,0,1,2,1,4,1,5,1,6,
    1,8,1,10,1,12,1,14,13,15,1,14,1,11,1,8,1,4,1,1,2,0,1,1,1,0,1,5,2,15,1,13,
    1,3,19,0,1,2,1,10,1,15,1,5,22,0,1,8,3,15,1,13,1,3,3,0,1,12,1,14,1,3,85,0,
    1,4,1,8,1,13,5,15,1,14,1,10,1,3,6,0,1,8,3,14,1,13,1,4,1,0,1,3,1,12,1,14,
    3,15,1,10,4,0,1,1,1,10,1,15,2,14,1,15,1,2,3,0,1,6,1,15,2,14,1,12,1,2,3,0,
    1,7,5,14,4,15,1,14,1,1,9,0,1,6,1,14,1,11,1,2,255,0,255,0,33,0,1,3,1,15,1,8,
    1,2,13,0,1,5,2,14,1,15,1,5,1,0,1,4,1,15,1,13,1,15,1,7,16,0,1,2,7,15,1,9,
    1,1,16,0,1,7,1,15,1,14,1,15,1,12,1,2,7,0,1,3,1,13,1,15,1,12,1,2,6,0,1,2,
    1,12,4,15,1,8,4,0,1,5,1,11,2,14,1,10,1,2,1,0,1,1,1,7,109,15,1,13,1,8,1,1,
    4,0,1,1,1,2,1,4,1,5,1,6,1,8,1,12,7,15,1,14,4,15,1,14,1,11,1,8,1,3,1,0,
    1,4,3,15,1,10,21,0,1,1,1,12,1,13,1,2,22,0,1,7,3,15,1,12,1,2,2,0,1,8,1,15,
    1,10,83,0,1,2,1,8,1,11,2,12,1,13,1,15,4,14,1,15,1,11,1,3,5,0,1,4,1,13,3,14,
    1,7,1,0,1,1,1,10,5,15,1,4,4,0,1,8,1,15,3,14,1,5,3,0,1,6,1,15,2,14,1,13,
    1,3,3,0,1,10,4,14,5,15,1,10,1,2,7,0,1,1,1,8,1,15,1,10,1,1,255,0,255,0,34,0,
    1,7,1,14,1,5,13,0,1,3,1,13,1,14,1,15,1,4,1,0,1,1,1,8,2,14,1,15,1,4,16,0,
    1,4,7,15,1,7,16,0,1,2,1,14,3,15,1,5,7,0,1,2,1,13,1,15,1,13,1,3,8,0,1,4,
    1,14,4,15,1,3,2,0,1,8,1,14,4,15,1,11,1,2,2,0,1,6,110,15,1,12,1,7,9,0,1,5,
    1,15,1,14,2,7,1,11,5,15,1,14,4,15,1,13,1,10,1,13,2,15,1,14,1,5,22,0,1,4,1,15,
    1,8,23,0,1,7,3,15,1,12,1,1,1,0,1,4,1,15,1,13,83,0,1,1,1,5,1,3,1,2,1,3,
    1,4,1,7,5,14,1,15,1,10,1,2,4,0,1,1,1,12,2,14,1,15,1,10,2,0,1,8,1,15,1,14,
    3,15,1,12,4,0,1,7,1,15,3,14,1,6,3,0,1,6,1,15,2,14,1,12,1,2,3,0,1,12,5,14,
    4,15,1,9,1,4,6,0,1,1,1,10,1,15,1,9,1,1,21,0,1,2,255,0,255,0,12,0,1,1,1,13,
    1,10,1,1,13,0,1,10,2,15,1,7,2,0,1,1,1,12,2,15,1,12,1,2,16,0,1,4,7,15,1,4,
    16,0,1,4,1,15,1,14,1,15,1,9,1,1,6,0,1,1,1,10,1,15,1,13,1,4,10,0,1,7,4,15,
    1,12,1,0,1,7,7,15,1,6,3,0,1,10,104,15,1,14,6,15,1,12,1,5,7,0,1,7,2,15,1,4,
    1,0,1,2,1,3,1,4,1,7,1,12,11,15,1,13,24,0,1,10,1,14,1,4,23,0,1,8,1,15,1,14,
    1,15,1,11,1,0,1,1,2,15,1,6,89,0,1,3,1,13,4,14,1,15,1,6,5,0,1,10,2,14,1,15,
    1,12,1,3,1,0,1,7,2,14,4,15,1,6,3,0,1,7,1,15,3,14,1,8,3,0,1,7,1,15,2,14,
    1,11,1,2,2,0,1,2,5,14,6,15,1,13,1,12,1,11,1,10,1,5,1,0,1,1,1,10,1,15,1,11,
    1,1,22,0,1,8,1,6,255,0,255,0,11,0,1,2,1,15,1,7,13,0,1,6,1,14,1,15,1,9,3,0,
    1,2,1,14,2,15,1,8,17,0,1,5,6,15,1,14,1,3,15,0,1,1,1,10,2,15,1,12,1,2,7,0,
    1,5,1,15,1,14,1,6,12,0,1,9,4,15,1,8,1,14,7,15,1,14,1,2,2,0,1,5,90,15,1,14,
    14,15,1,8,1,9,5,15,1,14,1,10,6,0,1,8,2,15,1,5,5,0,1,1,1,2,1,4,1,11,9,15,
    1,12,1,7,22,0,1,4,1,15,1,9,23,0,1,1,1,11,3,15,1,9,1,0,1,12,1,15,1,11,90,0,
    1,2,1,13,4,14,1,12,1,3,4,0,1,6,4,14,1,6,1,0,1,5,1,13,1,14,4,15,1,12,1,0,
    1,1,1,0,1,7,1,15,3,14,1,10,3,0,1,8,1,15,1,14,1,15,1,10,1,1,2,0,1,5,5,14,
    4,15,1,13,1,10,4,15,1,14,2,12,1,15,1,12,1,2,5,0,1,7,3,11,1,5,13,0,1,11,1,13,
    255,0,255,0,11,0,1,5,1,12,1,1,12,0,1,3,1,12,1,15,1,12,1,2,3,0,1,2,3,15,1,6,
    17,0,1,7,6,15,1,13,1,2,15,0,1,1,3,15,1,7,7,0,1,1,1,13,1,15,1,8,13,0,1,1,
    1,12,13,15,1,5,2,0,1,1,1,13,104,15,1,14,1,6,1,2,1,11,5,15,1,13,1,8,3,0,1,1,
    1,10,2,15,1,7,8,0,2,1,1,4,1,11,8,15,1,13,1,8,1,1,19,0,1,2,1,14,1,12,1,2,
    23,0,1,3,1,13,3,15,1,5,1,9,1,15,1,12,1,1,90,0,1,10,4,14,1,15,1,6,4,0,1,1,
    1,13,2,14,1,15,1,8,1,0,1,3,1,12,1,14,4,15,1,14,1,5,2,0,1,6,4,14,1,13,3,0,
    1,8,1,15,1,14,1,15,1,10,1,1,2,0,1,9,5,14,4,15,1,9,2,1,1,4,1,11,5,15,1,14,
    1,10,1,1,2,0,1,4,1,12,5,15,1,12,1,6,11,0,1,10,1,15,1,3,255,0,255,0,9,0,1,1,
    1,9,1,8,13,0,1,9,1,15,1,14,1,3,4,0,1,5,2,15,1,13,1,4,17,0,1,8,6,15,1,11,
    1,1,15,0,1,4,2,15,1,10,8,0,1,8,1,15,1,10,15,0,1,5,1,14,12,15,1,11,1,1,2,0,
    1,8,105,15,1,14,1,5,1,0,1,3,1,11,5,15,1,11,1,2,1,0,1,2,1,13,2,15,1,9,11,0,
    1,8,10,15,1,14,1,9,1,1,17,0,1,1,1,10,1,13,1,2,24,0,1,7,3,15,1,13,1,8,1,15,
    1,14,1,5,90,0,1,13,5,14,1,13,1,3,4,0,1,11,2,14,1,15,1,10,2,1,1,11,6,15,1,10,
    2,0,1,5,5,14,2,0,1,1,1,9,1,15,1,14,1,15,1,10,1,1,2,0,1,11,4,14,5,15,1,5,
    4,0,1,4,1,12,5,15,1,14,1,8,1,7,4,15,1,12,1,11,1,14,2,15,1,13,1,7,1,4,1,3,
    7,0,1,9,1,15,1,10,255,0,255,0,9,0,1,2,1,11,1,2,12,0,1,4,1,13,1,15,1,8,5,0,
    1,10,2,15,1,11,1,1,17,0,1,9,6,15,1,8,16,0,1,9,1,15,1,14,1,3,3,0,1,5,1,7,
    1,4,2,1,1,15,1,13,1,2,16,0,1,9,12,15,1,14,1,1,2,0,1,4,106,15,1,14,1,5,1,0,
    1,1,1,5,1,12,4,15,1,14,1,4,1,3,3,15,1,12,1,2,9,0,1,5,1,14,4,15,1,14,1,12,
    6,15,1,14,1,7,1,1,16,0,1,7,1,13,1,1,25,0,1,10,1,15,1,14,1,13,1,14,2,15,1,8,
    89,0,1,9,6,14,1,15,1,7,4,0,1,6,3,14,1,13,1,4,1,0,1,9,6,15,1,13,2,1,1,6,
    1,13,4,14,2,0,1,1,1,10,2,14,1,15,1,9,1,1,1,0,1,2,1,12,4,14,5,15,1,2,4,0,
    1,3,2,15,1,14,9,15,1,12,1,1,2,0,1,2,1,4,1,7,1,10,1,13,1,8,1,2,6,0,1,8,
    1,15,1,14,1,2,255,0,255,0,8,0,1,3,1,10,13,0,1,8,1,15,1,12,1,3,4,0,1,1,1,14,
    2,15,1,8,18,0,1,10,6,15,1,6,15,0,1,1,1,14,1,15,1,8,3,0,1,3,1,13,2,15,1,14,
    1,13,1,15,1,8,2,1,15,0,1,1,1,12,4,15,1,12,1,8,1,10,1,14,4,15,1,5,2,0,1,2,
    1,14,70,15,1,13,2,11,1,13,2,14,30,15,1,14,1,4,3,0,1,6,1,13,3,15,1,14,1,12,3,15,
    1,12,1,2,8,0,1,1,1,11,5,15,1,6,1,0,1,6,1,11,1,14,5,15,1,13,1,6,1,1,14,0,
    1,4,1,11,1,2,25,0,1,2,1,13,1,15,1,10,1,14,2,15,1,10,88,0,1,2,1,13,7,14,1,13,
    1,3,3,0,1,1,1,15,2,14,1,15,1,7,1,0,1,9,7,15,1,7,1,0,1,4,1,13,4,14,1,2,
    1,0,1,2,1,12,2,14,1,15,1,8,2,0,1,5,4,14,5,15,1,11,1,1,3,0,1,3,1,14,1,15,
    1,11,1,3,1,10,7,15,1,14,1,5,8,0,2,2,6,0,1,7,2,15,1,9,255,0,74,0,1,2,188,0,
    1,6,1,3,12,0,1,3,1,13,1,15,1,6,5,0,1,1,3,15,1,7,18,0,1,11,6,15,1,5,15,0,
    1,3,1,15,1,13,3,0,1,2,1,12,1,14,1,13,1,14,4,15,1,13,1,8,1,4,1,2,14,0,1,5,
    4,15,1,9,2,0,1,6,1,14,3,15,1,10,2,0,1,1,1,11,66,15,1,14,1,12,1,9,1,6,1,1,
    2,0,1,2,1,3,1,4,1,7,1,9,1,10,1,11,1,13,1,14,25,15,1,13,1,4,3,0,1,1,1,8,
    1,13,6,15,1,12,1,2,8,0,1,7,6,15,1,2,3,0,1,3,1,9,1,13,5,15,1,12,1,5,14,0,
    1,4,1,2,26,0,1,6,2,14,1,11,2,15,1,11,88,0,1,10,8,14,1,15,1,9,3,0,1,1,1,12,
    2,14,1,15,1,10,1,0,1,8,2,14,5,15,1,10,1,0,1,4,1,12,4,14,1,5,1,0,1,2,1,13,
    2,14,1,15,1,8,1,0,1,1,1,8,4,14,5,15,1,6,3,0,1,1,1,12,1,15,1,14,1,4,1,0,
    1,1,1,8,1,14,5,15,1,11,1,1,16,0,1,6,2,15,1,14,1,1,25,0,1,5,1,7,1,1,255,0,
    233,0,1,2,1,7,13,0,1,5,1,15,1,11,1,2,5,0,1,3,2,15,1,14,1,4,18,0,1,12,6,15,
    1,4,15,0,1,7,1,15,1,7,3,0,1,6,1,11,1,6,1,4,1,5,1,12,1,14,1,10,1,13,3,15,
    1,12,1,8,1,5,1,2,12,0,1,10,3,15,1,14,1,4,2,0,1,8,3,15,1,13,1,1,2,0,1,5,
    18,15,2,13,6,14,3,15,1,14,36,15,1,13,1,5,1,1,11,0,1,1,1,4,1,6,1,9,1,10,1,12,
    1,14,21,15,1,14,1,6,4,0,1,2,1,8,1,12,4,15,1,12,1,2,7,0,1,2,1,12,5,15,1,13,
    6,0,1,1,1,8,1,11,5,15,1,8,1,2,33,0,1,2,7,0,1,12,1,15,1,12,2,15,1,12,1,2,
    82,0,4,1,1,3,1,12,9,14,1,15,1,4,3,0,1,7,1,15,2,14,1,13,1,2,1,5,2,14,5,15,
    1,12,1,1,1,2,1,12,4,14,1,6,1,0,1,2,1,13,2,14,1,15,1,7,2,0,1,10,3,14,6,15,
    1,4,3,0,1,9,2,15,1,7,1,0,1,1,1,0,1,1,1,12,6,15,1,10,1,1,15,0,1,6,1,14,
    2,15,1,7,24,0,1,6,1,15,1,14,1,11,1,5,1,1,5,0,1,1,1,2,7,3,1,2,1,1,238,0,
    2,1,35,0,2,1,193,0,2,2,12,0,1,1,1,11,1,15,1,7,1,0,1,1,4,0,1,8,2,15,1,11,
    1,1,18,0,1,13,5,15,1,12,1,2,15,0,1,12,1,13,4,0,1,1,4,0,1,13,1,8,1,0,1,3,
    1,7,1,9,1,14,3,15,1,11,1,6,1,4,1,1,9,0,1,2,1,14,3,15,1,11,1,1,1,0,1,3,
    1,13,3,15,1,4,2,0,1,3,17,15,1,13,3,4,1,5,1,6,1,5,1,6,1,5,3,6,1,12,11,15,
    1,10,2,8,1,9,3,11,1,13,18,15,1,14,1,12,1,9,1,7,1,5,1,3,3,0,3,1,6,0,1,2,
    1,6,1,8,1,11,21,15,1,7,5,0,1,2,1,13,3,15,1,11,1,1,6,0,1,1,1,8,6,15,1,6,
    8,0,1,1,1,6,1,10,4,15,1,13,1,5,31,0,1,1,1,7,1,3,6,0,1,13,1,15,2,14,1,15,
    1,14,1,6,38,0,1,1,1,2,3,3,1,1,36,0,1,5,1,8,1,9,3,10,1,13,11,14,1,11,3,0,
    1,3,1,15,2,14,1,15,1,5,1,2,1,13,1,14,6,15,1,6,1,1,1,11,1,15,3,14,1,7,1,0,
    1,2,3,14,1,15,1,7,1,0,1,1,1,12,3,14,5,15,1,13,1,2,2,0,1,6,2,15,1,11,4,0,
    1,6,1,14,7,15,1,10,1,1,14,0,1,3,1,14,2,15,1,13,1,1,1,2,1,1,9,0,1,2,1,4,
    2,5,1,7,1,4,5,0,1,8,1,13,1,6,1,5,1,7,1,8,2,2,2,5,1,4,1,6,1,9,1,11,
    3,13,2,14,2,13,1,11,1,10,1,7,1,5,1,4,1,3,1,1,233,0,1,1,1,2,238,0,1,1,1,3,
    1,4,1,6,1,5,1,0,1,3,1,14,1,11,1,2,6,0,1,12,2,15,1,9,19,0,1,14,5,15,1,11,
    1,1,14,0,1,1,1,13,1,8,7,0,1,1,1,6,1,14,1,2,4,0,1,5,1,9,1,14,3,15,1,14,
    1,10,1,7,1,2,1,0,1,1,6,0,1,6,3,15,1,14,1,6,2,0,1,10,3,15,1,7,2,0,1,3,
    1,14,16,15,1,12,1,1,9,0,1,5,1,13,9,15,1,13,1,6,1,1,3,0,2,1,1,2,1,12,23,15,
    1,12,1,8,1,7,1,4,12,0,1,1,1,7,1,11,20,15,1,5,4,0,1,2,1,13,3,15,1,13,1,3,
    6,0,1,3,1,14,5,15,1,14,1,1,11,0,1,6,1,10,3,15,1,14,1,5,30,0,1,1,1,6,1,3,
    6,0,1,13,1,15,2,14,1,15,1,14,1,4,1,0,1,1,36,0,1,2,1,3,2,4,1,5,1,6,1,7,
    2,8,1,6,1,5,1,4,2,3,1,2,2,1,24,0,1,4,6,15,12,14,1,15,1,4,2,0,1,2,1,13,
    2,14,1,15,1,8,1,0,1,11,7,15,1,8,1,0,1,10,1,15,3,14,1,8,1,0,1,2,3,14,1,15,
    1,6,1,0,1,4,1,13,2,14,6,15,1,7,2,0,1,2,1,14,1,15,1,14,1,3,3,0,1,3,1,13,
    9,15,1,10,1,1,11,0,1,1,1,4,1,7,1,14,3,15,1,11,1,10,1,7,1,2,5,0,1,1,1,6,
    1,7,1,11,1,13,3,15,1,7,4,0,1,7,1,15,1,9,5,0,1,3,1,13,1,15,1,14,2,15,9,14,
    3,15,1,14,1,12,1,9,1,7,1,4,1,2,2,5,6,6,1,5,1,4,1,2,255,0,52,0,1,1,151,0,
    1,8,1,12,1,13,1,15,1,9,1,0,1,7,1,15,1,7,1,0,1,6,1,8,1,9,1,3,2,0,1,14,
    2,15,1,12,1,7,1,8,1,7,1,6,2,5,1,2,12,0,1,14,5,15,1,9,15,0,1,4,1,14,1,1,
    6,0,2,1,1,12,1,11,7,0,1,4,1,10,1,15,1,14,3,15,1,12,1,8,1,4,7,0,1,11,3,15,
    1,12,1,2,1,0,1,6,1,14,2,15,1,11,2,0,1,2,1,12,16,15,1,10,1,1,8,0,1,8,10,15,
    1,10,1,3,7,0,1,10,11,15,1,13,1,12,14,15,1,13,1,9,1,8,1,5,11,0,1,2,1,7,1,14,
    18,15,1,13,1,2,3,0,1,2,5,15,1,12,1,1,4,0,1,1,1,10,6,15,1,10,13,0,1,1,1,6,
    1,11,2,15,1,13,1,2,29,0,1,1,1,7,1,4,1,0,1,1,2,0,1,3,1,0,1,13,1,15,2,14,
    1,15,1,12,1,1,43,0,1,3,1,6,1,8,1,10,1,14,2,15,1,13,1,12,2,11,1,10,1,9,2,8,
    1,4,19,0,1,2,1,12,19,14,1,12,2,0,1,1,1,8,1,15,2,14,1,13,1,1,1,9,7,15,1,11,
    1,1,1,10,1,15,3,14,1,9,1,0,1,3,1,15,2,14,1,15,1,6,1,0,1,7,3,14,6,15,1,5,
    2,0,1,11,2,15,1,6,4,0,1,10,11,15,1,9,1,1,6,0,1,1,1,3,1,7,1,8,1,11,1,14,
    5,15,1,13,1,5,1,4,1,2,3,0,1,2,1,7,1,11,3,15,2,14,1,13,1,14,1,4,3,0,1,4,
    1,15,1,14,1,6,1,0,2,1,1,0,1,3,1,9,1,13,10,14,3,15,1,14,1,13,2,11,1,13,2,15,
    1,13,1,12,1,13,1,14,5,15,2,14,1,13,1,11,1,8,2,7,1,6,1,2,255,0,47,0,1,1,150,0,
    1,1,1,12,1,15,2,14,1,5,1,0,2,12,1,5,1,9,1,14,2,15,1,12,2,3,8,15,2,14,1,12,
    1,3,10,0,1,1,6,15,1,7,15,0,1,8,1,12,9,0,1,13,1,5,8,0,1,1,1,7,6,15,1,12,
    1,8,1,1,5,0,1,3,4,15,1,7,1,0,1,1,1,12,2,15,1,14,1,1,2,0,1,8,7,15,1,7,
    1,8,1,9,6,15,1,8,8,0,1,7,10,15,1,8,1,1,6,0,1,1,1,11,11,15,1,7,1,3,1,2,
    1,4,1,6,1,8,1,10,1,13,12,15,1,14,1,11,1,8,1,2,10,0,1,3,1,10,18,15,1,11,3,0,
    1,5,6,15,1,10,4,0,1,4,7,15,1,5,15,0,1,2,1,6,1,13,1,15,1,9,1,1,28,0,1,1,
    1,7,1,4,1,3,1,2,2,0,2,10,1,14,1,15,2,14,1,15,1,11,1,1,1,2,1,7,1,3,44,0,
    1,3,1,5,1,9,1,14,7,15,1,13,1,9,1,5,17,0,1,3,1,15,19,14,1,15,1,6,2,0,1,3,
    1,15,2,14,1,15,1,3,1,8,7,15,1,14,1,3,1,8,1,15,3,14,1,10,1,0,1,5,1,15,2,14,
    1,15,1,6,1,0,1,10,1,15,1,14,6,15,1,14,1,4,1,0,1,8,2,15,1,11,4,0,1,4,1,14,
    4,15,1,4,1,8,6,15,1,7,4,0,1,2,1,8,1,11,1,13,3,15,1,12,1,8,1,14,3,15,1,12,
    5,0,1,6,1,12,2,15,6,14,1,12,1,3,3,0,1,12,1,14,1,12,1,1,3,0,1,4,1,13,1,15,
    9,14,1,15,1,13,1,9,1,5,2,4,1,3,1,1,1,6,1,13,3,14,1,15,10,14,4,15,1,14,1,12,
    1,9,1,7,1,5,1,1,255,0,194,0,1,3,1,12,3,14,1,10,1,7,1,14,1,12,1,11,5,15,1,11,
    1,4,11,15,1,13,1,2,9,0,1,3,6,15,1,6,15,0,1,12,1,6,2,0,1,1,1,6,1,10,1,11,
    1,10,2,9,1,14,1,3,10,0,1,3,1,12,6,15,1,12,1,7,5,0,1,8,3,15,1,13,1,3,1,0,
    1,10,3,15,1,4,2,0,1,5,7,15,1,4,1,0,1,2,1,13,5,15,1,6,7,0,1,6,9,15,1,14,
    1,5,7,0,1,3,1,12,10,15,1,10,1,3,6,0,1,1,1,2,1,3,1,6,1,9,1,12,11,15,1,13,
    1,8,1,2,9,0,1,1,1,6,1,14,17,15,1,9,1,0,1,1,1,10,7,15,1,6,2,0,1,1,1,12,
    6,15,1,14,1,2,17,0,1,2,1,9,1,15,1,4,29,0,1,5,1,4,1,5,1,2,2,0,1,11,3,15,
    2,14,1,15,1,12,1,3,1,6,1,13,1,5,47,0,1,3,1,6,1,11,6,14,1,15,1,13,1,10,1,5,
    16,0,1,6,1,15,19,14,1,13,2,0,1,2,1,13,2,14,1,15,1,5,1,7,1,14,7,15,1,5,1,6,
    1,15,3,14,1,11,1,0,1,5,1,15,2,14,1,15,1,5,1,0,1,12,1,15,1,14,6,15,1,10,1,1,
    1,3,1,14,1,15,1,14,1,2,3,0,1,2,1,11,4,15,1,9,1,0,1,1,1,11,5,15,1,14,1,4,
    1,0,1,4,1,10,1,13,3,15,1,13,1,8,1,4,1,2,1,0,1,12,4,15,1,7,1,0,1,1,1,0,
    1,6,2,15,7,14,1,15,1,9,1,1,2,0,1,3,2,14,1,10,1,0,1,1,1,0,1,4,1,13,1,15,
    8,14,1,15,1,13,1,5,1,3,1,1,3,0,1,1,1,9,1,12,11,14,2,15,1,14,1,12,4,10,1,11,
    1,13,2,14,1,13,1,11,1,8,1,3,255,0,192,0,1,5,1,13,7,14,7,15,1,10,12,15,1,12,1,1,
    8,0,1,4,6,15,1,5,15,0,1,9,1,1,1,0,1,6,1,12,7,15,1,12,1,10,1,7,1,2,8,0,
    1,1,1,11,7,15,1,11,1,5,3,0,1,2,1,13,3,15,1,9,1,0,1,6,3,15,1,7,2,0,1,4,
    7,15,1,4,1,0,1,2,1,14,5,15,1,5,6,0,1,3,1,14,8,15,1,14,1,4,7,0,1,6,1,14,
    9,15,1,14,1,6,1,1,11,0,2,1,1,3,1,6,1,9,1,13,9,15,1,13,1,8,1,1,9,0,1,4,
    1,13,17,15,1,5,1,1,8,15,1,14,2,0,1,5,7,15,1,10,1,1,19,0,2,7,1,1,26,0,1,2,
    1,3,3,4,1,2,2,0,1,11,4,15,1,14,1,15,1,12,1,6,1,10,1,13,1,4,49,0,1,1,1,4,
    1,9,6,14,1,15,1,13,1,11,1,4,14,0,1,1,1,10,1,15,19,14,1,6,1,0,1,1,1,9,1,15,
    1,14,1,15,1,10,1,6,1,13,7,15,2,7,1,15,3,14,1,12,1,0,1,7,1,15,2,14,1,15,1,4,
    1,2,1,13,2,14,6,15,1,7,1,0,1,11,2,15,1,8,4,0,1,7,4,15,1,14,1,2,2,0,1,2,
    1,14,5,15,1,13,1,11,1,14,3,15,1,13,1,11,1,3,4,0,1,12,4,15,1,10,2,0,1,1,1,12,
    1,15,8,14,1,15,1,6,3,0,1,9,2,14,1,5,2,0,1,2,1,12,1,15,8,14,1,15,1,11,1,3,
    5,0,1,6,1,13,1,14,1,15,10,14,1,11,1,7,1,4,1,2,6,1,2,2,1,4,1,8,1,11,1,13,
    1,14,1,7,198,0,1,4,1,3,246,0,1,7,9,14,20,15,1,10,8,0,1,4,5,15,1,13,1,3,16,0,
    1,2,1,10,12,15,1,14,1,10,1,4,7,0,1,1,1,9,7,15,1,14,1,10,1,3,2,0,1,5,4,15,
    1,4,1,0,1,13,2,15,1,11,2,0,1,4,7,15,1,2,1,0,1,5,6,15,1,3,5,0,1,2,1,13,
    8,15,1,13,1,4,6,0,1,1,1,10,10,15,1,11,1,2,17,0,2,1,1,3,1,8,1,12,8,15,1,11,
    1,2,9,0,1,2,1,11,6,15,1,13,9,15,1,13,1,5,9,15,1,7,1,0,1,13,7,15,1,5,21,0,
    1,1,26,0,1,3,5,4,1,2,2,0,1,11,6,15,1,13,1,8,1,11,1,13,1,4,52,0,1,2,1,9,
    1,13,7,14,1,10,1,2,5,0,1,1,1,3,1,2,5,0,1,3,1,13,19,14,1,12,2,0,1,5,1,15,
    3,14,1,5,1,12,7,15,1,10,1,8,4,14,1,12,1,0,1,8,1,15,2,14,1,15,1,4,1,5,2,14,
    7,15,1,4,1,6,2,15,1,13,1,1,3,0,1,3,5,15,1,3,4,0,1,4,9,15,1,11,1,4,1,2,
    1,10,1,6,4,0,1,11,4,15,1,12,1,2,1,0,1,5,1,14,1,15,9,14,1,5,3,0,1,12,1,15,
    1,12,2,0,1,1,1,9,1,15,9,14,1,9,1,1,4,0,1,1,1,9,11,14,1,13,1,10,1,4,1,1,
    13,0,2,1,1,3,1,2,198,0,1,5,1,3,246,0,1,8,9,14,21,15,1,9,7,0,1,4,5,15,1,11,
    1,2,15,0,1,2,1,12,16,15,1,12,1,7,1,1,5,0,1,1,1,9,8,15,1,14,1,7,1,0,1,1,
    1,11,3,15,1,9,1,0,1,11,2,15,1,13,2,0,1,2,1,12,6,15,2,0,1,9,5,15,1,14,1,2,
    4,0,1,1,1,10,8,15,1,14,1,3,6,0,1,2,1,12,9,15,1,14,1,7,24,0,1,3,1,7,1,12,
    6,15,1,13,1,2,9,0,1,1,1,10,5,15,1,12,20,15,1,14,1,7,7,15,1,14,1,2,4,0,1,1,
    1,2,42,0,6,4,1,2,2,0,1,11,6,15,1,13,1,10,1,11,1,13,1,4,54,0,1,2,1,9,1,13,
    6,14,1,13,1,6,4,0,1,8,2,14,1,13,3,12,1,7,1,0,1,5,1,15,19,14,1,7,1,0,1,4,
    3,14,1,15,1,4,1,11,7,15,1,13,1,10,1,13,3,14,1,12,1,0,1,9,3,14,1,15,1,4,1,7,
    1,15,1,14,6,15,1,12,1,5,1,12,2,15,1,6,3,0,1,1,1,10,4,15,1,10,6,0,1,8,6,15,
    1,13,1,4,3,0,1,9,1,11,4,0,1,11,5,15,1,7,1,0,1,7,2,15,8,14,1,13,1,4,2,0,
    1,5,2,14,1,10,2,0,1,4,1,15,8,14,1,15,1,10,5,0,1,2,1,11,11,14,1,11,1,4,218,0,
    1,5,1,3,66,0,2,1,172,0,1,1,5,0,1,8,1,15,5,14,1,12,1,10,23,15,1,7,6,0,1,6,
    5,15,1,10,15,0,1,5,20,15,1,14,1,8,1,2,4,0,1,1,1,9,9,15,1,11,1,0,1,4,4,15,
    1,3,1,8,2,15,1,14,1,2,1,0,1,1,1,10,5,15,1,14,1,0,1,1,1,13,5,15,1,12,1,2,
    4,0,1,6,9,15,1,4,6,0,1,5,1,14,9,15,1,13,1,3,28,0,1,3,1,9,1,13,4,15,1,13,
    1,2,9,0,1,1,1,11,34,15,1,9,2,0,1,1,1,4,1,11,2,14,1,11,1,4,1,1,39,0,6,4,
    1,2,2,0,1,11,6,15,1,13,1,9,1,10,1,8,1,4,4,3,52,0,1,3,1,10,7,14,1,12,1,4,
    1,0,1,2,1,12,1,15,1,12,4,14,1,13,1,5,1,0,1,8,18,14,1,15,1,12,1,1,1,2,1,11,
    2,14,1,15,1,9,1,11,1,14,6,15,1,14,1,11,1,13,3,14,1,12,1,0,1,11,3,14,1,15,1,3,
    1,9,8,15,2,8,2,15,1,12,4,0,1,4,4,15,1,13,1,2,5,0,1,2,1,11,6,15,1,14,1,5,
    1,7,2,0,1,5,1,15,1,5,3,0,1,10,5,15,1,9,1,0,1,10,2,15,7,14,1,15,1,11,1,2,
    2,0,1,11,1,15,1,14,1,4,1,0,1,2,1,11,9,14,1,12,1,2,4,0,1,3,1,13,1,15,9,14,
    1,13,1,8,220,0,1,5,1,3,238,0,1,2,1,7,1,11,1,1,4,0,1,8,1,15,4,14,1,15,1,9,
    1,0,1,12,22,15,1,14,1,5,5,0,1,7,5,15,1,8,13,0,1,1,1,8,2,15,3,13,1,14,18,15,
    1,8,1,2,3,0,1,1,1,10,9,15,1,9,1,0,1,9,3,15,1,11,1,5,1,14,2,15,1,6,2,0,
    1,8,5,15,1,14,1,0,1,2,6,15,1,11,1,1,3,0,1,2,9,15,1,5,6,0,1,7,10,15,1,11,
    1,2,31,0,1,1,1,9,1,14,3,15,1,12,1,1,9,0,1,1,1,11,33,15,1,3,1,0,1,2,1,11,
    6,15,1,11,1,3,38,0,6,4,1,2,2,0,1,11,6,15,1,14,1,9,1,8,1,6,1,3,3,2,53,0,
    1,1,1,0,1,4,1,12,1,14,1,15,5,14,1,6,1,5,1,14,1,12,1,0,1,8,4,14,1,13,1,3,
    1,1,1,11,1,15,18,14,1,9,1,0,1,8,1,15,2,14,1,12,1,9,1,13,7,15,2,13,3,14,1,12,
    1,0,1,11,4,14,1,5,1,10,8,15,1,10,1,12,2,15,1,5,2,2,1,4,1,8,1,14,4,15,1,5,
    4,0,1,1,1,7,11,15,1,5,1,0,1,3,1,15,1,9,3,0,1,9,5,15,1,12,1,3,1,10,2,15,
    7,14,1,15,1,9,1,1,1,0,1,2,1,13,1,15,1,13,2,0,1,6,1,15,9,14,1,5,4,0,1,5,
    1,13,10,14,1,12,1,4,221,0,1,5,1,3,108,0,1,1,58,0,1,1,62,0,1,1,2,3,5,0,1,6,
    2,15,1,10,1,1,3,0,1,9,1,15,4,14,1,15,1,9,1,0,1,4,1,13,22,15,1,13,1,3,4,0,
    1,8,5,15,1,7,12,0,1,1,1,10,1,15,1,13,1,8,1,1,1,0,1,1,1,4,1,7,1,10,1,12,
    17,15,1,8,1,2,2,0,1,2,1,11,9,15,1,5,1,3,1,14,3,15,1,6,1,13,2,15,1,9,2,0,
    1,7,5,15,1,14,1,0,1,5,6,15,1,8,3,0,1,1,1,12,8,15,1,9,5,0,1,1,1,8,10,15,
    1,10,1,1,34,0,1,3,1,12,3,15,1,10,10,0,1,1,1,12,1,15,1,14,29,15,1,13,1,3,1,5,
    10,15,1,6,1,1,36,0,6,4,1,2,2,0,1,11,6,15,1,11,2,5,1,3,2,2,59,0,1,8,1,12,
    1,15,5,14,1,13,1,15,1,6,2,0,1,7,3,14,1,15,1,12,1,2,1,4,1,13,17,14,1,15,1,13,
    1,1,1,4,1,15,3,14,1,10,1,13,7,15,5,14,1,12,1,1,1,12,3,14,1,13,1,8,1,12,7,15,
    1,14,1,13,2,15,1,14,1,13,9,15,1,12,1,6,1,2,1,0,1,3,1,12,4,15,1,11,1,14,6,15,
    1,12,1,0,1,2,1,11,1,15,1,4,2,0,1,8,5,15,1,14,1,8,1,12,2,15,7,14,1,15,1,7,
    2,0,1,7,2,14,1,9,1,0,1,1,1,12,9,14,1,10,4,0,1,6,11,14,1,11,1,2,222,0,1,5,
    1,3,108,0,1,1,58,0,1,1,40,0,4,1,3,2,1,1,13,0,1,1,1,10,1,15,1,14,1,8,1,2,
    2,0,1,6,1,15,3,14,1,7,3,0,1,10,1,15,3,14,1,15,1,14,1,5,2,0,1,9,1,15,1,14,
    21,15,1,11,1,1,3,0,1,9,4,15,1,14,1,5,11,0,1,2,1,11,1,15,1,11,1,3,7,0,1,7,
    18,15,1,14,1,6,1,1,1,0,1,2,1,12,8,15,1,14,1,3,1,7,3,15,2,12,2,15,1,12,2,0,
    1,5,5,15,1,12,1,0,1,8,6,15,1,6,3,0,1,7,8,15,1,11,5,0,1,3,1,11,10,15,1,10,
    1,1,17,0,1,1,2,3,5,4,2,3,1,1,6,0,1,1,1,0,1,1,1,9,3,15,1,4,10,0,1,3,
    1,15,1,14,29,15,1,8,1,9,12,15,1,9,1,2,35,0,6,4,1,2,2,0,1,11,5,15,1,9,1,1,
    65,0,1,2,1,9,1,13,6,14,1,7,1,2,2,0,1,6,1,13,1,14,1,13,1,15,1,8,1,0,1,9,
    1,15,18,14,1,7,1,3,1,13,5,14,8,15,4,14,1,12,1,3,1,12,3,14,1,12,1,10,1,13,24,15,
    1,13,1,7,4,15,1,13,1,6,1,2,1,11,6,15,1,14,1,3,1,0,1,8,1,15,1,9,1,1,1,0,
    1,7,6,15,1,13,1,14,2,15,7,14,1,15,1,6,2,0,1,10,1,15,1,14,1,3,1,0,1,6,1,15,
    8,14,1,13,1,2,3,0,1,5,11,14,1,9,1,1,223,0,1,5,1,3,204,0,1,1,1,4,1,5,1,7,
    3,8,4,10,1,9,1,8,1,7,2,5,1,4,1,2,1,1,6,0,1,9,3,14,1,15,1,12,1,4,1,7,
    5,14,1,13,1,3,1,0,1,1,1,10,1,15,5,14,1,3,1,0,1,4,1,14,24,15,1,9,1,1,2,0,
    1,10,4,15,1,12,1,1,10,0,1,2,1,11,1,15,1,10,1,1,7,0,1,5,1,14,20,15,1,11,1,5,
    1,0,1,3,1,14,8,15,1,10,1,3,1,12,3,15,1,14,2,15,1,13,1,1,1,0,1,5,5,15,1,13,
    1,1,1,11,6,15,1,4,2,0,1,2,1,14,7,15,1,13,1,1,4,0,1,5,1,13,10,15,1,9,14,0,
    1,2,1,4,2,5,1,9,1,11,1,13,1,14,5,15,1,14,1,13,1,10,1,6,1,5,1,3,7,0,1,8,
    2,15,1,14,1,1,10,0,1,8,30,15,1,14,14,15,1,12,1,4,22,0,6,6,1,4,5,3,1,5,5,4,
    1,2,2,0,1,11,4,15,1,7,69,0,1,5,1,13,1,15,1,14,1,13,1,14,1,13,1,15,1,6,1,2,
    2,0,1,5,1,13,1,14,1,15,1,7,1,0,1,9,1,15,18,14,1,6,1,2,1,9,1,15,4,14,9,15,
    3,14,1,12,1,2,1,12,2,14,1,15,1,12,1,11,1,14,10,15,2,14,17,15,1,11,1,3,1,4,1,13,
    8,15,1,9,1,0,1,7,1,15,1,14,1,3,1,0,1,7,10,15,7,14,1,13,1,5,1,0,1,4,1,13,
    1,15,1,12,2,0,1,13,9,14,1,7,3,0,1,4,1,13,9,14,1,15,1,8,225,0,1,5,1,3,202,0,
    1,1,1,5,1,9,1,12,5,13,1,14,1,12,1,13,6,14,1,12,1,11,1,9,1,6,1,5,1,3,1,0,
    1,1,1,8,1,15,1,13,3,14,1,15,1,13,6,14,1,15,1,11,1,2,1,1,1,11,1,15,3,14,1,15,
    1,13,2,1,1,9,1,15,1,14,24,15,1,7,2,0,1,11,4,15,1,10,10,0,1,2,1,12,1,15,1,9,
    8,0,1,1,1,11,23,15,1,9,1,2,1,4,1,14,8,15,2,7,6,15,1,14,1,4,1,0,1,4,1,14,
    4,15,1,11,1,1,1,13,6,15,1,4,2,0,1,10,8,15,1,5,4,0,1,6,1,14,10,15,1,9,1,1,
    11,0,1,3,1,6,1,8,1,11,1,14,16,15,1,13,1,10,1,9,1,7,2,6,1,4,1,2,1,0,1,7,
    2,15,1,8,11,0,1,14,45,15,1,13,1,4,21,0,1,13,4,15,1,13,2,9,4,8,1,7,1,5,4,4,
    1,2,2,0,1,11,1,15,1,14,1,15,1,7,9,0,1,2,2,1,1,2,1,1,29,0,1,1,1,0,2,1,
    24,0,1,4,1,11,1,9,1,11,1,14,2,13,1,10,1,11,1,6,2,0,1,3,1,12,1,14,1,10,1,7,
    1,11,18,14,1,10,1,3,1,1,1,7,1,13,1,12,4,14,10,15,1,14,1,13,1,4,1,12,3,13,2,12,
    10,15,1,14,1,7,1,4,1,6,1,8,1,14,13,15,1,12,1,3,1,8,3,15,1,11,1,14,5,15,1,12,
    1,1,1,5,2,15,1,8,1,1,1,5,10,15,6,14,1,15,1,12,1,3,1,0,1,8,1,15,1,14,1,7,
    1,0,1,4,1,15,8,14,1,13,1,1,2,0,1,4,1,13,10,14,1,7,25,0,1,1,200,0,1,5,1,3,
    201,0,1,4,1,9,1,13,7,12,1,13,1,12,1,13,1,12,7,13,2,14,1,13,1,12,2,9,15,14,1,15,
    1,7,1,1,1,11,1,15,3,14,1,15,1,12,1,0,1,4,2,14,25,15,1,14,1,5,1,0,1,12,4,15,
    1,9,1,0,1,1,8,0,1,12,1,15,1,7,9,0,1,6,25,15,1,13,2,6,1,14,7,15,1,13,1,4,
    1,10,6,15,1,8,1,0,1,3,1,13,4,15,1,10,1,2,6,15,1,14,1,3,1,0,1,5,8,15,1,8,
    1,1,3,0,1,7,11,15,1,9,1,1,9,0,1,1,1,6,1,9,1,13,17,15,1,14,8,15,1,14,1,12,
    1,9,1,6,1,13,1,15,1,14,1,1,10,0,1,7,39,15,1,11,1,9,1,14,4,15,1,14,1,5,20,0,
    1,2,1,3,1,4,1,5,1,6,1,8,1,6,7,7,1,5,3,4,1,2,2,0,1,11,2,15,1,7,10,0,
    1,1,2,4,1,3,1,1,28,0,1,3,1,4,1,1,2,3,1,1,23,0,1,1,1,8,1,6,1,11,1,15,
    2,13,1,14,1,15,1,14,2,8,1,7,1,11,1,13,1,14,1,15,1,14,1,11,1,7,1,14,2,15,13,14,
    1,8,2,5,1,7,1,9,1,8,1,13,3,14,10,15,2,14,1,7,1,11,3,12,1,13,1,14,10,15,1,9,
    3,0,1,1,1,14,13,15,1,12,1,11,2,15,1,12,1,6,1,1,1,9,6,15,1,5,1,2,1,13,1,15,
    1,14,1,2,1,3,11,15,5,14,1,15,1,10,1,1,1,2,1,11,1,15,1,14,1,2,1,0,1,12,9,14,
    1,7,2,0,1,3,1,13,9,14,1,15,1,7,23,0,1,4,1,6,1,3,1,1,182,0,1,4,17,0,1,5,
    1,3,198,0,2,1,1,5,1,11,3,13,2,12,3,13,1,12,1,13,1,12,1,13,1,12,10,13,3,14,1,13,
    15,14,1,13,1,5,1,10,1,15,4,14,1,12,1,4,1,12,2,14,26,15,1,13,1,5,1,13,3,15,1,14,
    1,6,9,0,1,11,1,15,1,8,9,0,1,2,1,13,27,15,1,9,1,11,8,15,1,10,1,7,1,14,5,15,
    1,10,1,0,1,3,1,12,4,15,1,9,1,6,6,15,1,12,1,2,1,0,1,12,7,15,1,12,1,1,2,0,
    1,1,1,8,11,15,1,10,1,1,8,0,1,2,1,7,1,12,1,14,13,15,1,14,3,13,1,14,14,15,1,14,
    2,15,1,8,10,0,1,2,37,15,1,9,1,4,1,2,1,0,1,4,1,11,4,15,1,14,1,5,18,0,3,2,
    2,1,1,4,10,7,1,5,1,4,1,5,1,2,2,0,1,11,1,15,1,6,12,0,2,1,29,0,1,3,1,8,
    1,7,1,0,1,1,1,2,1,1,1,0,1,1,1,4,1,7,5,6,1,3,1,0,1,5,1,8,1,4,1,1,
    1,2,1,1,6,0,1,1,1,3,1,2,1,4,1,11,1,14,1,13,3,14,3,15,3,14,1,13,2,14,1,3,
    1,9,1,11,1,10,1,12,12,14,1,13,1,11,1,13,1,8,2,3,1,10,1,15,2,14,9,15,2,14,1,13,
    1,6,1,11,1,10,1,12,2,14,10,15,1,14,1,4,1,0,1,1,1,0,1,10,17,15,1,9,1,2,2,0,
    1,2,1,13,5,15,1,10,1,0,1,10,2,15,1,7,1,3,1,14,10,15,5,14,1,15,1,9,1,0,1,6,
    2,14,1,12,1,1,1,3,9,14,1,13,1,2,1,0,1,2,1,12,1,15,8,14,1,15,1,8,21,0,1,2,
    1,7,1,9,1,6,1,3,1,1,183,0,1,2,17,0,1,5,1,3,198,0,1,1,1,7,1,13,1,12,1,9,
    1,6,1,4,1,3,1,2,1,3,1,5,1,7,1,10,1,12,1,13,2,14,10,13,20,14,1,12,1,13,6,14,
    1,13,1,15,3,14,26,15,1,14,4,15,1,14,1,8,1,4,1,3,1,2,2,1,3,0,1,9,1,15,1,10,
    1,1,9,0,1,5,3,15,2,13,1,14,23,15,1,13,9,15,1,8,1,12,5,15,1,11,1,0,1,2,1,11,
    4,15,1,6,1,11,6,15,1,11,1,0,1,6,8,15,1,5,3,0,1,9,11,15,1,10,1,1,7,0,1,4,
    1,10,1,13,12,15,1,13,1,10,1,7,1,5,1,3,3,2,1,3,1,4,1,7,1,10,1,13,13,15,1,14,
    1,4,9,0,1,1,1,14,34,15,1,13,1,5,5,0,1,1,1,7,1,14,3,15,1,14,1,5,17,0,1,3,
    3,4,1,6,1,8,11,7,1,5,1,4,1,2,2,0,1,12,1,7,44,0,1,7,1,12,1,11,1,10,4,11,
    1,12,1,13,3,14,3,12,1,11,1,10,1,13,1,14,1,13,3,12,1,10,1,8,1,3,7,0,1,6,1,12,
    1,10,5,14,1,12,2,4,1,9,1,15,2,14,1,12,1,1,1,0,1,1,1,9,14,14,1,15,1,10,1,6,
    1,7,1,8,3,11,9,15,3,14,1,9,1,14,1,13,1,14,12,15,1,9,1,1,2,3,1,7,17,15,1,14,
    1,4,1,0,1,1,2,0,1,7,5,15,1,14,1,3,1,7,2,15,1,13,1,3,1,14,10,15,5,14,1,15,
    1,8,1,0,1,9,1,15,1,14,1,7,1,0,1,11,8,14,1,15,1,8,2,0,1,11,1,15,9,14,1,9,
    1,1,18,0,1,1,1,6,2,11,1,7,1,4,1,1,203,0,1,5,1,3,197,0,1,1,1,8,1,13,1,7,
    1,5,1,1,7,0,1,1,2,2,1,6,1,8,1,10,1,12,7,13,1,14,1,13,30,14,35,15,2,14,2,13,
    2,12,2,11,1,15,1,13,1,4,9,0,1,1,1,12,1,15,1,8,4,2,1,10,32,15,1,14,1,8,1,13,
    4,15,1,13,1,2,1,0,1,10,4,15,1,10,1,14,6,15,1,9,1,1,1,12,7,15,1,9,2,0,1,1,
    1,10,11,15,1,10,1,1,6,0,1,3,1,10,1,14,11,15,1,11,1,6,2,2,1,1,9,0,1,1,1,2,
    1,3,1,8,1,12,11,15,1,14,1,8,1,1,7,0,1,1,1,12,33,15,1,8,1,2,8,0,1,2,1,11,
    3,15,1,13,1,4,19,0,1,1,14,7,1,5,1,2,2,0,1,7,1,1,38,0,1,4,2,7,1,8,1,11,
    1,10,1,13,8,15,4,14,1,13,3,12,4,14,4,15,1,14,1,13,1,10,2,4,1,3,3,0,1,3,2,8,
    1,10,3,14,1,15,1,11,2,0,1,1,1,10,2,14,1,15,1,10,1,9,1,10,1,12,15,14,1,13,3,12,
    1,11,1,10,1,12,9,15,3,14,1,10,1,15,1,14,13,15,1,13,1,12,2,14,19,15,1,12,1,3,4,0,
    1,12,5,15,1,9,1,6,3,15,1,6,1,13,10,15,6,14,1,5,1,2,1,13,1,14,1,15,1,3,1,2,
    10,14,1,2,1,0,1,10,1,15,9,14,1,11,1,1,17,0,1,4,1,10,2,13,1,7,1,3,206,0,1,3,
    1,2,196,0,1,2,1,10,1,12,1,4,15,0,2,1,1,2,1,6,1,9,1,11,3,13,1,14,1,13,27,14,
    2,15,1,14,45,15,1,14,1,13,1,12,1,10,1,7,1,4,4,0,1,2,1,15,1,10,5,0,1,11,3,15,
    1,11,1,10,28,15,2,13,5,15,1,6,1,0,1,10,12,15,2,6,7,15,1,13,1,3,1,0,1,3,1,12,
    11,15,1,11,1,2,5,0,1,1,1,9,1,14,10,15,1,13,1,7,1,2,1,1,17,0,1,1,1,2,1,9,
    1,14,10,15,1,12,1,3,6,0,1,1,1,11,25,15,1,13,1,14,5,15,1,4,11,0,1,1,1,9,3,15,
    1,11,1,1,9,0,1,3,1,7,1,10,1,11,1,12,1,13,3,12,1,8,15,7,1,3,42,0,1,8,3,15,
    16,14,2,12,1,13,11,14,1,13,1,14,1,12,1,3,2,0,1,1,1,4,1,3,1,6,1,13,3,14,1,12,
    1,2,2,0,1,8,1,15,25,14,1,12,1,13,1,14,9,15,3,14,1,12,3,14,36,15,1,12,1,2,3,0,
    1,3,5,15,1,14,1,8,1,12,2,15,2,14,10,15,4,14,1,15,1,13,1,2,1,5,2,15,1,12,1,0,
    1,10,8,14,1,15,1,10,1,0,1,9,1,15,9,14,1,12,1,1,15,0,1,1,1,8,1,13,1,14,1,13,
    1,6,1,1,255,0,149,0,1,1,1,5,1,10,1,12,1,9,2,7,1,6,2,5,1,3,2,2,14,0,1,6,
    2,13,29,14,2,15,1,14,2,15,1,14,48,15,1,14,1,12,1,8,1,2,1,10,1,15,1,5,5,0,1,13,
    2,15,1,13,2,0,1,1,1,6,1,13,26,15,1,12,1,14,4,15,1,9,1,0,1,9,12,15,1,6,1,10,
    7,15,1,8,1,0,1,4,1,13,11,15,1,12,1,2,5,0,1,6,1,14,10,15,1,12,1,3,2,2,22,0,
    1,1,1,7,1,14,10,15,1,5,6,0,1,10,1,15,2,14,29,15,1,14,1,12,1,7,11,0,1,7,3,15,
    1,8,6,0,1,3,1,10,1,14,9,15,14,14,1,13,1,15,1,12,1,2,38,0,1,5,2,6,1,11,1,15,
    17,14,1,15,1,9,1,6,1,8,13,14,1,15,1,12,2,6,1,5,1,2,3,0,1,11,3,14,1,12,1,6,
    1,8,1,12,29,14,9,15,3,14,1,13,3,14,25,15,2,14,10,15,1,11,1,1,3,0,1,10,5,15,1,11,
    1,12,14,15,4,14,1,15,1,12,1,1,1,9,2,15,1,6,1,2,1,13,8,14,1,15,1,2,1,6,11,14,
    1,2,13,0,2,4,1,12,3,15,1,5,255,0,90,0,1,2,53,0,3,1,1,2,1,5,1,8,1,10,3,11,
    2,12,1,11,11,12,2,11,1,8,1,5,1,3,1,4,1,1,3,0,1,4,1,12,2,13,29,14,1,15,2,14,
    56,15,1,13,1,3,2,1,2,0,1,2,1,14,2,15,1,6,5,0,1,3,1,11,1,14,24,15,1,14,4,15,
    1,10,1,0,1,9,11,15,1,14,1,11,1,13,6,15,1,12,1,3,1,8,1,13,11,15,1,13,1,3,4,0,
    1,2,1,13,9,15,1,14,1,10,1,2,28,0,1,1,1,9,1,14,9,15,1,8,1,1,4,0,1,8,1,15,
    2,13,33,15,1,12,1,4,1,1,8,0,1,7,3,15,1,5,1,0,1,1,1,3,1,8,1,14,28,15,1,12,
    1,3,34,0,1,4,1,9,1,7,1,13,3,15,1,14,5,13,7,12,6,13,1,14,1,2,2,0,15,14,1,15,
    1,12,1,10,1,9,1,2,3,0,2,8,1,9,1,13,4,14,1,12,1,13,8,14,1,15,17,14,9,15,7,14,
    10,15,1,12,2,1,1,10,11,15,1,4,1,8,11,15,1,9,4,0,1,14,20,15,4,14,1,15,1,9,1,3,
    2,14,1,15,1,2,1,7,8,14,1,15,1,10,1,5,1,13,10,14,1,3,12,0,1,1,1,7,1,14,3,15,
    1,12,1,2,8,0,3,1,255,0,128,0,2,1,1,2,1,5,1,6,1,8,3,11,6,12,2,11,1,12,1,11,
    10,12,1,13,1,12,5,13,1,11,1,6,1,4,1,10,3,13,31,14,35,15,1,13,1,6,1,7,1,9,1,10,
    1,11,2,15,2,14,15,15,1,14,1,11,1,4,1,2,1,5,1,14,1,15,1,13,1,1,7,0,1,3,1,10,
    1,14,27,15,1,13,1,2,1,8,11,15,2,14,7,15,1,6,1,4,1,14,11,15,1,14,1,4,3,0,1,2,
    1,9,9,15,1,14,1,10,1,2,32,0,1,5,1,13,9,15,1,9,1,1,3,0,1,6,1,15,1,12,1,10,
    35,15,1,14,1,8,1,2,7,0,1,9,2,15,1,11,1,7,1,13,29,15,1,12,1,4,36,0,1,8,3,15,
    3,13,1,7,2,2,1,1,10,0,5,2,4,0,1,5,1,15,14,14,1,12,1,11,1,14,1,11,1,1,4,0,
    1,2,1,15,4,14,1,12,1,7,1,12,2,13,5,14,2,15,18,14,7,15,7,14,10,15,1,8,2,0,1,7,
    10,15,1,13,1,12,13,15,1,7,3,0,1,6,20,15,4,14,1,15,1,7,1,5,1,15,1,14,1,11,1,1,
    1,11,1,15,7,14,1,15,1,8,1,12,1,15,9,14,1,4,11,0,1,2,1,8,5,15,1,9,6,0,1,1,
    2,2,1,6,1,10,1,14,1,10,16,0,1,1,2,2,2,5,2,6,1,3,1,5,1,3,255,0,99,0,1,1,
    1,2,1,6,1,9,1,10,1,11,1,12,11,11,10,12,5,13,1,14,2,12,4,13,2,14,6,13,27,14,1,15,
    3,14,33,15,1,13,1,3,3,0,1,3,1,13,1,11,1,3,1,6,1,8,1,10,1,12,1,13,1,14,13,15,
    1,14,1,12,2,15,1,10,10,0,1,4,1,10,1,14,26,15,1,9,1,7,19,15,1,10,1,4,1,14,11,15,
    1,14,1,5,2,0,1,1,1,6,1,14,9,15,1,11,1,4,35,0,1,2,1,11,9,15,1,8,3,0,1,4,
    1,15,1,11,1,8,37,15,1,14,1,8,1,2,4,0,1,1,1,6,33,15,1,9,6,0,1,1,29,0,2,2,
    1,5,1,8,1,7,1,5,1,2,2,1,23,0,1,1,1,14,3,15,14,14,1,15,1,3,4,0,1,2,1,15,
    6,14,1,10,1,9,1,10,1,12,2,13,1,14,3,15,18,14,7,15,7,14,9,15,1,13,1,2,1,0,1,4,
    1,14,26,15,1,4,2,0,1,1,1,13,19,15,4,14,1,13,1,8,1,10,1,14,1,15,1,6,1,5,9,14,
    2,13,9,14,1,15,1,6,10,0,1,1,1,7,1,14,4,15,1,13,1,6,2,0,1,1,1,2,1,3,1,5,
    1,9,1,13,1,14,5,15,1,6,12,0,1,2,1,3,1,7,1,12,1,14,3,15,1,14,1,13,2,11,1,7,
    1,1,255,0,72,0,2,1,23,0,1,3,1,8,1,11,1,12,5,11,2,12,1,10,5,11,2,12,1,11,2,9,
    2,8,1,7,3,5,1,6,2,7,3,9,1,10,1,12,15,13,27,14,36,15,1,12,1,2,2,0,1,6,1,7,
    5,0,1,1,1,2,1,5,1,8,1,11,1,12,1,14,13,15,1,9,1,1,11,0,1,5,1,11,25,15,1,14,
    1,13,18,15,1,14,1,8,1,14,12,15,1,8,2,0,1,3,1,10,9,15,1,13,1,6,39,0,1,8,1,14,
    8,15,1,7,2,0,1,2,1,15,1,10,1,5,39,15,1,14,1,5,1,1,1,0,1,3,1,9,1,14,14,15,
    1,13,1,11,1,10,15,15,1,9,1,0,1,1,5,0,1,8,1,3,12,2,15,0,1,4,1,10,1,11,1,4,
    30,0,1,5,1,11,1,10,1,12,1,15,13,14,1,15,1,9,1,7,1,8,2,3,1,5,1,14,1,13,8,14,
    1,12,2,11,1,13,3,15,18,14,7,15,7,14,9,15,1,10,1,0,1,1,1,9,15,15,1,14,1,9,10,15,
    1,13,1,2,2,0,1,4,19,15,3,14,1,15,1,12,1,7,3,14,1,3,1,10,1,15,19,14,1,8,1,1,
    9,0,1,5,1,11,5,15,1,12,1,5,1,2,1,4,1,5,1,9,1,12,1,14,9,15,1,12,1,2,9,0,
    1,2,1,5,1,11,4,15,1,13,1,9,1,5,1,1,255,0,101,0,1,6,6,11,1,12,1,11,2,9,2,6,
    5,11,1,12,1,8,1,4,1,2,1,1,4,0,3,1,1,3,1,2,1,3,1,4,1,5,1,6,1,9,1,12,
    16,13,14,14,2,13,8,14,28,15,1,13,1,14,8,15,1,10,1,1,13,0,1,2,1,6,1,9,1,14,12,15,
    1,11,1,6,1,1,10,0,1,1,1,8,1,13,43,15,1,14,1,13,12,15,1,11,1,0,1,1,1,7,1,13,
    9,15,1,10,1,3,5,0,1,2,1,1,34,0,1,6,1,14,8,15,1,4,1,0,1,2,1,15,1,10,1,5,
    1,14,40,15,1,10,1,8,1,14,16,15,1,12,1,9,1,5,1,8,1,10,3,9,1,10,1,14,7,15,1,8,
    8,0,1,10,1,11,1,7,10,8,2,7,1,4,1,3,1,1,11,0,1,3,2,4,1,2,31,0,1,1,1,0,
    1,2,1,8,1,13,1,15,12,14,3,15,2,13,1,11,2,5,1,8,7,14,1,13,4,14,2,15,19,14,6,15,
    4,14,2,13,1,14,8,15,1,14,1,5,1,0,1,5,16,15,1,12,1,0,1,9,10,15,1,10,2,0,1,1,
    1,11,18,15,4,14,1,12,1,9,2,15,1,9,1,6,1,13,18,14,1,15,1,10,1,1,8,0,1,3,1,9,
    7,15,2,9,1,13,15,15,1,8,1,1,6,0,1,2,1,6,1,12,4,15,1,12,1,7,1,3,255,0,102,0,
    1,1,1,6,1,10,3,11,1,12,1,10,1,8,1,5,1,4,1,2,1,0,1,1,1,8,5,11,1,10,3,0,
    1,1,1,4,1,5,1,7,1,8,3,10,2,11,3,10,1,11,2,12,18,13,11,14,3,15,6,14,1,12,1,14,
    28,15,1,8,1,10,9,15,1,7,16,0,1,12,1,14,1,9,1,11,1,14,10,15,1,10,1,5,11,0,1,4,
    1,10,55,15,1,13,1,2,1,3,1,10,9,15,1,12,1,6,1,1,5,0,1,8,1,11,1,10,2,9,2,8,
    2,7,3,6,1,5,1,4,1,3,1,2,1,1,21,0,1,5,1,13,7,15,1,14,1,3,1,2,1,15,1,11,
    1,4,1,13,62,15,1,10,4,9,1,10,1,14,6,15,1,8,9,0,1,10,1,13,1,9,1,6,9,7,1,11,
    3,15,1,9,50,0,1,4,1,8,1,13,1,15,4,14,1,15,9,14,1,15,1,12,2,0,1,3,1,12,11,14,
    2,15,18,14,7,15,4,14,2,12,1,13,1,14,7,15,1,13,1,0,1,1,1,12,8,15,1,13,1,14,7,15,
    1,11,1,3,1,11,10,15,1,8,2,0,1,5,19,15,3,14,2,13,2,15,1,6,1,8,1,15,8,14,2,15,
    8,14,1,12,1,2,7,0,1,1,1,6,1,13,26,15,1,14,1,4,5,0,1,5,1,11,4,15,1,12,1,7,
    1,2,255,0,103,0,1,1,1,7,3,10,1,12,1,11,1,6,1,3,1,1,3,0,1,3,1,10,1,12,1,11,
    1,12,3,11,1,9,1,5,1,6,1,7,1,8,1,10,1,12,2,13,7,12,6,13,1,12,18,13,8,14,1,11,
    1,7,1,5,1,10,5,14,1,7,2,14,27,15,1,11,1,3,1,13,8,15,1,14,1,4,14,0,1,2,1,14,
    1,13,1,0,1,2,1,4,1,7,1,12,9,15,1,14,1,10,1,4,8,0,1,1,2,0,1,6,1,13,52,15,
    1,14,1,2,1,5,1,13,9,15,1,10,1,2,5,0,1,1,1,9,12,15,2,14,1,13,1,12,1,11,2,10,
    1,8,1,7,1,3,1,1,16,0,1,6,8,15,1,11,1,1,1,15,1,11,1,2,1,12,31,15,1,14,1,11,
    1,13,40,15,1,7,10,0,1,10,1,13,1,12,1,10,1,6,7,7,1,5,2,6,1,5,1,6,1,5,52,0,
    1,3,1,8,1,14,2,15,1,14,1,11,11,14,1,9,1,0,1,2,1,12,10,14,6,15,14,14,9,15,3,14,
    1,12,2,13,1,12,1,14,6,15,1,8,1,1,1,8,8,15,1,12,1,2,1,10,8,15,1,11,1,4,1,14,
    10,15,1,5,1,0,1,1,1,11,19,15,1,14,1,15,1,14,2,15,1,13,1,6,1,12,1,15,1,14,13,15,
    4,14,1,3,7,0,1,3,1,11,29,15,1,11,1,1,3,0,1,7,1,14,4,15,1,8,1,2,255,0,72,0,
    2,1,30,0,1,1,1,7,3,10,1,12,1,7,1,3,5,0,1,2,1,10,1,11,1,10,1,12,1,7,1,10,
    2,11,1,12,1,11,15,12,4,13,1,12,17,13,8,14,1,15,1,12,1,2,2,0,1,5,5,14,1,9,1,13,
    1,14,28,15,2,3,1,14,8,15,1,13,1,1,13,0,1,7,1,15,1,9,4,0,1,2,1,5,1,11,9,15,
    1,14,1,10,1,3,8,0,1,3,1,7,1,13,52,15,1,4,1,7,10,15,1,5,1,1,5,0,1,1,1,11,
    22,15,1,13,1,12,1,9,1,7,1,3,13,0,1,3,1,14,8,15,1,11,1,14,1,11,1,1,1,11,27,15,
    1,13,1,10,1,6,1,5,1,8,1,12,1,14,17,15,1,11,1,7,1,5,3,4,1,5,1,8,1,13,14,15,
    1,1,10,0,1,10,1,13,2,12,1,10,1,6,6,7,1,4,1,1,58,0,1,4,2,8,1,5,1,3,1,11,
    11,14,2,10,1,13,1,14,1,13,1,14,2,15,7,14,7,15,11,14,10,15,3,14,2,15,2,14,6,15,1,1,
    1,2,1,14,7,15,1,14,1,2,1,5,1,13,9,15,1,10,1,6,10,15,1,13,1,2,1,0,1,5,18,15,
    1,14,1,15,2,14,2,15,1,9,1,8,18,15,1,14,1,5,7,0,1,8,1,13,31,15,1,6,2,0,1,9,
    4,15,1,14,1,6,255,0,106,0,1,5,1,11,3,10,1,4,1,1,5,0,1,2,1,10,1,11,1,10,1,12,
    1,6,1,1,1,10,2,11,1,12,3,11,6,12,2,11,5,12,22,13,8,14,1,15,1,10,1,0,1,1,1,0,
    1,5,5,14,1,11,1,13,1,14,28,15,1,6,1,0,1,4,9,15,1,10,1,1,12,0,1,11,1,15,1,4,
    6,0,1,1,1,10,10,15,1,13,1,9,1,1,3,0,1,3,1,9,1,12,1,13,53,15,1,8,1,11,9,15,
    1,12,1,3,7,0,1,10,27,15,1,13,1,12,1,10,1,7,1,2,9,0,1,1,3,12,8,15,1,11,1,0,
    1,8,24,15,1,13,1,5,1,3,1,1,1,2,1,7,1,11,1,13,15,15,2,11,1,15,1,13,1,2,7,0,
    1,2,1,5,1,13,11,15,1,10,1,1,10,0,1,10,1,13,3,12,1,10,1,6,3,7,1,8,1,6,1,4,
    3,5,1,4,59,0,1,1,1,9,11,14,2,15,2,14,1,10,1,2,2,9,7,14,7,15,11,14,10,15,2,14,
    10,15,1,11,1,0,1,11,8,15,1,6,1,5,1,14,11,15,1,9,1,8,10,15,1,10,1,0,1,1,1,11,
    17,15,1,14,1,15,1,14,3,15,1,10,1,11,18,15,1,7,6,0,1,3,1,11,33,15,1,14,1,2,1,9,
    4,15,1,14,1,5,255,0,39,0,2,1,65,0,1,3,2,10,1,11,1,8,1,2,6,0,1,1,1,10,1,12,
    1,10,1,12,1,7,1,0,1,5,3,11,2,12,2,11,1,12,1,11,11,12,3,13,1,12,17,13,1,14,1,13,
    8,14,1,9,1,0,1,1,1,0,1,5,5,14,1,9,1,13,29,15,1,9,1,1,1,0,1,7,9,15,1,6,
    11,0,1,1,2,14,6,0,1,1,1,0,1,9,1,15,1,13,1,11,9,15,1,13,1,7,1,6,1,11,1,13,
    55,15,1,14,1,12,9,15,1,9,1,1,7,0,1,8,32,15,1,13,1,11,1,7,8,0,1,9,1,12,1,6,
    1,13,7,15,1,12,1,0,1,6,23,15,1,12,1,2,1,0,1,2,1,10,1,13,16,15,1,14,1,6,1,1,
    1,3,1,13,1,14,1,1,9,0,1,2,1,7,1,15,7,14,1,12,1,11,1,2,11,0,1,10,1,13,3,12,
    1,13,1,9,1,3,3,4,6,1,59,0,1,1,1,10,15,14,1,13,1,11,1,5,1,3,7,14,7,15,11,14,
    10,15,2,14,10,15,1,5,1,6,8,15,1,8,1,4,1,14,4,15,2,14,7,15,2,11,10,15,1,6,1,0,
    1,6,17,15,1,14,4,15,1,13,1,11,18,15,1,10,6,0,1,7,1,14,35,15,1,12,4,15,1,14,1,5,
    255,0,106,0,1,1,1,8,1,10,1,11,1,8,1,1,6,0,1,1,1,10,2,11,1,12,1,8,1,0,1,5,
    6,11,15,12,23,13,8,14,1,8,1,1,2,0,1,5,3,14,1,15,1,14,1,7,1,14,11,15,1,13,17,15,
    1,14,1,2,2,0,1,8,8,15,1,14,1,1,10,0,1,3,1,14,1,13,8,0,1,9,1,15,1,11,1,1,
    1,4,1,13,77,15,1,6,8,0,1,6,36,15,1,13,1,8,1,2,5,0,1,5,1,15,1,3,1,7,7,15,
    1,11,1,0,1,5,22,15,1,8,1,1,1,5,1,12,1,14,13,15,1,14,1,10,1,6,1,2,1,7,1,15,
    1,9,2,0,1,11,1,15,1,1,11,0,1,3,6,14,1,13,1,10,1,8,1,1,11,0,1,10,1,13,3,12,
    1,13,1,9,70,0,1,1,1,4,1,12,1,15,13,14,1,15,1,13,1,10,1,6,1,13,5,14,8,15,11,14,
    20,15,1,14,1,1,8,15,1,11,1,3,1,13,5,15,1,7,1,4,1,14,7,15,1,13,1,14,9,15,1,13,
    1,4,1,3,1,11,21,15,2,12,17,15,1,12,1,1,4,0,1,2,1,10,42,15,1,7,18,0,1,4,1,11,
    255,0,87,0,1,6,2,10,1,8,1,1,6,0,1,1,1,9,2,11,1,12,1,8,1,0,1,4,7,11,15,12,
    1,13,1,12,1,13,1,12,17,13,1,14,2,13,6,14,1,13,1,5,3,0,1,5,5,14,1,6,1,13,10,15,
    1,14,1,8,2,15,2,14,14,15,1,3,3,0,1,11,8,15,1,12,1,1,9,0,1,8,1,15,1,8,8,0,
    1,9,1,15,1,11,2,0,1,1,1,7,1,14,73,15,1,14,1,5,8,0,1,4,1,14,38,15,1,14,1,11,
    1,6,3,0,1,3,1,15,1,7,1,0,1,11,6,15,1,14,1,4,1,3,1,14,21,15,2,11,14,15,1,11,
    1,5,1,1,4,0,1,6,1,15,1,5,1,0,1,9,1,15,1,5,12,0,1,3,5,14,1,11,1,7,1,6,
    1,1,11,0,1,10,1,13,3,12,1,13,1,8,72,0,1,1,1,8,1,13,15,14,1,12,1,10,1,12,4,14,
    9,15,10,14,20,15,1,9,1,10,7,15,1,13,1,3,1,12,5,15,1,11,2,0,1,6,8,15,1,14,10,15,
    1,10,1,0,1,7,20,15,1,14,1,13,17,15,1,13,1,1,4,0,1,4,1,13,42,15,1,9,15,0,2,1,
    1,5,1,12,2,15,255,0,13,0,1,2,58,0,1,2,13,0,1,4,2,10,1,9,1,2,7,0,1,8,2,11,
    1,12,1,9,1,1,1,3,1,10,6,11,15,12,1,13,3,12,17,13,1,14,2,13,7,14,1,13,1,2,3,0,
    1,4,1,13,2,14,1,15,1,14,1,5,1,13,10,15,1,13,1,5,2,15,2,11,14,15,1,7,3,0,1,1,
    1,13,8,15,1,10,9,0,1,11,1,15,1,3,8,0,1,9,1,15,1,11,4,0,1,1,1,9,1,14,12,15,
    2,14,1,12,3,11,1,14,51,15,1,12,1,3,8,0,1,2,1,12,10,15,1,14,2,13,2,14,27,15,1,13,
    1,5,1,1,1,0,1,11,1,10,1,0,1,3,1,13,6,15,1,12,1,4,1,11,35,15,1,13,1,6,8,0,
    1,8,1,14,1,2,1,4,1,15,1,9,13,0,1,3,1,6,1,7,1,9,1,11,1,7,1,3,1,4,1,1,
    11,0,1,10,1,13,3,12,1,13,1,8,74,0,1,2,1,9,16,14,1,13,1,12,4,14,9,15,9,14,20,15,
    1,10,8,15,1,5,1,10,5,15,1,14,1,4,3,0,1,6,19,15,1,6,1,2,1,13,19,15,2,14,17,15,
    1,4,3,0,1,1,1,7,43,15,1,11,15,0,1,1,1,6,1,13,4,15,255,0,86,0,1,8,2,10,1,3,
    7,0,1,7,3,11,1,10,1,3,1,2,1,10,7,11,1,12,1,11,15,12,19,13,10,14,1,13,1,1,3,0,
    1,4,1,13,4,14,1,4,1,13,10,15,1,13,1,1,2,15,1,9,1,8,14,15,1,12,1,1,3,0,1,2,
    1,14,8,15,1,5,7,0,1,1,1,13,1,12,9,0,1,8,1,15,1,12,4,0,1,2,1,8,13,15,1,8,
    1,1,4,0,1,13,50,15,1,10,1,1,9,0,1,6,9,15,1,14,1,10,1,3,2,0,1,2,1,4,1,7,
    1,14,27,15,1,11,1,2,1,8,1,11,1,1,1,0,1,6,7,15,1,7,1,10,35,15,1,12,1,9,1,6,
    1,2,1,1,5,0,1,1,1,13,1,8,1,0,1,13,1,12,14,0,1,6,1,9,1,11,1,14,1,8,1,3,
    1,4,1,1,11,0,1,10,1,13,3,12,1,13,1,8,76,0,1,4,1,11,21,14,9,15,8,14,28,15,1,14,
    1,13,6,15,1,7,5,0,1,8,18,15,1,13,1,1,1,7,37,15,1,7,3,0,1,2,1,11,23,15,2,14,
    1,13,1,11,1,10,4,9,1,10,1,11,1,12,1,14,8,15,1,4,13,0,1,2,1,7,1,13,6,15,255,0,
    85,0,1,2,2,10,1,6,7,0,1,6,2,10,2,11,1,4,1,1,1,9,1,12,8,11,15,12,20,13,9,14,
    1,15,1,12,4,0,1,3,1,12,3,14,1,13,1,1,1,13,2,14,8,15,1,10,1,1,2,15,1,9,1,6,
    15,15,1,2,4,0,1,5,1,14,7,15,1,14,1,2,6,0,1,3,1,14,1,7,9,0,1,6,1,15,1,11,
    2,0,1,1,1,5,1,14,14,15,1,13,1,8,1,3,3,0,1,6,49,15,1,10,1,1,9,0,1,2,1,10,
    1,14,7,15,1,11,1,4,4,0,1,1,1,4,1,8,1,14,28,15,1,14,1,13,1,11,1,1,2,0,1,10,
    6,15,2,11,39,15,1,10,1,5,1,2,4,0,1,4,1,13,1,1,1,12,1,14,14,0,1,1,1,10,1,13,
    1,15,1,9,1,3,1,4,1,1,11,0,1,10,3,12,1,9,1,13,1,8,78,0,1,7,1,12,1,15,18,14,
    10,15,7,14,35,15,1,10,1,0,1,1,5,0,1,9,18,15,1,8,1,3,1,13,35,15,1,10,1,1,2,0,
    1,4,1,14,20,15,1,14,1,12,1,10,1,8,1,6,1,3,10,0,1,4,1,10,1,14,6,15,1,11,11,0,
    1,1,1,4,1,13,8,15,255,0,85,0,1,8,1,10,1,9,1,1,6,0,1,5,3,10,1,11,1,4,1,0,
    1,8,10,11,6,12,1,13,7,12,1,13,2,12,19,13,9,14,1,11,4,0,1,2,1,12,1,15,1,14,1,15,
    1,13,1,1,1,13,10,15,1,6,1,2,1,14,1,15,1,11,1,6,1,13,14,15,1,6,5,0,1,7,8,15,
    1,12,1,1,5,0,1,5,1,15,1,3,9,0,1,6,1,15,1,11,1,0,1,3,1,10,18,15,1,14,1,8,
    1,4,1,2,1,0,1,6,1,14,46,15,1,8,1,1,10,0,1,3,1,13,6,15,1,13,1,7,4,0,1,1,
    1,5,1,10,29,15,1,14,4,15,1,9,1,3,1,0,1,3,7,15,1,14,41,15,1,13,1,7,1,4,1,1,
    2,0,1,11,1,5,1,10,1,15,1,1,14,0,1,2,1,14,1,15,1,9,1,2,1,3,1,1,11,0,1,10,
    1,14,1,12,1,10,1,0,1,14,1,8,79,0,1,3,1,9,1,13,1,15,17,14,10,15,6,14,34,15,1,14,
    1,4,8,0,1,10,18,15,1,4,1,9,34,15,1,12,1,1,1,0,1,2,1,8,19,15,1,13,1,10,1,7,
    1,4,1,1,15,0,1,3,1,13,7,15,1,4,8,0,1,1,1,4,1,11,8,15,1,10,1,5,255,0,84,0,
    1,1,1,8,1,9,1,5,6,0,1,3,2,10,1,11,1,12,1,6,1,0,1,7,1,12,9,11,3,12,1,11,
    2,12,1,13,1,9,1,10,9,12,17,13,11,14,1,10,4,0,1,2,1,11,1,15,1,14,1,15,1,13,1,1,
    1,14,10,15,1,2,1,1,1,12,1,15,1,13,1,3,1,10,14,15,1,11,1,1,4,0,1,1,1,9,8,15,
    1,7,5,0,1,8,1,13,1,1,9,0,1,7,1,15,1,12,1,5,1,13,10,15,1,14,1,12,10,15,1,12,
    1,8,1,5,1,8,1,13,44,15,1,7,12,0,1,3,1,13,5,15,1,10,1,3,3,0,1,1,1,6,1,11,
    37,15,1,13,1,6,1,0,1,8,51,15,1,10,1,6,1,1,1,2,1,11,1,8,1,13,16,0,1,7,1,15,
    1,8,2,2,12,0,2,8,1,12,1,11,1,1,1,13,1,8,81,0,1,5,1,10,1,15,17,14,10,15,5,14,
    35,15,1,11,1,6,1,3,6,0,1,1,1,11,17,15,1,12,1,6,1,13,32,15,1,14,1,2,1,0,1,4,
    1,11,17,15,1,14,1,9,1,7,1,3,18,0,1,1,1,12,8,15,1,13,1,2,6,0,1,4,1,10,8,15,
    1,11,1,8,1,0,1,1,255,0,43,0,2,1,28,0,1,1,10,0,1,6,1,9,1,8,6,0,1,2,1,9,
    1,11,1,10,1,11,1,6,1,3,1,7,11,11,2,12,2,11,1,13,1,12,1,6,1,5,1,11,8,12,8,13,
    2,12,9,13,10,14,1,8,4,0,1,3,1,12,1,15,2,14,1,13,1,1,1,13,9,15,1,14,1,0,1,1,
    1,11,1,15,1,14,1,3,1,7,15,15,6,0,1,2,1,11,7,15,1,13,1,3,4,0,1,10,1,9,10,0,
    1,6,1,15,1,14,10,15,1,14,1,9,1,5,1,3,1,8,1,14,11,15,1,11,1,13,42,15,1,14,1,5,
    13,0,1,3,1,13,4,15,1,8,4,0,1,5,1,10,41,15,1,9,1,4,1,14,30,15,1,14,1,8,1,7,
    3,6,3,7,1,8,1,9,1,11,1,14,9,15,1,11,1,6,1,13,1,11,1,14,5,7,1,6,1,1,9,0,
    1,1,2,12,1,2,13,0,1,2,1,0,1,10,1,11,1,1,1,12,1,8,47,0,1,4,4,6,2,7,4,6,
    1,5,1,3,1,2,21,0,1,1,1,7,1,12,1,15,13,14,1,15,1,14,11,15,4,14,37,15,1,13,1,8,
    1,4,5,0,1,2,1,12,17,15,1,10,1,12,32,15,1,5,1,0,1,6,1,14,16,15,1,10,1,7,1,4,
    20,0,1,1,1,9,4,15,1,13,1,12,4,15,1,9,4,0,1,3,1,8,8,15,1,13,1,7,1,0,1,4,
    1,8,1,12,255,0,44,0,1,1,28,0,1,1,10,0,1,8,1,9,1,6,5,0,1,2,1,8,1,10,2,11,
    1,9,1,6,1,9,1,11,1,10,13,11,1,12,1,9,1,4,1,1,1,10,1,13,8,12,8,13,1,7,1,9,
    1,14,9,13,2,14,1,13,6,14,1,6,4,0,1,2,1,12,1,15,1,14,1,15,1,12,1,1,1,13,9,15,
    1,12,1,0,1,1,1,9,2,15,1,4,1,5,15,15,1,4,6,0,1,2,1,13,7,15,1,9,4,0,1,10,
    1,4,10,0,1,6,9,15,1,13,1,9,1,6,1,4,4,0,1,4,1,9,53,15,1,14,1,4,14,0,1,3,
    1,13,2,15,1,14,1,6,3,0,1,1,1,9,44,15,1,12,1,14,28,15,1,11,1,6,1,4,11,0,1,4,
    1,6,1,12,18,15,1,11,1,7,9,0,1,5,1,15,1,4,15,0,1,9,1,11,1,0,1,10,1,8,45,0,
    1,6,1,9,1,13,9,15,2,14,1,12,1,11,1,9,2,8,1,7,1,6,1,3,1,1,16,0,1,3,1,8,
    9,14,20,15,2,14,38,15,1,14,1,9,1,5,4,0,1,3,1,14,17,15,1,13,31,15,1,7,1,2,1,10,
    18,15,1,9,1,4,1,1,20,0,1,6,5,15,1,5,1,2,1,8,3,15,1,14,1,5,1,0,1,1,1,7,
    1,13,8,15,1,8,1,2,1,4,1,8,1,12,2,15,255,0,83,0,1,3,1,9,1,10,1,2,4,0,1,1,
    1,7,4,11,1,9,2,11,1,10,11,11,1,12,1,11,1,10,1,5,1,1,1,0,1,6,1,13,5,12,1,13,
    3,12,6,13,1,14,1,10,1,1,1,8,1,14,8,13,2,14,1,12,1,13,6,14,1,5,4,0,1,1,1,11,
    1,15,2,14,1,11,1,1,1,12,9,15,1,9,2,0,1,8,2,15,1,6,1,1,1,13,14,15,1,11,7,0,
    1,4,1,14,6,15,1,13,1,2,3,0,1,9,1,2,7,0,1,6,2,10,1,13,6,15,1,13,1,8,1,5,
    1,3,9,0,1,5,1,13,50,15,1,14,1,4,15,0,1,2,1,12,1,15,1,13,1,5,3,0,1,4,1,11,
    74,15,1,14,1,4,8,0,1,2,1,3,1,5,1,7,1,8,1,9,1,10,1,13,20,15,1,10,1,1,7,0,
    1,1,1,12,1,11,1,1,14,0,1,8,1,12,1,0,1,5,1,9,43,0,1,4,1,9,1,14,1,15,13,14,
    5,15,1,14,1,13,1,12,1,10,1,9,1,8,1,6,1,3,1,2,2,0,1,1,9,0,1,4,1,12,1,15,
    1,14,67,15,1,14,1,10,1,7,1,1,2,0,1,5,1,14,47,15,1,10,1,5,1,12,21,15,1,12,1,9,
    1,7,1,2,16,0,1,3,1,14,4,15,1,8,3,0,1,6,1,14,2,15,1,12,1,6,1,11,8,15,1,10,
    1,3,1,5,1,9,1,14,4,15,255,0,55,0,2,1,26,0,1,6,2,9,5,0,1,4,1,11,2,10,2,11,
    2,10,3,11,1,8,1,9,1,12,9,11,1,5,2,0,1,5,8,12,2,13,1,12,7,13,1,7,1,0,1,6,
    1,14,6,13,1,14,1,13,1,14,1,12,1,8,1,13,5,14,1,13,1,3,4,0,1,1,1,11,1,15,2,14,
    1,10,1,1,1,12,9,15,1,6,2,0,1,6,2,15,1,8,1,0,1,10,14,15,1,14,8,0,1,7,7,15,
    1,7,3,0,1,2,1,1,4,0,1,2,1,7,1,11,1,14,7,15,1,11,1,6,1,2,13,0,1,3,1,12,
    49,15,1,4,16,0,1,3,1,13,1,15,1,6,3,0,1,6,1,14,72,15,1,13,2,15,1,13,1,2,2,0,
    1,2,1,4,1,5,1,8,1,10,1,11,2,13,1,14,26,15,1,11,1,5,4,2,1,4,1,3,1,1,1,5,
    1,14,1,3,14,0,1,1,1,3,2,0,1,6,1,7,40,0,1,1,1,9,1,13,1,15,21,14,6,15,2,13,
    1,11,1,10,1,8,1,6,1,3,8,0,1,2,1,9,71,15,1,12,1,8,1,2,1,0,1,6,46,15,1,14,
    1,10,1,14,25,15,1,13,1,10,1,6,1,1,13,0,1,13,4,15,1,10,5,0,1,3,1,12,2,15,1,14,
    7,15,1,14,2,5,1,9,1,14,6,15,255,0,83,0,1,7,1,10,1,7,4,0,1,1,1,7,2,11,1,10,
    1,11,1,10,2,11,2,10,1,6,1,2,1,9,8,11,1,12,1,8,2,0,1,2,1,10,1,13,8,12,8,13,
    1,12,1,3,1,0,1,5,1,14,7,13,1,14,1,15,1,8,1,4,6,14,1,13,5,0,1,1,1,10,1,15,
    2,14,1,8,1,1,1,12,9,15,1,1,2,0,1,4,2,15,1,9,1,0,1,8,15,15,1,5,8,0,1,11,
    6,15,1,11,1,1,6,0,1,3,1,8,1,13,7,15,1,14,1,10,1,5,1,1,16,0,1,3,1,13,47,15,
    1,4,9,0,1,2,1,3,3,2,1,1,2,0,1,4,1,15,1,11,1,1,2,0,1,6,1,14,71,15,1,9,
    1,4,1,10,2,15,1,13,1,8,1,9,1,12,1,13,2,14,33,15,1,14,4,13,2,14,2,13,1,15,1,12,
    1,8,1,7,1,3,1,1,14,0,1,1,1,5,1,3,38,0,1,4,1,12,1,15,23,14,11,15,2,14,1,12,
    1,10,1,8,1,5,1,2,5,0,1,5,1,13,55,15,1,14,1,9,14,15,1,13,1,9,1,1,1,6,76,15,
    1,12,1,8,1,2,10,0,1,10,4,15,1,13,1,3,6,0,1,6,9,15,1,9,1,4,1,9,1,14,8,15,
    255,0,82,0,1,1,1,8,1,10,1,4,3,0,1,1,1,7,1,10,7,11,1,10,1,8,1,0,1,3,7,11,
    1,12,1,11,1,10,1,1,2,0,1,6,1,13,8,12,1,13,1,12,7,13,1,10,1,0,1,2,1,10,7,13,
    2,14,1,13,1,4,1,3,6,14,1,12,5,0,1,1,1,10,1,15,1,14,1,15,1,7,1,1,1,12,8,15,
    1,14,3,0,1,3,2,15,1,10,1,0,1,4,1,14,14,15,1,8,8,0,1,2,1,13,5,15,1,13,1,3,
    4,0,1,4,1,10,1,14,9,15,1,13,1,1,19,0,1,10,46,15,1,5,6,0,1,2,1,5,1,10,1,12,
    1,13,4,14,1,13,1,9,1,2,1,3,1,15,1,9,2,0,1,4,1,14,70,15,1,11,1,4,1,0,1,3,
    1,12,55,15,2,14,1,10,1,6,1,2,12,0,1,2,1,4,37,0,1,6,1,13,1,15,23,14,18,15,1,14,
    1,12,1,10,1,6,1,3,2,0,1,1,1,9,54,15,1,5,1,0,1,1,1,8,1,14,13,15,1,14,1,9,
    1,12,77,15,1,14,1,9,1,2,7,0,1,6,5,15,1,6,6,0,1,9,1,14,7,15,1,13,1,5,1,8,
    1,13,8,15,1,11,1,5,255,0,82,0,1,2,1,8,1,10,2,0,1,1,1,7,1,9,2,10,2,11,6,10,
    1,4,1,0,1,4,1,12,6,11,1,12,1,11,1,5,2,0,1,3,1,11,11,12,7,13,1,7,1,0,1,8,
    1,14,8,13,1,15,1,10,1,0,1,4,1,13,5,14,1,12,6,0,1,10,3,15,1,5,1,0,1,11,8,15,
    1,11,3,0,1,3,2,15,1,11,1,2,1,0,1,12,14,15,1,12,9,0,1,4,5,15,1,14,1,4,2,0,
    1,5,1,12,12,15,1,14,20,0,1,7,45,15,1,5,5,0,1,3,1,9,1,14,10,15,1,14,1,12,1,15,
    1,7,1,0,1,3,1,13,69,15,1,13,1,5,1,6,1,9,1,12,61,15,1,14,1,11,1,5,1,1,10,0,
    2,2,34,0,1,1,1,9,26,14,23,15,1,14,1,12,1,7,1,4,1,5,1,14,51,15,1,10,1,1,2,0,
    1,2,1,1,1,9,1,14,93,15,1,14,1,8,1,1,4,0,1,3,1,14,4,15,1,8,5,0,1,4,1,12,
    8,15,1,9,1,7,1,13,7,15,1,14,1,11,1,4,255,0,84,0,1,2,1,8,1,10,1,1,1,5,7,10,
    1,9,1,3,1,9,2,10,1,8,1,0,1,1,1,6,8,11,1,9,2,0,1,1,1,9,1,13,11,12,1,13,
    1,12,4,13,1,12,1,2,1,4,1,14,10,13,1,5,1,0,1,4,1,13,5,14,1,11,6,0,1,10,1,15,
    2,14,1,4,1,0,1,10,8,15,1,9,3,0,1,3,1,14,1,15,1,12,1,2,1,0,1,11,15,15,1,3,
    9,0,1,7,5,15,1,7,1,5,1,13,14,15,1,14,20,0,1,2,1,13,43,15,1,8,4,0,1,3,1,11,
    16,15,1,7,1,1,1,11,69,15,1,11,1,9,1,13,67,15,1,13,1,6,1,1,43,0,1,1,1,10,1,15,
    26,14,27,15,2,13,50,15,1,14,1,3,6,0,1,1,1,8,1,13,93,15,1,14,1,7,1,1,2,0,1,12,
    4,15,1,12,1,2,3,0,1,1,1,7,9,15,1,10,1,12,7,15,1,14,1,12,1,6,1,1,1,5,1,10,
    1,13,255,0,82,0,1,2,1,9,9,10,1,5,1,0,1,4,3,10,1,3,1,0,1,2,1,10,8,11,1,4,
    2,0,1,4,13,12,6,13,1,10,1,2,10,13,1,14,1,11,2,0,1,3,1,12,5,14,1,10,6,0,1,10,
    1,15,2,14,1,2,1,0,1,9,8,15,1,6,3,0,1,2,1,11,1,15,1,14,1,4,1,0,1,7,15,15,
    1,6,8,0,1,1,1,2,1,14,2,15,1,14,18,15,1,14,1,1,11,0,1,2,8,0,1,10,42,15,1,11,
    1,1,1,0,1,1,1,2,1,10,18,15,1,12,1,10,19,15,1,14,122,15,1,14,1,4,1,1,40,0,1,2,
    1,11,1,15,3,14,1,15,2,14,5,13,3,14,4,15,9,14,79,15,1,4,9,0,1,1,1,8,1,13,93,15,
    1,14,1,4,1,10,4,15,1,14,1,4,3,0,1,2,1,12,7,15,2,14,10,15,1,10,1,6,1,12,4,15,
    255,0,81,0,1,1,1,4,1,9,7,10,1,11,1,7,1,1,1,0,1,8,1,11,1,10,1,7,2,0,1,3,
    1,12,7,11,1,10,2,0,1,1,1,10,13,12,6,13,2,10,9,13,2,14,1,12,1,1,1,0,1,3,1,12,
    5,14,1,9,6,0,1,10,1,15,2,14,2,0,1,9,8,15,1,4,3,0,1,1,1,10,2,15,1,5,1,0,
    1,2,1,14,14,15,1,10,2,0,1,1,1,2,2,3,1,5,1,7,1,11,1,14,23,15,1,3,11,0,1,8,
    1,6,1,1,6,0,1,4,1,14,40,15,1,13,1,3,1,0,1,3,1,10,39,15,3,12,86,15,2,14,1,13,
    1,12,1,11,1,10,1,9,4,8,1,9,1,12,8,15,1,14,16,15,1,10,1,2,38,0,1,3,1,11,1,15,
    1,13,1,14,1,15,1,12,1,11,1,9,1,7,1,5,3,4,1,5,1,6,1,7,1,8,2,10,1,11,2,12,
    1,13,1,14,4,15,2,14,78,15,1,9,1,1,11,0,1,1,1,8,1,12,98,15,1,7,2,0,1,1,1,7,
    9,15,1,14,10,15,1,14,7,15,255,0,80,0,1,3,1,8,1,9,2,10,1,11,3,10,1,9,1,10,1,8,
    1,3,2,1,1,9,1,12,1,10,1,2,2,0,1,6,1,12,7,11,1,7,1,0,1,1,1,6,1,13,13,12,
    1,13,2,12,15,13,1,15,1,11,2,0,1,2,1,11,1,15,4,14,1,8,6,0,1,10,1,15,2,14,1,1,
    1,0,1,8,8,15,1,2,3,0,1,1,1,9,1,15,1,14,1,4,2,0,1,12,14,15,1,13,1,4,1,5,
    1,10,1,13,29,15,1,4,12,0,1,15,1,9,1,3,6,0,1,11,39,15,1,14,1,6,1,3,1,9,39,15,
    1,12,1,9,1,7,1,12,8,15,1,13,1,12,1,11,15,15,1,14,2,13,1,12,2,11,2,9,1,8,1,9,
    1,10,1,14,49,15,1,12,1,4,1,1,9,0,1,1,1,8,1,14,5,15,1,14,1,9,1,6,1,9,1,11,
    1,12,1,13,12,15,1,13,1,3,36,0,1,3,1,12,2,14,1,15,1,13,1,8,1,3,14,0,1,1,1,3,
    1,6,1,7,1,8,1,10,2,11,1,12,1,14,77,15,1,12,1,2,15,0,1,6,1,10,1,14,94,15,1,10,
    2,0,1,3,1,10,29,15,255,0,78,0,1,2,1,5,3,9,2,10,1,7,1,9,1,10,2,9,1,10,1,3,
    2,0,1,5,2,11,1,8,2,0,1,1,1,10,8,11,1,2,1,0,1,2,1,12,1,11,13,12,10,13,1,12,
    7,13,1,14,1,12,2,0,1,2,1,12,1,15,4,14,1,8,6,0,1,10,1,15,2,14,1,1,1,0,1,7,
    7,15,1,14,1,1,4,0,1,7,1,15,1,14,1,5,2,0,1,10,48,15,1,6,12,0,1,6,1,15,1,13,
    1,5,5,0,1,6,1,14,38,15,1,11,1,7,1,14,17,15,1,14,2,13,1,14,17,15,1,14,1,8,1,4,
    1,8,7,15,1,13,1,10,1,7,1,4,1,0,1,5,1,14,12,15,1,12,1,8,1,5,1,4,1,3,1,1,
    3,0,1,2,1,4,1,7,1,9,1,13,49,15,1,14,1,7,1,4,5,0,4,1,2,0,1,4,1,11,5,15,
    1,12,1,1,2,0,1,1,1,4,1,6,1,8,1,11,1,12,9,15,1,13,1,3,34,0,1,3,1,12,3,14,
    1,9,1,3,22,0,1,1,1,2,1,4,1,6,1,7,1,9,1,11,1,12,1,14,72,15,1,11,2,8,4,6,
    7,5,3,4,2,2,1,8,1,12,51,15,4,11,4,10,1,9,2,10,3,9,7,10,8,11,2,10,3,11,1,10,
    1,13,6,15,1,10,1,3,1,5,1,13,28,15,1,13,1,10,255,0,50,0,1,1,26,0,1,4,1,7,4,9,
    2,10,1,5,1,8,1,10,1,9,1,10,1,6,3,0,1,7,2,10,1,3,2,0,1,3,8,11,1,10,2,0,
    1,8,2,11,13,12,8,13,1,14,1,10,1,8,1,14,6,13,1,14,1,11,1,1,1,0,1,2,1,12,1,15,
    4,14,1,7,6,0,1,9,1,15,1,14,1,13,2,0,1,6,7,15,1,12,1,1,4,0,1,4,1,15,1,14,
    1,4,2,0,1,5,48,15,1,8,12,0,1,1,1,13,2,15,1,9,1,3,3,0,1,1,1,13,38,15,1,14,
    14,15,1,14,1,11,1,9,1,7,1,5,1,4,2,3,1,5,1,10,15,15,1,11,1,4,1,3,1,11,6,15,
    1,13,1,8,1,4,3,0,1,3,1,14,12,15,1,8,1,2,5,0,1,3,1,6,1,11,1,14,55,15,1,14,
    1,9,1,5,1,3,1,2,6,0,1,1,1,0,1,1,1,9,5,15,1,10,2,1,5,0,1,3,1,6,1,9,
    1,12,7,15,1,13,1,4,31,0,1,1,1,3,1,12,2,14,1,13,1,6,31,0,1,2,1,4,1,6,1,8,
    1,10,1,11,1,14,81,15,3,14,1,13,1,12,1,11,1,12,49,15,1,11,1,5,2,2,4,3,1,4,2,5,
    2,6,3,5,1,6,2,5,1,4,1,3,1,2,2,1,4,0,4,1,2,0,1,1,2,0,1,10,7,15,1,12,
    1,14,26,15,1,12,1,10,1,7,1,6,1,1,255,0,50,0,1,1,24,0,1,2,1,6,1,9,1,10,1,9,
    1,8,1,5,1,3,1,8,5,10,1,8,1,1,2,0,1,1,1,8,1,11,1,10,2,0,1,1,1,7,8,11,
    1,7,1,0,1,3,1,12,2,11,13,12,1,13,1,12,5,13,1,14,1,11,1,3,1,9,1,14,6,13,1,15,
    1,11,1,1,1,0,1,2,1,12,1,15,4,14,1,6,6,0,1,8,1,15,1,14,1,12,2,0,1,5,7,15,
    1,10,1,1,4,0,1,4,1,15,1,14,1,4,2,0,1,3,1,14,47,15,1,11,13,0,1,7,3,15,1,13,
    1,7,2,0,1,3,1,14,51,15,1,14,1,8,1,4,1,2,7,0,1,7,13,15,1,13,1,7,1,1,1,4,
    1,14,5,15,1,14,1,8,1,3,3,0,1,1,1,2,1,12,12,15,1,7,2,0,1,1,2,0,1,3,1,8,
    1,12,18,15,2,14,41,15,1,13,1,12,1,10,1,8,1,7,1,5,1,3,1,1,4,0,1,5,1,13,4,15,
    1,7,9,0,1,2,1,6,1,10,1,14,5,15,1,13,1,4,30,0,1,3,1,11,2,14,1,10,1,3,37,0,
    1,1,1,4,1,5,1,7,1,10,1,12,1,14,131,15,1,14,1,10,1,9,1,10,1,11,3,12,2,13,4,14,
    1,15,1,14,1,15,3,14,1,13,2,12,1,11,1,10,1,8,1,7,1,6,1,4,1,1,7,0,1,7,1,14,
    32,15,1,13,1,9,1,8,1,7,1,3,1,0,1,3,255,0,75,0,1,4,1,8,1,10,1,9,1,7,1,4,
    1,2,2,0,1,7,5,10,1,3,3,0,1,4,1,10,1,12,1,3,2,0,1,1,9,11,1,3,1,0,1,8,
    1,11,14,12,1,13,1,12,6,13,1,12,1,4,1,1,1,12,7,13,1,15,1,12,1,1,1,0,1,2,1,12,
    1,15,4,14,1,5,6,0,1,8,1,15,1,14,1,10,2,0,1,4,7,15,1,9,5,0,1,4,1,15,1,13,
    2,4,1,8,1,12,48,15,1,14,1,1,12,0,1,2,1,13,4,15,1,10,1,3,1,8,50,15,1,13,1,8,
    1,3,4,0,1,1,4,0,1,1,1,9,12,15,1,10,1,3,1,0,1,6,1,14,5,15,1,13,1,5,6,0,
    1,9,12,15,1,6,4,0,1,3,1,9,1,13,21,15,1,14,16,15,1,14,29,15,1,14,1,13,1,12,1,10,
    1,9,1,7,1,6,1,3,1,5,1,11,3,15,1,14,1,7,10,0,1,1,1,3,1,8,1,14,4,15,1,13,
    1,4,28,0,1,1,1,10,2,14,1,8,1,1,42,0,1,1,1,2,1,3,1,5,1,8,1,11,1,14,155,15,
    1,14,2,12,1,9,1,6,1,3,1,1,1,0,1,3,1,14,30,15,1,14,1,9,1,4,1,2,2,0,1,3,
    1,4,1,5,1,7,1,9,255,0,72,0,1,1,1,6,1,9,1,10,1,8,1,4,1,1,3,0,1,1,1,7,
    1,9,3,10,1,5,4,0,1,6,1,11,1,9,1,1,2,0,1,5,1,12,8,11,1,1,1,2,2,11,17,12,
    5,13,1,6,1,0,1,4,6,13,1,10,1,12,1,15,1,11,2,0,1,2,1,12,1,15,4,14,1,4,6,0,
    1,8,2,14,1,9,2,0,1,3,7,15,1,6,5,0,1,3,1,15,1,14,1,13,1,14,51,15,1,6,13,0,
    1,6,5,15,1,13,1,14,48,15,1,14,1,8,1,2,8,0,1,3,1,8,1,9,1,0,1,10,10,15,1,14,
    1,7,1,1,1,0,1,7,6,15,1,10,1,2,6,0,1,5,12,15,1,7,3,0,1,1,1,9,1,13,27,15,
    2,14,11,15,1,13,1,11,1,9,1,8,1,9,1,12,1,14,29,15,2,14,1,12,1,13,5,15,1,6,12,0,
    1,2,1,7,1,14,3,15,1,14,1,4,26,0,1,1,1,10,1,15,1,14,1,6,1,1,48,0,1,1,1,3,
    1,4,1,7,1,10,1,14,156,15,1,13,1,12,1,9,1,12,4,15,1,14,23,15,1,14,1,10,1,11,1,4,
    1,3,1,5,1,7,1,10,1,11,1,12,1,13,2,14,1,15,255,0,71,0,1,4,1,8,2,9,1,5,1,1,
    5,0,1,5,4,10,1,6,4,0,1,1,1,7,1,11,1,4,3,0,1,9,1,10,7,11,1,10,1,0,1,4,
    4,11,3,12,1,11,8,12,1,13,3,12,3,13,1,9,2,0,1,4,1,14,5,13,1,3,1,10,1,15,1,12,
    1,1,1,0,1,2,1,11,1,15,4,14,1,4,6,0,1,8,2,14,1,7,2,0,1,2,7,15,1,4,3,0,
    1,3,1,8,1,13,55,15,1,11,13,0,1,2,1,13,52,15,1,14,1,8,1,2,7,0,1,4,1,9,1,12,
    2,14,1,4,1,1,1,11,9,15,1,13,1,3,2,0,1,7,6,15,1,7,1,1,6,0,1,1,1,13,11,15,
    1,10,3,0,1,6,1,13,43,15,1,14,1,13,1,12,1,8,1,5,3,2,1,4,1,7,1,9,1,12,1,14,
    31,15,1,14,1,4,13,0,1,2,1,7,3,15,1,14,1,3,25,0,1,9,1,15,1,14,1,5,54,0,1,1,
    2,2,1,7,1,11,1,13,41,15,1,13,1,14,116,15,2,14,21,15,1,14,1,11,1,9,1,10,1,13,1,12,
    1,13,9,15,255,0,70,0,1,5,1,9,1,10,1,7,1,1,6,0,1,4,1,9,3,10,1,8,5,0,1,3,
    1,9,1,11,1,2,3,0,1,10,8,11,1,8,1,0,1,7,2,11,14,12,6,13,1,12,1,1,2,0,1,6,
    1,14,5,13,1,3,1,8,1,15,1,12,1,1,1,0,1,2,1,11,1,15,4,14,1,4,6,0,1,7,1,14,
    1,15,1,6,2,0,1,2,2,15,1,14,4,15,1,2,1,0,1,4,1,11,1,14,53,15,1,14,3,15,1,14,
    1,2,13,0,1,7,51,15,1,10,1,2,5,0,1,1,1,7,1,11,2,14,3,15,1,6,1,0,1,1,1,11,
    8,15,1,10,1,1,2,0,1,5,5,15,1,14,1,4,8,0,1,9,11,15,1,13,1,1,2,0,1,10,37,15,
    2,12,10,15,1,14,1,13,1,9,1,4,3,0,2,1,1,2,1,6,1,9,1,12,28,15,1,12,15,0,1,2,
    1,11,2,15,1,14,1,3,23,0,1,8,1,15,1,14,1,4,60,0,1,1,1,2,1,6,1,11,1,14,33,15,
    1,13,1,10,1,6,1,1,1,7,20,15,1,14,120,15,2,14,13,15,255,0,68,0,1,2,1,8,2,9,1,1,
    7,0,1,3,3,9,1,10,1,9,1,5,5,0,1,4,1,11,1,7,1,1,2,0,1,6,2,10,7,11,1,5,
    1,0,1,8,4,11,15,12,3,13,1,6,3,0,1,7,1,14,5,13,1,1,1,7,1,14,1,12,1,1,1,0,
    1,1,1,10,1,15,4,14,1,3,6,0,1,7,1,14,1,15,1,4,2,0,1,2,1,14,5,15,1,14,1,6,
    1,12,56,15,1,9,1,13,3,15,1,9,13,0,1,3,1,13,48,15,1,12,1,2,3,0,1,1,1,4,1,9,
    1,13,7,15,1,11,2,0,1,2,1,12,7,15,1,6,3,0,1,4,5,15,1,14,1,3,8,0,1,4,1,14,
    11,15,1,3,1,0,1,1,1,14,39,15,1,12,1,6,1,8,2,14,10,15,1,14,1,11,1,4,6,0,1,4,
    1,13,27,15,1,7,16,0,1,5,1,14,1,15,1,14,1,3,21,0,1,8,1,15,1,14,1,2,17,0,1,1,
    1,0,1,2,1,6,1,7,1,9,1,10,1,11,3,12,4,11,2,10,2,11,2,10,4,11,3,12,15,13,4,12,
    2,13,32,15,1,14,1,5,2,0,1,6,3,15,1,14,2,13,1,12,1,11,1,10,3,8,1,6,1,5,1,4,
    1,3,1,2,2,0,1,1,1,4,1,14,135,15,255,0,67,0,1,3,2,9,1,7,1,1,7,0,1,3,1,8,
    1,10,4,9,1,7,5,0,1,5,1,11,1,2,3,0,3,10,6,11,1,12,1,1,1,0,1,8,1,11,1,9,
    3,11,12,12,2,13,1,12,2,13,1,5,2,0,1,1,1,8,1,14,4,13,1,10,1,0,1,5,1,14,1,12,
    1,1,1,0,1,1,1,10,1,15,4,14,1,3,5,0,1,1,1,8,1,14,1,15,1,2,2,0,1,1,1,13,
    64,15,1,10,1,7,1,14,2,15,1,13,1,1,13,0,1,6,46,15,1,14,1,6,1,0,1,1,1,3,1,8,
    1,13,1,14,9,15,1,14,3,0,1,2,1,12,5,15,1,14,1,4,3,0,1,3,1,14,4,15,1,14,1,2,
    9,0,1,10,11,15,1,6,1,0,1,4,1,14,42,15,1,12,1,6,1,5,1,11,1,14,11,15,1,14,1,7,
    2,1,3,0,1,2,1,12,27,15,1,8,1,1,15,0,1,2,1,11,1,15,1,13,1,2,19,0,1,5,1,14,
    1,15,1,5,12,0,2,1,1,3,1,7,1,10,3,13,15,14,65,15,1,9,1,1,1,10,1,15,1,14,1,12,
    1,3,15,0,1,2,1,11,137,15,255,0,65,0,1,1,1,5,2,9,1,5,8,0,1,2,1,8,2,9,1,10,
    1,9,1,4,1,9,1,8,4,0,1,1,1,7,1,9,1,1,2,0,1,3,4,10,6,11,1,1,1,0,1,9,
    5,11,12,12,2,13,1,12,2,13,1,2,2,0,1,2,1,11,4,13,1,14,1,4,1,0,1,4,1,14,1,11,
    1,1,2,0,1,8,1,15,4,14,1,3,6,0,1,5,1,13,1,15,1,1,2,0,1,1,1,12,64,15,1,12,
    1,1,1,7,1,14,2,15,1,7,13,0,1,2,1,12,45,15,1,11,1,3,1,9,1,14,13,15,1,4,3,0,
    1,2,1,12,4,15,1,13,1,3,3,0,1,2,1,13,4,15,1,14,1,2,9,0,1,6,1,14,10,15,1,10,
    1,0,1,5,1,14,45,15,1,14,1,8,1,5,1,9,1,13,1,14,11,15,1,11,1,4,1,1,2,0,1,2,
    1,11,27,15,1,14,1,10,1,4,15,0,1,8,1,15,1,13,1,2,17,0,1,3,1,12,1,14,1,5,10,0,
    1,1,1,2,1,6,1,11,1,13,21,14,58,15,1,7,1,13,5,15,1,14,1,11,1,14,1,12,1,4,1,2,
    14,0,1,2,1,9,139,15,255,0,65,0,1,5,1,9,1,8,1,3,9,0,1,7,1,10,1,9,1,10,1,9,
    1,1,1,0,1,8,1,9,1,2,3,0,1,2,1,10,1,6,3,0,1,6,7,10,2,11,1,9,1,1,1,0,
    1,8,5,11,14,12,3,13,3,0,1,4,1,12,4,13,1,12,1,1,1,0,1,3,1,14,1,11,1,1,2,0,
    1,7,1,15,4,14,1,3,6,0,1,5,1,13,1,14,1,2,2,0,1,1,1,11,19,15,1,14,1,12,43,15,
    1,12,1,1,1,0,1,3,1,10,1,14,1,12,1,2,13,0,1,7,61,15,1,7,2,0,2,1,1,3,1,13,
    3,15,1,14,1,2,3,0,1,1,1,11,4,15,1,14,1,4,9,0,1,1,1,10,2,15,1,12,8,15,1,3,
    1,2,1,14,48,15,1,14,1,8,1,6,1,9,1,12,12,15,1,11,1,5,1,1,1,0,1,1,1,10,28,15,
    1,11,1,4,15,0,1,6,1,14,1,12,1,1,16,0,1,9,1,14,1,5,10,0,1,3,1,9,1,13,1,15,
    23,14,57,15,1,8,1,0,1,6,7,15,1,9,15,0,1,2,1,7,1,14,9,15,2,14,2,13,6,12,3,11,
    2,10,1,9,1,10,1,11,1,14,112,15,255,0,64,0,1,2,2,8,1,4,9,0,1,4,1,10,3,9,1,3,
    2,0,1,8,1,10,1,5,3,0,1,3,1,11,1,3,3,0,1,9,5,10,1,11,1,10,1,11,1,12,1,6,
    1,0,1,1,1,10,3,11,2,12,1,11,11,12,1,13,1,12,1,11,2,12,3,0,1,2,1,12,3,13,1,14,
    1,8,2,0,1,2,1,14,1,11,1,1,2,0,1,6,5,14,1,4,6,0,1,4,1,13,1,14,1,3,2,0,
    1,1,1,9,1,15,1,14,14,15,1,14,1,11,1,8,1,2,1,3,1,14,42,15,1,13,1,2,3,0,1,4,
    1,8,1,4,13,0,1,3,1,12,59,15,1,12,2,4,1,7,2,10,1,11,1,14,2,15,1,14,1,5,4,0,
    1,8,4,15,1,14,1,5,10,0,1,5,1,14,1,15,1,10,1,12,7,15,1,12,1,3,1,11,52,15,1,10,
    1,8,1,10,1,12,12,15,1,10,1,3,2,0,1,9,29,15,1,7,1,1,14,0,1,5,1,13,1,12,1,1,
    14,0,1,6,1,14,1,6,9,0,1,3,1,8,1,13,1,15,24,14,57,15,1,10,1,1,2,0,1,8,6,15,
    1,7,13,0,1,1,1,5,1,12,5,15,1,13,1,12,1,11,1,9,1,8,1,7,1,6,1,4,1,3,3,1,
    2,0,1,1,8,0,1,4,1,14,57,15,2,14,53,15,255,0,64,0,1,7,1,9,1,4,9,0,1,4,1,10,
    3,9,1,3,3,0,1,5,1,10,1,7,3,0,1,5,1,10,1,2,2,0,1,2,4,10,1,11,2,10,2,11,
    1,12,1,3,1,1,1,8,5,11,13,12,1,13,1,8,1,6,1,12,1,11,3,0,1,3,4,13,1,14,1,4,
    3,0,1,14,1,11,1,1,2,0,1,6,5,14,1,3,6,0,1,3,1,12,1,13,1,1,3,0,1,7,14,15,
    1,12,1,8,1,5,2,0,1,4,1,11,43,15,1,14,1,2,20,0,1,9,59,15,1,13,1,14,8,15,1,14,
    1,9,1,7,1,5,1,3,1,6,5,15,1,7,10,0,1,1,1,9,1,15,1,14,1,6,1,13,7,15,1,8,
    1,9,55,15,1,11,1,10,1,9,1,13,11,15,1,13,1,5,2,0,1,8,29,15,1,11,1,3,14,0,1,3,
    1,13,1,11,1,1,12,0,1,2,1,13,1,8,9,0,1,6,1,12,1,15,6,14,3,15,4,14,7,13,5,14,
    1,13,2,14,1,13,2,14,50,15,1,12,1,9,1,1,4,0,1,11,5,15,1,13,1,2,11,0,1,4,1,10,
    2,15,1,14,1,13,1,10,1,7,1,6,1,4,1,2,1,1,19,0,1,3,1,13,113,15,255,0,63,0,1,3,
    1,9,1,5,9,0,1,4,4,9,1,4,4,0,1,2,1,9,1,7,1,1,2,0,1,5,1,9,1,1,2,0,
    1,6,2,10,1,6,1,10,1,11,2,10,2,11,1,12,1,3,1,6,6,11,13,12,1,13,2,3,1,13,1,10,
    3,0,1,3,1,14,4,13,1,2,2,0,1,1,1,13,1,11,1,1,2,0,1,4,1,13,4,14,1,3,6,0,
    1,3,2,12,1,1,3,0,1,7,11,15,1,13,1,14,1,15,1,5,2,0,1,3,1,10,45,15,1,14,1,2,
    18,0,2,1,1,7,73,15,1,12,5,15,1,10,1,1,10,0,1,3,1,13,1,15,1,7,1,9,8,15,1,10,
    1,13,57,15,1,11,1,12,13,15,1,8,2,0,1,10,10,15,1,14,10,15,1,14,7,15,1,13,1,6,14,0,
    1,3,1,13,1,10,11,0,1,1,1,9,1,10,1,1,7,0,1,2,1,9,2,14,1,13,1,14,2,15,1,14,
    1,13,1,12,1,11,1,9,3,6,4,5,2,4,3,5,2,4,1,3,1,4,2,5,1,7,1,9,1,11,1,13,
    1,14,47,15,1,14,1,9,1,6,1,2,6,0,1,2,1,14,5,15,1,9,1,1,8,0,1,3,1,10,2,15,
    1,10,1,7,1,5,1,3,25,0,1,11,114,15,255,0,62,0,1,1,1,8,1,7,1,1,8,0,1,3,4,9,
    1,5,6,0,2,8,1,2,2,0,1,6,1,8,3,0,1,7,1,10,1,9,1,3,1,8,2,10,4,11,1,9,
    6,11,1,12,2,11,10,12,1,13,1,9,1,1,1,4,1,13,1,9,3,0,1,4,1,14,3,13,1,10,1,1,
    2,0,1,1,1,13,1,11,1,1,2,0,1,4,1,13,4,14,1,3,6,0,1,3,1,13,1,11,1,1,2,0,
    1,2,1,13,8,15,1,14,1,9,2,5,1,14,1,13,1,2,1,1,1,8,1,13,47,15,1,2,11,0,1,7,
    1,8,1,7,1,4,1,3,1,1,3,0,1,1,1,13,77,15,1,14,1,4,11,0,1,5,2,14,1,1,1,11,
    59,15,1,14,14,15,1,14,8,15,1,8,1,0,1,2,1,12,9,15,1,14,1,7,1,14,8,15,1,14,1,7,
    8,15,1,8,14,0,1,3,1,12,1,9,10,0,1,3,1,11,1,2,7,0,1,5,1,12,1,15,2,14,1,15,
    1,14,1,11,1,6,1,5,1,4,1,3,1,2,13,0,1,2,1,4,1,6,2,8,1,9,1,11,1,13,1,14,
    47,15,1,12,1,8,1,4,10,0,1,5,6,15,1,5,6,0,1,2,1,9,1,13,1,12,1,7,1,4,1,1,
    27,0,1,9,6,15,2,14,107,15,255,0,62,0,1,5,1,8,1,1,8,0,1,2,1,8,3,9,1,6,1,1,
    6,0,1,6,1,9,1,4,2,0,1,7,1,6,3,0,1,8,1,11,1,10,1,0,1,3,1,11,1,10,7,11,
    1,9,2,11,1,12,1,11,12,12,1,11,1,4,1,0,1,4,1,13,1,7,3,0,1,5,1,14,2,13,1,14,
    1,8,4,0,2,11,1,1,2,0,1,4,1,13,4,14,1,3,6,0,1,1,1,12,1,10,3,0,1,11,1,15,
    1,14,5,15,1,12,1,5,1,4,1,1,1,0,1,3,1,15,1,12,1,7,1,11,49,15,1,2,11,0,1,4,
    2,15,1,14,1,13,1,12,2,11,1,10,1,4,1,11,77,15,1,11,12,0,1,5,1,15,1,7,1,1,1,13,
    59,15,1,13,1,10,13,15,1,14,9,15,1,8,1,0,1,3,1,12,9,15,1,6,1,3,1,12,8,15,1,8,
    1,5,8,15,1,9,14,0,1,2,1,12,1,8,9,0,1,1,1,2,7,0,1,7,1,13,3,14,1,10,1,5,
    1,4,1,2,9,0,1,1,4,0,1,3,1,7,1,9,1,10,1,12,1,14,25,15,2,14,1,13,1,14,22,15,
    1,13,1,6,1,4,1,2,13,0,1,8,5,15,1,13,1,1,4,0,1,10,1,11,1,8,1,5,1,1,29,0,
    1,5,7,15,1,5,1,3,1,14,106,15,255,0,61,0,1,2,1,8,1,2,9,0,1,7,3,9,1,7,1,1,
    7,0,1,3,1,10,1,6,2,0,1,7,1,5,2,0,1,2,2,10,1,9,1,0,1,2,2,10,6,11,1,10,
    1,2,3,11,2,12,1,11,9,12,1,13,1,7,2,0,1,2,1,12,1,6,3,0,1,4,1,14,2,13,1,14,
    1,5,4,0,1,10,1,12,1,1,2,0,1,3,1,12,3,14,1,13,1,1,6,0,1,1,1,12,1,8,2,0,
    1,7,1,15,1,14,5,15,1,8,1,2,4,0,1,4,1,15,1,14,51,15,1,2,12,0,1,3,1,14,6,15,
    2,14,77,15,1,14,1,10,1,2,10,0,1,5,1,15,1,3,1,2,1,14,60,15,1,13,1,6,1,12,22,15,
    1,8,1,0,1,5,9,15,1,12,1,0,1,2,1,9,8,15,1,4,1,5,8,15,1,11,14,0,1,3,1,13,
    1,6,16,0,1,9,2,14,1,15,1,10,1,3,1,2,14,0,1,4,1,9,1,11,1,12,1,14,2,15,5,14,
    16,15,1,14,1,11,1,8,2,5,1,8,1,10,2,14,21,15,1,11,1,4,1,2,16,0,1,4,1,13,5,15,
    1,7,2,0,1,8,1,7,1,4,1,3,32,0,1,14,6,15,1,7,1,0,1,1,1,14,103,15,1,14,2,15,
    255,0,61,0,1,7,1,4,9,0,1,4,3,9,1,8,1,1,8,0,1,1,1,10,1,7,1,0,1,1,1,7,
    1,5,2,0,1,1,1,6,1,10,1,8,1,0,1,1,1,8,7,11,1,3,1,0,1,10,2,11,2,12,1,11,
    9,12,1,10,1,2,2,0,1,3,1,11,1,4,3,0,1,5,1,14,2,13,1,14,1,3,4,0,1,9,1,11,
    1,1,2,0,1,2,1,12,1,15,2,14,1,13,7,0,1,1,1,12,1,7,1,0,1,3,2,14,6,15,1,3,
    5,0,1,3,53,15,1,2,13,0,1,2,1,13,86,15,1,13,1,4,9,0,1,6,1,12,1,1,1,5,1,14,
    16,15,1,13,44,15,1,12,1,6,1,7,22,15,1,6,1,2,1,14,8,15,1,14,1,3,2,0,1,7,7,15,
    1,13,1,1,1,7,8,15,1,11,1,1,13,0,1,3,1,13,1,5,13,0,1,1,1,10,2,15,1,12,1,4,
    1,1,13,0,1,4,1,9,1,11,1,13,1,14,1,15,9,14,10,15,1,13,1,10,1,7,1,3,2,2,1,1,
    1,6,1,8,1,11,1,12,1,13,1,14,20,15,1,14,1,8,1,3,1,1,18,0,1,1,1,5,5,15,1,14,
    1,4,3,2,33,0,1,11,6,15,1,7,2,0,1,9,107,15,255,0,60,0,1,3,1,7,10,0,1,7,3,9,
    1,3,10,0,1,7,1,9,1,0,1,1,1,8,1,5,4,0,2,10,1,1,1,0,1,5,1,12,1,10,4,11,
    1,6,2,0,1,8,4,11,10,12,1,6,3,0,1,3,1,13,1,2,3,0,1,6,1,14,3,13,1,5,4,0,
    1,9,1,11,3,0,1,2,1,11,1,15,2,14,1,13,8,0,1,12,1,6,1,0,1,12,4,14,4,15,1,3,
    4,0,1,7,1,14,53,15,1,2,14,0,1,2,1,13,86,15,1,14,1,4,8,0,1,5,1,12,1,1,1,7,
    16,15,1,13,1,9,45,15,1,14,1,6,1,3,1,13,20,15,1,13,1,5,1,11,9,15,1,9,3,0,1,6,
    1,14,6,15,1,10,1,0,1,10,8,15,1,12,1,3,13,0,1,5,1,13,1,4,11,0,1,2,1,10,2,15,
    1,7,1,1,12,0,1,1,1,8,1,12,1,13,14,14,2,15,1,14,1,13,1,11,1,8,1,5,1,2,4,1,
    1,3,1,7,1,10,1,12,1,13,1,14,23,15,1,13,1,5,1,1,23,0,1,8,5,15,1,10,1,1,34,0,
    1,5,6,15,1,11,1,1,2,0,1,12,107,15,255,0,60,0,1,7,1,1,9,0,1,3,3,9,1,4,11,0,
    1,3,1,10,1,3,1,0,1,8,1,5,4,0,1,6,1,11,1,8,1,0,1,2,1,10,5,11,1,7,2,0,
    1,5,4,11,1,12,1,10,1,8,1,11,4,12,1,13,1,10,1,1,3,0,1,3,1,13,1,1,3,0,1,6,
    1,14,2,13,1,11,1,2,4,0,1,7,1,12,1,1,2,0,1,1,1,11,1,15,2,14,1,13,8,0,1,12,
    1,8,1,10,1,15,1,14,1,10,1,3,1,12,4,15,1,3,3,0,1,10,55,15,1,4,15,0,1,2,1,14,
    66,15,1,13,1,12,1,8,1,12,1,10,1,8,1,9,1,8,1,13,11,15,1,9,8,0,1,4,1,14,1,3,
    1,7,15,15,1,14,1,8,1,12,14,15,2,14,31,15,1,7,1,1,1,11,20,15,1,12,1,10,9,15,1,11,
    4,0,1,5,1,14,6,15,1,8,1,1,1,12,8,15,1,12,1,3,13,0,1,6,1,12,1,3,9,0,1,2,
    1,10,1,15,1,13,1,4,12,0,1,2,1,9,1,13,13,14,1,12,1,10,1,9,1,6,2,3,1,1,1,0,
    1,1,1,0,1,1,1,5,1,8,1,10,1,12,1,14,15,15,1,14,1,13,1,12,1,14,8,15,1,11,1,4,
    26,0,1,2,1,13,5,15,1,4,34,0,1,13,6,15,1,5,2,0,1,4,1,14,28,15,2,14,77,15,255,0,
    59,0,1,4,1,5,10,0,1,6,2,9,1,7,12,0,1,1,1,10,1,6,1,0,1,7,1,4,5,0,2,10,
    1,6,1,0,1,6,1,12,4,11,1,10,2,0,1,9,1,11,1,12,1,11,1,12,1,13,1,5,1,3,1,11,
    5,12,1,5,4,0,1,3,1,12,1,1,3,0,1,6,1,14,1,13,1,14,1,8,1,1,4,0,1,4,1,12,
    1,1,3,0,1,10,1,15,2,14,1,12,8,0,1,10,2,15,1,13,1,6,1,0,1,1,1,10,1,15,1,14,
    2,15,1,4,1,0,1,1,1,11,10,15,1,14,1,11,1,12,43,15,1,4,16,0,1,5,62,15,1,14,1,11,
    1,6,1,2,3,0,1,5,1,2,3,0,1,11,11,15,1,12,1,2,7,0,1,2,1,14,2,7,15,15,1,12,
    1,1,15,15,1,14,33,15,1,8,1,0,1,6,1,14,29,15,1,14,1,3,4,0,1,4,1,13,6,15,1,5,
    1,4,5,15,1,7,1,12,2,15,1,12,1,2,13,0,1,7,1,11,1,1,7,0,1,2,1,10,1,15,1,10,
    1,1,11,0,1,1,1,8,10,14,1,13,1,10,1,9,1,7,1,4,1,1,2,0,2,2,1,1,1,3,1,6,
    1,8,1,11,1,14,18,15,1,13,1,11,1,8,1,5,1,8,1,14,6,15,1,13,1,9,1,2,29,0,1,5,
    5,15,1,12,33,0,1,7,6,15,1,10,1,1,2,0,1,10,30,15,1,13,1,12,1,14,75,15,255,0,58,0,
    1,1,1,6,1,1,10,0,1,6,2,9,14,0,2,7,1,0,1,7,1,4,5,0,1,3,2,10,1,3,1,2,
    6,11,2,1,2,11,1,12,1,11,1,12,1,11,1,2,1,0,1,11,4,12,1,8,5,0,1,3,1,12,1,1,
    3,0,1,6,1,14,1,12,1,14,1,7,5,0,1,2,1,12,4,0,1,9,1,15,2,14,1,12,8,0,1,10,
    1,15,1,13,1,2,3,0,1,8,3,15,1,14,1,6,1,4,1,13,10,15,1,12,1,6,1,7,44,15,1,5,
    17,0,1,8,58,15,1,14,1,12,1,8,1,2,10,0,1,2,1,12,5,15,2,14,5,15,1,3,8,0,2,10,
    1,9,15,15,1,6,1,4,50,15,1,8,1,0,1,3,1,11,29,15,1,7,5,0,1,4,1,12,1,14,4,15,
    1,12,1,2,1,9,4,15,1,6,1,0,1,12,2,15,1,12,1,2,13,0,1,7,1,9,6,0,1,1,1,10,
    1,14,1,8,12,0,1,4,1,12,4,14,1,15,2,14,1,12,1,10,1,8,1,5,5,0,1,1,1,2,1,3,
    1,7,1,10,1,14,18,15,1,14,1,13,1,11,1,9,1,4,1,0,1,1,1,7,1,14,6,15,1,12,1,8,
    33,0,1,9,5,15,1,6,20,0,2,1,9,0,1,1,1,13,6,15,1,6,2,0,1,1,1,13,11,15,1,12,
    1,14,18,15,1,14,1,10,1,9,1,12,73,15,255,0,58,0,2,4,10,0,1,4,2,9,1,4,14,0,1,4,
    1,9,1,0,2,5,6,0,1,8,1,11,1,9,1,6,1,10,5,11,2,5,4,11,1,12,1,7,1,0,1,3,
    1,11,3,12,1,11,1,3,5,0,1,3,1,11,1,1,3,0,1,6,1,14,1,12,1,14,1,6,5,0,1,2,
    1,11,1,1,3,0,1,8,1,15,2,14,1,11,7,0,1,3,1,12,1,14,1,2,4,0,1,7,3,15,1,14,
    1,7,1,13,9,15,1,14,1,8,1,2,1,8,18,15,1,12,1,11,25,15,1,6,17,0,1,2,1,13,55,15,
    1,14,1,11,1,6,13,0,1,4,1,13,1,15,1,14,2,15,1,13,1,3,1,6,1,14,4,15,1,3,8,0,
    1,7,1,14,1,11,1,14,13,15,1,13,1,0,1,9,51,15,1,9,2,0,1,8,1,14,20,15,1,12,1,14,
    5,15,1,10,6,0,1,1,1,8,4,15,1,12,1,2,1,10,4,15,1,6,1,1,1,12,3,15,1,8,14,0,
    1,9,1,7,5,0,1,9,1,14,1,6,12,0,1,6,1,13,2,14,2,15,1,14,1,12,1,9,1,6,1,1,
    4,0,1,1,1,2,1,3,1,7,1,11,1,13,1,14,17,15,1,14,1,13,1,11,1,9,1,6,1,1,2,0,
    1,3,1,8,6,15,1,14,1,11,1,6,35,0,1,3,1,13,4,15,1,14,1,1,17,0,1,2,1,5,1,10,
    1,12,1,9,1,5,1,2,6,0,1,8,6,15,1,11,1,1,2,0,1,7,12,15,1,9,1,5,1,14,19,15,
    1,10,1,5,1,7,1,12,71,15,255,0,57,0,1,1,1,3,1,1,10,0,1,6,1,10,1,7,15,0,1,1,
    1,9,1,3,1,2,1,3,6,0,1,3,3,11,1,10,1,12,1,7,1,9,1,12,1,11,2,9,5,11,1,4,
    1,0,1,8,1,13,3,12,1,6,6,0,1,3,1,11,1,1,3,0,1,4,1,14,1,12,1,14,1,5,5,0,
    1,1,1,9,1,1,3,0,1,8,1,15,2,14,1,12,1,1,6,0,1,8,1,15,1,5,5,0,1,5,3,15,
    1,14,10,15,1,10,1,4,1,0,1,9,18,15,1,14,1,6,1,12,25,15,1,8,18,0,1,7,54,15,1,10,
    1,5,15,0,1,5,1,14,4,15,1,12,2,0,1,5,1,14,3,15,1,3,8,0,1,4,2,14,14,15,1,7,
    1,1,1,12,52,15,1,8,2,0,1,4,1,10,19,15,1,4,1,10,5,15,1,13,1,2,5,0,1,3,1,6,
    4,15,1,12,1,2,1,10,4,15,1,6,1,1,1,12,2,15,1,13,1,8,1,5,1,1,13,0,1,9,1,4,
    3,0,1,7,1,14,1,5,11,0,1,2,1,9,3,14,1,15,1,12,1,9,1,6,1,2,5,0,1,3,1,4,
    1,9,1,12,2,15,4,14,12,15,1,13,1,11,1,10,1,8,1,4,1,1,1,0,1,1,2,0,1,4,1,8,
    6,15,1,13,1,9,1,5,38,0,1,6,1,14,4,15,1,8,16,0,1,4,1,12,5,15,1,13,1,7,1,3,
    2,0,2,1,1,12,6,15,1,8,1,0,1,1,1,0,1,11,12,15,1,10,1,0,1,5,1,14,20,15,1,5,
    1,1,1,7,36,15,1,12,1,10,1,12,1,14,30,15,255,0,57,0,1,4,1,2,10,0,1,2,1,8,1,9,
    1,3,15,0,1,1,1,7,1,6,9,0,1,8,4,11,1,1,1,6,1,12,6,11,1,12,1,7,1,1,1,2,
    1,10,1,13,2,12,1,10,1,1,6,0,1,3,1,10,1,1,3,0,1,4,1,14,1,12,1,14,1,5,5,0,
    1,1,1,7,1,1,3,0,1,8,1,15,2,14,1,10,1,2,5,0,1,2,1,12,1,10,6,0,1,4,12,15,
    1,12,1,6,1,0,1,1,1,10,18,15,1,14,1,4,1,8,26,15,1,9,18,0,1,5,1,14,51,15,1,14,
    1,7,17,0,1,6,5,15,1,7,3,0,1,8,3,15,1,3,8,0,1,1,1,11,15,15,1,2,1,0,17,15,
    1,14,1,13,1,14,34,15,1,8,3,0,1,8,1,14,17,15,1,4,1,2,1,14,4,15,1,14,1,5,5,0,
    1,2,1,5,4,15,1,12,1,2,1,10,4,15,1,6,1,1,1,12,2,15,1,12,1,6,1,7,1,3,1,1,
    13,0,1,7,1,3,1,0,1,5,1,14,1,5,11,0,1,4,1,11,2,15,1,14,1,9,1,7,1,3,5,0,
    1,3,1,5,1,8,1,13,2,15,7,14,7,15,1,12,1,11,1,9,1,8,1,6,1,3,7,0,1,5,1,8,
    2,15,2,14,2,15,1,12,1,8,1,4,41,0,1,10,4,15,1,14,1,2,14,0,1,7,9,15,1,13,1,7,
    1,2,1,0,1,7,6,15,1,13,1,3,2,0,1,4,1,13,12,15,1,9,2,0,1,6,21,15,1,8,1,7,
    36,15,1,9,1,0,1,2,1,5,1,8,1,9,1,11,1,14,16,15,2,14,8,15,255,0,56,0,2,1,11,0,
    1,4,1,10,1,6,17,0,1,3,1,7,9,0,1,3,1,12,1,11,1,12,1,6,1,0,1,2,1,10,6,11,
    1,12,1,5,1,0,1,6,4,12,1,5,7,0,1,3,1,8,1,1,3,0,1,6,1,14,1,13,1,14,1,5,
    6,0,1,4,1,2,3,0,1,8,1,15,2,14,1,8,6,0,1,7,1,15,1,3,6,0,1,4,11,15,1,12,
    1,2,1,0,1,2,1,10,19,15,1,6,1,2,1,13,26,15,1,10,18,0,1,3,1,12,50,15,1,14,1,5,
    2,0,1,1,15,0,1,7,5,15,1,3,3,0,1,1,1,11,2,15,1,3,9,0,1,9,14,15,1,13,1,0,
    1,3,17,15,1,9,1,10,36,15,1,8,3,0,1,5,1,11,16,15,1,4,1,0,1,8,5,15,1,8,5,0,
    1,3,1,4,4,15,1,12,1,2,1,10,4,15,1,6,1,1,1,12,2,15,1,13,1,11,2,10,1,1,13,0,
    1,1,2,3,1,13,1,4,11,0,1,6,1,13,1,15,1,14,1,9,1,5,1,1,5,0,1,4,1,7,1,11,
    2,15,9,14,2,15,1,14,1,11,1,9,1,8,1,7,1,6,1,4,6,0,2,1,2,0,1,4,1,9,3,15,
    1,14,2,15,1,11,1,7,1,2,26,0,1,1,1,7,3,8,1,6,1,4,1,0,1,1,8,0,1,3,1,14,
    4,15,1,9,12,0,1,1,1,7,12,15,1,12,1,6,1,12,6,15,1,11,3,0,1,9,8,15,1,14,4,15,
    1,8,3,0,1,7,58,15,1,12,5,0,1,1,1,4,1,7,1,8,1,12,13,15,1,14,1,13,1,11,1,7,
    1,10,1,14,4,15,255,0,69,0,1,6,1,9,1,2,17,0,1,2,1,8,1,2,8,0,1,1,1,7,2,12,
    1,4,2,0,1,7,5,11,1,12,1,10,1,2,1,1,1,9,1,13,3,12,1,2,7,0,1,3,1,8,1,1,
    3,0,1,3,2,13,1,14,1,5,6,0,1,1,1,2,3,0,1,7,3,14,1,6,5,0,1,1,1,12,1,10,
    1,1,6,0,1,3,1,14,1,15,1,14,6,15,2,14,1,7,1,0,1,2,1,10,19,15,1,8,1,0,1,7,
    27,15,1,12,1,1,17,0,1,1,1,10,50,15,1,5,19,0,1,8,4,15,1,14,5,0,1,4,1,14,1,15,
    1,3,9,0,1,4,1,14,13,15,1,8,1,0,1,8,17,15,1,5,1,10,7,15,1,14,1,13,1,14,27,15,
    1,8,1,0,1,1,1,0,1,2,1,8,14,15,1,14,1,3,1,0,1,1,1,14,4,15,1,10,1,1,1,2,
    1,1,1,2,1,0,1,2,1,3,4,15,1,12,1,2,1,10,4,15,1,6,1,1,1,13,6,15,1,10,15,0,
    1,11,1,6,11,0,1,8,1,14,1,15,1,12,1,6,3,0,2,1,1,0,1,4,1,9,1,13,1,15,6,14,
    3,15,1,14,1,15,1,13,1,7,1,5,1,4,1,1,13,0,1,4,1,8,1,14,2,15,1,14,2,15,1,11,
    1,6,1,1,27,0,1,3,1,11,1,13,4,15,1,13,2,10,1,2,8,0,1,6,4,15,1,13,1,3,11,0,
    1,3,1,14,8,15,1,14,2,11,1,12,8,15,1,14,1,6,2,0,1,1,1,11,7,15,1,12,1,8,4,15,
    1,8,4,0,1,9,57,15,1,12,9,0,1,2,1,5,1,12,13,15,1,12,1,8,1,6,1,4,1,5,1,7,
    1,11,1,14,255,0,68,0,1,2,1,8,1,4,18,0,1,1,1,6,1,5,9,0,1,1,1,10,1,12,1,7,
    1,1,1,0,1,1,1,10,4,11,1,12,1,7,1,0,1,5,5,12,1,3,7,0,1,3,1,8,1,1,3,0,
    1,2,2,13,1,14,1,5,7,0,1,2,3,0,1,7,3,14,1,2,5,0,1,5,1,14,1,4,7,0,1,7,
    1,15,2,14,5,15,1,9,1,5,1,14,1,4,1,1,1,10,19,15,1,11,1,1,1,2,1,11,27,15,1,14,
    1,1,18,0,1,8,50,15,1,2,1,0,1,1,1,3,1,7,1,5,14,0,1,8,4,15,1,13,5,0,1,1,
    1,9,1,15,1,3,2,0,1,1,7,0,1,11,13,15,1,2,1,0,1,10,16,15,1,11,1,3,1,12,7,15,
    1,12,1,4,1,12,28,15,1,9,4,0,1,6,1,14,12,15,1,14,1,3,2,0,1,12,4,15,1,12,1,5,
    3,6,1,5,1,4,1,3,4,15,1,12,1,2,1,10,4,15,1,6,1,1,1,9,5,6,1,5,1,14,1,9,
    11,0,1,2,2,7,1,9,10,0,1,3,1,6,2,15,1,9,1,3,2,0,1,1,4,0,1,10,1,15,6,14,
    2,12,1,9,2,7,1,11,1,8,1,3,15,0,1,4,1,10,1,14,2,15,1,14,2,15,1,10,1,5,1,1,
    29,0,1,2,1,4,1,3,1,4,1,6,1,11,4,15,1,12,1,7,8,0,1,12,4,15,1,9,10,0,1,2,
    1,11,7,15,1,11,1,6,1,3,3,2,1,3,1,11,6,15,1,13,1,2,2,0,1,5,1,14,7,15,1,9,
    1,4,4,15,1,7,4,0,1,1,1,12,39,15,1,14,16,15,1,13,1,1,10,0,1,3,1,13,14,15,1,14,
    1,9,1,5,2,0,1,4,255,0,68,0,1,3,1,8,1,1,19,0,1,4,1,6,9,0,1,2,1,10,1,11,
    1,12,1,3,2,0,1,7,3,11,1,12,1,10,1,3,1,0,1,8,1,13,1,12,1,3,1,11,1,12,1,3,
    7,0,1,1,1,8,1,1,3,0,1,3,2,13,1,14,1,5,10,0,1,1,1,8,3,14,1,1,5,0,1,9,
    1,11,1,1,6,0,1,5,1,14,1,15,3,14,3,15,1,7,2,2,1,14,1,2,1,9,19,15,1,13,1,2,
    1,0,1,5,25,15,1,14,2,15,1,14,1,1,18,0,1,8,50,15,1,12,1,10,1,12,1,13,1,15,1,12,
    1,2,13,0,1,8,4,15,1,11,6,0,1,2,1,13,1,3,2,0,1,1,7,0,1,9,12,15,1,11,2,0,
    1,14,16,15,2,5,8,15,1,9,1,0,1,10,29,15,1,7,4,0,1,5,1,14,11,15,1,12,1,2,2,0,
    1,8,4,15,1,13,6,10,1,9,1,14,3,15,1,12,1,2,1,10,4,15,1,6,1,0,1,1,6,0,1,3,
    1,15,1,7,9,0,1,2,1,8,1,11,1,10,1,1,6,0,1,2,1,6,1,10,1,7,1,6,1,11,1,12,
    1,7,1,1,4,0,1,5,2,11,1,7,1,12,1,13,2,14,1,15,1,14,1,15,1,6,2,2,1,1,1,0,
    1,2,1,4,15,0,1,3,1,10,1,14,5,15,1,10,1,5,1,2,36,0,1,2,1,5,1,12,4,15,1,11,
    1,3,6,0,1,3,4,15,1,13,1,5,1,1,8,0,1,3,7,15,1,7,1,1,5,0,1,3,1,13,6,15,
    1,11,1,0,1,1,1,0,1,6,7,15,1,14,1,2,1,5,4,15,1,7,5,0,1,4,1,14,26,15,1,14,
    1,9,10,15,1,14,1,6,1,11,15,15,1,9,11,0,1,4,1,14,4,15,1,12,1,14,10,15,1,12,1,7,
    255,0,68,0,1,1,1,6,1,4,20,0,1,3,1,5,9,0,1,2,1,11,2,9,1,10,1,1,1,0,1,1,
    1,10,2,11,1,12,1,8,1,0,1,4,1,11,1,12,1,10,1,0,1,10,1,12,1,4,7,0,1,1,1,8,
    1,1,3,0,1,2,1,12,1,13,1,14,1,5,11,0,1,6,2,14,1,13,1,1,4,0,1,1,1,11,1,6,
    6,0,1,1,1,13,2,14,1,15,2,14,2,15,1,5,2,0,1,5,1,11,1,6,19,15,1,14,1,4,2,0,
    1,8,25,15,2,14,2,15,1,1,18,0,1,6,55,15,1,13,1,2,13,0,1,10,4,15,1,8,7,0,1,10,
    1,7,10,0,1,4,1,14,11,15,1,7,2,0,16,15,1,10,1,0,1,8,8,15,1,8,1,0,1,7,30,15,
    1,4,4,0,1,8,11,15,1,13,1,3,2,0,1,5,4,15,1,14,8,13,1,14,2,15,1,12,1,2,1,10,
    4,15,1,4,9,0,1,6,1,15,1,4,9,0,1,2,2,1,6,0,1,4,2,8,2,14,1,8,2,1,5,0,
    1,8,1,14,2,15,1,14,1,13,1,11,1,12,1,10,1,6,2,5,1,1,19,0,1,1,1,9,1,14,5,15,
    1,11,1,4,1,1,40,0,1,1,1,7,4,15,1,14,1,5,6,0,1,11,4,15,1,9,8,0,1,1,1,9,
    6,15,1,6,7,0,1,8,7,15,1,7,1,1,2,0,1,7,7,15,1,12,1,0,1,5,4,15,1,7,6,0,
    1,6,25,15,1,11,1,3,1,1,1,5,1,14,9,15,1,8,1,1,1,4,1,10,14,15,1,9,1,1,10,0,
    1,6,4,15,1,12,1,2,1,5,1,11,10,15,1,12,255,0,67,0,1,3,1,7,1,2,20,0,1,1,1,2,
    9,0,1,2,1,11,1,6,1,1,1,10,1,5,2,0,1,7,2,11,1,12,1,8,1,0,1,7,1,13,1,12,
    1,3,1,0,1,8,1,12,1,5,8,0,1,7,1,3,3,0,1,2,1,11,1,13,1,14,1,5,11,0,1,6,
    2,14,1,10,5,0,1,4,1,8,6,0,1,1,1,12,4,14,2,15,1,13,1,3,3,0,1,7,2,14,5,15,
    1,14,1,13,12,15,1,6,2,0,1,3,1,14,26,15,1,14,2,15,1,1,18,0,1,6,55,15,1,11,12,0,
    1,1,1,2,1,11,4,15,1,3,7,0,1,3,1,7,1,1,10,0,1,12,11,15,1,3,1,0,1,3,15,15,
    1,13,1,3,1,0,1,9,7,15,1,13,1,2,1,1,1,7,1,14,18,15,1,14,10,15,1,11,4,0,1,1,
    1,12,10,15,1,14,1,3,3,0,16,15,1,12,1,2,1,10,3,15,1,10,11,0,1,8,1,14,17,0,1,2,
    1,8,1,9,1,7,1,13,1,15,1,13,1,3,5,0,1,5,1,13,5,14,1,10,1,8,1,4,22,0,1,7,
    1,14,5,15,1,12,1,4,1,1,44,0,1,5,1,13,4,15,1,6,5,0,1,1,4,15,1,13,1,4,7,0,
    1,2,6,15,1,6,7,0,1,1,1,11,6,15,1,14,1,1,3,0,1,9,6,15,1,14,1,5,1,0,1,5,
    4,15,1,6,7,0,1,10,22,15,1,14,1,6,1,1,3,0,1,1,1,12,9,15,1,4,1,0,2,2,1,10,
    1,14,12,15,1,11,1,1,10,0,1,9,4,15,1,6,1,0,1,1,1,2,1,9,1,13,8,15,255,0,67,0,
    1,4,1,5,1,0,1,1,30,0,1,2,1,11,1,5,1,0,1,2,1,7,1,2,2,0,1,10,1,11,1,12,
    1,7,1,1,1,10,1,13,1,9,1,1,1,0,1,5,1,12,1,6,8,0,1,3,1,1,3,0,1,1,1,10,
    1,13,1,14,1,5,11,0,1,4,1,13,1,15,1,7,13,0,1,10,3,14,1,15,1,14,1,15,1,12,1,2,
    4,0,1,8,7,15,1,6,1,13,11,15,1,10,3,0,1,4,30,15,1,7,18,0,1,7,55,15,1,9,5,0,
    1,2,1,3,1,6,1,8,1,10,1,11,1,12,1,13,2,14,4,15,1,5,1,2,7,0,1,3,1,1,10,0,
    1,9,11,15,1,2,1,0,1,7,15,15,1,8,1,0,1,2,1,11,7,15,1,11,2,0,1,2,1,12,18,15,
    1,14,1,13,10,15,1,9,4,0,1,8,11,15,1,4,3,0,16,15,1,12,1,2,1,10,2,15,1,10,1,1,
    12,0,1,10,1,12,16,0,1,5,1,10,1,8,1,13,3,14,1,8,2,4,1,7,1,12,1,11,3,13,1,14,
    2,11,1,10,1,4,22,0,1,6,1,13,5,15,1,12,1,4,48,0,1,1,1,12,4,15,1,8,5,0,1,10,
    4,15,1,10,7,0,1,5,5,15,1,10,1,1,7,0,1,5,7,15,1,12,3,0,1,2,1,11,6,15,1,12,
    2,0,1,5,4,15,1,7,7,0,1,2,1,12,21,15,1,14,1,4,5,0,1,1,1,12,8,15,1,12,4,0,
    1,2,1,9,1,14,11,15,1,12,1,2,9,0,1,3,1,12,4,15,1,1,3,0,1,1,1,8,1,13,6,15,
    230,0,2,1,87,0,2,1,1,3,1,10,1,9,2,7,1,4,29,0,1,2,1,11,1,5,5,0,1,2,1,10,
    1,11,1,12,1,7,1,3,1,11,1,13,1,4,2,0,1,2,1,12,1,7,13,0,1,1,1,8,1,13,1,14,
    1,5,11,0,1,4,1,12,1,15,1,4,12,0,1,7,5,14,2,15,1,4,4,0,1,1,1,13,6,15,1,5,
    1,9,11,15,1,13,3,0,1,1,1,10,31,15,1,14,1,6,1,1,15,0,1,10,54,15,1,13,1,3,1,1,
    1,2,1,5,1,10,1,13,1,14,14,15,1,14,1,6,1,1,17,0,1,5,1,14,9,15,1,13,1,2,1,0,
    1,10,14,15,1,13,1,1,1,0,1,4,1,13,7,15,1,8,3,0,1,9,19,15,1,12,1,11,9,15,1,13,
    1,2,3,0,1,2,1,13,10,15,1,4,2,0,1,4,16,15,1,12,1,2,1,10,1,15,1,9,1,1,14,0,
    1,12,1,8,15,0,1,8,1,15,1,14,1,13,1,7,2,6,1,11,4,14,1,15,1,11,2,9,1,3,24,0,
    1,3,1,12,5,15,1,12,1,5,51,0,1,1,1,11,4,15,1,8,4,0,1,2,5,15,1,5,6,0,1,10,
    5,15,1,4,6,0,1,2,1,7,1,13,7,15,1,9,1,1,2,0,1,4,1,13,6,15,1,6,2,0,1,5,
    4,15,1,7,8,0,1,5,1,14,21,15,1,11,1,2,5,0,1,1,1,12,8,15,1,4,5,0,1,1,1,9,
    1,14,10,15,1,12,1,2,9,0,1,5,1,14,3,15,1,11,6,0,1,4,1,12,1,14,3,15,229,0,1,1,
    1,5,1,6,1,5,2,3,1,1,68,0,2,2,1,4,1,7,2,8,1,6,1,4,1,1,3,0,1,1,1,2,
    1,5,1,9,2,13,1,11,1,7,1,1,31,0,1,2,1,11,1,5,5,0,1,6,1,10,3,11,1,10,1,11,
    1,9,1,2,3,0,1,11,1,8,14,0,1,6,2,14,1,5,11,0,1,3,1,12,1,15,1,2,11,0,1,2,
    5,14,1,15,1,14,1,15,1,5,4,0,1,9,5,15,1,14,1,6,1,2,1,14,10,15,1,14,1,1,3,0,
    1,3,34,15,1,14,1,5,1,1,12,0,1,1,1,11,54,15,1,12,1,3,1,13,21,15,1,13,1,4,16,0,
    1,1,1,14,9,15,1,10,1,1,1,0,1,12,14,15,1,8,2,0,1,5,7,15,1,14,1,3,1,0,1,1,
    1,0,1,7,19,15,1,14,1,9,1,12,9,15,1,10,4,0,1,10,10,15,1,4,2,0,1,4,16,15,1,14,
    1,6,1,9,1,11,1,1,15,0,1,1,1,13,1,4,14,0,1,6,1,12,1,11,1,6,3,0,1,8,1,15,
    3,14,1,15,1,5,25,0,1,2,1,9,5,15,1,12,1,5,36,0,1,1,9,2,8,0,1,1,1,11,4,15,
    1,8,4,0,1,11,4,15,1,11,1,1,4,0,1,1,1,13,4,15,1,9,5,0,1,2,1,8,11,15,1,12,
    1,4,1,0,1,5,6,15,1,14,3,0,1,5,4,15,1,7,9,0,1,8,22,15,1,9,6,0,1,1,1,11,
    7,15,1,12,7,0,1,1,1,9,1,13,9,15,1,13,1,3,9,0,1,7,4,15,1,4,7,0,1,5,1,11,
    1,14,1,15,232,0,1,6,1,11,1,13,1,11,1,7,1,4,1,2,63,0,1,1,1,6,1,12,3,13,1,12,
    1,13,1,12,1,11,1,10,1,4,1,2,1,3,1,9,1,13,1,15,1,13,1,9,1,4,34,0,1,2,1,9,
    1,4,5,0,1,10,1,11,1,10,3,11,1,12,1,5,4,0,1,9,1,10,14,0,1,4,2,13,1,9,1,1,
    10,0,1,2,1,12,1,11,1,1,10,0,1,1,1,13,3,14,2,15,1,10,1,11,1,15,1,4,3,0,1,4,
    6,15,1,7,1,0,1,10,11,15,1,5,4,0,1,6,36,15,1,12,1,4,8,0,1,1,1,2,2,0,1,5,
    1,14,51,15,1,14,27,15,1,6,16,0,1,13,9,15,1,7,2,0,1,13,13,15,1,13,1,1,2,0,1,7,
    7,15,1,12,4,0,1,5,1,14,19,15,1,11,1,6,1,13,8,15,1,13,1,3,3,0,1,5,1,14,9,15,
    1,4,2,0,1,5,17,15,1,13,1,8,1,1,17,0,1,3,1,12,1,2,20,0,1,8,2,14,1,12,1,10,
    1,11,1,4,23,0,1,1,1,6,1,14,4,15,1,12,1,6,35,0,2,3,1,5,1,10,1,13,7,15,1,14,
    1,9,1,5,1,3,6,0,1,1,1,11,4,15,1,7,3,0,1,3,5,15,1,6,4,0,1,2,5,15,1,5,
    4,0,1,3,1,14,14,15,1,5,1,7,6,15,1,8,3,0,1,5,4,15,1,6,9,0,1,2,1,12,13,15,
    1,14,1,7,1,9,6,15,1,5,6,0,1,1,1,11,7,15,1,2,8,0,1,2,1,9,1,13,8,15,1,12,
    1,3,8,0,1,2,1,12,3,15,1,13,9,0,1,4,1,11,234,0,1,2,1,8,1,11,2,14,1,5,61,0,
    1,1,1,9,1,13,4,12,1,13,1,10,1,5,1,0,1,5,1,10,1,11,1,13,1,14,1,12,1,8,1,4,
    2,0,2,2,1,3,1,5,1,4,1,2,28,0,1,2,1,8,1,4,4,0,1,4,2,11,1,4,1,7,1,12,
    1,11,1,9,1,2,4,0,1,6,1,10,14,0,1,3,1,10,2,13,1,3,10,0,1,2,1,13,1,5,11,0,
    1,8,4,14,1,15,1,10,1,1,1,10,1,14,1,3,3,0,1,12,5,15,1,9,1,1,1,2,1,13,10,15,
    1,9,1,1,3,0,1,1,1,10,12,15,1,14,25,15,1,9,1,3,6,0,1,3,1,11,1,4,1,1,1,0,
    1,6,80,15,1,7,15,0,1,10,9,15,1,3,2,0,1,13,13,15,1,10,3,0,1,9,7,15,1,10,4,0,
    1,1,1,12,20,15,1,8,1,5,1,14,8,15,1,7,4,0,1,12,8,15,1,14,1,3,2,0,1,7,18,15,
    1,6,19,0,1,7,1,10,16,0,1,2,1,7,2,8,1,7,2,6,1,3,25,0,1,4,1,11,4,15,1,12,
    1,7,35,0,1,3,1,6,1,12,14,15,1,14,1,8,1,4,1,1,4,0,1,1,1,11,4,15,1,6,2,0,
    1,1,1,11,4,15,1,12,1,2,3,0,1,5,4,15,1,13,1,3,3,0,1,6,17,15,1,13,6,15,1,2,
    3,0,1,5,4,15,1,5,10,0,1,5,1,14,11,15,1,12,1,4,2,0,1,10,5,15,1,12,1,1,6,0,
    1,2,1,12,6,15,1,10,10,0,1,3,1,14,8,15,1,12,1,2,8,0,1,5,1,14,3,15,1,7,247,0,
    1,4,1,10,1,14,1,5,59,0,1,1,1,9,1,13,1,12,1,13,1,12,1,13,1,12,1,9,1,2,1,0,
    2,1,1,8,1,14,2,13,1,12,1,3,1,4,1,8,1,9,1,11,1,12,3,13,1,11,1,5,1,1,26,0,
    1,1,1,7,1,3,4,0,1,8,1,11,1,10,1,0,1,1,2,11,1,8,1,1,4,0,1,3,1,10,15,0,
    1,7,2,14,1,6,11,0,1,12,1,3,10,0,1,3,1,13,1,15,2,14,1,15,1,11,1,1,1,0,1,11,
    1,13,1,2,2,0,1,5,1,14,4,15,1,11,1,2,1,0,1,9,10,15,1,13,1,1,4,0,1,1,1,14,
    10,15,1,12,1,8,1,7,1,14,14,15,2,14,9,15,1,13,1,6,6,0,1,9,1,15,1,9,1,3,1,0,
    1,8,80,15,1,6,14,0,1,5,9,15,1,3,1,0,1,1,1,14,12,15,1,14,1,2,2,0,1,2,1,12,
    7,15,1,6,5,0,1,10,21,15,1,5,1,7,8,15,1,11,1,1,3,0,1,9,8,15,1,14,1,3,2,0,
    1,9,17,15,1,9,1,1,19,0,1,1,1,9,1,7,9,0,1,1,1,7,1,6,1,5,2,4,1,10,3,15,
    1,6,26,0,1,2,1,8,4,15,1,12,1,8,1,1,34,0,1,4,1,7,1,14,19,15,1,10,1,5,1,1,
    3,0,1,2,1,11,4,15,1,6,2,0,1,4,5,15,1,6,2,0,1,1,1,8,4,15,1,9,3,0,1,7,
    24,15,1,10,4,0,1,5,4,15,1,4,10,0,1,1,1,12,11,15,1,7,4,0,1,11,5,15,1,6,7,0,
    1,2,1,13,5,15,1,13,11,0,1,5,9,15,1,12,1,1,8,0,1,9,3,15,1,13,1,1,229,0,1,1,
    1,5,2,7,1,6,1,5,1,4,1,2,11,0,1,9,1,14,1,2,58,0,1,5,2,13,2,12,2,13,1,9,
    1,1,1,0,1,1,1,0,1,6,1,13,1,12,4,13,2,14,1,11,1,10,2,7,1,9,1,11,1,13,1,15,
    1,10,1,2,25,0,1,2,1,7,1,2,3,0,1,1,1,9,1,11,1,6,2,0,1,4,1,12,1,11,1,5,
    5,0,1,10,1,1,13,0,1,1,1,5,1,12,1,13,1,11,1,1,10,0,1,8,1,3,10,0,1,10,1,15,
    3,14,1,12,1,2,2,0,1,9,1,12,3,0,1,10,4,15,1,12,1,2,1,0,1,6,1,14,9,15,1,14,
    1,5,5,0,1,3,11,15,1,3,1,0,1,3,6,15,1,14,8,15,1,8,1,10,11,15,1,8,1,2,4,0,
    1,3,1,13,1,15,1,13,1,7,1,2,1,10,63,15,1,14,1,11,1,8,1,7,1,14,2,15,1,14,1,10,
    1,12,6,15,1,14,1,4,13,0,1,1,1,14,7,15,1,14,1,3,1,0,1,2,1,14,10,15,2,14,1,12,
    3,0,1,3,1,13,6,15,1,13,1,1,5,0,1,7,21,15,1,12,1,2,1,10,7,15,1,14,1,5,3,0,
    1,2,1,14,7,15,1,12,1,2,2,0,1,11,16,15,1,9,1,1,21,0,1,2,1,11,1,4,8,0,1,5,
    1,13,1,11,1,13,1,14,1,13,4,14,1,7,24,0,1,1,1,4,1,11,3,15,1,14,1,8,1,2,35,0,
    1,5,1,14,23,15,1,11,1,6,1,1,2,0,1,2,1,12,4,15,1,5,1,0,1,2,1,12,4,15,1,13,
    1,1,1,0,1,1,1,10,4,15,1,6,2,0,1,6,25,15,1,3,4,0,1,5,4,15,1,3,9,0,1,1,
    1,10,12,15,1,13,1,1,3,0,1,2,1,12,4,15,1,13,1,1,7,0,1,6,1,14,4,15,1,14,1,3,
    10,0,1,1,10,15,1,10,1,1,7,0,1,2,1,13,3,15,1,8,230,0,1,4,1,6,1,8,1,9,1,11,
    1,12,1,11,1,8,1,6,1,2,9,0,1,11,1,12,1,2,56,0,1,2,1,10,2,12,3,13,1,12,1,1,
    3,0,1,1,1,8,1,13,1,12,4,13,1,12,1,6,1,2,1,1,2,0,1,1,1,2,1,4,1,8,1,14,
    1,10,1,1,24,0,1,2,1,6,1,2,3,0,1,4,2,11,1,1,2,0,1,5,1,12,1,11,1,9,1,1,
    4,0,1,9,1,3,13,0,1,1,1,2,1,8,1,14,1,13,1,4,10,0,1,2,1,1,9,0,1,2,1,12,
    1,15,2,14,1,13,1,3,3,0,1,8,1,13,1,6,1,7,1,6,1,13,3,15,1,14,1,5,1,0,1,5,
    1,14,10,15,1,8,1,1,5,0,1,7,10,15,1,12,2,0,1,4,1,14,5,15,1,12,1,14,7,15,2,7,
    2,15,1,9,1,14,8,15,1,12,1,3,4,0,1,7,3,15,1,11,1,6,1,13,50,15,1,14,1,13,8,15,
    1,13,1,8,1,4,1,2,1,0,1,2,1,13,2,15,1,12,1,1,1,2,1,8,1,14,5,15,1,13,1,1,
    13,0,1,12,7,15,1,12,1,2,1,0,1,3,1,14,12,15,1,8,3,0,1,5,7,15,1,12,6,0,1,3,
    1,14,21,15,1,7,1,1,1,13,7,15,1,8,4,0,1,11,7,15,1,10,1,1,2,0,1,13,3,15,1,14,
    11,15,1,12,1,2,23,0,1,4,1,9,1,6,1,7,1,4,4,0,1,2,1,9,2,3,1,9,1,15,2,14,
    1,8,2,7,1,2,23,0,1,2,1,11,1,13,3,15,1,10,1,4,36,0,1,5,1,14,26,15,1,11,1,6,
    1,1,1,0,1,2,1,13,4,15,1,6,1,0,1,6,5,15,1,6,2,0,1,13,3,15,1,14,1,5,1,0,
    1,4,1,14,24,15,1,11,5,0,1,6,4,15,1,2,8,0,1,1,1,9,9,15,2,12,3,15,1,2,4,0,
    1,6,1,14,4,15,1,5,7,0,1,1,1,10,5,15,1,8,10,0,1,1,1,12,1,15,1,13,1,9,1,14,
    6,15,1,9,8,0,1,5,3,15,1,12,1,1,232,0,1,1,1,2,1,5,1,10,1,13,1,12,1,10,1,6,
    8,0,1,4,1,15,1,10,1,3,19,0,2,1,2,3,1,4,1,5,1,6,2,5,1,4,1,5,1,3,24,0,
    1,6,1,13,4,12,1,13,1,3,4,0,1,4,2,12,3,13,1,14,1,10,1,3,9,0,1,3,1,11,1,9,
    24,0,1,2,1,6,1,1,3,0,1,8,1,12,1,8,2,0,1,2,1,9,1,7,1,9,1,12,1,6,4,0,
    2,6,15,0,1,3,1,11,1,14,1,9,1,1,20,0,1,7,3,14,1,15,1,3,2,0,1,1,1,9,1,13,
    8,15,1,9,1,0,1,3,1,13,10,15,1,12,1,1,6,0,1,10,10,15,1,8,2,0,1,3,1,14,5,15,
    1,11,1,14,7,15,1,9,1,5,1,14,1,15,1,4,1,3,1,10,8,15,1,13,1,5,3,0,1,3,1,13,
    3,15,2,13,51,15,1,14,6,15,1,12,1,5,1,3,4,0,1,3,1,13,2,15,1,10,3,0,1,4,1,12,
    5,15,1,9,13,0,1,12,7,15,1,11,1,1,1,0,1,2,1,14,12,15,1,4,3,0,1,5,7,15,1,10,
    7,0,1,11,21,15,1,14,1,2,1,3,1,14,6,15,1,12,1,2,3,0,1,6,7,15,1,9,3,0,1,13,
    2,15,1,12,1,8,10,15,1,11,1,10,1,1,5,0,1,3,18,0,1,7,1,14,1,13,1,9,1,1,3,0,
    1,1,1,3,1,0,1,3,1,8,1,12,1,10,1,5,27,0,1,2,3,15,1,12,1,5,1,1,36,0,1,3,
    1,13,29,15,1,11,1,6,1,0,1,2,1,14,4,15,1,4,1,2,1,14,4,15,1,14,1,1,1,0,1,13,
    3,15,1,12,2,2,1,12,18,15,2,14,5,15,1,4,5,0,1,5,4,15,1,2,7,0,1,1,1,9,10,15,
    2,8,3,15,1,6,4,0,1,1,1,7,4,15,1,12,8,0,1,3,1,13,4,15,1,11,11,0,1,7,1,15,
    1,13,1,7,1,10,1,14,6,15,1,8,7,0,1,2,1,12,3,15,1,6,235,0,1,2,1,8,3,12,1,7,
    7,0,1,1,1,8,1,15,1,4,13,0,1,3,1,5,1,7,1,9,1,10,1,11,2,12,2,13,4,14,1,12,
    2,11,1,10,1,9,1,5,6,0,3,1,12,0,1,3,1,11,3,12,2,13,1,9,5,0,1,7,1,14,4,13,
    1,8,1,1,11,0,1,1,1,8,1,7,23,0,1,2,1,5,3,0,1,1,1,10,1,12,1,3,2,0,1,3,
    1,10,1,1,1,5,1,12,1,11,1,2,3,0,1,2,1,8,1,1,15,0,1,9,1,14,1,12,1,1,19,0,
    1,1,1,10,1,15,1,14,1,15,1,7,2,0,1,4,1,12,10,15,1,12,1,6,1,11,10,15,1,14,1,4,
    6,0,1,4,1,14,10,15,1,4,2,0,1,3,1,14,5,15,1,9,1,13,7,15,1,11,1,3,1,13,1,15,
    1,6,1,0,1,1,1,4,1,12,7,15,1,14,1,6,1,0,1,1,1,0,1,8,61,15,1,12,1,4,1,2,
    6,0,1,3,1,13,2,15,1,7,4,0,1,2,1,10,5,15,1,6,12,0,1,10,7,15,1,9,3,0,1,14,
    12,15,1,2,3,0,1,8,7,15,1,6,7,0,1,11,7,15,1,14,14,15,1,8,1,0,1,6,7,15,1,5,
    3,0,1,1,1,14,6,15,1,6,2,0,1,2,1,14,2,15,1,9,1,3,9,15,1,8,1,4,1,11,1,1,
    5,0,1,8,1,4,17,0,1,1,1,3,2,2,5,0,1,1,1,4,3,9,1,6,26,0,1,2,1,5,1,8,
    2,12,1,7,1,2,37,0,1,2,1,12,31,15,1,14,1,12,1,4,1,3,1,14,3,15,1,13,1,4,1,8,
    5,15,1,6,1,0,1,14,3,15,1,11,1,0,1,9,15,15,1,12,1,6,2,3,1,2,1,8,4,15,1,12,
    1,1,5,0,1,7,3,15,1,13,1,2,6,0,1,1,1,9,11,15,1,13,1,7,1,12,2,15,1,9,5,0,
    1,1,1,12,4,15,1,2,8,0,1,9,4,15,1,13,11,0,1,3,2,15,1,8,1,1,1,6,7,15,1,6,
    6,0,1,1,1,2,3,15,1,10,236,0,1,1,1,8,1,13,1,12,1,13,1,6,7,0,1,5,1,15,1,12,
    1,2,7,0,1,2,1,6,1,9,1,12,1,13,2,14,14,15,1,12,1,11,1,12,1,11,1,10,1,8,2,9,
    2,10,3,11,1,10,1,9,1,3,9,0,1,4,1,13,3,12,2,13,1,2,4,0,1,3,1,12,4,13,1,6,
    14,0,1,1,1,5,1,2,22,0,1,2,1,4,3,0,1,6,1,11,1,10,1,1,2,0,1,5,1,8,1,0,
    1,1,1,9,1,13,1,5,4,0,1,4,16,0,1,3,1,12,1,14,1,7,19,0,1,4,1,13,2,14,1,10,
    2,0,1,3,1,14,24,15,1,9,6,0,1,2,1,14,10,15,1,14,3,0,1,3,1,14,5,15,1,8,1,12,
    7,15,1,12,1,0,1,12,1,15,1,9,3,0,1,2,1,6,8,15,1,7,2,0,1,2,1,12,58,15,1,13,
    1,4,1,1,8,0,1,3,1,13,2,15,1,5,5,0,1,2,1,12,4,15,1,14,12,0,1,8,7,15,1,8,
    3,0,1,13,11,15,1,14,4,0,1,10,7,15,1,3,7,0,1,10,22,15,1,14,1,2,1,0,1,9,6,15,
    1,9,4,0,1,11,6,15,1,5,2,0,1,3,1,14,2,15,1,7,1,3,8,15,1,9,1,0,1,3,1,11,
    1,1,5,0,1,8,1,12,25,0,1,7,1,12,1,13,1,12,1,5,1,2,1,1,23,0,1,3,1,5,1,4,
    1,12,3,10,1,7,1,1,37,0,1,1,1,11,34,15,1,14,1,11,1,7,1,14,3,15,1,11,1,5,1,13,
    4,15,1,13,1,0,1,14,3,15,1,8,1,3,16,15,1,2,4,0,1,10,4,15,1,6,6,0,1,8,1,15,
    1,14,1,15,1,11,1,1,6,0,1,8,13,15,1,5,1,9,2,15,1,12,6,0,1,5,1,14,3,15,1,5,
    8,0,1,3,1,14,3,15,1,14,1,3,10,0,1,1,1,13,1,15,1,8,2,0,1,5,1,14,5,15,1,14,
    1,5,7,0,1,8,2,15,1,12,1,1,236,0,1,1,1,9,1,13,2,12,1,4,6,0,1,2,1,12,1,15,
    1,3,8,0,2,1,1,5,1,3,2,2,2,1,1,2,1,4,1,6,1,7,1,9,1,11,1,14,6,15,1,13,
    1,11,5,12,1,13,2,12,2,13,3,12,1,4,7,0,1,2,1,11,4,12,1,13,1,7,5,0,1,6,1,13,
    1,12,2,13,1,6,40,0,1,2,1,4,3,0,1,7,1,11,1,8,2,0,1,1,1,8,1,4,2,0,1,4,
    1,11,1,12,1,2,21,0,1,6,2,13,1,1,18,0,1,7,1,15,1,14,1,13,1,2,1,0,1,1,1,14,
    24,15,1,12,1,1,6,0,1,12,11,15,1,12,3,0,1,3,1,14,5,15,1,9,1,12,7,15,1,13,1,7,
    1,13,1,15,1,11,5,0,1,2,1,11,7,15,1,7,2,0,1,7,56,15,1,14,1,6,1,1,10,0,1,3,
    1,13,2,15,1,2,6,0,1,4,1,13,4,15,1,10,11,0,1,6,7,15,1,9,3,0,1,12,11,15,1,13,
    3,0,1,3,1,11,6,15,1,14,8,0,1,7,23,15,1,7,1,0,1,1,1,13,5,15,1,14,1,3,3,0,
    1,5,5,15,1,14,1,4,2,0,1,5,2,15,1,14,1,3,1,2,1,14,6,15,1,9,2,0,1,3,1,11,
    1,1,5,0,1,8,1,13,24,0,1,1,1,14,1,15,1,12,1,3,25,0,1,2,1,12,1,14,1,13,1,15,
    1,14,1,13,1,10,1,4,38,0,1,10,12,15,3,14,22,15,1,14,5,15,2,11,5,15,1,8,1,14,3,15,
    1,8,1,9,15,15,1,14,1,1,3,0,1,2,1,13,3,15,1,14,1,2,6,0,1,8,1,15,1,14,1,15,
    1,8,6,0,1,7,14,15,1,8,1,7,2,15,1,14,7,0,1,9,3,15,1,8,9,0,1,11,3,15,1,14,
    1,6,11,0,1,8,1,15,1,10,3,0,1,4,1,14,5,15,1,13,1,3,6,0,1,1,1,13,1,15,1,14,
    1,4,225,0,1,2,1,8,2,11,1,6,1,1,6,0,1,3,1,11,3,12,1,3,6,0,1,9,1,15,1,11,
    1,1,22,0,1,3,1,11,1,14,4,15,1,13,1,11,5,12,1,11,1,1,1,4,1,11,4,12,1,3,6,0,
    1,5,1,13,5,12,1,1,4,0,1,3,3,12,1,14,1,9,1,1,40,0,1,2,1,4,2,0,1,3,1,9,
    1,11,1,4,2,0,1,2,1,9,4,0,1,6,1,13,1,7,22,0,1,9,1,14,1,5,18,0,1,9,2,15,
    1,3,2,0,1,12,25,15,1,6,6,0,1,11,12,15,1,9,3,0,1,3,1,14,5,15,1,9,1,10,7,15,
    1,14,1,2,1,9,1,15,1,12,7,0,1,8,6,15,1,14,1,6,1,0,1,1,1,11,54,15,1,11,1,1,
    12,0,1,3,1,13,1,15,1,14,1,2,7,0,1,6,5,15,1,5,10,0,1,4,7,15,1,10,1,1,2,0,
    1,11,11,15,1,11,3,0,1,2,1,12,6,15,1,12,8,0,1,4,1,14,22,15,1,12,1,1,1,0,1,3,
    6,15,1,5,3,0,1,1,1,14,4,15,1,12,1,2,2,0,1,8,2,15,1,12,1,0,1,2,1,12,5,15,
    1,9,3,0,1,3,1,11,1,1,5,0,1,8,1,13,24,0,1,2,1,11,2,2,26,0,1,7,3,14,1,11,
    1,2,1,5,1,10,1,13,1,10,1,5,1,8,1,11,3,13,1,12,1,4,28,0,1,8,5,15,1,14,1,13,
    1,9,1,5,1,1,1,0,1,1,5,0,1,1,1,0,1,1,1,4,1,8,1,13,1,14,21,15,1,14,9,15,
    1,14,1,13,16,15,1,12,1,1,3,0,1,3,1,14,3,15,1,9,1,1,6,0,1,8,1,15,1,14,1,15,
    1,4,5,0,1,7,8,15,1,13,1,3,1,10,4,15,1,14,1,5,1,12,1,15,1,14,1,1,6,0,1,3,
    1,13,2,15,1,11,9,0,1,5,1,14,3,15,1,8,11,0,1,3,1,15,1,11,1,1,3,0,1,5,1,14,
    5,15,1,10,7,0,1,5,2,15,1,7,228,0,1,3,1,7,1,9,1,7,1,1,5,0,1,6,3,12,1,11,
    1,1,5,0,1,8,2,15,1,2,25,0,1,7,1,12,3,15,1,12,1,11,5,12,1,9,2,1,1,10,3,12,
    1,10,1,1,4,0,1,1,1,11,4,12,1,13,1,6,4,0,1,2,1,11,2,13,1,12,1,13,1,3,41,0,
    1,2,1,3,2,0,1,6,2,11,1,1,2,0,1,2,1,7,1,1,4,0,1,8,1,14,1,2,21,0,1,1,
    2,12,17,0,1,2,1,11,1,15,1,10,1,1,1,0,1,8,4,15,1,14,1,13,2,12,1,13,1,14,15,15,
    1,10,6,0,1,7,13,15,1,4,3,0,1,3,1,13,5,15,1,10,1,8,8,15,1,2,1,5,1,15,1,14,
    1,2,7,0,1,4,1,13,5,15,1,14,1,5,1,0,1,5,1,14,51,15,1,13,1,5,14,0,1,3,1,13,
    1,15,1,13,1,2,8,0,1,8,4,15,1,14,1,2,9,0,1,2,1,14,6,15,1,10,1,1,2,0,1,9,
    11,15,1,10,3,0,1,3,1,14,6,15,1,8,8,0,1,2,1,14,23,15,1,2,2,0,1,5,5,15,1,11,
    1,1,3,0,1,10,4,15,1,9,3,0,1,11,2,15,1,6,1,0,1,1,1,10,3,15,1,12,1,9,1,1,
    3,0,1,3,1,11,1,1,5,0,1,8,1,13,2,0,1,3,1,12,1,5,19,0,1,3,1,9,28,0,1,8,
    2,14,1,10,1,3,1,5,1,7,1,10,2,13,8,14,1,6,26,0,1,7,3,15,1,14,1,11,1,5,19,0,
    1,2,1,7,1,12,1,14,45,15,1,10,4,0,1,4,4,15,1,4,6,0,1,1,1,9,1,15,1,14,1,15,
    1,4,4,0,1,6,8,15,1,11,2,0,1,4,5,15,1,3,1,9,2,15,1,4,7,0,1,10,2,15,1,13,
    9,0,1,1,1,13,3,15,1,9,11,0,1,2,1,14,1,13,1,3,4,0,1,5,1,14,5,15,1,7,6,0,
    1,1,1,12,1,15,1,10,1,1,230,0,1,5,1,10,1,1,4,0,1,1,1,10,3,12,1,10,5,0,1,5,
    1,14,1,15,1,8,27,0,1,5,1,12,1,14,1,15,1,12,1,11,4,12,1,11,1,10,1,1,1,2,3,12,
    1,13,1,4,4,0,1,3,6,12,1,2,4,0,1,8,1,14,1,13,2,12,1,10,1,1,41,0,1,1,1,2,
    2,0,1,7,1,12,1,7,1,1,2,0,1,5,1,2,5,0,1,2,1,11,1,10,22,0,1,6,1,13,1,5,
    16,0,1,3,1,12,1,14,1,4,1,0,1,1,1,14,3,15,1,11,1,4,4,0,1,1,1,13,13,15,1,14,
    1,2,5,0,1,3,1,14,13,15,1,1,3,0,1,2,1,12,5,15,1,9,1,7,8,15,1,3,1,2,2,15,
    1,4,8,0,1,3,1,13,5,15,1,13,1,4,1,0,1,9,50,15,1,10,1,1,15,0,1,3,1,13,1,15,
    1,12,1,1,8,0,1,1,1,11,4,15,1,10,10,0,1,14,6,15,1,10,1,1,2,0,1,7,11,15,1,8,
    3,0,1,4,7,15,1,6,9,0,1,13,15,15,1,14,1,12,6,15,1,7,3,0,1,9,5,15,1,3,3,0,
    1,5,4,15,1,7,1,0,1,1,1,0,1,12,1,15,1,14,1,1,2,0,1,9,3,15,1,9,1,4,4,0,
    1,3,1,11,1,1,5,0,1,8,1,13,2,0,1,3,1,15,1,14,1,5,17,0,1,1,1,6,27,0,1,1,
    1,7,2,14,1,13,1,12,1,13,1,15,12,14,1,13,1,6,24,0,1,7,1,15,1,14,1,13,1,8,1,3,
    18,0,1,1,2,2,1,1,2,0,1,2,1,8,1,12,1,14,42,15,1,6,4,0,1,6,1,15,1,14,1,15,
    1,12,1,2,6,0,1,1,1,11,3,15,1,3,3,0,1,5,8,15,1,10,3,0,1,1,1,12,4,15,1,7,
    1,8,2,15,1,4,7,0,1,4,1,14,1,15,1,14,10,0,1,10,3,15,1,11,11,0,1,1,1,10,1,15,
    1,5,5,0,1,6,6,15,1,5,6,0,1,4,1,15,1,9,232,0,1,7,1,11,1,2,4,0,1,5,1,11,
    2,12,1,10,1,3,4,0,1,1,1,12,1,15,1,14,1,1,28,0,1,5,1,12,1,14,1,12,1,11,4,12,
    1,13,1,10,1,1,1,7,1,13,2,12,1,10,1,1,2,0,1,1,1,10,4,12,1,13,1,7,1,1,3,0,
    1,3,1,13,1,12,1,13,1,12,1,13,1,6,45,0,1,1,1,8,1,11,1,4,2,0,1,1,1,5,7,0,
    1,4,1,11,1,4,22,0,1,10,1,12,14,0,1,1,1,0,1,5,1,15,1,10,1,1,1,0,1,11,2,15,
    1,14,1,6,2,0,2,1,2,2,1,3,1,13,14,15,1,10,1,3,1,1,3,0,1,11,13,15,1,14,1,1,
    3,0,1,2,1,12,5,15,1,10,1,5,8,15,1,3,1,0,1,14,1,15,1,7,9,0,1,1,1,12,5,15,
    1,13,1,2,1,3,1,14,48,15,1,7,6,0,2,2,9,0,1,3,1,13,1,15,1,10,1,1,9,0,1,4,
    1,14,3,15,1,14,1,4,9,0,1,11,6,15,1,10,1,1,2,0,1,5,11,15,1,7,3,0,1,6,7,15,
    1,3,9,0,1,12,23,15,1,12,3,0,1,2,1,13,4,15,1,5,3,0,1,3,4,15,1,6,2,0,1,1,
    1,13,1,15,1,13,3,0,1,8,2,15,1,13,1,2,5,0,1,3,1,11,1,1,5,0,1,8,1,13,2,0,
    1,3,1,14,1,15,1,12,1,4,1,1,42,0,1,2,1,3,1,9,4,15,1,14,1,13,15,14,1,6,22,0,
    1,6,1,15,1,12,1,7,19,0,1,3,1,7,1,11,1,13,1,14,1,12,1,9,1,6,1,3,1,2,1,0,
    1,5,1,10,1,14,40,15,1,4,4,0,1,9,1,15,1,14,1,15,1,5,7,0,1,1,1,11,2,15,1,13,
    1,2,2,0,1,2,1,14,7,15,1,10,5,0,1,6,4,15,1,11,1,6,1,14,1,15,1,7,8,0,1,11,
    1,15,1,14,1,1,9,0,1,5,3,15,1,11,12,0,1,5,1,15,1,6,6,0,1,7,5,15,1,12,1,2,
    5,0,1,1,1,14,1,10,232,0,1,1,1,11,1,9,1,1,4,0,1,9,1,11,1,12,1,11,1,9,1,1,
    4,0,1,10,2,15,1,6,24,0,1,2,1,3,1,4,1,6,1,7,1,10,1,15,1,14,1,11,6,12,1,6,
    1,2,1,11,2,12,1,13,1,2,2,0,1,2,6,12,1,3,3,0,1,1,1,12,2,13,2,12,1,14,1,4,
    12,0,1,1,1,2,2,3,1,4,1,6,2,5,1,6,1,5,1,4,3,3,1,2,1,1,17,0,1,3,1,9,
    1,10,1,3,3,0,1,2,8,0,1,5,1,11,1,1,21,0,1,4,1,13,1,5,15,0,1,6,1,15,1,6,
    1,0,1,4,1,14,2,15,1,10,1,3,1,7,1,8,1,9,1,10,1,12,1,13,18,15,1,10,1,9,1,8,
    1,9,1,14,13,15,1,11,4,0,1,2,1,11,5,15,1,11,1,4,8,15,1,4,1,0,1,13,1,15,1,10,
    10,0,1,1,1,10,5,15,1,12,1,0,1,8,47,15,1,12,6,0,1,5,1,13,1,6,9,0,1,3,1,13,
    1,15,1,7,11,0,1,9,4,15,1,12,1,1,8,0,1,9,6,15,1,10,1,1,2,0,1,3,11,15,1,5,
    3,0,1,5,6,15,1,14,10,0,1,11,23,15,1,14,1,1,3,0,1,4,1,14,3,15,1,12,1,1,2,0,
    1,1,3,15,1,13,1,3,2,0,1,2,1,14,1,15,1,8,3,0,1,8,2,15,1,9,1,1,5,0,1,3,
    1,11,1,1,5,0,1,8,1,13,2,0,1,2,1,13,1,15,1,14,1,9,1,1,37,0,2,1,1,3,1,4,
    1,6,1,9,1,14,1,15,1,12,2,11,1,12,1,13,1,14,1,15,15,14,1,5,20,0,1,7,1,15,1,12,
    1,2,18,0,1,1,1,6,1,14,8,15,1,14,1,11,1,7,1,5,1,9,1,14,39,15,1,2,3,0,1,2,
    1,12,2,15,1,14,1,4,7,0,1,2,1,13,2,15,1,10,2,1,1,2,1,13,7,15,1,9,6,0,1,2,
    1,14,3,15,1,14,1,4,1,12,1,15,1,8,8,0,1,9,2,15,1,4,9,0,1,1,1,14,2,15,1,12,
    12,0,1,3,1,15,1,8,7,0,1,9,5,15,1,9,6,0,1,9,1,11,233,0,1,4,1,12,1,8,1,1,
    3,0,1,5,3,11,1,12,1,6,4,0,1,9,2,15,1,13,1,1,20,0,1,3,1,5,1,9,1,11,1,13,
    6,15,1,13,6,12,1,11,1,3,1,6,3,12,1,6,2,0,1,7,4,12,1,13,1,9,1,1,3,0,1,9,
    1,13,1,12,3,13,1,10,1,1,8,0,1,2,1,4,1,6,1,8,1,9,1,11,1,12,3,13,6,14,2,13,
    1,11,1,9,1,8,1,6,1,3,14,0,1,3,1,11,1,7,14,0,2,7,21,0,1,1,1,4,1,10,5,0,
    1,1,2,2,2,3,2,4,2,5,1,6,1,11,1,15,1,10,1,9,1,13,3,14,1,13,43,15,1,8,4,0,
    1,1,1,11,5,15,1,12,1,2,8,15,1,4,1,0,1,11,1,15,1,11,11,0,1,1,1,11,5,15,1,8,
    1,1,1,13,46,15,1,9,5,0,1,7,2,14,1,3,9,0,1,3,1,13,1,15,1,7,11,0,1,2,1,13,
    3,15,1,14,1,7,8,0,1,6,6,15,1,10,1,1,3,0,1,14,10,15,1,4,3,0,1,8,6,15,1,12,
    10,0,1,8,24,15,1,3,3,0,1,1,1,9,4,15,1,3,2,0,1,2,3,15,1,11,1,1,2,0,1,5,
    1,14,1,15,1,3,3,0,1,8,2,15,1,5,6,0,1,3,1,11,1,1,5,0,1,8,1,13,2,0,1,1,
    1,8,2,15,1,13,1,3,35,0,1,1,2,3,2,4,1,6,1,5,1,9,1,15,1,9,1,3,1,1,1,2,
    1,3,1,4,1,6,1,7,1,13,1,14,1,13,12,14,1,13,1,4,18,0,1,6,1,13,1,11,1,3,18,0,
    1,2,1,10,14,15,1,13,1,14,38,15,1,14,1,3,3,0,1,1,1,14,2,15,1,10,1,1,7,0,1,3,
    1,14,2,15,1,7,1,0,1,3,1,12,7,15,1,9,7,0,1,1,1,9,4,15,1,2,1,11,1,15,1,8,
    8,0,1,5,1,14,1,15,1,4,10,0,1,13,2,15,1,13,1,1,11,0,1,1,1,12,1,11,8,0,1,10,
    5,15,1,6,5,0,1,6,1,11,233,0,1,1,1,9,1,13,1,5,3,0,1,1,1,10,3,11,1,9,1,1,
    3,0,1,5,1,14,1,15,1,14,1,9,17,0,1,2,1,6,1,10,1,13,11,15,1,13,5,12,1,13,1,6,
    1,4,3,12,1,11,1,3,1,0,1,11,5,12,1,6,3,0,1,6,1,13,2,12,1,13,1,12,1,13,1,10,
    1,4,1,2,5,0,1,4,1,7,1,10,1,12,3,14,5,13,1,14,1,13,1,14,1,13,1,12,1,11,2,10,
    2,11,1,12,1,13,1,11,1,9,1,8,1,6,1,2,10,0,1,4,1,12,1,4,15,0,1,7,1,4,10,0,
    1,3,1,4,6,5,4,6,1,12,2,8,3,9,3,10,2,12,1,13,2,14,2,15,2,14,2,15,7,14,31,15,
    1,14,9,15,1,4,4,0,1,1,1,9,5,15,1,11,1,1,1,13,7,15,1,6,1,0,1,7,1,15,1,13,
    12,0,1,2,1,11,5,15,1,5,1,6,46,15,1,6,4,0,1,8,2,15,1,10,1,1,9,0,1,3,1,13,
    1,15,1,6,12,0,1,6,4,15,1,13,1,3,7,0,1,4,6,15,1,11,1,1,3,0,1,12,10,15,1,5,
    3,0,1,8,6,15,1,9,10,0,1,5,24,15,1,6,4,0,1,2,1,13,3,15,1,7,2,0,1,2,3,15,
    1,9,1,0,1,1,1,0,1,7,1,15,1,14,4,0,1,8,2,15,1,6,6,0,1,3,1,12,1,1,5,0,
    1,8,1,12,3,0,1,4,3,15,1,4,35,0,1,1,1,2,2,1,2,0,1,4,1,13,1,9,1,1,7,0,
    1,4,15,14,1,13,1,3,17,0,1,6,1,3,1,1,18,0,1,3,1,11,56,15,1,11,1,10,1,9,1,7,
    1,8,3,15,1,5,8,0,1,3,1,15,1,14,1,15,1,5,1,0,1,9,7,15,1,9,1,1,8,0,1,5,
    4,15,1,3,1,10,1,15,1,8,8,0,1,2,1,14,1,15,1,4,10,0,1,9,2,15,1,13,1,1,12,0,
    1,7,1,13,1,2,7,0,1,1,1,11,4,15,1,13,1,2,4,0,1,2,1,5,234,0,1,3,1,12,1,11,
    1,2,3,0,1,5,4,11,1,6,3,0,1,1,1,12,1,15,2,14,1,2,12,0,2,1,1,3,1,9,1,12,
    14,15,1,14,6,12,1,11,1,5,1,9,1,13,2,12,2,3,5,12,1,11,1,3,1,1,1,6,1,8,1,13,
    6,12,2,13,1,11,1,9,1,6,1,1,1,5,1,8,1,12,1,14,3,13,1,12,2,13,2,14,1,13,1,10,
    1,7,2,5,1,4,2,3,5,2,1,3,1,6,1,5,1,6,1,5,1,3,1,4,1,3,1,2,7,0,1,6,
    1,10,1,1,15,0,1,1,1,8,1,1,5,0,1,2,1,5,1,7,1,8,1,10,2,12,1,13,4,12,4,14,
    1,13,3,14,1,15,1,14,1,15,1,14,1,15,18,14,30,15,1,14,1,11,9,15,1,1,5,0,1,9,5,15,
    1,12,1,1,1,13,7,15,1,7,1,0,1,3,1,15,1,14,1,2,12,0,1,2,1,11,4,15,1,14,1,3,
    1,12,45,15,1,4,3,0,1,9,3,15,1,7,10,0,1,3,1,13,1,15,1,4,13,0,1,12,4,15,1,9,
    7,0,1,1,1,14,5,15,1,12,1,2,3,0,1,8,10,15,1,3,3,0,1,8,6,15,1,6,10,0,1,3,
    1,14,23,15,1,10,5,0,1,6,3,15,1,14,1,1,1,0,1,2,3,15,1,7,1,0,1,1,1,0,1,9,
    1,15,1,11,4,0,1,8,2,15,1,5,6,0,1,4,1,11,5,0,1,1,1,7,1,9,3,0,1,1,1,10,
    2,15,1,4,40,0,1,5,1,14,1,10,1,2,7,0,1,2,1,0,1,5,14,14,1,15,1,13,1,3,36,0,
    1,4,1,13,65,15,1,10,1,8,1,6,1,2,1,1,4,0,1,4,3,15,1,3,1,5,7,15,1,9,1,1,
    9,0,1,3,1,13,3,15,1,7,1,9,1,15,1,8,8,0,1,1,1,13,1,15,1,3,10,0,1,6,2,15,
    1,13,1,2,12,0,1,6,1,14,1,4,8,0,1,2,1,13,4,15,1,11,241,0,1,6,1,14,1,9,1,1,
    3,0,3,11,1,12,1,9,1,1,3,0,1,11,2,15,1,14,1,9,13,0,1,9,1,13,3,15,1,14,13,15,
    1,13,2,11,3,12,1,13,1,5,1,6,1,13,2,12,1,5,1,7,4,12,1,13,1,5,1,3,1,10,1,12,
    1,13,4,12,2,13,1,10,1,4,1,5,1,8,1,10,1,12,1,10,1,13,1,14,5,13,1,14,1,13,1,10,
    1,6,1,4,1,3,1,2,17,0,2,2,1,1,1,0,1,1,5,0,1,8,1,6,17,0,1,3,1,5,2,0,
    1,5,1,7,1,8,1,10,1,12,1,13,1,14,20,13,2,14,1,13,17,14,29,15,1,11,1,8,8,15,1,14,
    1,1,5,0,1,8,5,15,1,13,1,1,1,13,7,15,1,10,1,1,1,0,1,14,1,15,1,5,13,0,1,2,
    1,12,4,15,1,12,1,4,45,15,1,2,2,0,1,9,3,15,1,14,1,4,1,0,1,2,8,0,1,3,1,12,
    1,15,1,3,13,0,1,5,1,14,3,15,1,14,1,4,7,0,1,12,5,15,1,13,1,2,3,0,1,4,10,15,
    1,2,3,0,1,8,6,15,1,6,10,0,1,1,1,14,9,15,1,11,1,13,12,15,1,12,5,0,1,1,1,11,
    3,15,1,3,1,0,1,3,2,15,1,14,1,5,1,0,1,1,1,0,1,10,1,15,1,7,4,0,1,8,2,15,
    1,5,6,0,1,4,1,10,5,0,1,1,2,6,4,0,1,6,2,15,1,6,39,0,1,3,1,14,1,9,2,1,
    7,0,1,1,2,0,1,6,1,14,1,13,12,14,1,15,1,13,1,2,34,0,1,5,1,14,68,15,1,14,1,13,
    1,12,1,10,1,7,1,3,1,0,1,3,2,15,1,11,1,6,1,14,6,15,1,9,1,1,10,0,1,1,1,9,
    1,15,1,14,1,15,1,8,1,7,1,15,1,8,9,0,1,12,1,15,1,4,10,0,1,4,2,15,1,13,1,1,
    12,0,1,3,1,13,1,6,9,0,1,5,1,14,4,15,1,5,240,0,1,1,1,9,1,14,1,6,3,0,1,6,
    4,11,1,5,1,0,1,1,1,0,1,9,2,15,1,14,1,13,11,0,1,3,1,12,11,15,1,14,2,13,2,12,
    4,15,6,12,1,10,1,6,1,11,2,12,1,11,1,10,4,12,1,11,1,6,1,9,1,13,5,12,1,13,1,12,
    1,13,1,6,3,0,1,6,1,12,1,14,4,13,1,14,1,13,1,10,1,4,1,3,1,2,25,0,1,1,4,0,
    1,1,1,9,1,4,18,0,1,3,1,8,1,9,1,11,1,12,1,13,4,12,20,13,13,14,1,15,1,14,34,15,
    1,6,1,7,8,15,1,12,1,1,5,0,1,6,5,15,1,13,1,1,1,12,7,15,1,12,1,1,1,0,1,12,
    1,15,1,8,14,0,1,4,1,13,4,15,1,10,44,15,1,13,1,1,1,0,1,9,4,15,1,11,1,1,1,0,
    1,1,8,0,1,2,1,12,1,15,1,3,14,0,1,11,4,15,1,10,1,1,6,0,1,9,5,15,1,14,1,3,
    3,0,1,1,1,14,9,15,1,3,3,0,1,8,6,15,1,2,11,0,1,13,9,15,1,10,1,5,1,14,11,15,
    1,14,6,0,1,7,3,15,1,8,1,0,1,5,2,15,1,12,1,2,2,0,1,1,1,12,1,15,1,2,4,0,
    1,7,2,15,1,5,6,0,1,4,1,10,6,0,1,6,1,4,4,0,1,2,1,12,1,15,1,9,39,0,1,12,
    1,10,1,1,13,0,1,7,1,15,13,14,1,15,1,13,1,1,32,0,1,6,1,14,2,15,2,14,70,15,1,13,
    1,11,1,12,2,15,1,11,1,13,6,15,1,10,1,1,12,0,1,6,1,15,1,14,1,15,1,10,1,5,1,14,
    1,8,9,0,1,11,1,15,1,4,10,0,1,1,2,15,1,13,1,2,13,0,1,10,1,7,10,0,1,7,4,15,
    1,13,241,0,1,4,2,12,1,2,2,0,1,1,3,11,1,12,1,8,1,1,2,0,1,5,1,14,1,15,1,14,
    1,13,1,4,9,0,1,5,1,13,5,15,1,11,1,6,1,4,1,3,6,2,2,1,1,2,1,4,1,13,1,15,
    1,14,1,11,4,12,1,13,1,6,1,8,1,13,6,12,1,13,1,10,1,9,1,13,8,12,1,11,1,3,1,0,
    1,1,1,8,1,12,3,13,3,12,1,8,1,3,1,1,5,0,1,4,1,8,3,9,1,7,1,2,21,0,1,2,
    1,7,1,2,18,0,1,7,1,13,6,12,23,13,10,14,38,15,1,1,1,6,8,15,1,9,6,0,1,5,5,15,
    1,14,1,1,1,9,7,15,1,14,1,2,1,0,1,10,1,15,1,10,15,0,1,6,49,15,1,11,1,0,1,7,
    5,15,1,7,11,0,1,2,1,12,1,14,1,2,14,0,1,4,5,15,1,5,6,0,1,5,6,15,1,3,4,0,
    1,11,9,15,1,2,3,0,1,7,6,15,1,1,11,0,1,12,6,15,1,14,2,15,1,13,1,1,1,8,11,15,
    1,14,6,0,1,3,1,13,2,15,1,13,1,0,1,5,2,15,1,11,3,0,1,2,1,13,1,15,1,1,4,0,
    1,8,2,15,1,5,6,0,1,3,1,10,6,0,1,5,1,1,5,0,1,7,1,15,1,12,1,2,37,0,1,10,
    1,11,1,1,15,0,1,8,1,15,13,14,1,15,1,12,31,0,1,6,3,15,2,14,83,15,1,11,1,1,13,0,
    1,4,1,14,2,15,1,12,1,6,1,14,1,9,9,0,1,10,1,15,1,4,11,0,1,14,1,15,1,13,1,1,
    13,0,1,8,1,9,11,0,1,10,4,15,1,8,241,0,1,7,1,13,1,9,1,1,2,0,1,6,4,11,1,4,
    2,0,1,1,1,13,3,15,1,9,8,0,1,6,4,15,1,12,1,6,1,2,14,0,1,6,2,15,1,13,1,11,
    2,12,1,11,1,12,2,11,8,12,2,11,7,12,2,13,1,8,1,0,1,4,1,11,5,13,2,12,1,13,1,5,
    3,0,1,2,1,7,1,10,1,12,1,13,1,14,4,13,1,12,1,10,1,5,19,0,1,4,1,5,19,0,1,7,
    1,13,7,12,22,13,8,14,37,15,1,14,1,15,1,13,1,4,1,5,8,15,1,6,6,0,1,5,5,15,1,14,
    1,1,1,8,8,15,1,2,1,0,1,6,1,15,1,13,16,0,1,8,48,15,2,6,5,15,1,14,1,5,11,0,
    1,1,2,12,1,1,15,0,1,12,4,15,1,11,1,2,5,0,1,2,1,14,5,15,1,5,4,0,1,5,9,15,
    1,3,3,0,1,5,5,15,1,14,1,1,11,0,1,10,9,15,1,13,1,1,1,0,1,13,11,15,1,2,6,0,
    1,10,3,15,1,3,1,7,2,15,1,9,1,0,1,1,1,0,1,3,1,14,1,11,5,0,1,7,1,15,1,14,
    1,4,6,0,1,2,1,5,6,0,1,3,6,0,1,4,2,14,1,3,36,0,1,7,1,12,1,1,17,0,1,8,
    1,15,13,14,1,15,1,11,29,0,1,7,88,15,1,12,1,1,14,0,1,2,1,11,2,15,1,12,1,6,1,14,
    1,8,9,0,1,10,1,15,1,4,11,0,1,13,1,15,1,13,1,1,13,0,1,5,1,10,1,2,10,0,1,2,
    1,12,3,15,1,14,1,2,209,0,1,4,1,6,1,9,1,11,1,10,1,6,1,1,24,0,1,2,1,10,1,13,
    1,5,2,0,1,1,3,11,1,12,1,8,1,1,2,0,1,12,3,15,1,11,7,0,1,7,2,15,1,13,1,9,
    1,3,5,0,3,1,1,3,9,0,1,13,2,15,25,12,1,13,2,4,2,12,2,13,1,12,1,13,1,12,1,8,
    1,3,1,10,1,12,1,4,1,2,1,10,1,12,4,13,1,14,7,13,1,10,1,1,17,0,1,4,1,6,19,0,
    1,4,1,12,1,11,7,12,5,13,2,12,12,13,2,14,3,13,8,14,34,15,1,14,1,15,1,7,1,0,1,1,
    8,15,1,5,6,0,1,4,5,15,1,14,1,0,1,6,8,15,1,2,1,0,1,3,1,15,1,13,1,2,16,0,
    1,10,47,15,1,8,1,14,5,15,1,11,1,1,11,0,1,1,1,12,1,11,1,1,15,0,1,4,5,15,1,7,
    5,0,1,1,1,13,5,15,1,7,4,0,1,2,9,15,1,4,3,0,1,4,5,15,1,12,1,1,11,0,1,7,
    9,15,1,14,1,2,1,0,1,3,11,15,1,4,6,0,1,4,1,14,2,15,1,8,1,9,1,15,1,14,1,6,
    1,0,1,1,1,0,1,6,1,15,1,7,5,0,1,8,1,15,1,14,1,4,22,0,1,10,1,15,1,3,35,0,
    1,4,1,13,1,1,19,0,1,10,1,15,14,14,1,10,27,0,1,7,18,15,1,14,1,12,54,15,1,9,1,8,
    1,11,1,14,10,15,1,14,1,2,16,0,1,9,2,15,1,12,1,6,1,14,1,8,9,0,1,10,1,15,1,4,
    11,0,1,12,1,15,1,12,15,0,1,9,1,4,11,0,1,5,1,14,3,15,1,10,203,0,2,1,1,4,1,7,
    1,10,6,12,1,13,1,10,1,3,24,0,1,5,1,12,1,11,1,1,2,0,1,7,4,11,1,3,2,0,1,9,
    3,15,1,13,1,2,5,0,1,9,1,14,1,10,1,5,4,0,1,1,1,4,1,9,1,12,2,14,1,12,1,10,
    1,8,1,5,3,3,4,0,1,9,2,15,1,14,1,11,21,12,2,13,1,10,1,6,1,12,5,13,1,12,1,5,
    2,0,1,1,1,11,2,12,7,13,1,14,1,13,2,12,3,13,1,14,1,12,1,5,1,3,15,0,2,3,19,0,
    1,3,1,12,1,11,8,12,3,13,1,12,1,11,2,12,11,13,1,14,1,13,13,14,34,15,1,2,1,0,1,1,
    1,14,7,15,1,2,6,0,1,3,1,13,5,15,1,2,1,3,8,15,1,4,2,0,2,14,1,6,16,0,1,2,
    1,13,46,15,1,14,6,15,1,8,13,0,1,9,1,11,16,0,1,1,1,13,4,15,1,13,1,2,5,0,1,9,
    5,15,1,9,1,1,3,0,1,1,1,12,8,15,1,4,3,0,1,4,5,15,1,9,12,0,1,5,10,15,1,2,
    2,0,1,7,10,15,1,6,7,0,1,10,2,15,1,12,1,11,1,15,1,11,4,0,1,8,1,15,1,2,5,0,
    1,7,1,15,1,13,1,3,22,0,1,6,1,15,1,5,35,0,1,12,1,5,20,0,1,1,1,11,1,15,14,14,
    1,9,25,0,1,8,11,15,1,13,1,14,4,15,1,14,1,8,1,4,1,12,55,15,1,8,2,1,1,4,1,9,
    9,15,1,12,1,5,1,1,14,0,1,7,2,15,1,12,1,6,1,14,1,6,9,0,1,9,1,15,1,4,11,0,
    1,12,1,15,1,11,15,0,1,9,1,5,12,0,1,9,3,15,1,14,1,2,200,0,1,2,1,5,1,10,3,12,
    1,9,1,11,1,13,7,12,1,5,15,0,3,1,1,2,1,1,4,0,1,8,1,13,1,7,2,0,1,2,1,12,
    2,11,1,12,1,7,1,1,1,0,1,5,4,15,1,9,1,2,1,1,2,0,1,8,1,12,1,2,4,0,1,2,
    1,7,1,13,6,15,1,14,1,10,1,7,1,8,1,10,1,9,1,5,1,1,2,0,1,3,3,15,1,13,26,12,
    1,13,2,12,1,13,1,10,1,4,2,0,1,1,1,4,1,12,11,13,1,9,1,2,1,4,1,7,1,9,1,11,
    1,13,1,14,1,7,1,1,14,0,2,1,19,0,1,2,2,11,7,12,1,11,1,10,1,8,3,7,1,9,1,12,
    10,13,1,14,2,13,2,14,1,13,15,14,28,15,1,14,1,2,1,0,1,1,1,13,6,15,1,14,1,2,6,0,
    1,2,1,12,5,15,1,3,1,1,8,15,1,6,2,0,1,11,1,15,1,9,17,0,1,5,53,15,1,6,13,0,
    1,9,1,10,17,0,1,5,5,15,1,8,5,0,1,6,5,15,1,12,1,1,4,0,1,8,8,15,1,3,3,0,
    1,3,1,13,4,15,1,10,12,0,1,3,10,15,1,2,2,0,1,1,1,10,9,15,1,6,7,0,1,4,1,14,
    2,15,1,14,1,15,1,9,4,0,1,9,1,14,1,1,5,0,1,7,1,15,1,12,1,3,22,0,1,1,1,13,
    1,8,34,0,2,9,1,1,21,0,1,3,1,12,14,14,1,15,1,8,23,0,1,7,8,15,1,14,1,11,1,10,
    1,5,1,6,1,14,3,15,1,11,2,3,1,14,57,15,1,12,1,4,1,0,1,3,11,15,1,11,1,3,13,0,
    1,6,2,15,1,12,1,6,1,14,1,4,9,0,1,9,1,15,1,4,11,0,1,12,1,15,1,11,15,0,1,6,
    1,4,13,0,1,12,3,15,1,10,197,0,1,2,1,5,1,9,1,13,1,14,1,11,1,8,1,6,1,4,1,0,
    1,2,1,8,6,12,1,11,1,12,1,7,1,1,9,0,1,2,2,3,1,5,1,8,1,9,1,11,1,12,1,10,
    1,1,3,0,1,4,1,11,1,12,1,2,1,0,1,1,1,10,4,11,1,3,1,0,1,1,1,14,3,15,1,14,
    1,8,1,7,1,3,1,7,1,11,1,1,3,0,1,2,1,8,1,14,10,15,1,12,1,4,1,0,1,3,1,15,
    1,10,1,1,2,0,1,13,3,15,25,12,2,13,2,12,1,9,3,0,1,3,1,9,1,14,10,13,1,14,2,13,
    1,5,3,0,1,2,1,7,1,11,1,14,1,10,1,1,34,0,1,1,1,8,1,13,4,12,1,9,1,8,1,5,
    1,2,1,1,1,2,1,4,1,10,2,13,1,12,16,13,17,14,26,15,1,11,1,1,2,0,1,10,6,15,1,13,
    1,2,6,0,1,1,1,10,5,15,1,4,1,1,1,14,7,15,1,10,2,0,1,6,1,15,1,11,18,0,1,8,
    51,15,1,13,1,2,13,0,1,7,1,9,17,0,1,1,1,12,5,15,1,3,4,0,1,2,6,15,1,3,4,0,
    1,4,8,15,1,5,3,0,1,2,1,11,4,15,1,12,1,1,11,0,1,1,10,15,1,2,3,0,1,1,1,13,
    8,15,1,7,8,0,1,10,3,15,1,14,1,6,4,0,2,11,1,1,5,0,1,7,1,15,1,11,1,2,23,0,
    1,9,1,11,1,1,32,0,1,4,1,11,1,1,23,0,1,4,1,13,13,14,2,15,1,7,21,0,1,7,7,15,
    1,13,1,9,1,4,2,0,1,4,1,14,2,15,1,13,1,7,1,0,1,5,61,15,2,8,6,15,1,10,1,9,
    1,12,4,15,1,7,1,1,5,0,1,1,1,2,4,3,1,6,1,14,1,15,1,12,1,6,1,14,1,4,9,0,
    1,10,1,15,1,2,11,0,1,12,1,15,1,11,15,0,1,2,1,4,1,1,12,0,1,4,1,14,2,15,1,13,
    1,2,194,0,1,4,1,7,1,13,1,12,1,9,1,8,1,5,1,2,6,0,1,7,1,11,1,13,1,11,3,12,
    1,11,1,13,1,9,1,3,5,0,2,4,1,5,1,9,1,12,1,13,1,12,1,11,2,12,1,11,1,12,1,9,
    1,1,3,0,1,6,1,12,1,9,2,0,1,5,1,12,2,11,1,12,1,7,1,1,1,0,1,12,3,15,1,11,
    1,0,1,5,1,11,1,15,1,3,2,0,1,2,1,7,1,13,14,15,1,8,1,1,1,3,1,15,1,10,2,0,
    1,7,3,15,1,14,26,12,1,13,1,10,1,1,1,0,1,1,1,5,15,13,1,14,1,11,1,2,4,0,1,1,
    1,8,1,13,1,9,35,0,1,4,1,13,4,12,1,7,1,0,1,1,1,3,1,6,1,12,1,14,2,13,2,12,
    13,13,21,14,25,15,1,6,3,0,1,6,6,15,1,12,1,1,7,0,1,8,5,15,1,5,1,1,1,13,7,15,
    1,13,1,1,1,0,1,3,1,15,1,13,1,2,17,0,1,1,1,13,50,15,1,7,14,0,1,3,1,4,18,0,
    1,6,5,15,1,10,4,0,1,2,1,14,5,15,1,6,4,0,1,2,1,13,7,15,1,7,3,0,1,1,1,10,
    4,15,1,12,13,0,1,13,9,15,1,4,4,0,1,5,1,14,7,15,1,8,8,0,1,3,1,14,2,15,1,13,
    1,2,3,0,1,1,1,13,1,7,6,0,1,7,1,15,1,10,1,1,23,0,1,5,1,12,1,2,31,0,1,2,
    1,9,1,5,25,0,1,5,14,14,1,15,1,14,1,5,19,0,1,5,6,15,1,14,1,9,1,3,3,0,1,4,
    1,14,2,15,1,11,1,3,1,0,1,7,63,15,1,14,5,15,1,11,2,0,1,1,1,6,1,10,1,14,2,15,
    1,9,1,3,1,0,1,2,1,5,1,8,1,11,1,13,1,14,2,15,2,14,2,15,1,13,1,10,1,15,1,4,
    9,0,1,10,1,14,12,0,1,12,1,15,1,9,1,0,1,2,2,3,3,4,1,3,1,2,1,1,4,0,1,1,
    1,0,1,5,1,2,13,0,1,8,3,15,1,9,192,0,1,4,1,7,1,9,1,8,1,7,1,3,11,0,1,3,
    1,8,2,12,2,11,4,12,1,5,1,1,1,0,1,5,1,9,1,11,1,12,1,13,9,11,1,13,1,9,1,1,
    2,0,1,2,1,10,1,11,1,5,1,0,1,3,5,11,1,2,1,0,1,9,3,15,1,13,1,3,1,0,1,3,
    1,14,1,10,1,2,1,5,1,12,17,15,1,11,1,1,1,7,1,15,1,5,1,0,1,1,3,15,1,14,22,12,
    1,13,2,12,1,13,1,9,1,2,1,0,1,3,1,9,12,13,4,14,1,12,1,14,1,7,1,1,5,0,1,5,
    1,11,1,8,34,0,1,1,1,9,5,12,1,6,1,9,2,13,5,12,8,13,2,14,5,13,1,14,1,13,19,14,
    24,15,1,4,3,0,1,3,6,15,1,10,1,1,7,0,1,6,5,15,1,6,1,0,1,11,7,15,1,14,1,1,
    1,0,1,1,1,13,1,15,1,8,1,1,17,0,1,4,49,15,1,12,1,1,34,0,1,2,1,14,5,15,1,4,
    3,0,1,1,1,11,5,15,1,11,1,1,4,0,1,8,7,15,1,9,4,0,1,7,4,15,1,12,1,2,12,0,
    1,13,9,15,1,3,4,0,1,1,1,9,7,15,1,8,9,0,1,10,2,15,1,12,1,1,3,0,1,4,1,13,
    1,4,6,0,1,7,1,15,1,10,1,1,24,0,1,12,1,3,31,0,2,7,1,1,7,0,1,3,2,5,2,6,
    5,5,1,4,1,1,7,0,1,6,8,14,7,15,1,14,1,3,17,0,1,6,6,15,1,11,1,4,2,0,1,1,
    1,0,1,4,1,13,2,15,1,10,1,2,1,1,1,9,69,15,1,13,1,1,5,0,1,6,1,9,1,14,1,15,
    1,13,1,7,1,12,14,15,1,11,1,7,1,5,1,1,6,0,1,10,1,14,12,0,1,12,1,15,1,12,1,9,
    1,12,1,13,1,14,2,15,2,14,1,12,1,10,1,7,1,6,1,4,3,0,1,4,1,2,13,0,1,1,1,13,
    2,15,1,13,1,2,190,0,1,4,1,7,1,6,1,1,13,0,1,1,2,0,1,8,7,12,1,13,1,9,1,6,
    1,8,1,6,1,3,1,4,1,6,1,11,1,12,8,11,1,12,1,8,1,1,1,0,1,1,1,5,1,11,1,10,
    1,1,1,2,1,8,1,12,2,11,1,12,1,5,1,0,1,4,4,15,1,8,1,1,1,0,1,8,1,15,1,12,
    18,15,1,14,1,15,1,11,1,2,2,13,2,0,1,12,3,15,1,13,1,11,23,12,1,9,1,1,1,0,1,5,
    1,12,1,13,1,12,9,13,1,15,1,11,2,6,1,8,1,15,2,13,1,14,1,5,6,0,1,2,1,10,1,6,
    34,0,1,6,1,13,1,11,3,12,2,13,5,12,1,13,2,12,4,13,2,14,1,11,1,8,1,4,1,9,1,14,
    1,13,1,14,1,13,3,14,1,13,14,14,27,15,1,3,3,0,1,1,1,14,5,15,1,8,8,0,1,6,5,15,
    1,8,1,0,1,8,8,15,1,2,2,0,1,8,1,15,1,10,1,1,18,0,1,9,47,15,1,14,1,5,18,0,
    1,2,1,4,1,6,10,7,1,5,1,3,3,0,1,6,5,15,1,12,4,0,1,7,6,15,1,2,4,0,1,5,
    7,15,1,11,4,0,1,5,4,15,1,13,1,3,12,0,1,12,9,15,1,4,5,0,1,2,1,12,6,15,1,10,
    9,0,1,3,1,14,1,15,1,9,4,0,1,7,1,13,1,2,6,0,1,7,1,15,1,9,25,0,1,11,1,4,
    31,0,1,3,1,2,5,0,1,1,1,6,1,7,1,12,1,14,8,15,1,13,1,10,1,7,1,6,1,4,1,1,
    4,0,1,6,1,15,1,14,2,15,1,14,10,15,1,13,1,2,15,0,1,5,5,15,1,14,1,7,1,1,4,0,
    1,3,1,13,1,15,1,14,1,6,1,1,1,2,1,10,69,15,1,14,1,4,8,0,1,6,1,13,20,15,1,11,
    1,7,1,6,1,1,1,0,1,1,1,0,1,11,1,13,9,0,1,2,1,7,1,9,1,14,14,15,1,14,1,9,
    1,6,2,0,1,1,14,0,1,4,3,15,1,8,190,0,1,3,20,0,1,6,1,11,1,13,4,12,1,11,2,13,
    1,6,4,0,1,3,1,9,9,11,1,12,1,7,3,0,1,7,1,11,1,6,1,0,1,4,4,11,1,10,2,1,
    1,14,3,15,1,10,1,1,1,0,1,5,23,15,1,8,1,9,1,15,1,5,1,0,1,6,3,15,1,14,22,12,
    1,13,1,9,1,1,1,2,1,8,1,13,1,12,11,13,1,8,1,2,3,0,1,8,1,14,2,13,1,11,1,1,
    6,0,1,1,1,9,1,4,33,0,1,3,1,10,14,12,1,13,2,14,1,11,1,7,1,6,1,1,1,0,1,5,
    1,10,4,13,1,14,1,13,13,14,17,15,1,14,11,15,1,12,1,2,3,0,1,1,1,11,5,15,1,8,8,0,
    1,4,1,14,4,15,1,10,1,0,1,4,8,15,1,5,2,0,1,3,1,15,1,12,1,1,18,0,1,1,1,12,
    46,15,1,12,15,0,1,4,1,7,1,8,1,10,1,12,1,14,11,15,1,14,1,12,1,10,1,9,2,7,1,14,
    5,15,1,6,3,0,1,5,6,15,1,7,4,0,1,3,1,13,6,15,1,13,4,0,1,4,1,14,3,15,1,13,
    1,1,12,0,1,11,9,15,1,4,6,0,1,3,1,13,5,15,1,11,10,0,1,13,1,15,1,9,4,0,1,9,
    1,10,7,0,1,7,1,15,1,9,25,0,1,7,1,6,36,0,1,1,1,7,1,11,1,14,2,15,1,14,1,13,
    8,14,3,15,1,13,1,10,1,7,1,5,1,2,2,0,1,7,15,15,1,12,1,2,13,0,1,5,5,15,1,12,
    1,4,5,0,1,2,1,13,1,15,1,14,1,5,1,0,1,1,1,9,70,15,1,14,1,7,1,1,6,0,1,1,
    1,9,1,14,18,15,1,14,4,15,1,11,1,5,2,0,2,13,7,0,1,3,1,8,1,12,20,15,1,10,1,5,
    16,0,1,11,2,15,1,11,2,1,200,0,1,2,1,6,3,7,1,6,1,3,1,1,2,0,1,4,1,10,1,13,
    3,12,1,11,2,12,1,11,1,8,1,3,1,0,1,1,1,0,1,1,1,8,2,12,8,11,1,6,2,0,1,1,
    2,10,1,3,1,1,1,9,4,11,1,4,1,0,1,12,3,15,1,12,1,0,1,4,1,12,7,15,1,10,1,8,
    1,6,3,4,1,9,10,15,1,8,1,13,1,12,1,0,1,2,4,15,1,13,20,12,1,13,1,10,1,1,1,3,
    1,11,11,13,1,14,1,11,1,4,6,0,1,7,2,13,1,14,1,6,7,0,1,1,1,7,1,3,33,0,1,6,
    1,13,11,12,1,13,1,14,1,12,1,8,1,4,1,2,2,0,1,5,1,10,5,13,2,14,1,13,11,14,31,15,
    1,14,1,2,4,0,1,7,5,15,1,8,8,0,1,3,1,12,4,15,1,11,1,0,1,2,8,15,1,8,2,0,
    1,1,1,12,1,14,1,6,19,0,1,4,46,15,1,8,13,0,1,6,1,10,1,13,21,15,2,14,5,15,1,13,
    1,1,2,0,1,3,6,15,1,14,5,0,1,9,6,15,1,14,4,0,1,2,1,12,3,15,1,13,1,1,12,0,
    1,9,9,15,1,2,7,0,1,7,5,15,1,11,9,0,1,3,1,14,1,15,1,12,4,0,1,11,1,6,7,0,
    1,8,1,15,1,8,25,0,1,1,1,7,1,1,34,0,1,6,1,11,2,14,1,13,16,14,2,15,1,14,1,11,
    1,8,1,5,1,0,1,7,15,15,1,12,1,1,11,0,1,5,1,14,4,15,1,10,1,2,5,0,1,1,1,12,
    1,15,1,14,1,4,1,0,1,1,1,8,24,15,2,14,46,15,1,14,1,4,5,0,1,4,1,12,26,15,1,14,
    1,10,1,3,1,13,1,11,5,0,1,1,1,8,1,13,23,15,1,14,1,8,15,0,1,3,2,15,1,13,1,5,
    1,1,199,0,1,6,1,11,2,12,1,13,2,12,1,11,1,9,1,6,1,2,1,0,1,1,1,8,1,13,3,12,
    1,11,1,12,1,11,1,12,1,11,1,4,3,0,1,1,1,7,1,12,9,11,1,5,2,0,1,3,1,12,1,7,
    1,0,1,5,1,12,3,11,1,9,1,0,1,9,3,15,1,14,1,9,1,13,5,15,1,13,1,8,1,3,1,1,
    5,0,1,1,1,3,1,8,1,14,7,15,1,13,1,14,1,15,1,3,1,0,1,12,3,15,1,14,19,12,1,13,
    1,9,1,1,1,5,1,11,1,13,3,12,8,13,1,8,1,2,8,0,1,7,1,14,2,13,1,1,7,0,1,1,
    1,3,1,1,32,0,1,3,1,11,9,12,1,13,1,14,1,10,1,4,1,2,1,1,2,0,1,3,1,9,1,13,
    1,14,6,13,2,14,1,13,8,14,34,15,1,6,4,0,1,3,5,15,1,7,9,0,1,10,4,15,1,13,1,0,
    1,2,8,15,1,11,3,0,1,4,1,15,1,9,20,0,1,8,44,15,1,14,1,3,11,0,1,4,1,11,1,14,
    31,15,1,8,2,0,1,2,1,13,6,15,1,3,4,0,1,6,7,15,1,3,4,0,1,9,3,15,1,14,1,1,
    12,0,1,8,9,15,1,2,7,0,1,5,1,14,4,15,1,11,9,0,1,8,2,15,1,14,1,3,3,0,1,10,
    1,4,7,0,1,8,1,15,1,7,25,0,1,1,1,9,1,1,32,0,1,3,1,10,1,13,1,14,1,13,21,14,
    2,15,1,13,1,11,1,9,1,13,15,15,1,10,1,1,9,0,1,4,1,14,4,15,1,7,1,1,6,0,1,10,
    1,15,1,14,1,3,1,0,1,1,1,8,25,15,2,13,47,15,1,13,1,1,3,0,1,4,1,13,13,15,1,11,
    1,8,1,12,1,15,2,14,1,11,1,8,1,11,1,14,6,15,1,13,1,14,1,7,4,0,1,3,1,12,27,15,
    1,10,15,0,1,10,1,15,1,14,1,9,1,2,197,0,1,2,1,10,1,12,1,13,5,12,4,11,1,8,1,4,
    1,0,1,7,5,12,3,11,1,12,1,7,4,0,1,6,2,12,8,11,1,3,2,0,1,8,1,11,2,3,5,11,
    1,3,1,5,10,15,1,13,1,1,11,0,1,2,1,8,9,15,1,8,1,0,1,7,4,15,1,13,17,12,1,13,
    1,9,1,0,1,7,8,12,4,13,1,11,1,4,11,0,1,9,1,13,1,14,1,6,42,0,1,2,1,10,9,12,
    1,9,1,3,1,1,4,0,1,7,1,12,8,13,1,14,1,13,1,14,1,13,7,14,35,15,1,7,4,0,1,2,
    1,13,4,15,1,6,9,0,1,8,4,15,1,14,1,0,1,1,1,12,7,15,1,14,3,0,1,1,1,12,1,14,
    1,3,19,0,1,7,44,15,1,13,11,0,1,7,1,14,33,15,1,14,1,6,1,0,1,1,1,9,6,15,1,9,
    4,0,1,3,1,13,6,15,1,5,4,0,1,6,3,15,1,14,1,1,12,0,1,8,8,15,1,14,1,2,7,0,
    1,4,1,13,4,15,1,14,1,1,8,0,1,12,1,15,1,10,1,15,1,7,2,0,1,4,1,8,1,1,7,0,
    1,8,1,15,1,6,26,0,1,6,1,1,31,0,1,7,1,12,1,14,2,13,1,14,1,13,2,14,1,13,20,14,
    1,15,2,14,16,15,1,8,8,0,1,3,1,13,4,15,1,6,7,0,1,8,2,15,1,5,2,0,1,7,20,15,
    1,11,5,15,2,12,48,15,1,10,2,0,1,4,1,14,11,15,1,12,1,6,1,2,1,1,1,0,1,10,1,15,
    1,14,1,15,1,6,1,0,1,1,1,2,1,5,1,11,6,15,1,13,1,4,2,0,1,5,1,14,12,15,1,14,
    1,13,2,12,1,10,2,11,1,12,1,13,1,14,7,15,1,11,14,0,1,3,2,15,1,10,1,2,196,0,1,3,
    2,12,1,11,1,10,1,8,1,10,4,12,1,11,3,12,1,11,1,9,1,5,1,6,1,11,3,12,3,11,2,12,
    1,10,1,2,3,0,1,6,1,12,9,11,2,0,1,2,1,11,1,8,1,1,1,8,1,12,3,11,1,8,1,1,
    1,14,10,15,1,3,11,0,2,1,1,11,8,15,1,13,1,0,1,3,4,15,1,13,17,12,1,10,1,3,1,9,
    1,13,7,12,4,13,1,7,1,1,12,0,1,6,3,13,1,1,41,0,1,5,8,12,1,11,1,5,5,0,1,3,
    1,11,13,13,7,14,36,15,1,12,1,1,4,0,1,8,4,15,1,7,9,0,1,6,4,15,1,14,2,0,1,6,
    7,15,1,14,1,3,3,0,1,5,1,15,1,6,11,0,2,1,2,0,1,3,1,6,1,5,1,10,45,15,1,12,
    5,0,2,1,3,0,1,10,10,15,2,14,2,13,4,12,2,13,1,14,15,15,1,14,1,5,1,0,1,7,6,15,
    1,14,5,0,1,9,6,15,1,8,4,0,1,5,3,15,1,14,1,1,12,0,1,8,8,15,1,12,1,1,7,0,
    1,1,1,12,5,15,1,9,7,0,1,1,2,14,1,1,1,14,1,10,2,0,1,7,1,9,7,0,1,1,1,9,
    1,15,1,6,26,0,1,2,30,0,1,1,1,9,1,14,1,13,1,14,4,13,2,14,2,13,21,14,18,15,1,7,
    1,2,5,0,1,2,1,12,4,15,1,5,7,0,1,7,2,15,1,4,2,0,1,5,20,15,1,11,1,7,5,15,
    1,11,1,12,49,15,1,6,1,4,1,14,10,15,1,10,1,4,1,1,4,0,1,10,3,15,1,4,4,0,1,1,
    1,10,6,15,1,14,1,7,1,3,1,14,10,15,1,13,1,8,1,5,1,2,9,1,1,4,1,7,1,12,5,15,
    1,5,13,0,1,1,1,10,1,15,1,8,196,0,1,3,1,11,1,7,1,1,4,0,1,3,1,9,4,12,1,11,
    2,12,2,11,2,10,1,12,1,11,2,12,6,11,1,5,3,0,1,6,9,11,1,9,2,0,1,5,1,12,1,3,
    1,4,1,12,4,11,1,0,1,11,5,15,1,7,1,10,3,15,1,9,5,0,1,1,1,4,1,10,1,13,2,14,
    1,15,1,13,1,11,9,15,1,6,1,1,1,13,4,15,16,12,1,9,1,3,1,11,11,12,1,10,1,4,8,0,
    1,2,1,0,1,1,1,5,1,10,1,14,2,13,2,14,1,11,1,8,1,4,38,0,1,1,1,8,6,12,1,9,
    1,11,2,12,1,5,3,0,1,7,15,13,5,14,39,15,1,2,4,0,1,4,4,15,1,7,9,0,1,2,1,13,
    4,15,1,4,1,0,1,3,8,15,1,5,4,0,1,6,1,14,1,3,13,0,1,3,1,14,48,15,1,10,9,0,
    1,11,6,15,1,14,1,13,1,11,1,8,1,5,1,2,6,0,1,1,1,2,1,6,1,13,16,15,1,11,1,1,
    1,5,7,15,1,5,4,0,1,6,6,15,1,11,4,0,1,1,1,11,3,15,1,1,12,0,1,9,8,15,1,6,
    9,0,1,11,5,15,1,14,1,2,6,0,1,6,1,15,1,11,1,0,1,8,1,13,1,1,1,0,1,9,1,7,
    7,0,1,1,1,10,1,15,1,6,56,0,1,2,1,10,1,14,5,13,1,14,1,13,27,14,17,15,1,6,4,0,
    1,1,1,11,4,15,1,4,7,0,1,5,1,14,1,15,1,6,2,0,1,2,21,15,1,3,1,9,5,15,1,9,
    1,10,42,15,2,11,16,15,1,11,1,1,7,0,1,10,3,15,1,1,5,0,1,4,1,14,7,15,1,14,8,15,
    1,14,1,15,1,13,1,1,15,0,1,2,1,10,3,15,1,13,14,0,1,3,1,15,1,8,195,0,1,4,1,9,
    1,1,9,0,1,8,1,10,1,12,1,13,1,12,8,11,1,12,1,13,4,11,2,12,1,8,1,1,2,0,1,6,
    1,11,1,12,1,13,1,12,5,11,1,10,2,1,1,9,1,8,1,3,1,9,4,11,1,6,1,8,4,15,1,5,
    1,0,1,9,3,15,1,12,2,0,1,1,1,3,1,9,18,15,1,11,1,0,1,9,4,15,1,13,14,12,1,9,
    1,4,1,12,1,13,8,12,1,13,1,12,1,7,8,0,1,1,1,3,1,8,1,12,7,13,1,14,4,13,1,12,
    1,9,1,3,2,1,32,0,1,2,1,9,4,12,1,8,1,2,1,0,1,1,1,8,1,11,1,13,1,9,1,3,
    1,10,17,13,3,14,40,15,1,6,4,0,1,3,4,15,1,7,10,0,1,10,4,15,1,6,2,0,1,8,7,15,
    1,9,5,0,1,8,1,11,1,2,12,0,1,6,49,15,1,8,8,0,1,9,4,15,1,14,1,12,1,7,1,2,
    9,0,1,1,1,3,1,11,20,15,1,14,1,10,1,13,6,15,1,11,4,0,1,3,1,12,5,15,1,13,5,0,
    1,7,3,15,1,2,12,0,1,10,7,15,1,13,1,2,9,0,1,10,6,15,1,11,6,0,1,12,1,15,1,5,
    1,0,1,2,1,14,1,5,1,0,1,5,1,3,7,0,1,2,1,12,1,15,1,4,55,0,1,4,1,12,7,13,
    29,14,18,15,1,7,3,0,1,9,3,15,1,14,1,4,7,0,1,2,1,12,1,15,1,7,2,0,1,1,1,14,
    20,15,1,9,1,0,1,12,5,15,1,8,1,10,42,15,1,14,1,6,1,7,13,15,1,14,1,5,8,0,1,1,
    1,11,2,15,1,13,1,1,6,0,1,8,14,15,1,13,1,6,1,4,1,15,1,12,1,0,14,1,3,0,1,1,
    1,11,1,14,1,15,1,5,13,0,1,1,1,12,1,10,195,0,1,3,13,0,1,5,2,10,2,11,1,12,6,11,
    1,13,1,14,1,12,6,11,1,3,2,0,1,7,1,11,1,13,1,14,6,11,1,8,1,1,1,2,1,12,1,5,
    1,6,1,12,4,11,5,15,1,6,1,0,1,9,4,15,2,3,1,12,3,15,1,14,2,13,1,14,14,15,1,4,
    1,3,5,15,13,12,1,10,1,6,1,13,10,12,1,10,1,4,5,0,1,1,1,2,1,3,1,8,1,13,1,14,
    7,13,1,14,5,13,5,14,1,10,1,3,1,2,1,1,29,0,1,3,1,11,2,12,1,13,1,5,6,0,1,8,
    1,13,1,14,16,13,4,14,41,15,1,13,1,1,3,0,1,2,1,13,3,15,1,7,10,0,1,8,4,15,1,7,
    2,0,1,2,1,12,6,15,1,12,6,0,1,5,1,8,1,2,12,0,1,12,48,15,1,7,7,0,1,6,1,14,
    3,15,1,11,1,4,10,0,1,1,1,4,1,11,31,15,1,14,1,2,4,0,1,8,5,15,1,14,5,0,1,4,
    1,14,2,15,1,4,12,0,1,10,7,15,1,7,10,0,1,9,6,15,1,14,1,4,4,0,1,2,1,14,1,15,
    2,0,1,1,1,10,1,9,10,0,1,2,2,13,1,3,54,0,1,4,1,14,6,13,1,14,1,15,3,13,1,14,
    2,15,24,14,18,15,1,6,1,0,1,7,3,15,1,14,1,4,8,0,1,10,1,15,1,9,1,1,1,0,1,3,
    1,11,20,15,1,14,1,1,1,0,1,13,5,15,1,8,1,10,43,15,1,13,1,2,1,5,1,14,10,15,1,11,
    1,2,9,0,1,1,1,11,2,15,1,11,1,1,6,0,1,3,1,13,11,15,1,14,1,9,2,2,1,7,1,15,
    1,13,1,10,1,12,1,13,9,15,1,14,1,13,1,12,1,9,1,7,1,5,1,3,1,2,1,8,1,15,1,11,
    1,1,13,0,1,5,1,8,211,0,1,3,1,7,1,9,1,11,1,12,6,11,1,13,1,14,1,12,5,11,1,12,
    1,7,1,1,1,0,1,7,1,11,1,13,1,14,6,11,1,7,1,0,1,6,1,10,1,6,1,10,2,11,2,10,
    1,14,4,15,1,9,1,0,1,7,4,15,1,14,2,15,1,12,1,11,1,7,1,3,2,2,1,3,1,7,1,11,
    1,14,11,15,1,10,1,2,5,15,1,13,11,12,1,11,1,8,2,13,7,12,1,13,1,11,1,7,5,0,1,2,
    1,4,1,8,1,12,1,14,10,13,1,14,3,13,5,14,3,13,1,14,1,15,1,11,1,6,1,3,1,1,26,0,
    1,4,1,11,2,12,1,11,1,1,5,0,1,2,1,7,18,13,2,14,1,13,43,15,1,1,3,0,1,1,1,10,
    1,15,1,14,1,15,1,8,1,1,9,0,1,4,1,14,3,15,1,10,3,0,1,3,1,13,6,15,1,8,1,2,
    5,0,1,1,1,4,1,1,10,0,1,2,1,13,48,15,1,6,7,0,1,11,2,15,1,14,1,7,11,0,1,5,
    1,11,34,15,1,6,4,0,1,6,5,15,1,14,1,3,4,0,1,1,1,11,2,15,1,4,12,0,1,12,6,15,
    1,13,1,2,10,0,1,9,7,15,1,11,1,1,3,0,1,7,1,15,1,10,3,0,1,4,1,11,10,0,1,3,
    1,14,1,12,1,2,53,0,1,6,1,14,5,13,1,14,1,15,1,13,1,9,1,2,1,3,1,5,1,7,1,10,
    1,11,1,12,1,14,2,15,21,14,17,15,1,14,1,9,3,15,1,13,1,4,8,0,1,7,1,15,1,10,1,1,
    2,0,1,7,21,15,1,7,1,2,1,0,1,14,5,15,1,7,1,9,44,15,1,12,1,0,1,4,1,14,8,15,
    1,8,11,0,1,1,1,11,2,15,1,8,8,0,1,7,11,15,1,10,1,9,1,14,24,15,1,12,1,14,1,13,
    2,3,1,1,226,0,1,1,1,6,1,8,1,11,1,12,5,11,1,13,1,15,1,13,1,11,1,10,3,11,1,12,
    1,9,1,3,1,1,1,7,1,11,1,14,1,13,6,11,1,6,1,2,1,11,2,9,1,11,3,10,1,12,4,15,
    1,11,1,1,1,5,1,14,3,15,1,14,1,10,1,7,1,1,8,0,1,4,1,11,10,15,1,13,1,4,1,10,
    4,15,1,14,11,12,1,11,10,12,1,10,1,4,3,0,1,2,1,4,1,7,1,13,2,14,16,13,6,14,1,13,
    2,14,1,13,1,14,2,15,1,9,1,2,25,0,1,5,1,11,1,12,1,13,1,7,5,0,1,4,1,11,1,13,
    4,12,13,13,3,14,44,15,1,5,4,0,1,7,1,15,1,14,1,15,1,12,1,3,10,0,1,12,3,15,1,12,
    4,0,1,3,1,12,6,15,1,13,1,7,1,4,15,0,1,1,1,11,49,15,1,4,6,0,1,2,1,13,1,15,
    1,12,1,4,10,0,1,2,1,9,36,15,1,12,4,0,1,1,1,11,5,15,1,6,5,0,1,9,2,15,1,5,
    12,0,1,12,6,15,1,7,11,0,1,8,8,15,1,6,1,0,1,1,1,0,1,11,1,15,1,3,3,0,1,2,
    1,9,1,3,9,0,1,3,1,15,1,10,1,1,52,0,1,4,1,14,7,13,1,11,1,7,7,0,1,3,1,7,
    1,9,1,11,1,14,2,15,19,14,20,15,1,13,1,3,8,0,1,5,1,15,1,12,1,2,2,0,1,4,21,15,
    1,13,1,2,1,0,1,1,6,15,1,7,1,8,45,15,2,7,7,15,1,14,1,7,12,0,1,1,1,11,2,15,
    1,4,8,0,1,1,1,12,35,15,2,14,5,15,1,11,1,6,1,3,1,2,1,5,1,4,5,3,1,2,2,1,
    216,0,1,5,1,8,1,10,1,12,4,11,1,12,1,15,1,14,7,11,1,6,1,1,1,6,1,14,1,15,1,14,
    6,11,2,5,4,11,2,10,1,12,4,15,1,14,1,3,1,2,1,14,3,15,1,12,13,0,1,9,10,15,1,11,
    1,7,5,15,19,12,1,13,1,12,1,7,2,0,1,1,1,3,1,5,1,10,1,13,1,14,11,13,3,14,3,13,
    1,12,1,11,2,10,3,9,1,10,1,11,1,13,3,15,1,14,1,13,1,15,1,12,1,3,24,0,1,3,2,12,
    1,13,1,5,4,0,1,5,5,12,2,13,1,12,6,13,1,14,1,12,1,11,4,13,1,14,45,15,1,10,4,0,
    1,5,4,15,1,4,10,0,1,9,3,15,1,13,5,0,1,1,1,12,7,15,1,11,1,7,1,3,3,0,1,1,
    9,0,1,6,50,15,1,4,6,0,1,4,1,14,1,12,1,2,10,0,1,3,1,11,37,15,1,14,1,4,4,0,
    1,7,5,15,1,9,5,0,1,9,2,15,1,6,12,0,1,14,5,15,1,12,1,2,11,0,1,7,8,15,1,11,
    1,2,1,0,1,2,1,14,1,9,5,0,1,6,1,8,9,0,1,4,1,15,1,5,49,0,2,1,1,2,1,6,
    1,14,4,13,1,14,2,13,1,11,2,4,2,1,8,0,1,1,1,5,1,8,1,10,1,13,18,14,20,15,1,6,
    8,0,1,2,2,13,1,3,1,0,1,1,1,2,1,13,21,15,1,7,2,0,1,3,6,15,1,5,1,7,33,15,
    2,14,10,15,1,14,8,15,1,7,1,0,1,1,11,0,1,1,1,11,2,15,1,2,7,0,1,1,1,0,1,5,
    1,14,19,15,1,14,1,11,2,9,1,10,1,11,3,10,1,11,1,12,2,13,11,15,1,14,1,11,1,13,5,14,
    1,13,1,12,2,10,1,8,1,6,3,5,1,3,211,0,1,1,1,3,1,6,1,11,1,12,3,11,1,13,2,15,
    1,13,5,11,1,12,1,7,1,2,1,8,1,14,1,15,1,13,1,10,2,11,1,10,1,11,1,10,1,5,1,8,
    1,12,3,11,2,10,1,14,4,15,1,7,1,10,4,15,1,12,1,1,13,0,1,9,9,15,1,14,1,13,5,15,
    1,13,18,12,1,10,1,5,1,1,1,2,1,5,1,8,1,12,2,13,1,12,11,13,1,11,1,10,1,9,1,8,
    3,6,1,4,1,3,1,2,2,1,2,0,1,1,1,3,1,5,1,6,1,8,1,11,1,14,1,15,2,14,1,12,
    1,4,23,0,1,4,2,12,1,13,1,4,2,0,1,1,1,7,5,12,1,13,3,12,4,13,1,14,1,12,2,9,
    1,11,2,13,1,14,7,15,6,14,34,15,1,13,4,0,1,3,1,13,3,15,1,11,10,0,1,4,1,14,2,15,
    1,14,1,1,3,0,1,1,1,0,1,8,6,15,1,14,2,15,1,12,1,8,1,5,2,1,8,0,1,2,1,13,
    50,15,1,4,6,0,1,7,1,13,1,3,10,0,1,3,1,12,39,15,1,9,4,0,1,2,1,13,4,15,1,12,
    5,0,1,5,1,14,1,15,1,7,11,0,1,4,6,15,1,7,12,0,1,6,1,14,8,15,1,7,1,0,1,9,
    1,12,6,0,1,4,1,8,9,0,1,6,1,11,1,1,45,0,1,2,1,4,1,6,1,7,2,9,1,11,9,13,
    1,11,1,10,3,9,1,8,2,7,1,5,1,6,1,5,2,4,1,3,1,2,1,1,1,6,1,12,17,14,21,15,
    1,11,1,6,7,0,1,11,1,15,1,6,3,0,1,10,13,15,1,13,7,15,1,13,1,2,2,0,1,4,6,15,
    1,5,1,8,33,15,1,14,1,13,18,15,1,14,1,7,13,0,1,1,1,11,1,15,1,12,1,1,8,0,1,1,
    1,6,1,14,19,15,1,14,1,10,1,7,1,3,1,1,3,0,2,1,1,2,1,3,1,4,1,5,1,6,1,8,
    1,10,1,12,1,14,21,15,1,14,1,12,214,0,1,2,1,4,1,9,2,12,1,11,1,13,2,15,1,13,1,11,
    1,10,3,11,1,12,1,9,1,5,1,9,2,15,1,12,2,10,2,11,1,12,1,10,1,7,1,10,1,11,1,10,
    3,11,1,12,5,15,1,12,1,14,3,15,1,13,1,1,13,0,1,1,1,12,15,15,1,14,18,12,1,9,1,8,
    2,10,1,12,2,13,1,12,6,13,1,12,3,13,1,12,1,5,2,3,18,0,1,2,1,4,1,7,1,12,2,15,
    1,13,1,5,22,0,1,3,1,11,1,12,1,13,1,3,1,0,1,2,1,9,1,13,10,12,1,13,1,14,1,13,
    1,8,1,6,1,9,1,11,2,13,1,14,5,15,9,14,6,15,1,14,28,15,1,2,4,0,1,9,4,15,1,4,
    10,0,1,12,2,15,1,14,1,3,5,0,1,4,1,14,10,15,1,12,1,2,9,0,1,8,50,15,1,14,1,1,
    6,0,1,7,1,5,10,0,1,3,1,13,9,15,1,13,1,11,1,9,1,7,1,5,1,14,25,15,1,12,1,1,
    4,0,1,6,4,15,1,13,5,0,1,1,1,12,1,15,1,9,11,0,1,7,5,15,1,12,1,2,12,0,1,4,
    1,14,2,15,1,12,1,8,4,15,1,13,1,2,1,6,1,4,6,0,1,1,1,4,1,3,8,0,1,3,1,2,
    43,0,1,1,1,6,1,8,1,11,1,13,6,14,9,13,5,14,2,15,3,14,3,13,2,12,2,13,16,14,24,15,
    1,10,1,5,4,0,1,9,1,15,1,9,1,0,1,1,1,0,1,6,1,14,12,15,1,12,1,11,7,15,1,7,
    3,0,1,5,6,15,1,5,1,8,5,15,1,13,48,15,1,14,1,4,12,0,1,2,1,11,1,15,1,9,7,0,
    1,2,1,7,1,11,17,15,1,14,6,15,1,13,1,11,1,7,1,3,9,0,1,1,1,2,1,4,1,6,1,13,
    21,15,211,0,1,4,2,6,1,5,1,4,1,2,1,3,1,8,2,12,1,13,2,15,1,14,1,11,1,10,3,11,
    1,12,1,10,1,7,1,12,2,15,1,11,1,10,1,11,2,10,1,11,1,10,3,11,1,10,1,11,1,10,1,12,
    4,15,1,13,1,2,1,12,3,15,1,14,1,1,14,0,1,4,1,13,15,15,19,12,2,13,5,12,1,13,1,12,
    8,13,1,12,1,9,1,8,1,9,1,8,2,7,2,8,1,7,2,8,2,7,1,8,1,9,1,7,1,6,1,5,
    1,4,1,3,4,0,1,2,1,5,1,10,1,15,1,14,1,8,21,0,1,2,1,10,1,12,1,13,2,2,1,9,
    1,13,6,12,3,13,2,12,1,14,1,9,1,3,1,7,1,11,2,13,1,12,1,14,3,15,12,14,5,15,2,14,
    28,15,1,7,4,0,1,7,4,15,1,13,10,0,1,10,3,15,1,7,6,0,1,11,3,15,1,14,1,8,1,9,
    1,11,1,9,1,6,1,4,1,3,9,0,1,4,1,14,50,15,1,14,7,0,1,1,10,0,1,4,1,13,6,15,
    1,14,1,12,1,8,1,4,1,3,1,2,2,1,1,9,26,15,1,14,1,5,4,0,1,1,1,11,3,15,1,14,
    1,3,5,0,1,11,1,15,1,10,11,0,1,12,5,15,1,7,13,0,1,3,1,13,2,15,1,9,1,1,1,12,
    4,15,1,8,1,1,8,0,1,4,1,5,51,0,1,3,1,7,1,10,1,13,1,14,15,13,1,14,5,13,2,14,
    2,13,6,14,1,15,16,14,27,15,1,14,1,11,1,5,1,0,1,6,1,15,1,12,1,1,2,0,1,3,1,13,
    13,15,1,4,1,13,6,15,1,12,1,2,3,0,1,6,6,15,1,4,1,8,4,15,1,14,1,9,31,15,1,14,
    13,15,1,10,1,8,2,15,1,13,1,3,11,0,1,3,1,12,1,15,1,6,5,0,1,3,1,9,1,12,19,15,
    1,10,1,8,1,10,1,14,6,15,1,13,1,11,1,7,1,2,3,0,1,1,6,0,1,4,21,15,195,0,1,6,
    1,11,5,9,1,6,1,4,1,1,4,0,1,4,1,9,1,11,2,10,2,11,1,9,1,8,1,7,1,5,1,7,
    1,10,1,14,3,15,1,12,6,11,1,12,3,15,1,12,1,10,6,11,2,10,1,12,1,13,5,15,1,14,1,1,
    1,10,3,15,1,13,1,1,15,0,1,8,15,15,1,13,1,11,19,12,1,13,3,12,1,13,1,12,10,13,4,14,
    5,13,2,14,2,13,1,15,1,14,3,13,1,12,1,11,2,10,1,5,3,0,1,1,1,5,1,12,1,15,1,10,
    1,1,19,0,1,1,1,9,1,13,1,11,1,5,1,8,1,11,9,12,2,13,1,11,2,2,1,8,1,12,1,14,
    2,13,1,14,2,15,2,14,3,13,9,14,5,15,2,14,28,15,1,12,4,0,1,2,1,12,4,15,1,8,9,0,
    1,3,1,14,2,15,1,10,6,0,1,10,4,15,1,8,3,1,12,0,1,10,51,15,1,13,17,0,1,3,1,14,
    5,15,1,13,1,7,1,3,1,2,5,0,1,10,28,15,1,9,5,0,1,3,1,14,2,15,1,14,1,6,5,0,
    1,9,1,15,1,11,11,0,1,14,4,15,1,12,1,2,13,0,1,2,1,13,2,15,1,7,1,0,1,3,4,15,
    1,14,1,3,8,0,2,2,49,0,1,3,1,9,1,12,1,13,1,14,23,13,1,14,2,13,2,14,2,13,20,14,
    29,15,1,14,1,8,1,14,1,13,1,2,3,0,1,9,13,15,1,5,1,7,7,15,1,7,4,0,1,7,6,15,
    1,4,1,8,4,15,1,14,1,5,30,15,1,14,1,3,1,11,11,15,1,13,2,1,1,10,2,15,1,10,1,1,
    10,0,1,4,1,14,1,15,1,3,3,0,1,3,1,10,1,13,21,15,1,13,1,12,1,9,1,4,1,2,1,7,
    1,11,1,14,5,15,1,13,1,11,1,6,1,1,8,0,1,9,20,15,195,0,1,2,1,3,1,11,4,13,1,12,
    1,11,1,10,1,9,1,7,1,2,1,7,3,11,3,10,1,11,2,12,1,11,1,10,1,9,1,7,1,8,1,12,
    3,15,1,14,1,12,1,11,1,10,3,11,1,14,3,15,1,12,4,10,1,11,2,13,1,14,8,15,1,3,1,10,
    3,15,1,13,1,1,15,0,1,1,1,11,14,15,1,14,1,11,24,12,19,13,1,14,2,13,9,14,2,15,1,13,
    1,11,1,4,3,0,1,1,1,5,1,13,1,12,1,1,19,0,1,8,1,13,2,11,12,12,1,6,1,1,1,5,
    1,11,1,14,3,13,1,14,2,15,1,14,5,13,1,14,1,13,6,14,5,15,4,14,27,15,1,13,1,2,4,0,
    1,6,2,15,1,14,2,15,1,4,9,0,1,12,2,15,1,12,6,0,1,3,1,14,3,15,1,11,14,0,1,5,
    1,14,51,15,1,11,16,0,1,4,1,14,4,15,1,13,1,5,1,2,7,0,1,11,29,15,1,13,1,3,5,0,
    1,8,3,15,1,9,5,0,1,5,1,14,1,13,10,0,1,3,1,14,4,15,1,7,14,0,1,1,1,12,2,15,
    1,6,2,0,1,5,4,15,1,10,1,3,56,0,1,1,1,8,1,12,26,13,2,14,2,13,1,14,2,13,18,14,
    1,15,1,14,33,15,1,4,3,0,1,5,13,15,1,11,1,1,1,13,6,15,1,12,1,2,4,0,1,8,6,15,
    1,3,1,8,4,15,1,14,1,3,1,14,17,15,1,14,1,9,1,14,9,15,1,10,1,0,1,1,1,11,10,15,
    1,2,2,0,1,2,1,11,2,15,1,5,10,0,1,5,1,15,1,14,1,2,1,0,1,2,1,10,1,14,26,15,
    1,13,1,11,1,7,2,1,1,2,1,5,1,12,1,14,4,15,1,13,1,10,1,2,6,0,1,3,20,15,197,0,
    1,1,1,11,4,12,3,11,1,10,1,9,1,12,1,13,1,8,3,1,1,7,1,10,8,11,1,13,4,15,1,12,
    1,10,3,11,1,10,4,15,1,14,2,15,1,14,12,15,1,5,1,10,3,15,1,14,1,4,16,0,1,5,1,14,
    14,15,27,12,2,13,1,12,15,13,2,14,3,13,8,14,1,13,2,14,1,8,4,0,1,1,1,7,1,13,1,2,
    18,0,1,7,1,13,12,12,1,10,1,2,1,0,1,9,1,12,5,13,2,15,1,14,6,13,1,14,1,13,1,14,
    1,13,4,14,5,15,4,14,28,15,1,7,4,0,1,1,1,11,2,15,1,6,2,14,1,2,8,0,1,8,2,15,
    1,13,7,0,1,12,3,15,1,13,1,2,12,0,1,1,1,10,7,15,1,7,1,4,43,15,1,10,15,0,1,3,
    1,14,3,15,1,14,1,5,1,1,5,0,2,1,1,0,1,11,31,15,1,7,6,0,1,13,2,15,1,11,5,0,
    1,1,1,13,1,14,10,0,1,9,4,15,1,12,16,0,1,12,2,15,1,5,3,0,1,9,4,15,1,6,54,0,
    1,1,1,8,1,12,8,13,1,10,1,8,1,12,6,13,1,12,1,5,3,6,1,9,1,10,2,9,2,8,1,13,
    1,14,1,13,1,14,2,13,1,14,1,13,18,14,34,15,4,14,13,15,1,14,1,3,1,5,7,15,1,7,5,0,
    1,8,5,15,1,14,1,3,1,8,4,15,1,13,1,1,1,12,18,15,1,2,1,12,9,15,1,14,1,2,1,0,
    1,1,1,10,9,15,1,4,3,0,1,3,1,14,1,15,1,10,1,1,9,0,1,5,1,15,1,11,1,0,1,8,
    1,14,31,15,1,14,1,11,1,3,1,0,3,1,1,7,1,14,3,15,1,14,1,13,1,5,1,4,4,0,1,9,
    19,15,200,0,1,6,1,10,9,11,2,10,1,8,1,4,1,1,1,4,3,10,4,11,1,10,1,13,4,15,1,12,
    2,10,2,11,1,13,19,15,2,9,3,15,1,14,1,5,17,0,1,10,14,15,1,14,22,12,1,13,2,12,3,13,
    1,12,13,13,1,14,12,13,6,14,1,8,1,2,4,0,1,1,1,9,1,5,17,0,1,5,1,13,11,12,1,4,
    2,0,1,10,6,13,2,15,11,13,4,14,5,15,5,14,28,15,1,11,5,0,1,6,1,14,1,15,1,9,1,1,
    1,14,1,13,1,2,7,0,1,2,2,15,1,13,1,1,6,0,1,6,4,15,1,7,12,0,1,5,6,15,1,13,
    1,3,1,0,1,1,1,12,42,15,1,9,14,0,1,2,1,13,3,15,1,8,1,1,8,0,1,1,1,10,32,15,
    1,11,1,1,5,0,1,5,2,15,1,12,1,1,5,0,1,12,1,15,10,0,1,12,4,15,1,7,16,0,1,11,
    2,15,1,4,3,0,1,3,1,13,3,15,1,14,1,2,50,0,1,1,1,4,1,7,6,13,1,12,1,11,1,7,
    1,2,2,0,1,7,1,14,5,13,1,12,1,2,6,0,1,3,1,1,1,4,1,12,1,13,1,14,1,13,2,14,
    2,13,18,14,52,15,1,7,1,0,1,11,6,15,1,12,1,2,5,0,1,8,5,15,1,13,1,2,1,8,4,15,
    1,13,1,0,1,10,18,15,1,6,1,4,10,15,1,8,2,0,1,1,1,14,8,15,1,13,4,0,1,5,2,15,
    1,5,9,0,1,7,1,15,1,10,1,12,36,15,1,14,1,8,1,2,3,0,1,1,1,7,1,13,3,15,1,14,
    1,7,1,1,2,0,1,4,1,14,18,15,202,0,1,6,1,10,10,11,3,10,1,11,1,10,6,11,1,10,1,13,
    4,15,1,13,1,10,3,11,19,15,1,13,1,10,1,14,3,15,1,8,8,0,1,1,8,0,1,3,1,14,14,15,
    1,13,8,12,2,13,5,14,1,13,7,12,16,13,2,14,2,13,1,10,2,8,2,7,3,5,1,6,1,8,1,11,
    1,13,5,14,1,13,1,5,6,0,1,4,1,2,16,0,1,8,1,13,9,12,1,9,1,1,1,0,1,3,1,11,
    1,13,1,12,4,13,2,14,13,13,3,14,4,15,6,14,28,15,1,14,1,3,5,0,1,10,1,15,1,14,2,0,
    1,11,1,13,1,3,7,0,1,11,1,15,1,14,1,6,1,1,6,0,1,12,3,15,1,10,11,0,1,2,1,12,
    5,15,1,14,1,1,3,0,1,4,42,15,1,9,13,0,1,1,1,12,2,15,1,12,1,3,9,0,1,2,1,11,
    34,15,1,6,6,0,1,10,1,15,1,13,1,3,5,0,1,11,1,15,1,3,8,0,1,1,1,13,3,15,1,13,
    1,1,16,0,1,11,2,15,1,4,4,0,1,5,4,15,1,8,49,0,1,1,1,5,1,12,4,13,1,12,1,9,
    1,2,5,0,1,5,1,14,5,13,1,11,1,2,5,0,2,1,1,4,1,10,2,13,1,14,2,13,2,14,1,13,
    18,14,52,15,1,10,1,3,1,5,1,13,6,15,1,8,5,0,1,1,1,9,5,15,1,12,1,1,1,8,4,15,
    1,12,1,0,1,8,18,15,1,13,1,0,1,9,9,15,1,14,1,1,1,0,1,6,10,15,1,9,4,0,1,8,
    1,15,1,11,1,1,8,0,1,7,41,15,1,14,1,12,1,5,1,1,1,2,2,0,1,3,1,10,1,14,2,15,
    1,14,1,7,1,1,1,2,1,7,18,15,204,0,1,4,1,8,1,9,1,10,8,11,1,10,3,11,2,10,5,11,
    1,14,4,15,1,14,1,11,1,10,1,11,1,12,19,15,1,9,1,14,3,15,1,8,6,0,1,4,1,9,1,11,
    1,6,1,2,7,0,1,10,18,15,2,13,1,14,10,15,1,14,6,12,1,13,1,12,2,14,3,13,2,12,2,10,
    1,7,1,6,1,12,4,13,1,14,1,13,1,11,1,2,9,0,1,4,1,10,1,13,1,15,2,14,1,15,1,11,
    1,1,22,0,1,5,1,13,7,12,1,13,1,11,1,4,2,0,1,5,1,12,1,14,3,13,1,12,2,13,1,14,
    12,13,1,14,3,13,1,14,4,15,6,14,29,15,1,9,5,0,1,4,1,14,1,15,1,6,2,0,1,8,1,11,
    1,2,6,0,1,5,2,15,1,9,7,0,1,5,3,15,1,12,1,1,10,0,1,6,5,15,1,11,1,2,1,1,
    3,0,1,2,1,12,41,15,1,7,4,0,1,4,1,5,2,0,1,1,4,0,1,9,2,15,1,9,1,1,9,0,
    1,1,1,11,35,15,1,11,1,1,1,0,1,2,4,0,1,14,1,15,1,7,5,0,1,7,1,15,1,4,8,0,
    1,7,4,15,1,5,17,0,1,10,2,15,1,2,4,0,1,1,1,10,4,15,1,1,46,0,1,1,1,5,1,11,
    2,14,1,13,1,12,1,10,1,6,7,0,1,3,5,13,1,14,1,11,1,3,2,0,1,1,1,2,1,4,1,8,
    1,11,1,13,1,14,6,13,21,14,52,15,1,10,1,2,1,9,6,15,1,13,1,2,6,0,1,9,5,15,1,12,
    1,0,1,9,4,15,1,10,1,0,1,6,19,15,1,3,1,0,1,14,9,15,1,5,1,1,1,14,11,15,1,4,
    3,0,1,2,1,12,1,15,1,5,7,0,1,4,1,13,6,15,1,14,1,10,1,7,1,14,26,15,1,14,1,13,
    6,15,1,13,1,8,1,3,1,1,2,0,1,2,1,10,1,14,2,15,1,13,1,4,1,3,1,13,17,15,206,0,
    1,1,1,5,1,9,6,11,1,10,1,11,1,10,10,11,1,14,5,15,1,11,1,10,1,11,1,14,18,15,1,9,
    1,14,3,15,1,10,4,0,1,1,1,8,4,15,1,13,1,5,6,0,1,3,1,14,15,15,2,14,13,15,1,14,
    4,12,1,13,1,14,1,13,2,12,1,10,1,9,1,6,1,5,1,3,1,2,4,0,1,2,1,9,7,13,1,2,
    10,0,1,3,1,10,4,14,1,6,21,0,1,3,8,12,1,13,1,9,1,3,2,0,1,6,3,13,3,12,19,13,
    1,14,4,15,7,14,29,15,1,12,6,0,1,10,1,15,1,12,3,0,1,3,1,4,7,0,1,12,1,15,1,11,
    8,0,1,13,2,15,1,14,1,6,9,0,1,1,1,12,4,15,1,10,7,0,1,6,41,15,1,7,3,0,1,2,
    1,14,1,9,6,0,1,6,1,15,1,14,1,6,10,0,1,1,1,9,37,15,1,5,6,0,1,5,1,15,1,9,
    5,0,1,3,1,15,1,6,8,0,1,10,3,15,1,11,18,0,1,10,1,15,1,14,6,0,1,5,1,14,3,15,
    1,6,44,0,1,1,1,3,1,10,3,14,1,12,1,8,1,4,8,0,1,2,1,10,5,13,1,12,1,2,1,0,
    1,1,1,3,1,8,1,13,1,14,3,13,1,14,2,13,4,14,1,13,19,14,62,15,1,9,6,0,1,1,1,8,
    5,15,1,10,1,0,1,9,4,15,1,8,1,0,1,3,19,15,1,9,1,0,1,5,9,15,1,11,1,9,12,15,
    1,12,1,1,3,0,1,6,1,15,1,13,1,1,5,0,1,6,1,14,5,15,1,13,1,10,1,4,1,0,1,4,
    27,15,1,14,2,9,1,13,7,15,1,12,1,8,1,4,1,2,1,0,1,3,1,11,3,15,1,8,1,9,17,15,
    208,0,1,1,1,5,1,8,1,10,1,12,1,11,1,10,8,11,1,10,5,11,6,15,1,13,2,11,18,15,1,13,
    4,15,1,10,1,0,1,1,1,0,1,1,1,9,4,15,1,14,2,15,1,6,5,0,1,1,1,11,30,15,1,14,
    3,12,1,11,1,10,1,7,1,6,1,5,1,3,1,1,11,0,1,7,1,13,1,14,4,13,1,11,1,1,11,0,
    1,8,2,14,1,15,1,11,1,1,20,0,1,8,1,13,7,12,1,7,1,1,2,0,1,6,1,13,4,12,2,13,
    1,12,17,13,2,14,3,15,9,14,28,15,1,14,1,5,5,0,1,3,1,14,1,15,1,2,11,0,1,4,1,15,
    1,12,8,0,1,5,3,15,1,9,9,0,1,5,4,15,1,12,1,1,7,0,1,1,1,10,40,15,1,6,3,0,
    1,10,1,15,1,7,5,0,1,3,1,15,1,14,1,5,10,0,1,1,1,10,38,15,1,11,1,1,5,0,1,1,
    2,11,5,0,1,1,1,13,1,9,8,0,1,11,3,15,1,4,18,0,1,9,1,15,1,13,1,1,6,0,1,9,
    3,15,1,13,43,0,1,3,1,8,3,14,1,11,1,7,1,2,10,0,1,7,1,14,3,13,1,14,1,11,1,2,
    1,1,1,4,1,8,1,13,1,14,10,13,22,14,61,15,1,13,1,2,7,0,1,7,5,15,1,10,1,0,1,9,
    4,15,1,5,1,0,1,3,19,15,1,14,2,0,1,11,15,15,1,14,7,15,1,8,3,0,1,2,1,11,1,15,
    1,5,3,0,1,2,1,9,6,15,1,10,1,4,2,0,1,1,1,9,29,15,1,6,1,3,1,7,1,12,8,15,
    1,12,1,8,1,3,1,0,1,5,1,12,20,15,210,0,1,1,1,2,1,6,2,11,2,10,5,11,1,10,1,11,
    3,10,3,11,1,14,5,15,1,14,1,11,1,13,22,15,1,11,2,0,1,1,1,10,6,15,1,14,1,12,1,15,
    1,7,5,0,1,4,30,15,1,13,1,12,1,11,1,7,1,4,18,0,1,5,1,12,4,13,1,14,1,8,12,0,
    1,7,3,14,1,4,19,0,1,4,7,12,1,11,1,5,3,0,1,5,2,13,2,12,23,13,1,14,3,15,1,13,
    8,14,29,15,1,10,6,0,1,8,1,15,1,10,12,0,1,8,1,14,1,3,8,0,1,9,2,15,1,12,1,2,
    8,0,1,13,3,15,1,13,1,3,9,0,1,5,40,15,1,6,2,0,1,6,2,15,1,7,4,0,1,1,1,13,
    1,14,1,5,11,0,1,10,40,15,1,7,6,0,1,3,1,11,1,2,5,0,1,11,1,10,7,0,1,5,1,14,
    2,15,1,11,19,0,1,9,1,15,1,12,7,0,1,2,1,12,3,15,1,3,40,0,1,2,1,7,1,12,1,15,
    1,13,1,10,1,7,1,2,11,0,1,4,1,14,3,13,1,14,1,10,1,1,1,3,1,9,2,14,16,13,17,14,
    12,15,4,14,26,15,2,14,18,15,1,13,1,3,7,0,1,6,5,15,1,9,1,0,1,9,4,15,1,2,1,0,
    1,3,20,15,1,5,1,0,1,3,15,15,1,6,1,7,6,15,1,14,1,4,1,0,1,1,1,0,1,7,2,14,
    1,2,1,0,1,4,1,11,5,15,1,11,1,6,4,0,1,2,1,13,30,15,1,10,2,1,1,6,1,10,9,15,
    1,10,1,5,1,4,1,9,1,14,18,15,211,0,1,8,1,4,2,3,1,9,1,11,3,10,3,11,2,10,1,11,
    1,10,2,11,1,10,1,11,1,14,5,15,1,14,1,13,22,15,1,12,1,0,1,1,1,9,6,15,1,7,1,4,
    1,2,1,8,1,15,1,6,4,0,1,1,1,12,28,15,1,14,2,12,1,11,1,8,1,7,2,5,1,4,1,1,
    15,0,1,3,1,11,2,13,2,14,1,13,1,5,12,0,1,7,2,14,1,6,18,0,1,1,1,9,7,12,1,4,
    3,0,1,3,8,12,1,13,1,12,18,13,3,15,2,13,8,14,29,15,1,13,1,2,5,0,1,1,2,14,1,2,
    11,0,1,1,1,14,1,7,8,0,1,2,1,13,1,15,1,14,1,6,3,0,1,1,3,0,1,5,3,15,1,14,
    1,6,10,0,1,5,1,14,39,15,1,7,1,0,1,2,1,14,1,15,1,14,1,5,4,0,1,10,1,15,1,4,
    10,0,1,1,1,10,41,15,1,13,1,4,6,0,2,5,5,0,1,9,1,12,7,0,1,8,3,15,1,3,19,0,
    1,8,1,15,1,11,8,0,1,5,1,14,2,15,1,11,39,0,1,6,1,10,1,15,1,14,1,10,1,6,1,2,
    12,0,1,1,1,12,3,13,1,14,1,9,1,0,1,5,1,13,1,14,17,13,33,14,27,15,1,12,1,5,1,10,
    18,15,1,14,1,9,1,4,5,0,1,5,5,15,1,9,1,0,1,9,3,15,1,14,1,1,1,0,1,2,1,13,
    19,15,1,12,1,0,1,3,14,15,1,11,1,1,1,0,1,8,6,15,1,10,1,0,1,1,1,0,1,2,1,13,
    1,15,1,8,1,7,1,14,4,15,1,14,1,7,1,1,5,0,1,2,32,15,1,12,1,4,1,0,1,1,1,5,
    1,9,9,15,1,12,1,9,1,13,18,15,211,0,1,7,1,5,1,10,1,8,1,6,1,4,1,8,2,12,4,11,
    2,10,1,11,1,10,2,11,1,10,1,11,1,14,28,15,1,12,1,0,1,8,6,15,1,5,4,0,1,6,1,13,
    1,5,4,0,1,7,28,15,1,13,2,12,5,13,1,11,1,9,2,8,1,6,1,5,1,3,1,1,10,0,1,2,
    1,11,3,13,1,14,1,12,1,3,12,0,1,8,1,15,1,11,1,2,17,0,1,2,8,12,4,0,1,10,5,12,
    1,10,1,11,1,13,1,12,18,13,1,14,3,15,3,13,7,14,30,15,1,7,6,0,1,4,1,15,1,11,1,2,
    10,0,1,1,1,7,1,10,9,0,1,5,2,15,1,9,3,0,1,1,2,0,1,2,1,14,3,15,1,10,1,1,
    10,0,1,3,1,13,39,15,1,6,1,0,1,10,2,15,1,10,1,1,3,0,1,7,1,15,1,5,11,0,1,11,
    43,15,1,13,1,3,5,0,1,1,1,2,5,0,1,4,1,13,7,0,1,11,2,15,1,9,20,0,1,9,1,15,
    1,9,9,0,1,11,2,15,1,14,1,2,36,0,1,4,1,9,2,14,1,9,1,5,1,2,14,0,1,8,1,14,
    3,13,1,8,1,1,1,4,19,13,33,14,28,15,1,8,1,0,1,2,1,12,19,15,1,14,1,10,1,4,3,0,
    1,4,5,15,1,8,1,0,1,9,3,15,1,13,2,0,1,1,1,10,20,15,1,1,1,6,13,15,1,14,1,5,
    3,0,1,8,5,15,1,12,1,1,3,0,1,9,6,15,1,13,1,7,1,4,7,0,1,3,33,15,1,14,1,7,
    3,0,1,4,1,8,1,13,8,15,1,14,18,15,213,0,1,6,1,8,1,14,1,11,1,10,2,9,1,12,1,11,
    1,9,2,10,4,11,3,10,1,11,28,15,1,12,1,6,1,14,5,15,1,5,6,0,1,3,1,9,1,3,3,0,
    1,1,1,14,26,15,1,14,4,12,1,13,1,12,3,13,3,14,2,13,1,11,1,10,2,9,1,7,1,6,1,1,
    6,0,1,2,1,11,2,13,1,14,1,15,1,9,12,0,1,1,1,11,1,14,1,4,16,0,1,2,1,7,1,11,
    5,12,2,11,1,5,2,0,1,7,1,13,3,12,1,13,1,8,1,5,1,12,2,13,1,12,17,13,1,14,2,15,
    5,13,6,14,30,15,1,11,1,1,6,0,1,12,1,14,1,3,12,0,1,3,10,0,1,7,1,15,1,12,1,2,
    5,0,1,9,3,15,1,13,1,2,11,0,1,2,1,12,39,15,1,5,1,6,2,15,1,14,1,7,1,0,1,1,
    1,0,1,4,1,15,1,9,10,0,1,1,1,10,45,15,1,13,1,9,1,3,10,0,1,2,1,13,1,1,5,0,
    1,4,1,14,2,15,1,2,20,0,1,8,1,15,1,8,9,0,1,3,1,14,2,15,1,8,34,0,1,2,1,9,
    1,13,1,15,1,10,1,4,1,1,15,0,1,3,4,13,1,8,1,2,1,0,1,10,1,14,18,13,32,14,29,15,
    1,6,2,0,1,11,21,15,1,14,1,9,1,2,1,0,1,3,5,15,1,8,1,0,1,7,1,14,2,15,1,12,
    3,0,1,7,3,15,1,13,1,14,15,15,1,8,1,9,1,12,1,6,11,15,1,10,1,1,3,0,1,1,1,8,
    4,15,1,14,1,4,1,0,1,1,1,0,1,8,5,15,1,12,1,3,9,0,1,8,35,15,1,8,1,1,3,0,
    1,3,1,6,1,13,25,15,215,0,1,4,1,9,1,15,2,13,3,14,1,12,5,10,1,11,3,10,1,12,28,15,
    1,14,5,15,1,7,8,0,2,1,4,0,1,9,26,15,1,13,4,12,2,13,1,12,3,13,1,12,4,13,3,14,
    2,13,1,11,1,9,1,6,5,0,1,2,1,12,1,13,3,14,1,6,12,0,1,6,1,15,1,6,16,0,1,4,
    6,12,1,5,1,2,1,10,1,12,1,0,1,3,1,13,3,12,1,13,1,6,1,0,1,9,2,13,1,12,18,13,
    2,15,1,14,3,13,3,14,1,13,5,14,30,15,1,6,6,0,1,3,1,15,1,8,24,0,1,10,1,15,1,5,
    4,0,1,2,3,15,1,14,1,6,9,0,1,2,1,6,2,0,1,10,39,15,1,6,1,13,2,15,1,13,1,4,
    2,0,1,1,2,12,1,1,9,0,1,1,1,10,48,15,1,13,1,11,1,6,9,0,1,12,1,2,5,0,1,7,
    2,15,1,8,21,0,1,7,1,15,1,5,10,0,1,11,2,15,1,12,33,0,1,7,1,12,1,15,1,10,1,4,
    1,1,17,0,1,10,3,13,1,6,1,1,1,0,1,4,1,12,14,13,1,14,2,13,1,14,2,13,3,14,1,13,
    2,14,1,13,23,14,30,15,1,6,1,0,1,3,1,13,23,15,1,13,1,8,1,0,5,15,1,8,1,0,1,5,
    1,14,2,15,1,11,3,0,1,5,1,15,1,14,1,15,1,11,1,13,15,15,1,13,2,9,1,0,1,12,9,15,
    1,14,1,4,6,0,1,10,4,15,1,8,1,0,1,1,1,8,1,14,5,15,1,6,9,0,1,1,1,13,36,15,
    1,10,1,1,4,0,1,2,1,5,1,12,23,15,217,0,1,9,6,15,1,14,1,13,1,12,7,10,1,12,32,15,
    1,9,1,0,1,1,13,0,1,2,25,15,1,14,4,12,4,13,3,12,11,13,2,14,1,12,1,10,1,6,3,0,
    1,1,1,12,2,14,1,15,1,12,1,3,11,0,1,1,1,11,1,9,16,0,1,9,4,12,1,13,1,7,2,0,
    1,2,1,12,1,7,1,10,4,12,1,6,1,0,1,6,1,13,2,12,18,13,1,14,1,15,1,14,5,13,1,14,
    1,13,6,14,30,15,1,10,7,0,1,9,1,14,1,2,23,0,1,1,1,12,1,11,4,0,1,10,3,15,1,10,
    10,0,1,3,1,14,1,9,1,0,1,7,39,15,1,13,3,15,1,12,1,1,2,0,1,7,1,15,1,3,9,0,
    1,1,1,10,52,15,1,13,1,8,1,1,6,0,1,10,1,4,5,0,1,10,1,15,1,14,1,2,21,0,1,7,
    1,15,1,4,10,0,1,3,1,14,1,15,1,14,1,4,30,0,1,4,1,10,1,14,1,10,1,2,1,1,18,0,
    1,5,3,13,1,6,3,0,1,6,1,14,18,13,4,14,2,13,2,14,1,13,23,14,7,15,1,14,22,15,1,5,
    1,0,1,8,5,15,1,7,1,5,1,14,18,15,1,12,5,15,1,8,1,0,1,6,1,14,2,15,1,8,3,0,
    1,4,3,15,1,10,1,12,16,15,1,10,1,4,1,0,1,6,9,15,1,11,7,0,1,1,1,12,3,15,1,10,
    1,2,1,11,6,15,1,12,10,0,1,1,38,15,1,12,1,3,5,0,1,1,1,2,1,7,1,12,20,15,217,0,
    2,1,1,10,7,15,1,14,1,13,1,12,1,10,1,11,3,10,1,11,31,15,1,13,1,11,1,7,1,4,12,0,
    1,1,1,13,24,15,1,13,1,12,1,13,2,12,19,13,2,14,2,13,1,12,1,10,1,4,1,0,1,3,1,13,
    2,14,1,15,1,8,11,0,1,1,1,6,1,12,1,5,15,0,1,8,2,11,1,12,1,13,1,9,1,3,3,0,
    1,6,5,12,1,6,1,0,1,3,1,12,21,13,1,14,1,15,1,14,9,13,4,14,30,15,1,14,1,4,6,0,
    1,2,1,14,1,9,23,0,1,1,1,2,1,9,1,5,2,0,1,3,1,14,2,15,1,13,1,2,10,0,1,2,
    1,12,1,15,2,11,43,15,1,12,1,1,2,0,1,10,1,9,9,0,1,1,1,10,7,15,2,13,46,15,1,14,
    1,10,1,4,4,0,2,7,4,0,1,4,1,13,1,15,1,6,22,0,1,6,1,15,1,2,11,0,1,9,2,15,
    1,9,28,0,1,1,1,8,1,13,1,10,1,3,20,0,1,1,1,10,1,14,1,13,1,6,3,0,1,1,1,9,
    1,14,17,13,1,14,2,13,1,14,2,13,26,14,7,15,2,14,22,15,1,7,1,0,1,10,4,15,1,14,1,1,
    1,0,1,2,1,10,23,15,1,8,1,0,1,6,1,14,2,15,1,5,3,0,1,2,1,12,2,15,1,11,1,12,
    16,15,1,10,3,0,1,10,7,15,1,14,1,4,8,0,1,2,1,14,2,15,1,14,1,13,6,15,1,14,1,4,
    10,0,1,4,39,15,1,13,1,3,7,0,2,2,1,6,1,12,17,15,221,0,1,12,8,15,1,14,1,13,1,11,
    3,10,1,11,33,15,1,11,13,0,1,6,24,15,1,13,4,12,2,13,1,12,1,9,2,7,1,10,1,11,14,13,
    2,14,2,13,1,9,1,2,1,5,4,14,1,5,12,0,1,10,1,5,15,0,1,4,2,11,1,13,1,10,1,2,
    4,0,1,4,4,12,1,8,2,0,1,7,1,14,1,13,3,12,17,13,2,15,4,13,1,14,1,13,1,14,3,13,
    4,14,4,15,1,13,18,15,1,14,7,15,1,7,7,0,1,6,1,13,1,4,24,0,2,1,2,0,1,11,3,15,
    1,8,11,0,1,1,1,9,45,15,1,14,1,12,3,0,1,7,1,3,8,0,1,2,1,11,7,15,2,11,50,15,
    1,11,1,5,1,1,1,0,1,4,1,9,4,0,1,7,1,15,1,12,1,2,22,0,1,6,1,14,1,1,11,0,
    1,2,2,15,1,13,1,1,25,0,1,1,1,4,1,10,1,11,1,3,22,0,1,7,2,13,1,6,4,0,1,3,
    1,12,17,13,2,14,2,13,28,14,7,15,2,14,23,15,1,13,1,6,1,12,4,15,1,10,2,0,1,3,1,14,
    23,15,1,10,1,0,1,6,3,15,1,3,3,0,1,1,1,9,2,15,1,13,1,9,1,14,15,15,1,11,1,0,
    1,1,1,0,1,5,1,14,6,15,1,11,10,0,1,6,10,15,1,13,11,0,1,9,40,15,1,14,1,4,10,0,
    1,4,1,11,15,15,222,0,1,12,1,14,9,15,1,14,1,11,1,10,2,11,33,15,1,13,1,2,10,0,1,1,
    1,10,7,15,1,14,15,15,1,13,4,12,5,13,1,10,1,5,1,2,1,0,1,1,1,4,1,8,1,10,1,12,
    10,13,1,14,4,13,1,7,1,9,3,14,1,10,1,1,11,0,1,5,1,6,15,0,1,1,1,10,2,11,1,4,
    5,0,1,7,3,12,1,10,1,2,1,0,1,4,1,12,1,13,1,12,19,13,1,14,1,15,1,14,6,13,1,14,
    3,13,5,14,3,15,1,11,1,13,18,15,1,12,6,15,1,13,1,3,7,0,2,6,27,0,1,5,1,14,2,15,
    1,13,1,1,12,0,1,8,45,15,1,14,1,4,12,0,1,4,1,13,6,15,1,14,1,10,1,11,11,15,2,14,
    40,15,1,12,1,5,1,1,1,8,4,0,1,10,1,15,1,5,23,0,1,6,1,13,1,1,12,0,1,9,1,15,
    1,14,1,6,25,0,1,4,1,10,1,4,23,0,1,1,1,11,1,14,1,6,5,0,1,5,24,13,25,14,6,15,
    4,14,30,15,1,4,2,0,1,5,24,15,1,10,1,0,1,6,2,15,1,14,1,1,4,0,1,8,3,15,1,6,
    1,13,15,15,1,14,1,3,3,0,1,10,6,15,1,7,10,0,1,1,1,12,9,15,1,12,11,0,1,13,2,15,
    2,14,38,15,1,7,11,0,1,4,1,14,13,15,224,0,1,12,1,13,9,15,1,14,1,13,1,10,1,11,28,15,
    1,14,1,10,1,6,1,7,1,11,1,12,1,2,9,0,1,9,8,15,1,12,1,13,14,15,4,12,3,13,1,12,
    4,13,1,12,1,9,1,3,1,1,2,0,1,2,1,6,1,10,7,13,6,14,1,13,1,12,1,13,1,14,1,13,
    1,14,1,6,12,0,1,7,1,3,15,0,1,9,1,12,1,6,6,0,1,9,3,12,1,4,2,0,1,7,1,14,
    4,12,1,13,1,12,1,13,1,12,13,13,1,15,1,14,6,13,1,14,3,13,1,14,3,13,2,14,3,15,1,11,
    1,9,18,15,2,12,6,15,1,6,36,0,1,11,3,15,1,6,13,0,1,6,45,15,1,12,12,0,1,5,1,14,
    6,15,1,11,1,7,1,11,11,15,1,12,1,8,43,15,1,12,1,8,1,2,2,0,1,2,1,13,1,12,1,1,
    23,0,1,6,1,11,1,1,12,0,1,2,1,14,1,15,1,10,24,0,1,3,1,7,1,1,24,0,1,6,1,13,
    1,8,6,0,1,5,1,14,21,13,2,14,1,13,1,14,1,13,22,14,5,15,4,14,30,15,1,13,3,0,1,9,
    5,15,1,13,1,6,1,11,16,15,1,14,1,4,1,5,1,14,1,15,1,13,1,1,4,0,1,5,3,15,1,4,
    1,12,16,15,1,8,2,0,1,2,1,12,6,15,1,9,10,0,1,7,7,15,1,7,1,14,1,15,1,8,10,0,
    1,1,3,15,1,14,1,13,39,15,1,8,1,1,10,0,1,13,13,15,225,0,1,1,1,11,1,13,10,15,2,14,
    26,15,1,14,1,5,4,0,1,8,1,12,1,1,7,0,1,5,6,15,1,12,1,10,1,11,1,15,1,14,14,15,
    3,13,3,12,2,13,1,12,5,13,1,14,1,11,1,5,1,4,1,1,1,0,1,1,1,7,1,10,4,14,1,13,
    2,14,1,13,1,15,2,14,3,13,2,14,1,13,1,12,1,3,11,0,1,6,1,4,15,0,1,5,1,11,1,3,
    5,0,1,2,1,11,2,12,1,8,2,0,1,2,1,11,1,13,4,12,16,13,1,14,1,15,11,13,2,14,1,13,
    3,14,3,15,1,10,1,5,18,15,1,14,1,8,1,13,5,15,1,13,1,2,34,0,1,4,1,14,2,15,1,12,
    14,0,1,6,45,15,1,11,11,0,1,6,7,15,1,10,1,6,1,13,11,15,1,10,1,4,1,12,45,15,1,13,
    1,7,1,2,1,6,1,14,1,4,24,0,1,7,1,8,1,1,13,0,1,7,1,15,1,13,1,1,22,0,1,1,
    1,2,26,0,2,9,7,0,1,8,1,14,22,13,1,14,1,13,3,14,1,13,19,14,5,15,6,14,29,15,1,10,
    2,0,1,3,1,14,5,15,1,6,2,0,1,7,1,11,16,15,1,10,1,13,1,15,1,12,5,0,1,4,1,14,
    2,15,1,2,1,11,16,15,1,11,2,0,1,7,7,15,1,12,9,0,1,9,7,15,1,10,1,0,1,12,1,15,
    1,3,10,0,1,5,3,15,1,13,1,12,11,15,1,14,1,11,1,14,26,15,1,10,1,1,8,0,1,1,1,14,
    13,15,227,0,1,2,1,13,22,15,1,14,14,15,1,7,6,0,1,10,1,9,6,0,1,2,1,14,4,15,1,12,
    1,6,1,1,1,0,1,4,1,14,5,15,1,11,1,12,10,15,1,14,13,13,1,14,1,13,1,7,1,4,2,0,
    1,1,1,8,1,11,2,13,3,14,1,9,1,8,1,11,1,14,1,15,5,14,1,15,1,11,1,1,27,0,1,2,
    1,11,1,2,5,0,1,8,2,12,1,11,1,1,2,0,1,5,8,12,14,13,2,14,12,13,1,14,3,13,1,14,
    3,15,1,11,1,2,1,14,18,15,1,12,1,7,6,15,1,5,34,0,1,10,3,15,1,8,2,3,1,4,4,5,
    2,4,1,3,4,0,1,4,45,15,1,9,3,0,1,1,5,0,1,1,1,8,6,15,1,14,1,7,1,5,12,15,
    1,9,1,0,1,10,48,15,2,13,1,12,1,3,24,0,1,7,1,6,15,0,2,14,1,6,50,0,1,6,1,1,
    6,0,1,2,1,11,24,13,3,14,1,13,19,14,5,15,7,14,29,15,1,4,2,0,1,4,5,15,1,14,1,1,
    4,0,1,8,1,12,17,15,1,10,1,1,4,0,1,1,1,11,2,15,1,3,1,8,16,15,1,14,1,3,1,1,
    1,11,7,15,1,13,1,2,6,0,1,1,1,9,8,15,1,6,1,0,1,11,1,15,11,0,1,9,3,15,1,11,
    1,12,3,15,1,12,1,14,7,15,1,7,1,10,27,15,1,10,1,2,8,0,1,9,13,15,226,0,1,1,1,0,
    1,3,1,9,1,13,34,15,1,12,1,2,6,0,1,2,1,11,1,5,4,0,1,1,1,11,4,15,1,8,1,1,
    2,0,1,7,1,14,1,15,1,14,4,15,1,9,1,4,1,8,1,11,12,15,2,14,1,13,1,12,8,13,2,14,
    1,8,1,5,2,0,1,2,1,9,3,13,1,14,1,11,1,0,1,2,1,7,1,8,1,13,2,15,3,14,1,15,
    1,5,27,0,1,2,1,10,1,3,5,0,1,10,2,12,1,8,3,0,1,7,10,12,2,13,1,12,8,13,2,14,
    12,13,1,14,1,13,1,14,1,13,3,14,2,15,1,13,1,3,1,8,19,15,1,7,1,10,5,15,1,13,1,1,
    29,0,1,2,1,5,1,6,1,8,1,14,3,15,1,12,1,13,1,14,7,15,1,13,1,9,2,6,1,4,1,5,
    44,15,1,14,1,6,3,0,2,1,3,0,1,2,1,10,6,15,1,12,1,4,1,6,12,15,1,8,1,0,1,6,
    29,15,1,12,1,14,20,15,1,14,1,10,1,6,1,2,22,0,1,8,1,5,15,0,1,6,1,15,1,9,58,0,
    1,4,25,13,4,14,1,13,18,14,4,15,8,14,2,15,2,14,24,15,1,14,3,0,1,8,5,15,1,9,1,1,
    5,0,1,2,1,8,1,13,15,15,1,7,1,2,5,0,1,8,2,15,1,6,1,5,1,14,16,15,1,7,1,3,
    8,15,1,14,1,6,5,0,1,2,1,10,9,15,1,10,1,0,1,11,1,12,11,0,1,13,2,15,1,14,1,10,
    1,14,2,15,1,12,1,9,1,14,7,15,1,8,1,6,1,14,27,15,1,12,1,3,8,0,1,14,12,15,230,0,
    1,4,1,7,1,14,1,15,1,14,30,15,1,7,8,0,1,4,1,10,1,2,3,0,1,9,3,15,1,14,1,5,
    2,0,1,2,1,9,2,15,1,11,1,4,1,8,4,15,1,7,1,2,1,9,15,15,1,14,10,13,2,14,1,9,
    1,6,1,2,1,0,1,9,1,14,1,13,1,12,1,14,1,6,3,0,1,4,1,6,1,11,2,15,2,14,1,13,
    1,2,26,0,1,1,1,8,1,3,4,0,1,2,1,11,2,12,1,2,2,0,1,3,1,10,14,12,7,13,2,14,
    12,13,1,14,2,13,2,14,1,13,1,14,3,15,1,5,1,4,19,15,1,13,1,3,1,13,5,15,1,6,27,0,
    1,5,1,8,1,11,1,14,20,15,1,14,1,12,44,15,1,13,1,1,7,0,1,3,1,11,6,15,1,9,1,2,
    1,6,11,15,1,13,1,5,1,0,1,3,8,15,1,14,21,15,1,13,1,8,1,13,22,15,1,12,1,7,1,3,
    20,0,1,8,1,3,15,0,1,1,1,14,1,12,1,2,57,0,1,4,1,14,24,13,1,14,1,13,20,14,4,15,
    8,14,3,15,1,11,1,7,1,14,23,15,1,11,2,0,1,2,1,13,5,15,1,4,8,0,1,3,1,10,14,15,
    1,10,6,0,1,6,2,15,1,10,1,0,1,13,16,15,1,10,1,7,9,15,1,9,4,0,1,2,1,11,10,15,
    1,8,1,0,1,11,1,7,10,0,1,1,1,14,2,15,1,12,1,7,3,15,1,5,1,8,8,15,1,12,1,2,
    1,11,28,15,1,13,1,4,7,0,1,12,12,15,232,0,1,4,31,15,1,14,1,5,9,0,1,3,1,2,2,0,
    1,7,3,15,1,14,1,4,2,0,1,2,1,11,2,15,1,8,1,1,1,0,1,1,1,13,3,15,2,14,1,15,
    1,13,1,10,1,8,1,12,13,15,2,14,9,13,2,14,1,11,1,6,1,4,1,11,2,14,1,13,1,14,1,2,
    4,0,1,2,1,5,1,10,3,14,1,11,1,4,1,2,25,0,1,6,1,7,1,1,1,0,1,1,1,0,1,6,
    2,12,1,10,3,0,1,5,13,12,1,13,1,12,7,13,1,14,20,13,3,15,1,7,1,1,1,13,19,15,1,9,
    1,5,5,15,1,14,1,2,24,0,1,6,1,10,1,14,69,15,1,10,7,0,1,5,1,13,5,15,1,14,1,6,
    1,0,1,7,11,15,1,10,1,5,1,0,1,1,1,11,8,15,1,14,22,15,1,12,1,5,1,13,23,15,1,13,
    1,8,1,3,18,0,1,8,1,2,16,0,1,6,1,15,1,6,57,0,1,7,1,14,26,13,2,14,1,13,17,14,
    3,15,9,14,3,15,1,8,1,0,1,13,13,15,1,13,1,14,8,15,1,6,2,0,1,2,5,15,1,13,1,2,
    10,0,1,5,1,12,13,15,1,7,5,0,1,4,1,13,1,15,1,11,1,4,1,13,16,15,2,14,9,15,1,10,
    1,0,1,1,1,0,1,1,1,10,11,15,1,4,1,0,1,11,1,2,10,0,1,6,3,15,1,11,1,7,2,15,
    1,14,1,2,1,9,8,15,1,14,1,3,1,4,1,14,28,15,1,14,1,4,5,0,1,1,1,10,12,15,233,0,
    1,4,1,5,1,11,1,13,1,14,26,15,1,13,1,3,12,0,1,5,3,15,1,14,1,3,2,0,1,4,1,12,
    1,15,1,14,1,6,4,0,1,4,5,15,1,7,1,3,1,1,1,0,1,2,1,4,1,9,14,15,2,14,8,13,
    1,14,1,13,2,11,4,14,1,10,6,0,1,1,1,7,2,14,1,15,1,13,1,8,25,0,1,4,1,12,1,8,
    1,7,1,4,1,0,1,8,1,13,1,12,1,4,2,0,1,1,1,8,1,13,13,12,20,13,1,10,1,9,1,14,
    6,13,3,15,1,10,1,0,1,8,19,15,1,14,1,4,1,9,5,15,1,8,22,0,1,5,1,11,72,15,1,4,
    6,0,1,5,1,14,5,15,1,11,1,3,1,0,1,9,11,15,1,7,2,1,1,0,1,7,8,15,1,14,24,15,
    1,10,1,2,1,12,24,15,1,13,1,4,17,0,1,8,1,2,16,0,1,1,1,14,1,9,56,0,1,6,1,12,
    26,13,1,14,1,13,18,14,4,15,9,14,3,15,1,4,1,1,1,12,13,15,1,13,1,9,8,15,1,1,2,0,
    1,4,5,15,1,6,12,0,1,2,1,9,13,15,1,7,4,0,1,1,1,11,1,15,1,12,1,3,1,11,23,15,
    1,13,3,15,1,11,2,0,1,1,1,10,7,15,1,13,1,9,1,13,2,15,1,3,1,0,1,11,1,1,10,0,
    1,10,3,15,1,10,1,9,2,15,1,11,1,0,1,10,9,15,1,6,1,0,1,11,29,15,1,14,1,5,4,0,
    1,1,1,7,12,15,235,0,1,1,1,3,27,15,1,11,1,2,11,0,1,3,1,13,3,15,1,6,2,0,1,5,
    1,14,1,15,1,13,1,5,4,0,1,7,1,11,5,15,1,6,5,0,1,1,1,3,1,9,1,14,5,15,1,14,
    1,11,8,15,1,14,2,13,1,14,3,13,8,14,1,3,7,0,1,6,4,14,1,7,24,0,1,2,1,11,2,12,
    1,11,1,9,1,11,1,12,1,11,1,0,1,2,1,0,1,2,15,12,20,13,2,7,2,14,2,13,2,14,1,13,
    3,15,1,12,1,1,1,5,1,14,19,15,1,10,1,1,1,12,4,15,1,14,1,1,19,0,1,3,1,10,1,14,
    17,15,3,14,52,15,1,13,6,0,1,7,1,14,5,15,1,8,2,1,1,11,10,15,1,13,1,5,3,0,1,3,
    1,14,7,15,2,14,25,15,1,7,1,2,1,12,24,15,1,13,1,3,16,0,1,6,1,2,17,0,1,7,1,14,
    1,2,53,0,1,1,1,9,28,13,19,14,3,15,11,14,2,15,1,13,1,2,1,0,1,9,13,15,1,12,1,2,
    7,15,1,14,1,3,1,0,1,1,1,10,5,15,1,6,14,0,1,6,1,14,11,15,1,14,1,4,4,0,1,8,
    1,15,1,14,1,1,1,6,23,15,1,3,1,13,2,15,1,13,1,2,1,0,1,8,8,15,1,8,1,2,1,13,
    1,15,1,12,1,2,1,0,1,7,1,1,9,0,1,1,1,13,2,15,1,13,1,6,1,12,2,15,1,7,1,0,
    1,11,9,15,1,8,1,0,1,4,1,14,29,15,1,14,1,5,4,0,1,3,12,15,237,0,1,5,6,15,1,13,
    1,11,1,14,17,15,1,10,12,0,1,9,3,15,1,10,2,0,1,6,1,14,1,15,1,12,1,4,3,0,1,2,
    1,10,7,15,1,13,1,2,6,0,1,1,1,3,1,10,5,15,1,10,1,4,1,8,1,13,7,15,2,14,1,13,
    9,14,1,13,1,11,8,0,1,7,4,14,1,7,24,0,1,3,1,10,1,12,2,13,3,12,1,9,1,8,1,6,
    1,9,13,12,1,13,1,12,1,11,1,12,4,13,1,12,12,13,1,12,1,9,1,11,2,13,1,14,4,13,3,15,
    1,14,1,5,1,0,1,11,20,15,1,5,1,3,1,14,4,15,1,10,18,0,1,5,1,14,12,15,1,12,1,9,
    1,7,1,6,1,4,1,2,1,4,4,2,1,4,1,7,1,8,1,12,1,14,46,15,1,9,5,0,1,7,5,15,
    1,13,1,6,1,0,1,1,1,11,10,15,1,11,1,3,3,0,1,1,1,11,8,15,1,14,27,15,1,4,1,2,
    1,12,24,15,1,11,1,1,15,0,1,4,1,1,17,0,1,4,1,13,1,6,52,0,1,4,1,11,29,13,1,14,
    1,13,17,14,3,15,11,14,2,15,1,9,1,1,1,0,1,5,13,15,1,13,1,1,7,15,1,10,1,1,1,0,
    1,1,1,13,4,15,1,11,1,2,15,0,1,2,1,13,11,15,1,13,1,2,3,0,1,7,2,15,2,2,22,15,
    1,13,1,0,1,5,2,15,1,14,1,3,1,4,8,15,1,11,2,1,1,10,1,15,1,9,1,1,1,0,1,4,
    10,0,1,4,1,14,2,15,1,12,1,2,1,15,1,14,1,15,1,6,1,0,1,12,9,15,1,10,1,1,1,0,
    1,13,6,15,1,14,23,15,1,14,1,6,4,0,3,15,1,13,1,12,7,15,238,0,1,1,1,6,1,15,1,11,
    1,8,1,2,1,4,1,12,18,15,1,8,4,0,1,3,1,10,1,7,1,1,3,0,1,5,3,15,1,14,1,1,
    1,0,1,8,2,15,1,12,1,2,1,0,1,2,1,7,1,11,1,14,9,15,1,7,9,0,1,4,1,11,4,15,
    1,13,1,6,1,1,1,6,1,14,8,15,11,14,1,6,8,0,1,11,1,14,1,11,1,13,1,15,1,8,24,0,
    1,1,1,4,1,9,21,12,1,13,1,11,1,8,1,12,1,13,1,12,14,13,1,14,1,8,1,3,1,14,6,13,
    2,14,3,15,1,8,1,0,1,7,20,15,1,12,1,0,1,7,5,15,1,4,16,0,1,7,10,15,1,14,3,15,
    1,4,13,0,2,1,1,4,1,8,1,13,43,15,1,4,4,0,1,8,5,15,1,11,1,3,1,0,1,1,1,12,
    10,15,1,9,1,1,4,0,1,8,4,15,1,14,1,10,1,15,3,14,27,15,1,13,1,2,1,1,1,11,16,15,
    1,12,1,13,6,15,1,9,35,0,1,7,1,10,51,0,1,7,32,13,1,14,1,13,16,14,2,15,12,14,2,15,
    1,5,2,0,1,2,1,14,12,15,1,13,1,0,1,10,6,15,1,9,2,0,1,3,5,15,1,6,17,0,1,1,
    1,10,11,15,1,11,1,0,1,1,1,0,1,3,1,13,1,15,1,2,1,0,1,14,21,15,1,8,2,0,1,12,
    1,15,1,14,1,11,1,13,7,15,1,13,1,2,2,0,1,9,1,15,1,6,13,0,1,9,3,15,1,10,1,3,
    2,15,1,14,1,4,1,0,1,12,9,15,1,13,1,3,1,0,1,6,6,15,2,14,24,15,1,6,3,0,1,13,
    2,15,1,12,1,8,1,14,6,15,240,0,1,2,1,1,1,3,1,12,1,14,14,15,1,13,4,15,1,8,1,0,
    1,1,1,0,1,4,1,14,2,15,1,12,1,2,1,1,1,0,1,10,3,15,1,8,1,0,1,9,2,15,1,11,
    1,2,1,3,1,11,1,14,12,15,1,14,1,2,10,0,1,6,1,14,4,15,1,10,2,0,1,5,1,14,8,15,
    1,14,1,13,7,14,1,12,1,2,8,0,2,12,1,5,2,14,1,6,26,0,1,6,20,12,1,14,1,4,1,7,
    1,14,1,12,15,13,1,12,1,2,1,3,1,14,4,13,1,14,2,13,1,14,3,15,1,10,1,0,1,2,1,13,
    20,15,1,8,1,0,1,9,4,15,1,13,15,0,1,8,7,15,1,14,1,12,1,6,1,5,3,15,1,12,1,1,
    18,0,1,7,41,15,1,12,4,0,1,8,4,15,1,14,1,9,2,0,1,2,1,13,9,15,1,13,1,6,5,0,
    1,3,1,14,3,15,1,14,1,6,1,11,1,15,2,14,29,15,1,13,1,0,1,1,1,11,15,15,1,12,1,2,
    1,5,1,13,5,15,1,6,34,0,1,4,1,11,1,3,48,0,1,2,1,10,1,12,31,13,2,14,1,13,15,14,
    2,15,12,14,2,15,1,14,1,4,3,0,1,14,12,15,1,14,1,2,1,3,6,15,1,14,1,1,1,0,1,5,
    4,15,1,14,1,4,18,0,1,3,12,15,1,10,3,0,1,11,1,15,1,2,1,0,1,13,21,15,1,4,2,0,
    1,5,10,15,1,13,1,1,3,0,1,8,1,15,1,4,12,0,1,1,1,12,2,15,1,14,1,5,1,8,2,15,
    1,12,1,2,1,0,1,12,10,15,1,4,2,0,1,14,6,15,1,12,1,13,15,15,1,13,1,14,7,15,1,5,
    2,0,1,11,2,15,1,14,1,3,1,6,6,15,242,0,1,8,1,14,11,15,1,14,1,12,1,8,1,3,1,0,
    1,7,1,15,1,14,1,15,1,8,1,0,1,1,1,0,1,11,4,15,1,13,1,1,1,5,3,15,1,14,1,2,
    1,9,2,15,1,11,1,5,1,11,16,15,1,7,11,0,1,1,1,10,4,15,1,14,1,5,2,0,1,8,1,14,
    8,15,7,14,1,15,1,11,1,1,7,0,1,4,1,14,1,6,1,1,2,14,1,5,25,0,1,5,1,12,1,11,
    1,5,1,4,1,11,14,12,1,13,1,5,1,2,1,12,3,13,1,12,2,13,1,12,10,13,1,10,1,0,1,5,
    1,14,4,13,1,14,3,13,3,15,1,13,1,4,1,0,1,9,20,15,1,14,1,4,1,0,1,11,4,15,1,8,
    13,0,1,6,6,15,1,13,1,11,1,3,2,0,1,7,1,15,1,14,1,15,1,6,19,0,1,5,41,15,1,8,
    3,0,1,8,4,15,1,13,1,4,2,0,1,2,1,13,9,15,1,12,1,2,6,0,1,10,4,15,1,8,1,5,
    1,15,3,14,30,15,1,11,1,0,1,1,1,10,7,15,1,14,1,11,1,13,5,15,1,11,1,1,1,0,1,6,
    1,13,3,15,1,14,1,4,34,0,1,8,1,7,47,0,1,5,1,12,34,13,16,14,2,15,13,14,2,15,1,10,
    1,1,3,0,1,13,12,15,1,14,1,3,1,2,7,15,1,1,1,0,1,9,4,15,1,10,1,1,18,0,1,2,
    1,13,12,15,1,7,2,0,1,9,1,15,1,5,1,0,1,9,20,15,1,14,1,2,2,0,1,1,1,12,8,15,
    1,13,1,1,4,0,1,7,1,15,1,2,12,0,1,4,1,14,2,15,1,12,1,0,1,12,2,15,1,8,1,0,
    1,1,1,13,10,15,1,6,2,0,1,8,6,15,1,14,1,12,16,15,1,9,1,13,7,15,1,5,1,0,1,10,
    2,15,1,14,1,4,1,1,1,11,5,15,244,0,1,9,8,15,1,13,1,8,1,3,4,0,1,1,1,14,2,15,
    1,8,2,0,1,2,1,13,5,15,1,12,1,10,3,15,1,7,1,10,2,15,1,13,1,10,12,15,2,14,4,15,
    1,13,1,5,1,3,2,4,2,2,1,1,6,0,1,6,1,13,4,15,1,8,1,1,1,0,1,2,1,10,1,14,
    8,15,6,14,1,15,1,9,8,0,1,9,1,13,1,1,1,2,1,14,1,10,25,0,1,6,1,12,1,8,2,0,
    1,8,13,12,1,13,1,6,1,0,1,7,1,13,1,12,3,13,1,12,12,13,1,6,1,0,1,8,1,14,8,13,
    4,15,1,8,1,0,1,3,1,13,14,15,1,14,1,13,4,15,1,9,1,0,1,3,1,13,3,15,1,14,1,3,
    11,0,1,4,5,15,1,14,1,10,1,1,3,0,1,2,1,13,2,15,1,14,1,3,19,0,1,4,40,15,1,14,
    1,2,2,0,1,8,1,15,1,14,2,15,1,11,1,1,2,0,1,2,1,13,8,15,1,14,1,10,7,0,1,7,
    4,15,1,11,1,0,1,14,1,15,3,14,31,15,1,7,1,0,1,1,1,9,7,15,1,13,1,4,1,10,5,15,
    1,11,1,1,2,0,1,8,1,13,2,15,1,11,1,1,33,0,1,5,1,8,1,1,44,0,1,1,1,8,1,14,
    2,13,1,14,1,12,1,11,17,13,1,12,1,11,9,13,1,14,2,13,15,14,2,15,10,14,1,12,2,14,2,15,
    1,6,4,0,1,12,13,15,1,6,1,1,1,10,6,15,1,6,1,0,1,13,4,15,1,6,20,0,1,8,12,15,
    1,13,1,4,1,0,1,7,1,15,1,6,1,0,1,5,20,15,1,9,1,1,3,0,1,8,7,15,1,12,6,0,
    1,8,1,12,1,1,12,0,1,10,3,15,1,5,1,2,3,15,1,6,1,0,1,3,1,13,10,15,1,11,1,1,
    2,0,7,15,1,10,1,12,15,15,1,13,1,2,1,13,7,15,1,5,1,6,2,15,1,13,1,4,1,0,1,7,
    5,15,245,0,1,9,1,11,4,15,1,13,1,8,7,0,1,1,1,9,2,15,1,10,1,1,1,0,1,5,1,14,
    4,15,1,12,1,13,3,15,1,14,1,13,13,15,1,13,1,11,1,9,1,7,1,6,1,10,10,15,1,14,1,9,
    1,4,1,1,5,0,1,2,1,10,1,14,1,15,1,14,1,15,1,12,1,4,2,0,1,6,1,12,8,15,6,14,
    1,13,1,5,8,0,1,12,1,8,1,0,1,2,1,13,1,6,24,0,1,6,1,13,1,6,2,0,1,11,12,12,
    1,14,1,7,1,0,1,3,1,10,7,13,1,12,9,13,1,12,2,1,1,8,1,14,4,13,2,14,2,13,4,15,
    1,7,2,0,1,10,14,15,1,14,1,7,1,14,4,15,1,5,1,0,1,5,1,14,3,15,1,12,1,1,9,0,
    1,2,1,13,4,15,1,11,1,3,5,0,1,4,1,15,1,14,1,15,1,10,1,1,19,0,1,4,1,14,39,15,
    1,11,2,0,1,7,3,15,1,14,1,7,3,0,1,2,1,13,8,15,1,13,1,5,7,0,1,2,1,13,3,15,
    1,13,1,1,1,7,1,15,3,14,32,15,1,13,1,3,2,0,1,9,7,15,1,12,1,1,1,7,1,14,4,15,
    1,11,1,1,2,0,1,1,1,10,1,14,1,15,1,7,34,0,1,8,1,4,42,0,1,1,1,5,1,11,1,14,
    2,13,1,14,1,11,1,4,1,8,14,13,1,14,1,13,1,10,1,7,1,11,7,13,1,12,4,13,2,14,1,13,
    2,14,1,13,8,14,1,15,12,14,1,13,2,14,2,15,1,5,4,0,1,10,13,15,1,9,1,0,1,6,6,15,
    1,10,1,1,4,15,1,14,1,4,20,0,1,6,13,15,1,12,1,1,1,4,1,15,1,9,1,0,1,1,20,15,
    1,5,3,0,1,5,7,15,1,12,7,0,2,9,12,0,1,2,1,13,2,15,1,12,1,0,1,3,2,15,1,12,
    1,2,1,0,1,5,1,14,10,15,1,14,1,2,2,0,1,10,4,15,2,14,1,15,1,8,1,13,15,15,1,12,
    1,1,1,12,7,15,1,8,2,15,1,13,1,4,1,0,1,4,1,13,4,15,247,0,1,10,2,15,1,9,1,2,
    9,0,1,4,2,15,1,11,1,2,1,0,1,8,4,15,1,11,1,1,1,8,16,15,1,12,1,9,1,2,1,0,
    1,1,1,4,1,9,1,13,13,15,1,13,1,5,6,0,1,6,1,13,4,15,1,7,1,1,2,0,1,7,1,13,
    7,15,6,14,1,12,1,2,7,0,1,4,1,12,1,1,1,0,1,4,1,10,1,2,23,0,1,7,1,13,1,3,
    1,0,1,5,12,12,1,13,1,8,2,0,1,6,4,12,1,13,1,12,12,13,1,9,1,0,1,3,1,10,6,13,
    1,14,1,13,2,14,3,15,1,12,1,2,1,0,1,4,1,14,14,15,1,9,1,7,4,15,1,11,1,1,1,0,
    1,6,4,15,1,8,9,0,1,11,3,15,1,13,1,7,6,0,1,1,1,10,3,15,1,6,20,0,1,3,1,13,
    39,15,1,7,1,0,1,7,3,15,1,12,1,4,1,0,1,1,1,0,1,3,1,13,8,15,1,12,1,3,7,0,
    1,1,1,10,4,15,1,4,1,1,1,14,1,15,3,14,33,15,1,11,1,1,2,0,1,10,7,15,1,11,1,0,
    1,4,1,12,4,15,1,11,1,1,3,0,1,6,1,13,1,15,1,4,33,0,1,7,1,4,42,0,1,5,1,12,
    4,13,1,9,2,2,14,13,1,14,1,12,2,7,1,12,5,13,1,14,1,11,1,9,4,13,3,14,1,13,27,14,
    1,15,1,12,1,2,4,0,1,8,13,15,1,11,1,0,1,4,1,14,5,15,1,13,1,4,4,15,1,10,1,1,
    20,0,1,3,1,14,13,15,1,8,1,0,1,13,1,11,2,0,1,13,19,15,1,3,2,0,1,3,7,15,1,12,
    1,1,7,0,1,9,1,6,12,0,1,10,3,15,1,3,1,0,1,7,2,15,1,8,2,0,1,7,12,15,1,3,
    2,0,1,3,5,15,1,14,1,15,1,12,1,8,16,15,1,8,1,0,1,11,9,15,1,13,1,4,2,0,1,9,
    4,15,248,0,1,9,1,6,11,0,1,3,2,15,1,12,1,3,1,0,1,9,3,15,1,14,1,2,1,1,1,12,
    14,15,1,11,1,7,1,1,1,0,1,1,1,6,1,12,10,15,1,13,1,11,1,10,1,9,1,8,1,9,1,10,
    1,11,1,8,1,1,5,0,1,3,1,10,4,15,1,10,1,2,2,0,1,3,1,9,1,14,6,15,5,14,1,15,
    1,11,1,2,7,0,2,8,2,0,1,5,1,6,1,1,22,0,1,7,1,13,1,2,1,0,1,11,12,12,1,9,
    1,1,1,0,1,2,1,9,1,13,1,12,6,13,1,12,9,13,1,3,1,0,1,2,1,12,7,13,3,14,4,15,
    1,5,2,0,1,12,14,15,1,12,1,1,1,12,4,15,1,7,1,1,1,0,1,6,3,15,1,13,1,3,7,0,
    1,5,3,15,1,11,1,3,7,0,1,3,3,15,1,13,1,3,20,0,1,1,1,11,39,15,1,4,1,7,2,15,
    1,14,1,9,1,2,1,0,1,1,1,0,1,3,1,13,8,15,1,9,1,2,8,0,1,7,4,15,1,7,1,0,
    1,9,1,15,4,14,34,15,1,8,2,0,1,1,1,12,7,15,1,8,1,0,1,2,1,9,4,15,1,8,1,1,
    3,0,1,3,1,12,1,13,1,1,32,0,1,2,1,5,1,1,39,0,1,1,1,7,2,13,1,12,1,14,1,12,
    1,7,2,0,1,10,13,13,1,14,1,10,1,4,1,7,6,13,1,14,1,10,1,4,1,7,1,14,3,13,4,14,
    2,13,25,14,1,15,1,9,5,0,1,6,13,15,1,12,1,0,1,1,1,10,6,15,1,10,4,15,1,7,21,0,
    1,2,1,12,2,15,1,13,1,14,9,15,1,14,1,3,1,10,1,14,1,1,1,0,1,11,18,15,1,13,1,2,
    1,0,1,1,1,13,6,15,1,12,1,2,8,0,1,4,1,2,11,0,1,5,1,14,2,15,1,7,1,0,1,1,
    1,12,1,15,1,13,1,3,2,0,1,10,12,15,1,6,3,0,1,13,5,15,1,14,1,15,1,6,1,12,15,15,
    1,14,1,4,1,1,1,11,8,15,1,13,1,4,2,0,1,5,1,14,3,15,255,0,6,0,1,2,1,13,1,15,
    1,13,1,4,1,0,1,10,3,15,1,12,1,0,1,3,13,15,1,12,1,7,1,1,2,0,1,6,1,11,3,15,
    1,14,7,15,1,5,1,3,1,1,5,0,1,2,1,7,1,8,1,3,6,0,1,7,1,13,1,15,1,14,1,15,
    1,12,1,4,3,0,1,5,1,11,6,15,5,14,1,15,1,8,7,0,1,1,1,10,1,3,2,0,1,2,1,1,
    22,0,1,7,1,12,1,1,1,4,12,12,1,10,1,2,2,0,1,4,3,13,3,12,4,13,1,12,7,13,1,12,
    2,0,1,2,9,13,1,14,1,13,4,15,1,7,2,0,1,6,14,15,1,14,1,6,1,8,4,15,1,14,1,3,
    2,0,1,7,3,15,1,12,1,2,5,0,1,2,1,14,2,15,1,10,1,1,8,0,1,7,3,15,1,8,1,1,
    16,0,1,3,1,9,1,3,1,0,1,1,1,10,39,15,1,8,3,15,1,12,2,0,1,1,1,0,1,3,1,13,
    7,15,1,14,1,7,9,0,1,4,1,13,3,15,1,10,1,0,1,2,1,15,4,14,35,15,1,13,1,3,2,0,
    1,3,1,13,6,15,1,14,1,4,2,0,1,6,1,14,3,15,1,8,4,0,1,2,1,12,1,8,33,0,1,2,
    1,1,38,0,1,3,1,10,1,14,2,13,1,14,1,11,1,5,2,0,1,7,14,13,1,8,1,2,1,8,1,14,
    6,13,1,8,1,1,1,3,1,14,4,13,30,14,2,15,1,6,5,0,1,3,6,15,1,12,1,13,5,15,1,12,
    2,0,1,6,10,15,1,13,1,3,5,0,1,3,1,5,1,6,1,7,2,8,2,7,1,6,1,3,7,0,1,8,
    2,15,2,10,10,15,2,11,1,13,1,1,1,0,1,8,18,15,1,8,2,0,1,9,6,15,1,12,1,2,21,0,
    1,5,1,14,1,15,1,14,1,6,2,0,1,1,2,15,1,8,1,0,1,1,1,0,1,10,12,15,1,11,1,1,
    2,0,1,6,7,15,1,13,1,3,16,15,1,13,2,2,1,10,7,15,1,13,1,5,1,1,1,0,1,1,1,11,
    3,15,255,0,6,0,1,1,1,10,1,15,1,14,1,5,1,0,1,11,3,15,1,9,1,0,1,5,12,15,1,9,
    1,3,1,0,1,1,1,7,1,11,6,15,1,14,2,10,4,15,1,3,9,0,1,4,1,6,1,5,6,0,1,3,
    1,11,1,15,1,14,1,15,1,14,1,5,1,0,1,1,1,0,1,2,1,7,1,14,7,15,4,14,1,5,6,0,
    1,1,1,4,1,3,26,0,1,7,1,12,1,2,1,10,11,12,1,11,1,3,2,0,1,1,1,7,1,14,3,13,
    3,12,7,13,1,12,3,13,1,7,2,0,1,4,11,13,4,15,1,13,1,2,1,0,1,1,1,13,14,15,1,11,
    1,3,1,9,4,15,1,10,3,0,1,7,1,15,1,14,1,15,1,9,1,1,4,0,1,10,2,15,1,11,1,1,
    8,0,1,1,1,13,3,15,1,5,17,0,1,10,1,15,1,12,1,2,1,0,1,9,43,15,1,10,1,0,1,1,
    1,0,1,3,1,13,7,15,1,12,1,4,9,0,1,1,1,11,3,15,1,12,1,2,1,0,1,9,1,15,4,14,
    36,15,1,10,1,1,2,0,1,3,7,15,1,11,1,2,2,0,1,4,1,12,3,15,1,6,4,0,1,1,1,10,
    1,5,71,0,1,4,1,11,1,14,2,13,1,14,1,9,1,2,2,0,1,6,13,13,1,12,1,5,1,0,1,9,
    1,14,6,13,1,5,2,0,1,10,7,13,2,14,1,13,25,14,1,15,1,13,1,3,5,0,1,1,6,15,1,9,
    1,11,5,15,1,13,2,0,1,3,1,14,9,15,1,10,4,0,1,2,1,9,1,12,3,15,1,11,3,15,1,14,
    1,12,1,9,1,3,5,0,1,6,2,15,1,13,1,5,1,9,11,15,1,14,1,1,1,0,1,4,18,15,1,5,
    1,0,1,4,6,15,1,13,1,3,16,0,1,1,4,0,1,6,1,13,1,11,1,8,1,4,3,0,1,3,1,15,
    1,13,1,2,2,0,1,1,1,11,8,15,2,13,2,15,1,14,1,2,2,0,1,2,1,14,7,15,1,7,1,8,
    16,15,1,9,1,0,1,2,1,11,6,15,1,13,1,3,1,0,1,1,1,0,1,8,3,15,254,0,2,4,1,3,
    1,2,4,0,1,8,2,15,1,6,1,0,1,12,3,15,1,5,1,0,1,8,10,15,1,12,1,4,2,0,1,8,
    1,12,6,15,1,14,1,8,1,3,2,1,1,12,3,15,1,8,10,0,1,2,1,3,1,4,6,0,1,2,1,9,
    3,15,1,14,1,8,1,0,1,1,2,0,1,4,1,12,7,15,3,14,1,13,1,2,34,0,1,7,1,12,1,8,
    1,10,11,12,1,3,3,0,1,2,2,12,2,13,4,12,11,13,1,1,2,0,1,6,1,14,10,13,5,15,1,4,
    2,0,1,7,14,15,1,13,1,0,1,1,1,12,4,15,1,6,3,0,1,8,1,15,1,14,1,15,1,6,3,0,
    1,2,2,15,1,12,1,2,9,0,1,4,3,15,1,12,1,2,17,0,1,12,2,15,1,11,1,0,1,7,43,15,
    1,9,2,0,1,2,1,12,7,15,1,10,1,2,10,0,1,6,4,15,1,5,1,0,1,4,1,14,1,15,4,14,
    5,15,1,14,31,15,1,6,3,0,1,7,7,15,1,7,3,0,1,2,1,10,2,15,1,14,1,4,4,0,1,2,
    1,8,70,0,1,6,3,12,2,13,1,7,1,1,2,0,1,7,1,14,12,13,1,10,1,3,1,2,1,10,1,14,
    6,13,1,4,2,0,1,5,1,14,6,13,7,14,1,13,21,14,1,15,1,10,7,0,1,14,5,15,2,9,5,15,
    1,13,1,1,1,0,1,1,1,9,9,15,1,7,1,0,1,1,1,0,1,4,1,12,3,15,1,13,1,3,1,1,
    1,3,1,6,1,14,3,15,1,13,1,9,1,2,3,0,1,4,1,14,2,15,1,4,1,1,1,12,11,15,1,1,
    1,0,1,2,1,14,17,15,1,4,1,0,1,13,5,15,1,14,1,6,15,0,1,1,1,8,1,12,1,6,3,0,
    2,3,1,1,5,0,1,9,1,14,1,3,3,0,1,3,1,13,8,15,1,9,1,8,3,15,1,1,3,0,1,8,
    8,15,1,2,1,13,15,15,1,14,1,4,1,0,1,2,1,11,5,15,1,14,1,8,1,2,1,0,1,1,1,7,
    1,14,2,15,254,0,1,1,1,11,1,15,1,13,1,11,1,12,1,8,1,0,1,4,2,15,1,7,1,0,1,12,
    3,15,1,3,1,0,1,14,9,15,1,8,2,1,1,9,1,13,6,15,1,13,1,7,1,2,4,0,1,9,3,15,
    1,10,12,0,1,1,8,0,1,6,4,15,1,9,4,0,1,2,1,10,7,15,2,14,1,15,1,10,1,1,33,0,
    1,7,13,12,1,3,4,0,1,5,1,13,4,12,1,13,2,12,1,13,1,12,8,13,1,11,3,0,1,8,11,13,
    1,14,4,15,1,9,1,1,1,0,1,1,1,14,13,15,1,14,1,6,1,0,1,5,4,15,1,14,1,3,3,0,
    1,6,2,15,1,14,1,3,2,0,1,9,2,15,1,2,9,0,1,1,1,10,3,15,1,9,18,0,1,11,3,15,
    1,7,1,5,42,15,1,14,1,5,1,0,1,2,1,12,7,15,1,7,1,1,10,0,1,3,1,14,3,15,1,7,
    2,0,1,10,1,15,4,14,6,15,1,14,31,15,1,13,1,2,3,0,1,9,6,15,1,13,1,2,3,0,1,1,
    1,7,2,15,1,12,1,2,4,0,1,2,1,3,68,0,1,7,1,12,1,13,3,12,1,5,3,0,1,7,2,13,
    1,12,9,13,1,14,1,7,2,1,1,11,1,14,6,13,1,9,3,0,1,11,8,13,11,14,1,10,1,13,15,14,
    1,15,1,8,7,0,1,13,5,15,1,9,1,8,5,15,1,14,1,3,2,0,1,6,8,15,1,13,1,2,2,0,
    1,4,1,13,3,15,1,14,1,2,4,0,1,2,1,10,4,15,1,13,1,6,2,0,1,2,1,11,2,15,1,4,
    1,0,1,2,1,14,10,15,1,4,1,0,1,1,1,13,16,15,1,12,1,0,1,8,6,15,1,7,15,0,1,7,
    1,13,2,15,1,14,1,7,9,0,1,1,1,9,1,3,4,0,1,7,9,15,1,8,1,5,3,15,1,6,3,0,
    1,3,1,14,7,15,1,10,1,3,16,15,1,9,1,1,1,0,1,1,1,12,5,15,1,11,1,1,1,0,1,2,
    1,4,1,13,2,15,255,0,1,2,1,3,4,15,1,12,1,10,2,15,1,9,1,0,1,12,2,15,1,14,1,3,
    1,13,8,15,1,13,1,2,1,4,1,11,1,14,6,15,1,12,1,3,1,2,6,0,1,5,1,14,2,15,1,11,
    22,0,1,2,1,13,3,15,1,10,4,0,1,1,1,9,7,15,2,14,1,15,1,6,33,0,1,5,11,12,1,13,
    1,4,4,0,1,2,5,12,2,13,1,10,10,13,1,14,1,4,2,0,1,4,1,11,11,13,1,14,5,15,1,3,
    2,0,1,8,14,15,1,10,2,0,1,8,4,15,1,13,4,0,1,5,1,14,1,15,1,13,1,2,1,1,1,14,
    1,15,1,9,9,0,1,9,1,12,1,14,3,15,1,8,18,0,1,9,3,15,1,14,1,13,42,15,1,13,1,0,
    1,2,1,12,6,15,1,13,1,4,11,0,1,1,1,12,3,15,1,9,2,0,1,4,6,14,5,15,1,14,33,15,
    1,8,3,0,1,1,1,12,6,15,1,8,5,0,1,4,2,15,1,9,5,0,1,1,67,0,1,6,2,12,1,13,
    1,14,1,10,1,1,3,0,1,7,1,14,1,13,1,12,1,13,1,12,7,13,1,12,1,4,1,0,1,2,1,11,
    1,14,6,13,1,14,1,3,2,0,1,5,8,13,1,14,2,13,5,14,1,13,3,14,1,7,1,13,16,14,1,5,
    7,0,1,11,5,15,1,10,1,5,1,13,4,15,1,14,1,5,2,0,1,3,1,13,7,15,1,10,2,0,1,1,
    1,11,4,15,1,5,6,0,1,1,1,5,1,14,4,15,1,9,1,1,1,0,1,8,2,15,1,4,2,0,1,7,
    10,15,1,14,2,0,1,10,16,15,1,8,1,4,1,14,5,15,1,10,14,0,1,3,1,11,6,15,1,7,9,0,
    1,1,5,0,1,8,9,15,1,8,1,2,1,13,2,15,1,12,1,1,3,0,1,9,8,15,1,3,1,7,16,15,
    1,5,2,0,1,1,1,13,4,15,1,14,1,7,1,1,1,0,1,1,1,13,2,15,255,0,2,0,2,1,6,15,
    1,12,1,0,1,11,3,15,1,14,8,15,1,10,1,7,1,12,1,14,6,15,1,10,1,2,1,1,8,0,1,1,
    1,12,2,15,1,10,23,0,1,1,1,12,3,15,1,7,5,0,1,11,7,15,3,14,1,3,32,0,1,4,1,11,
    9,12,1,13,1,4,5,0,1,2,1,13,5,12,2,11,8,13,1,12,2,13,1,11,1,2,1,0,1,2,13,13,
    1,14,4,15,1,6,2,0,1,1,14,15,1,13,1,3,2,0,1,9,4,15,1,10,4,0,1,2,1,11,1,15,
    1,12,1,7,2,14,1,2,6,0,1,1,1,9,1,14,5,15,1,12,1,2,18,0,1,7,47,15,1,12,1,1,
    1,13,6,15,1,8,1,1,12,0,1,6,3,15,1,11,1,1,2,0,1,12,1,15,4,14,6,15,1,13,17,15,
    2,14,15,15,1,3,3,0,1,2,1,14,5,15,1,14,1,2,5,0,1,3,1,13,1,15,1,6,71,0,1,4,
    1,11,1,12,1,13,1,12,1,9,1,1,2,0,1,1,1,8,1,14,11,13,1,10,1,2,1,0,1,3,1,12,
    8,13,1,10,1,1,2,0,1,11,12,13,6,14,1,13,1,12,1,7,1,13,14,14,1,15,1,12,1,1,7,0,
    1,9,5,15,1,12,1,3,1,12,5,15,1,6,1,0,1,1,1,0,1,8,6,15,1,14,1,6,2,0,1,7,
    4,15,1,9,9,0,1,2,1,12,4,15,1,12,1,1,1,5,2,15,1,5,3,0,1,12,10,15,1,11,1,0,
    1,6,16,15,1,6,1,10,5,15,1,11,14,0,1,7,1,14,7,15,1,14,1,5,13,0,1,1,1,11,9,15,
    1,8,1,0,1,10,3,15,1,1,3,0,1,3,1,14,7,15,1,13,1,0,1,12,15,15,1,10,1,3,2,0,
    1,1,1,14,4,15,1,9,1,0,1,1,1,0,1,10,2,15,255,0,4,0,1,1,2,14,3,15,1,14,1,7,
    1,12,11,15,2,14,6,15,1,14,1,8,1,1,12,0,1,9,2,15,1,10,24,0,1,1,1,11,3,15,1,6,
    5,0,1,13,7,15,3,14,1,1,31,0,1,3,1,11,9,12,1,4,5,0,1,2,1,10,3,12,1,13,1,12,
    1,13,1,6,1,11,6,13,1,12,6,13,1,9,1,5,1,14,12,13,1,14,4,15,1,12,1,1,2,0,1,10,
    14,15,1,7,2,0,1,2,1,13,4,15,1,6,5,0,1,6,1,13,2,15,1,9,5,0,1,2,1,9,1,14,
    7,15,1,9,19,0,1,5,47,15,1,12,1,11,5,15,1,12,1,4,13,0,1,3,3,15,1,14,1,4,2,0,
    1,6,2,15,4,14,5,15,2,14,18,15,1,11,1,12,5,15,1,13,8,15,1,12,1,1,3,0,1,4,6,15,
    1,8,6,0,1,2,1,12,1,15,1,5,69,0,1,1,1,10,1,13,1,12,1,13,1,8,3,0,1,1,1,8,
    2,13,2,12,1,13,1,12,6,13,1,7,2,0,1,3,1,11,8,13,1,14,1,4,2,0,1,5,12,13,1,14,
    1,13,1,14,1,13,4,14,1,10,1,8,1,13,5,14,2,13,7,14,1,15,1,10,8,0,1,7,5,15,1,12,
    1,1,1,11,5,15,1,8,1,0,1,1,1,0,1,6,6,15,1,12,2,0,1,5,5,15,1,1,11,0,1,10,
    4,15,1,12,1,7,1,12,1,15,1,8,3,0,1,1,11,15,1,7,1,1,1,13,15,15,1,13,1,14,4,15,
    1,12,13,0,1,2,1,10,10,15,1,12,1,2,12,0,1,5,1,14,8,15,1,14,1,4,1,0,1,7,3,15,
    1,6,4,0,1,8,8,15,1,13,1,10,16,15,1,4,3,0,1,3,4,15,1,10,2,0,1,1,1,9,2,15,
    255,0,6,0,1,3,1,14,22,15,1,13,1,7,1,1,14,0,1,6,2,15,1,9,25,0,1,1,1,10,2,15,
    1,13,1,3,4,0,1,3,8,15,2,14,1,11,1,3,29,0,1,1,1,2,1,10,7,12,1,13,1,8,6,0,
    1,2,1,13,5,12,1,11,1,8,1,12,8,13,1,12,19,13,1,14,5,15,1,3,2,0,1,3,14,15,1,10,
    1,0,1,1,1,0,1,5,1,14,3,15,1,13,1,3,5,0,1,1,1,13,1,15,1,3,3,0,1,3,1,10,
    1,14,9,15,1,14,1,5,18,0,1,3,52,15,1,14,1,7,15,0,1,13,3,15,1,7,2,0,1,1,1,12,
    1,15,5,14,5,15,2,14,18,15,1,9,1,8,5,15,1,14,1,9,8,15,1,6,4,0,1,8,5,15,1,14,
    1,2,6,0,1,1,1,10,1,14,1,2,68,0,1,7,2,13,1,12,1,6,3,0,1,1,1,8,1,13,2,12,
    1,13,1,12,6,13,1,12,1,5,2,0,1,4,1,12,9,13,1,12,1,2,2,0,1,11,13,13,1,14,1,13,
    2,14,1,13,2,14,1,7,1,8,6,14,1,11,1,12,7,14,1,15,1,8,8,0,1,6,5,15,1,13,1,1,
    1,10,5,15,1,9,3,0,1,2,1,12,5,15,1,10,1,0,1,1,1,10,4,15,1,6,13,0,1,6,5,15,
    1,14,1,15,1,11,1,1,3,0,1,8,10,15,1,14,1,3,1,9,21,15,1,7,1,6,1,5,1,2,9,0,
    1,3,1,13,7,15,1,14,1,9,1,4,1,1,14,0,1,8,9,15,1,9,2,0,1,2,1,13,2,15,1,11,
    3,0,1,1,1,8,26,15,1,11,1,1,3,0,1,8,3,15,1,10,3,0,1,6,1,14,1,15,255,0,7,0,
    1,3,1,12,1,14,17,15,1,14,1,10,1,5,1,2,1,1,15,0,1,4,1,14,1,15,1,8,26,0,1,1,
    1,11,2,15,1,8,5,0,1,6,8,15,2,14,1,5,31,0,1,9,1,12,1,11,7,12,1,3,5,0,1,7,
    5,12,1,13,1,6,1,10,2,13,1,12,9,13,1,12,16,13,1,14,5,15,1,10,2,0,1,1,1,11,13,15,
    1,14,1,5,1,0,1,1,1,0,1,8,4,15,1,13,1,2,4,0,1,4,1,14,1,13,1,0,1,1,1,3,
    1,10,14,15,1,8,1,1,16,0,1,1,1,13,50,15,1,11,1,3,15,0,1,9,3,15,1,9,1,0,1,1,
    1,0,1,8,1,15,5,14,5,15,1,14,1,13,19,15,1,10,1,6,1,14,5,15,2,9,7,15,1,14,1,1,
    3,0,1,2,1,12,5,15,1,5,8,0,2,10,1,1,66,0,1,5,1,12,2,13,1,4,3,0,1,1,1,8,
    1,13,1,12,1,13,1,12,1,13,1,12,2,13,1,12,2,13,1,10,1,4,2,0,1,3,1,12,1,14,2,13,
    1,12,5,13,1,14,1,7,2,0,1,4,13,13,1,14,3,13,3,14,1,15,1,4,1,8,5,14,1,13,1,10,
    1,12,6,14,1,15,1,14,1,4,8,0,1,3,5,15,1,14,1,2,1,8,5,15,1,10,4,0,1,9,5,15,
    1,8,1,0,1,5,4,15,1,13,1,1,11,0,1,1,1,2,1,6,1,14,6,15,1,13,1,3,3,0,1,1,
    1,13,10,15,1,12,1,6,24,15,1,14,1,9,1,2,6,0,1,4,1,14,6,15,1,12,1,7,1,1,16,0,
    1,2,1,12,8,15,1,12,1,3,3,0,1,10,2,15,1,14,2,0,1,3,1,11,28,15,1,4,3,0,1,3,
    3,15,1,10,2,0,1,2,1,4,1,14,1,15,255,0,9,0,1,5,1,14,14,15,1,14,1,9,1,4,19,0,
    1,2,1,13,1,15,1,6,27,0,1,2,1,12,1,15,1,13,1,2,4,0,1,1,1,13,8,15,1,14,1,13,
    1,1,30,0,1,7,8,12,1,13,1,8,5,0,1,11,6,12,1,5,1,10,2,12,27,13,1,14,5,15,1,14,
    1,1,2,0,1,4,14,15,1,8,4,0,1,10,4,15,1,12,1,1,1,0,1,1,1,0,1,8,1,15,1,9,
    1,3,1,10,17,15,1,11,1,3,16,0,1,9,48,15,1,13,1,7,16,0,1,4,3,15,1,12,1,2,2,0,
    1,3,1,13,1,15,2,14,1,13,2,14,5,15,1,14,1,13,19,15,1,13,1,3,1,10,5,15,1,14,1,2,
    1,13,7,15,1,8,4,0,1,4,1,14,4,15,1,11,1,1,8,0,1,9,1,6,65,0,1,2,1,11,1,14,
    1,12,1,3,4,0,1,8,1,13,7,12,2,13,1,14,1,9,1,2,1,0,1,1,1,3,1,11,1,14,10,13,
    1,4,2,0,1,11,13,13,3,14,2,13,2,14,1,15,1,2,1,8,4,14,1,15,1,12,1,9,1,13,6,14,
    1,15,1,12,1,1,8,0,1,1,5,15,1,14,1,4,1,7,5,15,1,11,4,0,1,4,1,14,4,15,1,10,
    1,0,1,11,4,15,1,5,11,0,1,5,1,10,10,15,1,13,1,8,1,3,2,0,1,5,11,15,1,13,26,15,
    1,13,1,4,4,0,1,7,6,15,1,13,1,7,19,0,1,6,8,15,1,11,1,2,4,0,1,7,3,15,1,5,
    1,4,1,13,29,15,1,11,1,1,2,0,1,2,3,15,1,9,3,0,1,1,1,13,1,15,255,0,8,0,1,1,
    1,0,1,5,1,10,1,14,12,15,1,13,2,8,2,10,3,8,1,7,2,6,1,4,1,3,1,1,7,0,1,1,
    1,0,1,11,1,15,1,3,28,0,1,4,1,14,1,15,1,5,5,0,1,6,9,15,1,14,1,8,30,0,1,6,
    6,12,1,11,2,12,1,13,1,5,3,0,1,3,5,12,1,13,2,7,1,12,2,13,2,12,1,13,1,12,6,13,
    1,12,14,13,1,11,1,13,2,14,5,15,1,5,1,1,1,0,1,1,1,11,13,15,1,12,1,2,3,0,1,1,
    1,11,4,15,1,11,1,1,2,0,1,9,1,15,1,12,20,15,1,14,1,6,15,0,1,4,47,15,1,11,1,4,
    16,0,1,1,1,13,2,15,1,14,1,4,2,0,1,1,1,9,1,15,1,14,2,13,1,14,1,13,5,15,1,14,
    1,13,1,14,19,15,1,14,1,3,1,6,6,15,1,10,1,3,1,14,6,15,1,14,1,1,3,0,1,1,1,9,
    4,15,1,14,1,1,8,0,1,1,1,5,1,1,63,0,1,1,1,7,1,14,1,11,1,4,3,0,1,1,1,7,
    1,13,7,12,1,13,1,12,1,13,1,7,3,0,1,2,1,11,5,13,1,12,4,13,1,14,1,10,1,3,1,0,
    1,3,1,12,14,13,2,14,1,13,4,14,1,2,1,10,1,15,3,14,1,15,1,10,1,8,1,15,6,14,1,15,
    1,11,9,0,1,1,5,15,1,13,1,5,1,6,1,14,4,15,1,11,5,0,1,11,4,15,1,12,1,4,4,15,
    1,14,1,2,9,0,1,3,1,9,14,15,1,14,1,9,1,4,1,1,1,9,38,15,1,13,1,4,2,0,1,6,
    6,15,1,10,1,2,19,0,1,2,1,12,6,15,1,14,1,6,6,0,1,2,1,13,2,15,1,13,14,15,1,14,
    1,13,16,15,1,3,2,0,1,1,3,15,1,9,4,0,1,12,1,15,255,0,12,0,1,6,24,15,1,14,1,11,
    1,9,1,7,1,6,1,5,1,1,4,0,1,10,1,15,1,1,28,0,1,1,1,10,1,15,1,8,5,0,1,1,
    1,13,4,15,2,14,3,15,1,12,29,0,1,1,1,5,3,12,1,11,2,12,1,6,1,5,2,12,1,11,1,2,
    2,0,1,10,5,12,1,14,1,2,1,7,1,13,5,12,1,9,5,13,1,12,1,13,1,12,12,13,1,12,1,6,
    1,14,1,13,1,14,5,15,1,13,1,2,2,0,1,5,14,15,1,5,3,0,2,1,1,12,4,15,1,11,1,2,
    1,4,1,12,24,15,1,9,1,2,13,0,1,1,1,14,44,15,1,13,1,7,18,0,1,9,3,15,1,6,3,0,
    1,4,1,14,1,15,2,13,1,14,1,13,6,15,1,14,1,13,1,14,20,15,1,5,1,2,1,14,5,15,1,13,
    1,1,1,6,7,15,1,8,4,0,1,3,1,14,4,15,1,3,74,0,1,5,1,13,1,11,1,3,3,0,1,1,
    1,8,1,13,4,12,4,13,1,12,1,11,1,5,3,0,1,1,1,10,6,13,2,12,3,13,1,14,1,6,2,0,
    1,9,14,13,3,14,1,13,1,14,1,13,1,14,1,12,1,1,1,10,1,15,3,14,1,15,1,9,1,8,1,15,
    7,14,1,9,9,0,1,1,1,14,4,15,1,14,1,3,1,2,1,14,4,15,1,11,5,0,1,7,4,15,1,14,
    1,12,4,15,1,7,8,0,1,1,1,7,1,13,17,15,1,14,1,8,1,5,1,13,38,15,1,13,1,3,1,6,
    5,15,1,13,1,6,20,0,1,2,1,10,7,15,1,10,8,0,1,11,17,15,1,13,1,5,1,10,15,15,1,10,
    2,0,1,3,1,12,2,15,1,8,3,0,1,1,1,11,1,15,255,0,11,0,1,1,1,0,1,6,1,7,14,15,
    6,14,7,15,1,12,1,10,1,8,1,7,1,6,1,2,1,9,1,12,30,0,1,5,1,15,1,10,1,1,5,0,
    1,6,4,15,1,14,1,8,1,14,2,15,1,13,1,2,28,0,1,1,1,5,1,11,1,12,1,11,2,12,1,11,
    1,3,1,0,1,7,1,12,1,13,1,9,1,0,1,1,6,12,1,10,1,4,1,9,1,13,3,12,1,13,1,10,
    1,5,1,14,1,12,6,13,1,14,11,13,1,11,1,4,1,14,1,13,1,14,6,15,1,2,2,0,1,2,1,12,
    13,15,1,8,1,1,4,0,1,2,1,12,4,15,1,12,1,13,26,15,1,12,1,5,12,0,1,1,1,9,44,15,
    1,8,18,0,1,4,1,14,2,15,1,9,3,0,1,1,1,11,1,15,2,14,3,13,5,15,1,14,2,13,21,15,
    1,7,1,0,1,10,6,15,1,8,1,0,1,10,6,15,1,14,1,1,3,0,1,1,1,9,4,15,1,7,73,0,
    1,2,1,12,1,10,1,3,4,0,1,6,1,13,7,12,1,11,1,12,1,11,1,4,3,0,1,1,1,9,1,13,
    1,12,2,13,3,12,1,8,2,12,3,13,1,4,1,0,1,2,1,11,16,13,2,14,1,13,1,14,1,15,1,10,
    1,0,1,11,1,15,4,14,2,9,1,15,7,14,1,5,9,0,1,1,1,13,5,15,1,4,1,0,1,13,4,15,
    1,12,5,0,1,4,1,14,8,15,1,14,1,3,7,0,1,4,1,10,21,15,2,13,39,15,1,12,1,14,4,15,
    1,11,1,3,20,0,1,6,1,13,1,15,1,14,1,12,1,13,4,15,1,7,8,0,1,7,18,15,1,6,1,0,
    1,12,15,15,1,2,1,0,1,4,1,10,2,15,1,8,3,0,1,1,1,8,1,15,255,0,15,0,1,6,11,15,
    1,13,1,14,9,15,2,14,7,15,1,12,2,13,1,8,1,3,28,0,1,2,1,13,1,12,1,3,5,0,1,4,
    1,13,2,15,1,13,1,15,1,3,1,8,3,15,1,8,29,0,1,4,1,11,1,12,1,11,1,12,1,13,1,10,
    1,1,1,0,1,1,1,6,1,12,1,13,2,5,5,12,1,13,2,5,1,12,2,13,1,12,2,13,1,8,1,4,
    5,13,1,14,1,5,1,4,1,9,1,14,10,13,1,12,1,5,1,8,1,14,1,13,6,15,1,10,3,0,1,5,
    13,15,1,14,1,3,5,0,1,3,1,11,33,15,1,8,1,1,11,0,1,4,44,15,1,6,17,0,1,2,1,12,
    2,15,1,11,1,1,1,0,1,1,1,0,1,6,1,15,3,14,3,13,5,15,1,14,1,13,1,14,21,15,1,8,
    1,0,1,7,1,14,5,15,1,13,2,1,1,12,6,15,1,7,4,0,1,4,1,14,3,15,1,10,73,0,1,10,
    1,12,1,2,4,0,1,1,1,11,1,13,7,12,1,13,1,10,1,5,4,0,1,8,1,13,1,12,1,13,2,12,
    2,13,1,6,1,7,3,12,1,13,1,10,1,2,1,0,1,7,18,13,3,14,1,15,1,7,1,0,1,11,1,15,
    3,14,1,13,1,7,1,10,1,15,6,14,1,13,1,2,9,0,1,1,1,12,5,15,1,5,1,0,1,12,4,15,
    1,12,5,0,1,7,9,15,1,10,1,1,6,0,1,8,1,13,68,15,1,13,1,1,19,0,1,6,1,11,1,15,
    1,11,1,6,1,4,1,3,1,10,4,15,1,4,7,0,1,3,1,11,18,15,1,12,1,1,1,4,1,14,14,15,
    1,9,1,0,1,1,1,8,2,15,1,8,4,0,1,4,1,15,255,0,16,0,1,5,1,6,9,15,1,13,1,9,
    1,3,2,4,1,5,1,7,1,11,1,13,15,15,1,13,1,9,1,3,25,0,1,1,1,0,1,9,1,15,1,3,
    5,0,1,2,1,8,2,15,1,10,1,14,1,6,1,1,1,14,2,15,1,10,29,0,1,2,1,10,3,12,1,13,
    1,9,3,0,1,2,1,5,2,12,1,11,5,12,1,13,1,3,1,6,1,14,3,12,1,13,1,11,1,3,1,7,
    1,14,5,13,2,0,1,1,1,5,1,12,10,13,1,6,1,3,1,14,1,13,1,14,5,15,1,14,1,2,2,0,
    1,2,1,12,13,15,1,7,6,0,1,9,34,15,1,11,1,3,10,0,1,2,1,13,42,15,1,14,1,1,3,0,
    1,1,13,0,1,9,2,15,1,14,1,2,2,0,2,1,1,13,1,15,1,14,4,13,5,15,1,14,2,13,1,14,
    21,15,1,8,1,0,1,2,1,13,5,15,1,14,1,6,1,0,1,5,1,14,5,15,1,13,5,0,1,9,3,15,
    1,13,72,0,1,6,1,13,1,2,5,0,1,7,8,12,1,13,1,9,1,2,1,1,3,0,1,7,1,13,5,12,
    1,13,1,9,1,0,1,10,1,12,1,13,1,12,1,13,1,6,2,0,1,10,1,14,17,13,2,14,1,13,1,14,
    1,5,1,0,1,11,1,15,3,14,1,11,1,6,1,12,6,14,1,15,1,13,11,0,1,11,5,15,1,5,1,0,
    1,11,4,15,1,12,5,0,1,10,9,15,1,5,5,0,1,1,1,11,11,15,1,12,1,8,1,6,1,5,1,12,
    52,15,1,14,1,7,1,14,1,5,19,0,1,3,1,6,1,4,1,1,2,0,1,2,1,13,3,15,1,14,1,1,
    6,0,1,3,1,12,20,15,1,6,1,0,1,10,14,15,1,14,2,0,1,6,2,15,1,8,4,0,1,2,1,14,
    255,0,18,0,1,3,1,7,1,15,1,14,6,15,1,13,1,10,1,8,1,3,2,0,1,1,1,2,2,3,1,6,
    1,7,1,11,12,15,1,12,1,3,26,0,1,8,1,14,1,2,6,0,1,5,2,15,1,8,1,12,1,9,1,0,
    1,5,2,15,1,12,1,1,28,0,1,1,1,10,4,12,1,7,3,0,1,1,1,0,1,3,1,11,5,12,1,13,
    1,9,1,2,1,9,1,14,1,12,1,13,1,12,1,13,1,9,1,0,1,9,1,14,4,13,1,11,1,1,3,0,
    1,6,1,14,9,13,1,8,1,0,1,10,1,13,1,14,6,15,1,9,3,0,1,7,13,15,1,13,1,2,3,0,
    1,1,1,12,1,14,35,15,1,13,1,6,10,0,1,8,42,15,1,13,3,0,1,6,1,7,12,0,1,4,1,14,
    2,15,1,4,4,0,1,8,2,15,1,14,3,13,1,14,5,15,1,14,2,13,1,14,21,15,1,10,1,1,1,0,
    1,10,6,15,1,11,1,1,1,0,1,8,5,15,1,14,1,4,4,0,1,6,3,15,1,14,72,0,1,11,1,3,
    5,0,1,2,1,11,7,12,1,13,1,8,1,1,4,0,1,7,8,12,2,2,2,12,2,13,1,12,1,5,1,0,
    1,3,1,12,17,13,1,14,1,13,1,14,1,13,1,14,1,4,1,0,1,11,3,14,1,15,1,9,1,4,8,14,
    1,11,11,0,1,10,5,15,1,5,1,0,1,9,4,15,1,12,5,0,1,11,8,15,1,12,1,2,4,0,1,4,
    1,12,9,15,1,10,1,5,1,3,1,2,3,0,1,2,1,8,51,15,1,9,1,5,1,13,1,12,5,0,1,2,
    1,5,18,0,1,6,4,15,1,12,6,0,1,3,1,13,21,15,1,12,1,3,1,2,1,13,13,15,1,14,2,0,
    1,3,2,15,1,9,5,0,1,13,255,0,20,0,1,8,10,15,1,14,1,12,1,8,1,1,5,0,1,1,1,2,
    1,3,1,7,1,11,9,15,1,12,1,3,22,0,1,4,1,13,1,2,1,6,1,14,1,2,6,0,1,4,2,15,
    1,7,1,10,1,11,1,4,1,0,1,9,1,15,1,14,1,5,28,0,1,1,1,11,4,12,1,7,6,0,1,5,
    5,12,1,13,1,5,1,3,3,12,1,13,1,12,1,13,1,8,1,1,1,11,2,13,2,12,1,13,1,9,4,0,
    1,4,1,14,9,13,1,10,1,0,1,5,1,14,1,13,6,15,1,14,3,0,1,2,1,12,13,15,1,6,1,0,
    1,3,1,6,1,13,39,15,1,8,9,0,1,4,42,15,1,12,2,0,1,2,1,14,1,8,1,0,1,2,1,1,
    8,0,1,2,1,12,2,15,1,8,4,0,1,2,3,15,4,13,1,14,5,15,3,13,1,14,21,15,1,10,1,1,
    1,0,1,8,6,15,1,13,1,3,1,0,1,1,1,12,5,15,1,10,4,0,1,2,1,12,2,15,1,14,1,0,
    1,2,69,0,1,7,1,5,6,0,1,7,7,12,1,13,1,7,5,0,1,5,7,12,1,13,1,5,1,0,1,5,
    3,12,1,14,1,9,1,1,1,0,1,7,3,13,1,12,16,13,1,14,2,13,1,3,1,1,1,12,3,14,1,15,
    1,9,1,3,1,15,7,14,1,9,11,0,1,7,5,15,1,5,1,0,1,7,4,15,1,11,5,0,1,11,8,15,
    1,7,4,0,1,6,1,14,7,15,1,14,1,7,1,2,1,1,8,0,1,9,50,15,1,13,1,2,1,7,1,15,
    1,4,5,0,1,12,1,2,17,0,1,7,4,15,1,9,5,0,1,3,1,13,13,15,1,12,1,9,1,14,7,15,
    1,6,1,0,1,7,13,15,1,11,2,0,1,2,1,15,1,13,1,12,1,5,3,0,1,5,1,13,255,0,21,0,
    1,1,1,9,11,15,1,13,1,10,1,4,7,0,1,1,1,2,1,6,1,11,7,15,1,12,1,2,1,0,2,4,
    18,0,1,1,1,8,1,14,2,13,1,2,6,0,1,4,2,15,1,10,1,11,1,13,1,7,1,4,1,1,1,14,
    1,15,1,7,28,0,1,2,1,10,2,12,2,11,1,6,1,2,5,0,1,8,6,12,1,3,1,5,1,13,5,12,
    1,4,1,2,4,13,1,12,1,13,1,12,1,4,3,0,1,5,1,14,8,13,1,14,1,10,1,0,1,5,1,12,
    1,13,1,14,6,15,1,8,1,0,1,1,1,0,1,8,13,15,1,10,1,0,1,8,7,15,1,14,34,15,1,10,
    1,1,7,0,1,2,1,12,41,15,1,12,1,0,1,1,1,13,1,15,1,9,11,0,1,6,2,15,1,11,1,1,
    4,0,1,9,2,15,1,14,3,13,1,14,5,15,1,14,3,13,22,15,1,11,1,2,1,0,1,4,1,14,6,15,
    1,7,2,0,1,4,1,14,4,15,1,13,1,1,4,0,1,10,3,15,1,3,69,0,1,3,1,7,6,0,1,3,
    1,11,7,12,1,6,6,0,1,11,6,12,1,13,1,8,1,0,1,2,1,9,2,12,2,13,1,7,2,0,1,8,
    1,14,2,13,1,12,14,13,1,14,3,13,1,11,1,4,1,3,1,12,3,14,1,15,1,8,1,3,1,15,7,14,
    1,6,11,0,1,4,5,15,1,5,1,0,1,6,1,14,3,15,1,11,4,0,1,1,1,12,1,15,1,7,1,14,
    4,15,1,14,1,4,3,0,1,7,7,15,1,13,1,6,1,1,6,0,1,1,1,4,1,5,1,8,1,10,1,13,
    41,15,1,14,1,11,1,14,7,15,1,9,1,2,1,15,1,9,5,0,1,11,1,13,16,0,1,1,1,10,4,15,
    1,5,4,0,1,3,1,13,13,15,1,12,1,2,1,1,1,14,7,15,1,12,1,5,1,3,1,13,12,15,1,7,
    2,0,1,2,1,14,1,13,1,6,1,2,3,0,1,9,1,11,255,0,23,0,1,10,1,14,12,15,1,12,1,7,
    1,2,8,0,1,3,1,8,1,12,5,15,1,12,1,2,1,0,1,10,1,13,1,7,1,6,1,2,16,0,1,7,
    2,15,1,10,1,1,5,0,1,3,1,13,6,15,1,13,2,14,1,4,28,0,1,2,1,11,3,12,1,11,1,2,
    6,0,1,9,4,12,1,13,1,9,1,1,1,8,1,13,3,12,1,13,1,11,1,0,1,3,6,13,1,14,1,6,
    3,0,1,5,1,14,8,13,1,14,1,11,1,1,1,0,1,7,2,14,6,15,1,12,1,0,1,1,1,0,1,3,
    1,13,12,15,1,14,1,12,7,15,2,14,35,15,1,12,1,2,7,0,1,8,41,15,1,13,1,1,1,12,2,15,
    1,13,1,3,7,0,1,2,1,0,1,3,1,14,1,15,1,13,1,3,4,0,1,2,3,15,4,13,6,15,4,13,
    22,15,1,12,1,2,1,0,1,1,1,13,6,15,1,11,1,1,2,0,1,11,4,15,1,14,1,5,4,0,1,8,
    3,15,1,4,69,0,1,6,7,0,1,7,1,13,6,12,1,6,6,0,1,4,7,12,1,11,1,2,2,0,1,10,
    3,12,1,11,1,4,1,0,1,2,1,11,1,14,1,13,2,12,14,13,1,14,2,13,1,14,1,9,1,1,1,2,
    1,12,3,14,1,15,1,8,1,3,1,15,7,14,1,4,11,0,1,2,5,15,1,5,1,0,1,4,1,14,3,15,
    1,11,4,0,1,5,1,14,1,15,1,1,1,10,4,15,1,11,1,1,2,0,1,8,6,15,1,14,1,7,1,1,
    5,0,1,4,1,9,1,12,2,14,44,15,1,10,1,2,1,7,3,15,2,14,3,15,1,14,1,4,1,11,1,14,
    1,4,4,0,1,6,1,15,1,10,15,0,1,2,1,12,4,15,1,3,3,0,1,3,1,13,13,15,1,12,1,3,
    1,0,1,2,1,10,23,15,1,3,1,0,1,2,1,5,1,13,1,12,2,1,1,2,2,0,1,3,1,6,255,0,
    25,0,1,11,1,13,12,15,1,14,1,11,1,5,1,1,8,0,1,6,1,12,4,15,1,7,1,0,1,1,1,11,
    2,15,1,14,1,6,1,1,15,0,1,9,2,15,1,13,1,2,4,0,1,7,1,15,1,14,1,8,1,12,5,15,
    1,13,1,2,28,0,1,3,1,11,2,12,1,13,1,10,7,0,1,10,1,13,3,12,1,13,1,6,1,1,1,10,
    1,12,1,13,2,12,1,13,1,10,1,0,1,5,1,14,2,12,5,13,1,1,2,0,1,6,1,14,9,13,1,12,
    1,2,1,0,1,3,1,12,1,14,7,15,1,8,1,0,1,1,1,0,1,8,21,15,1,14,38,15,1,6,6,0,
    1,5,41,15,1,14,1,12,3,15,1,14,1,4,8,0,1,1,1,10,2,15,1,5,5,0,1,11,2,15,1,14,
    4,13,5,15,1,14,3,13,1,14,22,15,1,12,1,2,1,0,1,1,1,13,6,15,1,14,1,4,2,0,1,4,
    1,14,4,15,1,8,4,0,1,6,1,14,2,15,1,5,76,0,1,3,1,11,6,12,1,6,7,0,1,9,6,12,
    1,13,1,4,3,0,1,11,2,12,1,13,1,9,2,0,1,4,1,12,2,13,1,11,18,13,1,14,1,7,1,0,
    1,3,1,12,4,14,1,5,1,3,7,14,1,13,1,2,11,0,1,2,5,15,1,7,1,0,1,2,1,14,3,15,
    1,10,4,0,1,7,1,15,1,11,1,0,1,11,4,15,1,8,2,0,1,7,6,15,1,10,1,2,4,0,1,1,
    1,6,1,12,48,15,1,8,1,0,1,5,3,15,1,14,1,2,1,4,1,14,3,15,1,11,1,5,1,15,1,7,
    4,0,1,2,2,15,1,6,14,0,1,4,1,14,3,15,1,14,1,1,2,0,1,2,1,13,13,15,1,12,1,2,
    3,0,1,4,23,15,1,9,3,8,1,14,1,13,3,7,1,8,1,7,1,6,1,8,255,0,27,0,1,12,9,15,
    1,14,4,15,1,14,1,8,1,3,1,1,7,0,1,6,1,12,2,15,1,10,1,1,1,0,1,2,1,12,3,15,
    1,11,1,2,14,0,1,6,4,15,1,5,3,0,1,5,1,15,1,10,1,0,1,5,1,14,4,15,1,12,29,0,
    1,4,1,11,3,12,1,9,6,0,1,4,1,11,5,12,1,4,1,3,4,12,2,13,1,6,1,0,1,5,1,14,
    7,13,1,10,1,1,1,0,1,6,1,14,9,13,1,12,1,5,2,0,1,6,1,13,1,14,6,15,1,13,1,2,
    2,0,1,5,1,14,16,15,1,13,2,15,2,14,39,15,1,7,5,0,1,2,1,12,45,15,1,12,1,2,1,0,
    2,1,5,0,1,5,2,15,1,8,5,0,1,5,3,15,1,14,3,13,1,14,5,15,4,13,23,15,1,13,1,3,
    1,0,1,2,1,13,7,15,1,7,1,0,1,1,1,0,1,12,4,15,1,11,4,0,1,3,1,14,2,15,1,5,
    75,0,1,1,1,7,1,13,5,12,1,6,7,0,1,2,1,11,5,12,1,13,1,8,1,1,2,0,1,5,4,12,
    1,7,2,0,1,5,3,13,1,12,18,13,1,14,1,6,1,0,1,3,1,12,3,14,1,13,2,3,7,14,1,13,
    1,2,11,0,1,2,5,15,1,5,1,0,1,2,1,14,3,15,1,8,4,0,1,9,1,15,1,4,1,2,4,15,
    1,14,1,5,1,0,1,5,1,14,4,15,1,14,1,7,4,0,1,1,1,6,1,14,49,15,1,8,1,0,1,3,
    3,15,1,14,1,5,2,0,1,4,1,14,2,15,1,14,1,10,1,14,1,13,1,3,4,0,1,14,1,15,1,13,
    1,3,13,0,1,5,4,15,1,11,1,1,1,0,1,2,1,12,13,15,1,11,1,4,1,1,4,0,1,12,2,15,
    1,14,6,15,1,14,1,11,20,15,1,14,1,12,1,10,1,7,255,0,28,0,1,11,1,12,6,15,1,14,1,13,
    1,11,1,13,5,15,1,11,1,5,1,1,6,0,1,1,1,10,1,15,1,13,1,3,1,0,1,2,1,4,1,13,
    3,15,1,13,1,3,13,0,1,7,2,14,3,15,1,5,1,0,1,3,1,11,1,15,1,5,1,0,1,1,1,12,
    4,15,1,13,1,1,28,0,1,5,4,12,1,9,6,0,1,7,5,12,1,11,1,1,1,5,1,13,4,12,1,11,
    2,3,1,8,1,13,1,12,7,13,1,8,1,0,1,6,1,14,10,13,1,9,1,1,1,0,1,1,1,8,8,15,
    1,9,3,0,1,10,15,15,1,12,1,11,1,15,2,14,41,15,1,8,5,0,1,8,45,15,1,10,8,0,1,2,
    1,13,1,15,1,11,1,2,5,0,1,13,3,15,4,13,1,14,4,15,1,14,4,13,23,15,1,13,1,4,1,0,
    1,6,1,14,7,15,1,11,1,2,2,0,1,9,4,15,1,11,4,0,1,1,1,12,2,15,1,1,75,0,1,4,
    1,11,5,12,1,6,8,0,1,8,7,12,1,5,3,0,1,7,3,12,1,11,1,2,2,0,1,6,22,13,1,14,
    1,5,1,0,1,4,1,12,2,14,1,13,1,12,1,1,1,3,1,13,6,14,1,13,12,0,1,2,1,14,4,15,
    1,5,1,0,1,1,1,14,2,15,1,14,1,5,4,0,1,9,1,15,1,3,1,6,4,15,1,11,1,1,1,3,
    1,12,4,15,1,12,1,4,4,0,1,2,1,10,50,15,1,13,1,0,1,1,1,11,3,15,1,6,4,0,1,4,
    3,15,1,14,1,12,1,15,1,7,3,0,1,2,1,11,2,15,1,12,1,1,1,0,1,2,1,4,2,7,1,3,
    6,0,1,6,4,15,1,7,1,0,1,2,1,12,13,15,1,13,1,4,5,0,1,1,1,9,9,15,1,5,1,0,
    1,11,15,15,1,14,1,11,1,10,1,7,1,2,255,0,32,0,1,1,1,10,1,12,1,15,1,14,4,15,1,7,
    1,5,1,9,1,13,2,15,1,14,2,15,1,9,1,5,6,0,1,1,1,10,1,15,1,6,3,0,1,4,4,15,
    1,13,1,3,12,0,2,9,1,12,3,15,1,14,1,2,1,6,1,15,1,11,1,2,2,0,1,11,4,15,1,14,
    1,5,28,0,1,5,4,12,1,8,1,1,5,0,1,8,4,12,1,13,1,8,1,0,1,7,1,13,4,12,1,11,
    1,0,1,3,1,11,1,13,2,12,2,13,1,12,4,13,1,7,1,9,1,14,9,13,1,14,1,8,1,0,1,1,
    1,0,1,2,1,10,7,15,1,13,1,3,2,0,1,4,1,14,13,15,1,14,1,3,1,14,1,15,3,14,8,15,
    2,14,31,15,1,8,4,0,1,5,1,14,44,15,1,8,8,0,1,9,1,15,1,13,1,3,5,0,1,6,3,15,
    1,14,3,13,1,14,5,15,3,13,1,12,1,13,23,15,1,14,1,4,1,0,1,9,4,15,1,13,3,15,1,14,
    1,4,2,0,1,3,1,14,3,15,1,12,1,1,4,0,1,11,1,15,1,13,75,0,1,1,1,7,1,13,4,12,
    1,6,8,0,1,1,1,10,2,12,1,13,3,12,1,11,1,4,3,0,1,10,2,12,1,13,1,9,1,0,1,1,
    1,0,1,7,1,13,1,12,20,13,1,14,1,5,1,0,1,4,1,12,3,14,1,11,1,0,1,3,1,12,6,14,
    1,12,12,0,1,2,1,14,4,15,1,5,1,0,1,2,1,13,2,15,1,13,1,1,4,0,1,10,1,11,1,4,
    1,11,4,15,1,8,1,1,1,11,5,15,1,5,3,0,1,1,1,4,1,13,51,15,1,5,1,0,1,8,3,15,
    1,8,6,0,1,8,5,15,1,13,1,2,3,0,1,7,3,15,1,10,1,6,1,13,3,15,1,14,1,3,5,0,
    1,9,4,15,1,4,1,1,1,11,13,15,1,13,1,14,1,7,1,1,3,0,1,3,1,9,10,15,1,3,1,0,
    1,3,12,15,2,12,1,15,1,8,1,0,2,1,255,0,35,0,1,2,1,12,6,15,1,9,1,1,1,2,1,9,
    1,13,2,15,1,14,1,15,1,13,1,7,1,1,3,0,1,1,1,0,1,2,1,13,1,9,4,0,1,7,4,15,
    1,12,1,2,11,0,1,10,2,6,1,14,3,15,1,11,1,6,1,15,1,7,1,0,2,1,1,12,5,15,1,8,
    28,0,1,6,4,12,1,7,1,1,5,0,1,8,4,12,1,13,1,7,1,0,1,9,5,12,1,10,1,0,1,1,
    5,13,1,12,1,11,1,6,3,13,1,14,11,13,1,14,1,10,4,0,1,2,1,9,7,15,1,10,1,1,2,0,
    1,9,13,15,1,10,1,2,1,15,4,14,7,15,3,14,32,15,1,7,3,0,1,2,1,12,44,15,1,7,7,0,
    1,4,2,15,1,5,5,0,1,1,1,14,3,15,1,14,3,13,1,14,5,15,5,13,23,15,1,14,1,5,1,0,
    1,11,3,15,1,14,1,7,1,11,3,15,1,7,3,0,1,12,3,15,1,13,1,2,4,0,1,11,1,15,1,9,
    75,0,1,3,5,12,1,5,9,0,1,6,3,12,1,9,3,12,1,10,1,2,2,0,1,1,1,11,3,12,1,7,
    1,0,1,1,1,0,1,6,1,14,1,12,20,13,1,12,1,4,1,0,1,4,1,12,3,14,1,11,1,0,1,2,
    1,11,1,15,5,14,1,12,12,0,1,2,1,14,4,15,1,5,1,0,1,1,1,13,2,15,1,12,5,0,1,12,
    1,6,1,0,1,13,3,15,1,14,1,5,1,8,6,15,1,7,3,0,1,1,1,12,12,15,1,12,1,9,2,8,
    1,11,3,8,1,7,1,9,29,15,1,12,1,0,1,4,3,15,1,11,1,1,7,0,1,12,5,15,1,8,1,1,
    2,0,1,2,10,15,1,13,4,0,1,2,1,12,4,15,1,1,1,9,13,15,1,9,1,3,1,14,1,9,2,0,
    1,1,1,6,1,14,11,15,1,12,2,0,1,9,8,15,1,12,1,9,1,6,1,3,1,6,1,12,1,1,255,0,
    37,0,1,1,1,0,1,2,1,7,1,13,5,15,1,13,1,3,1,0,1,4,1,9,2,15,1,14,2,15,1,10,
    1,4,2,1,3,0,1,8,1,13,1,2,4,0,1,8,4,15,1,12,1,1,1,0,1,6,1,3,7,0,1,11,
    1,6,1,0,1,13,4,15,1,14,1,12,1,2,2,0,1,1,1,13,5,15,1,9,28,0,1,6,4,12,1,6,
    6,0,1,9,1,13,4,12,1,6,1,4,1,11,4,12,1,13,1,5,1,0,1,1,1,13,1,12,3,13,1,12,
    1,13,1,1,1,6,1,14,1,13,1,12,12,13,1,11,1,2,4,0,1,1,1,8,6,15,1,14,1,5,2,0,
    1,2,1,14,12,15,1,11,1,8,2,14,1,13,1,14,7,15,4,14,17,15,1,11,1,14,13,15,1,14,1,5,
    2,0,1,1,1,10,43,15,1,14,1,5,7,0,1,12,1,15,1,8,6,0,1,7,4,15,4,13,1,14,4,15,
    5,13,1,14,24,15,1,4,1,1,1,13,3,15,1,14,1,3,1,5,1,15,1,14,1,15,1,11,1,1,2,0,
    1,10,3,15,1,12,1,1,4,0,1,10,1,15,1,3,74,0,1,1,1,7,1,13,3,12,1,5,10,0,1,9,
    2,12,1,11,1,2,2,12,1,13,1,8,1,1,2,0,1,3,1,11,2,12,1,11,1,2,3,0,1,7,1,14,
    1,12,20,13,1,11,1,2,1,0,1,3,1,12,2,14,1,13,1,11,2,1,1,9,1,15,5,14,1,12,12,0,
    1,1,1,13,3,15,1,14,1,3,1,0,1,2,1,13,2,15,1,11,5,0,1,5,1,2,1,5,4,15,1,11,
    1,7,7,15,1,9,2,0,1,1,1,10,10,15,1,13,1,9,1,6,1,3,3,0,1,5,3,0,1,3,1,9,
    29,15,1,7,1,1,1,13,2,15,1,13,1,3,8,0,1,3,5,15,1,14,1,2,3,0,1,13,10,15,1,6,
    3,0,1,4,1,14,3,15,1,12,1,6,13,15,1,10,1,1,1,0,1,8,1,13,1,1,1,4,1,11,7,15,
    1,10,1,9,5,15,1,4,1,3,1,10,8,15,1,5,2,0,1,2,2,3,255,0,42,0,1,3,1,6,1,14,
    4,15,1,13,1,4,2,0,1,5,1,12,4,15,1,14,2,11,1,7,1,3,1,0,1,3,1,14,1,4,5,0,
    1,12,4,15,1,8,1,0,1,12,1,13,1,7,5,0,1,1,1,11,1,5,1,0,1,11,5,15,1,8,1,0,
    1,1,1,0,1,2,1,13,5,15,1,9,28,0,1,6,3,12,1,13,1,9,6,0,1,9,1,13,3,12,1,11,
    1,3,1,5,5,12,1,13,1,2,1,0,1,3,1,13,2,12,4,13,1,2,1,0,1,8,1,14,1,12,13,13,
    1,5,4,0,1,1,1,0,1,5,1,14,5,15,1,12,1,2,2,0,1,9,13,15,1,13,4,14,7,15,4,14,
    17,15,1,11,1,7,1,6,1,10,12,15,1,13,1,3,1,0,1,1,1,11,43,15,1,12,1,2,6,0,1,7,
    1,15,1,11,6,0,1,2,1,13,3,15,1,14,3,13,1,14,5,15,5,13,25,15,1,4,1,5,4,15,1,14,
    1,0,1,3,1,14,3,15,1,4,2,0,1,6,3,15,1,12,1,2,4,0,1,11,1,13,75,0,1,3,1,13,
    2,12,1,13,1,6,10,0,1,4,1,11,2,12,1,9,1,0,1,8,1,12,1,13,1,8,1,1,2,0,1,5,
    3,12,1,10,4,0,1,8,1,14,1,12,19,13,1,14,1,9,1,1,1,0,1,4,1,12,2,14,1,13,1,10,
    1,1,1,0,1,8,1,15,5,14,1,11,12,0,1,1,1,13,3,15,1,10,1,1,1,0,1,1,1,14,2,15,
    1,6,7,0,1,10,4,15,1,14,1,13,7,15,1,12,2,0,1,4,9,15,1,12,1,6,1,3,6,0,1,3,
    1,0,1,1,1,8,1,14,30,15,1,2,1,8,2,15,1,14,1,4,10,0,1,7,5,15,1,9,1,1,2,0,
    1,10,10,15,1,13,3,0,1,4,4,15,1,10,1,13,12,15,1,9,1,1,2,0,1,2,1,13,1,11,1,14,
    8,15,1,7,1,1,1,13,4,15,2,13,9,15,1,13,1,4,255,0,48,0,1,3,5,15,1,13,1,5,2,0,
    1,1,1,9,7,15,1,13,1,8,1,0,1,9,1,6,5,0,1,4,5,15,1,2,1,4,2,15,1,6,4,0,
    1,2,1,12,1,4,1,0,1,5,4,15,1,13,1,2,3,0,1,3,1,13,5,15,1,9,28,0,1,5,4,12,
    1,11,1,2,5,0,1,9,1,13,3,12,1,11,1,0,1,4,1,13,5,12,2,0,1,4,3,13,1,12,2,13,
    1,14,1,2,1,0,1,1,1,9,1,14,4,13,1,12,1,13,1,12,6,13,1,7,7,0,1,3,1,10,5,15,
    1,8,2,0,1,1,1,13,13,15,2,13,2,14,6,15,5,14,18,15,1,12,1,8,2,3,1,8,1,12,10,15,
    1,8,1,0,1,2,1,11,43,15,1,10,6,0,1,1,1,14,1,13,1,2,6,0,1,8,4,15,1,13,1,12,
    1,11,1,13,1,14,4,15,1,13,2,12,1,13,1,12,1,13,25,15,1,4,1,8,4,15,1,12,1,0,1,1,
    1,10,1,15,1,14,1,15,1,6,2,0,1,3,3,15,1,12,1,2,4,0,1,5,1,3,74,0,1,1,1,8,
    1,13,1,11,1,13,1,6,11,0,1,7,3,12,1,2,1,0,1,3,2,13,1,8,3,0,1,7,3,12,1,8,
    4,0,1,8,1,13,3,12,17,13,1,14,1,9,2,0,1,4,1,12,2,14,1,13,1,9,2,0,1,5,6,14,
    1,12,12,0,1,1,1,13,3,15,1,7,2,0,1,1,1,14,1,15,1,13,1,1,5,0,1,1,1,0,1,12,
    13,15,1,14,2,1,1,10,7,15,1,13,1,7,1,2,9,0,1,2,1,10,31,15,1,13,1,3,1,14,2,15,
    1,7,11,0,1,1,1,11,5,15,1,4,2,0,1,5,11,15,1,6,2,0,1,7,4,15,1,14,12,15,1,9,
    4,0,1,7,1,14,7,15,1,8,1,5,1,15,1,11,1,0,1,8,15,15,1,8,1,11,1,6,255,0,48,0,
    2,3,4,15,1,14,1,5,1,2,1,9,1,13,9,15,1,11,1,10,1,8,1,3,5,0,1,6,4,15,1,10,
    1,0,1,13,1,15,1,14,1,3,3,0,1,5,1,10,1,2,1,0,1,2,1,14,3,15,1,13,1,3,3,0,
    1,4,1,14,5,15,1,8,28,0,1,4,1,11,4,12,1,6,5,0,1,9,1,13,2,12,1,13,1,10,1,0,
    1,7,1,13,1,12,2,13,1,12,1,9,1,2,1,0,1,6,1,14,1,12,1,9,1,10,2,13,1,14,1,2,
    2,0,1,1,1,7,1,14,11,13,1,14,1,9,8,0,1,2,1,6,1,14,3,15,1,14,1,3,2,0,1,2,
    1,14,11,15,2,13,2,14,6,15,7,14,1,15,1,13,1,14,16,15,1,13,1,7,2,1,1,4,1,8,1,13,
    7,15,1,14,1,4,1,1,1,11,43,15,1,9,6,0,1,10,1,15,1,4,6,0,1,3,1,13,4,15,1,11,
    1,8,1,12,1,14,4,15,1,14,3,13,1,12,2,13,25,15,1,5,1,9,4,15,1,7,2,0,1,5,1,15,
    1,14,1,15,1,11,1,1,1,0,1,1,1,14,2,15,1,12,1,1,80,0,1,3,3,12,1,8,12,0,1,9,
    1,13,1,12,1,10,2,0,1,2,1,12,1,13,1,7,1,0,1,1,1,0,1,9,1,13,2,12,1,4,4,0,
    1,8,1,14,1,12,19,13,1,14,1,7,2,0,1,3,1,12,2,14,1,13,1,8,2,0,1,3,1,12,5,14,
    1,12,12,0,1,1,1,13,3,15,1,6,2,0,1,2,1,14,1,15,1,12,7,0,1,1,1,13,14,15,1,6,
    1,2,7,15,1,9,1,2,10,0,1,3,1,12,32,15,1,10,1,11,2,15,1,11,13,0,1,4,5,15,1,11,
    1,1,1,0,1,1,11,15,1,13,2,0,1,9,16,15,1,9,1,1,2,0,1,2,1,10,1,14,6,15,1,12,
    1,3,1,1,1,0,1,13,1,14,1,2,1,4,7,15,2,7,5,15,1,13,1,1,1,2,2,8,255,0,49,0,
    1,2,1,4,3,15,1,14,1,8,1,4,1,6,1,5,1,8,1,13,7,15,1,14,1,13,1,2,5,0,1,2,
    1,11,4,15,1,3,1,9,2,15,1,14,1,10,1,3,1,0,1,6,1,8,3,0,1,14,4,15,1,7,1,0,
    1,1,1,0,1,7,5,15,1,14,1,5,17,0,1,1,10,0,1,3,1,11,3,12,1,13,1,10,1,1,4,0,
    1,9,3,12,1,14,1,9,1,1,1,10,2,12,1,13,1,12,1,13,1,7,2,0,1,7,1,14,1,11,1,4,
    1,8,1,14,1,13,1,14,1,4,4,0,1,4,2,13,1,12,9,13,1,11,1,3,9,0,1,3,1,11,3,15,
    1,11,1,1,2,0,1,2,1,13,10,15,3,13,1,14,5,15,1,14,1,13,5,14,1,15,1,14,1,13,1,14,
    18,15,1,13,1,6,2,0,1,1,1,4,1,9,1,14,5,15,1,10,1,1,1,11,43,15,1,6,5,0,1,5,
    1,15,1,8,7,0,1,9,4,15,1,14,1,7,1,10,1,13,1,14,4,15,3,13,2,12,1,13,1,14,11,15,
    1,14,1,13,12,15,1,9,1,12,4,15,1,2,2,0,1,3,1,14,3,15,1,3,2,0,1,13,2,15,1,12,
    80,0,1,1,1,9,1,12,1,13,1,8,1,1,11,0,1,3,1,11,2,12,1,6,2,0,1,2,1,11,1,13,
    1,7,1,0,1,1,1,0,1,9,1,13,1,12,1,11,5,0,1,6,1,14,3,12,17,13,1,14,1,6,2,0,
    1,4,1,12,2,14,1,13,1,6,2,0,1,1,1,11,1,15,4,14,1,13,1,1,11,0,1,1,1,13,2,15,
    1,13,1,3,2,0,1,3,1,14,1,15,1,8,7,0,1,5,1,14,7,15,1,14,1,9,1,13,4,15,1,11,
    1,3,6,15,1,8,1,1,10,0,1,4,1,13,33,15,1,13,2,15,1,14,1,1,14,0,1,8,5,15,1,4,
    1,0,1,1,1,13,11,15,1,5,1,1,1,12,15,15,1,8,3,0,1,7,1,14,6,15,1,14,1,7,1,1,
    3,0,1,6,1,15,2,12,6,15,1,4,1,0,1,2,1,14,4,15,1,11,1,1,1,0,1,2,1,3,1,5,
    1,1,255,0,49,0,1,4,4,15,1,4,3,0,1,1,1,8,8,15,1,11,1,1,5,0,1,4,1,14,3,15,
    1,9,1,3,1,14,3,15,1,14,1,3,1,7,1,8,3,0,1,14,4,15,1,8,1,0,1,1,1,0,1,9,
    5,15,1,13,1,1,14,0,1,2,1,1,1,4,1,12,1,5,9,0,1,2,1,11,2,12,1,10,2,11,1,5,
    4,0,1,9,1,13,2,12,1,13,1,9,1,2,5,12,1,14,1,2,2,0,1,7,1,14,1,11,1,1,1,6,
    1,15,1,12,1,14,1,6,4,0,1,1,1,11,12,13,1,7,1,1,9,0,1,1,1,6,3,15,1,6,3,0,
    1,2,1,12,8,15,2,13,1,14,1,13,1,14,4,15,1,14,2,13,1,14,2,13,2,14,1,15,1,14,1,13,
    1,14,20,15,1,13,1,5,3,0,1,1,1,6,1,13,3,15,1,14,1,6,1,11,42,15,1,13,1,2,4,0,
    1,1,1,13,1,11,7,0,1,3,1,13,4,15,1,9,1,7,2,12,4,15,1,14,5,12,1,13,12,15,1,12,
    1,11,11,15,1,14,1,12,1,14,3,15,1,13,3,0,1,1,1,10,1,15,1,14,1,15,1,5,2,0,1,12,
    2,15,1,11,80,0,1,3,1,13,1,12,1,6,13,0,1,6,3,12,1,1,3,0,1,6,1,14,1,7,1,0,
    1,1,1,0,1,9,1,13,1,12,1,10,5,0,1,6,1,13,2,12,1,13,1,12,16,13,1,14,1,6,2,0,
    1,5,1,12,2,14,1,13,1,5,3,0,1,7,1,15,5,14,1,2,11,0,1,2,1,14,2,15,1,10,3,0,
    1,5,2,15,1,3,7,0,1,9,8,15,1,11,1,1,1,9,4,15,1,14,1,9,5,15,1,7,11,0,1,5,
    1,14,37,15,1,5,15,0,1,3,1,13,4,15,1,11,2,0,1,10,11,15,1,11,1,1,1,14,14,15,1,8,
    2,0,1,4,1,13,7,15,1,14,1,4,5,0,1,7,9,15,1,2,2,0,1,8,4,15,1,9,1,1,3,0,
    1,2,255,0,52,0,1,5,2,14,1,15,1,4,4,0,1,6,8,15,1,13,1,1,5,0,1,9,4,15,1,3,
    1,13,4,15,1,10,1,9,1,5,2,0,1,1,1,14,4,15,1,7,1,0,1,1,1,0,1,11,5,15,1,10,
    14,0,1,1,1,7,1,14,2,15,1,13,1,1,8,0,1,2,1,11,2,12,1,5,1,6,1,13,1,8,4,0,
    1,8,4,13,1,10,1,2,1,14,2,12,3,13,1,1,2,0,1,7,1,14,1,11,1,1,1,4,3,13,1,6,
    1,3,3,0,1,1,1,9,1,14,10,13,1,14,1,7,12,0,1,3,1,11,2,15,1,3,2,0,1,1,1,13,
    8,15,4,13,5,15,1,13,1,14,1,13,1,14,2,13,2,14,1,15,1,14,2,13,22,15,1,12,2,2,3,0,
    1,8,3,15,1,9,1,10,42,15,1,12,5,0,1,10,1,14,1,1,7,0,1,8,4,15,1,12,1,1,2,13,
    1,14,4,15,1,13,5,12,1,13,12,15,2,11,17,15,1,7,4,0,1,6,3,15,1,10,1,1,1,0,1,12,
    2,15,1,10,79,0,1,1,1,10,1,13,1,6,14,0,1,7,1,13,1,12,1,9,4,0,1,3,1,14,1,6,
    2,0,1,1,1,10,1,13,1,12,1,7,5,0,1,6,1,13,1,12,2,13,2,12,16,13,1,5,2,0,1,3,
    1,12,1,14,2,13,1,4,3,0,1,5,6,14,1,4,11,0,1,1,1,13,1,14,1,15,1,7,3,0,1,6,
    1,15,1,13,8,0,1,10,8,15,1,9,1,0,1,1,1,12,9,15,1,8,11,0,1,6,1,14,37,15,1,11,
    17,0,1,6,5,15,1,3,1,0,1,4,11,15,1,14,1,10,1,14,13,15,1,8,1,0,1,1,1,9,7,15,
    1,13,1,7,1,14,1,7,2,0,1,1,1,6,1,14,10,15,1,9,1,2,1,0,1,3,1,14,3,15,1,7,
    255,0,59,0,1,7,1,13,1,15,1,4,4,0,1,6,1,14,7,15,1,14,1,2,4,0,1,4,1,13,3,15,
    1,6,1,11,5,15,1,9,3,0,1,4,1,14,3,15,1,14,1,6,2,0,1,5,1,14,4,15,1,14,1,4,
    12,0,1,1,1,6,1,14,5,15,1,7,9,0,1,10,1,13,1,12,2,2,1,12,1,11,1,5,3,0,1,7,
    1,13,2,12,1,13,1,10,1,3,1,15,1,12,3,13,1,12,1,2,2,0,1,6,1,14,1,10,1,2,1,3,
    1,10,2,13,1,8,5,0,1,6,1,14,1,12,9,13,1,14,1,10,1,1,13,0,1,9,2,13,1,1,1,0,
    1,8,4,15,2,14,2,15,5,13,4,15,1,14,1,13,3,14,3,13,1,14,1,15,1,14,2,13,24,15,1,11,
    1,2,1,1,1,0,1,2,3,15,1,12,1,13,42,15,1,10,4,0,1,4,1,14,1,3,7,0,1,3,1,13,
    3,15,1,14,1,2,1,10,2,12,4,15,1,14,6,12,1,14,11,15,1,14,1,10,1,12,17,15,5,0,1,4,
    1,14,3,15,1,2,1,0,1,12,2,15,1,8,40,0,1,2,38,0,1,4,1,13,1,7,14,0,1,2,1,10,
    2,12,1,5,4,0,1,2,1,12,1,6,2,0,1,2,1,11,2,12,1,5,5,0,1,6,1,13,1,12,2,13,
    2,12,1,13,1,12,2,13,1,12,11,13,1,5,2,0,1,3,1,12,1,14,2,13,1,1,3,0,1,2,1,11,
    1,15,4,14,1,6,11,0,1,2,3,14,1,9,2,5,1,2,1,9,1,15,1,9,4,1,2,0,2,1,1,11,
    8,15,1,8,2,0,1,4,1,14,7,15,1,12,1,2,10,0,1,6,10,15,1,13,1,11,1,14,25,15,1,14,
    1,2,18,0,1,10,4,15,1,12,1,0,1,2,1,14,25,15,1,7,1,1,1,6,1,14,6,15,1,14,1,8,
    1,1,1,0,1,5,1,13,1,3,1,5,1,14,7,15,1,13,1,14,3,15,1,13,3,0,1,7,1,15,1,14,
    1,15,1,3,255,0,61,0,1,8,1,15,1,7,4,0,1,5,2,15,2,10,5,15,1,4,4,0,1,9,3,15,
    1,12,1,5,5,15,1,12,1,2,1,0,1,1,1,8,4,15,1,14,1,4,2,0,1,8,5,15,1,12,2,2,
    9,0,1,2,1,4,1,14,7,15,1,13,9,0,1,9,1,13,1,12,2,2,1,6,1,14,1,7,1,1,2,0,
    1,4,1,11,2,12,1,13,1,11,1,6,1,14,4,13,1,9,1,2,2,0,1,7,1,14,1,9,2,0,1,7,
    1,13,1,12,1,10,1,1,4,0,1,4,1,14,11,13,1,12,1,4,16,0,1,5,1,2,5,15,1,5,1,7,
    1,15,1,14,2,13,1,14,1,13,1,14,3,15,1,14,4,13,1,14,3,13,1,14,1,15,1,14,2,13,1,14,
    25,15,1,10,2,2,1,13,46,15,1,6,3,0,1,1,1,11,1,7,8,0,1,8,4,15,1,4,1,5,2,12,
    1,13,4,15,1,14,6,12,12,15,1,13,1,8,1,13,16,15,1,10,5,0,1,1,1,10,3,15,1,4,1,0,
    1,12,1,15,1,14,1,5,79,0,1,9,1,6,15,0,1,4,3,12,1,1,4,0,1,1,1,10,1,7,2,0,
    1,3,1,11,2,12,1,3,5,0,1,5,5,12,2,13,1,12,2,13,1,11,1,12,9,13,1,12,1,3,2,0,
    1,4,1,12,2,14,1,11,5,0,1,8,1,15,4,14,1,8,9,0,1,1,1,3,1,10,3,14,7,15,1,14,
    1,13,1,11,1,10,1,8,1,7,1,10,1,13,9,15,1,9,3,0,1,6,7,15,1,6,10,0,1,5,1,14,
    7,15,1,14,1,12,1,7,1,0,1,8,26,15,1,7,19,0,1,5,1,14,4,15,1,3,1,1,1,11,23,15,
    1,14,1,6,1,2,1,11,7,15,1,11,1,2,3,0,1,1,1,10,8,15,1,14,1,7,1,0,1,11,3,15,
    1,14,1,2,2,0,1,3,1,13,2,15,1,3,255,0,60,0,1,1,1,0,1,8,1,12,1,7,1,2,3,0,
    1,7,1,15,1,9,1,1,1,8,4,15,1,14,1,4,2,0,1,1,1,5,1,13,2,15,1,14,1,3,6,15,
    1,5,2,0,1,12,4,15,1,12,1,2,1,0,1,2,1,12,5,15,1,13,2,15,1,8,1,2,5,0,1,1,
    1,4,1,13,10,15,1,5,8,0,1,8,2,12,1,5,1,0,1,1,1,9,1,14,1,5,3,0,1,11,1,13,
    1,12,1,14,1,11,1,8,3,13,1,12,1,13,1,6,3,0,1,7,1,14,1,9,2,0,1,5,1,12,1,13,
    1,12,1,1,4,0,1,3,1,12,4,13,1,11,6,13,1,14,1,6,16,0,1,1,1,10,4,15,1,9,1,0,
    1,7,1,15,1,14,4,13,4,15,9,13,1,14,1,15,1,14,3,13,27,15,2,9,45,15,1,13,1,1,3,0,
    1,6,1,9,1,1,7,0,1,4,1,14,3,15,1,8,1,1,3,12,1,14,4,15,1,13,5,12,1,13,12,15,
    1,11,1,5,17,15,1,4,6,0,1,6,3,15,1,8,1,0,1,13,1,15,1,13,1,2,78,0,1,4,1,6,
    16,0,1,6,1,13,1,12,1,10,1,1,5,0,1,7,1,8,2,0,1,4,1,11,1,12,1,11,1,1,5,0,
    1,5,4,12,2,13,1,12,1,13,2,12,1,10,1,11,8,13,1,14,1,11,1,2,2,0,1,4,1,12,2,14,
    1,12,5,0,1,5,5,14,1,10,7,0,1,1,1,3,1,10,1,15,6,14,23,15,1,8,3,0,1,6,1,14,
    4,15,1,11,1,2,9,0,1,3,1,13,6,15,1,13,1,10,1,5,2,0,1,7,27,15,1,6,20,0,1,9,
    4,15,1,11,1,0,1,8,22,15,1,14,1,7,1,5,7,15,1,12,1,7,3,0,1,1,1,5,1,12,7,15,
    1,14,2,13,1,3,1,0,1,7,4,15,1,7,3,0,1,8,2,15,1,3,255,0,64,0,1,9,1,4,3,0,
    1,1,1,11,1,14,1,3,1,0,1,6,1,14,3,15,1,14,1,3,1,0,1,1,1,0,1,9,3,15,1,6,
    1,12,5,15,1,10,1,1,1,0,1,13,4,15,1,11,2,0,1,8,10,15,1,12,1,4,3,0,1,3,1,10,
    12,15,1,13,2,5,1,3,2,1,3,0,1,4,2,12,1,4,2,0,1,2,1,12,1,11,1,2,2,0,1,10,
    1,13,1,12,2,13,1,12,1,13,1,12,2,13,1,14,1,2,3,0,1,6,1,15,1,9,2,0,1,2,1,11,
    2,13,1,3,1,2,3,0,1,1,1,7,4,13,1,9,1,7,5,13,1,14,1,9,1,1,15,0,1,3,4,15,
    1,13,1,2,1,3,1,14,1,15,5,13,3,15,1,14,10,13,1,15,3,14,1,13,74,15,1,12,3,0,1,2,
    1,9,1,2,7,0,1,1,1,10,1,15,1,14,1,15,1,12,1,0,1,9,1,13,2,12,4,15,1,13,6,12,
    1,13,12,15,1,9,1,3,16,15,1,11,7,0,1,4,1,14,2,15,1,12,1,1,1,13,1,15,1,12,79,0,
    1,5,16,0,1,1,1,9,2,13,1,7,6,0,1,4,1,8,2,0,1,4,1,10,1,12,1,10,6,0,1,4,
    1,11,6,12,2,13,1,12,1,9,1,11,8,13,1,14,1,10,1,2,2,0,1,4,1,12,1,14,1,13,1,12,
    5,0,1,1,1,11,4,14,1,12,1,1,4,0,1,3,1,5,1,11,1,14,1,15,5,14,26,15,1,7,3,0,
    1,6,1,14,3,15,1,7,9,0,1,2,1,12,5,15,1,13,1,9,1,3,3,0,1,5,1,14,27,15,1,10,
    20,0,1,3,1,13,4,15,2,4,21,15,1,14,1,10,1,11,6,15,1,14,1,9,1,2,1,0,1,1,1,2,
    1,5,1,11,8,15,1,13,1,6,1,3,1,14,1,6,1,0,1,1,1,13,3,15,1,11,1,0,1,1,1,0,
    1,3,1,13,1,14,1,2,255,0,70,0,1,3,1,13,1,5,2,0,1,6,1,14,3,15,1,12,1,2,2,0,
    1,4,1,14,2,15,1,11,1,9,5,15,1,14,2,3,1,14,4,15,1,8,1,0,1,3,1,13,9,15,1,14,
    1,15,1,9,1,0,1,2,1,7,1,13,15,15,1,14,1,11,1,9,1,4,1,0,1,1,1,0,1,1,1,11,
    1,12,1,6,1,1,2,0,1,2,1,13,1,7,2,0,1,7,2,13,1,12,6,13,1,14,1,4,3,0,1,6,
    1,14,1,9,1,0,1,1,1,0,1,9,1,14,1,13,1,11,1,5,1,2,3,0,1,4,1,13,1,12,2,13,
    1,12,1,2,1,11,5,13,1,12,1,3,15,0,1,13,4,15,1,7,1,0,1,10,1,15,1,14,4,13,1,14,
    2,15,1,14,11,13,1,15,1,14,3,13,1,14,73,15,1,9,2,0,1,1,1,8,1,5,8,0,1,6,3,15,
    1,13,1,3,1,4,1,12,1,13,1,12,1,13,3,15,1,14,2,11,5,12,1,14,12,15,1,8,1,4,16,15,
    1,4,7,0,1,1,1,10,2,15,1,14,1,2,1,13,1,15,1,10,96,0,1,3,1,10,2,12,1,4,6,0,
    1,3,1,7,1,1,1,0,1,4,1,11,1,12,1,8,6,0,1,3,1,11,4,12,1,13,2,12,1,13,1,11,
    1,7,1,10,1,14,7,13,1,14,1,9,1,1,2,0,1,3,1,12,2,14,1,12,6,0,1,6,1,13,3,14,
    1,13,1,2,1,0,1,1,1,5,1,8,1,12,2,15,8,14,26,15,1,7,3,0,1,5,1,13,2,15,1,9,
    1,1,8,0,1,11,4,15,1,13,1,8,1,3,2,0,1,1,1,0,1,2,1,13,28,15,1,13,1,1,20,0,
    1,8,4,15,1,11,1,2,21,15,2,14,6,15,1,11,1,5,2,0,1,2,1,8,1,11,9,15,1,11,1,4,
    2,0,1,10,1,8,2,0,1,9,3,15,1,12,4,0,1,10,1,13,1,2,255,0,71,0,2,8,3,0,1,6,
    4,15,1,9,3,1,1,13,2,15,1,13,1,8,6,15,1,4,1,8,4,15,1,14,1,3,1,1,1,9,12,15,
    2,4,1,12,20,15,1,11,1,8,1,1,2,0,1,11,1,12,1,8,1,1,3,0,1,4,1,11,1,2,1,0,
    1,4,3,13,1,12,5,13,1,12,1,4,3,0,1,5,1,14,1,9,1,0,1,1,1,0,1,7,3,13,1,10,
    1,4,3,0,1,2,1,11,1,14,1,13,1,12,1,13,1,7,1,3,5,13,1,14,1,5,14,0,1,6,4,15,
    1,12,1,1,1,5,1,14,1,15,1,14,4,13,1,14,2,15,12,13,1,15,1,14,4,13,73,15,1,4,2,0,
    1,5,1,7,8,0,1,1,1,13,3,15,1,5,1,0,1,11,1,13,2,12,4,15,1,10,1,8,5,12,1,11,
    13,15,1,5,1,4,15,15,1,10,1,1,8,0,1,8,3,15,1,6,1,14,1,15,1,5,96,0,1,4,1,12,
    2,11,1,2,6,0,1,1,1,5,1,2,1,0,1,3,1,11,1,13,1,6,6,0,1,2,1,10,8,12,1,11,
    1,6,1,9,1,14,7,13,1,14,1,8,3,0,1,3,1,12,1,13,1,14,1,11,6,0,1,1,1,12,1,15,
    2,14,1,13,1,8,1,6,1,10,1,14,1,15,9,14,1,15,1,14,27,15,1,7,1,0,1,1,1,0,1,7,
    2,15,1,14,1,4,7,0,1,8,1,15,1,14,1,15,1,14,1,8,1,3,5,0,1,1,1,9,30,15,1,2,
    20,0,1,2,1,13,3,15,1,14,1,5,1,11,26,15,1,14,1,8,1,1,1,0,1,1,1,5,1,11,1,14,
    9,15,1,10,1,1,1,0,1,1,1,0,1,5,1,12,1,2,1,0,1,2,1,14,2,15,1,13,1,1,3,0,
    1,7,1,10,1,2,255,0,71,0,2,3,4,0,1,8,3,15,1,14,1,5,1,0,1,1,1,8,2,15,1,14,
    1,10,6,15,1,7,1,11,4,15,1,12,1,0,1,3,1,14,11,15,1,11,1,7,1,13,9,15,1,14,1,9,
    1,5,1,3,2,5,1,11,1,15,1,10,1,12,4,15,1,10,1,2,1,0,1,9,1,13,1,9,5,0,1,8,
    1,6,1,0,1,1,1,11,4,13,2,12,2,13,1,10,1,1,3,0,1,3,1,15,1,10,1,1,2,0,1,2,
    1,11,1,14,1,13,1,14,1,9,1,2,1,0,1,1,1,0,1,6,1,14,3,13,1,12,1,0,1,6,1,14,
    1,13,1,12,1,13,1,14,1,9,1,4,1,1,12,0,1,13,3,15,1,14,1,5,1,2,1,13,1,15,1,14,
    5,13,2,15,13,13,1,15,1,14,4,13,45,15,1,14,26,15,1,14,1,1,1,0,1,2,1,7,1,2,7,0,
    1,1,1,8,3,15,1,9,1,1,1,6,1,14,2,12,1,13,3,15,1,12,1,5,1,10,1,13,1,11,4,12,
    12,15,1,14,1,2,1,6,14,15,1,14,1,3,9,0,1,6,1,14,2,15,1,12,1,15,1,14,1,1,96,0,
    1,5,2,12,1,8,1,1,7,0,2,4,1,0,1,3,1,11,1,13,1,4,6,0,1,1,1,9,1,13,4,12,
    3,13,1,12,1,5,1,8,1,14,7,13,1,14,1,7,3,0,1,3,1,12,1,13,1,14,1,11,7,0,1,7,
    5,14,2,15,11,14,2,15,1,14,27,15,1,7,2,0,1,3,3,15,1,12,1,2,5,0,1,5,3,15,1,11,
    1,4,7,0,1,4,31,15,1,8,1,3,1,2,19,0,1,9,4,15,1,9,1,7,25,15,1,13,1,5,2,0,
    1,5,1,11,1,14,9,15,1,11,1,5,1,1,4,0,1,1,1,12,1,5,2,0,1,11,2,15,1,14,1,6,
    1,2,2,0,1,2,1,3,255,0,79,0,1,9,1,15,1,14,1,15,1,11,1,2,1,0,1,1,1,13,2,15,
    1,12,1,14,5,15,1,13,1,14,4,15,1,7,1,1,1,11,12,15,1,13,1,14,8,15,1,13,1,6,1,3,
    1,0,1,2,1,9,2,0,1,2,1,14,1,4,1,2,1,4,1,7,1,12,2,15,1,13,1,5,1,6,1,12,
    1,11,5,0,1,1,1,9,1,2,1,0,1,9,8,13,1,8,1,1,3,0,1,1,1,14,1,10,4,0,1,3,
    1,10,1,14,1,13,1,14,1,11,1,3,2,0,1,3,1,12,4,13,1,7,1,0,1,9,5,13,1,5,12,0,
    1,7,4,15,1,12,1,0,1,7,1,15,1,14,6,13,1,15,1,14,13,13,1,15,1,14,4,13,1,14,44,15,
    2,13,25,15,1,11,1,0,1,1,1,5,1,3,8,0,1,2,1,14,2,15,1,11,1,1,1,0,1,12,1,14,
    2,12,1,14,3,15,1,6,1,5,1,13,3,12,2,11,1,14,12,15,1,13,1,0,1,8,14,15,1,7,10,0,
    1,2,1,12,4,15,1,12,97,0,1,5,1,12,1,11,1,4,8,0,2,3,1,0,1,2,1,10,1,12,1,3,
    7,0,1,9,1,13,8,12,1,3,1,7,1,14,7,13,1,14,1,7,3,0,1,3,1,12,1,13,1,14,1,11,
    7,0,1,8,18,14,31,15,1,8,1,0,1,3,1,15,1,14,1,12,1,15,1,9,4,0,1,2,1,13,1,15,
    1,14,1,7,1,1,7,0,1,1,1,12,31,15,1,14,1,13,1,12,1,11,1,8,1,5,1,1,15,0,1,3,
    1,14,3,15,1,13,1,8,24,15,1,11,1,2,1,0,1,5,1,11,1,14,10,15,1,8,1,2,7,0,1,10,
    1,8,2,0,1,5,3,15,1,8,1,1,255,0,83,0,1,2,1,13,1,15,1,14,1,15,1,5,2,0,1,11,
    2,15,2,14,10,15,1,14,1,3,1,9,22,15,1,7,1,2,1,0,1,2,1,11,1,14,1,15,1,10,1,1,
    1,0,1,12,1,7,3,0,1,2,1,3,1,8,1,15,1,14,1,10,1,12,1,11,1,2,5,0,1,2,1,4,
    1,2,1,4,5,13,1,12,1,13,1,14,1,7,4,0,1,1,1,14,1,10,1,1,4,0,1,4,1,3,1,11,
    1,14,1,13,1,11,1,8,1,1,1,0,1,8,1,14,4,13,2,2,2,12,2,13,1,14,1,7,11,0,1,2,
    1,13,1,15,3,14,1,5,1,2,1,14,8,13,1,15,14,13,1,15,1,14,5,13,44,15,1,13,1,12,1,14,
    24,15,1,6,1,1,1,3,1,4,9,0,1,9,2,15,1,14,1,5,1,0,1,6,1,15,1,13,2,12,3,15,
    1,10,1,2,1,11,2,12,1,11,1,12,2,11,13,15,1,11,1,0,1,9,13,15,1,12,1,2,11,0,1,10,
    4,15,1,7,97,0,1,4,1,12,1,10,1,2,11,0,1,1,1,9,1,12,1,1,7,0,1,7,1,13,8,12,
    1,2,1,7,1,14,7,13,1,14,1,6,3,0,1,2,1,12,1,13,1,14,1,10,6,0,1,5,1,13,5,14,
    1,10,1,9,1,12,1,14,3,15,7,14,31,15,1,8,1,0,1,12,1,15,1,6,1,4,1,14,1,6,3,0,
    1,11,1,15,1,12,1,3,9,0,1,5,37,15,1,14,1,12,1,11,1,8,1,4,13,0,1,13,4,15,1,13,
    1,14,22,15,1,7,1,0,1,2,1,11,1,14,10,15,1,14,1,4,9,0,1,2,1,10,1,3,2,0,1,13,
    2,15,1,9,255,0,85,0,1,2,1,6,2,15,1,12,1,2,1,1,1,7,3,15,1,14,10,15,1,10,1,5,
    21,15,1,10,1,1,1,0,1,5,1,12,1,14,4,15,1,1,1,0,1,9,1,11,1,1,5,0,1,2,1,7,
    1,14,1,15,1,12,1,6,1,1,5,0,2,1,1,0,1,12,6,13,1,14,1,4,4,0,1,1,1,13,1,11,
    1,1,6,0,1,1,1,5,3,13,1,12,1,6,1,2,1,11,1,14,3,13,1,10,1,0,1,4,5,13,1,6,
    10,0,1,8,1,14,3,13,1,10,1,1,1,10,1,14,7,13,1,15,15,13,2,14,5,13,1,14,21,15,1,14,
    21,15,1,13,2,12,23,15,1,14,1,0,1,1,1,4,9,0,1,3,3,15,1,9,1,0,1,2,1,12,1,15,
    2,12,1,14,2,15,1,13,1,1,1,5,1,13,1,11,1,12,1,11,1,12,1,11,1,12,13,15,1,8,1,0,
    1,9,13,15,1,9,12,0,1,8,3,15,1,14,1,3,97,0,1,6,1,12,1,7,1,1,11,0,1,1,1,10,
    1,11,1,3,7,0,1,6,8,12,1,11,1,2,1,6,1,14,8,13,1,7,1,1,2,0,1,1,1,11,1,14,
    1,13,1,9,6,0,1,10,1,14,1,3,1,12,3,14,1,8,1,0,3,2,1,4,1,7,1,11,7,14,31,15,
    1,8,1,6,1,15,1,6,1,0,1,2,1,11,1,5,1,0,1,5,1,15,1,11,1,1,9,0,1,1,1,11,
    41,15,1,14,1,13,1,12,1,9,1,3,9,0,1,5,26,15,1,13,1,1,1,2,1,10,1,14,11,15,1,9,
    1,2,11,0,1,10,1,4,2,0,1,6,2,15,1,10,255,0,87,0,1,1,1,7,1,15,1,5,1,0,1,1,
    1,14,13,15,1,8,1,14,19,15,1,14,1,3,1,2,1,7,1,13,7,15,1,6,1,0,1,4,1,12,8,0,
    1,1,1,9,1,15,1,9,8,0,1,2,1,8,1,12,5,13,1,14,1,3,4,0,1,1,1,13,1,11,1,3,
    8,0,1,1,1,6,1,12,1,14,1,13,2,10,5,13,1,3,1,0,1,6,3,13,1,14,1,8,9,0,1,1,
    1,11,1,14,3,13,1,3,1,5,1,15,8,13,1,12,15,13,2,14,5,13,1,14,21,15,1,13,1,4,1,12,
    19,15,1,13,2,12,1,13,22,15,1,12,1,0,1,2,9,0,1,3,1,11,2,15,1,12,1,1,1,0,1,7,
    1,15,1,14,2,12,3,15,1,7,1,1,2,11,1,12,2,11,1,12,1,11,1,13,12,15,1,14,1,4,1,1,
    1,11,13,15,1,9,12,0,1,4,1,14,2,15,1,10,98,0,1,6,1,13,1,4,13,0,2,10,1,1,7,0,
    1,6,8,12,1,10,1,4,1,7,9,13,1,5,3,0,1,1,1,11,1,14,1,13,1,9,5,0,1,6,1,14,
    1,4,1,0,1,6,2,14,1,15,1,10,6,0,2,1,1,5,1,14,1,9,1,12,2,14,32,15,1,12,1,15,
    1,8,2,0,1,1,1,4,1,3,1,13,1,8,1,1,10,0,1,1,1,14,45,15,1,14,1,13,1,9,1,1,
    7,0,1,14,24,15,1,9,1,1,1,9,1,14,11,15,1,14,1,5,11,0,1,1,1,0,1,3,1,5,2,0,
    1,1,1,14,1,15,1,11,255,0,93,0,1,13,13,15,1,14,19,15,1,11,1,1,1,5,1,14,7,15,1,14,
    1,15,1,13,1,0,1,2,1,13,10,0,2,14,1,5,8,0,1,3,1,12,6,13,1,3,4,0,1,1,1,11,
    1,13,1,5,10,0,1,1,1,6,1,10,1,12,6,13,1,10,2,0,1,7,1,14,3,13,1,2,8,0,1,6,
    4,13,1,9,1,1,1,11,25,13,2,14,6,13,22,15,1,11,1,0,1,6,1,14,17,15,1,13,2,12,1,11,
    1,14,21,15,1,10,11,0,1,3,2,15,1,14,1,6,1,0,1,3,1,12,1,15,1,13,2,12,2,15,1,10,
    1,0,1,7,1,13,6,11,1,14,12,15,1,14,1,1,1,2,1,12,2,15,1,14,10,15,1,10,1,1,12,0,
    1,12,2,15,1,8,98,0,1,7,1,12,1,3,13,0,1,10,1,8,8,0,1,5,8,12,1,10,1,2,1,4,
    1,12,7,13,1,12,1,3,4,0,1,11,1,14,1,13,1,8,4,0,1,2,1,11,1,10,1,1,2,0,1,12,
    2,14,1,13,1,5,7,0,1,6,1,11,3,0,1,4,1,8,1,11,1,14,31,15,1,7,4,0,1,10,1,8,
    12,0,1,1,1,12,33,15,2,14,14,15,1,9,1,1,5,0,1,8,22,15,1,14,1,6,1,9,1,14,11,15,
    1,14,1,9,1,1,9,0,1,2,1,0,1,1,1,3,2,5,1,12,2,10,1,11,2,15,1,14,1,9,1,8,
    1,5,1,2,255,0,89,0,1,9,1,13,1,14,29,15,1,14,1,9,1,6,1,13,7,15,1,13,1,8,1,0,
    1,6,1,14,1,3,1,1,1,12,1,1,9,0,1,10,1,15,1,11,1,6,7,0,1,1,3,12,3,13,1,12,
    1,3,5,0,1,8,1,13,1,6,13,0,1,1,1,3,1,7,1,12,4,13,1,4,1,0,1,1,1,8,3,13,
    1,10,7,0,1,1,1,10,1,14,3,13,1,3,1,8,1,14,3,13,1,12,1,10,1,12,19,13,2,14,6,13,
    23,15,1,7,1,0,1,1,1,8,1,14,15,15,1,13,4,12,21,15,1,7,11,0,1,10,2,15,1,10,2,0,
    1,7,2,15,1,13,1,12,1,14,1,15,1,14,1,1,1,2,1,11,1,12,6,11,13,15,1,12,1,0,1,3,
    1,13,2,15,1,13,1,14,9,15,1,11,1,2,12,0,1,11,2,15,1,10,30,0,2,1,66,0,1,7,1,9,
    1,1,13,0,1,10,1,7,8,0,1,3,1,11,7,12,1,10,2,2,1,11,7,13,1,12,1,3,4,0,1,10,
    2,13,1,8,4,0,1,6,1,14,1,3,3,0,1,4,1,15,1,14,1,15,1,8,5,0,2,1,1,9,1,10,
    1,1,1,2,1,4,2,6,1,8,1,14,31,15,1,10,4,0,1,4,14,0,1,1,1,12,32,15,1,12,1,2,
    1,6,1,12,1,14,12,15,1,13,1,5,5,0,21,15,1,13,1,10,1,13,13,15,1,7,2,1,2,2,1,1,
    1,3,3,4,1,5,1,7,1,9,1,12,2,14,12,15,1,14,1,12,2,6,255,0,89,0,1,12,1,13,26,15,
    1,14,1,10,1,11,7,15,1,13,1,7,1,0,2,1,1,0,1,12,1,9,1,1,1,11,1,2,9,0,1,3,
    1,13,3,6,7,0,1,7,1,13,1,12,3,13,1,12,1,2,5,0,1,6,1,14,1,6,16,0,1,3,1,11,
    2,13,1,14,1,10,1,1,2,0,1,8,1,14,2,13,1,4,6,0,1,4,1,12,2,13,1,14,1,11,1,1,
    4,13,1,14,2,7,1,14,1,12,9,13,1,12,8,13,2,14,6,13,1,14,23,15,1,5,2,0,1,2,1,12,
    14,15,1,13,4,12,1,13,20,15,1,6,10,0,1,1,1,14,1,15,1,14,1,2,1,0,1,3,1,13,1,15,
    1,14,2,12,2,15,1,6,1,0,1,3,1,12,6,11,1,12,13,15,1,10,1,0,1,3,1,14,2,15,1,13,
    1,14,9,15,1,12,1,2,12,0,1,8,2,15,1,12,98,0,1,8,1,6,14,0,1,10,1,4,8,0,1,1,
    1,10,1,13,5,12,1,13,1,10,1,2,1,1,1,9,6,13,1,14,1,11,1,2,4,0,1,10,1,14,1,13,
    1,7,3,0,1,1,1,11,1,9,1,1,4,0,1,10,1,14,1,15,1,11,1,3,1,2,1,4,1,7,1,8,
    1,9,1,11,3,13,1,14,2,15,1,14,34,15,1,8,19,0,1,2,1,13,31,15,1,14,1,2,2,0,1,5,
    1,9,1,12,1,13,11,15,1,9,1,2,3,0,1,11,20,15,1,14,15,15,3,14,28,15,1,13,1,6,1,1,
    255,0,88,0,1,2,1,11,1,13,24,15,1,13,7,15,1,13,1,8,1,1,5,0,1,9,1,11,1,1,1,10,
    1,5,9,0,1,1,1,11,1,9,1,0,1,4,1,2,6,0,1,1,1,13,2,12,2,13,1,11,1,2,5,0,
    1,4,1,15,1,8,17,0,1,3,1,12,2,13,1,14,1,8,2,0,1,1,1,9,1,14,1,13,1,11,1,1,
    4,0,1,1,1,7,1,14,2,13,1,14,1,3,1,9,5,13,1,3,1,8,1,14,20,13,1,14,7,13,23,15,
    1,13,1,2,2,0,1,2,1,13,13,15,1,14,1,12,1,11,1,12,1,11,1,12,20,15,1,3,10,0,1,9,
    2,15,1,8,2,0,1,7,2,15,1,14,1,12,1,13,1,15,1,11,1,0,1,1,1,9,7,11,1,13,13,15,
    1,6,1,0,1,4,3,15,1,12,1,14,9,15,1,13,1,2,12,0,1,5,1,14,1,15,1,13,97,0,1,1,
    1,9,1,6,14,0,1,9,1,2,9,0,1,9,1,13,5,12,1,13,1,9,1,2,1,0,1,8,1,14,5,13,
    1,14,1,10,1,1,4,0,1,9,2,13,1,7,3,0,1,4,1,14,1,5,2,0,1,1,1,2,1,3,1,6,
    4,14,4,15,8,14,36,15,1,9,19,0,1,3,1,14,31,15,1,7,5,0,1,1,1,7,1,12,10,15,1,12,
    1,4,2,0,1,4,69,15,1,11,1,3,255,0,89,0,1,3,1,10,1,13,28,15,1,14,1,9,1,3,7,0,
    1,6,1,13,1,0,2,5,1,0,1,1,8,0,1,4,1,12,1,3,8,0,1,1,1,10,1,12,3,13,1,10,
    1,2,5,0,1,2,1,14,1,9,18,0,1,5,3,13,1,12,1,4,2,0,1,2,1,10,2,13,1,6,4,0,
    1,3,1,12,3,13,1,12,1,3,3,13,1,12,1,14,1,6,1,4,1,12,2,13,1,12,14,13,3,12,1,13,
    1,14,7,13,1,14,23,15,1,12,1,1,1,0,1,3,1,12,14,15,2,12,1,11,1,12,1,13,19,15,1,14,
    1,1,10,0,1,13,1,15,1,13,1,1,1,0,1,2,1,12,2,15,1,13,1,11,2,14,1,2,1,0,1,3,
    1,12,7,11,14,15,1,4,1,0,1,4,3,15,1,11,1,13,9,15,1,13,1,3,12,0,1,1,1,13,1,15,
    1,13,97,0,1,1,1,7,1,4,14,0,1,8,1,2,9,0,1,8,1,13,5,12,1,13,1,9,1,1,1,0,
    1,8,6,13,1,14,1,10,5,0,1,8,2,13,1,6,2,1,1,0,1,7,1,12,2,3,1,6,1,9,1,12,
    1,14,1,15,16,14,37,15,1,8,18,0,1,1,1,10,31,15,1,10,1,4,1,6,1,7,1,8,1,6,1,3,
    2,0,1,6,1,11,10,15,1,8,1,3,1,0,1,12,69,15,1,14,1,4,255,0,90,0,1,4,1,9,1,8,
    25,15,1,9,1,4,1,0,1,1,1,3,6,4,1,10,1,14,1,3,2,2,10,0,1,1,2,9,9,0,1,4,
    4,13,1,10,1,2,5,0,1,2,1,14,1,8,19,0,1,6,1,14,1,13,1,14,1,12,1,2,2,0,1,2,
    1,12,1,13,1,12,1,3,3,0,1,6,1,14,2,13,1,14,1,4,1,11,4,13,1,11,1,1,1,5,12,13,
    1,12,7,13,1,12,10,13,24,15,1,9,1,0,1,3,1,12,14,15,1,12,1,11,2,12,1,14,19,15,1,13,
    1,1,8,0,1,1,1,6,1,14,1,15,1,7,2,0,1,6,3,15,2,12,1,15,1,6,2,0,1,9,8,11,
    13,15,1,14,1,1,1,0,1,4,3,15,1,10,1,13,9,15,1,14,1,3,13,0,1,13,1,15,1,13,18,0,
    1,1,78,0,1,2,1,6,1,2,14,0,1,3,1,1,9,0,1,8,6,12,1,13,1,9,1,1,1,0,1,7,
    6,13,1,14,1,10,5,0,1,7,2,13,1,8,1,1,1,0,1,2,1,12,1,11,1,10,1,13,2,15,18,14,
    27,15,1,9,1,14,10,15,1,8,18,0,1,9,37,15,1,14,1,10,1,6,1,2,1,0,1,4,1,8,1,14,
    8,15,1,11,1,5,1,4,60,15,1,14,10,15,1,6,255,0,92,0,1,6,1,7,23,15,1,9,1,8,1,11,
    2,12,1,13,6,14,1,15,1,12,2,10,1,9,1,8,1,6,1,3,7,0,1,6,1,10,1,2,8,0,1,2,
    2,13,2,12,1,9,1,1,5,0,1,1,1,10,1,11,1,1,19,0,1,7,1,14,1,12,1,14,1,9,1,1,
    2,0,1,4,1,14,1,13,1,10,1,1,1,0,1,2,1,10,1,14,2,13,1,11,1,7,1,12,4,13,1,5,
    1,0,1,8,1,14,3,12,10,13,1,12,16,13,25,15,1,4,1,2,1,14,14,15,1,14,2,11,1,12,20,15,
    1,12,1,1,8,0,1,1,1,11,1,15,1,13,1,1,1,0,1,2,1,13,3,15,1,11,1,14,1,10,2,0,
    1,3,7,11,1,10,1,12,13,15,1,11,2,0,1,5,3,15,1,10,1,13,10,15,1,4,13,0,1,11,1,15,
    1,14,1,1,17,0,1,1,78,0,1,3,1,5,26,0,1,6,6,12,1,13,1,9,1,1,1,0,1,6,1,12,
    5,13,1,14,1,9,5,0,1,5,2,13,1,6,1,1,1,6,1,10,1,13,1,14,1,15,20,14,28,15,1,7,
    1,4,1,12,10,15,1,7,17,0,1,7,34,15,3,14,3,15,1,13,1,9,1,6,1,2,1,4,1,6,1,13,
    8,15,1,9,1,14,58,15,1,13,2,4,1,6,1,9,1,12,1,14,4,15,1,14,1,15,1,6,255,0,93,0,
    1,6,1,7,40,15,1,13,1,10,1,8,1,4,4,0,1,2,1,9,1,7,8,0,1,1,1,7,1,13,1,12,
    1,14,1,5,7,0,1,4,1,12,1,3,20,0,1,7,1,14,2,13,1,6,3,0,1,4,1,13,1,14,1,7,
    1,0,1,4,3,13,1,14,1,10,1,12,3,13,1,14,1,10,1,1,1,2,1,10,1,14,1,12,2,13,1,12,
    4,13,2,12,11,13,1,14,2,12,6,13,25,15,1,12,1,6,1,13,15,15,2,11,1,14,20,15,1,10,9,0,
    1,1,1,13,1,15,1,7,2,0,1,5,3,15,1,14,1,11,1,13,1,3,2,0,1,9,6,11,2,10,1,13,
    13,15,1,9,2,0,1,5,3,15,1,9,1,13,10,15,1,4,13,0,1,9,2,15,1,3,96,0,1,2,1,4,
    26,0,1,3,1,10,5,12,1,13,1,9,1,1,1,0,1,4,1,11,1,12,4,13,1,14,1,8,5,0,1,3,
    1,12,1,13,2,10,3,14,1,13,22,14,27,15,1,14,1,0,1,2,1,9,10,15,1,7,16,0,1,5,38,15,
    2,14,3,15,1,13,1,9,1,7,1,6,1,5,1,11,7,15,1,14,58,15,1,14,1,9,1,4,2,1,1,2,
    1,4,1,6,1,7,1,9,1,13,1,15,2,14,1,4,255,0,94,0,1,5,1,8,41,15,1,14,1,10,1,7,
    1,1,2,0,1,4,1,10,1,2,8,0,1,3,2,12,1,14,1,8,1,1,6,0,1,5,1,13,1,4,21,0,
    1,6,3,13,1,5,3,0,1,3,1,12,1,15,1,4,1,5,1,14,1,13,1,12,1,13,3,12,2,13,1,12,
    1,4,1,0,1,4,1,12,10,13,2,12,3,13,1,12,10,13,2,12,3,13,1,14,25,15,2,14,15,15,1,13,
    1,11,21,15,1,7,9,0,1,6,2,15,1,1,1,0,1,1,1,13,3,15,2,13,1,5,2,0,1,3,6,11,
    3,10,1,14,13,15,1,6,2,0,1,6,2,15,1,14,1,9,1,13,10,15,1,4,13,0,1,6,2,15,1,3,
    96,0,1,2,1,3,26,0,1,1,1,9,5,12,1,13,1,9,1,1,1,0,1,2,1,11,1,13,1,12,3,13,
    1,14,1,8,6,0,1,12,2,13,1,14,2,13,23,14,29,15,1,4,2,0,1,6,10,15,1,6,15,0,1,6,
    33,15,1,14,1,12,2,10,1,13,8,15,1,12,1,9,1,10,1,9,1,13,67,15,1,13,1,5,1,1,3,0,
    1,1,1,2,1,6,2,15,1,14,1,3,255,0,95,0,1,4,1,3,1,10,41,15,1,12,1,7,2,0,1,7,
    1,6,8,0,1,1,1,8,3,13,1,3,6,0,1,3,1,13,1,6,22,0,1,5,2,13,1,12,1,3,3,0,
    1,2,1,6,2,10,1,14,8,13,1,10,1,2,1,0,1,5,1,14,16,13,1,12,3,13,2,12,1,13,1,14,
    1,13,1,12,2,13,3,12,1,14,42,15,1,14,1,11,21,15,1,6,9,0,1,10,1,15,1,9,2,0,1,6,
    4,15,1,13,1,9,1,1,2,0,1,10,6,11,1,10,1,11,1,12,13,15,1,14,1,3,1,0,1,1,1,9,
    2,15,1,14,1,9,1,13,10,15,1,5,13,0,1,4,2,15,1,2,97,0,1,1,27,0,1,9,5,12,1,13,
    1,8,3,0,1,10,1,13,1,12,1,13,1,12,2,13,1,7,5,0,1,5,7,13,22,14,29,15,1,11,1,1,
    2,0,1,4,1,14,8,15,1,14,1,5,6,0,1,8,1,7,6,0,1,5,31,15,1,9,1,3,3,2,1,1,
    1,2,1,3,1,5,1,8,1,12,6,15,1,14,1,13,1,14,68,15,1,14,1,11,1,1,5,0,1,5,1,13,
    1,15,1,12,1,2,255,0,96,0,1,1,1,2,1,12,41,15,1,8,1,0,1,1,1,6,1,3,8,0,1,4,
    3,13,1,7,7,0,1,8,1,9,23,0,1,4,1,12,1,14,1,11,1,1,3,0,1,1,1,9,5,13,1,12,
    3,13,1,12,1,3,2,0,1,8,1,14,1,13,2,12,5,13,1,12,12,13,1,12,1,13,1,14,1,12,1,13,
    4,12,2,13,43,15,1,14,21,15,1,2,8,0,1,1,1,12,1,15,1,2,1,0,1,1,1,12,4,15,1,13,
    1,3,2,0,1,3,1,12,4,11,4,10,1,13,13,15,1,13,2,0,1,2,1,12,2,15,1,13,1,9,1,14,
    10,15,1,5,13,0,1,2,1,14,1,15,1,2,125,0,1,8,5,12,1,13,1,8,3,0,1,8,1,13,3,12,
    2,13,1,6,4,0,1,5,9,13,20,14,31,15,1,1,3,0,1,3,1,13,8,15,1,13,1,2,5,0,1,11,
    1,15,1,12,1,7,4,0,1,4,1,14,30,15,1,7,7,0,1,5,1,10,1,13,79,15,1,13,1,1,5,0,
    1,2,1,10,1,15,1,9,1,3,255,0,97,0,2,1,1,13,40,15,1,8,1,0,2,2,8,0,1,2,1,10,
    3,12,1,2,6,0,1,5,1,11,1,1,23,0,1,3,1,11,1,14,1,10,1,1,3,0,1,4,1,14,7,13,
    1,12,1,7,2,0,1,2,1,10,1,14,1,12,4,13,2,12,2,13,1,12,7,13,1,12,4,13,1,14,2,13,
    7,12,1,14,64,15,1,2,8,0,1,3,1,14,1,13,1,1,1,0,1,5,3,15,2,14,1,8,3,0,1,10,
    4,11,2,10,1,11,2,10,1,14,13,15,1,11,2,0,1,2,1,14,2,15,1,12,1,9,1,14,10,15,1,5,
    13,0,1,1,1,14,1,15,1,2,125,0,1,7,1,11,4,12,1,13,1,7,1,0,1,1,1,0,1,7,2,12,
    4,13,1,6,3,0,1,4,1,12,7,13,1,14,1,13,20,14,31,15,1,8,4,0,1,2,1,12,8,15,1,11,
    5,0,1,5,1,14,2,15,1,10,1,1,2,0,1,3,1,14,30,15,1,8,3,0,1,1,1,5,1,11,1,14,
    66,15,1,14,1,12,2,11,1,10,1,9,1,10,1,9,1,11,1,13,2,14,5,15,1,13,1,1,4,0,2,1,
    1,6,1,15,1,8,255,0,101,0,2,14,14,15,1,12,1,10,2,8,1,6,1,11,1,8,1,5,1,4,2,3,
    3,4,1,5,1,7,1,9,1,11,1,12,1,13,3,15,1,14,1,4,1,0,1,2,1,1,8,0,1,5,1,13,
    1,11,1,13,1,4,6,0,1,4,1,11,1,3,24,0,1,1,1,10,1,14,1,9,3,0,1,7,1,14,5,13,
    1,12,1,13,1,10,3,0,1,4,9,13,3,12,3,13,2,12,1,13,1,12,5,13,2,14,2,12,1,13,5,12,
    1,14,64,15,1,2,8,0,1,7,1,15,1,7,2,0,1,13,4,15,1,11,1,2,2,0,1,3,1,11,1,10,
    3,11,4,10,1,11,14,15,1,7,2,0,1,3,3,15,1,10,1,8,1,14,9,15,1,14,1,4,14,0,1,13,
    1,15,1,2,125,0,1,4,1,11,4,12,1,13,1,8,3,0,1,6,1,12,1,13,1,12,1,13,1,12,1,13,
    1,6,1,0,1,1,1,0,1,8,1,14,3,13,1,11,1,12,3,13,1,14,1,13,1,14,1,13,16,14,32,15,
    1,14,5,0,1,1,1,10,8,15,1,8,5,0,1,11,3,15,1,12,2,0,1,3,1,13,30,15,1,7,1,0,
    1,3,1,5,1,12,63,15,1,14,1,12,1,9,1,6,1,4,1,2,4,0,1,2,1,0,1,2,2,0,1,2,
    1,6,1,1,1,6,1,10,1,14,3,15,1,13,1,1,6,0,1,4,1,13,1,3,255,0,101,0,1,1,1,13,
    1,14,12,15,1,12,1,10,1,7,1,5,1,3,1,12,1,3,13,0,1,4,1,8,1,11,1,14,1,9,1,0,
    1,2,1,1,8,0,1,3,1,11,2,12,1,11,1,1,6,0,1,9,1,6,26,0,1,8,1,14,1,4,1,0,
    1,1,1,10,1,13,2,12,2,13,1,12,1,13,1,12,1,7,3,0,1,4,1,14,7,13,1,12,2,13,2,12,
    1,13,1,12,2,13,1,12,1,13,3,12,1,13,1,12,1,13,1,14,1,13,7,12,1,13,63,15,1,14,1,2,
    8,0,1,7,1,15,1,3,1,0,1,6,5,15,1,6,1,0,1,1,1,0,1,10,1,11,1,10,1,11,6,10,
    1,13,14,15,1,3,2,0,1,3,1,15,1,14,1,15,1,9,1,7,10,15,1,9,14,0,1,1,1,13,1,15,
    1,1,125,0,1,1,1,11,4,12,1,13,1,8,3,0,1,3,1,11,3,12,2,13,1,6,2,0,1,5,1,13,
    1,14,1,11,1,10,8,13,18,14,33,15,1,7,6,0,1,9,7,15,1,14,1,5,4,0,1,6,4,15,1,11,
    1,0,1,2,1,12,30,15,1,8,1,4,1,13,61,15,1,13,1,11,1,8,1,4,15,0,1,3,1,1,1,0,
    3,1,1,6,1,12,2,15,1,12,1,1,6,0,1,5,1,12,1,2,255,0,102,0,1,3,1,12,1,14,16,15,
    1,14,1,11,1,9,1,6,1,3,1,2,1,1,10,0,1,5,1,14,1,5,11,0,1,5,1,13,1,12,1,13,
    1,2,1,1,5,0,2,7,27,0,1,7,1,2,1,0,1,2,3,12,5,13,1,12,4,0,1,7,1,14,1,12,
    9,13,3,12,1,13,1,12,1,13,1,12,1,13,1,12,2,13,1,12,1,8,1,11,1,13,8,12,1,13,47,15,
    2,14,14,15,1,13,1,1,8,0,1,8,1,14,1,2,1,0,1,13,4,15,1,10,3,0,1,2,1,13,1,11,
    8,10,1,13,13,15,1,14,1,1,2,0,1,3,1,15,1,14,1,15,2,8,10,15,1,5,14,0,1,1,1,13,
    1,14,127,0,1,10,1,11,3,12,1,13,1,7,3,0,1,1,1,10,1,12,1,13,1,12,2,13,1,6,2,0,
    1,8,1,14,1,9,1,0,1,6,9,13,17,14,33,15,1,14,1,1,6,0,1,8,7,15,1,10,1,1,4,0,
    1,12,4,15,1,9,1,1,1,11,30,15,1,14,59,15,1,14,1,12,1,10,1,6,1,1,26,0,1,7,1,14,
    1,15,1,11,1,1,5,0,1,3,1,8,1,10,1,1,255,0,103,0,1,5,1,11,1,14,20,15,1,12,1,7,
    2,4,1,3,1,1,6,0,1,6,1,9,1,1,11,0,1,6,2,13,1,9,1,1,5,0,1,4,1,8,1,1,
    29,0,1,2,2,13,1,12,4,13,1,14,1,5,3,0,1,2,1,11,1,13,1,12,9,13,2,12,1,13,3,12,
    1,13,3,12,1,13,1,11,1,7,1,9,1,13,9,12,1,14,1,15,1,14,44,15,2,14,14,15,1,12,1,1,
    8,0,1,9,1,7,1,0,1,6,1,14,3,15,1,14,1,4,3,0,1,9,1,13,8,10,1,11,1,14,7,15,
    1,14,1,13,4,15,1,10,3,0,1,6,1,15,1,14,1,15,1,7,1,8,9,15,1,11,1,1,14,0,1,1,
    2,13,127,0,1,8,2,11,2,12,1,13,1,7,4,0,1,9,1,12,1,13,2,12,1,13,1,6,1,0,1,4,
    1,12,1,7,1,1,1,7,1,14,8,13,1,14,1,13,5,14,1,13,1,14,1,15,7,14,35,15,1,7,7,0,
    1,7,7,15,1,7,4,0,1,6,5,15,1,8,1,9,90,15,1,12,1,5,2,2,1,1,27,0,1,3,1,12,
    1,15,1,9,2,1,4,0,1,2,1,6,1,8,255,0,105,0,1,6,1,10,23,15,1,13,1,11,1,6,1,5,
    1,0,1,1,2,0,1,2,1,12,1,5,12,0,1,5,1,10,1,13,1,3,6,0,1,8,1,4,29,0,1,2,
    1,14,6,13,1,12,4,0,1,3,1,14,3,13,2,12,1,13,1,12,1,13,1,12,2,13,2,12,1,13,3,12,
    1,13,5,12,1,5,1,8,1,13,9,12,1,13,1,15,2,12,43,15,2,13,14,15,1,11,1,2,8,0,1,5,
    1,2,1,0,1,13,4,15,1,7,1,0,1,1,1,0,1,3,1,13,1,11,7,10,1,9,1,12,7,15,1,14,
    1,10,1,13,4,15,1,4,3,0,1,7,1,15,1,14,1,15,1,7,1,8,9,15,1,7,16,0,2,13,127,0,
    1,3,4,12,1,13,1,6,4,0,1,8,3,12,2,13,1,6,1,0,1,8,1,11,1,3,1,9,1,14,10,13,
    5,14,1,15,1,14,1,12,1,9,1,11,6,14,4,15,2,14,29,15,1,13,1,2,1,1,6,0,1,7,6,15,
    1,12,1,2,4,0,1,13,4,15,1,14,1,13,93,15,1,13,1,10,1,6,3,5,1,3,1,2,22,0,1,1,
    1,11,1,15,1,8,1,1,6,0,1,6,255,0,107,0,1,7,1,8,25,15,1,8,1,4,1,0,1,1,1,0,
    2,8,13,0,1,1,1,6,1,5,6,0,1,6,1,5,29,0,1,2,1,14,5,13,1,14,1,5,4,0,1,4,
    1,14,2,13,1,12,7,13,12,12,1,11,1,3,1,6,1,13,9,12,1,13,1,15,1,14,1,8,1,13,10,15,
    1,14,1,13,30,15,1,13,1,12,14,15,1,9,1,2,10,0,1,6,1,14,3,15,1,13,1,3,3,0,1,9,
    1,13,8,10,1,9,1,13,7,15,1,11,1,5,4,15,1,13,1,1,3,0,1,9,3,15,1,5,1,8,8,15,
    1,12,1,2,15,0,1,1,1,14,1,12,128,0,1,11,3,12,1,13,1,7,4,0,1,6,3,12,2,13,1,5,
    1,1,1,11,1,10,1,11,1,14,12,13,2,14,1,15,1,13,1,10,1,6,1,5,1,7,1,12,1,15,5,14,
    36,15,1,8,8,0,1,7,6,15,1,7,4,0,1,7,105,15,1,13,1,11,1,9,1,7,1,6,1,5,1,3,
    1,1,16,0,1,1,1,2,1,11,1,15,1,4,255,0,116,0,1,7,1,8,24,15,1,12,1,3,1,0,1,1,
    1,2,1,9,1,4,21,0,1,2,1,5,1,1,28,0,1,2,1,13,1,12,4,13,1,12,1,1,3,0,1,1,
    1,8,1,14,4,13,2,12,1,13,4,12,1,11,1,10,9,12,1,11,1,2,1,4,11,12,1,14,1,15,1,12,
    1,5,1,14,9,15,1,14,1,9,1,10,29,15,1,13,1,11,1,14,13,15,1,9,11,0,1,12,4,15,1,6,
    1,2,2,0,1,2,2,13,9,10,1,14,6,15,1,14,1,6,1,9,4,15,1,7,3,0,1,1,1,11,3,15,
    1,5,1,8,8,15,1,8,16,0,1,2,1,14,1,11,128,0,1,8,3,12,1,13,1,7,4,0,1,3,5,12,
    1,5,1,3,15,13,1,14,1,12,1,9,1,6,1,4,1,0,1,3,1,10,7,14,37,15,1,13,1,2,8,0,
    1,6,5,15,1,9,4,0,1,1,1,13,110,15,1,12,1,10,1,8,1,6,1,4,1,1,13,0,2,2,1,12,
    1,14,1,3,255,0,117,0,1,6,1,8,23,15,1,13,1,3,2,0,1,3,1,2,22,0,1,6,1,3,28,0,
    1,2,4,13,1,12,1,13,1,5,4,0,1,2,1,12,3,13,1,12,1,13,1,12,1,13,4,12,1,11,1,9,
    1,11,1,13,8,12,1,11,1,2,1,3,1,11,10,12,1,13,2,15,1,6,1,3,10,15,1,13,1,5,1,9,
    28,15,1,13,1,10,1,14,13,15,1,7,10,0,1,5,1,14,3,15,1,10,4,0,1,7,1,15,1,11,7,10,
    1,9,1,11,7,15,1,10,1,3,1,14,4,15,1,3,3,0,1,1,1,13,3,15,1,6,1,9,7,15,1,13,
    1,4,16,0,1,4,1,14,1,8,128,0,1,3,1,11,2,12,1,13,1,7,4,0,1,1,1,9,3,12,1,13,
    1,5,1,4,1,14,12,13,1,14,1,11,1,6,1,3,1,1,2,0,1,7,1,14,1,15,1,13,6,14,38,15,
    1,8,9,0,1,8,4,15,1,9,5,0,1,6,114,15,1,13,1,11,1,8,1,5,1,2,11,0,1,1,1,4,
    2,13,1,2,255,0,118,0,1,4,1,9,7,15,1,14,1,13,13,15,1,13,1,3,25,0,2,2,28,0,1,4,
    1,14,4,13,1,12,1,1,4,0,1,2,1,13,1,12,3,13,1,12,1,13,1,12,1,13,3,12,1,11,1,9,
    9,12,1,13,1,10,1,3,1,2,1,9,1,13,10,12,3,15,1,2,1,4,10,15,1,13,1,3,1,6,16,15,
    2,14,9,15,1,13,1,10,1,13,13,15,1,9,10,0,1,10,3,15,1,14,1,2,3,0,1,2,1,12,1,15,
    8,10,1,9,1,12,6,15,1,14,1,2,1,3,4,15,1,8,4,0,1,2,1,14,3,15,1,4,1,8,7,15,
    1,11,17,0,1,6,1,15,1,6,129,0,1,11,1,12,1,11,1,13,1,8,5,0,1,2,1,11,3,12,2,6,
    1,13,1,12,8,13,1,14,1,13,1,9,1,4,1,2,3,0,1,3,1,10,10,14,38,15,1,13,1,3,9,0,
    1,10,1,15,1,14,1,15,1,7,5,0,1,1,1,14,116,15,1,14,1,13,1,11,1,5,10,0,1,1,1,4,
    1,15,1,9,1,2,255,0,118,0,1,1,1,3,1,10,5,15,1,14,1,10,1,3,1,4,1,5,1,4,3,6,
    1,7,1,8,1,14,4,15,1,11,1,2,25,0,1,3,1,1,26,0,1,1,1,11,2,13,2,12,1,14,1,5,
    5,0,1,5,1,14,6,13,5,12,1,10,1,8,1,13,8,12,1,13,1,9,1,2,1,0,1,7,1,13,10,12,
    1,13,2,15,1,11,1,0,1,6,10,15,1,12,1,1,1,4,1,13,14,15,1,14,1,13,9,15,1,13,1,11,
    1,12,1,14,12,15,1,11,1,1,8,0,1,2,1,12,3,15,1,8,4,0,1,6,1,15,1,13,3,10,1,9,
    5,10,1,14,6,15,1,10,1,0,1,8,4,15,1,4,4,0,1,2,3,15,1,14,1,3,1,9,6,15,1,14,
    1,6,17,0,1,10,1,15,1,3,129,0,1,8,2,11,1,13,1,8,1,1,5,0,1,9,3,12,1,9,1,10,
    1,13,1,12,8,13,1,9,1,4,1,1,4,0,1,5,1,12,1,15,1,14,3,13,5,14,40,15,1,9,9,0,
    1,3,1,14,2,15,1,6,6,0,1,7,119,15,1,14,1,12,1,7,1,1,9,0,1,6,1,15,1,4,255,0,
    120,0,1,1,1,11,5,15,1,14,1,9,8,0,1,2,1,8,4,15,1,10,1,1,24,0,1,1,27,0,1,4,
    1,14,4,13,1,12,1,2,4,0,1,1,1,9,3,13,1,12,2,13,5,12,1,13,1,10,1,8,1,13,8,12,
    1,13,1,8,2,0,1,5,11,12,1,13,3,15,1,6,1,0,1,5,10,15,1,12,1,0,1,2,1,9,13,15,
    1,14,1,11,1,14,8,15,1,13,2,11,1,14,12,15,1,11,1,1,8,0,1,6,3,15,1,13,1,1,3,0,
    1,2,1,11,1,15,1,10,1,9,1,10,2,9,1,10,1,9,1,10,1,9,1,10,6,15,1,14,1,1,1,2,
    1,13,3,15,1,11,1,1,4,0,1,3,3,15,1,13,1,3,1,10,6,15,1,12,1,1,17,0,1,12,1,14,
    130,0,1,4,1,11,2,12,1,8,6,0,1,5,6,12,1,13,1,12,5,13,1,9,1,3,1,1,5,0,1,7,
    3,13,1,14,3,13,5,14,40,15,1,14,1,5,9,0,1,7,2,15,1,6,6,0,1,2,47,15,1,14,1,12,
    73,15,1,13,1,6,9,0,1,8,1,14,1,2,255,0,120,0,2,1,1,13,5,15,1,7,9,0,1,5,1,14,
    3,15,1,7,52,0,1,11,1,12,1,13,1,12,1,13,1,14,1,7,5,0,1,1,1,11,3,13,1,12,1,13,
    7,12,2,9,1,13,8,12,1,14,1,8,2,0,1,2,1,10,1,13,10,12,1,14,3,15,1,2,1,0,1,5,
    10,15,1,11,2,0,1,6,1,14,11,15,1,13,1,9,1,13,8,15,1,13,2,11,1,13,12,15,1,10,1,1,
    2,0,1,4,5,0,1,9,3,15,1,5,4,0,1,6,1,15,1,12,3,10,6,9,1,12,6,15,1,7,1,0,
    1,3,4,15,1,5,5,0,1,5,3,15,1,13,1,3,1,10,6,15,1,8,17,0,1,1,2,13,130,0,1,1,
    2,11,1,12,1,8,1,1,6,0,7,12,4,13,2,11,7,0,1,9,1,13,4,14,1,10,1,9,1,14,1,13,
    4,14,41,15,1,10,1,1,8,0,1,3,1,15,1,13,1,6,7,0,1,7,44,15,1,14,1,8,1,7,1,14,
    48,15,1,12,1,11,1,13,24,15,1,12,1,1,8,0,1,12,1,11,1,1,255,0,123,0,2,14,2,15,1,10,
    10,0,1,3,1,14,3,15,1,4,50,0,1,5,2,13,1,12,2,13,1,14,1,4,5,0,1,2,1,14,3,13,
    1,12,2,13,6,12,1,9,1,10,9,12,1,14,1,8,1,0,1,1,1,0,1,8,1,13,10,12,1,13,3,15,
    1,11,2,0,1,5,10,15,1,10,2,0,1,3,1,11,10,15,1,13,1,10,1,13,8,15,1,13,2,11,1,12,
    12,15,1,11,1,1,1,0,1,8,1,12,4,0,1,2,1,12,2,15,1,11,4,0,1,2,1,12,1,15,1,11,
    1,8,1,9,1,10,5,9,1,10,1,14,5,15,1,13,2,0,1,6,3,15,1,12,1,2,5,0,1,8,3,15,
    1,12,1,2,1,11,5,15,1,14,1,2,17,0,1,6,1,15,1,9,131,0,1,9,1,11,1,12,1,8,1,1,
    6,0,1,9,9,12,1,5,1,1,1,8,5,0,1,1,1,10,1,14,1,13,3,14,1,7,1,5,2,13,5,14,
    42,15,1,6,8,0,1,1,1,12,1,13,1,2,7,0,1,2,42,15,1,13,1,6,1,1,1,9,51,15,1,12,
    1,5,1,3,1,6,1,9,1,12,1,14,21,15,1,6,1,1,5,0,1,1,1,4,1,14,1,6,255,0,124,0,
    1,1,1,13,2,14,1,3,10,0,1,3,1,13,2,15,1,14,1,3,49,0,1,10,5,13,1,14,1,5,5,0,
    1,5,1,14,2,13,1,12,1,13,7,12,1,11,1,8,1,11,9,12,1,14,1,8,2,0,1,1,1,7,12,12,
    4,15,1,7,2,0,1,4,1,14,9,15,1,11,1,3,2,0,1,6,9,15,1,12,1,11,1,12,1,14,7,15,
    1,13,3,11,1,14,11,15,1,10,1,0,1,5,1,15,1,12,4,0,1,5,1,14,2,15,1,1,4,0,1,5,
    2,15,1,7,1,4,7,9,1,11,6,15,1,5,1,0,1,1,1,12,3,15,1,7,6,0,1,10,3,15,1,11,
    1,2,1,11,5,15,1,11,18,0,1,9,1,15,1,4,131,0,1,6,2,11,1,9,1,1,6,0,1,3,1,13,
    6,12,1,9,1,1,2,0,1,6,1,3,3,0,1,2,1,11,1,14,2,13,1,14,1,12,2,3,1,15,7,14,
    42,15,1,12,1,2,8,0,1,9,1,11,9,0,1,7,38,15,1,14,1,11,1,4,1,0,1,1,1,12,55,15,
    1,7,1,1,2,0,1,3,1,7,1,11,2,13,1,14,16,15,1,13,1,4,2,1,3,0,1,3,1,8,1,14,
    1,3,255,0,125,0,1,2,1,14,1,6,11,0,1,2,1,12,2,15,1,11,1,1,47,0,1,2,5,13,1,12,
    1,11,1,6,5,0,1,9,2,13,2,12,1,13,2,12,1,13,4,12,1,11,1,8,1,11,9,12,1,13,1,7,
    3,0,1,2,1,11,11,12,1,14,3,15,1,13,1,2,2,0,1,2,1,11,9,15,1,9,2,0,1,3,1,11,
    8,15,1,12,2,10,1,14,7,15,1,13,3,11,1,13,11,15,1,11,1,2,1,14,1,15,1,13,4,0,1,5,
    1,14,1,15,1,8,4,0,1,1,1,11,1,15,1,13,1,3,1,2,7,9,1,12,5,15,1,12,2,0,1,2,
    3,15,1,13,1,3,5,0,1,1,1,12,3,15,1,9,1,2,1,12,5,15,1,4,17,0,1,1,1,11,1,15,
    1,1,131,0,1,3,2,11,1,9,1,1,6,0,1,1,1,11,4,12,1,11,1,5,4,0,2,4,2,0,1,2,
    1,11,1,14,3,13,1,10,1,0,1,2,1,13,8,14,43,15,1,8,8,0,1,6,1,9,9,0,1,3,1,14,
    35,15,1,14,1,9,1,2,2,0,1,2,1,13,58,15,1,9,1,3,1,1,4,0,1,4,1,9,1,11,2,13,
    1,14,13,15,1,9,1,5,1,2,4,0,1,10,1,12,1,1,255,0,125,0,1,3,1,6,12,0,1,3,1,12,
    2,15,1,6,47,0,1,7,4,13,1,14,1,11,1,3,1,7,1,3,4,0,1,3,1,14,5,13,6,12,1,10,
    1,7,10,12,1,13,1,7,4,0,1,8,1,13,11,12,4,15,1,11,1,0,1,1,2,0,1,8,1,13,8,15,
    1,8,2,0,1,11,8,15,1,11,1,9,1,10,1,13,7,15,1,13,3,11,1,12,8,15,2,14,1,15,1,11,
    1,13,2,15,1,14,1,5,1,0,1,1,1,0,1,6,1,15,1,14,1,1,4,0,1,5,2,15,1,8,1,0,
    1,1,1,8,6,9,1,13,5,15,1,3,2,0,1,5,3,15,1,9,6,0,1,1,1,13,3,15,1,7,1,1,
    1,13,4,15,1,12,19,0,2,11,1,1,131,0,1,1,1,10,1,12,1,9,1,2,7,0,1,10,3,12,1,9,
    1,2,6,0,1,2,1,0,1,2,1,10,1,13,1,12,1,14,1,12,1,7,1,0,1,2,1,12,1,13,8,14,
    16,15,3,14,25,15,1,4,7,0,1,5,1,6,10,0,1,8,35,15,1,8,3,0,1,2,1,13,61,15,1,10,
    1,4,1,1,6,0,1,2,1,6,1,9,1,11,1,12,1,13,9,15,1,14,1,4,5,0,1,3,1,14,1,8,
    255,0,140,0,1,3,1,12,1,15,1,14,1,2,46,0,1,11,4,13,1,14,1,8,1,0,1,5,1,4,4,0,
    1,1,1,9,5,13,1,12,1,11,4,12,1,10,1,7,1,13,10,12,1,6,4,0,1,3,1,11,2,12,1,9,
    8,12,1,14,3,15,1,14,1,6,4,0,1,3,1,9,1,13,7,15,1,7,1,5,1,14,7,15,1,14,1,11,
    2,10,1,12,7,15,1,13,4,11,1,14,15,15,1,8,1,0,1,1,1,0,1,6,1,15,1,6,4,0,1,1,
    1,11,1,15,1,13,1,3,2,0,1,6,1,10,4,9,1,10,5,15,1,8,3,0,1,10,2,15,1,14,1,4,
    6,0,1,1,4,15,1,6,1,2,1,13,4,15,1,5,19,0,1,10,1,4,132,0,1,1,1,7,1,12,1,9,
    1,2,6,0,1,2,3,12,1,8,1,1,8,0,1,1,1,9,1,14,1,13,1,14,1,11,1,5,1,0,1,2,
    1,11,1,13,1,14,1,13,9,14,10,15,7,14,25,15,1,11,1,1,6,0,1,1,1,2,10,0,1,8,35,15,
    1,7,1,0,2,1,1,11,64,15,1,9,1,4,1,1,2,0,1,1,2,0,1,1,3,0,1,3,1,6,1,8,
    1,10,1,12,6,15,1,13,1,2,4,0,1,3,1,5,1,15,255,0,141,0,1,3,1,14,1,15,1,10,45,0,
    1,3,1,12,5,13,1,6,1,0,1,1,1,2,5,0,1,2,2,13,4,12,1,8,1,10,3,12,1,11,1,8,
    1,13,10,12,1,5,5,0,1,8,2,12,1,8,1,10,8,12,4,15,1,13,1,3,5,0,1,4,1,10,1,12,
    1,14,14,15,1,14,1,11,3,10,1,14,6,15,1,14,4,11,1,13,14,15,1,14,1,4,3,0,1,7,1,12,
    1,1,4,0,1,3,2,15,1,9,1,0,1,1,1,0,1,6,5,9,1,11,4,15,1,13,1,2,3,0,1,14,
    2,15,1,11,1,1,6,0,1,4,3,15,1,14,2,3,1,14,3,15,1,13,1,1,19,0,1,3,134,0,1,3,
    1,12,1,9,1,2,6,0,1,8,1,12,1,13,1,10,1,1,9,0,1,9,1,14,1,12,1,13,1,9,1,3,
    1,0,1,2,1,10,2,13,24,14,1,15,2,14,27,15,1,6,17,0,1,1,1,10,35,15,1,7,2,0,1,7,
    67,15,1,10,1,5,12,0,1,2,1,8,6,15,1,11,1,4,1,2,4,0,1,8,255,0,142,0,1,5,1,14,
    1,15,1,4,44,0,1,7,1,12,4,13,1,11,1,2,8,0,1,1,1,7,1,14,1,13,1,12,2,13,1,5,
    1,6,3,12,1,10,1,9,10,12,1,11,1,3,5,0,1,2,1,11,1,13,1,10,1,3,1,13,7,12,1,14,
    4,15,1,10,1,1,6,0,1,2,1,5,1,6,1,8,1,10,1,12,1,14,9,15,1,14,4,10,1,13,6,15,
    1,14,4,11,1,12,14,15,1,13,4,0,1,9,1,7,5,0,1,7,1,15,1,12,1,3,3,0,1,6,5,9,
    1,12,4,15,1,7,3,0,1,2,3,15,1,7,7,0,1,6,3,15,1,11,1,0,1,5,1,14,3,15,1,5,
    155,0,1,2,1,11,1,10,1,3,6,0,1,11,2,12,1,9,9,0,1,6,1,14,1,12,1,13,1,8,1,1,
    1,0,1,1,1,9,1,14,2,13,2,14,1,13,25,14,26,15,1,14,1,2,16,0,1,3,1,14,35,15,1,6,
    1,0,1,4,1,13,68,15,1,14,1,9,1,4,1,0,2,1,7,0,1,1,1,0,1,6,6,15,1,10,1,4,
    1,1,3,0,1,2,255,0,143,0,1,9,1,15,1,13,1,1,43,0,1,10,4,13,1,14,1,9,10,0,1,2,
    4,12,1,13,1,4,1,3,3,12,2,11,10,12,1,11,1,2,6,0,1,8,1,12,1,11,1,2,1,6,1,13,
    7,12,4,15,1,14,1,5,10,0,1,1,1,2,1,8,9,15,1,14,4,10,1,11,6,15,1,14,5,11,14,15,
    1,11,4,0,1,6,1,4,5,0,1,10,1,15,1,7,4,0,1,5,5,9,1,14,3,15,1,12,1,1,3,0,
    1,7,2,15,1,12,1,1,7,0,1,8,3,15,1,9,1,0,1,6,3,15,1,13,156,0,1,1,1,8,1,11,
    1,4,5,0,1,2,1,12,1,9,1,5,1,11,1,1,7,0,1,3,2,13,1,14,1,9,1,1,2,0,1,8,
    1,14,5,13,26,14,27,15,1,10,16,0,1,5,35,15,1,14,1,4,1,0,1,11,71,15,1,14,1,9,1,3,
    11,0,1,4,5,15,1,13,1,4,4,0,1,1,255,0,143,0,1,1,1,12,1,15,1,8,43,0,1,10,5,13,
    1,7,11,0,1,6,1,13,2,12,1,13,1,4,1,0,6,12,1,13,1,9,1,10,5,12,1,13,1,10,1,1,
    6,0,1,1,2,12,1,7,1,0,1,10,7,12,1,14,4,15,1,13,1,3,11,0,1,9,10,15,1,12,4,10,
    6,15,1,13,5,11,1,14,13,15,1,7,3,0,1,1,1,5,1,2,4,0,1,3,1,13,1,12,1,1,4,0,
    1,4,3,9,1,8,1,9,4,15,1,5,4,0,1,12,2,15,1,9,8,0,1,10,3,15,1,8,1,0,1,7,
    3,15,1,4,157,0,1,4,1,12,1,4,5,0,1,6,1,11,2,2,1,8,1,2,7,0,1,11,2,13,1,9,
    1,1,2,0,1,7,1,14,8,13,20,14,1,12,3,14,28,15,1,6,14,0,1,1,1,11,35,15,1,13,1,2,
    1,4,1,14,5,15,1,10,1,14,25,15,1,13,1,12,12,15,1,10,1,12,25,15,1,13,1,8,1,1,10,0,
    1,4,5,15,1,12,1,7,1,2,255,0,147,0,1,2,1,15,1,14,1,1,42,0,1,10,4,13,1,12,1,3,
    11,0,1,2,1,10,1,12,2,13,1,7,1,2,1,7,5,12,1,14,1,4,1,7,1,13,4,12,1,13,1,10,
    1,1,7,0,1,7,1,13,1,10,1,1,1,4,7,12,1,11,1,14,4,15,1,10,1,1,9,0,1,3,1,13,
    10,15,1,12,1,9,2,10,1,11,6,15,1,13,2,11,1,10,1,11,1,10,1,14,12,15,1,14,1,2,3,0,
    2,2,5,0,1,2,1,13,1,6,5,0,1,3,1,8,1,9,2,8,1,13,3,15,1,9,1,1,3,0,1,3,
    2,15,1,13,1,3,8,0,1,12,2,15,1,13,1,5,1,0,1,7,2,15,1,12,156,0,1,2,1,0,1,3,
    1,12,1,4,5,0,2,9,1,0,1,1,1,6,1,3,6,0,1,6,2,13,1,10,1,1,2,0,1,5,1,12,
    8,13,1,14,1,13,18,14,1,12,1,11,3,14,28,15,1,14,1,2,13,0,1,3,36,15,1,12,1,1,1,9,
    5,15,1,8,1,5,26,15,1,13,1,9,1,13,11,15,1,13,1,3,1,12,8,15,1,9,1,8,16,15,1,12,
    1,3,10,0,1,4,1,14,4,15,1,13,1,2,255,0,148,0,1,7,1,15,1,9,42,0,1,10,3,13,1,14,
    1,10,13,0,1,6,1,13,2,12,1,11,1,1,1,2,1,13,4,12,1,13,2,8,5,12,1,13,1,9,8,0,
    1,1,1,10,1,12,1,7,1,0,1,6,1,13,6,12,1,13,5,15,1,7,9,0,1,5,12,15,1,11,2,10,
    1,13,6,15,1,13,1,10,3,11,1,10,1,14,12,15,1,12,12,0,1,4,6,0,1,3,1,7,3,8,3,15,
    1,13,1,2,4,0,1,6,2,15,1,12,9,0,1,13,2,15,1,11,2,0,1,10,2,15,1,4,158,0,1,2,
    1,10,1,5,5,0,1,10,1,6,2,0,1,1,6,0,1,1,1,12,1,13,1,11,1,1,2,0,1,4,1,12,
    10,13,1,14,1,13,16,14,1,13,1,8,1,13,3,14,29,15,1,12,13,0,1,3,36,15,1,10,1,4,1,13,
    4,15,1,9,1,1,1,9,26,15,1,14,1,6,1,10,12,15,1,5,1,1,1,14,7,15,1,14,1,4,1,2,
    1,8,15,15,1,14,1,7,10,0,1,4,1,14,4,15,1,8,1,3,255,0,148,0,1,13,1,12,42,0,1,10,
    4,13,1,9,13,0,1,1,1,9,1,13,1,12,1,13,1,1,1,0,1,10,5,12,1,4,1,2,1,11,5,12,
    1,9,9,0,1,2,1,12,1,11,1,2,1,0,1,9,1,13,5,12,1,11,1,14,5,15,1,3,8,0,1,6,
    12,15,1,12,2,10,1,14,6,15,1,13,1,10,4,11,1,14,12,15,1,6,19,0,1,3,1,9,2,8,1,9,
    3,15,1,7,5,0,1,11,1,15,1,14,1,5,1,1,8,0,1,14,2,15,1,9,1,0,1,3,1,12,1,15,
    1,12,1,1,159,0,1,8,1,6,4,0,1,2,1,11,1,5,9,0,1,8,1,13,1,11,1,2,2,0,1,3,
    1,11,1,12,1,13,1,12,9,13,17,14,1,13,1,3,4,14,30,15,1,9,12,0,1,3,36,15,1,8,1,6,
    4,15,1,9,2,0,1,13,14,15,1,14,12,15,1,3,1,8,12,15,1,12,2,1,1,13,7,15,1,12,1,1,
    1,2,1,6,16,15,1,9,10,0,1,3,1,14,4,15,1,5,255,0,148,0,1,5,1,13,42,0,1,9,1,12,
    2,13,1,12,1,8,14,0,1,4,3,12,1,7,1,0,1,5,5,12,1,4,1,0,1,9,1,13,4,12,1,9,
    10,0,1,5,1,13,1,7,1,0,1,1,1,9,1,13,4,12,1,11,1,12,5,15,1,13,1,5,7,0,1,6,
    12,15,1,14,1,10,1,11,7,15,1,12,1,10,3,11,1,14,12,15,1,14,1,3,19,0,1,3,1,9,2,8,
    1,12,2,15,1,11,5,0,1,1,1,13,1,15,1,12,9,0,1,2,2,15,1,14,1,6,1,0,1,4,1,14,
    1,15,1,6,160,0,1,5,1,6,4,0,1,4,1,11,1,5,9,0,1,11,1,12,1,5,1,0,1,1,1,4,
    1,10,1,13,3,12,1,13,1,12,6,13,1,14,1,13,16,14,1,12,1,1,1,15,3,14,24,15,1,14,6,15,
    1,5,11,0,1,3,36,15,1,10,1,9,3,15,1,10,1,1,1,0,1,1,14,15,1,12,1,9,12,15,1,5,
    1,4,1,14,12,15,1,3,1,0,1,2,1,14,7,15,1,8,1,0,1,2,1,4,16,15,1,10,10,0,1,3,
    1,13,3,15,1,14,1,2,255,0,147,0,1,2,1,12,42,0,1,8,1,12,2,13,1,12,1,5,15,0,1,7,
    1,14,1,12,1,10,1,0,1,2,1,11,3,12,1,11,1,4,1,0,1,4,1,11,3,12,1,13,1,9,11,0,
    1,7,1,13,1,6,1,0,1,3,1,10,1,11,4,12,1,11,1,13,5,15,1,9,7,0,1,5,1,14,12,15,
    1,10,1,12,7,15,1,12,2,10,1,11,14,15,1,12,20,0,1,4,3,8,1,14,1,15,1,14,1,4,5,0,
    1,3,1,14,1,15,1,7,9,0,1,5,2,15,1,13,1,1,1,0,1,6,1,15,1,12,1,2,160,0,1,5,
    1,4,4,0,1,6,1,11,1,3,8,0,1,6,1,11,1,7,2,0,1,1,1,9,1,13,2,12,2,13,1,12,
    7,13,1,14,2,13,15,14,1,9,1,2,1,15,3,14,13,15,1,14,1,12,1,14,8,15,2,12,5,15,1,12,
    1,2,10,0,1,3,36,15,2,10,3,15,1,2,2,0,1,3,5,15,1,14,1,9,1,13,6,15,1,7,1,9,
    12,15,1,6,1,0,1,12,12,15,1,9,1,1,1,0,1,2,1,14,7,15,1,4,2,0,1,4,1,14,4,15,
    2,12,9,15,1,9,9,0,1,1,1,6,1,12,3,15,1,12,1,1,255,0,146,0,1,2,1,11,42,0,1,4,
    1,12,2,13,1,11,1,2,15,0,1,3,1,12,1,13,1,12,1,1,1,0,1,8,3,12,1,10,1,2,2,0,
    1,10,1,13,3,12,1,11,1,3,10,0,1,1,1,10,1,12,1,4,1,0,1,4,1,11,3,12,1,11,2,10,
    1,13,5,15,1,4,6,0,1,3,1,12,12,15,1,13,1,14,6,15,1,14,1,10,1,11,1,13,15,15,1,6,
    20,0,1,5,2,8,1,9,2,15,1,8,6,0,1,8,1,15,1,14,1,1,9,0,1,6,2,15,1,11,2,0,
    1,7,1,15,1,6,161,0,2,1,3,0,1,1,1,8,1,11,1,1,7,0,1,1,1,9,1,11,3,0,1,7,
    1,13,4,12,11,13,7,14,2,13,7,14,1,6,1,2,1,15,4,14,13,15,1,7,1,13,9,15,1,7,1,12,
    5,15,1,10,1,1,9,0,1,3,36,15,1,9,1,10,2,15,1,11,1,1,2,0,1,10,5,15,1,5,1,7,
    6,15,1,11,1,4,1,14,12,15,1,7,1,0,1,9,12,15,1,14,1,5,2,0,1,4,1,14,6,15,1,13,
    1,2,2,0,1,3,1,13,4,15,1,8,1,10,9,15,1,7,9,0,1,1,1,5,1,11,3,15,1,9,255,0,
    146,0,1,1,1,6,42,0,1,1,1,11,2,13,1,10,1,1,16,0,1,7,2,12,1,5,1,0,1,3,1,13,
    2,12,1,10,1,3,2,0,1,5,3,12,1,11,1,12,1,6,11,0,1,1,2,10,1,2,1,0,1,6,5,11,
    1,7,1,6,1,14,4,15,1,14,1,2,5,0,1,1,1,11,20,15,1,14,1,11,1,14,15,15,1,14,1,2,
    20,0,1,5,1,8,1,7,1,12,1,15,1,13,1,1,6,0,1,12,1,15,1,10,10,0,1,9,2,15,1,8,
    1,0,1,2,1,11,1,14,1,3,166,0,1,2,1,9,1,10,8,0,1,5,1,12,1,5,2,0,1,4,1,13,
    8,12,11,13,3,14,1,15,1,12,1,9,7,14,1,4,1,2,1,15,4,14,13,15,1,7,1,9,9,15,1,9,
    1,7,6,15,1,8,9,0,1,3,36,15,1,9,1,10,2,15,1,5,3,0,1,14,4,15,1,8,1,0,1,10,
    6,15,1,5,1,3,13,15,1,7,1,0,1,4,1,13,12,15,1,5,3,0,1,4,1,14,6,15,1,10,3,0,
    1,3,1,13,3,15,1,14,1,4,1,8,9,15,1,4,9,0,1,2,1,6,1,11,3,15,255,0,191,0,1,11,
    2,13,1,10,17,0,1,2,1,10,1,12,1,9,1,0,1,1,1,10,2,12,1,10,1,2,2,0,1,1,1,11,
    3,12,1,13,1,8,12,0,1,3,1,11,1,9,1,1,1,0,1,5,3,12,2,11,1,6,1,5,1,13,4,15,
    1,11,6,0,1,9,6,15,2,14,30,15,1,11,21,0,1,6,1,9,1,7,1,14,1,15,1,5,6,0,1,2,
    1,14,1,15,1,3,10,0,1,11,1,15,1,14,1,4,1,0,1,4,1,15,1,8,168,0,1,9,1,8,8,0,
    1,8,1,11,2,0,1,4,10,12,10,13,5,14,1,9,1,6,1,15,6,14,1,2,1,3,1,15,4,14,13,15,
    1,12,1,2,1,14,9,15,1,3,1,7,5,15,1,14,1,5,8,0,1,2,1,13,34,15,1,14,1,8,1,12,
    2,15,1,3,2,0,1,1,1,14,3,15,1,7,1,0,1,3,1,13,5,15,1,13,1,0,1,6,13,15,1,7,
    2,0,1,12,12,15,1,12,4,0,1,5,1,14,6,15,1,7,3,0,1,3,1,12,3,15,1,12,1,0,1,7,
    8,15,1,12,1,1,9,0,1,3,1,6,1,11,2,15,255,0,191,0,1,9,1,13,1,14,1,10,18,0,1,4,
    1,12,1,11,2,0,1,4,1,12,1,13,1,9,1,1,2,0,1,1,1,5,4,12,1,11,1,4,12,0,1,5,
    1,12,1,6,2,0,1,7,1,14,2,13,2,14,1,5,1,2,1,12,4,15,1,8,5,0,1,7,6,15,1,13,
    1,10,30,15,1,6,20,0,1,1,1,7,1,8,1,9,1,14,1,9,6,0,1,1,1,7,1,15,1,11,11,0,
    1,13,1,15,1,13,2,0,1,5,1,15,1,3,168,0,1,9,1,5,7,0,1,2,1,11,1,5,1,0,1,2,
    6,12,1,13,1,11,4,12,11,13,2,14,1,12,1,4,1,9,1,15,6,14,1,0,1,3,1,15,4,14,14,15,
    1,1,1,6,9,15,1,10,1,0,1,8,5,15,1,13,1,2,7,0,1,1,1,11,34,15,1,13,1,8,1,13,
    1,15,1,13,1,2,2,0,1,5,2,15,1,14,1,7,2,0,1,6,6,15,1,7,1,0,1,9,13,15,1,8,
    2,0,1,9,13,15,1,3,4,0,1,6,1,14,6,15,1,4,3,0,1,2,1,12,1,15,1,14,1,15,1,11,
    1,0,1,6,1,14,7,15,1,5,10,0,1,3,1,5,1,10,1,15,255,0,191,0,1,5,1,12,1,13,1,10,
    19,0,1,10,1,12,1,2,1,0,1,2,1,13,1,12,1,9,1,1,4,0,1,11,1,12,1,11,2,12,1,7,
    1,1,11,0,1,1,1,7,1,12,1,5,2,0,1,6,5,15,1,4,1,1,1,8,2,15,1,14,1,15,1,5,
    4,0,1,6,6,15,1,14,1,8,1,13,29,15,1,2,20,0,1,1,1,7,1,8,2,13,1,1,6,0,1,1,
    1,11,1,15,1,5,11,0,1,13,1,15,1,10,2,0,1,9,1,11,169,0,1,9,1,2,7,0,1,6,1,11,
    1,1,1,0,1,9,5,12,1,13,1,10,1,8,4,12,10,13,2,14,1,15,1,10,1,0,1,10,1,15,5,14,
    1,13,1,0,1,2,1,15,4,14,14,15,1,3,1,0,1,13,9,15,1,3,1,0,1,8,5,15,1,11,1,1,
    7,0,1,8,34,15,1,12,1,6,1,13,1,15,1,10,1,1,2,0,1,8,2,15,1,8,1,0,1,1,1,0,
    1,8,5,15,1,14,1,1,1,2,1,12,13,15,1,9,2,0,1,3,1,14,12,15,1,10,5,0,1,6,1,14,
    5,15,1,13,1,2,3,0,1,2,1,12,3,15,1,7,1,0,1,4,1,11,6,15,1,13,1,1,10,0,1,1,
    1,2,1,10,255,0,191,0,1,1,1,11,1,13,1,10,19,0,1,2,1,12,1,8,1,0,1,3,1,13,1,12,
    1,11,1,3,4,0,1,5,4,12,1,10,1,3,12,0,1,2,1,9,1,12,1,4,2,0,1,7,4,15,1,14,
    1,4,1,0,1,4,1,13,2,15,1,14,1,4,3,0,1,4,1,14,5,15,1,14,1,8,1,11,29,15,1,2,
    20,0,1,3,1,6,1,8,1,14,1,4,7,0,1,1,1,12,1,14,1,1,11,0,1,14,1,15,1,6,1,0,
    1,3,1,13,1,5,169,0,1,9,1,1,7,0,2,8,1,0,1,4,6,12,1,11,1,5,1,10,1,13,5,12,
    9,13,2,14,1,4,1,1,1,11,6,14,1,11,1,0,1,3,1,15,5,14,13,15,1,6,1,0,1,4,9,15,
    1,8,2,0,1,6,3,15,1,14,1,15,1,10,1,1,6,0,1,7,34,15,1,11,1,6,1,14,1,15,1,9,
    3,0,1,11,1,15,1,14,1,2,3,0,1,10,5,15,1,9,1,0,1,3,14,15,1,9,3,0,1,12,13,15,
    1,1,5,0,1,6,1,14,5,15,1,10,4,0,1,2,1,11,3,15,1,5,1,0,1,2,1,10,6,15,1,3,
    12,0,1,1,255,0,192,0,1,9,1,13,1,10,20,0,1,7,1,11,1,0,1,3,1,13,1,11,1,13,1,6,
    4,0,1,1,1,10,1,12,2,11,1,12,1,5,13,0,1,1,1,9,1,11,1,3,2,0,1,6,4,15,1,14,
    1,2,1,0,1,3,1,9,2,15,1,12,1,2,2,0,1,1,1,11,5,15,1,14,2,9,1,13,28,15,1,2,
    20,0,1,6,1,12,1,14,1,6,8,0,1,4,1,15,1,7,11,0,1,1,1,15,1,14,1,1,1,0,1,5,
    1,12,1,1,169,0,1,8,1,1,7,0,1,9,1,8,1,1,1,10,5,12,1,13,1,4,1,5,6,12,10,13,
    1,14,1,12,1,0,1,3,1,13,6,14,1,10,1,0,1,4,1,15,5,14,13,15,1,11,2,0,1,11,8,15,
    1,14,1,2,2,0,1,3,1,9,4,15,1,7,6,0,1,5,34,15,1,11,1,5,2,15,1,6,3,0,1,13,
    1,15,1,13,3,0,1,1,1,11,4,15,1,14,1,1,1,0,1,3,14,15,1,9,3,0,1,8,13,15,1,7,
    6,0,1,7,6,15,1,7,4,0,1,1,1,11,2,15,1,14,1,3,1,0,1,1,1,7,5,15,1,9,255,0,
    205,0,1,4,1,13,1,11,1,3,19,0,1,1,1,10,1,2,1,4,1,13,2,12,1,10,1,2,4,0,1,2,
    2,12,2,11,1,9,1,2,13,0,1,3,1,11,1,10,1,2,2,0,1,5,4,15,1,13,1,2,1,0,1,1,
    1,5,1,14,1,15,1,9,1,1,2,0,1,9,5,15,1,14,1,10,1,8,1,10,28,15,1,2,20,0,1,5,
    1,15,1,10,9,0,1,9,1,15,1,2,11,0,1,4,1,15,1,12,2,0,2,8,170,0,1,6,7,0,1,2,
    1,10,1,8,1,7,5,12,1,13,1,7,1,2,1,10,1,13,6,12,1,13,1,14,2,11,1,14,5,13,1,5,
    1,0,1,3,1,13,6,14,1,9,1,0,1,4,1,15,5,14,13,15,1,14,1,1,1,0,1,2,9,15,1,8,
    4,0,1,3,1,6,1,7,1,4,1,2,6,0,1,4,34,15,1,11,1,5,2,15,1,5,2,0,1,1,1,14,
    1,15,1,11,3,0,1,3,1,13,4,15,1,10,2,0,1,5,14,15,1,10,3,0,1,3,1,14,12,15,1,13,
    7,0,1,8,5,15,1,14,1,4,4,0,1,1,1,13,2,15,1,11,3,0,1,7,4,15,1,13,1,1,255,0,
    204,0,1,1,1,13,1,11,1,4,20,0,1,5,1,8,1,2,1,13,2,12,1,13,1,4,5,0,1,10,2,12,
    1,11,1,12,1,4,14,0,1,4,1,12,1,9,3,0,1,5,1,14,3,15,1,13,1,1,2,0,1,2,1,10,
    1,15,1,7,2,0,1,8,5,15,1,14,3,9,1,13,27,15,1,2,21,0,1,9,1,3,9,0,1,11,1,9,
    12,0,1,6,1,15,1,8,1,0,1,3,1,10,1,1,170,0,1,3,7,0,1,6,1,11,1,10,1,11,4,12,
    1,13,1,8,1,0,1,7,1,13,7,12,1,13,1,12,1,7,1,10,1,14,4,13,1,12,2,0,1,3,7,14,
    1,6,1,0,1,4,1,15,5,14,10,15,2,14,2,15,1,1,2,0,1,8,9,15,1,1,14,0,1,3,1,14,
    33,15,1,11,1,6,2,15,1,4,2,0,1,2,1,14,1,15,1,11,1,0,1,1,1,0,1,5,1,14,4,15,
    1,3,2,0,1,7,14,15,1,10,1,1,3,0,1,13,12,15,1,14,1,3,7,0,1,11,5,15,1,11,1,1,
    4,0,1,6,3,15,1,9,1,0,1,1,1,4,1,13,3,15,1,14,1,4,255,0,205,0,1,8,1,13,1,8,
    20,0,1,4,1,7,1,2,1,13,2,12,1,13,1,9,1,1,4,0,1,2,1,13,1,12,1,11,1,12,1,10,
    1,2,14,0,1,7,1,11,1,7,3,0,1,4,1,13,3,15,1,11,4,0,1,6,1,14,1,6,1,0,1,6,
    1,14,5,15,1,11,2,9,1,11,27,15,1,5,31,0,1,3,1,13,1,3,11,0,1,1,1,8,1,15,1,4,
    1,0,1,3,1,8,179,0,1,5,2,11,4,12,1,13,1,9,1,0,1,3,1,11,8,12,1,14,1,6,1,4,
    1,14,5,13,1,6,1,2,1,0,1,3,7,14,1,3,1,0,1,4,1,15,5,14,10,15,2,12,2,15,1,6,
    2,0,1,2,1,14,8,15,1,8,14,0,1,2,1,12,33,15,2,14,2,15,1,13,1,10,2,4,2,15,1,9,
    3,0,1,5,4,15,1,14,3,0,1,8,8,15,1,14,5,15,1,11,1,1,2,0,1,2,1,10,13,15,1,11,
    1,2,6,0,1,1,1,13,5,15,1,7,5,0,1,10,2,15,1,14,1,7,1,2,1,0,1,10,4,15,1,1,
    255,0,205,0,1,3,1,13,1,9,22,0,1,5,2,12,2,11,1,13,1,3,4,0,1,1,1,9,1,12,2,11,
    1,13,1,3,15,0,1,8,1,11,1,6,3,0,1,2,1,11,3,15,1,11,4,0,1,4,1,11,1,4,1,1,
    1,13,5,15,1,11,1,8,2,9,1,13,26,15,1,5,1,0,1,5,1,11,28,0,1,9,1,8,13,0,1,10,
    1,14,1,0,1,1,1,7,1,1,179,0,1,5,3,11,3,12,1,10,1,2,1,0,1,7,1,13,7,12,1,13,
    1,9,1,2,1,8,1,14,5,13,3,0,1,5,7,14,1,2,1,0,1,5,1,15,5,14,10,15,1,13,1,11,
    1,14,1,15,1,12,1,3,2,0,1,5,8,15,1,13,14,0,1,1,1,10,39,15,1,14,1,13,2,15,1,4,
    3,0,1,7,4,15,1,7,2,0,1,1,1,10,8,15,1,13,5,15,1,12,1,2,3,0,1,5,13,15,1,14,
    1,1,7,0,1,7,5,15,1,13,1,5,4,0,1,2,1,14,2,15,1,12,2,0,1,6,4,15,1,6,255,0,
    205,0,1,1,2,10,1,1,21,0,1,2,1,11,1,13,1,9,1,7,1,11,1,8,5,0,1,2,4,11,1,8,
    1,1,15,0,1,8,1,11,1,5,3,0,1,1,1,9,3,15,1,10,1,1,3,0,1,3,1,8,1,1,1,11,
    5,15,1,13,1,8,1,9,1,8,1,11,26,15,1,6,1,4,1,15,1,12,28,0,1,10,1,5,13,0,1,12,
    1,11,1,0,1,1,1,6,180,0,1,5,5,11,1,10,1,2,1,0,1,3,9,12,1,11,1,2,1,3,6,13,
    1,7,3,0,1,6,6,14,1,13,2,0,1,5,1,15,6,14,9,15,1,14,1,7,1,13,1,15,1,14,3,0,
    1,1,1,11,8,15,1,9,14,0,1,7,42,15,1,14,1,3,3,0,1,7,4,15,1,1,2,0,1,1,1,12,
    7,15,1,14,1,11,5,15,1,12,1,2,3,0,1,2,14,15,1,7,8,0,1,13,5,15,1,7,5,0,1,8,
    2,15,1,14,1,5,1,0,1,3,1,12,2,15,1,13,1,4,255,0,206,0,1,4,1,13,1,6,21,0,1,2,
    1,10,1,12,1,10,1,3,1,7,1,13,1,3,5,0,1,5,1,12,2,11,1,12,1,3,16,0,1,9,1,11,
    1,4,4,0,1,6,1,13,2,15,1,10,1,1,3,0,2,2,1,10,5,15,1,12,2,8,2,9,1,13,25,15,
    1,13,2,15,1,14,1,4,26,0,1,3,1,7,1,2,13,0,1,12,1,7,183,0,1,5,5,11,1,4,1,0,
    1,1,1,8,1,13,8,12,1,6,1,0,1,5,1,14,5,13,4,0,1,6,6,14,1,13,1,1,1,0,1,4,
    1,15,6,14,1,15,1,14,1,13,7,15,1,5,1,10,2,15,1,3,3,0,1,3,1,14,7,15,1,14,1,1,
    13,0,1,5,39,15,1,13,1,12,1,15,1,14,1,1,3,0,1,7,3,15,1,12,1,1,2,0,1,2,1,14,
    7,15,1,14,1,10,5,15,1,11,1,1,4,0,1,12,13,15,1,11,8,0,1,5,5,15,1,9,6,0,1,13,
    2,15,1,10,2,0,1,9,2,15,1,10,255,0,207,0,1,1,1,12,1,8,21,0,1,1,1,10,1,12,1,11,
    1,3,1,4,1,11,1,9,5,0,1,1,1,9,1,12,1,10,1,12,1,9,16,0,1,1,1,9,1,10,1,4,
    4,0,1,2,1,10,2,15,1,10,1,1,4,0,1,8,5,15,1,13,1,8,3,9,1,12,29,15,1,10,26,0,
    1,6,1,5,14,0,1,13,1,3,182,0,1,1,1,9,1,12,3,11,1,5,2,0,1,3,1,12,1,11,7,12,
    1,8,1,0,1,1,1,8,2,12,3,13,1,9,4,0,1,8,6,14,1,11,2,0,1,2,1,15,6,14,1,15,
    1,13,1,8,7,15,1,7,1,8,2,15,1,8,4,0,1,7,8,15,1,9,13,0,1,5,39,15,1,5,1,11,
    1,15,1,13,4,0,1,8,1,15,1,14,1,15,1,6,1,2,2,0,1,2,8,15,1,13,1,8,5,15,1,11,
    1,1,4,0,1,8,13,15,1,14,1,4,8,0,1,11,4,15,1,13,1,3,5,0,1,5,2,15,1,14,1,5,
    1,0,1,8,2,15,1,6,255,0,208,0,1,6,1,12,1,5,1,1,19,0,1,1,1,8,2,12,1,6,1,0,
    1,8,1,13,1,3,1,1,4,0,1,4,1,12,2,11,1,12,1,3,16,0,1,1,2,10,1,4,1,1,4,0,
    1,7,1,12,1,15,1,10,1,1,1,0,1,1,1,0,1,7,5,15,1,13,1,7,1,8,3,9,1,14,28,15,
    1,11,25,0,1,1,2,4,14,0,1,12,1,1,181,0,1,1,1,6,4,11,1,6,2,0,1,1,1,9,3,11,
    5,12,1,11,1,2,1,0,1,3,4,12,1,13,1,14,1,3,3,0,1,1,1,9,6,14,1,10,2,0,1,2,
    1,15,6,14,1,15,1,14,1,3,7,15,1,12,1,3,1,13,1,15,1,12,4,0,1,2,1,11,7,15,1,13,
    1,2,12,0,1,3,1,13,37,15,1,14,1,1,1,12,1,15,1,12,4,0,1,9,1,15,1,14,1,15,1,2,
    3,0,1,2,8,15,1,12,1,8,5,15,1,10,1,1,4,0,1,4,14,15,1,10,8,0,1,3,5,15,1,5,
    5,0,1,3,1,9,2,15,1,10,1,0,1,7,2,15,1,5,255,0,208,0,1,1,1,11,1,9,1,1,20,0,
    1,6,2,13,1,4,1,0,1,3,1,11,1,10,1,1,4,0,1,1,1,8,1,12,2,11,1,8,17,0,1,2,
    2,10,1,5,1,1,4,0,1,2,1,9,1,15,1,10,3,0,1,7,5,15,1,13,1,8,1,9,1,8,2,9,
    1,11,28,15,1,11,1,1,24,0,1,1,1,2,14,0,1,2,1,8,1,1,181,0,1,2,1,10,2,11,1,12,
    1,6,3,0,1,4,1,13,1,12,4,11,3,12,1,4,2,0,1,5,1,14,2,12,2,13,1,12,1,1,3,0,
    1,1,1,10,2,13,4,14,1,9,2,0,1,2,1,15,6,14,1,15,1,14,1,0,1,13,6,15,1,14,1,1,
    1,10,1,15,1,14,1,1,4,0,1,3,1,14,7,15,1,10,12,0,1,1,1,11,37,15,1,7,1,0,1,14,
    1,15,1,10,3,0,1,1,1,10,2,15,1,14,1,2,3,0,1,2,8,15,1,10,1,7,5,15,1,9,5,0,
    1,2,1,14,13,15,1,12,1,2,8,0,1,10,4,15,1,8,6,0,1,2,1,13,1,15,1,14,1,2,1,6,
    2,15,1,3,255,0,209,0,1,6,1,11,1,1,20,0,1,4,2,13,1,5,2,0,1,7,1,12,1,3,5,0,
    1,3,1,11,1,12,1,11,1,12,1,3,17,0,1,3,2,10,1,3,6,0,1,6,1,12,1,11,1,2,1,0,
    1,9,5,15,1,14,1,10,5,8,1,14,27,15,1,10,1,1,40,0,1,5,1,3,181,0,1,1,1,6,1,11,
    1,10,1,12,1,8,4,0,1,9,1,12,5,11,1,12,1,13,1,7,2,0,1,2,1,8,1,13,3,12,1,13,
    1,7,4,0,1,1,1,11,1,14,1,13,3,14,1,15,1,7,2,0,1,2,1,15,8,14,1,2,1,9,7,15,
    2,3,2,15,1,7,5,0,1,7,7,15,1,13,1,5,1,1,7,0,1,1,1,2,2,0,1,9,36,15,1,14,
    1,2,1,1,1,14,1,15,1,8,3,0,1,1,1,10,2,15,1,11,1,1,3,0,1,4,8,15,2,7,5,15,
    1,7,6,0,1,12,14,15,1,7,8,0,1,2,1,14,3,15,1,13,1,4,5,0,1,1,1,5,2,15,1,7,
    1,6,2,15,1,2,255,0,209,0,1,2,1,12,1,6,20,0,1,3,1,12,1,13,1,6,2,0,1,1,1,11,
    1,10,6,0,1,6,2,11,1,12,1,8,18,0,1,4,2,10,1,2,6,0,1,2,1,8,1,6,1,0,1,11,
    6,15,1,11,1,8,1,9,1,11,1,13,2,11,1,14,25,15,1,14,1,4,41,0,1,6,1,1,181,0,1,3,
    3,10,1,9,1,1,3,0,1,4,8,11,1,10,1,1,2,0,1,3,1,11,4,12,1,13,1,3,4,0,1,2,
    1,11,2,13,1,14,1,13,2,14,1,6,2,0,1,2,9,14,1,1,1,4,7,15,1,6,1,0,1,13,1,15,
    1,12,5,0,1,1,1,10,7,15,1,11,1,1,7,0,1,2,1,11,1,3,1,0,1,8,36,15,1,9,1,1,
    1,3,1,14,1,15,1,6,3,0,1,1,1,11,2,15,1,8,4,0,1,6,8,15,1,6,1,7,5,15,1,6,
    6,0,1,9,14,15,1,11,1,1,8,0,1,6,4,15,1,5,6,0,1,1,1,8,1,15,1,12,1,7,1,13,
    1,15,1,2,255,0,210,0,1,5,1,10,1,2,19,0,1,3,1,11,1,13,1,7,3,0,1,6,1,12,1,6,
    5,0,1,1,1,9,1,13,2,11,1,2,18,0,1,4,1,10,1,9,1,2,7,0,1,1,1,0,1,12,6,15,
    1,12,1,7,1,11,3,15,2,14,25,15,1,13,42,0,1,4,1,1,180,0,1,1,1,8,2,10,1,9,1,2,
    4,0,1,10,8,11,1,3,3,0,1,3,1,13,4,12,1,11,1,1,4,0,1,2,1,12,5,13,1,14,1,4,
    2,0,1,2,1,14,1,13,7,14,1,0,1,1,1,14,6,15,1,11,1,1,1,6,1,15,1,14,1,1,5,0,
    1,1,1,12,6,15,1,14,1,4,7,0,1,1,1,12,1,13,1,3,1,4,36,15,1,5,1,0,1,4,1,14,
    1,15,1,4,3,0,1,1,1,11,2,15,1,4,4,0,1,6,8,15,1,4,1,7,5,15,1,6,6,0,1,5,
    14,15,1,14,1,4,8,0,1,1,1,13,1,15,1,14,1,15,1,7,7,0,1,3,1,14,1,15,1,10,1,13,
    1,15,1,2,255,0,211,0,1,8,1,7,19,0,1,2,1,9,1,13,1,9,1,1,3,0,1,9,1,11,1,2,
    5,0,1,5,1,12,2,11,1,7,19,0,1,4,1,10,1,9,8,0,1,5,1,14,6,15,1,12,1,9,1,14,
    30,15,1,12,42,0,1,1,181,0,1,3,2,10,1,9,1,3,4,0,1,5,7,11,1,12,1,6,4,0,1,7,
    1,13,3,12,1,13,1,7,5,0,1,4,1,12,5,13,1,14,1,4,2,0,1,2,2,13,7,14,1,2,1,0,
    1,11,6,15,1,14,1,2,1,0,1,14,1,15,1,7,6,0,1,3,1,14,6,15,1,9,7,0,1,1,1,9,
    1,15,1,12,1,10,1,14,34,15,1,10,1,1,1,0,1,5,2,14,1,2,3,0,1,1,1,10,2,15,1,3,
    4,0,1,7,8,15,1,3,1,7,5,15,1,5,6,0,1,2,8,15,1,12,1,14,5,15,1,8,9,0,1,6,
    3,15,1,13,1,5,7,0,1,7,1,15,1,14,2,15,1,2,255,0,211,0,2,1,20,0,1,7,1,13,1,11,
    1,3,3,0,1,1,1,11,1,8,6,0,1,8,1,12,2,11,1,2,19,0,1,4,1,10,1,8,7,0,1,9,
    7,15,1,12,1,11,31,15,1,7,223,0,1,1,1,8,2,10,1,4,5,0,1,10,7,11,1,10,1,2,3,0,
    1,1,1,10,4,12,1,13,1,3,5,0,1,3,1,12,5,13,1,14,1,2,2,0,1,1,1,12,1,13,7,14,
    1,3,1,0,1,6,7,15,1,2,1,0,1,10,1,15,1,11,7,0,1,6,6,15,1,12,1,2,7,0,1,8,
    38,15,1,6,2,0,1,6,1,15,1,14,4,0,1,1,1,11,1,15,1,13,1,3,4,0,1,9,8,15,1,1,
    1,7,4,15,1,14,1,6,1,1,5,0,1,1,1,14,7,15,1,7,1,12,5,15,1,7,9,0,1,2,1,12,
    1,15,1,14,1,15,1,4,7,0,1,1,1,11,3,15,1,2,255,0,233,0,1,4,1,13,1,12,1,4,4,0,
    1,4,1,12,1,4,5,0,1,2,1,10,2,11,1,7,20,0,1,5,1,11,1,7,5,0,1,4,1,12,7,15,
    1,13,1,12,30,15,1,14,1,2,223,0,1,4,1,11,1,10,1,5,5,0,1,7,7,11,1,12,1,4,4,0,
    1,1,5,12,1,11,1,2,5,0,1,2,7,13,1,1,2,0,1,1,1,10,8,14,1,4,1,0,1,2,7,15,
    1,6,1,0,1,3,1,15,1,13,1,2,7,0,1,8,5,15,1,14,1,4,7,0,1,6,37,15,1,12,1,2,
    2,0,1,6,1,15,1,13,4,0,1,2,1,11,1,15,1,12,1,2,4,0,1,9,7,15,1,14,1,1,1,6,
    4,15,1,13,1,4,6,0,1,1,1,11,7,15,1,5,1,8,5,15,1,7,10,0,1,6,1,15,1,14,1,15,
    1,7,8,0,1,5,3,15,1,8,255,0,233,0,1,3,1,10,1,14,1,4,5,0,1,8,1,11,1,1,5,0,
    1,5,1,12,1,11,1,10,21,0,1,6,1,10,1,6,4,0,1,2,1,11,39,15,1,13,223,0,1,1,1,9,
    1,10,1,6,5,0,1,2,1,10,1,11,1,10,4,11,1,12,1,8,1,1,4,0,1,3,5,12,1,9,1,1,
    5,0,1,2,6,13,1,12,1,1,2,0,1,1,1,9,3,13,5,14,1,4,1,0,1,2,1,13,6,15,1,10,
    1,1,1,0,1,12,1,15,1,8,8,0,1,11,5,15,1,6,7,0,1,3,37,15,1,7,2,0,1,1,1,8,
    1,15,1,12,4,0,1,2,1,12,1,15,1,10,1,1,3,0,1,1,1,10,7,15,1,14,1,1,1,6,4,15,
    1,12,1,2,7,0,1,8,7,15,1,4,1,2,5,15,1,7,10,0,1,4,1,12,2,15,1,13,1,5,8,0,
    1,8,1,15,1,14,1,8,255,0,233,0,1,1,1,8,1,13,1,7,1,1,4,0,1,1,1,10,1,8,6,0,
    1,9,2,11,1,7,21,0,1,5,1,8,1,1,3,0,1,2,1,9,1,14,38,15,1,10,223,0,1,5,1,11,
    1,6,5,0,1,2,1,8,4,10,4,11,1,3,5,0,1,7,4,12,1,13,1,6,6,0,1,2,2,12,4,13,
    1,12,1,1,3,0,1,7,1,14,3,13,4,14,1,4,2,0,1,8,6,15,1,14,1,4,1,0,1,4,1,15,
    1,11,9,0,1,11,2,15,1,14,1,15,1,7,7,0,1,3,36,15,1,14,1,5,1,0,1,1,1,0,1,8,
    1,15,1,10,4,0,1,3,1,13,1,15,1,8,4,0,1,1,1,11,7,15,1,13,1,5,1,6,4,15,1,12,
    1,2,7,0,1,4,7,15,1,2,1,0,1,13,4,15,1,7,11,0,1,7,3,15,1,2,8,0,1,2,1,13,
    1,14,1,6,255,0,234,0,1,5,1,12,1,10,1,2,5,0,1,2,1,11,1,5,5,0,1,3,1,11,1,12,
    1,9,1,1,20,0,1,2,1,5,1,8,3,0,1,2,1,6,1,13,38,15,1,6,222,0,1,1,1,11,1,8,
    1,1,5,0,1,3,1,9,4,10,2,11,1,12,1,6,6,0,1,10,1,12,2,11,1,12,1,13,1,4,6,0,
    1,2,6,13,1,11,1,1,3,0,1,4,1,14,4,13,3,14,1,5,2,0,1,5,7,15,1,2,1,0,1,1,
    2,14,1,5,9,0,1,10,3,15,1,11,1,1,6,0,1,3,36,15,1,13,1,3,3,0,1,8,1,15,1,8,
    4,0,1,3,1,12,1,15,1,7,4,0,1,1,1,11,7,15,1,11,1,0,1,6,4,15,1,11,1,1,7,0,
    1,3,7,15,1,2,1,0,1,9,4,15,1,6,11,0,1,4,1,14,2,15,1,6,9,0,1,10,1,15,1,3,
    1,1,255,0,233,0,1,2,1,9,1,12,1,3,6,0,1,4,1,9,1,2,5,0,1,6,2,11,1,7,22,0,
    1,3,3,0,1,1,1,5,1,8,1,14,37,15,1,1,222,0,1,7,1,9,1,2,6,0,1,8,1,11,4,10,
    2,11,1,9,1,2,5,0,1,1,4,11,1,12,1,11,1,3,6,0,1,3,1,14,5,13,1,10,1,1,3,0,
    1,3,1,14,4,13,3,14,1,6,2,0,1,3,1,14,6,15,1,8,2,0,1,6,1,15,1,9,10,0,1,8,
    1,14,1,15,1,14,1,4,6,0,1,4,1,14,35,15,1,11,1,1,3,0,1,8,1,15,1,5,4,0,1,3,
    1,12,1,15,1,6,4,0,1,1,1,13,7,15,1,10,1,0,1,6,4,15,1,10,8,0,1,2,1,14,5,15,
    1,14,1,1,1,0,1,3,3,15,1,14,1,6,12,0,1,10,2,15,1,12,1,1,8,0,1,9,1,15,1,11,
    1,2,255,0,234,0,1,6,1,13,1,6,1,1,6,0,1,5,1,6,1,1,5,0,1,9,1,12,1,9,1,2,
    26,0,1,5,1,7,1,12,36,15,1,10,222,0,1,2,1,8,1,2,6,0,1,3,1,9,5,10,1,11,1,12,
    1,5,6,0,1,3,5,11,1,9,1,1,6,0,1,3,1,14,2,12,3,13,1,8,1,2,3,0,1,3,1,14,
    4,13,1,14,1,13,1,14,1,8,2,0,1,1,1,10,6,15,1,13,2,0,1,2,1,14,1,12,1,2,10,0,
    1,6,1,13,1,15,1,4,6,0,1,4,1,12,34,15,1,14,1,9,1,5,1,3,2,0,1,7,1,15,1,3,
    4,0,1,3,1,13,1,15,1,4,4,0,1,1,1,13,7,15,1,8,1,0,1,6,4,15,1,8,8,0,1,1,
    1,11,5,15,1,13,1,1,1,0,1,1,1,14,2,15,1,14,1,5,12,0,1,5,1,14,2,15,1,2,8,0,
    1,10,1,14,1,15,1,3,1,1,255,0,233,0,1,2,1,10,1,12,1,1,7,0,1,3,1,2,5,0,1,3,
    2,11,1,7,26,0,1,4,1,8,1,7,1,14,35,15,1,4,222,0,1,8,1,3,7,0,1,7,1,11,5,10,
    1,11,1,9,1,2,6,0,1,6,4,11,1,12,1,6,7,0,1,3,1,14,1,11,1,12,3,13,1,8,4,0,
    1,4,6,13,2,14,1,9,3,0,1,6,7,15,1,1,1,0,1,1,1,8,1,15,1,7,11,0,1,5,1,14,
    1,6,7,0,1,7,34,15,1,13,1,12,1,14,1,11,1,7,1,1,1,7,1,14,1,1,4,0,1,3,1,13,
    1,15,1,4,4,0,1,1,1,13,7,15,1,6,1,0,1,5,4,15,1,8,9,0,1,9,5,15,1,12,1,1,
    2,0,1,10,2,15,1,13,1,4,13,0,1,11,2,15,1,6,8,0,1,10,1,11,1,8,1,11,1,2,255,0,
    234,0,1,6,1,13,1,5,1,2,6,0,2,1,6,0,1,5,1,12,1,9,1,2,25,0,1,4,2,7,1,11,
    34,15,1,14,1,3,221,0,1,5,1,4,7,0,1,2,1,8,7,10,1,5,7,0,1,8,4,11,1,13,1,5,
    7,0,1,3,1,13,2,12,2,13,1,14,1,7,4,0,1,3,1,10,6,13,1,14,1,11,3,0,1,5,1,14,
    6,15,1,5,2,0,1,3,1,15,1,11,1,2,9,0,1,1,1,0,1,5,1,9,1,2,6,0,1,2,1,13,
    38,15,1,6,1,7,1,14,1,1,4,0,1,3,1,13,1,15,1,4,4,0,1,1,8,15,1,5,1,0,1,5,
    4,15,1,7,9,0,1,6,5,15,1,10,1,1,2,0,1,4,2,15,1,12,1,4,13,0,1,6,1,14,1,15,
    1,10,8,0,1,9,1,11,1,5,1,14,1,2,1,1,255,0,233,0,1,1,1,10,1,12,1,1,15,0,1,8,
    1,12,1,6,25,0,1,3,3,7,34,15,1,8,221,0,2,4,8,0,1,5,6,10,1,11,1,8,1,1,7,0,
    1,10,4,11,1,12,1,4,7,0,1,3,1,13,2,12,2,13,1,14,1,5,5,0,1,8,1,14,5,13,1,14,
    1,12,3,0,1,2,1,11,6,15,1,10,2,0,1,1,1,10,1,15,1,5,12,0,1,3,1,1,7,0,1,6,
    36,15,1,14,1,15,2,7,1,13,1,1,4,0,1,2,1,13,1,15,1,4,4,0,1,1,8,15,1,3,1,0,
    1,5,4,15,1,6,9,0,1,5,5,15,1,8,3,0,1,2,2,15,1,12,1,2,14,0,1,11,1,15,1,14,
    7,0,1,1,1,10,1,11,1,3,1,6,1,10,255,0,235,0,1,3,1,11,1,6,15,0,1,3,1,11,1,10,
    1,3,25,0,1,5,2,7,1,10,33,15,1,12,1,6,219,0,1,1,1,5,9,0,1,6,1,11,6,10,1,5,
    8,0,4,11,1,12,1,11,1,3,7,0,1,3,1,13,4,12,1,14,1,5,5,0,1,5,1,14,7,13,4,0,
    1,7,6,15,1,13,1,1,2,0,1,5,1,15,1,11,1,2,20,0,1,3,1,13,34,15,1,14,2,15,1,4,
    1,6,1,11,1,1,4,0,1,5,1,13,1,15,1,4,4,0,1,1,8,15,1,2,1,1,1,5,3,15,1,14,
    1,5,9,0,1,4,5,15,1,6,3,0,1,2,1,14,1,15,1,11,1,1,14,0,1,6,1,14,1,15,1,4,
    7,0,1,8,1,9,1,0,1,3,1,12,1,2,255,0,235,0,1,5,1,11,1,2,15,0,1,5,1,13,1,6,
    25,0,1,5,2,7,1,9,35,15,1,11,1,2,227,0,1,1,1,8,1,11,5,10,1,9,1,1,7,0,1,3,
    4,11,1,12,1,9,1,1,7,0,1,3,1,13,4,12,1,13,1,3,5,0,1,4,1,14,7,13,1,3,3,0,
    1,5,7,15,1,5,2,0,1,2,1,11,1,15,1,6,21,0,1,8,37,15,1,3,1,7,1,10,5,0,1,5,
    2,15,1,4,4,0,1,1,8,15,1,2,1,1,1,4,3,15,1,13,1,4,9,0,1,3,5,15,1,3,3,0,
    1,1,1,13,1,15,1,11,16,0,1,12,1,15,1,10,7,0,1,7,1,8,1,2,1,1,1,2,1,10,255,0,
    235,0,1,3,2,9,15,0,1,1,1,8,1,11,1,3,23,0,1,1,1,7,1,8,1,7,1,8,36,15,1,13,
    1,2,226,0,1,2,1,7,1,10,1,9,4,10,1,6,8,0,1,6,4,11,1,12,1,7,8,0,1,3,1,13,
    5,12,1,2,5,0,1,3,1,12,7,13,1,4,3,0,1,1,1,11,6,15,1,10,3,0,1,6,1,15,1,13,
    1,2,20,0,1,6,37,15,1,3,2,7,5,0,1,4,1,15,1,13,1,3,4,0,1,1,1,15,1,14,5,15,
    1,14,1,2,1,0,1,4,3,15,1,12,1,2,9,0,1,5,1,14,4,15,1,3,3,0,1,4,1,12,1,15,
    1,10,15,0,1,2,1,9,1,15,1,13,6,0,1,1,2,7,1,1,1,0,1,4,1,9,1,2,255,0,235,0,
    1,1,1,10,1,7,15,0,1,2,1,9,1,8,1,1,22,0,1,1,1,5,1,8,2,6,36,15,1,14,1,2,
    226,0,1,3,1,8,2,9,3,10,1,9,9,0,1,6,4,11,1,12,1,6,8,0,1,3,1,13,5,12,1,2,
    5,0,1,1,1,10,1,14,6,13,1,8,4,0,1,8,6,15,1,12,3,0,1,2,1,12,1,15,1,6,20,0,
    1,3,1,13,36,15,1,2,1,8,1,5,5,0,1,4,1,15,1,13,1,3,4,0,1,3,1,14,1,13,5,15,
    1,14,1,2,1,0,1,4,3,15,1,12,1,1,9,0,1,3,1,13,4,15,1,2,3,0,1,1,1,12,1,15,
    1,9,17,0,1,13,1,15,1,3,6,0,1,4,1,5,2,0,1,1,1,2,1,9,1,3,1,1,255,0,234,0,
    1,1,1,10,1,5,15,0,1,4,1,11,1,3,24,0,1,12,1,8,1,6,1,13,35,15,1,12,85,0,1,2,
    1,4,140,0,1,3,4,9,2,10,1,6,9,0,1,7,4,11,1,12,1,6,8,0,1,2,6,12,1,2,6,0,
    1,7,1,14,6,13,1,10,4,0,1,5,1,14,5,15,1,14,1,5,1,0,1,1,1,0,1,7,1,15,1,14,
    1,2,20,0,1,10,35,15,1,14,1,2,1,8,1,2,5,0,1,4,1,14,1,13,1,2,4,0,1,5,1,12,
    1,9,5,15,1,13,1,1,1,0,1,4,3,15,1,10,1,1,9,0,1,2,1,12,3,15,1,14,1,2,3,0,
    1,1,1,11,1,15,1,9,17,0,1,10,1,15,1,9,1,1,5,0,1,4,1,5,3,0,1,3,1,5,1,4,
    1,2,255,0,235,0,1,3,1,10,1,3,15,0,1,5,1,8,1,1,23,0,1,11,1,13,1,6,1,11,35,15,
    1,9,85,0,1,2,1,4,1,1,11,0,1,1,127,0,1,3,4,9,2,10,1,1,9,0,1,8,1,10,4,11,
    1,5,8,0,1,2,5,12,1,11,1,1,6,0,1,5,1,14,6,13,1,12,4,0,1,1,1,11,6,15,1,10,
    1,0,1,1,1,0,1,4,1,13,1,15,1,8,20,0,1,7,35,15,1,12,1,1,1,7,1,2,5,0,1,4,
    1,13,1,12,1,2,4,0,1,5,1,11,1,8,5,15,1,12,1,1,1,0,1,3,3,15,1,9,10,0,1,1,
    1,11,3,15,1,13,1,2,4,0,1,9,1,15,1,8,17,0,1,3,1,15,1,13,6,0,1,3,1,4,4,0,
    1,1,1,8,1,2,255,0,236,0,1,5,1,10,1,2,15,0,1,4,1,1,23,0,1,7,1,15,1,11,1,8,
    35,15,1,5,85,0,1,2,1,4,1,0,2,1,1,0,1,1,6,0,1,2,1,11,1,3,126,0,1,3,1,8,
    4,9,1,7,10,0,1,9,4,11,1,10,1,3,8,0,1,2,1,11,4,12,1,10,1,1,6,0,1,2,1,11,
    6,13,1,12,1,3,4,0,1,6,6,15,1,12,4,0,1,7,2,15,1,2,19,0,1,4,1,14,34,15,1,10,
    1,0,1,7,1,1,5,0,1,3,1,14,1,11,1,1,4,0,1,6,1,9,1,8,5,15,1,10,1,1,1,0,
    1,4,3,15,1,9,10,0,1,1,1,11,3,15,1,11,1,1,4,0,1,8,1,15,1,8,18,0,1,11,1,14,
    1,3,5,0,1,2,1,3,4,0,1,1,1,2,1,1,255,0,237,0,1,5,1,10,1,3,36,0,1,2,1,5,
    1,2,1,0,1,14,1,15,1,10,1,14,33,15,1,14,86,0,1,2,1,5,1,3,1,11,1,6,1,0,1,6,
    1,3,1,1,4,0,1,4,1,11,1,3,126,0,1,3,1,8,4,9,1,3,10,0,1,9,1,10,1,11,1,10,
    1,11,1,10,1,2,8,0,1,2,2,11,3,12,1,9,1,1,7,0,1,8,1,14,6,13,1,7,5,0,1,11,
    5,15,1,13,1,3,3,0,1,3,1,12,1,15,1,10,19,0,1,1,1,11,7,15,2,14,25,15,1,8,1,0,
    1,6,1,1,5,0,1,2,1,13,1,11,1,1,4,0,1,8,1,5,1,6,5,15,1,9,1,1,1,0,1,3,
    3,15,1,8,10,0,1,1,1,11,3,15,1,9,1,1,4,0,1,7,1,15,1,8,18,0,1,5,1,15,1,8,
    5,0,1,1,1,2,5,0,1,1,1,3,1,1,255,0,237,0,1,6,1,10,1,3,35,0,1,5,1,15,1,12,
    1,3,1,11,2,15,1,14,33,15,1,12,1,1,85,0,1,1,1,8,1,12,1,13,1,5,1,0,1,10,1,11,
    1,8,1,3,3,0,1,4,1,12,1,3,126,0,1,2,1,8,4,9,11,0,1,9,2,10,1,11,1,12,1,9,
    1,1,8,0,1,2,2,11,3,12,1,8,1,1,7,0,1,4,7,13,1,9,5,0,1,4,1,14,5,15,1,6,
    3,0,1,1,1,7,1,14,1,15,1,4,19,0,1,9,6,15,1,14,1,12,1,10,1,12,24,15,1,7,1,0,
    1,2,7,0,1,10,1,11,1,1,4,0,1,8,1,2,1,1,1,12,4,15,1,8,2,0,1,2,3,15,1,8,
    10,0,1,1,1,11,1,15,1,14,1,15,1,8,5,0,1,6,1,15,1,7,18,0,1,1,1,14,1,12,255,0,
    251,0,2,1,1,5,1,10,1,4,34,0,1,3,1,10,1,15,2,13,36,15,1,10,1,2,84,0,1,4,1,8,
    2,12,1,13,1,5,1,0,1,9,1,10,1,11,1,10,1,4,1,2,1,0,1,5,1,12,1,3,126,0,1,2,
    1,8,3,9,1,6,11,0,1,9,3,10,1,11,1,8,1,1,8,0,1,2,2,11,3,12,1,8,1,1,7,0,
    1,1,1,9,1,14,5,13,1,11,1,1,5,0,1,7,5,15,1,10,4,0,1,1,1,13,1,15,1,14,1,2,
    11,0,1,2,5,0,1,1,1,7,6,15,1,14,1,11,1,12,1,11,1,13,23,15,1,5,9,0,1,9,1,11,
    4,0,1,1,1,9,1,1,1,0,1,5,4,15,1,6,2,0,1,2,3,15,1,8,1,1,9,0,1,1,1,11,
    1,15,1,14,1,15,1,5,5,0,1,6,1,15,1,7,18,0,1,3,1,8,1,14,1,3,1,2,255,0,252,0,
    1,4,1,9,1,3,33,0,1,3,1,7,1,13,38,15,1,4,83,0,1,1,1,8,1,12,1,13,2,12,1,13,
    1,5,1,0,1,9,3,10,1,11,1,8,1,2,1,5,1,12,1,3,126,0,1,2,1,8,3,9,1,2,11,0,
    1,8,4,10,1,8,1,1,8,0,1,2,1,10,2,11,1,12,1,13,1,6,9,0,1,6,1,14,6,13,1,5,
    6,0,1,10,4,15,1,13,1,2,4,0,1,4,1,13,1,15,1,11,11,0,1,4,1,7,1,5,1,2,3,0,
    1,2,1,13,5,15,1,14,1,10,2,12,1,11,1,14,22,15,1,5,9,0,1,8,1,9,4,0,1,1,1,9,
    1,1,1,0,1,1,1,10,1,15,1,14,1,15,1,6,2,0,1,3,2,15,1,14,1,5,10,0,1,1,1,11,
    1,15,1,14,1,15,1,4,5,0,1,5,1,15,1,6,19,0,1,5,1,15,1,9,1,1,255,0,253,0,1,9,
    1,5,33,0,1,4,1,6,1,11,37,15,1,14,84,0,1,2,1,14,4,12,1,13,1,5,1,0,1,9,4,10,
    1,12,1,5,1,4,1,12,1,3,126,0,1,2,1,7,3,9,12,0,1,9,3,10,1,11,1,7,9,0,1,2,
    4,11,1,12,1,5,9,0,1,2,1,10,1,14,1,12,3,13,1,14,1,9,6,0,1,1,1,11,4,15,1,7,
    5,0,1,12,2,15,11,0,1,1,1,11,1,10,1,11,1,8,3,0,1,11,5,15,1,13,2,11,1,12,1,11,
    1,14,22,15,1,4,9,0,1,6,1,9,5,0,1,8,1,1,2,0,1,3,1,14,2,15,1,4,2,0,1,4,
    2,15,1,13,1,3,10,0,1,1,1,11,1,15,1,14,1,15,1,4,5,0,1,5,1,15,1,5,19,0,1,2,
    2,11,255,0,253,0,1,1,1,9,1,4,32,0,1,1,1,5,2,6,1,13,36,15,1,12,84,0,1,2,1,13,
    4,12,1,13,1,5,1,0,1,9,4,10,1,11,2,4,1,12,1,2,1,1,5,4,1,3,119,0,1,1,1,6,
    1,8,1,9,1,7,1,1,11,0,1,9,3,10,1,11,1,6,9,0,1,1,1,9,3,11,1,12,1,5,10,0,
    1,6,5,13,1,14,1,11,1,3,6,0,1,1,1,10,3,15,1,8,5,0,1,12,1,15,1,14,12,0,1,9,
    1,10,1,12,1,15,1,11,1,3,1,0,1,10,5,15,1,12,2,11,2,12,1,11,1,14,17,15,1,14,2,15,
    1,14,1,3,9,0,1,1,1,2,5,0,1,6,1,1,2,0,1,1,1,9,2,15,1,3,2,0,1,3,2,15,
    1,12,1,1,10,0,1,1,1,11,1,15,1,14,1,15,1,4,5,0,1,5,1,15,1,5,20,0,1,4,1,14,
    1,2,255,0,253,0,1,9,1,4,32,0,1,1,1,5,1,6,1,5,1,10,36,15,1,8,84,0,1,2,1,13,
    4,12,1,13,1,5,1,0,1,9,4,10,1,11,2,4,1,12,1,4,1,3,5,5,1,3,119,0,1,1,1,6,
    2,9,1,5,12,0,1,7,3,10,1,11,1,6,9,0,1,1,1,8,3,11,1,13,1,5,10,0,1,1,1,10,
    1,14,5,13,1,7,7,0,1,1,2,9,1,13,1,8,5,0,1,12,1,15,1,14,10,0,1,2,1,4,2,10,
    1,9,1,12,1,15,1,13,1,10,1,13,4,15,1,12,3,11,3,12,1,13,20,15,1,12,1,2,16,0,1,3,
    4,0,1,2,1,12,1,15,1,5,2,0,1,2,1,14,1,15,1,12,11,0,1,1,1,11,1,15,1,14,1,15,
    1,4,5,0,1,5,1,15,1,5,20,0,1,1,1,11,1,7,255,0,253,0,1,9,1,4,33,0,1,4,1,7,
    1,6,1,7,1,13,35,15,1,6,5,0,1,3,1,2,77,0,1,2,1,13,4,12,1,13,1,5,1,0,1,9,
    4,10,1,11,2,4,1,12,1,5,1,3,2,5,2,4,1,2,61,0,1,2,1,4,1,1,57,0,1,5,1,9,
    1,10,1,2,12,0,1,5,3,10,1,11,1,6,9,0,1,2,1,8,3,11,1,13,1,3,11,0,1,3,1,12,
    4,13,1,14,1,10,8,0,1,3,1,5,1,10,1,7,5,0,1,12,1,15,1,14,10,0,1,4,1,8,4,10,
    1,13,7,15,1,13,6,11,1,12,20,15,1,10,1,1,4,0,1,1,1,13,1,4,2,6,13,0,1,7,1,15,
    1,4,2,0,1,2,1,14,1,15,1,11,11,0,1,1,1,11,1,15,1,14,1,15,1,4,5,0,1,5,1,15,
    1,5,21,0,1,5,1,11,255,0,253,0,1,9,1,4,33,0,1,3,1,7,2,6,1,14,34,15,1,10,1,3,
    4,0,1,1,1,4,1,2,3,0,1,8,1,5,20,0,1,4,1,11,1,1,24,0,1,7,1,3,23,0,1,2,
    1,13,4,12,1,13,1,5,1,0,1,9,4,10,1,11,1,5,1,2,1,6,1,1,43,0,1,7,1,13,1,2,
    21,0,1,3,1,5,1,1,17,0,1,2,1,10,1,3,37,0,1,5,1,9,1,10,1,1,9,0,1,9,1,8,
    1,0,1,4,4,10,1,9,1,3,8,0,1,3,1,8,3,11,1,12,1,3,10,0,1,1,1,3,1,12,6,13,
    1,6,9,0,1,1,6,0,1,12,1,15,1,14,9,0,1,4,6,10,1,11,1,14,7,15,1,12,3,11,1,12,
    1,14,1,13,20,15,1,9,5,0,1,1,1,15,2,9,1,7,13,0,1,6,1,15,1,3,2,0,1,1,1,14,
    1,15,1,10,11,0,1,1,1,11,1,15,1,14,1,15,1,4,5,0,1,5,1,15,1,5,21,0,1,5,1,10,
    1,3,255,0,252,0,1,9,1,4,33,0,1,3,1,7,2,6,1,14,34,15,1,7,1,3,1,2,3,0,1,1,
    1,4,1,2,3,0,2,5,20,0,1,4,1,7,25,0,1,4,1,3,2,0,1,2,1,8,1,11,1,3,12,0,
    5,1,1,3,1,13,4,12,1,13,1,5,1,0,1,9,4,10,1,9,1,3,46,0,1,7,1,15,1,3,16,0,
    1,2,2,5,1,2,1,0,1,2,1,5,1,1,3,0,5,1,9,0,1,1,1,6,1,4,37,0,1,5,1,9,
    1,10,1,1,4,0,1,1,1,8,1,12,1,5,1,0,1,5,1,7,1,0,1,5,5,10,1,8,1,2,7,0,
    1,3,1,8,3,11,1,13,1,3,4,0,1,1,1,6,1,5,1,2,2,0,1,1,1,3,1,12,5,13,1,14,
    1,10,1,1,15,0,1,12,1,15,1,14,8,0,1,3,6,9,2,10,1,12,13,15,1,14,20,15,1,8,5,0,
    1,1,1,15,1,12,1,10,1,6,1,0,1,3,1,7,1,5,1,2,8,0,1,7,1,15,1,3,2,0,1,2,
    1,13,1,15,1,9,11,0,1,1,1,11,1,15,1,14,1,15,1,4,5,0,1,5,1,15,1,5,22,0,1,7,
    1,8,255,0,252,0,1,9,1,4,33,0,1,3,1,7,2,6,1,14,34,15,1,6,2,3,3,0,1,1,1,4,
    1,2,3,0,1,2,1,4,7,0,1,2,1,5,4,8,1,3,15,0,1,1,1,0,1,1,18,0,1,2,1,7,
    1,9,1,10,1,3,10,0,1,1,1,11,6,15,1,13,4,12,1,13,1,5,1,0,1,9,3,10,1,9,1,3,
    8,0,5,1,34,0,1,7,1,15,1,4,15,0,1,1,3,5,1,4,1,1,1,2,1,6,1,1,2,0,1,7,
    3,14,1,15,1,13,1,4,9,0,2,3,37,0,1,5,1,9,1,10,1,1,3,0,1,1,1,7,1,11,1,12,
    1,5,4,0,1,6,6,10,1,11,1,4,6,0,1,3,1,8,3,11,1,13,1,3,4,0,1,1,3,5,1,2,
    1,0,1,1,1,3,1,12,1,14,5,13,1,14,1,6,15,0,1,12,1,15,1,14,7,0,1,1,6,3,1,5,
    1,11,2,10,1,12,30,15,1,14,1,13,1,15,1,5,5,0,1,1,1,15,1,13,1,10,1,6,1,1,1,6,
    1,8,1,7,1,5,8,0,1,7,1,8,3,0,1,2,1,13,1,15,1,8,11,0,1,1,1,11,1,15,1,14,
    1,15,1,4,5,0,1,5,1,15,1,5,22,0,1,5,1,8,255,0,252,0,1,9,1,4,33,0,1,3,1,7,
    2,6,1,14,34,15,1,6,2,2,3,0,1,1,1,5,1,2,4,0,1,3,7,0,1,3,1,6,4,8,1,5,
    14,0,1,2,1,5,1,4,1,5,1,1,16,0,1,1,1,7,1,10,1,9,1,10,1,3,10,0,1,6,8,15,
    1,13,3,12,1,13,1,5,1,0,1,9,2,10,1,9,1,3,9,0,1,3,1,6,1,7,1,6,1,7,1,3,
    33,0,1,6,1,15,1,5,5,0,2,1,6,0,1,1,1,3,1,12,1,15,1,6,2,4,1,1,1,2,1,6,
    1,2,2,0,1,10,5,14,1,6,9,0,1,1,1,2,37,0,1,5,1,9,1,10,1,1,2,0,1,2,1,8,
    1,11,1,10,1,12,1,5,4,0,1,6,7,10,1,8,1,2,5,0,1,3,1,8,2,11,2,12,1,3,4,0,
    1,1,1,7,1,6,1,7,1,6,1,2,1,1,1,3,1,11,1,13,3,12,2,13,1,14,1,11,1,1,14,0,
    1,12,1,15,1,14,14,0,1,2,4,10,1,14,28,15,1,14,1,12,1,11,1,10,1,4,1,1,4,0,1,1,
    1,15,1,11,1,10,1,6,1,1,1,7,1,8,1,7,1,6,14,0,1,13,1,15,1,6,11,0,1,1,1,11,
    1,15,1,14,1,15,1,4,5,0,1,6,1,13,1,1,22,0,1,1,1,7,1,4,255,0,251,0,1,9,1,4,
    33,0,1,4,1,7,2,6,1,14,34,15,1,12,1,5,1,4,3,0,1,2,1,5,1,2,4,0,1,1,7,0,
    1,4,1,7,4,8,1,6,14,0,1,1,3,2,1,1,17,0,1,6,1,9,1,8,1,10,1,3,9,0,1,1,
    1,10,9,15,1,13,2,12,1,13,1,5,1,0,1,9,1,10,1,9,1,3,11,0,1,2,1,4,1,3,1,2,
    1,1,33,0,1,7,1,15,1,5,2,0,1,1,1,2,1,7,1,9,1,6,4,0,1,1,1,3,1,10,3,15,
    1,14,1,7,1,8,1,5,1,2,1,5,1,1,2,0,1,11,4,14,1,15,1,7,48,0,1,5,1,9,1,10,
    1,1,2,0,1,5,1,9,2,8,1,9,1,4,4,0,9,10,1,8,1,2,4,0,1,3,1,8,2,11,1,12,
    1,7,1,1,4,0,1,1,1,5,2,4,1,5,2,3,1,5,3,11,1,10,1,9,3,13,1,14,1,7,14,0,
    1,13,1,15,1,14,14,0,1,1,1,7,1,11,2,10,1,12,28,15,1,14,1,10,1,11,1,10,1,13,1,4,
    4,0,1,1,1,12,2,2,1,5,1,1,1,6,2,8,1,7,1,1,13,0,2,14,1,4,12,0,1,7,3,15,
    1,4,5,0,1,3,1,4,24,0,2,5,255,0,251,0,1,9,1,4,33,0,1,3,3,6,1,14,35,15,1,14,
    1,12,1,5,1,3,1,1,1,0,1,5,1,2,12,0,1,5,5,9,1,7,35,0,1,1,1,6,1,8,1,7,
    1,9,1,3,8,0,1,1,1,7,11,15,1,13,1,12,1,13,1,5,1,0,1,9,1,10,1,3,36,0,4,2,
    10,0,1,5,1,13,1,4,1,1,1,4,1,9,1,10,1,12,1,13,1,10,4,0,1,4,9,15,1,12,1,10,
    1,6,1,1,1,0,1,12,4,14,1,15,1,8,48,0,1,5,2,9,1,1,12,0,10,10,1,8,1,1,3,0,
    1,3,1,8,2,11,1,6,12,0,1,3,1,11,1,13,2,12,1,11,1,5,5,13,1,5,13,0,1,10,1,15,
    1,14,15,0,1,3,1,11,3,10,1,14,28,15,1,13,1,14,1,13,1,15,1,5,5,0,1,1,4,0,1,1,
    3,5,14,0,2,14,1,2,12,0,1,1,1,9,2,15,1,4,31,0,1,3,1,4,255,0,234,0,1,1,16,0,
    1,9,1,4,33,0,1,1,1,4,2,6,1,14,38,15,1,13,1,10,2,5,1,2,12,0,1,3,1,5,3,4,
    1,5,1,4,1,2,1,4,1,3,5,4,5,0,1,1,4,3,1,2,17,0,1,6,1,9,1,8,1,10,1,3,
    8,0,1,4,1,14,11,15,1,14,2,12,1,5,1,0,1,10,1,4,35,0,1,4,1,7,4,11,1,8,1,5,
    8,0,1,1,1,4,1,1,1,6,2,13,3,12,1,9,4,0,1,1,1,7,8,8,2,9,1,7,1,1,1,0,
    1,13,4,14,1,15,1,8,48,0,1,3,1,9,1,11,1,1,12,0,1,7,10,10,1,8,3,0,1,3,1,8,
    1,12,1,6,1,1,12,0,1,1,1,5,3,6,1,5,1,0,1,7,1,13,1,12,2,13,1,12,1,4,12,0,
    1,3,1,13,1,15,15,0,1,2,1,8,3,10,1,13,30,15,2,14,1,5,4,1,24,0,2,13,1,1,13,0,
    1,1,1,8,1,15,1,4,32,0,1,4,1,2,255,0,233,0,1,1,16,0,1,10,1,4,34,0,1,1,1,4,
    1,6,1,14,41,15,1,8,1,1,19,0,1,4,1,14,3,12,2,11,1,12,1,1,4,0,1,2,2,6,2,7,
    1,2,16,0,1,1,1,6,1,9,1,8,1,9,1,3,7,0,1,1,1,10,15,15,1,5,1,0,1,7,35,0,
    1,4,1,13,1,15,1,14,2,15,1,14,1,15,1,14,1,6,10,0,1,10,1,13,1,11,2,12,1,13,1,10,
    19,0,1,12,4,14,1,15,1,8,12,0,3,1,34,0,1,3,1,6,1,1,12,0,1,7,10,10,1,11,1,3,
    1,1,1,0,1,4,1,8,1,7,1,1,21,0,1,8,1,13,1,12,1,13,1,14,1,12,1,5,12,0,1,3,
    1,12,16,0,1,5,1,11,3,10,27,15,1,14,3,9,1,7,1,5,1,4,3,5,24,0,1,14,1,12,15,0,
    1,1,1,10,1,4,32,0,2,2,255,0,250,0,1,6,1,3,36,0,1,6,42,15,1,12,1,1,19,0,1,1,
    1,6,1,7,1,8,4,12,1,1,5,0,1,1,3,2,17,0,1,1,1,7,1,9,1,8,1,10,1,3,7,0,
    1,1,1,8,15,10,1,6,1,0,1,1,35,0,1,13,6,14,1,13,1,15,1,10,1,1,9,0,1,3,1,11,
    1,13,1,12,1,11,1,10,1,6,19,0,1,13,1,15,3,14,1,15,1,8,12,0,1,1,3,2,48,0,1,9,
    1,10,10,9,1,8,1,7,1,2,2,3,23,0,1,1,1,8,2,13,1,12,2,13,1,5,12,0,1,1,16,0,
    1,3,1,9,3,10,27,15,1,14,1,7,3,8,4,9,1,5,24,0,1,14,1,12,16,0,2,1,255,0,255,0,
    29,0,2,1,36,0,1,1,1,10,42,15,1,9,1,1,21,0,1,1,1,6,1,12,2,13,1,1,26,0,1,1,
    1,6,1,9,1,8,1,9,1,3,8,0,1,1,1,3,1,2,11,3,1,2,1,3,1,2,17,0,1,1,1,3,
    1,2,1,3,1,1,14,0,1,5,9,14,1,8,11,0,1,4,2,10,1,9,2,8,1,5,18,0,1,8,3,12,
    1,11,1,13,1,7,12,0,1,1,3,2,48,0,1,8,12,9,1,10,1,9,1,10,1,8,1,6,1,2,23,0,
    1,8,1,14,1,13,3,12,13,7,1,3,16,0,1,6,1,11,2,10,1,13,26,15,1,14,8,11,1,6,24,0,
    1,14,1,11,255,0,255,0,86,0,1,5,2,15,1,14,38,15,1,14,1,5,24,0,1,4,2,7,1,1,3,0,
    1,1,5,5,1,2,16,0,1,1,1,7,1,9,1,8,1,10,1,3,7,0,1,1,1,6,13,8,1,9,1,6,
    19,0,3,1,15,0,1,13,9,15,1,8,12,0,1,6,1,10,2,9,1,8,1,5,18,0,1,4,5,6,1,3,
    12,0,1,1,3,2,2,0,2,2,44,0,1,6,12,9,1,7,1,4,1,15,1,14,1,15,1,6,23,0,1,1,
    1,8,1,14,2,13,1,12,11,13,1,14,1,9,1,1,16,0,1,5,3,10,1,11,26,15,1,14,8,11,1,2,
    23,0,1,1,1,14,1,10,255,0,255,0,84,0,1,2,1,0,1,4,2,15,1,13,38,15,1,8,32,0,1,2,
    1,7,1,6,1,7,1,6,1,7,1,3,16,0,1,1,1,7,2,9,1,10,1,3,8,0,1,4,1,10,10,9,
    1,10,1,9,1,3,1,1,37,0,10,2,1,1,12,0,5,1,19,0,6,5,1,3,12,0,1,1,3,2,2,0,
    1,4,1,5,44,0,1,4,10,9,1,10,1,8,1,3,1,1,1,15,1,14,1,15,1,12,1,3,24,0,1,7,
    1,12,1,13,11,12,1,13,1,8,1,1,17,0,1,2,1,9,3,10,26,15,1,14,8,11,25,0,1,5,1,9,
    255,0,255,0,61,0,1,2,21,0,1,2,1,4,1,0,1,4,2,15,1,11,38,15,1,7,55,0,1,1,1,7,
    2,9,1,10,1,3,4,0,1,1,1,9,1,11,2,13,1,10,10,9,1,8,1,2,39,0,9,5,1,3,35,0,
    1,2,1,0,1,4,4,5,1,6,1,3,11,0,1,1,4,2,47,0,1,3,1,1,1,5,7,9,1,8,1,1,
    1,9,1,8,1,3,1,2,1,15,2,14,1,15,1,6,25,0,1,1,1,3,1,6,10,11,1,6,20,0,1,9,
    1,12,1,11,1,12,1,14,26,15,1,14,7,11,1,1,24,0,1,1,1,7,255,0,255,0,82,0,1,2,2,3,
    1,0,1,4,2,15,1,6,1,7,1,13,28,15,1,14,5,13,1,10,1,13,1,7,25,0,1,2,1,6,1,1,
    4,0,1,1,22,0,1,3,1,15,1,14,2,15,1,10,1,3,1,5,1,1,1,0,1,1,4,14,1,12,9,9,
    1,8,1,2,7,0,1,1,1,8,12,7,1,2,18,0,1,12,1,7,6,6,1,7,1,4,4,0,1,1,1,10,
    6,15,1,10,1,1,19,0,1,4,1,7,1,4,1,0,6,5,1,3,10,0,1,1,1,9,1,14,3,13,1,8,
    21,0,1,3,1,13,4,15,1,13,1,6,1,10,1,15,1,14,2,15,1,2,11,0,1,7,1,1,1,0,1,5,
    3,9,1,8,1,2,3,0,1,9,1,8,1,3,1,2,1,15,5,14,4,15,1,14,1,5,52,0,1,3,1,13,
    2,15,1,14,6,15,7,14,14,15,1,14,1,12,3,11,1,9,1,8,1,4,13,0,1,1,1,4,1,9,1,15,
    3,14,1,15,1,2,2,0,1,1,1,4,13,0,1,3,1,5,255,0,255,0,67,0,1,2,2,3,1,0,1,4,
    2,15,1,7,1,6,1,7,1,12,27,15,1,13,1,12,1,13,3,12,1,8,1,13,1,7,25,0,1,3,1,6,
    1,1,3,0,1,1,1,9,1,8,2,9,1,5,18,0,1,3,1,14,3,15,1,13,1,6,1,4,1,1,7,0,
    1,5,1,10,6,9,1,8,1,2,8,0,1,1,1,10,1,8,9,7,1,8,1,6,18,0,1,7,2,13,1,3,
    1,5,5,6,1,3,4,0,1,1,1,13,3,15,1,14,2,10,1,9,1,5,19,0,1,7,1,11,1,4,1,0,
    1,5,1,6,4,5,1,3,10,0,1,1,1,8,4,13,1,11,1,1,21,0,1,5,1,13,3,15,1,14,1,11,
    1,13,3,15,1,11,1,1,10,0,1,4,1,8,1,1,2,0,1,1,2,7,1,2,4,0,1,9,1,8,1,3,
    1,2,1,15,5,14,1,13,4,15,1,10,6,2,1,1,45,0,1,9,10,15,1,13,1,11,4,12,1,13,16,15,
    1,11,2,9,2,8,1,7,2,0,1,2,3,0,1,3,3,8,1,1,4,0,1,1,1,9,1,12,2,10,1,7,
    18,0,1,6,1,9,255,0,255,0,67,0,1,2,2,3,1,0,1,4,2,15,1,7,1,6,1,7,1,12,6,15,
    1,14,1,11,19,15,1,8,1,5,1,6,1,5,1,8,1,10,1,5,1,12,1,7,25,0,1,2,1,3,4,0,
    1,1,1,4,1,5,1,6,1,5,1,1,19,0,1,1,1,10,1,13,2,15,1,5,1,1,8,0,1,3,1,9,
    5,10,1,8,1,2,9,0,1,1,1,10,1,9,1,8,8,7,1,6,1,2,18,0,1,11,1,14,1,12,2,0,
    1,4,2,5,1,4,1,1,5,0,1,1,2,15,1,12,1,7,1,3,1,0,1,8,1,11,1,9,1,0,2,2,
    1,1,15,0,1,7,1,11,1,4,1,0,2,6,4,5,1,3,12,0,1,3,1,10,1,12,1,14,1,12,1,1,
    23,0,1,8,1,12,2,15,1,12,1,14,1,15,1,13,1,10,1,1,10,0,1,3,2,8,1,1,10,0,1,9,
    1,8,1,3,1,2,5,14,1,15,1,2,1,5,1,12,9,15,1,4,44,0,1,5,1,14,9,15,1,14,1,12,
    5,11,1,14,16,15,1,8,1,5,1,9,2,8,1,7,1,0,1,2,1,15,1,6,1,0,1,3,1,7,2,8,
    1,7,1,1,10,0,1,1,17,0,1,6,1,9,255,0,255,0,67,0,1,2,2,3,1,0,1,4,2,15,1,7,
    1,6,1,7,1,12,6,15,1,10,1,11,17,15,1,14,1,15,1,4,1,2,1,4,1,5,2,12,1,5,1,12,
    1,7,5,0,1,2,52,0,1,2,1,10,1,7,11,0,1,4,5,6,1,2,10,0,1,1,1,10,2,9,1,8,
    7,7,1,5,2,2,1,1,16,0,1,10,1,14,1,11,3,0,2,1,7,0,1,1,1,8,1,10,1,2,3,0,
    1,8,1,11,1,8,1,0,1,10,1,14,1,13,1,7,14,0,1,7,1,11,1,4,1,0,2,6,4,5,1,2,
    14,0,1,4,1,10,1,6,26,0,1,8,1,10,1,5,1,8,1,10,1,1,12,0,1,5,2,8,1,1,10,0,
    1,9,1,8,1,3,1,2,2,14,4,15,1,3,2,0,1,7,1,11,1,14,1,15,1,14,3,15,1,8,1,1,
    43,0,1,1,1,10,9,15,1,14,1,12,6,11,1,14,16,15,1,8,1,4,2,8,1,7,1,6,1,0,1,2,
    1,15,1,11,1,0,1,3,1,7,1,8,1,7,1,6,1,1,6,0,1,1,1,3,3,4,17,0,1,6,1,9,
    255,0,255,0,67,0,1,2,2,3,1,0,1,4,2,15,1,7,1,6,1,7,1,12,6,15,1,10,1,11,16,15,
    1,14,1,13,1,15,1,2,1,3,1,9,1,13,1,15,1,12,1,5,1,12,1,7,4,0,1,2,1,3,20,0,
    2,2,34,0,2,1,4,0,1,1,1,2,2,3,5,2,12,0,1,1,1,10,3,9,1,8,5,7,1,9,2,12,
    2,11,1,4,15,0,1,9,1,13,1,10,19,0,1,8,1,11,1,8,1,0,1,4,1,8,1,9,1,6,14,0,
    1,7,1,11,1,4,1,0,1,6,1,8,4,3,1,1,24,0,1,1,1,2,1,1,34,0,1,4,1,8,1,9,
    1,1,10,0,1,9,1,8,1,3,1,1,1,13,1,12,1,9,2,10,1,11,1,3,4,0,1,6,1,14,2,15,
    1,12,1,8,45,0,1,6,1,14,10,15,1,14,6,11,1,14,16,15,1,8,1,3,1,8,1,9,1,6,1,3,
    1,0,1,2,1,15,1,10,1,0,1,2,1,4,1,8,1,7,1,4,10,0,1,2,1,1,17,0,1,6,1,9,
    255,0,255,0,67,0,1,1,1,4,1,2,1,0,1,4,2,15,1,7,1,6,1,7,1,13,6,15,1,10,1,12,
    17,15,1,13,1,12,1,1,1,9,1,13,1,14,1,15,1,12,1,5,1,12,1,7,4,0,1,6,1,5,20,0,
    1,5,1,11,1,1,33,0,1,5,1,9,3,0,1,2,2,8,7,9,1,4,11,0,1,1,1,10,4,9,1,8,
    3,7,1,6,1,9,1,8,2,7,1,8,1,3,15,0,1,8,1,15,1,9,19,0,1,8,1,10,1,8,19,0,
    1,7,1,10,1,4,1,0,1,6,1,10,29,0,1,7,1,12,1,2,34,0,1,1,1,4,1,5,11,0,1,9,
    1,7,1,3,1,1,1,13,1,11,1,0,1,1,1,4,1,10,1,2,5,0,1,5,1,8,1,6,1,2,45,0,
    1,2,1,12,12,15,1,13,5,11,1,14,16,15,1,9,1,1,1,4,1,5,1,2,1,1,1,0,1,2,1,15,
    1,10,1,0,2,1,1,4,1,3,1,1,29,0,1,6,1,9,255,0,255,0,59,0,1,1,8,0,1,1,2,0,
    1,4,1,15,1,14,2,6,1,7,1,12,6,15,2,9,17,15,1,14,1,9,1,2,1,13,3,15,1,12,1,4,
    1,12,1,8,4,0,1,5,1,3,20,0,1,2,1,5,1,1,33,0,1,2,1,5,3,0,1,1,2,4,1,7,
    1,8,1,9,1,10,1,11,1,10,1,8,1,1,11,0,1,1,1,10,4,9,1,8,3,6,3,5,1,4,1,5,
    1,2,16,0,1,2,1,6,1,3,19,0,1,9,1,10,1,9,1,1,18,0,1,8,1,10,1,4,1,0,1,2,
    1,4,29,0,1,4,1,6,1,1,48,0,1,10,1,7,1,4,1,0,1,4,1,5,1,0,1,4,1,10,1,11,
    1,2,54,0,1,5,14,15,1,12,4,11,1,14,16,15,1,9,6,0,1,2,1,15,1,11,35,0,1,6,1,9,
    255,0,255,0,59,0,1,1,11,0,1,4,2,15,1,10,1,5,1,8,1,14,6,15,2,8,1,14,17,15,1,6,
    1,9,4,15,1,11,1,1,1,4,1,3,69,0,1,1,1,8,1,11,1,13,1,14,1,13,1,11,1,8,12,0,
    1,1,1,10,4,9,1,8,1,6,8,2,38,0,3,3,19,0,2,3,1,1,83,0,1,3,1,2,1,1,4,0,
    1,3,1,9,1,10,1,2,54,0,1,4,1,14,13,15,1,14,1,12,2,11,1,12,17,15,1,8,6,0,1,1,
    1,6,1,4,35,0,1,6,1,9,255,0,255,0,48,0,1,1,22,0,1,4,2,15,1,14,1,5,1,8,7,15,
    2,8,1,10,17,15,1,6,1,12,4,15,1,8,72,0,1,6,4,15,1,11,1,8,1,5,12,0,1,1,1,10,
    4,9,1,8,1,6,1,1,160,0,1,2,1,7,1,10,1,2,54,0,1,3,1,10,1,14,13,15,3,14,18,15,
    1,6,44,0,1,6,1,9,255,0,255,0,11,0,1,2,59,0,1,4,1,14,2,15,1,12,1,13,7,15,2,7,
    1,8,16,15,1,14,1,12,1,14,3,15,1,14,1,3,72,0,1,1,4,3,2,5,1,4,12,0,1,1,1,10,
    4,9,1,7,1,6,1,1,161,0,1,5,1,11,1,2,54,0,1,2,1,8,1,12,34,15,1,5,44,0,1,6,
    1,9,255,0,255,0,18,0,2,1,28,0,1,2,21,0,1,1,1,5,1,13,10,15,1,14,1,6,2,7,1,12,
    21,15,1,13,1,1,55,0,1,2,21,0,1,3,1,4,1,3,12,0,1,1,1,10,4,9,1,6,1,5,1,1,
    13,0,1,2,147,0,1,5,1,11,1,2,54,0,1,1,1,7,1,9,1,12,33,15,1,4,1,0,1,8,1,11,
    1,5,40,0,1,5,1,7,255,0,255,0,14,0,1,2,13,0,1,2,14,0,2,1,4,0,1,2,10,0,1,2,
    9,0,1,3,1,5,1,11,10,15,1,14,1,7,1,8,1,7,1,10,21,15,1,12,6,0,1,2,15,0,1,2,
    13,0,1,2,28,0,1,2,12,0,1,3,1,4,1,3,12,0,1,1,1,10,1,9,1,8,1,7,1,10,1,6,
    1,5,1,1,2,0,1,2,19,0,1,2,15,0,1,2,12,0,2,1,108,0,1,4,1,10,1,2,55,0,1,6,
    1,11,1,10,1,11,31,15,1,12,1,5,1,10,2,15,1,14,1,2,26,0,2,1,11,0,1,5,1,7,255,0,
    255,0,26,0,1,2,19,0,1,2,8,0,2,1,13,0,1,4,1,5,1,8,10,15,1,14,3,7,1,8,1,13,
    20,15,1,8,4,0,2,1,28,0,1,2,28,0,2,1,13,0,1,4,2,3,2,0,1,1,1,2,8,0,1,1,
    1,10,1,8,1,2,1,4,1,11,2,5,1,1,20,0,2,1,28,0,1,2,28,0,2,1,80,0,1,2,1,9,
    1,3,55,0,1,4,4,10,1,12,29,15,1,14,1,13,4,15,1,1,39,0,1,4,1,6,255,0,255,0,24,0,
    1,2,17,0,4,1,5,0,1,1,1,0,2,1,15,0,2,5,1,8,10,15,1,12,1,6,1,8,1,7,1,8,
    1,11,20,15,1,4,2,0,2,1,17,0,1,2,10,0,1,2,28,0,2,1,15,0,2,3,1,2,2,0,1,1,
    1,4,1,2,7,0,1,1,1,4,2,0,1,3,1,10,2,5,1,1,18,0,2,1,28,0,1,2,28,0,2,1,
    83,0,1,7,1,3,55,0,1,2,1,9,4,10,34,15,1,14,1,1,39,0,1,3,1,4,255,0,255,0,12,0,
    1,2,57,0,2,5,1,6,10,15,1,12,1,7,1,8,2,7,1,10,19,15,1,14,21,0,1,2,28,0,2,1,
    32,0,1,1,1,4,3,1,9,0,1,3,1,10,1,5,1,3,1,1,6,0,2,1,28,0,1,2,125,0,2,6,
    55,0,1,2,1,8,3,10,1,9,1,14,33,15,1,12,40,0,2,2,255,0,255,0,11,0,1,1,9,0,2,1,
    23,0,1,1,1,0,1,1,2,0,1,1,18,0,1,4,1,6,1,5,1,13,9,15,1,10,4,7,1,8,1,13,
    18,15,1,11,20,0,1,1,4,0,2,1,3,0,1,1,53,0,1,1,1,3,1,0,2,1,9,0,1,1,1,6,
    1,2,164,0,1,4,1,6,1,1,55,0,1,6,1,9,3,10,1,11,33,15,1,11,40,0,2,1,255,0,255,0,
    10,0,1,1,8,0,1,1,29,0,1,1,20,0,1,4,1,6,1,5,1,9,9,15,1,10,3,7,1,8,1,7,
    1,10,18,15,1,6,1,1,1,2,1,1,16,0,1,1,8,0,1,1,29,0,1,1,25,0,2,1,1,0,2,1,
    28,0,1,1,28,0,1,1,118,0,1,3,1,6,1,1,55,0,1,6,5,10,33,15,1,9,255,0,255,0,52,0,
    1,1,7,0,3,1,5,0,1,1,20,0,1,1,1,0,1,1,5,0,2,1,12,0,1,1,3,5,1,6,9,15,
    1,8,1,7,1,8,1,7,2,8,1,9,1,14,17,15,1,9,1,10,1,12,1,8,1,1,1,0,1,1,13,0,
    1,1,6,0,4,1,5,0,1,1,20,0,1,1,1,0,1,1,5,0,1,1,21,0,3,1,5,0,1,1,20,0,
    1,1,1,0,1,1,26,0,4,1,117,0,1,1,1,6,1,2,55,0,1,5,1,11,4,10,33,15,1,8,255,0,
    255,0,52,0,1,1,1,0,1,1,5,0,1,1,3,0,1,1,3,0,1,1,20,0,1,1,4,0,1,1,2,0,
    2,1,12,0,1,2,1,5,1,6,1,5,1,6,1,13,8,15,2,8,1,7,3,8,1,7,1,11,20,15,1,14,
    1,4,1,0,1,1,13,0,1,1,7,0,1,1,3,0,1,1,3,0,1,1,13,0,1,1,6,0,1,1,4,0,
    1,1,2,0,2,1,19,0,2,1,3,0,1,1,3,0,1,1,20,0,1,1,4,0,1,1,16,0,1,1,7,0,
    1,1,3,0,1,1,29,0,1,1,86,0,1,2,1,1,55,0,1,4,1,9,4,10,1,13,32,15,1,6,255,0,
    255,0,52,0,1,2,2,1,9,0,1,1,29,0,1,1,16,0,1,2,1,5,2,6,1,5,1,10,8,15,1,13,
    1,7,4,8,1,7,1,10,20,15,1,14,1,5,15,0,1,2,1,1,10,0,1,1,16,0,1,1,1,2,11,0,
    1,1,28,0,1,1,29,0,1,1,16,0,1,2,1,1,10,0,1,1,29,0,1,1,143,0,1,2,1,8,4,10,
    1,12,8,15,1,14,1,12,1,13,21,15,1,4,255,0,255,0,50,0,2,1,60,0,1,4,3,5,1,7,9,15,
    1,12,1,7,1,8,1,7,3,8,1,13,19,15,1,14,1,5,61,0,2,1,4,0,1,1,251,0,1,1,1,7,
    4,10,1,11,7,15,1,14,1,11,1,10,1,11,21,15,1,4,255,0,255,0,53,0,1,1,2,2,28,0,2,1,
    11,0,2,1,12,0,1,1,1,4,3,5,1,6,1,13,9,15,1,13,1,6,2,7,1,8,1,7,1,12,19,15,
    1,13,1,3,16,0,1,1,2,2,27,0,2,2,1,1,26,0,1,1,58,0,1,1,2,2,182,0,1,1,1,7,
    5,10,7,15,1,11,1,10,2,11,1,13,20,15,1,2,255,0,255,0,52,0,1,2,1,1,28,0,1,2,1,0,
    2,1,25,0,1,2,4,5,1,6,1,10,10,15,1,12,1,7,3,8,1,10,1,14,18,15,1,12,1,1,15,0,
    1,2,1,1,28,0,1,2,24,0,2,1,2,0,1,2,1,1,27,0,2,1,28,0,1,2,1,1,27,0,2,1,
    28,0,1,2,127,0,1,5,5,10,1,13,5,15,1,14,1,10,4,11,19,15,1,14,1,1,39,0,2,1,255,0,
    255,0,9,0,2,1,3,0,1,2,5,0,2,1,21,0,2,1,1,0,1,2,1,1,2,0,1,2,20,0,1,4,
    2,5,1,6,1,5,1,11,11,15,1,11,1,7,3,8,1,13,18,15,1,10,19,0,1,2,5,0,2,1,21,0,
    2,1,5,0,1,2,28,0,2,1,28,0,1,2,22,0,1,2,5,0,2,1,176,0,1,5,5,10,1,12,5,15,
    1,12,5,11,1,13,18,15,1,13,1,1,255,0,255,0,51,0,1,2,1,1,5,0,4,1,19,0,1,2,6,0,
    1,2,1,0,1,2,19,0,1,2,1,0,3,6,1,5,1,6,1,13,12,15,1,10,1,7,2,8,1,11,18,15,
    1,8,15,0,1,1,6,0,2,1,21,0,1,2,6,0,1,2,21,0,1,1,6,0,4,1,19,0,1,2,28,0,
    1,2,6,0,2,1,21,0,1,2,28,0,1,1,29,0,1,2,98,0,1,5,5,10,1,11,5,15,1,11,1,10,
    4,11,1,12,18,15,1,12,1,1,39,0,1,1,255,0,255,0,11,0,2,1,2,0,1,2,1,0,1,2,3,0,
    2,1,21,0,4,1,3,0,1,2,3,0,2,1,14,0,1,1,1,11,2,6,1,5,1,7,13,15,1,14,1,10,
    2,8,1,9,1,14,16,15,1,14,1,5,19,0,1,2,5,0,2,1,18,0,1,2,2,0,2,1,5,0,1,2,
    15,0,2,1,11,0,2,1,15,0,1,2,12,0,1,2,18,0,2,1,2,0,1,2,5,0,2,1,176,0,1,4,
    1,9,4,10,1,11,1,14,3,15,1,13,3,10,4,11,1,13,17,15,1,10,1,1,255,0,255,0,50,0,1,1,
    1,0,1,2,1,1,10,0,1,1,1,0,1,1,13,0,1,1,1,0,1,1,10,0,2,1,1,0,1,1,9,0,
    2,1,1,0,3,1,1,10,1,9,1,6,1,5,1,8,2,15,1,13,1,12,10,15,1,14,1,10,1,8,1,7,
    1,13,16,15,1,13,1,1,14,0,3,1,11,0,1,1,1,0,1,2,15,0,1,1,10,0,4,1,12,0,3,1,
    11,0,1,1,1,0,1,2,13,0,1,1,1,0,1,1,10,0,4,1,14,0,1,1,11,0,1,2,1,0,1,2,
    13,0,1,1,1,0,1,1,10,0,2,1,14,0,1,1,1,0,1,1,11,0,1,2,115,0,1,2,1,9,5,10,
    1,13,3,15,1,11,4,10,3,11,1,12,17,15,1,8,40,0,2,1,255,0,255,0,12,0,1,1,1,0,1,1,
    3,0,1,1,25,0,1,1,1,0,2,1,23,0,1,11,1,15,1,6,1,4,1,7,2,15,1,12,1,7,1,13,
    10,15,1,14,1,9,1,7,1,12,16,15,1,11,6,0,1,2,76,0,1,1,239,0,1,8,1,11,4,10,1,12,
    2,15,1,13,6,10,2,11,1,10,1,13,16,15,1,5,255,0,255,0,54,0,3,1,1,0,1,1,1,0,1,1,
    2,0,1,1,7,0,1,1,12,0,1,1,1,2,2,1,1,0,1,1,1,0,3,1,6,0,1,1,11,0,1,1,
    1,11,1,15,1,11,1,5,1,8,2,15,1,11,1,5,1,12,11,15,1,14,1,8,1,13,16,15,1,9,4,0,
    1,2,1,6,1,11,1,1,11,0,1,1,7,0,1,1,7,0,1,1,13,0,1,1,6,0,2,1,6,0,1,1,
    5,0,1,1,7,0,1,1,3,0,2,1,1,0,2,1,7,0,1,1,13,0,1,1,6,0,2,1,6,0,1,1,
    13,0,1,1,7,0,1,1,7,0,1,1,13,0,1,1,7,0,1,1,6,0,1,1,13,0,1,1,7,0,1,1,
    21,0,1,1,95,0,1,1,1,7,2,9,3,10,1,11,2,15,1,12,5,10,1,11,1,10,2,11,1,12,16,15,
    1,3,13,0,1,1,7,0,1,1,7,0,1,1,12,0,2,1,255,0,255,0,11,0,1,2,1,0,1,2,1,1,
    3,0,1,1,1,2,7,0,1,1,2,0,2,1,8,0,3,1,1,2,1,1,2,0,3,1,6,0,1,1,3,0,
    1,1,6,0,1,1,1,11,1,14,2,15,1,7,1,10,2,15,1,11,1,4,1,8,1,14,11,15,1,13,1,14,
    15,15,1,14,1,4,2,0,1,1,1,6,1,12,1,15,1,13,1,1,1,0,1,1,9,0,1,1,1,0,1,1,
    4,0,1,1,1,2,7,0,1,1,2,0,2,1,8,0,4,1,4,0,2,1,6,0,1,1,3,0,2,1,1,2,
    1,0,2,1,4,0,1,1,1,0,1,2,4,0,1,1,1,2,7,0,1,1,2,0,2,1,8,0,4,1,4,0,
    2,1,6,0,1,1,3,0,1,1,9,0,1,1,1,0,1,1,4,0,1,1,1,2,7,0,1,1,2,0,1,1,
    9,0,3,1,6,0,1,1,6,0,1,1,13,0,1,1,1,0,1,1,5,0,1,1,20,0,3,1,88,0,1,1,
    6,0,1,8,1,12,1,11,3,10,1,12,2,15,1,12,6,10,3,11,1,14,16,15,1,4,13,0,1,1,1,0,
    1,1,5,0,1,1,7,0,1,1,12,0,3,1,255,0,255,0,12,0,1,2,6,0,1,1,9,0,2,1,10,0,
    2,1,6,0,1,1,9,0,1,1,5,0,1,1,1,5,1,10,1,14,2,15,1,11,1,10,2,15,1,10,2,5,
    1,12,28,15,1,14,1,2,1,0,1,1,1,8,3,15,1,10,1,1,1,0,1,1,11,0,1,1,6,0,1,1,
    9,0,2,1,10,0,1,1,13,0,1,1,3,0,1,1,1,0,1,1,1,0,2,1,6,0,1,2,16,0,2,1,
    10,0,1,1,17,0,1,1,11,0,1,1,16,0,1,1,11,0,1,1,29,0,1,1,28,0,1,1,88,0,1,1,
    6,0,1,10,2,15,1,11,1,9,2,10,1,14,1,15,1,14,1,11,5,10,1,11,1,10,1,13,16,15,1,14,
    1,2,15,0,1,1,28,0,1,1,255,0,255,0,20,0,1,2,2,0,1,1,25,0,2,1,1,0,2,1,11,0,
    1,3,1,7,1,5,1,13,3,15,1,14,2,15,1,9,1,5,1,6,1,7,1,14,27,15,1,12,1,1,1,0,
    1,3,1,14,3,15,1,9,21,0,1,1,1,2,2,0,1,1,28,0,2,1,1,0,1,1,5,0,1,1,252,0,
    1,7,2,15,1,14,1,10,1,9,1,10,1,11,2,15,1,13,4,10,2,11,1,12,17,15,1,12,1,2,255,0,
    255,0,55,0,1,1,1,2,5,0,1,1,1,2,2,1,2,0,1,2,1,1,1,0,1,1,13,0,2,1,5,0,
    2,2,1,1,2,0,1,1,1,2,10,0,1,1,1,4,1,6,1,5,1,9,6,15,1,9,1,5,1,7,1,5,
    1,11,7,15,2,13,18,15,1,10,1,0,1,1,1,10,4,15,1,7,13,0,1,2,5,0,4,1,2,0,1,2,
    16,0,2,1,5,0,2,2,1,1,2,0,1,1,1,2,1,0,1,1,5,0,1,1,2,0,2,1,4,0,1,2,
    5,0,1,1,2,2,3,0,1,2,16,0,2,1,5,0,2,2,1,1,2,0,2,1,16,0,1,2,5,0,1,1,
    2,2,3,0,1,1,16,0,2,1,7,0,1,1,20,0,1,1,58,0,1,1,66,0,1,5,1,14,2,15,1,14,
    1,10,1,9,1,10,1,14,2,15,1,12,4,10,1,11,18,15,1,10,1,1,14,0,1,1,5,0,1,1,1,0,
    1,1,3,0,1,1,16,0,2,1,255,0,255,0,6,0,1,1,1,0,1,2,1,1,1,0,1,1,1,0,1,2,
    4,0,1,1,2,2,2,0,1,1,1,3,1,0,1,1,11,0,1,1,1,0,1,1,1,0,2,1,3,0,2,1,
    1,2,1,1,2,0,1,2,1,1,7,0,1,1,1,0,1,2,4,5,1,14,5,15,1,10,1,6,3,7,1,14,
    6,15,2,10,18,15,1,5,1,1,1,5,5,15,1,3,10,0,1,1,2,0,1,1,1,0,1,2,5,0,2,2,
    3,0,1,2,13,0,1,1,3,0,2,1,3,0,2,1,1,2,1,1,2,0,1,2,1,1,3,0,1,2,3,0,
    1,1,4,0,1,1,2,0,1,1,1,0,1,2,4,0,1,1,2,2,2,0,1,1,1,2,7,0,1,1,4,0,
    2,1,8,0,2,1,1,2,1,1,2,0,1,2,1,1,12,0,1,1,2,0,1,1,1,0,1,2,4,0,1,1,
    2,2,2,0,1,1,1,2,12,0,2,1,14,0,2,1,12,0,1,1,2,0,1,1,12,0,1,2,12,0,2,1,
    28,0,1,1,69,0,1,4,1,14,3,15,1,14,2,10,1,11,2,15,1,14,1,11,3,10,1,14,12,15,1,14,
    5,15,1,8,15,0,1,1,1,0,1,1,9,0,1,1,1,2,12,0,2,1,255,0,255,0,13,0,1,1,5,0,
    2,1,2,0,2,2,2,0,1,1,1,2,1,0,2,1,3,0,1,1,13,0,1,2,2,0,1,1,1,2,1,1,
    5,0,1,2,3,0,1,1,1,2,1,0,1,1,3,5,1,4,1,11,5,15,1,10,1,5,3,6,1,12,6,15,
    1,10,1,7,1,13,16,15,1,14,1,1,1,2,1,12,5,15,1,2,1,1,3,0,2,1,12,0,2,1,2,0,
    2,2,10,0,1,2,6,0,2,1,5,0,1,2,2,0,1,1,1,2,3,0,1,1,1,2,1,0,1,1,3,0,
    1,1,1,2,12,0,2,1,2,0,1,2,6,0,2,1,3,0,1,2,13,0,1,2,2,0,1,1,1,2,1,1,
    17,0,1,2,5,0,2,1,2,0,1,2,11,0,1,2,163,0,1,2,1,13,4,15,1,14,2,10,1,13,2,15,
    1,13,1,10,1,11,1,14,19,15,1,14,1,7,255,0,255,0,51,0,1,1,5,2,7,0,2,1,2,2,2,0,
    1,2,1,0,1,1,1,3,1,2,1,1,1,0,1,2,3,0,2,2,2,0,1,1,1,2,7,0,2,1,1,2,
    2,0,2,1,1,0,3,2,1,0,1,1,1,2,1,0,1,1,1,4,3,5,1,7,5,15,1,10,1,5,4,7,
    1,14,5,15,1,12,1,5,1,11,16,15,1,12,1,1,1,5,5,15,1,14,1,2,1,1,2,2,1,0,1,1,
    1,2,2,0,1,1,1,2,2,0,2,2,7,0,1,1,1,0,1,2,3,0,1,2,1,0,1,1,2,2,1,1,
    5,0,2,2,1,0,1,1,1,2,1,1,8,0,2,1,2,0,1,2,1,1,1,0,3,2,1,0,1,1,1,2,
    2,0,1,1,1,2,2,0,2,2,9,0,1,2,5,0,1,1,2,2,1,1,1,0,1,2,3,0,1,2,1,1,
    2,0,2,1,8,0,2,1,5,0,1,2,1,0,1,2,6,0,1,1,1,2,1,0,2,2,9,0,1,2,5,0,
    1,1,2,2,1,1,1,0,1,2,3,0,1,2,3,0,2,1,15,0,1,2,7,0,1,1,1,2,3,0,1,2,
    15,0,2,1,108,0,1,2,1,13,5,15,1,13,1,9,1,11,3,15,1,11,1,12,21,15,1,8,14,0,1,2,
    9,0,1,2,5,0,2,1,64,0,
};
// ------------------------------------------------------------ drawing ----

struct Box {
    double x = 0.0, y = 0.0, w = 0.0, h = 0.0;
};

struct Rgba {
    float r = 1.0f, g = 1.0f, b = 1.0f, a = 1.0f;
};

struct Painter {
    std::function<void(const Box&, Rgba, float rounding)> fill;
    std::function<void(const Box&, Rgba, float rounding, float thickness)> outline;
    // Text with its top left at x, y.
    std::function<void(double x, double y, const std::string&, float size, int32_t weight, Rgba)> text;
    std::function<void(const std::string&, float size, int32_t weight, float& w, float& h)> measure;
    // Draws the backdrop picture over the box; false: there is none.
    std::function<bool(const Box&)> backdrop;
    // A box going from `left` at its left edge to `right` at its right one
    // (VISE 0.9's gradient). None: drawn in thin strips.
    std::function<void(const Box&, Rgba left, Rgba right)> fade;
    // Draws the palms of the game's Settings page over the box (the part of
    // the screen they stand in); false: there are none.
    std::function<bool(const Box&)> palms;
    // The start menu's look (3.4.0): the page opened from the Start Menu mod
    // before the game loads, drawn over the menu's sunset in its colours.
    bool start_look = false;
};

// The game's Settings page, measured (VISE's ui_kit_look.luau, 1041 high,
// here in 1080-high units): words, the ink on a highlight, the pink rule.
const Rgba kText{249 / 255.0f, 249 / 255.0f, 249 / 255.0f, 1.0f};
const Rgba kInk{32 / 255.0f, 32 / 255.0f, 44 / 255.0f, 1.0f};
const Rgba kPink{253 / 255.0f, 138 / 255.0f, 180 / 255.0f, 1.0f};
// The settings window and the question on the way out: a deep purple.
const Rgba kSheet{38 / 255.0f, 20 / 255.0f, 48 / 255.0f, 0.985f};

// The page's colours: the game's Settings page, or (3.4.0) the start menu's
// (Start Menu's own: words white, the rows away from the highlight dim, a
// plum highlight with a coral glint, coral for the game's pink; its sunset
// shows behind, darkened).
struct Look {
    bool start = false;
    Rgba text;      // words
    Rgba dim;       // a list's words away from the highlight
    Rgba lit;       // words on the highlight
    Rgba ink;       // dark words on a light cap (a key's)
    Rgba accent;    // the game's pink, the start menu's coral
    Rgba sheet;     // the question on the way out
};
const Look kGameLook{false, kText, kText, kInk, kInk, kPink, kSheet};
const Look kStartLook{true,
                      {1.0f, 1.0f, 1.0f, 1.0f},
                      {166 / 255.0f, 160 / 255.0f, 172 / 255.0f, 1.0f},
                      {1.0f, 1.0f, 1.0f, 1.0f},
                      {40 / 255.0f, 16 / 255.0f, 36 / 255.0f, 1.0f},
                      {245 / 255.0f, 126 / 255.0f, 86 / 255.0f, 1.0f},
                      {34 / 255.0f, 13 / 255.0f, 30 / 255.0f, 1.0f}};   // 3.5.0: opaque (was 0.96: the info showed through)
// The start menu's highlight: plum, from dark at its left to lighter, a
// little see-through.
const Rgba kPlumLeft{0x3d / 255.0f, 0x1a / 255.0f, 0x37 / 255.0f, 0.86f};
const Rgba kPlumRight{0x6b / 255.0f, 0x24 / 255.0f, 0x43 / 255.0f, 0.86f};
// The start menu's look (3.5.0): each part of the page in a dark box, all
// alike, so its words read over the sunset (the user: "add dark boxes behind
// all of the screen squares, and make them look unified"); the key hints in
// Start Menu's own grey, as its Saves page has them, smaller and on the
// picture ("make them smaller and remove the black box behind").
// The boxes: plum, a coral line along their tops, no box behind the title
// (the user picked it from seven looks, 2026-12-21: D, "Lined up"; "remove
// the box from the MANAGE MODS header").
const Rgba kBoxFill{34 / 255.0f, 12 / 255.0f, 30 / 255.0f, 0.82f};
const Rgba kBoxTop{245 / 255.0f, 126 / 255.0f, 86 / 255.0f, 1.0f};
const Rgba kHintGrey{140 / 255.0f, 134 / 255.0f, 148 / 255.0f, 1.0f};

const Look& look_of(const Painter& paint)
{
    return paint.start_look ? kStartLook : kGameLook;
}

Rgba alpha(Rgba c, float a)
{
    c.a *= a;
    return c;
}

// The game's Settings page behind its words, measured on the game's own
// frames (1920 x 1080): its purple in 16 x 9 cells, brightest at the top
// right, darkest at the bottom left.
const uint8_t kBackGrid[9][16][3] = {
    {{97, 61, 104}, {102, 63, 108}, {106, 65, 110}, {111, 67, 113}, {115, 68, 116}, {120, 70, 119}, {124, 72, 122}, {128, 74, 125},
     {132, 76, 127}, {136, 77, 129}, {140, 79, 132}, {144, 80, 134}, {145, 81, 135}, {145, 81, 135}, {145, 81, 135}, {146, 82, 136}},
    {{91, 58, 100}, {94, 60, 102}, {98, 61, 105}, {102, 63, 108}, {106, 65, 111}, {111, 67, 113}, {115, 69, 116}, {120, 70, 119},
     {124, 72, 122}, {129, 74, 125}, {133, 76, 127}, {137, 78, 130}, {141, 80, 132}, {144, 81, 134}, {145, 81, 135}, {145, 81, 135}},
    {{86, 55, 94}, {88, 56, 97}, {91, 58, 99}, {93, 59, 102}, {99, 62, 105}, {103, 64, 108}, {107, 65, 111}, {112, 67, 114},
     {116, 69, 117}, {121, 71, 119}, {125, 73, 122}, {130, 75, 125}, {134, 76, 128}, {138, 78, 131}, {142, 80, 133}, {144, 81, 134}},
    {{82, 52, 91}, {85, 54, 93}, {87, 56, 96}, {90, 57, 98}, {93, 59, 101}, {96, 60, 103}, {99, 62, 106}, {104, 64, 109},
     {109, 66, 112}, {112, 67, 114}, {118, 70, 117}, {123, 72, 121}, {127, 74, 124}, {131, 75, 126}, {135, 77, 129}, {139, 78, 131}},
    {{78, 50, 87}, {80, 51, 89}, {82, 52, 91}, {85, 54, 94}, {88, 56, 96}, {90, 57, 99}, {93, 59, 101}, {96, 61, 104},
     {100, 62, 107}, {104, 64, 109}, {108, 66, 112}, {115, 68, 116}, {120, 71, 119}, {123, 72, 121}, {127, 74, 124}, {131, 75, 126}},
    {{74, 47, 84}, {76, 49, 86}, {78, 50, 88}, {81, 51, 90}, {83, 53, 92}, {86, 54, 94}, {88, 56, 97}, {91, 58, 99},
     {94, 59, 102}, {96, 61, 104}, {100, 62, 107}, {106, 65, 110}, {111, 67, 113}, {115, 68, 116}, {119, 70, 119}, {124, 72, 121}},
    {{69, 45, 81}, {72, 46, 82}, {74, 47, 84}, {76, 49, 86}, {79, 50, 88}, {81, 52, 90}, {84, 53, 92}, {86, 55, 95},
     {89, 56, 98}, {92, 58, 100}, {94, 59, 102}, {98, 61, 105}, {103, 63, 108}, {107, 65, 111}, {110, 66, 112}, {116, 69, 116}},
    {{67, 43, 79}, {68, 44, 80}, {70, 45, 81}, {72, 46, 83}, {74, 48, 85}, {77, 49, 86}, {79, 50, 88}, {81, 52, 90},
     {83, 53, 92}, {87, 55, 96}, {89, 56, 97}, {93, 59, 101}, {95, 60, 103}, {98, 61, 105}, {103, 63, 108}, {108, 65, 111}},
    {{67, 43, 79}, {67, 43, 79}, {67, 43, 79}, {68, 44, 80}, {70, 45, 81}, {73, 46, 83}, {75, 48, 85}, {77, 49, 87},
     {79, 50, 88}, {81, 52, 90}, {85, 54, 93}, {87, 55, 95}, {90, 57, 98}, {93, 59, 101}, {95, 60, 102}, {99, 62, 106}},
};

// The backdrop: that purple, smoothly between the cells' middles.
std::vector<uint8_t> make_backdrop(uint32_t w, uint32_t h)
{
    std::vector<uint8_t> rgba(static_cast<std::size_t>(w) * h * 4u);
    for (uint32_t y = 0; y < h; ++y) {
        const double gy = std::clamp((y + 0.5) / h * 9.0 - 0.5, 0.0, 8.0);
        const int y0 = std::min(static_cast<int>(gy), 7);
        const double fy = gy - y0;
        for (uint32_t x = 0; x < w; ++x) {
            const double gx = std::clamp((x + 0.5) / w * 16.0 - 0.5, 0.0, 15.0);
            const int x0 = std::min(static_cast<int>(gx), 14);
            const double fx = gx - x0;
            uint8_t* p = &rgba[(static_cast<std::size_t>(y) * w + x) * 4u];
            for (int i = 0; i < 3; ++i) {
                const double top = kBackGrid[y0][x0][i] * (1 - fx) + kBackGrid[y0][x0 + 1][i] * fx;
                const double bottom = kBackGrid[y0 + 1][x0][i] * (1 - fx) + kBackGrid[y0 + 1][x0 + 1][i] * fx;
                p[i] = static_cast<uint8_t>(std::clamp(top * (1 - fy) + bottom * fy + 0.5, 0.0, 255.0));
            }
            p[3] = 255;
        }
    }
    return rgba;
}

// The palms, as a picture (kPalmW x kPalmH): their ink, see-through
// between them.
std::vector<uint8_t> make_palms()
{
    std::vector<uint8_t> rgba(static_cast<std::size_t>(kPalmW) * kPalmH * 4u, 0);
    std::size_t at = 0;
    for (std::size_t i = 0; i + 1 < sizeof kPalmRuns && at < static_cast<std::size_t>(kPalmW) * kPalmH; i += 2) {
        const uint8_t level = kPalmRuns[i + 1];
        for (uint8_t n = 0; n < kPalmRuns[i] && at < static_cast<std::size_t>(kPalmW) * kPalmH; ++n, ++at) {
            uint8_t* p = &rgba[at * 4u];
            p[0] = kPalmInk[0];
            p[1] = kPalmInk[1];
            p[2] = kPalmInk[2];
            p[3] = static_cast<uint8_t>(std::lround(std::min(level, uint8_t{15}) / 15.0 * kPalmAlpha * 255.0));
        }
    }
    return rgba;
}

// A box going from one colour at its left edge to another at its right:
// VISE's gradient, or else thin strips.
void fade_box(const Painter& paint, const Box& b, Rgba left, Rgba right)
{
    if (b.w <= 0.0 || b.h <= 0.0)
        return;
    if (paint.fade) {
        paint.fade(b, left, right);
        return;
    }
    const int steps = std::clamp(static_cast<int>(b.w / 6.0), 1, 64);
    for (int i = 0; i < steps; ++i) {
        const float t = (i + 0.5f) / steps;
        const Rgba c{left.r + (right.r - left.r) * t, left.g + (right.g - left.g) * t, left.b + (right.b - left.b) * t,
                     left.a + (right.a - left.a) * t};
        const double x0 = b.x + b.w * i / steps, x1 = b.x + b.w * (i + 1) / steps;
        paint.fill({x0, b.y, x1 - x0, b.h}, c, 0.0f);
    }
}

float smooth(float t)
{
    t = std::clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// The start menu's highlight (3.4.0), as Start Menu draws its rows': plum,
// darker at its left, over 0.78 of the row's height (its middle); it fades
// out over its last `tail` (a smoothstep), and a coral glint 2.5 high runs
// along its foot, coming in over `lead` from its left edge and going out
// with the fade. `s`: pixels a 1080p unit; `lead` and `tail` in those units.
void plum_bar(const Painter& paint, const Box& row, double s, float strength, double lead, double tail)
{
    const double h = row.h * 0.78, y = row.y + (row.h - h) / 2.0;
    const double fade = std::min(tail * s, row.w / 2.0);
    const double x1 = row.x + row.w - fade;   // where the fading starts
    const Rgba left = alpha(kPlumLeft, strength), right = alpha(kPlumRight, strength);
    fade_box(paint, {row.x, y, x1 - row.x, h}, left, right);
    const double glint = 2.5 * s, gy = y + h - glint;
    const Rgba coral = alpha(kStartLook.accent, 0.95f * strength);
    const double in = std::min(lead * s, (x1 - row.x) / 2.0);
    fade_box(paint, {row.x, gy, in, glint}, alpha(coral, 0.0f), coral);
    paint.fill({row.x + in, gy, x1 - row.x - in, glint}, coral, 0.0f);
    const int steps = 10;
    for (int i = 0; i < steps; ++i) {
        const float a0 = 1.0f - smooth(static_cast<float>(i) / steps);
        const float a1 = 1.0f - smooth(static_cast<float>(i + 1) / steps);
        const double sx = x1 + fade * i / steps, sw = fade / steps;
        fade_box(paint, {sx, y, sw, h}, alpha(right, a0), alpha(right, a1));
        fade_box(paint, {sx, gy, sw, glint}, alpha(coral, a0), alpha(coral, a1));
    }
}

// A tab shown or a button highlighted: white (the game's look), or plum with
// the coral glint all along its foot (the start menu's: square).
void lit_box(const Painter& paint, const Box& b, double s, float rounding)
{
    if (!paint.start_look) {
        paint.fill(b, kText, rounding);
        return;
    }
    fade_box(paint, b, kPlumLeft, kPlumRight);
    const double glint = 2.5 * s;
    paint.fill({b.x, b.y + b.h - glint, b.w, glint}, alpha(kStartLook.accent, 0.95f), 0.0f);
}

// A dark box of the start menu's look (3.5.0) behind a part of the page:
// its edges on whole pixels (none if it would be `hair` pixels thin or
// less); `s` pixels a page unit; `top_line`: the coral line along its top.
// The box as drawn.
Box dark_box(const Painter& paint, const Box& b, double hair, double s, bool top_line = true)
{
    const double x0 = std::round(b.x), y0 = std::round(b.y);
    const double x1 = std::round(b.x + b.w), y1 = std::round(b.y + b.h);
    if (x1 - x0 <= 2 * hair || y1 - y0 <= 2 * hair)
        return {};
    const Box d{x0, y0, x1 - x0, y1 - y0};
    paint.fill(d, kBoxFill, 0.0f);
    if (top_line)
        paint.fill({x0, y0, d.w, std::max(1.0, std::round(2 * s))}, kBoxTop, 0.0f);
    return d;
}

// The game's highlight on a row (its Settings page and its pause menu, as
// measured on its frames): white to a little past halfway, that edge leaning
// back toward the row's foot, then fading to about a third at the right end.
// `strength`: how much of it (a row highlighted under the settings window:
// a faint one). In the start menu's look its plum bar (`lead`: from the
// row's left edge to its words).
void highlight(const Painter& paint, const Box& bar, float strength, double s = 1.0, double lead = 31.0)
{
    if (paint.start_look) {
        plum_bar(paint, bar, s, strength, lead, 110.0);
        return;
    }
    const int slices = 12;
    for (int i = 0; i < slices; ++i) {
        const double v = (i + 0.5) / slices;
        const double knee = 0.537 - 0.080 * v;   // where the fading starts, of the row's width
        const double end = std::max(0.30, 1.0 - 1.424 * (1.0 - knee));
        const double y0 = bar.y + bar.h * i / slices, y1 = bar.y + bar.h * (i + 1) / slices;
        const double xk = bar.x + bar.w * knee;
        paint.fill({bar.x, y0, xk - bar.x, y1 - y0}, alpha(kText, strength), 0.0f);
        fade_box(paint, {xk, y0, bar.x + bar.w - xk, y1 - y0}, alpha(kText, strength),
                 alpha(kText, strength * static_cast<float>(end)));
    }
}

// Lines of at most `width`, at most `max_lines` of them (the last one cut
// with an ellipsis when the text goes on).
std::vector<std::string> wrap(const Painter& paint, const std::string& text, float size, int32_t weight, double width,
                              int max_lines)
{
    const auto fits = [&](const std::string& s) {
        float w = 0.0f, h = 0.0f;
        paint.measure(s, size, weight, w, h);
        return w <= width;
    };
    // The words (a word wider than a line in pieces that fit, the pieces
    // after the first with no space before them).
    std::vector<std::pair<std::string, bool>> words;   // a word, and a space before it
    std::size_t start = 0;
    while (start < text.size()) {
        auto end = text.find(' ', start);
        if (end == std::string::npos)
            end = text.size();
        const std::string word = text.substr(start, end - start);
        start = end + 1;
        if (word.empty())
            continue;
        if (fits(word)) {
            words.emplace_back(word, true);
            continue;
        }
        std::string piece;
        bool first = true;
        for (std::size_t i = 0; i < word.size();) {
            const unsigned char c = static_cast<unsigned char>(word[i]);
            const std::size_t n = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;   // a UTF-8 character
            const std::string ch = word.substr(i, n);
            i += n;
            if (!piece.empty() && !fits(piece + ch)) {
                words.emplace_back(piece, first);
                first = false;
                piece.clear();
            }
            piece += ch;
        }
        if (!piece.empty())
            words.emplace_back(piece, first);
    }
    std::vector<std::string> lines;
    std::string line;
    std::size_t i = 0;
    for (; i < words.size(); ++i) {
        const std::string longer = line.empty() ? words[i].first : line + (words[i].second ? " " : "") + words[i].first;
        if (line.empty() || fits(longer)) {
            line = longer;
            continue;
        }
        lines.push_back(line);
        line = words[i].first;
        if (static_cast<int>(lines.size()) == max_lines)
            break;
    }
    if (!line.empty() && static_cast<int>(lines.size()) < max_lines)
        lines.push_back(line);
    if (i < words.size() && !lines.empty()) {
        // More than fits: the last line ends in an ellipsis.
        std::string& last = lines.back();
        while (!last.empty() && !fits(last + "\xE2\x80\xA6")) {
            const auto space = last.find_last_of(' ');
            last = space == std::string::npos ? std::string{} : last.substr(0, space);
        }
        last += "\xE2\x80\xA6";
    }
    return lines;
}

// A list's scrollbar, drawn when the list doesn't all fit (track w 0: none).
struct ScrollBar {
    Box track;                       // the thin rail beside the list
    Box thumb;                       // the part of it that stands for the rows shown
    Box grab;                        // where the mouse takes it: the rail, wider
    int first = 0;                   // the rows shown: `room` of them from `first`, of `count`
    int room = 0;
    int count = 0;
};

// The info panel's tabs under a mod's name: its info, its settings.
constexpr char kInfoTab[] = "INFO";
constexpr char kSettingsTab[] = "SETTINGS";

// Where the page's parts went: the mouse finds what it points at by them
// (the tests too).
struct PageLayout {
    double scale = 1.0;
    Box frame;                       // the 16:9 frame the page is laid out in
    Box list;                        // the mod list's rows
    Box panel;                       // the right-hand panel
    std::vector<Box> mod_rows;       // the list's rows shown: mods from mod_first on
    int mod_first = 0;
    std::vector<Box> switches;       // their switches
    Box link;                        // the highlighted mod's GitHub page (w 0: none)
    Box info_tab;                    // the highlighted mod's Info tab, under its name (w 0: none)
    Box settings_tab;                // its Settings tab, right of it (w 0: none)
    Box notice;                      // that a restart is needed
    Box window;                      // a mod's settings in the panel (their rows, scrollbar and buttons), or the
                                     // question on the way out (w 0: none)
    std::vector<Box> rows;           // the settings' rows shown: rows from row_first on
    int row_first = 0;
    std::vector<Box> buttons;        // the settings' Ok and Cancel, or the question's three
    Box hints;                       // the button hints, all of them
    std::vector<std::pair<Box, int>> hint_boxes;   // each hint, and the Act it stands for (-1: none)
    Box info;                        // the status / description lines
    ScrollBar mod_bar;               // the mod list's scrollbar, right of it
    ScrollBar row_bar;               // the settings', right of them
};

// The mods folder as the page names it: %LOCALAPPDATA%\... when it is there
// (shorter, and no user name on the screen).
std::string folder_words(const std::wstring& folder)
{
    std::wstring where = folder.empty() ? std::wstring(L"the mods folder") : folder;
    const std::wstring local = env_var(L"LOCALAPPDATA");
    if (!local.empty() && where.size() > local.size() && lower(where.substr(0, local.size())) == lower(local))
        where = L"%LOCALAPPDATA%" + where.substr(local.size());
    return utf8(where);
}

const char* kind_words(int kind)
{
    switch (kind) {
    case kVisePlugin: return "VISE plugin";
    case kViseScript: return "VISE script";
    default: return "VODKA mod";
    }
}

// "v1.5.2" (a version that starts with a letter as it is).
std::string version_words(const std::string& version)
{
    if (version.empty())
        return {};
    return digit(version[0]) ? "v" + version : version;
}

// Whether it runs, as the info panel says it.
std::string status_words(const ModRow& m)
{
    if (m.files.empty())
        return m.state;
    if (m.want_on != m.on) {
        if (m.kind == kViseScript)
            return m.want_on ? "On once saved: it starts when you're back in the game"
                             : "Off once saved: it stops when you're back in the game";
        return m.want_on ? "On once saved: it starts when the game restarts"
                         : "Off once saved: it stops when the game restarts";
    }
    return m.state;
}

// The short word at the right of a mod's row, by its switch: it is on and
// doesn't run, or it is off and still runs. Empty: none.
std::string tag_of(const ModRow& m)
{
    if (m.files.empty())
        return "Not found";
    if (m.on && m.want_on && !m.running)
        return m.turned ? "After restart" : "Not running";
    if (!m.on && !m.want_on && m.running)
        return "Until restart";
    return {};
}

// What the info lines say of the highlighted mod in the list (`pad`: the
// pad's buttons named, else the keyboard's and the mouse's).
std::string mod_words(const ModRow& m, bool pad)
{
    std::string text = has_rows(m) ? std::string(pad ? "A opens its settings." : "Enter or a click opens its settings.")
                                   : m.problem;
    if (has_rows(m) && !m.note.empty())
        text += " " + m.note;
    if (!m.why.empty())
        text += " VISE's log: " + m.why + ".";
    return text;
}

// What the info lines say of a row of the settings window.
std::string row_words(const ModRow& m, const Row& r)
{
    switch (r.kind) {
    case Row::kKey: {
        std::string text = r.about.empty() ? r.label + "." : sentence(r.about);
        if (r.declared && r.default_vk)
            text += " Default: " + key_name(r.default_text, r.default_vk) + ".";
        return text;
    }
    case Row::kChoice:
        if (!r.about.empty())
            return r.about;
        if (is_toggle(r))
            return r.label + ": on or off.";
        {
            std::string list;
            for (std::size_t i = 0; i < r.choices.size(); ++i)
                list += (i ? ", " : "") + utf8(r.choices[i]);
            return r.label + ": " + list + ".";
        }
    case Row::kNumber: return r.about.empty() ? r.label + "." : r.about;
    case Row::kText:
        return (r.about.empty() ? std::string() : sentence(r.about) + " ") + "The page can't type text: change it in " +
               utf8(leaf(m.file)) + ".";
    case Row::kDefaults: return "Gives every key of " + m.name + " its default.";
    case Row::kUndo:
        return "Puts " + utf8(leaf(m.file)) + " back as it was before Manage Mods first changed it, this time the game "
               "runs.";
    case Row::kInfo:
    case Row::kAction: return r.about.empty() ? r.label + "." : r.about;
    default: return {};
    }
}

// What the buttons of the question on the way out do.
const char* leave_words(int button, bool start)
{
    if (start) {
        // From the start menu (3.4.0): the game hasn't loaded yet.
        switch (button) {
        case kLeaveOk: return "Saves the changes and goes back to the start menu. They take effect the next time the game "
                              "starts.";
        case kLeaveRestart: return "Saves the changes and starts the game again now, so they take effect.";
        default: return "Drops all the changes and goes back to the start menu.";
        }
    }
    switch (button) {
    case kLeaveOk: return "Saves the changes and goes back to the pause menu. They take effect the next time the game starts.";
    case kLeaveRestart: return "Saves the changes and restarts the game now. Anything the game hasn't saved is lost.";
    default: return "Drops all the changes and goes back to the pause menu.";
    }
}

constexpr char kNotice[] = "A game restart is required for enabled, disabled or edited mods to take effect.";

PageLayout draw_page(const Painter& paint, float W, float H, Page& page, double now)
{
    (void)now;
    PageLayout L;
    const Look& lk = look_of(paint);
    const double s = std::min(W / 1920.0, H / 1080.0);
    const double ox = (W - 1920.0 * s) / 2.0, oy = (H - 1080.0 * s) / 2.0;
    L.scale = s;
    L.frame = {ox, oy, 1920.0 * s, 1080.0 * s};
    const auto X = [&](double v) { return ox + v * s; };
    const auto Y = [&](double v) { return oy + v * s; };
    const auto px = [&](double v) { return static_cast<float>(v * s); };
    const auto box = [&](double x, double y, double w, double h) { return Box{X(x), Y(y), w * s, h * s}; };
    const double hair = std::max(1.0, std::round(s));   // a line one pixel thick at 1080p
    const auto width_of = [&](const std::string& t, double size, int32_t weight) {
        float w = 0.0f, h = 0.0f;
        paint.measure(t, px(size), weight, w, h);
        return static_cast<double>(w) / s;   // in page units
    };
    // Text placed by the top of its capitals (Segoe UI: they are 0.526 of
    // the size, their top 0.285 of it below the text's top); x in page units.
    const auto words = [&](double x, double cap_top, const std::string& t, double size, int32_t weight, Rgba c) {
        paint.text(X(x), Y(cap_top - 0.285 * size), t, px(size), weight, c);
    };
    // One line of at most `width` page units (cut with an ellipsis).
    const auto one_line = [&](const std::string& t, double size, int32_t weight, double width) {
        const auto lines = wrap(paint, t, px(size), weight, std::max(1.0, width) * s, 1);
        return lines.empty() ? std::string() : lines[0];
    };
    // Lines of at most `width` page units, `pitch` apart: where the next
    // would go.
    const auto lines_of = [&](double x, double cap_top, const std::string& t, double size, int32_t weight,
                              double width, int max_lines, double pitch, Rgba c) {
        const auto lines = wrap(paint, t, px(size), weight, width * s, max_lines);
        for (std::size_t i = 0; i < lines.size(); ++i)
            words(x, cap_top + pitch * static_cast<double>(i), lines[i], size, weight, c);
        return cap_top + pitch * static_cast<double>(lines.size());
    };
    const auto caps_of = [](const std::string& t) { return utf8(upper(from_utf8(t))); };
    // The pink rule under a title: solid, then fading out.
    const auto rule = [&](double x, double y, double solid, double fade) {
        paint.fill(box(x, y, solid, 2), lk.accent, 0.0f);
        const int steps = 32;
        for (int i = 0; i < steps; ++i) {
            const double a = 1.0 - (i + 0.5) / steps;
            paint.fill({X(x + solid + fade * i / steps), Y(y), fade / steps * s + 0.5, 2 * s},
                       alpha(lk.accent, static_cast<float>(a)), 0.0f);
        }
    };
    // A button: white with ink words while it has the highlight, outlined
    // otherwise.
    const auto button = [&](double x, double y, double w, double h, const std::string& label, bool lit) {
        const Box b = box(x, y, w, h);
        const float round = lk.start ? 0.0f : static_cast<float>(6 * s);   // the start menu's: square
        if (lit)
            lit_box(paint, b, s, round);
        else
            paint.outline(b, alpha(lk.text, 0.7f), round, static_cast<float>(std::max(1.0, 1.5 * s)));
        const double lw = width_of(label, 30, VISE_TEXT_WEIGHT_SEMIBOLD);
        words(x + (w - lw) / 2, y + (h - 0.526 * 30) / 2, label, 30, VISE_TEXT_WEIGHT_SEMIBOLD, lit ? lk.lit : lk.text);
        return b;
    };
    // A list's scrollbar, when the list doesn't all fit: a thin rounded rail
    // centered on `cx`, from `top`, `h` high, its thumb as long as the part
    // shown. Under the mouse it widens and lights up; held, it turns pink.
    // `front`: the list in front (the mouse can have it).
    const auto scrollbar = [&](int which, bool front, double cx, double top, double h, int first, int room,
                               int count) {
        ScrollBar b;
        b.first = first;
        b.room = room;
        b.count = count;
        if (room <= 0 || count <= room)
            return b;
        const bool held = front && page.drag == which, hot = held || (front && page.bar_hover == which);
        const double w = hot ? 10 : 6;
        const double th = std::min(h, std::max(56.0, h * room / count));
        const double ty = top + (h - th) * std::clamp(first, 0, count - room) / (count - room);
        b.track = box(cx - w / 2, top, w, h);
        b.thumb = box(cx - w / 2, ty, w, th);
        b.grab = box(cx - 18, top, 36, h);
        paint.fill(b.track, alpha(lk.text, hot ? 0.16f : 0.1f), static_cast<float>(w / 2 * s));
        paint.fill(b.thumb, held ? lk.accent : alpha(lk.text, hot ? 0.85f : 0.5f), static_cast<float>(w / 2 * s));
        return b;
    };

    // The backdrop, over the whole screen: the pause menu is not seen. The
    // game's palms at its foot, from the right edge (where the game has them
    // on a wider screen too).
    const Box screen{0.0, 0.0, W, H};
    // (The start menu's look: its picture shows through.)
    if ((!paint.backdrop || !paint.backdrop(screen)) && !lk.start)
        paint.fill(screen, {88 / 255.0f, 56 / 255.0f, 97 / 255.0f, 1.0f}, 0.0f);
    if (paint.palms && kPalmW > 0)
        paint.palms({W - (1920.0 - kPalmX) * s, oy + kPalmY * s, kPalmScale * kPalmW * s, kPalmScale * kPalmH * s});

    // The game's Settings page (VISE's ui_kit_look.luau, in 1080-high units):
    // the title; the list from 143 to 830, its heading in a block 94 high,
    // rows 68.5 apart with a line under each, "2 / 9" under it when it
    // scrolls; the highlighted mod's details from 1158, its title level with
    // the heading, a pink rule under it; the button hints at the foot.
    // (3.5.0, the start menu's look: the title on the picture; the list and
    // the details each in a dark box from 158 to 812, 17 in from the page's
    // sides; under them boxes 62 high, 16 apart, as wide as the boxes above;
    // the words 34 in from a box's left edge.)
    const double foot_top = 828;   // the notice's and the info's place (the start menu's look)
    if (lk.start) {
        dark_box(paint, box(17, 158, 1042 - 17, 812 - 158), hair, s);
        dark_box(paint, box(1124, 158, 1904 - 1124, 812 - 158), hair, s);
    }
    words(lk.start ? 51 : 34, lk.start ? 35 : 33, kTitle, 49, VISE_TEXT_WEIGHT_BOLD, lk.text);

    const double list_x0 = 33, list_x1 = 996, text_x = 64;
    const double head_top = 143, rows_top = head_top + 94.4, pitch = 68.5, bar_h = 67.4, rows_bottom = 830;
    words(51, 194, "INSTALLED MODS", 47, VISE_TEXT_WEIGHT_BOLD, lk.text);
    const int mod_count = static_cast<int>(page.mods.size());
    if (mod_count > 0) {
        // How many are on and off, and how many changed, at the heading's right.
        int on = 0, edited = 0;
        for (const ModRow& m : page.mods) {
            on += m.want_on ? 1 : 0;
            edited += changed(m) ? 1 : 0;
        }
        const std::string counts = std::to_string(on) + " on  \xC2\xB7  " + std::to_string(mod_count - on) + " off";
        const std::string more = edited ? "  \xC2\xB7  " + std::to_string(edited) + " changed" : std::string();
        const double cw = width_of(counts, 28, VISE_TEXT_WEIGHT_REGULAR);
        const double mw = more.empty() ? 0.0 : width_of(more, 28, VISE_TEXT_WEIGHT_REGULAR);
        const double cap = 194 + 0.526 * (47 - 28);   // on the heading's baseline
        words(list_x1 - 24 - mw - cw, cap, counts, 28, VISE_TEXT_WEIGHT_REGULAR, alpha(lk.text, 0.7f));
        if (!more.empty())
            words(list_x1 - 24 - mw, cap, more, 28, VISE_TEXT_WEIGHT_REGULAR, lk.accent);
    }
    const int mod_room = std::max(1, static_cast<int>((rows_bottom - rows_top) / pitch));
    page.mod = wrap_index(page.mod, std::max(mod_count, 1));
    if (page.mod < page.mod_top)
        page.mod_top = page.mod;
    if (page.mod >= page.mod_top + mod_room)
        page.mod_top = page.mod - mod_room + 1;
    page.mod_top = std::clamp(page.mod_top, 0, std::max(0, mod_count - mod_room));
    L.list = box(list_x0, rows_top, list_x1 - list_x0, mod_room * pitch);
    L.mod_first = page.mod_top;
    if (mod_count == 0)
        words(text_x, rows_top + (pitch - 17.6) / 2, "No mods were found.", 33.5, VISE_TEXT_WEIGHT_REGULAR,
              alpha(lk.text, 0.6f));
    for (int i = page.mod_top; i < std::min(mod_count, page.mod_top + mod_room); ++i) {
        const ModRow& m = page.mods[static_cast<std::size_t>(i)];
        const double top = rows_top + (i - page.mod_top) * pitch;
        const bool here = i == page.mod;
        const bool lit = here && page.mode == kList;   // white while the list has the highlight
        const Box row = box(list_x0, top, list_x1 - list_x0, bar_h);
        L.mod_rows.push_back(row);
        if (here)
            highlight(paint, row, lit ? 1.0f : lk.start ? 0.45f : 0.16f, s);
        // The line under it; pink between the groups (on, then off), as they
        // were when the page opened.
        const bool split = i + 1 < mod_count && page.mods[static_cast<std::size_t>(i + 1)].group != m.group;
        const double line = split ? 2 * hair : hair;
        paint.fill({X(list_x0), Y(top + pitch) - line, (list_x1 - list_x0) * s, line},
                   split ? lk.accent : alpha(lk.text, lk.start ? 0.12f : 0.2f), 0.0f);
        // Its words: dark on the game's white highlight, white on the start
        // menu's plum (its other rows dim).
        const Rgba c = lit ? lk.lit : here ? lk.text : lk.dim;
        // Its switch, at the right end.
        const double sw = 72, sh = 36, sx = list_x1 - 24 - sw, sy = top + (bar_h - sh) / 2;
        const Box track = box(sx, sy, sw, sh);
        L.switches.push_back(track);
        const double knob = 28, inset = (sh - knob) / 2;
        if (m.want_on) {
            paint.fill(track, lk.accent, static_cast<float>(sh / 2 * s));
            paint.fill(box(sx + sw - inset - knob, sy + inset, knob, knob), lk.text,
                       static_cast<float>(knob / 2 * s));
            if (lit)
                paint.outline(track, alpha(lk.lit, 0.35f), static_cast<float>(sh / 2 * s), static_cast<float>(hair));
        } else {
            paint.fill(track, alpha(c, 0.22f), static_cast<float>(sh / 2 * s));
            paint.fill(box(sx + inset, sy + inset, knob, knob), alpha(c, 0.85f), static_cast<float>(knob / 2 * s));
        }
        // Left of it: that it doesn't run, or still runs.
        double tag_w = 0.0;
        if (const std::string tag = tag_of(m); !tag.empty()) {
            tag_w = width_of(tag, 26, VISE_TEXT_WEIGHT_SEMIBOLD);
            words(sx - 20 - tag_w, top + (bar_h - 13.7) / 2, tag, 26, VISE_TEXT_WEIGHT_SEMIBOLD,
                  lit && !lk.start ? alpha(kInk, 0.8f) : lk.accent);
            tag_w += 20;
        }
        // A dot: changed, not saved yet.
        if (changed(m))
            paint.fill(box(41, top + bar_h / 2 - 6, 12, 12), lit && !lk.start ? kInk : lk.accent, static_cast<float>(6 * s));
        // Its name, then its version.
        const std::string version = version_words(m.version);
        const double version_w = version.empty() ? 0.0 : width_of(version, 26, VISE_TEXT_WEIGHT_REGULAR) + 14;
        const double room = sx - 24 - tag_w - text_x;
        const std::string name = one_line(m.name, 33.5, VISE_TEXT_WEIGHT_REGULAR, std::max(80.0, room - version_w));
        const double name_w = width_of(name, 33.5, VISE_TEXT_WEIGHT_REGULAR);
        const double name_cap = top + (pitch - 17.6) / 2;
        words(text_x, name_cap, name, 33.5, VISE_TEXT_WEIGHT_REGULAR, m.want_on ? c : alpha(c, 0.6f));
        if (!version.empty() && text_x + name_w + version_w <= sx - 24 - tag_w + 1)
            words(text_x + name_w + 14, name_cap + 17.6 - 13.7, version, 26, VISE_TEXT_WEIGHT_REGULAR,
                  alpha(c, m.want_on ? 0.62f : 0.45f));
    }
    // Its scrollbar, right of it, when it doesn't all fit.
    L.mod_bar = scrollbar(kModBar, page.mode == kList, list_x1 + 24, rows_top, mod_room * pitch - (pitch - bar_h),
                          page.mod_top, mod_room, mod_count);
    // (No "which of how many" under the list since 3.5.0: the user, of the
    // start menu's look, "Remove that number", then "Remove the mod count from
    // the in-game Manage Mods as well". The scrollbar shows it.)
    // That a restart is needed, under the list. (The start menu's look: in a
    // box with a coral left edge as wide as the list's.)
    {
        const double pitch_n = 34;
        const auto lines = wrap(paint, kNotice, px(26), VISE_TEXT_WEIGHT_REGULAR, (list_x1 - 51) * s, 2);
        const double top = lk.start ? foot_top + (62 - 0.526 * 26) / 2 : 926;
        if (lk.start) {
            const double tall = 62 + pitch_n * static_cast<double>(lines.empty() ? 0 : lines.size() - 1);
            const Box d = dark_box(paint, box(17, foot_top, 1042 - 17, tall), hair, s, false);
            paint.fill({d.x, d.y, std::max(1.0, std::round(4 * s)), d.h}, lk.accent, 0.0f);
            L.notice = d;
        } else {
            paint.fill(box(36, top - 6, 4, pitch_n * static_cast<double>(lines.size()) - 4), lk.accent, 0.0f);
            L.notice = box(36, top - 6, list_x1 - 36, pitch_n * static_cast<double>(lines.size()));
        }
        for (std::size_t i = 0; i < lines.size(); ++i)
            words(51, top + pitch_n * static_cast<double>(i), lines[i], 26, VISE_TEXT_WEIGHT_REGULAR,
                  alpha(lk.text, 0.8f));
    }

    // The highlighted mod: its name and a pink rule, its tabs (Info and
    // Settings), under them its info (what it is, the facts, its GitHub page
    // last) or its settings; then what A does or what was just done.
    const double p0 = 1158, pw = 716, p1 = p0 + pw;
    // The status lines' capitals. (The start menu's look: in a box under the
    // details, at most 3 lines, clear of the hints.)
    const double info_top = lk.start ? foot_top + (62 - 0.526 * 28) / 2 : 852, info_pitch = 37;
    const int info_lines = !lk.start ? 4 : 3;
    L.panel = box(p0, 160, pw, info_top + info_lines * info_pitch - 160);
    std::string info_text;
    Tone info_tone = kPlain;
    if (mod_count == 0) {
        words(p0, 194, kTitle, 47, VISE_TEXT_WEIGHT_BOLD, lk.text);
        rule(p0, 236.6, 235.5, 501);
        lines_of(p0, 271.8, "Mods are looked for in " + folder_words(page.root) +
                                ", in the mods folder beside vodka.exe, and in VISE's plugins and scripts folders.",
                 33.5, VISE_TEXT_WEIGHT_REGULAR, pw - 40, 6, 38.4, alpha(lk.text, 0.9f));
        info_text = page.status;
        info_tone = page.tone;
    } else {
        const ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
        words(p0, 194, one_line(caps_of(m.name), 47, VISE_TEXT_WEIGHT_BOLD, pw), 47, VISE_TEXT_WEIGHT_BOLD, lk.text);
        rule(p0, 236.6, 235.5, 501);
        // Its tabs under its name, as the game's Settings tabs look: the one
        // shown white with dark words, the other outlined (brighter under the
        // mouse: a click shows it). Settings is greyed out for a mod without
        // settings.
        const bool settings = page.mode == kWindow;
        {
            const double tab_y = 258, tab_h = 40, tab_size = 24, tab_gap = 8;
            const auto tab = [&](double x, const char* label, bool shown, bool open, bool hover) {
                const double lw = width_of(label, tab_size, VISE_TEXT_WEIGHT_BOLD);
                const double w = std::max(130.0, lw + 44);
                const Box b = box(x, tab_y, w, tab_h);
                if (shown) {
                    lit_box(paint, b, s, 0.0f);
                } else {
                    const bool lit = open && hover;
                    paint.fill(b, alpha(lk.text, !open ? 0.05f : lit ? 0.26f : 0.12f), 0.0f);
                    paint.outline(b, alpha(lk.text, !open ? 0.15f : lit ? 0.8f : 0.4f), 0.0f, static_cast<float>(hair));
                }
                words(x + (w - lw) / 2, tab_y + (tab_h - 0.526 * tab_size) / 2, label, tab_size, VISE_TEXT_WEIGHT_BOLD,
                      shown ? lk.lit : open ? lk.text : alpha(lk.text, 0.35f));
                return b;
            };
            L.info_tab = tab(p0, kInfoTab, !settings, true, page.tab_hover == kTabInfo);
            L.settings_tab = tab(p0 + L.info_tab.w / s + tab_gap, kSettingsTab, settings, has_rows(m),
                                 page.tab_hover == kTabSettings);
        }
        if (!settings) {
            double y = 271.8 + 60;
            if (!m.about.empty())
                y = lines_of(p0, y, m.about, 33.5, VISE_TEXT_WEIGHT_REGULAR, pw - 40, 3, 38.4, alpha(lk.text, 0.9f));
            y += 22;
            const double value_x = p0 + 190, fact_pitch = 46;
            const auto fact = [&](const char* label, const std::string& value, Rgba c) {
                words(p0, y + 0.526 * (28 - 23), label, 23, VISE_TEXT_WEIGHT_BOLD, alpha(lk.text, 0.55f));
                const std::string v = one_line(value, 28, VISE_TEXT_WEIGHT_REGULAR, p1 - value_x);
                words(value_x, y, v, 28, VISE_TEXT_WEIGHT_REGULAR, c);
                const double top = y;
                y += fact_pitch;
                return std::make_pair(top, width_of(v, 28, VISE_TEXT_WEIGHT_REGULAR));
            };
            const Rgba plain = alpha(lk.text, 0.92f), faint = alpha(lk.text, 0.5f);
            fact("VERSION", m.version.empty() ? "Unknown" : m.version, m.version.empty() ? faint : plain);
            const std::string maker = maker_of(m.link);
            fact("MADE BY", maker.empty() ? "Unknown" : maker, maker.empty() ? faint : plain);
            fact("TYPE", kind_words(m.kind), plain);
            const bool trouble = (m.want_on && m.on && !m.running) || m.files.empty();
            fact("STATUS", status_words(m), trouble ? lk.accent : plain);
            fact("SETTINGS FILE", m.file.empty() ? std::string("None") : utf8(leaf(m.file)), m.file.empty() ? faint : plain);
            if (!m.needs.empty()) {
                const ModRow* need = mod_named(page, m.needs);
                const bool missing = m.want_on && (!need || !need->want_on);
                fact("NEEDS", m.needs + (!need ? " (not installed)" : !need->want_on ? " (off)" : ""),
                     missing ? lk.accent : plain);
            }
            if (m.link.empty()) {
                fact("GITHUB", "Unknown", faint);
            } else {
                const auto [top, w] = fact("GITHUB", m.link, lk.accent);
                paint.fill(box(value_x, top + 14.7 + 5, w, 2), alpha(lk.accent, 0.9f), 0.0f);
                L.link = box(value_x - 6, top - 12, w + 12, 14.7 + 26);
            }
            if (page.mode == kList && !page.status.empty()) {
                info_text = page.status;
                info_tone = page.tone;
            } else {
                info_text = mod_words(m, page.pad);
            }
        } else {
            // Its settings: the one highlighted white with its value at the
            // right, a scrollbar right of them when they don't all fit, Ok and
            // Cancel under them. The status lines say what the highlight does,
            // or what was just done.
            const double ix0 = p0, ix1 = p1, iw = pw;
            const double kp = 50, kbar = 48, rows_y = 318, rows_end = 718;
            const int rows = static_cast<int>(m.rows.size());
            const int room = std::max(1, static_cast<int>((rows_end - rows_y) / kp));
            if (rows > 0) {
                page.row = std::clamp(page.row, 0, rows - 1);
                const bool moved = page.row != page.row_fit;   // by the keys: the mouse picks rows in sight
                if (page.row < page.row_top)
                    page.row_top = page.row;
                if (page.row >= page.row_top + room)
                    page.row_top = page.row - room + 1;
                // A heading right above the highlight shows with it.
                if (moved && page.row_top == page.row && page.row > 0 &&
                    m.rows[static_cast<std::size_t>(page.row - 1)].kind == Row::kHeading)
                    page.row_top = page.row - 1;
                page.row_fit = page.row;
            }
            page.row_top = std::clamp(page.row_top, 0, std::max(0, rows - room));
            L.row_first = page.row_top;
            for (int r = page.row_top; r < std::min(rows, page.row_top + room); ++r) {
                const Row& row = m.rows[static_cast<std::size_t>(r)];
                const double top = rows_y + (r - page.row_top) * kp;
                const Box rb = box(ix0, top, iw, kbar);
                L.rows.push_back(rb);
                const double cap_top = top + (kbar - 15.8) / 2;
                if (row.kind == Row::kHeading) {
                    words(ix0 + 2, top + kbar - 13.2 - 8, one_line(caps_of(row.label), 25, VISE_TEXT_WEIGHT_BOLD, iw - 4),
                          25, VISE_TEXT_WEIGHT_BOLD, lk.accent);
                    paint.fill({X(ix0), Y(top + kp) - hair, iw * s, hair}, alpha(lk.accent, 0.35f), 0.0f);
                    continue;
                }
                const bool lit = !page.on_buttons && r == page.row;
                if (lit)
                    highlight(paint, rb, 1.0f, s, 16.0);
                paint.fill({X(ix0), Y(top + kp) - hair, iw * s, hair}, alpha(lk.text, lk.start ? 0.1f : 0.14f), 0.0f);
                const Rgba c = lit ? lk.lit : lk.dim;
                // The value at the right: a key in a cap (pink while the page
                // waits for a new one), a choice or a number between arrows
                // while highlighted, text dimmed.
                double value_w = 0.0;
                if (row.kind == Row::kKey) {
                    const bool waiting = lit && page.capture;
                    const std::string label =
                        waiting ? std::string("Press a key")
                                : one_line(shown(row, page.layouts), 25, VISE_TEXT_WEIGHT_SEMIBOLD, 240);
                    const double lw = width_of(label, 25, VISE_TEXT_WEIGHT_SEMIBOLD);
                    const double cw = std::max(40.0, lw + 26), ch = 36;
                    const Box cap = box(ix1 - 10 - cw, top + (kbar - ch) / 2, cw, ch);
                    // (The start menu's look: a light cap on its plum too.)
                    const Rgba fill = waiting              ? lk.accent
                                      : lit && !lk.start   ? kInk
                                                           : alpha(lk.text, row.vk ? 0.92f : 0.35f);
                    const Rgba ink = waiting || lk.start ? lk.ink : lit ? lk.text : kInk;
                    paint.fill(cap, fill, static_cast<float>(5 * s));
                    words(ix1 - 10 - cw + (cw - lw) / 2, top + (kbar - 13.2) / 2, label, 25, VISE_TEXT_WEIGHT_SEMIBOLD, ink);
                    value_w = cw + 10;
                } else if (row.kind == Row::kChoice || row.kind == Row::kNumber || row.kind == Row::kText ||
                           (row.kind == Row::kInfo && !trim(row.text).empty())) {
                    // A numbered choice with what its number means ("1 · clothes").
                    std::string full = shown(row, page.layouts);
                    if (row.kind == Row::kChoice && !is_toggle(row) && is_number(trim(row.text))) {
                        if (const std::wstring meaning = meaning_of(row.notes, row.text); !meaning.empty())
                            full += "  \xC2\xB7  " + utf8(meaning);
                    }
                    const std::string v = one_line(full, 28, VISE_TEXT_WEIGHT_REGULAR, 300);
                    const bool arrows = lit && (row.kind == Row::kChoice || row.kind == Row::kNumber);
                    const std::string t = arrows ? "\xE2\x80\xB9   " + v + "   \xE2\x80\xBA" : v;
                    const double tw = width_of(t, 28, VISE_TEXT_WEIGHT_REGULAR);
                    const Rgba vc = row.kind == Row::kText   ? alpha(c, 0.5f)
                                    : row.kind == Row::kInfo ? alpha(c, 0.75f)
                                    : lit                    ? lk.lit
                                                             : alpha(lk.dim, 0.85f);
                    words(ix1 - 14 - tw, top + (kbar - 14.7) / 2, t, 28, VISE_TEXT_WEIGHT_REGULAR, vc);
                    value_w = tw + 14;
                }
                words(ix0 + 16, cap_top, one_line(row.label, 30, VISE_TEXT_WEIGHT_REGULAR, iw - 16 - value_w - 24), 30,
                      VISE_TEXT_WEIGHT_REGULAR, c);
            }
            // (The start menu's look: a little nearer, inside the details' box.)
            L.row_bar = scrollbar(kRowBar, true, ix1 + (lk.start ? 12 : 22), rows_y, room * kp - (kp - kbar), page.row_top,
                                  room, rows);
            const double bw = 180, bh = 52, by = rows_y + room * kp + 24;
            // (No "which of how many" left of Ok since 3.5.0, in either look:
            // the user, "the settings panel count can go as well, and if it's
            // in the startup manage mods settings page also, remove it". The
            // scrollbar shows it.)
            L.buttons.push_back(button(ix1 - 2 * bw - 20, by, bw, bh, "Ok", page.on_buttons && page.button == 0));
            L.buttons.push_back(button(ix1 - bw, by, bw, bh, "Cancel", page.on_buttons && page.button == 1));
            L.window = box(ix0, rows_y, ix1 + (lk.start ? 30 : 42) - ix0, by + bh - rows_y);
            if (!page.status.empty()) {
                info_text = page.status;
                info_tone = page.tone;
            } else if (page.on_buttons) {
                info_text = page.button == 0 ? "Ok keeps the changes. They're saved when you leave Manage Mods."
                                             : "Cancel drops the changes made since these settings opened.";
            } else if (page.row >= 0 && page.row < rows) {
                info_text = row_words(m, m.rows[static_cast<std::size_t>(page.row)]);
            }
        }
    }
    if (!info_text.empty()) {
        const Rgba c = info_tone == kWarn ? lk.accent : info_tone == kGood ? lk.text : alpha(lk.text, 0.75f);
        // (The start menu's look: lines as wide as the box's right edge,
        // 17 in from the page's, allows.)
        const double info_w = lk.start ? 1904 - 34 - p0 : pw;
        const auto lines = wrap(paint, info_text, px(28), VISE_TEXT_WEIGHT_SEMIBOLD, info_w * s, info_lines);
        if (lk.start && !lines.empty()) {
            const Box area = box(1124, foot_top, 1904 - 1124, 62 + info_pitch * static_cast<double>(lines.size() - 1));
            L.info = dark_box(paint, area, hair, s);
        } else {
            L.info = box(p0, info_top - 8, pw, static_cast<double>(lines.size()) * info_pitch + 4);
        }
        for (std::size_t i = 0; i < lines.size(); ++i)
            words(p0, info_top + info_pitch * static_cast<double>(i), lines[i], 28, VISE_TEXT_WEIGHT_SEMIBOLD, c);
    }

    // The question on the way out: what changed, Ok, Save & Restart, Cancel.
    if (page.mode == kLeave) {
        paint.fill(screen, {0.0f, 0.0f, 0.0f, 0.55f}, 0.0f);
        const double qx0 = 510, qx1 = 1410, qy0 = 270, qy1 = 810;
        L.window = box(qx0, qy0, qx1 - qx0, qy1 - qy0);
        const float round = lk.start ? 0.0f : static_cast<float>(10 * s);
        paint.fill(L.window, lk.sheet, round);
        paint.outline(L.window, alpha(lk.accent, lk.start ? 0.6f : 0.5f), round,
                      static_cast<float>(std::max(1.0, (lk.start ? 1.5 : 2.0) * s)));
        const double ix0 = 550, iw = qx1 - 40 - ix0;
        words(ix0, 318, "LEAVE MANAGE MODS?", 40, VISE_TEXT_WEIGHT_BOLD, lk.text);
        rule(ix0, 354, 235.5, 400);
        double y = lines_of(ix0, 392, changes_words(page), 28, VISE_TEXT_WEIGHT_REGULAR, iw, 4, 38, lk.text);
        lines_of(ix0, y + 6,
                 change_count(page) == 1 ? "A game restart is required for the change to take effect."
                                         : "A game restart is required for the changes to take effect.",
                 28, VISE_TEXT_WEIGHT_REGULAR, iw, 2, 38, alpha(lk.text, 0.7f));
        const double bw = 250, bh = 58, gap = 25, by = 628;
        const char* labels[] = {"Ok", "Save & Restart", "Cancel"};
        for (int j = 0; j < 3; ++j)
            L.buttons.push_back(button(ix0 + 10 + j * (bw + gap), by, bw, bh, labels[j], page.button == j));
        if (!page.status.empty() && page.tone == kWarn)
            lines_of(ix0, 724, page.status, 26, VISE_TEXT_WEIGHT_SEMIBOLD, iw, 2, 34, lk.accent);
        else
            lines_of(ix0, 724, leave_words(page.button, page.start), 26, VISE_TEXT_WEIGHT_REGULAR, iw, 2, 34, alpha(lk.text, 0.75f));
    }

    // The button hints, bottom right: the buttons in an outlined cap, then
    // what they do.
    struct Hint {
        std::string keys, what;
        int act;
    };
    std::vector<Hint> hints;
    // The buttons of what is used now: the pad's, or the keyboard's.
    const std::string accept = page.pad ? "A" : "Enter";
    const std::string back = page.pad ? std::string("B") : page.back_key;
    const std::string extra = page.pad ? "X" : "Space";
    const Hint move{"Up / Down", "Move", -1}, sides{"Left / Right", "Change", -1}, choose{"Left / Right", "Choose", -1};
    if (mod_count == 0) {
        hints = {{back, "Back", kBack}};
    } else if (page.mode == kLeave) {
        hints = {choose, {accept, "Press", kAccept}, {back, "Back", kBack}};
    } else if (page.mode == kWindow) {
        const ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
        if (page.capture) {
            hints = {{back, "Cancel", kBack}};
        } else if (page.on_buttons) {
            hints = {choose, {accept, "Press", kAccept}, {back, "Cancel", kBack}};
        } else {
            const Row::Kind kind = page.row >= 0 && page.row < static_cast<int>(m.rows.size())
                                       ? m.rows[static_cast<std::size_t>(page.row)].kind
                                       : Row::kText;
            hints = {move};
            switch (kind) {
            case Row::kKey:
                hints.push_back({accept, "Change", kAccept});
                if (m.rows[static_cast<std::size_t>(page.row)].declared)
                    hints.push_back({extra, "Default", kExtra});
                break;
            case Row::kChoice:
            case Row::kNumber: hints.push_back(sides); break;
            case Row::kDefaults: hints.push_back({accept, "Restore", kAccept}); break;
            case Row::kUndo: hints.push_back({accept, "Undo", kAccept}); break;
            case Row::kAction:
                hints.push_back({accept, m.rows[static_cast<std::size_t>(page.row)].hint, kAccept});
                break;
            default: break;
            }
            hints.push_back({back, "Back", kBack});
        }
    } else {
        const ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
        hints = {move};
        if (has_rows(m))
            hints.push_back({accept, "Settings", kAccept});
        if (!m.files.empty())
            hints.push_back({extra, "On / Off", kExtra});
        // With the keyboard and the mouse, the GitHub page is a click on its
        // link: only the pad's Y is named.
        if (!m.link.empty() && page.pad)
            hints.push_back({"Y", "GitHub", kAlt});
        hints.push_back({back, "Back", kBack});
    }
    // (3.5.0: none when Start Menu asks for none, Open's flag 2. The start
    // menu's look: as Start Menu's own pages have them, on its picture, no
    // box behind: each key in a box 28 high (at least as wide), darkened 35%
    // inside, its line round(3s)/2 pixels (at least 1); key and word alike,
    // Bahnschrift 15 pixels at 1080 (a size of 20.25 here), in Start Menu's
    // grey; the word 9 after its key, 28 to the next key; the last word
    // ending 40 in from the right, the boxes' middle 40 up from the foot.)
    if (!page.hints)
        return L;
    const bool neat = lk.start;
    const double button_size = neat ? 20.25 : 25, word_size = neat ? 20.25 : 28;
    const int32_t key_weight = neat ? VISE_TEXT_WEIGHT_REGULAR : VISE_TEXT_WEIGHT_SEMIBOLD;
    const double cap_h = neat ? 28 : 37, cap_pad = neat ? 8 : 9, cap_gap = neat ? 9 : 12, gap = neat ? 28 : 34;
    const double mid = 1080 - 40;   // the start menu's keys' middle
    const double cap_top = neat ? mid - cap_h / 2 : 1028 - 11;   // the keys' boxes
    const double word_cap = neat ? mid - 0.526 * word_size / 2 : 1028;
    const double key_cap = neat ? mid - 0.526 * button_size / 2 : 1028;
    const Rgba hint_words = lk.start ? kHintGrey : lk.text, hint_cap_line = lk.start ? kHintGrey : alpha(lk.text, 0.75f);
    // Where each goes, right to left: its box's left edge and width, and its
    // words' right end.
    struct Spot {
        double cap_x, cap_w, end;
    };
    std::vector<Spot> spots(hints.size());
    const double far_right = neat ? 1920 - 40 : 1920 - 34;
    double right = far_right, left = right;
    for (std::size_t k = hints.size(); k-- > 0;) {
        const double ww = width_of(hints[k].what, word_size, VISE_TEXT_WEIGHT_REGULAR);
        const double bw = width_of(hints[k].keys, button_size, key_weight);
        const double cap_w = neat ? std::max(cap_h, bw + 2 * cap_pad) : bw + 18, cap_x = right - ww - cap_gap - cap_w;
        spots[k] = {cap_x, cap_w, right};
        left = cap_x;
        right = cap_x - gap;
    }
    for (std::size_t k = hints.size(); k-- > 0;) {
        const Hint& hint = hints[k];
        const Spot& at = spots[k];
        const double ww = width_of(hint.what, word_size, VISE_TEXT_WEIGHT_REGULAR);
        words(at.end - ww, word_cap, hint.what, word_size, VISE_TEXT_WEIGHT_REGULAR, hint_words);
        if (neat) {
            const double line = static_cast<double>(std::max(1L, std::lround(3 * s) / 2)), r = 4 * s;
            const Box ob = box(at.cap_x, cap_top, at.cap_w, cap_h);
            paint.fill({ob.x + line, ob.y + line, ob.w - 2 * line, ob.h - 2 * line}, {0.0f, 0.0f, 0.0f, 0.35f},
                       static_cast<float>(std::max(0.0, r - line)));
            paint.outline({ob.x + line / 2, ob.y + line / 2, ob.w - line, ob.h - line}, hint_cap_line,
                          static_cast<float>(r - line / 2), static_cast<float>(line));
            const double kw = width_of(hint.keys, button_size, key_weight);
            words(at.cap_x + (at.cap_w - kw) / 2, key_cap, hint.keys, button_size, key_weight, hint_words);
        } else {
            paint.outline(box(at.cap_x, cap_top, at.cap_w, cap_h), hint_cap_line, static_cast<float>(5 * s),
                          static_cast<float>(std::max(1.0, 1.5 * s)));
            words(at.cap_x + cap_pad, key_cap, hint.keys, button_size, key_weight, hint_words);
        }
        L.hint_boxes.insert(L.hint_boxes.begin(),
                            {box(at.cap_x - 6, cap_top - 6, at.end - at.cap_x + 12, cap_h + 12), hint.act});
    }
    L.hints = box(left, cap_top, far_right - left, cap_h);
    return L;
}

// ------------------------------------------------------- the mouse ----

bool hit(const Box& b, double x, double y)
{
    return b.w > 0.0 && b.h > 0.0 && x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h;
}

// The list in front (the mods, or the window's settings) moved so `top` is
// its first row shown. The highlight stays in sight: on the row under the
// mouse when `point` (the wheel turned over the list), else on the nearest
// row shown. False: the list didn't move (it is at its end, or all fits).
bool scroll_list(Page& page, const PageLayout& L, int top, bool point, double x, double y)
{
    if (page.mods.empty())
        return false;
    if (page.mode == kList) {
        const ScrollBar& b = L.mod_bar;
        if (b.room <= 0 || b.count <= b.room || b.count != static_cast<int>(page.mods.size()))
            return false;
        top = std::clamp(top, 0, b.count - b.room);
        if (top == page.mod_top)
            return false;
        page.mod_top = top;
        int pick = std::clamp(page.mod, top, top + b.room - 1);
        for (std::size_t i = 0; point && i < L.mod_rows.size(); ++i) {
            if (hit(L.mod_rows[i], x, y))
                pick = std::min(top + static_cast<int>(i), b.count - 1);
        }
        if (pick != page.mod) {
            page.mod = pick;
            page.status.clear();
        }
        return true;
    }
    if (page.mode != kWindow)
        return false;
    const ModRow& m = page.mods[static_cast<std::size_t>(wrap_index(page.mod, static_cast<int>(page.mods.size())))];
    const int rows = static_cast<int>(m.rows.size());
    const ScrollBar& b = L.row_bar;
    if (b.room <= 0 || b.count <= b.room || b.count != rows)
        return false;
    top = std::clamp(top, 0, rows - b.room);
    if (top == page.row_top)
        return false;
    page.row_top = top;
    int pick = -1;
    for (std::size_t i = 0; point && i < L.rows.size(); ++i) {
        const int r = top + static_cast<int>(i);
        if (hit(L.rows[i], x, y) && r < rows && selectable(m.rows[static_cast<std::size_t>(r)]))
            pick = r;
    }
    if (pick >= 0) {
        page.row = pick;
        page.on_buttons = false;
    } else if (page.row < top || page.row >= top + b.room) {
        // The nearest row shown that can be highlighted.
        const bool above = page.row < top;
        for (int k = 0; k < b.room && pick < 0; ++k) {
            const int r = above ? top + k : top + b.room - 1 - k;
            if (r >= 0 && r < rows && selectable(m.rows[static_cast<std::size_t>(r)]))
                pick = r;
        }
        if (pick >= 0)
            page.row = pick;
    }
    page.row_fit = page.row;
    return true;
}

// The mouse holds a scrollbar (page.drag) at height y: the list goes with
// it, a row at a time.
void page_drag(Page& page, const PageLayout& L, double y)
{
    const bool mods = page.drag == kModBar && page.mode == kList;
    const bool rows = page.drag == kRowBar && page.mode == kWindow;
    const ScrollBar& b = mods ? L.mod_bar : L.row_bar;
    if ((!mods && !rows) || page.capture || b.track.h <= 0.0 || b.count <= b.room) {
        page.drag = kNoBar;
        return;
    }
    const double span = b.track.h - b.thumb.h;
    const double at = span > 0.0 ? std::clamp((y - page.drag_grab - b.track.y) / span, 0.0, 1.0) : 0.0;
    scroll_list(page, L, static_cast<int>(std::lround(at * (b.count - b.room))), false, 0.0, 0.0);
}

// The mouse's wheel turned `notches` (away from you: more than 0; up the
// list) with the mouse at x, y (`point` false: not over the page): the list
// in front moves a row a notch. With a mod's settings shown, the wheel over
// the mod list beside them moves nothing.
void page_wheel(Page& page, const PageLayout& L, int notches, bool point, double x, double y)
{
    if (notches == 0 || page.capture || page.mods.empty() || page.drag != kNoBar)
        return;
    if (page.mode == kList)
        scroll_list(page, L, page.mod_top - notches, point, x, y);
    else if (page.mode == kWindow && !(point && hit(L.list, x, y)))
        scroll_list(page, L, page.row_top - notches, point, x, y);
}

// The mouse moved to x, y (the overlay's pixels, as `L` has them): the
// highlight goes to what it points at.
void page_hover(Page& page, const PageLayout& L, double x, double y)
{
    // The scrollbar under it lights up (the one of the list in front).
    page.bar_hover = page.mode == kList && hit(L.mod_bar.grab, x, y)     ? kModBar
                     : page.mode == kWindow && hit(L.row_bar.grab, x, y) ? kRowBar
                                                                         : kNoBar;
    // The tab under it brightens (the one not shown; Settings for a mod with
    // settings).
    page.tab_hover = kNoTab;
    if ((page.mode == kList || page.mode == kWindow) && !page.mods.empty() && !page.capture)
        page.tab_hover = hit(L.info_tab, x, y) ? kTabInfo : hit(L.settings_tab, x, y) ? kTabSettings : kNoTab;
    if (page.capture || page.mods.empty())
        return;
    if (page.mode == kLeave) {
        for (std::size_t j = 0; j < L.buttons.size(); ++j) {
            if (hit(L.buttons[j], x, y))
                page.button = static_cast<int>(j);
        }
        return;
    }
    if (page.mode == kWindow) {
        const ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
        for (std::size_t i = 0; i < L.rows.size(); ++i) {
            const std::size_t r = static_cast<std::size_t>(L.row_first) + i;
            if (hit(L.rows[i], x, y) && r < m.rows.size() && selectable(m.rows[r])) {
                page.row = static_cast<int>(r);
                page.row_fit = page.row;   // in sight: the list stays put
                page.on_buttons = false;
            }
        }
        for (std::size_t j = 0; j < L.buttons.size(); ++j) {
            if (hit(L.buttons[j], x, y)) {
                page.on_buttons = true;
                page.button = static_cast<int>(j);
            }
        }
        return;
    }
    for (std::size_t i = 0; i < L.mod_rows.size(); ++i) {
        const int at = L.mod_first + static_cast<int>(i);
        if (hit(L.mod_rows[i], x, y) && at < static_cast<int>(page.mods.size()) && at != page.mod) {
            page.mod = at;
            page.status.clear();
        }
    }
}

// A click at x, y: the right button is B; the left one presses what it
// points at (a switch turns its mod on or off, a mod's row or the Settings
// tab under its name shows its settings, the Info tab its info again, a hint
// does what it says).
void page_click(Page& page, const PageLayout& L, double x, double y, bool right_button, Env& env, double now)
{
    if (right_button) {
        page_act(page, kBack, env, now);
        return;
    }
    if (page.capture)
        return;   // a mouse button is no key for a mod
    // A scrollbar: held, the list goes with it (taken off its thumb, the
    // thumb first jumps to the mouse).
    if (!page.mods.empty() && (page.mode == kList || page.mode == kWindow)) {
        const ScrollBar& b = page.mode == kList ? L.mod_bar : L.row_bar;
        if (hit(b.grab, x, y)) {
            const bool on_thumb = y >= b.thumb.y && y < b.thumb.y + b.thumb.h;
            page.drag = page.mode == kList ? kModBar : kRowBar;
            page.drag_grab = on_thumb ? y - b.thumb.y : b.thumb.h / 2;
            page_drag(page, L, y);
            return;
        }
    }
    for (const auto& [b, act] : L.hint_boxes) {
        if (act >= 0 && hit(b, x, y)) {
            page.repeats = 0;
            page_act(page, static_cast<Act>(act), env, now);
            return;
        }
    }
    if (page.mods.empty())
        return;
    if (page.mode == kLeave) {
        for (std::size_t j = 0; j < L.buttons.size(); ++j) {
            if (hit(L.buttons[j], x, y)) {
                page.button = static_cast<int>(j);
                press_leave(page, page.button, env);
                return;
            }
        }
        return;
    }
    if (page.mode == kWindow) {
        // The Info tab: the mod's info again, the changes kept (as Ok).
        if (hit(L.info_tab, x, y)) {
            close_window(page, true);
            return;
        }
        for (std::size_t j = 0; j < L.buttons.size(); ++j) {
            if (hit(L.buttons[j], x, y)) {
                close_window(page, j == 0);
                return;
            }
        }
        const ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
        for (std::size_t i = 0; i < L.rows.size(); ++i) {
            const std::size_t r = static_cast<std::size_t>(L.row_first) + i;
            if (hit(L.rows[i], x, y) && r < m.rows.size() && selectable(m.rows[r])) {
                page.row = static_cast<int>(r);
                page.row_fit = page.row;
                page.on_buttons = false;
                page.repeats = 0;
                page_act(page, kAccept, env, now);
                return;
            }
        }
        // The mod list beside them: back to it, the changes kept, and the
        // click is the list's (a click on the mod shown, off its switch, does
        // nothing).
        int at = -1;
        bool on_switch = false;
        for (std::size_t i = 0; i < L.mod_rows.size(); ++i) {
            if (hit(L.mod_rows[i], x, y)) {
                at = L.mod_first + static_cast<int>(i);
                on_switch = i < L.switches.size() && hit(L.switches[i], x, y);
            }
        }
        if (at < 0 || at >= static_cast<int>(page.mods.size()) || (at == page.mod && !on_switch))
            return;
        close_window(page, true);
    }
    for (std::size_t i = 0; i < L.switches.size(); ++i) {
        const int at = L.mod_first + static_cast<int>(i);
        if (hit(L.switches[i], x, y) && at < static_cast<int>(page.mods.size())) {
            page.mod = at;
            page.status.clear();
            set_on(page, at, !page.mods[static_cast<std::size_t>(at)].want_on);
            return;
        }
    }
    // The Settings tab: the highlighted mod's settings (greyed out for a mod
    // without settings: the info lines say why).
    if (hit(L.settings_tab, x, y)) {
        open_window(page);
        return;
    }
    if (hit(L.link, x, y)) {
        open_page(page, page.mods[static_cast<std::size_t>(page.mod)], env);
        return;
    }
    for (std::size_t i = 0; i < L.mod_rows.size(); ++i) {
        const int at = L.mod_first + static_cast<int>(i);
        if (hit(L.mod_rows[i], x, y) && at < static_cast<int>(page.mods.size())) {
            page.mod = at;
            page.status.clear();
            open_window(page);
            return;
        }
    }
}

} // namespace

namespace {

// The keys that work the page: the keys VODKA gives the menus' buttons
// (bindings.ini: A, B, X, Y, Menu and the D-pad), so the page answers what
// the game's menus answer, then the arrows, Enter, Space, Esc and Backspace
// where VODKA gives them nothing. A Menu key (Esc under VODKA) closes the
// page: the game closes its pause menu on that button even while the page is
// up.
std::vector<std::pair<uint32_t, Act>> menu_keys(const std::vector<Control>& controls)
{
    std::vector<std::pair<uint32_t, Act>> keys;
    const auto add = [&keys](uint32_t vk, Act act) {
        if (std::none_of(keys.begin(), keys.end(), [&](const auto& k) { return k.first == vk; }))
            keys.emplace_back(vk, act);
    };
    static const struct {
        const wchar_t* name;
        Act act;
    } buttons[] = {{L"a", kAccept},          {L"b", kBack},          {L"x", kExtra},
                   {L"y", kAlt},             {L"menu", kClose},      {L"dpadup", kUp},
                   {L"dpaddown", kDown},     {L"dpadleft", kLeft},   {L"dpadright", kRight}};
    for (const Control& c : controls) {
        for (const auto& b : buttons) {
            if (c.name == b.name)
                add(c.vk, b.act);
        }
    }
    const std::pair<uint32_t, Act> plain[] = {{VK_UP, kUp},       {VK_DOWN, kDown},     {VK_LEFT, kLeft},
                                              {VK_RIGHT, kRight}, {VK_RETURN, kAccept}, {VK_SPACE, kExtra},
                                              {VK_ESCAPE, kBack}, {VK_BACK, kBack}};
    for (const auto& k : plain)
        add(k.first, k.second);
    return keys;
}

// The keyboard's Back key, as the page names it: Esc, unless Esc closes the
// page (VODKA's Menu key); then Backspace.
std::string back_key_name(const std::vector<std::pair<uint32_t, Act>>& keys)
{
    for (const auto& k : keys) {
        if (k.first == VK_ESCAPE)
            return k.second == kBack ? "Esc" : "Backspace";
    }
    return "Esc";
}

// The keyboard's key for Y (VODKA's), as the page names it ("F"); empty: none.
std::string alt_key_name(const std::vector<std::pair<uint32_t, Act>>& keys, const std::vector<HKL>& layouts)
{
    for (const auto& k : keys) {
        if (k.second == kAlt)
            return key_cap(k.first, layouts);
    }
    return {};
}

// Left and right Shift, Ctrl and Alt as one key each (as bindings.ini names them).
uint32_t plain_vk(uint32_t vk)
{
    switch (vk) {
    case VK_LSHIFT: case VK_RSHIFT: return VK_SHIFT;
    case VK_LCONTROL: case VK_RCONTROL: return VK_CONTROL;
    case VK_LMENU: case VK_RMENU: return VK_MENU;
    default: return vk;
    }
}

// ------------------------------------------------------ the restart ----
//
// Save & Restart: a helper, rundll32 running this plugin's RestartGame,
// waits for the game to end (60 s at most), then starts it again the way it
// was started: through cmd with AmericasLauncher's AL_EXE, AL_ARGS and AL_LOG
// when they are set (the launcher's own line), else the game's program with
// its command line; in the game's folder, with the game's environment. The
// helper stays in the launcher's job, so the launcher sees the new game too.

// The line the helper gets: the game's process handle (inherited), the
// program to start, its folder, the log, then its command line.
struct HelperLine {
    uint64_t handle = 0;
    std::wstring app, cwd, log, command;
};

std::wstring helper_line(const HelperLine& h)
{
    return std::to_wstring(h.handle) + L" \"" + h.app + L"\" \"" + h.cwd + L"\" \"" + h.log + L"\" " + h.command;
}

std::optional<HelperLine> read_helper_line(const std::wstring& line)
{
    HelperLine h;
    std::size_t i = 0;
    while (i < line.size() && line[i] == L' ')
        ++i;
    const std::size_t digits = i;
    while (i < line.size() && line[i] >= L'0' && line[i] <= L'9')
        h.handle = h.handle * 10 + static_cast<uint64_t>(line[i++] - L'0');
    if (i == digits)
        return std::nullopt;
    for (std::wstring* part : {&h.app, &h.cwd, &h.log}) {
        while (i < line.size() && line[i] == L' ')
            ++i;
        if (i >= line.size() || line[i] != L'"')
            return std::nullopt;
        const auto end = line.find(L'"', i + 1);
        if (end == std::wstring::npos)
            return std::nullopt;
        *part = line.substr(i + 1, end - i - 1);
        i = end + 1;
    }
    if (i < line.size() && line[i] == L' ')
        ++i;
    h.command = line.substr(i);
    if (h.app.empty() || h.command.empty())
        return std::nullopt;
    return h;
}

// A line in the restart's log (the helper's and the game's both).
void restart_log(const std::wstring& log, const std::string& text)
{
    if (log.empty())
        return;
    CreateDirectoryW(parent(log).c_str(), nullptr);
    HANDLE file = CreateFileW(log.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return;
    SYSTEMTIME t{};
    GetLocalTime(&t);
    char stamp[40];
    std::snprintf(stamp, sizeof stamp, "%04u-%02u-%02u %02u:%02u:%02u  ", t.wYear, t.wMonth, t.wDay, t.wHour,
                  t.wMinute, t.wSecond);
    const std::string line = stamp + text + "\r\n";
    DWORD wrote = 0;
    WriteFile(file, line.data(), static_cast<DWORD>(line.size()), &wrote, nullptr);
    CloseHandle(file);
}

// The helper: waits for the game to end, then starts it. 0: started.
int run_restart_helper(const std::wstring& line, DWORD wait_ms = 60000)
{
    const auto h = read_helper_line(line);
    if (!h)
        return 2;
    HANDLE game = reinterpret_cast<HANDLE>(static_cast<uintptr_t>(h->handle));
    const DWORD waited = WaitForSingleObject(game, wait_ms);
    CloseHandle(game);
    if (waited != WAIT_OBJECT_0) {
        restart_log(h->log, "restart: the game didn't end within " + std::to_string(wait_ms / 1000) +
                                " s; it wasn't started again");
        return 3;
    }
    // VODKA's own relaunch leaves this for the new game to wait on: not ours.
    SetEnvironmentVariableW(L"LARP_RELAUNCHED_FROM", nullptr);
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    std::wstring command = h->command;
    if (!CreateProcessW(h->app.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
                        h->cwd.empty() ? nullptr : h->cwd.c_str(), &si, &pi)) {
        restart_log(h->log, "restart: the game ended, and couldn't be started again (Windows error " +
                                std::to_string(GetLastError()) + "): " + utf8(h->app));
        return 4;
    }
    restart_log(h->log, "restart: the game ended and was started again (process " + std::to_string(pi.dwProcessId) +
                            "): " + utf8(leaf(h->app)));
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 0;
}

// Starts the helper (`program`, with `args` before the line) and hands it
// `process` (the game). False: `error` says why not.
bool start_restart_helper(const std::wstring& program, const std::wstring& args, HANDLE process, HelperLine h,
                          std::string* error)
{
    HANDLE inherited = nullptr;
    if (!DuplicateHandle(GetCurrentProcess(), process, GetCurrentProcess(), &inherited, SYNCHRONIZE, TRUE, 0)) {
        if (error)
            *error = "Windows error " + std::to_string(GetLastError());
        return false;
    }
    h.handle = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(inherited));
    // Only that handle goes to the helper, none of the game's others.
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    std::vector<uint8_t> list_bytes(size);
    auto* list = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(list_bytes.data());
    bool ok = InitializeProcThreadAttributeList(list, 1, 0, &size) &&
              UpdateProcThreadAttribute(list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, &inherited, sizeof inherited,
                                        nullptr, nullptr);
    DWORD failure = ok ? 0 : GetLastError();
    if (ok) {
        STARTUPINFOEXW si{};
        si.StartupInfo.cb = sizeof si;
        si.lpAttributeList = list;
        PROCESS_INFORMATION pi{};
        std::wstring command = L"\"" + program + L"\" " + args + helper_line(h);
        ok = CreateProcessW(program.c_str(), command.data(), nullptr, nullptr, TRUE,
                            EXTENDED_STARTUPINFO_PRESENT | CREATE_NO_WINDOW, nullptr, nullptr, &si.StartupInfo, &pi) !=
             0;
        if (ok) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
        } else {
            failure = GetLastError();
        }
        DeleteProcThreadAttributeList(list);
    }
    CloseHandle(inherited);
    if (!ok && error)
        *error = "Windows error " + std::to_string(failure);
    return ok;
}

// How the game was started, to start it again: through cmd with
// AmericasLauncher's AL_* line, else its program and command line.
HelperLine game_start(const std::wstring& log)
{
    HelperLine h;
    h.log = log;
    const std::wstring exe = [] {
        std::wstring path(32768, L'\0');
        const DWORD n = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        path.resize(n < path.size() ? n : 0);
        return path;
    }();
    h.cwd = parent(exe);
    if (!env_var(L"AL_EXE").empty() && !env_var(L"AL_LOG").empty()) {
        std::wstring shell = env_var(L"ComSpec");
        if (shell.empty()) {
            wchar_t system[MAX_PATH] = {};
            const UINT n = GetSystemDirectoryW(system, MAX_PATH);
            shell = std::wstring(system, n < MAX_PATH ? n : 0) + L"\\cmd.exe";
        }
        h.app = shell;
        h.command = L"\"" + shell + L"\" /d /c \"\"%AL_EXE%\" %AL_ARGS% >>\"%AL_LOG%\" 2>&1\"";
    } else {
        h.app = exe;
        h.command = GetCommandLineW();
    }
    return h;
}

} // namespace

// rundll32's entry for the helper: rundll32 "<ManageMods.asi>",RestartGame <line>
extern "C" __declspec(dllexport) void CALLBACK RestartGameW(HWND, HINSTANCE, LPWSTR line, int)
{
    run_restart_helper(line ? std::wstring(line) : std::wstring{});
}

namespace {

// VODKA's own settings (F10). From VODKA 0.8 on they answer the mouse as well
// as the keys and the pad, and while they are open VODKA keeps a window of
// its own, of the class VodkaSettingsInput, in the game's window, with the
// keyboard's focus. (It makes one when another window procedure sits on the
// game's window, as VISE's overlay's does.) None there, with an older VODKA
// too: no settings open as far as the page can tell, and it goes on as before.
constexpr wchar_t kVodkaSettingsClass[] = L"VodkaSettingsInput";

bool vodka_settings_in(HWND game)
{
    return game && IsWindow(game) && FindWindowExW(game, nullptr, kVodkaSettingsClass, nullptr) != nullptr;
}

} // namespace
namespace {

// ------------------------------------------------- Save & Quit (3.2.0) ----
//
// A second row in the pause menu, right below Manage Mods: "Save & Quit". It
// saves the game where the player is, then closes the game. The game's
// functions (natives) run on VISE's script tick only, and the game ticks no
// script while the pause menu is up, so:
//  - While the game runs, the tick reads a few times a second whether the
//    game could save now (SaveCheck): the player is there, alive, not being
//    arrested, the police aren't after them, nobody is fighting them, no
//    mission is on, no cutscene plays and no save is under way. The reading
//    from just before the pause menu opened is the one the row goes by.
//    (Whether the player has control isn't asked: in game, 2026-12-20,
//    PLAYER::IS_PLAYER_CONTROL_ON read "no control" all through free roam,
//    and the game made its own autosave then.)
//  - Picked when the game can't save, the row's popup says so and why, and
//    what to do ("Move to a peaceful area to be able to save"), with Ok.
//  - Picked when it can, the popup asks first: Save & Quit or Cancel. Save &
//    Quit closes the pause menu: VODKA's Menu key (Esc) is pressed for the
//    game. That needs the game's window in front (keys go to the window in
//    front); when it isn't, or the pause menu stays, the popup asks for the
//    pause menu to be closed, and B still cancels. Once the game runs again
//    the tick reads once more and asks the game for its own free-roam save
//    (MISC::_REQUEST_SCRIPT_SAVE, what its autosave asks for).
//  - The game closes once the save is on disk: a new version folder in the
//    autosave's container (SARC0015~...) in VODKA's saves folder, its files
//    the same size for a second. It closes the way its window's close button
//    closes it (VODKA ends it in order). Where no saves folder is found,
//    VISE's count of the story saves the game sent to storage going up is
//    taken for it, with a moment more.
//  - The game didn't take the save, can't save after all, or nothing reached
//    the disk within 20 seconds of play: a note says so for a while at the top
//    of the screen, and the game goes on.
//  - Quit anyway: where the game can't save, the popup offers it beside Ok,
//    saying "The game will not be saved."; after a try that didn't save, the
//    next pick offers it beside Save & Quit and Cancel. It tells the game's
//    window to close at once, from the pause menu: VODKA ends the game, and
//    nothing is saved (seen in game, 2026-12-20: a close from the pause menu
//    wrote no save). The popup stays up while the game ends; still there 10
//    seconds on, it says the game didn't close, with Ok.

constexpr char kQuitLabel[] = "Save & Quit";
constexpr double kQuitSaveWait = 20.0;      // seconds of play for the save to reach the disk
constexpr double kQuitSteady = 1.0;         // the new save's files keep their size this long
constexpr double kQuitNoteTime = 9.0;       // a "couldn't save" note stays this long
constexpr double kQuitAskClose = 1.5;       // then the popup asks for the pause menu to be closed
constexpr double kQuitCloseWait = 10.0;     // Quit anyway: the game is gone by then, or the popup says it isn't

// What the tick read about the player, while the game ran.
struct SaveCheck {
    bool have = false;          // read (false: not yet, or VISE gave no natives)
    bool player = false;        // the player's ped is there
    int wanted = 0;             // the police's stars
    int fighting = 0;           // people in combat with the player
    bool dead = false;          // dead or dying
    bool arrested = false;      // being arrested
    bool mission = false;       // a mission is on (VISE's mission flag; false where VISE can't tell)
    bool cutscene = false;      // a cutscene plays
    bool saving = false;        // the game is saving already
};

// Why the game can't save now, and what to do about it.
struct Refusal {
    std::string why;            // "You are in a fight."
    std::string what;           // "Move to a peaceful area to be able to save."
};

// Nothing: the game can save now.
std::optional<Refusal> save_refusal(const SaveCheck& c)
{
    if (!c.have)
        return Refusal{"Save & Quit hasn't seen the game play yet.", "Play a moment, then try again."};
    if (!c.player)
        return Refusal{"The player isn't in the world yet.", "Wait until you can play, then try again."};
    if (c.dead)
        return Refusal{"The player is dead or dying.", "Wait until you're back on your feet to be able to save."};
    if (c.arrested)
        return Refusal{"The player is being arrested.", "Wait until you're free again to be able to save."};
    if (c.wanted > 0)
        return Refusal{"The police are after you (" + std::to_string(c.wanted) + (c.wanted == 1 ? " star)." : " stars)."),
                       "Lose the police and move to a peaceful area to be able to save."};
    if (c.fighting > 0)
        return Refusal{"You are in a fight.", "Move to a peaceful area to be able to save."};
    if (c.mission)
        return Refusal{"A mission is on.", "Finish or leave the mission to be able to save."};
    if (c.cutscene)
        return Refusal{"A cutscene is playing.", "Wait for it to end to be able to save."};
    if (c.saving)
        return Refusal{"The game is saving already.", "Try again in a moment."};
    return std::nullopt;
}

// A reading, for the log.
std::string check_words(const SaveCheck& c)
{
    if (!c.have)
        return "not read";
    if (!c.player)
        return "no player";
    return "wanted " + std::to_string(c.wanted) + ", fighting " + std::to_string(c.fighting) +
           (c.dead ? ", dead" : "") + (c.arrested ? ", being arrested" : "") + (c.mission ? ", mission on" : "") +
           (c.cutscene ? ", cutscene" : "") + (c.saving ? ", saving" : "");
}

enum QuitStage {
    kQuitOff = 0,     // nothing up
    kQuitAsk,         // the popup, in the pause menu: Save & Quit or Cancel
    kQuitRefused,     // the popup, in the pause menu: the game can't save now, Ok
    kQuitLeaving,     // closed: the pause menu gets its buttons once the keys are let go
    kQuitResuming,    // Save & Quit: the pause menu closes (its Menu key was pressed for the game)
    kQuitSaving,      // the game runs: the save was asked for, and is awaited on disk
    kQuitClosing,     // saved: the game closes
    kQuitFailed,      // not saved: a note says why a while; the game goes on
    kQuitQuitting,    // Quit anyway: the game's window was told to close (no save)
};

const char* stage_name(QuitStage stage)
{
    switch (stage) {
    case kQuitOff: return "off";
    case kQuitAsk: return "asking";
    case kQuitRefused: return "can't save";
    case kQuitLeaving: return "leaving";
    case kQuitResuming: return "closing the pause menu";
    case kQuitSaving: return "saving";
    case kQuitClosing: return "closing the game";
    case kQuitFailed: return "couldn't save";
    case kQuitQuitting: return "quitting without saving";
    }
    return "?";
}

// What a button or key does to the popup.
enum QuitDo {
    kQuitStay = 0,    // nothing more (a button highlighted, nothing)
    kQuitGoSave,      // Save & Quit pressed
    kQuitGoBack,      // back to the pause menu (Ok, Cancel, B; Menu too: the game closes its pause menu on it)
    kQuitGoQuit,      // Quit anyway pressed: the game closes without saving
};

struct QuitPopup {
    QuitStage stage = kQuitOff;
    int button = 0;                         // the highlighted one of quit_buttons()
    Refusal refusal;                        // kQuitRefused, kQuitFailed
    std::string back_key = "Backspace";     // the keyboard's B, as the hints name it
    bool pad = false;                       // a pad is what is used now: the hints name its buttons
    std::string menu_key = "Esc";           // VODKA's Menu key, as the words name it (empty: none)
    double since = 0.0;                     // when the stage began (seconds())
    double until = 0.0;                     // kQuitFailed: when the note goes
    bool page = false;                      // the pause menu's commands come to the row (its page is active)
    bool menu_gone = false;                 // the game ran on: its pause menu is closed
    bool tried = false;                     // a try didn't save: the question offers Quit anyway too
    std::string tried_why;                  // why that try didn't save
    bool close_failed = false;              // kQuitQuitting: the game didn't close (in time, or at all)
};

// The popup's buttons, left to right.
enum QuitButton {
    kButtonSave = 0,      // Save & Quit
    kButtonCancel,        // back to the pause menu, nothing saved
    kButtonOk,            // back to the pause menu
    kButtonQuitAnyway,    // closes the game without saving
};

std::vector<QuitButton> quit_buttons(const QuitPopup& q)
{
    switch (q.stage) {
    case kQuitAsk:
        if (q.tried)
            return {kButtonSave, kButtonQuitAnyway, kButtonCancel};
        return {kButtonSave, kButtonCancel};
    case kQuitRefused: return {kButtonOk, kButtonQuitAnyway};
    case kQuitQuitting:
        if (q.close_failed)
            return {kButtonOk};
        return {};
    default: return {};
    }
}

const char* quit_button_label(QuitButton b)
{
    switch (b) {
    case kButtonSave: return "Save & Quit";
    case kButtonCancel: return "Cancel";
    case kButtonOk: return "Ok";
    case kButtonQuitAnyway: return "Quit anyway";
    }
    return "?";
}

// The words under the buttons, for the highlighted one.
const char* quit_button_words(QuitButton b)
{
    switch (b) {
    case kButtonSave: return "Closes the pause menu, saves the game, then closes it.";
    case kButtonCancel: return "Goes back to the pause menu. Nothing is saved.";
    case kButtonOk: return "Goes back to the pause menu.";
    case kButtonQuitAnyway: return "Closes the game now. The game will not be saved.";
    }
    return "";
}

QuitDo quit_act(QuitPopup& q, Act act)
{
    switch (q.stage) {
    case kQuitAsk:
    case kQuitRefused:
    case kQuitQuitting: {
        // Closing the game (Quit anyway): nothing to press until it says it didn't close.
        const std::vector<QuitButton> buttons = quit_buttons(q);
        if (buttons.empty())
            return kQuitStay;
        const int n = static_cast<int>(buttons.size());
        q.button = std::clamp(q.button, 0, n - 1);
        switch (act) {
        case kLeft:
        case kUp: q.button = (q.button + n - 1) % n; return kQuitStay;
        case kRight:
        case kDown: q.button = (q.button + 1) % n; return kQuitStay;
        case kAccept:
            switch (buttons[static_cast<std::size_t>(q.button)]) {
            case kButtonSave: return kQuitGoSave;
            case kButtonQuitAnyway: return kQuitGoQuit;
            default: return kQuitGoBack;
            }
        case kBack:
        case kClose: return kQuitGoBack;
        default: return kQuitStay;
        }
    }
    case kQuitResuming:
        // Menu closes the pause menu, as asked (the press may be the user's own).
        return act == kBack ? kQuitGoBack : kQuitStay;
    default: return kQuitStay;
    }
}

// Where the popup's parts went: the mouse finds what it points at by them.
struct QuitLayout {
    double scale = 1.0;
    Box window;                                     // the popup, or the note at the top
    std::vector<Box> buttons;                       // the popup's buttons
    std::vector<std::pair<Box, int>> hint_boxes;    // each hint, and the Act it stands for (-1: none)
};

// The popup over the pause menu (dimmed), in the look of the page's question
// on the way out; or, while the game runs, a note at the top of the screen.
QuitLayout draw_quit(const Painter& paint, float W, float H, const QuitPopup& q, double now)
{
    QuitLayout L;
    const double s = std::min(W / 1920.0, H / 1080.0);
    const double ox = (W - 1920.0 * s) / 2.0, oy = (H - 1080.0 * s) / 2.0;
    L.scale = s;
    const auto X = [&](double v) { return ox + v * s; };
    const auto Y = [&](double v) { return oy + v * s; };
    const auto px = [&](double v) { return static_cast<float>(v * s); };
    const auto box = [&](double x, double y, double w, double h) { return Box{X(x), Y(y), w * s, h * s}; };
    const auto width_of = [&](const std::string& t, double size, int32_t weight) {
        float w = 0.0f, h = 0.0f;
        paint.measure(t, px(size), weight, w, h);
        return static_cast<double>(w) / s;
    };
    const auto words = [&](double x, double cap_top, const std::string& t, double size, int32_t weight, Rgba c) {
        paint.text(X(x), Y(cap_top - 0.285 * size), t, px(size), weight, c);
    };
    const auto lines_of = [&](double x, double cap_top, const std::string& t, double size, int32_t weight,
                              double width, int max_lines, double pitch, Rgba c) {
        const auto lines = wrap(paint, t, px(size), weight, width * s, max_lines);
        for (std::size_t i = 0; i < lines.size(); ++i)
            words(x, cap_top + pitch * static_cast<double>(i), lines[i], size, weight, c);
        return cap_top + pitch * static_cast<double>(lines.size());
    };
    const auto rule = [&](double x, double y, double solid, double fade) {
        paint.fill(box(x, y, solid, 2), kPink, 0.0f);
        const int steps = 32;
        for (int i = 0; i < steps; ++i) {
            const double a = 1.0 - (i + 0.5) / steps;
            paint.fill({X(x + solid + fade * i / steps), Y(y), fade / steps * s + 0.5, 2 * s},
                       alpha(kPink, static_cast<float>(a)), 0.0f);
        }
    };
    const auto button = [&](double x, double y, double w, double h, const std::string& label, bool lit) {
        const Box b = box(x, y, w, h);
        if (lit)
            paint.fill(b, kText, static_cast<float>(6 * s));
        else
            paint.outline(b, alpha(kText, 0.7f), static_cast<float>(6 * s), static_cast<float>(std::max(1.0, 1.5 * s)));
        const double lw = width_of(label, 30, VISE_TEXT_WEIGHT_SEMIBOLD);
        words(x + (w - lw) / 2, y + (h - 0.526 * 30) / 2, label, 30, VISE_TEXT_WEIGHT_SEMIBOLD, lit ? kInk : kText);
        return b;
    };
    const Box screen{0.0, 0.0, W, H};

    if (q.stage == kQuitAsk || q.stage == kQuitRefused || q.stage == kQuitResuming || q.stage == kQuitQuitting) {
        paint.fill(screen, {0.0f, 0.0f, 0.0f, 0.55f}, 0.0f);
        const double qx0 = 510, qx1 = 1410, qy0 = 290, qy1 = 790;
        L.window = box(qx0, qy0, qx1 - qx0, qy1 - qy0);
        paint.fill(L.window, kSheet, static_cast<float>(10 * s));
        paint.outline(L.window, alpha(kPink, 0.5f), static_cast<float>(10 * s), static_cast<float>(std::max(1.0, 2 * s)));
        const double ix0 = 550, iw = qx1 - 40 - ix0;
        const bool refused = q.stage == kQuitRefused;
        const bool quitting = q.stage == kQuitQuitting;
        words(ix0, 338,
              refused               ? "CAN'T SAVE RIGHT NOW"
              : quitting            ? "QUIT WITHOUT SAVING"
              : q.stage == kQuitAsk ? "SAVE AND QUIT?"
                                    : "SAVE AND QUIT",
              40, VISE_TEXT_WEIGHT_BOLD, kText);
        rule(ix0, 374, 235.5, 400);
        double y = 412;
        if (refused) {
            y = lines_of(ix0, y, "The game is unable to save right now. " + q.refusal.why, 28, VISE_TEXT_WEIGHT_REGULAR,
                         iw, 3, 38, kText);
            lines_of(ix0, y + 6, q.refusal.what, 28, VISE_TEXT_WEIGHT_SEMIBOLD, iw, 2, 38, kPink);
        } else if (q.stage == kQuitAsk) {
            y = lines_of(ix0, y, "The game saves where you are now, then closes.", 28, VISE_TEXT_WEIGHT_REGULAR, iw, 2,
                         38, kText);
            if (q.tried)
                lines_of(ix0, y + 6, "The last try didn't save. " + q.tried_why, 28, VISE_TEXT_WEIGHT_SEMIBOLD, iw, 2, 38,
                         kPink);
            else
                lines_of(ix0, y + 6, "It closes once the save is on disk. That takes a few seconds.", 28,
                         VISE_TEXT_WEIGHT_REGULAR, iw, 2, 38, alpha(kText, 0.7f));
        } else if (quitting) {
            y = lines_of(ix0, y, q.close_failed ? "The game didn't close." : "Closing the game\xE2\x80\xA6", 28,
                         VISE_TEXT_WEIGHT_REGULAR, iw, 2, 38, kText);
            lines_of(ix0, y + 6,
                     q.close_failed ? "Close it yourself: Alt+F4, or its window's close button."
                                    : "The game will not be saved.",
                     28, VISE_TEXT_WEIGHT_SEMIBOLD, iw, 2, 38, kPink);
        } else {
            const bool late = now - q.since >= kQuitAskClose;
            y = lines_of(ix0, y, late ? "The pause menu is still open." : "Closing the pause menu\xE2\x80\xA6", 28,
                         VISE_TEXT_WEIGHT_REGULAR, iw, 2, 38, kText);
            if (late)
                lines_of(ix0, y + 6,
                         q.pad || q.menu_key.empty()
                             ? "Close the pause menu (Menu) to save and quit."
                             : "Close the pause menu (" + q.menu_key + ") to save and quit.",
                         28, VISE_TEXT_WEIGHT_SEMIBOLD, iw, 2, 38, kPink);
        }
        const double bw = 250, bh = 58, gap = 25, by = 600;
        const std::vector<QuitButton> buttons = quit_buttons(q);
        const int lit_at = buttons.empty() ? -1 : std::clamp(q.button, 0, static_cast<int>(buttons.size()) - 1);
        for (std::size_t j = 0; j < buttons.size(); ++j)
            L.buttons.push_back(button(ix0 + 10 + static_cast<double>(j) * (bw + gap), by, bw, bh,
                                       quit_button_label(buttons[j]), static_cast<int>(j) == lit_at));
        if (lit_at >= 0) {
            // What the highlighted button does; Quit anyway's in pink: the game will not be saved.
            const QuitButton b = buttons[static_cast<std::size_t>(lit_at)];
            const bool warn = b == kButtonQuitAnyway;
            lines_of(ix0, 690, quit_button_words(b), 26, warn ? VISE_TEXT_WEIGHT_SEMIBOLD : VISE_TEXT_WEIGHT_REGULAR, iw,
                     1, 34, warn ? kPink : alpha(kText, 0.75f));
        }
        // The button hints, at the foot of the popup, right to left.
        struct Hint {
            std::string keys, what;
            int act;
        };
        const std::string back = q.pad ? std::string("B") : q.back_key;
        const std::string accept = q.pad ? "A" : "Enter";
        std::vector<Hint> hints;
        if (buttons.size() > 1)
            hints = {{"Left / Right", "Choose", -1}, {accept, "Press", kAccept}, {back, "Back", kBack}};
        else if (buttons.size() == 1)
            hints = {{accept, "Ok", kAccept}, {back, "Back", kBack}};
        else if (!quitting)
            hints = {{back, "Cancel", kBack}};
        const double hint_cap = 748, button_size = 23, word_size = 25;
        double right = qx1 - 30;
        for (auto it = hints.rbegin(); it != hints.rend(); ++it) {
            const double ww = width_of(it->what, word_size, VISE_TEXT_WEIGHT_REGULAR);
            words(right - ww, hint_cap, it->what, word_size, VISE_TEXT_WEIGHT_REGULAR, kText);
            const double kw = width_of(it->keys, button_size, VISE_TEXT_WEIGHT_SEMIBOLD);
            const double cap_w = kw + 16, cap_x = right - ww - 10 - cap_w;
            paint.outline(box(cap_x, hint_cap - 10, cap_w, 34), alpha(kText, 0.75f), static_cast<float>(5 * s),
                          static_cast<float>(std::max(1.0, 1.5 * s)));
            words(cap_x + 8, hint_cap, it->keys, button_size, VISE_TEXT_WEIGHT_SEMIBOLD, kText);
            L.hint_boxes.insert(L.hint_boxes.begin(), {box(cap_x - 6, hint_cap - 16, right - cap_x + 12, 46), it->act});
            right = cap_x - 28;
        }
        return L;
    }

    if (q.stage == kQuitSaving || q.stage == kQuitClosing || q.stage == kQuitFailed) {
        // A note at the top of the screen: the game runs under it.
        const double nx0 = 560, nx1 = 1360, ny0 = 56, ix0 = 600, iw = nx1 - 40 - ix0;
        const bool failed = q.stage == kQuitFailed;
        const std::string body = failed ? "The game is unable to save right now. " + q.refusal.why
                                        : q.stage == kQuitSaving ? "The game closes once the save is on disk."
                                                                 : "Closing the game\xE2\x80\xA6";
        const auto body_lines = wrap(paint, body, px(26), VISE_TEXT_WEIGHT_REGULAR, iw * s, 3);
        const auto what_lines = failed ? wrap(paint, q.refusal.what, px(26), VISE_TEXT_WEIGHT_SEMIBOLD, iw * s, 2)
                                       : std::vector<std::string>{};
        // "The game stays open." on a line of its own, then how to quit
        // without saving (so "Save & Quit" isn't split by the wrap).
        std::vector<std::string> tail_lines;
        if (failed) {
            tail_lines = wrap(paint, "The game stays open.", px(26), VISE_TEXT_WEIGHT_REGULAR, iw * s, 1);
            for (const std::string& line : wrap(paint, "To quit without saving, pick Save & Quit again.", px(26),
                                                VISE_TEXT_WEIGHT_REGULAR, iw * s, 2))
                tail_lines.push_back(line);
        }
        double h = 40 + 34 + 26 + 34.0 * static_cast<double>(body_lines.size());
        if (failed)
            h += 34.0 * static_cast<double>(what_lines.size()) + 6 + 34.0 * static_cast<double>(tail_lines.size());
        if (q.stage == kQuitSaving)
            h += 30;
        h += 26;
        L.window = box(nx0, ny0, nx1 - nx0, h);
        paint.fill(L.window, kSheet, static_cast<float>(10 * s));
        paint.outline(L.window, alpha(kPink, 0.5f), static_cast<float>(10 * s), static_cast<float>(std::max(1.0, 2 * s)));
        words(ix0, ny0 + 40, failed ? "COULDN'T SAVE" : q.stage == kQuitSaving ? "SAVING THE GAME" : "SAVED", 34,
              VISE_TEXT_WEIGHT_BOLD, kText);
        double y = ny0 + 40 + 34 + 26;
        for (const std::string& line : body_lines) {
            words(ix0, y, line, 26, VISE_TEXT_WEIGHT_REGULAR, alpha(kText, failed ? 1.0f : 0.8f));
            y += 34;
        }
        if (failed) {
            y += 6;
            for (const std::string& line : what_lines) {
                words(ix0, y, line, 26, VISE_TEXT_WEIGHT_SEMIBOLD, kPink);
                y += 34;
            }
            for (const std::string& line : tail_lines) {
                words(ix0, y, line, 26, VISE_TEXT_WEIGHT_REGULAR, alpha(kText, 0.7f));
                y += 34;
            }
        }
        if (q.stage == kQuitSaving) {
            // A pink stretch going along a rail while it waits.
            const double rx = ix0, rw = iw, ry = y + 4;
            paint.fill(box(rx, ry, rw, 4), alpha(kText, 0.15f), static_cast<float>(2 * s));
            const double run = std::fmod(std::max(0.0, now - q.since), 1.6) / 1.6;
            const double seg = rw * 0.28, at = -seg + (rw + seg) * run;
            const double a = std::max(0.0, at), b = std::min(rw, at + seg);
            if (b > a)
                paint.fill(box(rx + a, ry, b - a, 4), kPink, static_cast<float>(2 * s));
        }
    }
    return L;
}

// The mouse over the popup: the highlight goes to the button under it.
void quit_hover(QuitPopup& q, const QuitLayout& L, double x, double y)
{
    const std::size_t n = std::min(L.buttons.size(), quit_buttons(q).size());
    for (std::size_t j = 0; j < n; ++j) {
        if (hit(L.buttons[j], x, y))
            q.button = static_cast<int>(j);
    }
}

// A click on the popup: the right button is B; the left one presses the
// button or hint it points at.
QuitDo quit_click(QuitPopup& q, const QuitLayout& L, double x, double y, bool right_button)
{
    if (right_button)
        return quit_act(q, kBack);
    for (const auto& [b, act] : L.hint_boxes) {
        if (act >= 0 && hit(b, x, y))
            return quit_act(q, static_cast<Act>(act));
    }
    const std::size_t n = std::min(L.buttons.size(), quit_buttons(q).size());
    for (std::size_t j = 0; j < n; ++j) {
        if (hit(L.buttons[j], x, y)) {
            q.button = static_cast<int>(j);
            return quit_act(q, kAccept);
        }
    }
    return kQuitStay;
}

// VODKA's key for the pad's Menu button (bindings.ini's Menu: Esc). Without
// a bindings.ini read, VODKA's own default, Esc; 0: it has none.
uint32_t vodka_menu_key(const std::vector<Control>& controls)
{
    if (controls.empty())
        return VK_ESCAPE;
    for (const Control& c : controls) {
        if (c.name == L"menu" && c.vk)
            return c.vk;
    }
    return 0;
}

// ------------------------------------------------- the saves on disk ----

// The autosave's container in VODKA's saves folders (SARC0015~<hash>, under
// <data>\<title>\saves\<user>\<id>), with the highest version folder vN it
// holds and the bytes of that folder's files. The game writes each save into
// a new version folder and drops the old one.
struct AutosaveBox {
    std::wstring path;                  // the container
    unsigned long version = 0;          // its highest vN (0: none)
    unsigned long long bytes = 0;       // that folder's files, all together
};

// The folders in `folder` (names only), and its files' bytes together.
std::vector<std::wstring> subfolders(const std::wstring& folder, unsigned long long* bytes = nullptr)
{
    std::vector<std::wstring> out;
    WIN32_FIND_DATAW f{};
    HANDLE h = FindFirstFileExW((folder + L"\\*").c_str(), FindExInfoBasic, &f, FindExSearchNameMatch, nullptr, 0);
    if (h == INVALID_HANDLE_VALUE)
        return out;
    do {
        const std::wstring name = f.cFileName;
        if (name == L"." || name == L"..")
            continue;
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!(f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
                out.push_back(name);
        } else if (bytes) {
            *bytes += (static_cast<unsigned long long>(f.nFileSizeHigh) << 32) | f.nFileSizeLow;
        }
    } while (FindNextFileW(h, &f));
    FindClose(h);
    return out;
}

// VODKA's saves folders: <data>\<title>\saves, the data folder being
// LARP_DATA_DIR, else %LOCALAPPDATA%\larp\data.
std::vector<std::wstring> saves_folders()
{
    std::wstring data = env_var(L"LARP_DATA_DIR");
    if (data.empty()) {
        const auto local = env_var(L"LOCALAPPDATA");
        if (local.empty())
            return {};
        data = local + L"\\larp\\data";
    }
    while (!data.empty() && (data.back() == L'\\' || data.back() == L'/'))
        data.pop_back();
    std::vector<std::wstring> out;
    for (const std::wstring& title : subfolders(data)) {
        const std::wstring saves = data + L"\\" + title + L"\\saves";
        const DWORD a = GetFileAttributesW(saves.c_str());
        if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY))
            out.push_back(saves);
    }
    return out;
}

// "v3011": 3011; 0: not a version folder.
unsigned long version_of(const std::wstring& name)
{
    if (name.size() < 2 || name.size() > 10 || (name[0] != L'v' && name[0] != L'V'))
        return 0;
    unsigned long n = 0;
    for (std::size_t i = 1; i < name.size(); ++i) {
        if (name[i] < L'0' || name[i] > L'9')
            return 0;
        n = n * 10 + static_cast<unsigned long>(name[i] - L'0');
    }
    return n;
}

void find_autosaves(const std::wstring& folder, int depth, std::vector<AutosaveBox>& out)
{
    for (const std::wstring& name : subfolders(folder)) {
        const std::wstring path = folder + L"\\" + name;
        const std::wstring head = upper(name.substr(0, std::min<std::size_t>(name.size(), 9)));
        if (head == L"SARC0015~" || upper(name) == L"SARC0015") {
            AutosaveBox box;
            box.path = path;
            for (const std::wstring& v : subfolders(path)) {
                const unsigned long n = version_of(v);
                if (n > box.version)
                    box.version = n;
            }
            if (box.version) {
                const std::wstring top = path + L"\\v" + std::to_wstring(box.version);
                unsigned long long bytes = 0;
                for (const std::wstring& inner : subfolders(top, &bytes))
                    (void)subfolders(top + L"\\" + inner, &bytes);   // one level more, if it has folders
                box.bytes = bytes;
            }
            out.push_back(box);
        } else if (depth > 0) {
            find_autosaves(path, depth - 1, out);
        }
    }
}

std::vector<AutosaveBox> autosaves(const std::vector<std::wstring>& saves)
{
    std::vector<AutosaveBox> out;
    for (const std::wstring& folder : saves)
        find_autosaves(folder, 4, out);
    return out;
}

// The container with a version newer than before (or one that wasn't
// there before); nullptr: none.
const AutosaveBox* newer_autosave(const std::vector<AutosaveBox>& before, const std::vector<AutosaveBox>& now)
{
    for (const AutosaveBox& b : now) {
        if (!b.version)
            continue;
        const auto was = std::find_if(before.begin(), before.end(),
                                      [&](const AutosaveBox& a) { return lower(a.path) == lower(b.path); });
        if (was == before.end() || b.version > was->version)
            return &b;
    }
    return nullptr;
}

} // namespace
// ------------------------------------- around VODKA's settings (3.3.0) ----

// A key's value in an ini file's text (any section; ; and # start notes);
// empty when it isn't there.
std::string ini_value(const std::string& text, const std::string& key)
{
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t end = text.find('\n', at);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(at, end - at);
        at = end + 1;
        const std::size_t eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        std::string name = line.substr(0, eq);
        while (!name.empty() && std::isspace(static_cast<unsigned char>(name.back())))
            name.pop_back();
        std::size_t lead = 0;
        while (lead < name.size() && std::isspace(static_cast<unsigned char>(name[lead])))
            ++lead;
        name.erase(0, lead);
        if (name.empty() || name[0] == ';' || name[0] == '#' || lower_ascii(name) != lower_ascii(key))
            continue;
        std::string value = line.substr(eq + 1);
        const std::size_t note = value.find_first_of(";#");
        if (note != std::string::npos)
            value.erase(note);
        while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back())))
            value.pop_back();
        lead = 0;
        while (lead < value.size() && std::isspace(static_cast<unsigned char>(value[lead])))
            ++lead;
        return value.substr(lead);
    }
    return {};
}

// VODKA's "Settings menu size" (menu_scale; LARP_MENU_SCALE) as a percent,
// read as VODKA reads it: "default" (100), 75 to 115, with or without %, or
// 0.75 to 1.15. 0: not one of these.
int menu_percent(const std::string& text)
{
    std::string t = lower_ascii(text);
    while (!t.empty() && std::isspace(static_cast<unsigned char>(t.back())))
        t.pop_back();
    std::size_t lead = 0;
    while (lead < t.size() && std::isspace(static_cast<unsigned char>(t[lead])))
        ++lead;
    t.erase(0, lead);
    if (t.empty())
        return 0;
    if (t == "default")
        return 100;
    const bool percent = t.back() == '%';
    if (percent)
        t.pop_back();
    while (!t.empty() && std::isspace(static_cast<unsigned char>(t.back())))
        t.pop_back();
    if (t.empty())
        return 0;
    char* end = nullptr;
    const double v = std::strtod(t.c_str(), &end);
    if (!end || *end != '\0' || !std::isfinite(v))
        return 0;
    if (!percent && v >= 75.0 && v <= 115.0)
        return static_cast<int>(std::lround(v));
    const double factor = percent ? v / 100.0 : v;
    if (factor >= 0.75 && factor <= 1.15)
        return static_cast<int>(std::lround(factor * 100.0));
    return 0;
}

// VODKA's settings (F10) on the screen (w x h pixels): their 1060 x 630
// panel fitted as VODKA fits it (to 1600 x 900, a margin of 12 there, their
// size in percent), in the middle.
constexpr float kVodkaPanelW = 1060.0f, kVodkaPanelH = 630.0f;
constexpr float kAroundDim = 0.35f;     // the page around them darkens: they have the keys, the mouse, the pad

Box vodka_settings_box(float w, float h, int percent)
{
    const auto width = static_cast<uint32_t>(std::max(0.0f, std::round(w)));
    const auto height = static_cast<uint32_t>(std::max(0.0f, std::round(h)));
    if (width == 0 || height == 0)
        return {};
    const float base = std::min(width / 1600.0f, height / 900.0f);
    const auto margin = static_cast<uint32_t>(std::round(12.0f * base));
    if (width <= 2 * margin || height <= 2 * margin)
        return {0.0, 0.0, static_cast<double>(width), static_cast<double>(height)};
    const float scale = std::min({base * (std::clamp(percent, 75, 115) / 100.0f),
                                  static_cast<float>(width - 2 * margin) / kVodkaPanelW,
                                  static_cast<float>(height - 2 * margin) / kVodkaPanelH});
    const auto pw = static_cast<uint32_t>(std::max(1.0f, std::round(kVodkaPanelW * scale)));
    const auto ph = static_cast<uint32_t>(std::max(1.0f, std::round(kVodkaPanelH * scale)));
    const uint32_t x = width > pw ? (width - pw) / 2 : 0;
    const uint32_t y = height > ph ? (height - ph) / 2 : 0;
    return {static_cast<double>(x), static_cast<double>(y), static_cast<double>(std::min(pw, width)),
            static_cast<double>(std::min(ph, height))};
}

// The screen (w x h) but `hole`: up to four boxes, above, below, left and
// right of it.
std::vector<Box> bands_around(const Box& hole, float w, float h)
{
    std::vector<Box> out;
    const double x0 = std::clamp(hole.x, 0.0, static_cast<double>(w));
    const double y0 = std::clamp(hole.y, 0.0, static_cast<double>(h));
    const double x1 = std::clamp(hole.x + hole.w, x0, static_cast<double>(w));
    const double y1 = std::clamp(hole.y + hole.h, y0, static_cast<double>(h));
    if (y0 > 0.0)
        out.push_back({0.0, 0.0, static_cast<double>(w), y0});
    if (y1 < h)
        out.push_back({0.0, y1, static_cast<double>(w), h - y1});
    if (x0 > 0.0 && y1 > y0)
        out.push_back({0.0, y0, x0, y1 - y0});
    if (x1 < w && y1 > y0)
        out.push_back({x1, y0, w - x1, y1 - y0});
    return out;
}

// ------------------------------------------ Call for a Race's icon (3.3.0) ----

// The tile's icon (size x size, RGBA): a pink rounded square with a
// chequered flag on a pole, as Street Scene's races are shown.
std::vector<uint8_t> race_icon(uint32_t size)
{
    std::vector<uint8_t> rgba(static_cast<std::size_t>(size) * size * 4u, 0);
    const double u = size / 128.0;   // drawn on a 128 grid
    for (uint32_t y = 0; y < size; ++y) {
        for (uint32_t x = 0; x < size; ++x) {
            // 4 x 4 samples a pixel
            double a = 0.0, r = 0.0, g = 0.0, b = 0.0;
            for (int sy = 0; sy < 4; ++sy) {
                for (int sx = 0; sx < 4; ++sx) {
                    const double px = (x + (sx + 0.5) / 4.0) / u, py = (y + (sy + 0.5) / 4.0) / u;
                    // the rounded square: 2..126, corners of 22
                    const double cx = std::clamp(px, 24.0, 104.0), cy = std::clamp(py, 24.0, 104.0);
                    const double d = std::hypot(px - cx, py - cy) - 22.0;
                    if (d > 0.0)
                        continue;
                    double cr = 250, cg = 70, cb = 140;
                    const bool pole = px >= 24.0 && px < 28.5 && py >= 26.0 && py < 108.0;
                    const bool flag = px >= 30.0 && px < 102.0 && py >= 30.0 && py < 90.0;
                    if (pole) {
                        cr = 20, cg = 20, cb = 28;
                    } else if (flag) {
                        const int col = static_cast<int>((px - 30.0) / 12.0), row = static_cast<int>((py - 30.0) / 12.0);
                        if ((col + row) % 2 == 0)
                            cr = 255, cg = 255, cb = 255;
                        else
                            cr = 20, cg = 20, cb = 28;
                    }
                    a += 1.0;
                    r += cr;
                    g += cg;
                    b += cb;
                }
            }
            uint8_t* p = &rgba[(static_cast<std::size_t>(y) * size + x) * 4u];
            if (a > 0.0) {
                p[0] = static_cast<uint8_t>(std::lround(r / a));
                p[1] = static_cast<uint8_t>(std::lround(g / a));
                p[2] = static_cast<uint8_t>(std::lround(b / a));
                p[3] = static_cast<uint8_t>(std::lround(a / 16.0 * 255.0));
            }
        }
    }
    return rgba;
}
namespace {
// ----------------------------------------- the page in a picture (3.4.0) ----
// The page drawn by the processor into a picture in memory: the start
// menu's (Start Menu hands Manage Mods its picture before the game has
// loaded, when there is no VISE overlay to draw with) and the offline
// test's. Text by GDI.

// A picture's pixels: rows of four bytes a pixel, top down, `stride` bytes
// from a row to the next. Red and blue where `ri` and `bi` say (RGBA: 0 and
// 2; BGRA: 2 and 0), green second; the fourth byte is left as it is.
struct PixelCanvas {
    uint8_t* px = nullptr;
    int w = 0, h = 0;
    std::ptrdiff_t stride = 0;
    int ri = 0, bi = 2;
    std::vector<Box> clips;

    PixelCanvas() = default;
    PixelCanvas(uint8_t* pixels, int width, int height, std::ptrdiff_t row_bytes, bool bgra)
        : px(pixels), w(width), h(height), stride(row_bytes), ri(bgra ? 2 : 0), bi(bgra ? 0 : 2)
    {
    }
    PixelCanvas(const PixelCanvas&) = delete;
    PixelCanvas& operator=(const PixelCanvas&) = delete;

    Box clip() const
    {
        Box c{0, 0, static_cast<double>(w), static_cast<double>(h)};
        for (const Box& b : clips) {
            const double x0 = std::max(c.x, b.x), y0 = std::max(c.y, b.y);
            const double x1 = std::min(c.x + c.w, b.x + b.w), y1 = std::min(c.y + c.h, b.y + b.h);
            c = {x0, y0, std::max(0.0, x1 - x0), std::max(0.0, y1 - y0)};
        }
        return c;
    }
    void blend(int x, int y, float r, float g, float b, float a)
    {
        if (!px || x < 0 || y < 0 || x >= w || y >= h || a <= 0.0f)
            return;
        a = std::min(a, 1.0f);
        uint8_t* p = px + static_cast<std::ptrdiff_t>(y) * stride + static_cast<std::ptrdiff_t>(x) * 4;
        const auto mix = [a](uint8_t& to, float c) {
            to = static_cast<uint8_t>(std::clamp(to * (1.0f - a) + c * 255.0f * a + 0.5f, 0.0f, 255.0f));
        };
        mix(p[ri], r);
        mix(p[1], g);
        mix(p[bi], b);
    }
    template <typename Fn>
    void each(const Box& b, float rounding, Fn fn)
    {
        const Box c = clip();
        const int x0 = static_cast<int>(std::ceil(std::max(b.x, c.x) - 0.5));
        const int y0 = static_cast<int>(std::ceil(std::max(b.y, c.y) - 0.5));
        const int x1 = static_cast<int>(std::floor(std::min(b.x + b.w, c.x + c.w) - 0.5));
        const int y1 = static_cast<int>(std::floor(std::min(b.y + b.h, c.y + c.h) - 0.5));
        const double r = std::min<double>({rounding, b.w / 2.0, b.h / 2.0});
        for (int y = y0; y <= y1; ++y) {
            for (int x = x0; x <= x1; ++x) {
                const double px_ = x + 0.5, py = y + 0.5;
                if (r > 0.0) {
                    const double cx = std::clamp(px_, b.x + r, b.x + b.w - r);
                    const double cy = std::clamp(py, b.y + r, b.y + b.h - r);
                    if ((px_ - cx) * (px_ - cx) + (py - cy) * (py - cy) > r * r)
                        continue;
                }
                fn(x, y);
            }
        }
    }
    void fill(const Box& b, Rgba c, float rounding)
    {
        if (rounding > 0.0f) {
            each(b, rounding, [&](int x, int y) { blend(x, y, c.r, c.g, c.b, c.a); });
            return;
        }
        // A square box (3.5.0: the start menu's big dark boxes), row by row:
        // the pixels each() takes, the same sums blend() makes.
        if (!px || c.a <= 0.0f)
            return;
        const Box k = clip();
        const int x0 = std::max(0, static_cast<int>(std::ceil(std::max(b.x, k.x) - 0.5)));
        const int y0 = std::max(0, static_cast<int>(std::ceil(std::max(b.y, k.y) - 0.5)));
        const int x1 = std::min(w - 1, static_cast<int>(std::floor(std::min(b.x + b.w, k.x + k.w) - 0.5)));
        const int y1 = std::min(h - 1, static_cast<int>(std::floor(std::min(b.y + b.h, k.y + k.h) - 0.5)));
        const float a = std::min(c.a, 1.0f), keep = 1.0f - a;
        const float add_r = c.r * 255.0f * a, add_g = c.g * 255.0f * a, add_b = c.b * 255.0f * a;
        for (int y = y0; y <= y1; ++y) {
            uint8_t* p = px + static_cast<std::ptrdiff_t>(y) * stride + static_cast<std::ptrdiff_t>(x0) * 4;
            for (int x = x0; x <= x1; ++x, p += 4) {
                p[ri] = static_cast<uint8_t>(std::clamp(p[ri] * keep + add_r + 0.5f, 0.0f, 255.0f));
                p[1] = static_cast<uint8_t>(std::clamp(p[1] * keep + add_g + 0.5f, 0.0f, 255.0f));
                p[bi] = static_cast<uint8_t>(std::clamp(p[bi] * keep + add_b + 0.5f, 0.0f, 255.0f));
            }
        }
    }
    // From `left` at the box's left edge to `right` at its right one.
    void fade(const Box& b, Rgba left, Rgba right)
    {
        if (b.w <= 0.0)
            return;
        each(b, 0.0f, [&](int x, int y) {
            const float t = std::clamp(static_cast<float>((x + 0.5 - b.x) / b.w), 0.0f, 1.0f);
            blend(x, y, left.r + (right.r - left.r) * t, left.g + (right.g - left.g) * t,
                  left.b + (right.b - left.b) * t, left.a + (right.a - left.a) * t);
        });
    }
    void outline(const Box& b, Rgba c, float rounding, float t)
    {
        // Between the box grown by half the line and the box shrunk by it.
        const Box outer{b.x - t / 2, b.y - t / 2, b.w + t, b.h + t};
        const Box inner{b.x + t / 2, b.y + t / 2, b.w - t, b.h - t};
        const double ri_ = std::max(0.0, std::min<double>({rounding - t / 2.0, inner.w / 2.0, inner.h / 2.0}));
        each(outer, rounding + t / 2, [&](int x, int y) {
            const double px_ = x + 0.5, py = y + 0.5;
            if (inner.w > 0 && inner.h > 0 && px_ > inner.x && px_ < inner.x + inner.w && py > inner.y &&
                py < inner.y + inner.h) {
                const double cx = std::clamp(px_, inner.x + ri_, inner.x + inner.w - ri_);
                const double cy = std::clamp(py, inner.y + ri_, inner.y + inner.h - ri_);
                if ((px_ - cx) * (px_ - cx) + (py - cy) * (py - cy) <= ri_ * ri_)
                    return;
            }
            blend(x, y, c.r, c.g, c.b, c.a);
        });
    }
    // A small RGBA picture stretched over the box, read between its pixels
    // (with its see-through parts when `see_through`).
    void picture(const Box& b, const std::vector<uint8_t>& src, int sw, int sh, bool see_through = false)
    {
        each(b, 0.0f, [&](int x, int y) {
            const double u = (x + 0.5 - b.x) / b.w * sw - 0.5, v = (y + 0.5 - b.y) / b.h * sh - 0.5;
            const int x0 = std::clamp(static_cast<int>(std::floor(u)), 0, sw - 1), x1 = std::min(x0 + 1, sw - 1);
            const int y0 = std::clamp(static_cast<int>(std::floor(v)), 0, sh - 1), y1 = std::min(y0 + 1, sh - 1);
            const double fx = std::clamp(u - std::floor(u), 0.0, 1.0), fy = std::clamp(v - std::floor(v), 0.0, 1.0);
            float c[4];
            for (int i = 0; i < 4; ++i) {
                const auto at = [&](int xx, int yy) { return src[(static_cast<std::size_t>(yy) * sw + xx) * 4u + i]; };
                const double top = at(x0, y0) * (1 - fx) + at(x1, y0) * fx;
                const double bottom = at(x0, y1) * (1 - fx) + at(x1, y1) * fx;
                c[i] = static_cast<float>((top * (1 - fy) + bottom * fy) / 255.0);
            }
            blend(x, y, c[0], c[1], c[2], see_through ? c[3] : 1.0f);
        });
    }
};

// Text by GDI. The game's look: Segoe UI sized as VISE's overlay (ImGui)
// sizes it (the whole line's height). The start menu's: Bahnschrift, Start
// Menu's own (Segoe UI when Windows hasn't it), fitted to Segoe UI's capitals
// (the page places words by them: 0.526 of the size high, their top 0.285 of
// it below the text's top).
struct GdiText {
    HDC dc = CreateCompatibleDC(nullptr);
    struct Font {
        bool start;
        int size;            // the size asked, in 1/64 pixels
        int32_t weight;
        HFONT font;
        double shift;        // how far below the text's top GDI's line starts, in pixels
    };
    std::vector<Font> fonts;
    // The start look's faces (regular, semibold, bold): their line height
    // for a size, and where their capitals' top is, measured once.
    struct Fit {
        bool tried = false;
        bool found = false;  // Bahnschrift is there
        double height = 1.0; // the line's height (GDI's) for a size of 1
        double top = 0.0;    // the capitals' top below the line's top, for a size of 1
    };
    Fit fits[3];
    // The picture the words are drawn into first (white on black), kept.
    HBITMAP bitmap = nullptr;
    void* bits = nullptr;
    int bw = 0, bh = 0;

    GdiText() = default;
    GdiText(const GdiText&) = delete;
    GdiText& operator=(const GdiText&) = delete;
    ~GdiText()
    {
        for (const Font& f : fonts)
            DeleteObject(f.font);
        if (bitmap)
            DeleteObject(bitmap);
        DeleteDC(dc);
    }

    static int face_index(int32_t weight)
    {
        return weight == VISE_TEXT_WEIGHT_BOLD ? 2 : weight == VISE_TEXT_WEIGHT_SEMIBOLD ? 1 : 0;
    }
    static HFONT make(int height, int32_t weight, bool start)
    {
        const int i = face_index(weight);
        const wchar_t* face = start ? (i == 1 ? L"Bahnschrift SemiBold" : L"Bahnschrift") : L"Segoe UI";
        const int w = i == 2 ? FW_BOLD : i == 1 ? FW_SEMIBOLD : FW_NORMAL;
        return CreateFontW(height, 0, 0, 0, w, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                           CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, face);
    }
    // Measures Bahnschrift's face for `weight` (once).
    const Fit& fit(int32_t weight)
    {
        Fit& f = fits[face_index(weight)];
        if (f.tried)
            return f;
        f.tried = true;
        constexpr int kRef = 1000;
        HFONT font = make(kRef, weight, true);
        if (!font)
            return f;
        HGDIOBJ old = SelectObject(dc, font);
        wchar_t name[LF_FACESIZE] = {};
        GetTextFaceW(dc, LF_FACESIZE, name);
        TEXTMETRICW tm{};
        GLYPHMETRICS gm{};
        const MAT2 one{{0, 1}, {0, 0}, {0, 0}, {0, 1}};
        if (_wcsnicmp(name, L"Bahnschrift", 11) == 0 && GetTextMetricsW(dc, &tm) &&
            GetGlyphOutlineW(dc, L'H', GGO_METRICS, &gm, 0, nullptr, &one) != GDI_ERROR && gm.gmptGlyphOrigin.y > 0) {
            // Capitals 0.526 of the size high: the line's height for a size of 1.
            const double cap = gm.gmptGlyphOrigin.y / static_cast<double>(kRef);   // for a line 1 high
            f.height = 0.526 / cap;
            f.top = (tm.tmAscent - gm.gmptGlyphOrigin.y) / static_cast<double>(kRef) * f.height;
            f.found = true;
        }
        SelectObject(dc, old);
        DeleteObject(font);
        return f;
    }
    // The font for a size and weight, and how far below the text's top its
    // line starts.
    const Font* font(float size, int32_t weight, bool start)
    {
        if (start && !fit(weight).found)
            start = false;   // no Bahnschrift: Segoe UI, as the game's look
        const int key = static_cast<int>(std::lround(size * 64.0f));
        for (const Font& f : fonts) {
            if (f.start == start && f.size == key && f.weight == weight)
                return &f;
        }
        int height = static_cast<int>(std::lround(size));
        double shift = 0.0;
        if (start) {
            const Fit& t = fit(weight);
            height = std::max(1, static_cast<int>(std::lround(size * t.height)));
            shift = 0.285 * size - t.top * size;
        }
        HFONT made = make(std::max(1, height), weight, start);
        if (!made)
            return nullptr;
        if (fonts.size() >= 48) {   // a few sizes are used; never many
            DeleteObject(fonts.front().font);
            fonts.erase(fonts.begin());
        }
        fonts.push_back({start, key, weight, made, shift});
        return &fonts.back();
    }
    void measure(const std::string& s, float size, int32_t weight, float& w, float& h, bool start = false)
    {
        w = 0.0f;
        h = size;
        const Font* f = font(size, weight, start);
        if (!f)
            return;
        HGDIOBJ old = SelectObject(dc, f->font);
        const std::wstring text = from_utf8(s);
        SIZE extent{};
        GetTextExtentPoint32W(dc, text.c_str(), static_cast<int>(text.size()), &extent);
        SelectObject(dc, old);
        w = static_cast<float>(extent.cx);
        if (!start)
            h = static_cast<float>(extent.cy);
    }
    void draw(PixelCanvas& canvas, double x, double y, const std::string& s, float size, int32_t weight, Rgba c,
              bool start = false)
    {
        const Font* f = font(size, weight, start);
        if (!f || s.empty())
            return;
        HGDIOBJ old_font = SelectObject(dc, f->font);
        const std::wstring text = from_utf8(s);
        SIZE extent{};
        GetTextExtentPoint32W(dc, text.c_str(), static_cast<int>(text.size()), &extent);
        const int w = static_cast<int>(extent.cx) + 4, h = static_cast<int>(extent.cy) + 4;
        if (w > bw || h > bh) {
            if (bitmap)
                DeleteObject(bitmap);
            bw = std::max(w, bw);
            bh = std::max(h, bh);
            BITMAPINFO info{};
            info.bmiHeader.biSize = sizeof info.bmiHeader;
            info.bmiHeader.biWidth = bw;
            info.bmiHeader.biHeight = -bh;
            info.bmiHeader.biPlanes = 1;
            info.bmiHeader.biBitCount = 32;
            bits = nullptr;
            bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
            if (!bitmap) {
                bw = bh = 0;
                SelectObject(dc, old_font);
                return;
            }
        }
        HGDIOBJ old_bitmap = SelectObject(dc, bitmap);
        auto* px = static_cast<uint8_t*>(bits);
        for (int j = 0; j < h; ++j)
            std::memset(px + static_cast<std::size_t>(j) * bw * 4u, 0, static_cast<std::size_t>(w) * 4u);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        TextOutW(dc, 0, 0, text.c_str(), static_cast<int>(text.size()));
        GdiFlush();
        const Box clip = canvas.clip();
        const double top = y + f->shift;
        for (int j = 0; j < h; ++j) {
            for (int i = 0; i < w; ++i) {
                const int cx = static_cast<int>(std::lround(x)) + i, cy = static_cast<int>(std::lround(top)) + j;
                if (cx + 0.5 < clip.x || cx + 0.5 > clip.x + clip.w || cy + 0.5 < clip.y || cy + 0.5 > clip.y + clip.h)
                    continue;
                const float cover = px[(static_cast<std::size_t>(j) * bw + i) * 4u + 1] / 255.0f;
                if (cover > 0.0f)
                    canvas.blend(cx, cy, c.r, c.g, c.b, c.a * cover);
            }
        }
        SelectObject(dc, old_bitmap);
        SelectObject(dc, old_font);
    }
};

// A painter drawing into `canvas` with `text`'s words: the game's look over
// its backdrop and palms (`backdrop`), or (`start_look`) the start menu's
// over what the picture holds already.
Painter cpu_painter(PixelCanvas& canvas, GdiText& text, bool backdrop, bool start_look)
{
    Painter paint;
    paint.start_look = start_look;
    paint.fill = [&canvas](const Box& b, Rgba c, float r) { canvas.fill(b, c, r); };
    paint.outline = [&canvas](const Box& b, Rgba c, float r, float t) { canvas.outline(b, c, r, t); };
    paint.text = [&canvas, &text, start_look](double x, double y, const std::string& s, float size, int32_t weight,
                                              Rgba c) { text.draw(canvas, x, y, s, size, weight, c, start_look); };
    paint.measure = [&text, start_look](const std::string& s, float size, int32_t weight, float& w, float& h) {
        text.measure(s, size, weight, w, h, start_look);
    };
    paint.backdrop = [&canvas, backdrop](const Box& b) {
        if (!backdrop)
            return false;
        static const auto pixels = make_backdrop(128, 72);
        canvas.picture(b, pixels, 128, 72);
        return true;
    };
    paint.palms = [&canvas, backdrop](const Box& b) {
        if (!backdrop)
            return false;
        static const auto pixels = make_palms();
        canvas.picture(b, pixels, static_cast<int>(kPalmW), static_cast<int>(kPalmH), true);
        return true;
    };
    // The start menu's highlight fades smoothly (the game's look keeps its
    // strips, as VISE before 0.9 draws them).
    if (start_look)
        paint.fade = [&canvas](const Box& b, Rgba l, Rgba r) { canvas.fade(b, l, r); };
    return paint;
}
// ------------------------------------------- from the start menu (3.4.0) ----
// The page opened from the start menu before the game has loaded (Start
// Menu's Manage Mods row). Start Menu hands over the keys, the mouse and the
// pad as its window takes them, and a picture to draw the page into, over its
// sunset. Keys as in the game, but Menu (Esc, Start) is Back: it asks first,
// as Back does. The way out goes back to that menu.

// What Start Menu hands over (ManageModsStartInput's kinds).
enum StartInput {
    kStartKeyDown = 1,   // a: the key (a virtual key), b: Shift 1, Ctrl 2, Alt 4, c: 1 a repeat
    kStartKeyUp,         // a: the key
    kStartMove,          // the mouse moved: a, b where to, in the picture's pixels
    kStartButtonDown,    // a mouse button: a, b where; c: 0 the left, 1 the right
    kStartButtonUp,
    kStartWheel,         // a: notches turned (away from the user: more than 0), b, c where
    kStartPad            // the pad, every 16 to 30 ms: a its buttons, b and c its left stick (x, y)
};

struct StartMenuPage {
    Page page;
    Env env;
    std::vector<std::pair<uint32_t, Act>> keys;
    PageLayout layout;              // where the page's parts were drawn last: the mouse finds them there
    bool own_backdrop = false;      // the game's look over its own backdrop (Open's flag 1); else the start menu's
    // The pad: its buttons last time (the left stick as the D-pad), the
    // direction held and when it repeats.
    bool pad_seen = false;
    WORD pad_prev = 0;
    int pad_held = -1;
    double pad_next = 0.0;
    // The keys seen going down since the page opened: a key held as it
    // opened (Enter, which picked the row) repeats in, and counts once let go.
    std::vector<uint32_t> down;
    // The mouse: where it was last, in the picture's pixels.
    bool mouse_seen = false;
    double mouse_x = 0.0, mouse_y = 0.0;
    // For the log: what the page said last, and the settings shown.
    std::string said;
    int mode_said = kList;
    int mod_said = -1;
    GdiText text;
};

// VODKA's keys as in the game's pause menu, with Menu as Back.
std::vector<std::pair<uint32_t, Act>> start_keys(const std::vector<Control>& controls)
{
    auto keys = menu_keys(controls);
    for (auto& k : keys) {
        if (k.second == kClose)
            k.second = kBack;
    }
    return keys;
}

void start_page_open(StartMenuPage& s, std::vector<ModRow> mods, const std::wstring& root, Env env, bool own_backdrop,
                     bool hints = true)
{
    s.page = Page{};
    s.page.start = true;
    s.page.hints = hints;
    s.page.mods = std::move(mods);
    s.page.root = root;
    s.page.layouts = env.layouts;
    s.keys = start_keys(env.controls);
    s.page.back_key = back_key_name(s.keys);
    s.page.alt_key = alt_key_name(s.keys, s.page.layouts);
    s.env = std::move(env);
    s.own_backdrop = own_backdrop;
}

// The pad's buttons with the left stick tilted as the D-pad (as the game's
// pause menu takes it).
WORD start_pad_buttons(int buttons, int lx, int ly)
{
    WORD b = static_cast<WORD>(buttons & 0xffff);
    constexpr int tilt = 22000;
    if (ly > tilt)
        b |= XINPUT_GAMEPAD_DPAD_UP;
    if (ly < -tilt)
        b |= XINPUT_GAMEPAD_DPAD_DOWN;
    if (lx < -tilt)
        b |= XINPUT_GAMEPAD_DPAD_LEFT;
    if (lx > tilt)
        b |= XINPUT_GAMEPAD_DPAD_RIGHT;
    return b;
}

int pad_direction(WORD buttons)
{
    if (buttons & XINPUT_GAMEPAD_DPAD_UP)
        return kUp;
    if (buttons & XINPUT_GAMEPAD_DPAD_DOWN)
        return kDown;
    if (buttons & XINPUT_GAMEPAD_DPAD_LEFT)
        return kLeft;
    if (buttons & XINPUT_GAMEPAD_DPAD_RIGHT)
        return kRight;
    return -1;
}

// What the mouse changes on the page: when it differs, the picture does.
auto start_mouse_marks(const Page& p)
{
    return std::make_tuple(p.mod, p.mode, p.row, p.on_buttons, p.button, p.mod_top, p.row_top, p.bar_hover,
                           p.tab_hover, p.drag, p.pad, p.status, p.close);
}

// After an input: what the page said and the settings shown or closed go to
// the log.
void start_tell(StartMenuPage& s)
{
    Page& page = s.page;
    if (page.mode != s.mode_said || (page.mode == kWindow && page.mod != s.mod_said)) {
        if (page.mode == kWindow && !page.mods.empty())
            s.env.log("settings shown: " + page.mods[static_cast<std::size_t>(page.mod)].name);
        else if (s.mode_said == kWindow)
            s.env.log("settings closed: the info again");
        s.mode_said = page.mode;
        s.mod_said = page.mod;
    }
    if (page.status != s.said) {
        s.said = page.status;
        if (!s.said.empty())
            s.env.log("page says: " + s.said);
    }
}

// One of Start Menu's inputs (a StartInput). 1: the page changed (draw it
// again); 0: it didn't.
int start_input(StartMenuPage& s, int kind, int a, int b, int c, double now)
{
    Page& page = s.page;
    if (page.close)
        return 0;
    const auto before = start_mouse_marks(page);
    bool acted = false;
    switch (kind) {
    case kStartKeyDown: {
        const uint32_t vk = plain_vk(static_cast<uint32_t>(a));
        const bool repeat = c != 0;
        const bool seen = std::find(s.down.begin(), s.down.end(), vk) != s.down.end();
        if (repeat && !seen)
            break;   // held as the page opened
        if (!seen)
            s.down.push_back(vk);
        page.pad = false;   // the keyboard is what is used now
        const auto key = std::find_if(s.keys.begin(), s.keys.end(), [&](const auto& k) { return k.first == vk; });
        if (page.capture) {
            // Back (Esc, Backspace, B's key) cancels; any other key is the new one.
            if (repeat)
                break;
            if (key != s.keys.end() && key->second == kBack)
                page_act(page, kBack, s.env, now);
            else
                page_key(page, static_cast<uint32_t>(a), static_cast<uint32_t>(b), s.env);
            acted = true;
            break;
        }
        if (b & (VISE_KEY_MOD_CTRL | VISE_KEY_MOD_ALT))
            break;
        if (key == s.keys.end())
            break;
        if (repeat && !repeats(page, key->second))
            break;
        page.repeats = repeat ? page.repeats + 1 : 0;
        page_act(page, key->second, s.env, now);
        acted = true;
        break;
    }
    case kStartKeyUp: {
        const uint32_t vk = plain_vk(static_cast<uint32_t>(a));
        s.down.erase(std::remove(s.down.begin(), s.down.end(), vk), s.down.end());
        break;
    }
    case kStartMove: {
        const double x = a, y = b;
        const bool moved = std::fabs(x - s.mouse_x) >= 1.0 || std::fabs(y - s.mouse_y) >= 1.0;
        if (s.mouse_seen && (std::fabs(x - s.mouse_x) >= 3.0 || std::fabs(y - s.mouse_y) >= 3.0))
            page.pad = false;   // the mouse is what is used now
        if (page.drag != kNoBar) {
            if (moved)
                page_drag(page, s.layout, y);
        } else if (s.mouse_seen && moved) {
            page_hover(page, s.layout, x, y);
        }
        s.mouse_x = x;
        s.mouse_y = y;
        s.mouse_seen = true;
        break;
    }
    case kStartButtonDown: {
        page.pad = false;
        s.mouse_x = a;
        s.mouse_y = b;
        s.mouse_seen = true;
        page_click(page, s.layout, a, b, c != 0, s.env, now);
        acted = true;
        break;
    }
    case kStartButtonUp:
        if (c == 0)
            page.drag = kNoBar;   // let go of a scrollbar
        break;
    case kStartWheel:
        if (a != 0)
            page_wheel(page, s.layout, a, true, b, c);
        break;
    case kStartPad: {
        const WORD buttons = start_pad_buttons(a, b, c);
        if (!s.pad_seen) {
            // Held as the page opened (A, which picked the row) counts once let go.
            s.pad_seen = true;
            s.pad_prev = buttons;
            s.pad_held = pad_direction(buttons);
            if (buttons & XINPUT_GAMEPAD_A)
                page.pad = true;
            break;
        }
        const WORD pressed = static_cast<WORD>(buttons & ~s.pad_prev);
        s.pad_prev = buttons;
        if (pressed)
            page.pad = true;   // the pad is what is used now
        const int dir = pad_direction(buttons);
        if (dir != s.pad_held) {
            s.pad_held = dir;
            if (dir >= 0) {
                page.repeats = 0;
                page_act(page, static_cast<Act>(dir), s.env, now);
                s.pad_next = now + 0.40;
                acted = true;
            }
        } else if (dir >= 0 && repeats(page, static_cast<Act>(dir)) && now >= s.pad_next) {
            ++page.repeats;
            page_act(page, static_cast<Act>(dir), s.env, now);
            s.pad_next = now + 0.09;
            acted = true;
        }
        const struct {
            WORD button;
            Act act;
        } presses[] = {{XINPUT_GAMEPAD_A, kAccept},
                       {XINPUT_GAMEPAD_B, kBack},
                       {XINPUT_GAMEPAD_X, kExtra},
                       {XINPUT_GAMEPAD_Y, kAlt},
                       {XINPUT_GAMEPAD_START, kBack}};
        for (const auto& press : presses) {
            if ((pressed & press.button) && !page.close) {
                page_act(page, press.act, s.env, now);
                acted = true;
            }
        }
        break;
    }
    default:
        break;
    }
    start_tell(s);
    return acted || start_mouse_marks(page) != before ? 1 : 0;
}

// Draws the page into Start Menu's picture (BGRA, top down). False: no picture.
bool start_draw(StartMenuPage& s, uint8_t* bgra, int w, int h, int stride, double now)
{
    if (!bgra || w <= 0 || h <= 0 || stride < w * 4)
        return false;
    PixelCanvas canvas(bgra, w, h, stride, true);
    const Painter paint = cpu_painter(canvas, s.text, s.own_backdrop, !s.own_backdrop);
    s.layout = draw_page(paint, static_cast<float>(w), static_cast<float>(h), s.page, now);
    return true;
}

// 0: open; 1: closed (Ok, Cancel, or no changes); 2: closed by Save &
// Restart (saved, and the restart helper waits for the game to end).
int start_state(const StartMenuPage& s)
{
    return !s.page.close ? 0 : s.page.restart ? 2 : 1;
}

// Start Menu lets the page go: changes not saved yet are dropped (as Cancel).
void start_drop(StartMenuPage& s)
{
    if (!s.page.close && any_changes(s.page)) {
        s.env.log("the start menu closed the page: " + changes_words(s.page) + " Dropped.");
        drop_changes(s.page, s.env);
    }
    s.page.close = true;
}
} // namespace

#ifndef MODSETTINGS_TEST

namespace {

// ------------------------------------------------------------ plugin ----

// VISE's UI drawing table for plugins (vise_core_get_ui_bridge; the same
// layout as PhoneWallpaper's): only its canvases are used here, for the
// backdrop. Its calls belong on VISE's overlay thread, in a HUD callback.
struct UiBridge {
    uint32_t size = sizeof(UiBridge);
    void* ctx = nullptr;
    int(VISE_CALL* begin_window)(void*, const char*, float, float, float, float, uint32_t) = nullptr;
    void(VISE_CALL* end_window)(void*) = nullptr;
    void(VISE_CALL* text)(void*, const char*) = nullptr;
    int(VISE_CALL* button)(void*, const char*) = nullptr;
    int(VISE_CALL* checkbox)(void*, const char*, int*) = nullptr;
    int(VISE_CALL* slider_float)(void*, const char*, float*, float, float) = nullptr;
    int(VISE_CALL* slider_int)(void*, const char*, int*, int, int) = nullptr;
    void(VISE_CALL* separator)(void*) = nullptr;
    void(VISE_CALL* same_line)(void*) = nullptr;
    void(VISE_CALL* push_style_color)(void*, uint32_t, float, float, float, float) = nullptr;
    void(VISE_CALL* pop_style_color)(void*, int) = nullptr;
    void(VISE_CALL* draw_rect)(void*, float, float, float, float, float, float, float, float, float) = nullptr;
    void(VISE_CALL* draw_text)(void*, float, float, const char*, float, float, float, float) = nullptr;
    void(VISE_CALL* draw_line)(void*, float, float, float, float, float, float, float, float, float) = nullptr;
    int(VISE_CALL* draw_image)(void*, const char*, float, float, float, float, float, float, float, float) = nullptr;
    uint32_t(VISE_CALL* load_font)(void*, const char*, float) = nullptr;
    int(VISE_CALL* push_font)(void*, uint32_t) = nullptr;
    void(VISE_CALL* pop_font)(void*) = nullptr;
    void(VISE_CALL* measure_text)(void*, const char*, uint32_t, float*, float*) = nullptr;
    void(VISE_CALL* draw_text_ex)(void*, float, float, const char*, float, float, float, float, uint32_t) = nullptr;
    uint32_t(VISE_CALL* create_canvas)(void*, uint32_t, uint32_t) = nullptr;
    int(VISE_CALL* update_canvas)(void*, uint32_t, const uint8_t*, std::size_t, uint32_t) = nullptr;
    int(VISE_CALL* draw_canvas)(void*, uint32_t, float, float, float, float, float, float, float, float) = nullptr;
    void(VISE_CALL* destroy_canvas)(void*, uint32_t) = nullptr;
    void(VISE_CALL* get_viewport_size)(void*, float*, float*) = nullptr;
    void(VISE_CALL* push_clip_rect)(void*, float, float, float, float) = nullptr;
    void(VISE_CALL* pop_clip_rect)(void*) = nullptr;
    void(VISE_CALL* draw_rect_outline)(void*, float, float, float, float, float, float, float, float, float,
                                       float) = nullptr;
};

using GetUiBridge = int(VISE_CALL*)(void* out_bridge, uint32_t bridge_size);

constexpr uint32_t kBackdropW = 128, kBackdropH = 72;

// A pad, through XInput (System32's, by its full path: the game's folder has
// an xinput1_4.dll of its own, VODKA's).
struct Pad {
    bool tried = false;
    DWORD(WINAPI* get)(DWORD, XINPUT_STATE*) = nullptr;
    bool connected[XUSER_MAX_COUNT] = {};
    double next_probe[XUSER_MAX_COUNT] = {};
    WORD prev = 0;              // the buttons last frame
    int held = -1;              // the direction held (an Act), -1: none
    double next_repeat = 0.0;
};

struct KeyEvent {
    uint32_t vk = 0;
    bool down = false;
    bool repeat = false;
    uint32_t held = 0;   // Shift, Ctrl and Alt held with it (VISE_KEY_MOD_*)
};

struct Plugin {
    const vise_host_api_v1* host = nullptr;
    vise_handle_t entry{};
    vise_handle_t key_handle{};
    vise_handle_t hud_handle{};
    vise_handle_t tick_handle{};
    std::atomic<bool> have_entry{false};    // set by the first script tick (or at load without one)
    std::atomic<bool> row_pending{false};   // the row waits for the first script tick
    bool have_key = false;
    bool have_hud = false;
    bool have_tick = false;
    std::wstring root;                  // the mods folder
    std::wstring runner;                // VODKA's folder, with bindings.ini
    std::wstring self;                  // this plugin's file
    // The settings files the page changed this run, a copy of each kept from
    // before (Undo changes): over every opening of the page.
    std::shared_ptr<std::vector<std::wstring>> backed_up = std::make_shared<std::vector<std::wstring>>();
    // The mods the page turned on or off this run (Env::turned), over every opening.
    std::shared_ptr<std::vector<std::wstring>> turned = std::make_shared<std::vector<std::wstring>>();
    // The other files of the mods it turned off (Env::off), over every
    // opening, and when the script tick next looks whether one is back.
    std::shared_ptr<OffFiles> off = std::make_shared<OffFiles>();
    double off_check = 0.0;
    UiBridge bridge;
    bool have_bridge = false;

    // From on_select until the pause menu has its commands back.
    std::atomic<bool> consuming{false};

    // The game's frame count stands still while the pause menu is up. The
    // script tick watches it while the page is up: when it moves on, the game
    // closed its pause menu behind the page (its Menu button) and the page
    // closes too.
    std::atomic<bool> watching{false};
    std::atomic<uint32_t> openings{0};  // the tick takes a new starting frame each opening
    std::atomic<uint32_t> ran{0};       // frames the game went on with the page up (0: none)
    // The script tick's own:
    uint32_t tick_opening = 0;
    bool tick_have_start = false;
    uint32_t tick_start = 0;
    bool tick_failed = false;
    uint32_t tick_frame = 0;            // the frame count at the last tick
    bool tick_have_frame = false;

    // When the script tick last saw the frame count move (seconds(); 0: not
    // yet). It stands still in the pause menu; a pick of the row while it
    // moves is not one (the top of this file says why) and goes on to the game.
    std::atomic<double> frame_moved_at{0.0};
    std::atomic<bool> told_passed{false};   // that is logged once

    std::mutex mutex;
    // Under mutex:
    bool open = false;                  // the page is up
    bool closing = false;               // closed; the pause menu gets its commands once the keys are let go
    double let_go_at = 0.0;             // when they were (closing)
    std::string said;                   // the page's last message, as logged
    Page page;
    Env env;                            // the keyboard's layouts and VODKA's keys as the page opened
    std::vector<std::pair<uint32_t, Act>> keys;   // the keys that work the page
    std::vector<KeyEvent> events;       // from the key callback, for the overlay thread
    std::vector<uint32_t> wait_up;      // keys held when the page opened: no presses until let go
    Pad pad;
    std::vector<Pending> pending;       // what the page changed and didn't save when it last closed (Menu)
    PageLayout layout;                  // where the page's parts were drawn last: the mouse finds them there
    bool mouse_left = false;            // the mouse's buttons last frame
    bool mouse_right = false;
    bool mouse_seen = false;            // where the cursor was last frame, in the overlay's pixels
    double mouse_x = 0.0, mouse_y = 0.0;
    int wheel_rest = 0;                 // the wheel turned less than a notch so far (a fine wheel, a touchpad)
    bool wheel_tried = false;           // the wheel's hook was tried, this time the page is up
    int wheel_seen = 0;                 // notches the wheel turned while the page was up (for the log)
    bool vodka_open = false;            // VODKA's settings (F10) were open last frame: the page took no input
    uint32_t canvas = 0;                // the backdrop
    bool canvas_tried = false;

    // Save & Quit (3.2.0): its row, its popup and the save it waits for.
    vise_handle_t quit_entry{};
    std::atomic<bool> have_quit_entry{false};
    std::atomic<bool> quit_consuming{false};    // the pause menu's commands go to its popup
    std::atomic<bool> quit_closed{false};       // the game was told to close
    std::mutex quit_mutex;
    // Under quit_mutex:
    QuitPopup quit;
    SaveCheck check;                    // the script tick's last reading
    std::string check_said;             // it, in words
    std::vector<AutosaveBox> quit_before;   // the autosaves as Save & Quit was pressed
    bool quit_have_saves = false;       // a saves folder was found then
    bool quit_tried = false;            // a try didn't save: the next popup offers Quit anyway
    std::string quit_tried_why;         // why it didn't
    // The overlay thread's (under mutex):
    std::vector<Control> quit_controls; // VODKA's keys as the popup opened
    std::vector<HKL> quit_layouts;      // the keyboard's layouts then
    QuitLayout quit_layout;             // where the popup was drawn last
    uint32_t menu_vk = 0;               // the key pressed for the game's Menu
    double menu_quiet_until = 0.0;      // that press does nothing in the popup until then
    double quit_let_go_at = 0.0;        // leaving: when the keys were let go
    // The script tick's own:
    double check_at = 0.0;              // when it last read
    double check_logged_at = 0.0;       // when the reading last went to the log
    bool check_changed = false;         // it changed since
    std::vector<std::string> check_failed;   // natives VISE refused (logged once each)
    QuitStage quit_tick_stage = kQuitOff;
    bool quit_tick_start = false;       // the stage's first frame was taken
    uint32_t quit_frame = 0;
    double quit_played = 0.0;           // seconds of play since the save was asked for
    double quit_next_look = 0.0;        // the saves folder's next look
    std::wstring quit_new;              // the new save, as last seen
    unsigned long quit_new_version = 0;
    unsigned long long quit_new_bytes = 0;
    double quit_steady_since = 0.0;     // its size the same since
    bool quit_have_writes = false;      // VISE's count of story saves, as the save was asked for
    uint64_t quit_writes = 0;
    double quit_writes_at = 0.0;        // when it went up (0: not yet)

    std::mutex seen_mutex;
    std::vector<uint64_t> seen;         // pause menu commands logged

    // VISE's events (ABI 1.3): Street Scene's race script asks for its
    // settings as it loads (street_race:hello) and sends its rep
    // (street_race:rep); the page sends it street_race:settings and
    // street_race:call.
    bool have_emit = false;
    bool have_hello = false;
    bool have_rep = false;
    vise_handle_t hello_handle{};
    vise_handle_t rep_handle{};
    std::mutex street_mutex;
    std::pair<std::string, std::string> street_rep;   // under street_mutex: the Rep and Next rows' text

    // 3.3.0: what is used now, the pad or the keyboard and the mouse (the
    // hints name its buttons): a key from the key callback, a pad's button,
    // the mouse moved or clicked.
    std::atomic<bool> pad_used{false};
    WORD device_buttons = 0;            // the pad's buttons last seen (overlay thread)
    POINT device_cursor{};              // the cursor last seen, and its buttons (overlay thread)
    bool device_cursor_seen = false;
    bool device_mouse_down = false;
    uint32_t palm_canvas = 0;           // the palms of the game's Settings page
    bool palm_tried = false;
    int f10_percent = 100;              // VODKA's settings' size (their menu_scale), read every second while open
    double f10_read_at = -1.0;
    bool f10_around_told = false;       // that the page is drawn around them is logged once
    int mode_said = kList;              // the page's mode last logged (a mod's settings shown or not)
    int mod_said = -1;                  // the mod whose settings were shown then
    // Call for a Race on the phone (the script tick's): a tile of this
    // plugin's on the phone's home while Street Scene's race script runs.
    std::atomic<bool> street_alive{false};   // its race script said hello, and its file is still in place
    vise_gameui_api_v1 gameui{};
    bool have_gameui = false;
    bool gameui_refused = false;        // this VISE has no phone tiles for plugins (logged)
    int gameui_tries = 0;
    double gameui_next = 0.0;
    uint64_t race_icon = 0;
    uint32_t race_tile = 0;
    int race_tries = 0;
    double race_next = 0.0;
    double race_check = 0.0;
};

Plugin* g_plugin = nullptr;

void write_log(vise_log_level_t level, const std::string& text)
{
    if (!g_plugin || !g_plugin->host || !g_plugin->host->log)
        return;
    const std::string line = "[ManageMods] " + text;
    g_plugin->host->log(g_plugin->host->ctx, level, {line.c_str(), line.size()});
}

const char* status_name(vise_status_t status)
{
    switch (status) {
    case VISE_OK: return "ok";
    case VISE_ERR_INVALID_ARG: return "invalid_arg";
    case VISE_ERR_ABI_MISMATCH: return "abi_mismatch";
    case VISE_ERR_NOT_SUPPORTED: return "not_supported";
    case VISE_ERR_ALREADY_REGISTERED: return "already_registered";
    case VISE_ERR_OUT_OF_MEMORY: return "out_of_memory";
    case VISE_ERR_NOT_FOUND: return "not_found";
    case VISE_ERR_UNAVAILABLE: return "unavailable";
    case VISE_ERR_INTERNAL: return "internal";
    default: return "unknown";
    }
}

double seconds()
{
    LARGE_INTEGER count{}, freq{};
    QueryPerformanceCounter(&count);
    QueryPerformanceFrequency(&freq);
    return static_cast<double>(count.QuadPart) / static_cast<double>(freq.QuadPart);
}

bool key_down(uint32_t vk)
{
    return GetAsyncKeyState(static_cast<int>(vk)) < 0;
}

// The file `module` was loaded from (nullptr: the game's exe); empty on failure.
std::wstring module_path(HMODULE module)
{
    std::wstring path(MAX_PATH, L'\0');
    for (;;) {
        const DWORD n = GetModuleFileNameW(module, path.data(), static_cast<DWORD>(path.size()));
        if (n == 0)
            return {};
        if (n < path.size()) {
            path.resize(n);
            return path;
        }
        if (path.size() >= 32768)
            return {};
        path.resize(path.size() * 2);
    }
}

// This plugin's file.
std::wstring plugin_path()
{
    HMODULE self = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&plugin_path), &self))
        return {};
    return module_path(self);
}

// A path to compare by: lower case, '\' between folders, no \\?\ before it.
std::wstring path_key(std::wstring path)
{
    for (wchar_t& c : path) {
        if (c == L'/')
            c = L'\\';
    }
    if (path.compare(0, 4, L"\\\\?\\") == 0)
        path.erase(0, 4);
    return lower(path);
}

// The files the game has loaded (path_key), the mods among them.
std::vector<std::wstring> loaded_files()
{
    std::vector<HMODULE> modules(1024);
    DWORD needed = 0;
    for (int attempt = 0; attempt < 3; ++attempt) {
        if (!K32EnumProcessModules(GetCurrentProcess(), modules.data(),
                                   static_cast<DWORD>(modules.size() * sizeof(HMODULE)), &needed))
            return {};
        if (needed <= modules.size() * sizeof(HMODULE))
            break;
        modules.resize(needed / sizeof(HMODULE) + 64);
    }
    modules.resize(std::min<std::size_t>(modules.size(), needed / sizeof(HMODULE)));
    std::vector<std::wstring> out;
    for (HMODULE m : modules) {
        const std::wstring path = module_path(m);
        if (!path.empty())
            out.push_back(path_key(path));
    }
    return out;
}

// Whether `path` is one of `files` (loaded_files): the same path, or the same
// name in a folder of the same name (a path written another way).
bool is_loaded(const std::vector<std::wstring>& files, const std::wstring& path)
{
    const std::wstring key = path_key(path), name = leaf(key), folder = leaf(parent(key));
    return std::any_of(files.begin(), files.end(), [&](const std::wstring& f) {
        return f == key || (leaf(f) == name && leaf(parent(f)) == folder);
    });
}

// The file VODKA reads its keys from, found the way VODKA finds it:
// LARP_MNK_BINDINGS when set; else the first bindings.ini there is above a
// bin\\ folder vodka.exe is in, beside vodka.exe, or in the larp folder of
// LARP_DATA_DIR (or %LOCALAPPDATA%). The plugins' folder's parent is tried
// beside vodka.exe's, the same folder in every install seen.
std::wstring bindings_path(const std::wstring& runner)
{
    const std::wstring set = env_var(L"LARP_MNK_BINDINGS");
    if (!set.empty())
        return set;
    std::wstring exe(MAX_PATH, L'\0');
    const DWORD n = GetModuleFileNameW(nullptr, exe.data(), static_cast<DWORD>(exe.size()));
    exe.resize(n < exe.size() ? n : 0);
    const std::wstring exe_dir = parent(exe);
    std::vector<std::wstring> candidates;
    if (!exe_dir.empty() && _wcsicmp(leaf(exe_dir).c_str(), L"bin") == 0)
        candidates.push_back(parent(exe_dir) + L"\\bindings.ini");
    if (!exe_dir.empty())
        candidates.push_back(exe_dir + L"\\bindings.ini");
    if (!runner.empty())
        candidates.push_back(runner + L"\\bindings.ini");
    std::wstring base = env_var(L"LARP_DATA_DIR");
    if (base.empty())
        base = env_var(L"LOCALAPPDATA");
    if (!base.empty())
        candidates.push_back(base + L"\\larp\\bindings.ini");
    for (const std::wstring& c : candidates) {
        const DWORD attributes = GetFileAttributesW(c.c_str());
        if (attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY))
            return c;
    }
    return {};
}

std::vector<Control> vodka_controls(const std::wstring& runner)
{
    const std::wstring path = bindings_path(runner);
    std::optional<std::string> bindings;
    if (!path.empty())
        bindings = read_file(path);
    return bindings ? read_controls(*bindings) : std::vector<Control>{};
}

// All pads' buttons together, the left stick folded into the D-pad.
WORD pad_buttons(Pad& pad, double now)
{
    if (!pad.tried) {
        pad.tried = true;
        wchar_t system[MAX_PATH] = {};
        const UINT n = GetSystemDirectoryW(system, MAX_PATH);
        for (const wchar_t* name : {L"\\xinput1_4.dll", L"\\xinput9_1_0.dll"}) {
            if (n == 0 || n >= MAX_PATH)
                break;
            if (HMODULE dll = LoadLibraryW((std::wstring(system) + name).c_str())) {
                pad.get = reinterpret_cast<DWORD(WINAPI*)(DWORD, XINPUT_STATE*)>(GetProcAddress(dll, "XInputGetState"));
                if (pad.get)
                    break;
            }
        }
    }
    if (!pad.get)
        return 0;
    WORD buttons = 0;
    for (DWORD i = 0; i < XUSER_MAX_COUNT; ++i) {
        // An empty slot is slow to ask: once a second.
        if (!pad.connected[i] && now < pad.next_probe[i])
            continue;
        XINPUT_STATE state{};
        if (pad.get(i, &state) != ERROR_SUCCESS) {
            pad.connected[i] = false;
            pad.next_probe[i] = now + 1.0;
            continue;
        }
        pad.connected[i] = true;
        WORD b = state.Gamepad.wButtons;
        constexpr SHORT tilt = 22000;
        if (state.Gamepad.sThumbLY > tilt)
            b |= XINPUT_GAMEPAD_DPAD_UP;
        if (state.Gamepad.sThumbLY < -tilt)
            b |= XINPUT_GAMEPAD_DPAD_DOWN;
        if (state.Gamepad.sThumbLX < -tilt)
            b |= XINPUT_GAMEPAD_DPAD_LEFT;
        if (state.Gamepad.sThumbLX > tilt)
            b |= XINPUT_GAMEPAD_DPAD_RIGHT;
        buttons |= b;
    }
    return buttons;
}

void start_close(Plugin& p)
{
    p.open = false;
    p.closing = true;
    p.let_go_at = 0.0;
    p.events.clear();
    p.pending = pending_of(p.page);
    write_log(VISE_LOG_INFO, p.pending.empty()
                                 ? std::string(p.page.restart ? "page closed: the game restarts" : "page closed")
                                 : "page closed; " + std::to_string(p.pending.size()) +
                                       " mod(s) with changes not saved, kept for the next time it opens");
}

void finish_close(Plugin& p)
{
    p.closing = false;
    p.watching = false;
    const vise_status_t status = p.host->return_to_pause_entry(p.host->ctx, p.entry);
    p.consuming = false;
    if (status != VISE_OK)
        write_log(VISE_LOG_WARN, std::string("giving the pause menu its buttons back: ") + status_name(status));
}

// The game closed its pause menu behind the page and goes on: the page closes
// at once, and the pause entry is let go without asking for its focus back
// (VISE gives the next pause menu a fresh one).
void close_with_menu(Plugin& p, uint32_t frames)
{
    const bool was_open = p.open;
    if (was_open)
        p.pending = pending_of(p.page);
    p.open = false;
    p.closing = false;
    p.watching = false;
    p.events.clear();
    p.wait_up.clear();
    const vise_status_t status = p.host->set_pause_page_active(p.host->ctx, p.entry, 0);
    p.consuming = false;
    write_log(VISE_LOG_INFO, std::string(was_open ? "page closed: " : "") + "the game closed its pause menu (" +
                                 std::to_string(frames) +
                                 " game frames went by); its Menu button (Start, Esc under VODKA) does that");
    if (status != VISE_OK)
        write_log(VISE_LOG_WARN, std::string("letting the pause entry go: ") + status_name(status));
}

// The keyboard's keys, in the order they came.
void take_keys(Plugin& p, double now)
{
    for (const KeyEvent& e : p.events) {
        const uint32_t vk = plain_vk(e.vk);
        // A key held when the page opened counts again once it was let go.
        const auto held = std::find(p.wait_up.begin(), p.wait_up.end(), vk);
        if (held != p.wait_up.end()) {
            if (!e.down)
                p.wait_up.erase(held);
            continue;
        }
        if (!e.down || p.page.close)
            continue;
        const auto key = std::find_if(p.keys.begin(), p.keys.end(), [&](const auto& k) { return k.first == vk; });
        if (p.page.capture) {
            // Back (B, Backspace) cancels and Menu (Esc) closes; any other key is the new one.
            if (e.repeat)
                continue;
            if (key != p.keys.end() && (key->second == kBack || key->second == kClose))
                page_act(p.page, key->second, p.env, now);
            else
                page_key(p.page, e.vk, e.held, p.env);
            continue;
        }
        if (e.held & (VISE_KEY_MOD_CTRL | VISE_KEY_MOD_ALT))
            continue;
        if (key == p.keys.end())
            continue;
        // Up and down repeat while held, left and right too on a number (in
        // bigger steps after a while); the others act once a press.
        if (e.repeat && !repeats(p.page, key->second))
            continue;
        p.page.repeats = e.repeat ? p.page.repeats + 1 : 0;
        page_act(p.page, key->second, p.env, now);
    }
    p.events.clear();
}

// The pads' buttons: presses, and up and down (left and right on a number)
// repeating while held.
void take_pad(Plugin& p, WORD buttons, double now)
{
    Pad& pad = p.pad;
    const WORD pressed = static_cast<WORD>(buttons & ~pad.prev);
    pad.prev = buttons;
    int dir = -1;
    if (buttons & XINPUT_GAMEPAD_DPAD_UP)
        dir = kUp;
    else if (buttons & XINPUT_GAMEPAD_DPAD_DOWN)
        dir = kDown;
    else if (buttons & XINPUT_GAMEPAD_DPAD_LEFT)
        dir = kLeft;
    else if (buttons & XINPUT_GAMEPAD_DPAD_RIGHT)
        dir = kRight;
    if (dir != pad.held) {
        pad.held = dir;
        if (dir >= 0 && !p.page.close) {
            p.page.repeats = 0;
            page_act(p.page, static_cast<Act>(dir), p.env, now);
            pad.next_repeat = now + 0.40;
        }
    } else if (dir >= 0 && repeats(p.page, static_cast<Act>(dir)) && now >= pad.next_repeat && !p.page.close) {
        ++p.page.repeats;
        page_act(p.page, static_cast<Act>(dir), p.env, now);
        pad.next_repeat = now + 0.09;
    }
    const struct {
        WORD button;
        Act act;
    } presses[] = {{XINPUT_GAMEPAD_A, kAccept},
                   {XINPUT_GAMEPAD_B, kBack},
                   {XINPUT_GAMEPAD_X, kExtra},
                   {XINPUT_GAMEPAD_Y, kAlt},
                   {XINPUT_GAMEPAD_START, kClose}};
    for (const auto& press : presses) {
        if ((pressed & press.button) && !p.page.close)
            page_act(p.page, press.act, p.env, now);
    }
}

Painter overlay_painter(Plugin& p, const vise_draw_api_v1* draw)
{
    const bool by_px = draw->size >= offsetof(vise_draw_api_v1, measure_text_px) + sizeof(void*) &&
                       draw->draw_text_px && draw->measure_text_px;
    Painter paint;
    paint.fill = [draw](const Box& r, Rgba c, float rounding) {
        draw->draw_rect(draw->ctx, static_cast<float>(r.x), static_cast<float>(r.y), static_cast<float>(r.w),
                        static_cast<float>(r.h), c.r, c.g, c.b, c.a, rounding);
    };
    paint.outline = [draw](const Box& r, Rgba c, float rounding, float thickness) {
        draw->draw_rect_outline(draw->ctx, static_cast<float>(r.x), static_cast<float>(r.y), static_cast<float>(r.w),
                                static_cast<float>(r.h), c.r, c.g, c.b, c.a, rounding, thickness);
    };
    // Without sizes in pixels (VISE before ABI 1.8): the overlay's font
    // scaled, at 16 px a scale of 1.
    paint.text = [draw, by_px](double x, double y, const std::string& s, float size, int32_t weight, Rgba c) {
        if (by_px)
            draw->draw_text_px(draw->ctx, static_cast<float>(x), static_cast<float>(y), {s.c_str(), s.size()}, size,
                               weight, c.r, c.g, c.b, c.a, 0);
        else
            draw->draw_text(draw->ctx, static_cast<float>(x), static_cast<float>(y), {s.c_str(), s.size()},
                            size / 16.0f, c.r, c.g, c.b, c.a, 0);
    };
    paint.measure = [draw, by_px](const std::string& s, float size, int32_t weight, float& w, float& h) {
        w = h = 0.0f;
        if (by_px)
            draw->measure_text_px(draw->ctx, {s.c_str(), s.size()}, size, weight, &w, &h);
        else
            draw->measure_text(draw->ctx, {s.c_str(), s.size()}, size / 16.0f, &w, &h);
    };
    paint.backdrop = [&p](const Box& b) {
        if (!p.have_bridge)
            return false;
        const UiBridge& br = p.bridge;
        if (!p.canvas && !p.canvas_tried) {
            p.canvas_tried = true;
            const auto pixels = make_backdrop(kBackdropW, kBackdropH);
            p.canvas = br.create_canvas(br.ctx, kBackdropW, kBackdropH);
            if (p.canvas && !br.update_canvas(br.ctx, p.canvas, pixels.data(), pixels.size(), kBackdropW * 4u)) {
                br.destroy_canvas(br.ctx, p.canvas);
                p.canvas = 0;
            }
            if (!p.canvas)
                write_log(VISE_LOG_WARN, "VISE gave no canvas for the page's backdrop (it has 16 for all plugins); "
                                         "a plain one is drawn");
        }
        if (!p.canvas)
            return false;
        return br.draw_canvas(br.ctx, p.canvas, static_cast<float>(b.x), static_cast<float>(b.y),
                              static_cast<float>(b.w), static_cast<float>(b.h), 1.0f, 1.0f, 1.0f, 1.0f) != 0;
    };
    paint.palms = [&p](const Box& b) {
        if (!p.have_bridge)
            return false;
        const UiBridge& br = p.bridge;
        if (!p.palm_canvas && !p.palm_tried) {
            p.palm_tried = true;
            const auto pixels = make_palms();
            p.palm_canvas = br.create_canvas(br.ctx, kPalmW, kPalmH);
            if (p.palm_canvas && !br.update_canvas(br.ctx, p.palm_canvas, pixels.data(), pixels.size(), kPalmW * 4u)) {
                br.destroy_canvas(br.ctx, p.palm_canvas);
                p.palm_canvas = 0;
            }
            if (!p.palm_canvas)
                write_log(VISE_LOG_WARN, "VISE gave no canvas for the palms of the page's backdrop (it has 16 for all "
                                         "plugins); the page goes without them");
        }
        if (!p.palm_canvas)
            return false;
        return br.draw_canvas(br.ctx, p.palm_canvas, static_cast<float>(b.x), static_cast<float>(b.y),
                              static_cast<float>(b.w), static_cast<float>(b.h), 1.0f, 1.0f, 1.0f, 1.0f) != 0;
    };
    // VISE 0.9 (ABI 1.10) draws a box going from one colour to another.
    if (draw->size >= offsetof(vise_draw_api_v1, draw_rect_gradient) + sizeof(void*) && draw->draw_rect_gradient) {
        paint.fade = [draw](const Box& b, Rgba l, Rgba r) {
            draw->draw_rect_gradient(draw->ctx, static_cast<float>(b.x), static_cast<float>(b.y),
                                     static_cast<float>(b.w), static_cast<float>(b.h), l.r, l.g, l.b, l.a, r.r, r.g,
                                     r.b, r.a, VISE_GRADIENT_HORIZONTAL);
        };
    }
    return paint;
}

// Whether the window in front is the game's.
bool game_in_front()
{
    HWND front = GetForegroundWindow();
    DWORD pid = 0;
    if (front)
        GetWindowThreadProcessId(front, &pid);
    return front && pid == GetCurrentProcessId();
}

// The mouse's left and right buttons as the user has them (swapped or not;
// GetAsyncKeyState sees the buttons as they are on the mouse).
std::pair<bool, bool> mouse_buttons()
{
    const bool swapped = GetSystemMetrics(SM_SWAPBUTTON) != 0;
    return {key_down(swapped ? VK_RBUTTON : VK_LBUTTON), key_down(swapped ? VK_LBUTTON : VK_RBUTTON)};
}

// The mouse's wheel. Nothing hands it to a plugin (VISE passes keys; on a
// menu VODKA turns a notch into the D-pad for the game, which the page never
// sees), so while the page is up a hook on the game window's thread counts
// the turns as the window takes them: it sees the messages, changes none.
std::atomic<int> g_wheel{0};            // turned since the page last took it: 120 a notch, away from you more than 0
std::atomic<bool> g_wheel_counts{false};
HHOOK g_wheel_hook = nullptr;           // set and removed on the overlay thread (shutdown removes it too)

LRESULT CALLBACK wheel_hook(int code, WPARAM removed, LPARAM data)
{
    if (code == HC_ACTION && removed == PM_REMOVE && data && g_wheel_counts.load(std::memory_order_relaxed)) {
        const MSG* m = reinterpret_cast<const MSG*>(data);
        if (m->message == WM_MOUSEWHEEL)
            g_wheel.fetch_add(GET_WHEEL_DELTA_WPARAM(m->wParam), std::memory_order_relaxed);
    }
    return CallNextHookEx(nullptr, code, removed, data);
}

// The mouse, while the game's window is in front: the highlight follows it,
// a click presses what it points at (the left button) or goes back (the
// right one), a scrollbar held moves its list, the wheel moves the list in
// front a row a notch. Positions in the overlay's pixels, as the page was
// drawn last. (VODKA's MenuMouse turns clicks into the pad's A and B for the
// game's menus too: they come to the page as pause menu commands, which it
// drops.)
void take_mouse(Plugin& p, const vise_draw_api_v1* draw, double now)
{
    const auto [left, right] = mouse_buttons();
    const int wheel = g_wheel.exchange(0, std::memory_order_relaxed);
    HWND window = GetForegroundWindow();
    DWORD pid = 0;
    if (window)
        GetWindowThreadProcessId(window, &pid);
    const bool ours = window && pid == GetCurrentProcessId();
    POINT at{};
    RECT client{};
    bool have = ours && GetCursorPos(&at) && ScreenToClient(window, &at) && GetClientRect(window, &client) &&
                client.right > 0 && client.bottom > 0 && draw->viewport_width > 0.0f && draw->viewport_height > 0.0f;
    double x = 0.0, y = 0.0;
    if (have) {
        x = (at.x + 0.5) * draw->viewport_width / client.right;
        y = (at.y + 0.5) * draw->viewport_height / client.bottom;
        // Held on a scrollbar, the mouse may go past the window's edge.
        if (p.page.drag == kNoBar)
            have = x >= 0.0 && y >= 0.0 && x < draw->viewport_width && y < draw->viewport_height;
    }
    if (!left || !ours || p.page.close)
        p.page.drag = kNoBar;   // let go
    if (have) {
        const bool moved = std::fabs(x - p.mouse_x) >= 1.0 || std::fabs(y - p.mouse_y) >= 1.0;
        if (p.page.drag != kNoBar) {
            if (moved)
                page_drag(p.page, p.layout, y);
        } else if (p.mouse_seen && moved && !p.page.close) {
            page_hover(p.page, p.layout, x, y);
        }
        p.mouse_x = x;
        p.mouse_y = y;
        p.mouse_seen = true;
    }
    if (have && left && !p.mouse_left && !p.page.close)
        page_click(p.page, p.layout, x, y, false, p.env, now);
    if (ours && right && !p.mouse_right && !p.page.close)
        page_click(p.page, p.layout, x, y, true, p.env, now);
    p.mouse_left = left;
    p.mouse_right = right;
    // The wheel last (a click this frame went by the list as it was drawn),
    // in whole notches.
    if (ours && wheel != 0 && !p.page.close) {
        p.wheel_rest += wheel;
        const int notches = p.wheel_rest / WHEEL_DELTA;
        p.wheel_rest -= notches * WHEEL_DELTA;
        if (notches != 0) {
            p.wheel_seen += notches < 0 ? -notches : notches;
            page_wheel(p.page, p.layout, notches, have, x, y);
        }
    }
}

// What is used now (3.3.0): a pad's button pressed makes it the pad; the
// mouse moved or a mouse button pressed makes it the keyboard and the mouse
// (a key does too, in the key callback). The overlay thread, every frame the
// page or Save & Quit's popup is up.
void track_device(Plugin& p, WORD buttons)
{
    if (buttons & static_cast<WORD>(~p.device_buttons))
        p.pad_used.store(true, std::memory_order_relaxed);
    p.device_buttons = buttons;
    const bool front = game_in_front();
    POINT at{};
    if (front && GetCursorPos(&at)) {
        if (p.device_cursor_seen && (std::abs(at.x - p.device_cursor.x) >= 3 || std::abs(at.y - p.device_cursor.y) >= 3))
            p.pad_used.store(false, std::memory_order_relaxed);
        p.device_cursor = at;
        p.device_cursor_seen = true;
    } else {
        p.device_cursor_seen = false;
    }
    const auto [left, right] = mouse_buttons();
    const bool down = front && (left || right);
    if (down && !p.device_mouse_down)
        p.pad_used.store(false, std::memory_order_relaxed);
    p.device_mouse_down = down;
}

// VODKA's own settings (F10) take the keys, the mouse and the pad while they
// are open (vodka_settings_in): the page takes none of them then, and steps
// aside. It isn't drawn (VISE draws over VODKA's own pictures, so the page
// would hide them), and comes back as it was once they close. What is held as
// they close (their Esc, a button) counts once let go. True: they are open.
bool vodka_settings_take(Plugin& p, WORD buttons, double now)
{
    HWND front = GetForegroundWindow();
    DWORD pid = 0;
    if (front)
        GetWindowThreadProcessId(front, &pid);
    const bool open = front && pid == GetCurrentProcessId() && vodka_settings_in(front);
    if (open) {
        if (!p.vodka_open) {
            p.vodka_open = true;
            write_log(VISE_LOG_INFO, "VODKA's settings (F10) are open: the page takes no keys, mouse or pad until they "
                                     "close");
        }
        p.events.clear();
        p.page.drag = kNoBar;
        g_wheel.exchange(0, std::memory_order_relaxed);
        p.wheel_rest = 0;
        std::tie(p.mouse_left, p.mouse_right) = mouse_buttons();   // held as they close: a click once let go
        p.mouse_seen = false;
        p.pad.prev = buttons;
        p.pad.held = (buttons & XINPUT_GAMEPAD_DPAD_UP)      ? kUp
                     : (buttons & XINPUT_GAMEPAD_DPAD_DOWN)  ? kDown
                     : (buttons & XINPUT_GAMEPAD_DPAD_LEFT)  ? kLeft
                     : (buttons & XINPUT_GAMEPAD_DPAD_RIGHT) ? kRight
                                                             : -1;
        p.pad.next_repeat = now + 0.40;
        return true;
    }
    if (p.vodka_open) {
        p.vodka_open = false;
        p.events.clear();
        for (const auto& k : p.keys) {
            if (key_down(k.first) && std::find(p.wait_up.begin(), p.wait_up.end(), k.first) == p.wait_up.end())
                p.wait_up.push_back(k.first);
        }
        write_log(VISE_LOG_INFO, "VODKA's settings (F10) are closed: the page is back, with the keys, the mouse and the pad");
    }
    return false;
}

// VODKA's settings' size (F10, Settings menu size: menu_scale, 75 to 115%):
// LARP_MENU_SCALE, else their settings.ini's (beside the title's storage),
// else 100. Read again every second while they're open (it changes there).
int vodka_menu_percent(Plugin& p, double now)
{
    if (p.f10_read_at >= 0.0 && now - p.f10_read_at < 1.0)
        return p.f10_percent;
    p.f10_read_at = now;
    int percent = menu_percent(utf8(env_var(L"LARP_MENU_SCALE")));
    if (!percent) {
        std::wstring data = env_var(L"LARP_DATA_DIR");
        if (data.empty()) {
            const std::wstring local = env_var(L"LOCALAPPDATA");
            if (!local.empty())
                data = local + L"\\larp\\data";
        }
        while (!data.empty() && (data.back() == L'\\' || data.back() == L'/'))
            data.pop_back();
        for (const std::wstring& title : data.empty() ? std::vector<std::wstring>{} : subfolders(data)) {
            if (const auto text = read_file(data + L"\\" + title + L"\\settings.ini")) {
                percent = menu_percent(ini_value(*text, "menu_scale"));
                if (percent)
                    break;
            }
        }
    }
    p.f10_percent = percent ? percent : 100;
    return p.f10_percent;
}

// VISE 0.9's clip rectangles (ABI 1.10): the page can be drawn around
// VODKA's settings.
bool can_clip(const vise_draw_api_v1* draw)
{
    return draw->size >= offsetof(vise_draw_api_v1, pop_clip_rect) + sizeof(void*) && draw->push_clip_rect &&
           draw->pop_clip_rect;
}

// Opens a web page in the browser, on a thread of its own (the shell may
// take a moment). False: not a web page.
bool open_link(const std::string& url)
{
    if (url.compare(0, 8, "https://") != 0)
        return false;
    const std::wstring wide = from_utf8(url);
    std::thread([wide] {
        const HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        const auto result =
            reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"open", wide.c_str(), nullptr, nullptr, SW_SHOWNORMAL));
        if (result <= 32)
            write_log(VISE_LOG_WARN, "the browser couldn't open " + utf8(wide) + " (" + std::to_string(result) + ")");
        if (SUCCEEDED(co))
            CoUninitialize();
    }).detach();
    return true;
}

// The game's window: the one in front if it is the game's, else the game's
// biggest visible one.
HWND game_window()
{
    HWND front = GetForegroundWindow();
    DWORD pid = 0;
    if (front)
        GetWindowThreadProcessId(front, &pid);
    if (front && pid == GetCurrentProcessId() && !GetWindow(front, GW_OWNER))
        return front;
    struct Best {
        HWND window = nullptr;
        long long area = -1;
    } best;
    EnumWindows(
        [](HWND w, LPARAM data) -> BOOL {
            DWORD owner = 0;
            GetWindowThreadProcessId(w, &owner);
            if (owner != GetCurrentProcessId() || !IsWindowVisible(w) || GetWindow(w, GW_OWNER))
                return TRUE;
            RECT r{};
            GetWindowRect(w, &r);
            auto* b = reinterpret_cast<Best*>(data);
            const long long area = static_cast<long long>(r.right - r.left) * (r.bottom - r.top);
            if (area > b->area) {
                b->area = area;
                b->window = w;
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&best));
    return best.window;
}

// Save & Restart: the helper starts (it waits for the game to end, then
// starts it again, the restart's log says how it went), then the game closes
// the way its window's close button closes it (VODKA ends it in order).
// False: `error` says why not, and the game goes on.
bool restart_game(Plugin& p, std::string* error)
{
    const auto fail = [error](const std::string& why) {
        if (error)
            *error = why;
        return false;
    };
    const HWND window = game_window();
    if (!window)
        return fail("the game's window wasn't found");
    if (p.self.empty())
        return fail("this plugin's file wasn't found");
    wchar_t system[MAX_PATH] = {};
    const UINT n = GetSystemDirectoryW(system, MAX_PATH);
    if (n == 0 || n >= MAX_PATH)
        return fail("Windows' folder wasn't found");
    const std::wstring log = p.root.empty() ? std::wstring{} : p.root + L"\\" + kOwnFolder + L"\\restart.log";
    const HelperLine start = game_start(log);
    std::string why;
    if (!start_restart_helper(std::wstring(system) + L"\\rundll32.exe", L"\"" + p.self + L"\",RestartGame ",
                              GetCurrentProcess(), start, &why))
        return fail("the restart helper couldn't start: " + why);
    restart_log(log, "restart: Save & Restart pressed; the game closes, and starts again once it has ended: " +
                         utf8(start.command));
    if (!PostMessageW(window, WM_CLOSE, 0, 0))
        return fail("the game's window didn't take the close (Windows error " + std::to_string(GetLastError()) + ")");
    write_log(VISE_LOG_INFO, "Save & Restart: the game closes now and starts again once it has ended (" +
                                 (log.empty() ? std::string("no log") : "log: " + utf8(log)) + ")");
    return true;
}

// The wheel's hook while the page is up (tried once each time it opens),
// none otherwise. The overlay thread, every frame: the hook is its own, and
// goes when it goes.
void wheel_hook_while(Plugin& p, bool up)
{
    if (up && !g_wheel_hook && !p.wheel_tried) {
        p.wheel_tried = true;
        p.wheel_rest = 0;
        const HWND window = game_window();
        const DWORD thread = window ? GetWindowThreadProcessId(window, nullptr) : 0;
        g_wheel.store(0, std::memory_order_relaxed);
        if (thread)
            g_wheel_hook = SetWindowsHookExW(WH_GETMESSAGE, &wheel_hook, nullptr, thread);
        g_wheel_counts.store(g_wheel_hook != nullptr, std::memory_order_relaxed);
        p.wheel_seen = 0;
        if (g_wheel_hook)
            write_log(VISE_LOG_INFO, "the mouse's wheel is counted while the page is up (a hook on the game window's "
                                     "thread " + std::to_string(thread) + ", set by thread " +
                                     std::to_string(GetCurrentThreadId()) + ")");
        else
            write_log(VISE_LOG_WARN, !thread ? std::string("the game's window wasn't found: the mouse's wheel won't move "
                                                           "the lists (their scrollbars still do)")
                                             : "Windows refused the hook for the mouse's wheel (error " +
                                                   std::to_string(GetLastError()) +
                                                   "): the wheel won't move the lists (their scrollbars still do)");
    } else if (!up) {
        p.wheel_tried = false;
        if (g_wheel_hook) {
            g_wheel_counts.store(false, std::memory_order_relaxed);
            const bool gone = UnhookWindowsHookEx(g_wheel_hook) != FALSE;
            g_wheel_hook = nullptr;
            write_log(VISE_LOG_INFO, "the wheel's hook is " + std::string(gone ? "removed" : "gone already") + " (" +
                                         std::to_string(p.wheel_seen) + " notch(es) turned while the page was up)");
        }
    }
}

// ------------------------------------------------- Save & Quit (3.2.0) ----
// (How it goes: the Save & Quit part before the plugin's own code.)

// The game's functions it calls (GTA VI 1.0.2.1, as VISE's verified list has
// them). "h" is an entity's 16-byte handle (two slots); the player is
// player 0.
constexpr uint64_t kPlayerPedId = 0x6471F11FF69D8A77ull;      // PLAYER::PLAYER_PED_ID ->h
constexpr uint64_t kWantedLevel = 0xF6740262543ACD06ull;      // PLAYER::GET_PLAYER_WANTED_LEVEL h->i32
constexpr uint64_t kPedsFighting = 0x72FB8748ABF848D7ull;     // PED::COUNT_PEDS_IN_COMBAT_WITH_TARGET h,u32->i32
constexpr uint64_t kPlayerDead = 0x98670C68D163C034ull;       // PLAYER::IS_PLAYER_DEAD i32->b
constexpr uint64_t kDeadOrDying = 0x7736AFC7CCE82124ull;      // PED::IS_PED_DEAD_OR_DYING h,b->b
constexpr uint64_t kBeingArrested = 0x9C3A7C8B37E7C516ull;    // PLAYER::IS_PLAYER_BEING_ARRESTED h,b->b
constexpr uint64_t kCutscene = 0x5729033625EDA6F2ull;         // ANIMSCENE::_IS_CUTSCENE_PLAYING ->b
constexpr uint64_t kSaveInProgress = 0xF5B05E48C919637Eull;   // MISC::_IS_SAVE_IN_PROGRESS ->b
constexpr uint64_t kRequestSave = 0xC558FB942845F764ull;      // MISC::_REQUEST_SCRIPT_SAVE ->b (taken)
constexpr uint64_t kMissionActive = 0x5649534553544F02ull;    // VISE::_IS_MISSION_ACTIVE ->b
constexpr uint64_t kSaveWrites = 0x5649534553544F04ull;       // VISE::_STORY_SAVE_WRITE_COUNT ->u64
constexpr uint64_t kEntityCoords = 0x6C660BB25792A0F9ull;     // ENTITY::GET_ENTITY_COORDS h,b->v3
constexpr uint64_t kClockHours = 0x3D4E6E6637D30DF7ull;       // CLOCK::GET_CLOCK_HOURS ->i32
constexpr uint64_t kClockMinutes = 0x47DC2440B1E9DDCEull;     // CLOCK::GET_CLOCK_MINUTES ->i32

using LogLines = std::vector<std::pair<vise_log_level_t, std::string>>;

void write_logs(const LogLines& lines)
{
    for (const auto& [level, text] : lines)
        write_log(level, text);
}

// One native on the script tick. False: VISE refused it (logged once a
// native) or it gave back fewer than `returns` values.
bool native(Plugin& p, uint64_t hash, const char* name, std::initializer_list<uint64_t> args,
            vise_native_ctx_v1& call, uint32_t returns = 1)
{
    call = vise_native_ctx_v1{};
    call.size = sizeof call;
    for (const uint64_t a : args) {
        if (call.arg_count < VISE_NATIVE_MAX_ARGS)
            call.args[call.arg_count++] = a;
    }
    const vise_status_t status = p.host->invoke_native(p.host->ctx, hash, &call);
    if (status == VISE_OK && call.return_count >= returns)
        return true;
    if (std::find(p.check_failed.begin(), p.check_failed.end(), name) == p.check_failed.end()) {
        p.check_failed.push_back(name);
        write_log(VISE_LOG_WARN, std::string("Save & Quit: VISE refused ") + name + " (" +
                                     (status == VISE_OK ? std::string("no value back") : status_name(status)) +
                                     "); Save & Quit goes without it (logged once)");
    }
    return false;
}

bool truth(const vise_native_ctx_v1& call)
{
    return (call.returns[0] & 0xFFu) != 0;
}

// Whether the game could save now (the script tick).
SaveCheck read_check(Plugin& p)
{
    SaveCheck c;
    vise_native_ctx_v1 call{};
    if (!native(p, kPlayerPedId, "PLAYER::PLAYER_PED_ID", {}, call, 2))
        return c;
    c.have = true;
    const uint64_t lo = call.returns[0], hi = call.returns[1];
    c.player = lo != 0 || hi != 0;
    if (!c.player)
        return c;
    if (native(p, kWantedLevel, "PLAYER::GET_PLAYER_WANTED_LEVEL", {lo, hi}, call))
        c.wanted = std::max(0, static_cast<int>(static_cast<int32_t>(call.returns[0])));
    if (native(p, kPedsFighting, "PED::COUNT_PEDS_IN_COMBAT_WITH_TARGET", {lo, hi, 0}, call))
        c.fighting = std::max(0, static_cast<int>(static_cast<int32_t>(call.returns[0])));
    if (native(p, kPlayerDead, "PLAYER::IS_PLAYER_DEAD", {0}, call))
        c.dead = truth(call);
    if (native(p, kDeadOrDying, "PED::IS_PED_DEAD_OR_DYING", {lo, hi, 1}, call))
        c.dead = c.dead || truth(call);
    if (native(p, kBeingArrested, "PLAYER::IS_PLAYER_BEING_ARRESTED", {lo, hi, 1}, call))
        c.arrested = truth(call);
    if (native(p, kMissionActive, "VISE::_IS_MISSION_ACTIVE", {}, call))
        c.mission = truth(call);
    if (native(p, kCutscene, "ANIMSCENE::_IS_CUTSCENE_PLAYING", {}, call))
        c.cutscene = truth(call);
    if (native(p, kSaveInProgress, "MISC::_IS_SAVE_IN_PROGRESS", {}, call))
        c.saving = truth(call);
    return c;
}

// Where the player is and the game's time of day, for the log: where a save
// was made, and where a game starts out after loading one. Empty when VISE
// doesn't say (the script tick only).
std::string player_place(Plugin& p)
{
    vise_native_ctx_v1 call{};
    if (!native(p, kPlayerPedId, "PLAYER::PLAYER_PED_ID", {}, call, 2))
        return {};
    const uint64_t lo = call.returns[0], hi = call.returns[1];
    if (lo == 0 && hi == 0)
        return {};
    std::string place;
    // A position comes back in two slots: x and y in the first, z in the second.
    if (native(p, kEntityCoords, "ENTITY::GET_ENTITY_COORDS", {lo, hi, 1}, call, 2)) {
        const auto value = [](uint64_t bits) {
            const uint32_t b = static_cast<uint32_t>(bits);
            float f = 0.0f;
            std::memcpy(&f, &b, sizeof f);
            return f;
        };
        const float x = value(call.returns[0]), y = value(call.returns[0] >> 32), z = value(call.returns[1]);
        if (std::isfinite(x) && std::isfinite(y) && std::isfinite(z)) {
            char text[96];
            std::snprintf(text, sizeof text, "the player at %.1f, %.1f, %.1f", x, y, z);
            place = text;
        }
    }
    int hours = -1, minutes = -1;
    if (native(p, kClockHours, "CLOCK::GET_CLOCK_HOURS", {}, call))
        hours = static_cast<int32_t>(call.returns[0]);
    if (native(p, kClockMinutes, "CLOCK::GET_CLOCK_MINUTES", {}, call))
        minutes = static_cast<int32_t>(call.returns[0]);
    if (hours >= 0 && hours < 24 && minutes >= 0 && minutes < 60) {
        char text[48];
        std::snprintf(text, sizeof text, "%sthe game's clock %02d:%02d", place.empty() ? "" : "; ", hours, minutes);
        place += text;
    }
    return place;
}

// A key pressed and let go a moment later, as on the keyboard (SendInput),
// on a thread of its own so it is let go even if the overlay stops drawing.
// It goes to the window in front. VODKA reads its keyboard pad with
// GetAsyncKeyState, which sees such a key; a message posted to the game's
// window would not reach it.
void tap_key(uint32_t vk)
{
    std::thread([vk] {
        INPUT in[1]{};
        in[0].type = INPUT_KEYBOARD;
        in[0].ki.wVk = static_cast<WORD>(vk);
        in[0].ki.wScan = static_cast<WORD>(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC));
        if (SendInput(1, in, sizeof(INPUT)) != 1)
            write_log(VISE_LOG_WARN, "Save & Quit: Windows didn't take the key for the pause menu (error " +
                                         std::to_string(GetLastError()) + ")");
        Sleep(120);
        in[0].ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(1, in, sizeof(INPUT));
    }).detach();
}

QuitPopup quit_state(Plugin& p)
{
    std::lock_guard<std::mutex> lock(p.quit_mutex);
    return p.quit;
}

// The pause menu's commands go back to the pause menu, and the keys to the game.
void let_go_quit_page(Plugin& p, bool to_entry)
{
    p.quit_consuming = false;
    p.events.clear();
    p.wait_up.clear();
    const vise_status_t status = to_entry ? p.host->return_to_pause_entry(p.host->ctx, p.quit_entry)
                                          : p.host->set_pause_page_active(p.host->ctx, p.quit_entry, 0);
    if (status != VISE_OK)
        write_log(VISE_LOG_WARN, std::string("Save & Quit: giving the pause menu its buttons back: ") + status_name(status));
}

// The popup's keys, pad and mouse this frame, as the page's actions (the
// popup acts on them in order); `pick`: the button the mouse is over now.
std::vector<Act> quit_input(Plugin& p, const vise_draw_api_v1* draw, WORD buttons, double now, int& pick)
{
    std::vector<Act> acts;
    pick = -1;
    // The keyboard, in the order the keys came.
    for (const KeyEvent& e : p.events) {
        const uint32_t vk = plain_vk(e.vk);
        const auto held = std::find(p.wait_up.begin(), p.wait_up.end(), vk);
        if (held != p.wait_up.end()) {
            if (!e.down)
                p.wait_up.erase(held);
            continue;
        }
        if (!e.down || e.repeat || (e.held & (VISE_KEY_MOD_CTRL | VISE_KEY_MOD_ALT)))
            continue;
        if (vk == p.menu_vk && now < p.menu_quiet_until)
            continue;   // the Menu key pressed for the game a moment ago
        const auto key = std::find_if(p.keys.begin(), p.keys.end(), [&](const auto& k) { return k.first == vk; });
        if (key != p.keys.end())
            acts.push_back(key->second);
    }
    p.events.clear();
    p.wait_up.erase(std::remove_if(p.wait_up.begin(), p.wait_up.end(), [](uint32_t vk) { return !key_down(vk); }),
                    p.wait_up.end());
    // The pads: presses only (the D-pad's left and right choose).
    const WORD pressed = static_cast<WORD>(buttons & ~p.pad.prev);
    p.pad.prev = buttons;
    const struct {
        WORD button;
        Act act;
    } presses[] = {{XINPUT_GAMEPAD_DPAD_LEFT, kLeft}, {XINPUT_GAMEPAD_DPAD_RIGHT, kRight}, {XINPUT_GAMEPAD_A, kAccept},
                   {XINPUT_GAMEPAD_B, kBack},         {XINPUT_GAMEPAD_START, kClose}};
    for (const auto& press : presses) {
        if (pressed & press.button)
            acts.push_back(press.act);
    }
    // The mouse, while the game's window is in front: the highlight follows
    // it, the left button presses what it points at, the right one is B.
    const auto [left, right] = mouse_buttons();
    HWND window = GetForegroundWindow();
    DWORD pid = 0;
    if (window)
        GetWindowThreadProcessId(window, &pid);
    const bool ours = window && pid == GetCurrentProcessId();
    POINT at{};
    RECT client{};
    const bool have = ours && GetCursorPos(&at) && ScreenToClient(window, &at) && GetClientRect(window, &client) &&
                      client.right > 0 && client.bottom > 0 && draw->viewport_width > 0.0f &&
                      draw->viewport_height > 0.0f;
    if (have) {
        const double x = (at.x + 0.5) * draw->viewport_width / client.right;
        const double y = (at.y + 0.5) * draw->viewport_height / client.bottom;
        const bool moved = std::fabs(x - p.mouse_x) >= 1.0 || std::fabs(y - p.mouse_y) >= 1.0;
        if (p.mouse_seen && moved) {
            for (std::size_t j = 0; j < p.quit_layout.buttons.size(); ++j) {
                if (hit(p.quit_layout.buttons[j], x, y))
                    pick = static_cast<int>(j);
            }
        }
        p.mouse_x = x;
        p.mouse_y = y;
        p.mouse_seen = true;
        if (left && !p.mouse_left) {
            for (const auto& [b, act] : p.quit_layout.hint_boxes) {
                if (act >= 0 && hit(b, x, y))
                    acts.push_back(static_cast<Act>(act));
            }
            for (std::size_t j = 0; j < p.quit_layout.buttons.size(); ++j) {
                if (hit(p.quit_layout.buttons[j], x, y)) {
                    pick = static_cast<int>(j);
                    acts.push_back(kAccept);
                }
            }
        }
    }
    if (ours && right && !p.mouse_right)
        acts.push_back(kBack);
    p.mouse_left = left;
    p.mouse_right = right;
    return acts;
}

// The overlay thread, every frame (under mutex): Save & Quit's popup or its
// note, and the popup's keys, pad and mouse. False: it has nothing up.
bool quit_hud(Plugin& p, const vise_draw_api_v1* draw)
{
    const double now = seconds();
    QuitPopup q = quit_state(p);
    if (q.stage == kQuitOff)
        return false;
    LogLines logs;

    // The game ran on (the script tick saw its frames go by): its pause menu
    // is closed, and the row lets go of the pause menu's commands. A popup
    // still up goes with it.
    if (q.page && q.menu_gone) {
        {
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            p.quit.page = false;
            if (p.quit.stage == kQuitAsk || p.quit.stage == kQuitRefused || p.quit.stage == kQuitLeaving ||
                p.quit.stage == kQuitQuitting) {
                logs.push_back({VISE_LOG_INFO, std::string("Save & Quit: the game closed its pause menu (its Menu "
                                                           "button) while ") + stage_name(p.quit.stage) +
                                                   ": the popup closed"});
                p.quit.stage = kQuitOff;
            }
            q = p.quit;
        }
        let_go_quit_page(p, false);
        write_logs(logs);
        logs.clear();
        if (q.stage == kQuitOff)
            return false;
    }

    // The game closes (the tick saw the save on disk): the overlay thread
    // tells it too, in case the tick stands still (the pause menu opened again).
    if (q.stage == kQuitClosing && now >= q.until && !p.quit_closed.exchange(true)) {
        const HWND window = game_window();
        const bool posted = window && PostMessageW(window, WM_CLOSE, 0, 0);
        write_log(posted ? VISE_LOG_INFO : VISE_LOG_WARN,
                  posted ? std::string("Save & Quit: the game closes now (its window's close)")
                         : "Save & Quit: the game's window didn't take the close (Windows error " +
                               std::to_string(GetLastError()) + "); close the game yourself, the save is done");
    }

    // Quit anyway: the game should be gone by now. Still here, the popup says
    // it didn't close, with Ok.
    if (q.stage == kQuitQuitting && !q.close_failed && now - q.since >= kQuitCloseWait) {
        {
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            if (p.quit.stage == kQuitQuitting && !p.quit.close_failed) {
                p.quit.close_failed = true;
                p.quit.button = 0;
            }
            q = p.quit;
        }
        write_log(VISE_LOG_WARN, "Save & Quit: the game didn't close within " +
                                     std::to_string(static_cast<int>(kQuitCloseWait)) +
                                     " s of Quit anyway; the popup says so");
    }

    // A note's time is up.
    if (q.stage == kQuitFailed && now >= q.until) {
        std::lock_guard<std::mutex> lock(p.quit_mutex);
        if (p.quit.stage == kQuitFailed && p.quit.until == q.until)
            p.quit.stage = kQuitOff;
        return false;
    }

    const WORD buttons = pad_buttons(p.pad, now);

    // Closed (Ok, Cancel, B): the pause menu gets its commands once the keys
    // that closed the popup were let go a moment, so the same press doesn't
    // go back to the pause menu as well.
    if (q.stage == kQuitLeaving) {
        bool held = (buttons & (XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_START)) != 0;
        for (const auto& k : p.keys)
            held = held || key_down(k.first);
        held = held || key_down(VK_LBUTTON) || key_down(VK_RBUTTON);
        p.pad.prev = buttons;
        p.events.clear();
        if (held) {
            p.quit_let_go_at = 0.0;
        } else if (p.quit_let_go_at == 0.0) {
            p.quit_let_go_at = now;
        } else if (now - p.quit_let_go_at >= 0.12) {
            bool back = false;
            {
                std::lock_guard<std::mutex> lock(p.quit_mutex);
                if (p.quit.stage == kQuitLeaving && p.quit.page) {
                    p.quit.stage = kQuitOff;
                    p.quit.page = false;
                    back = true;
                }
            }
            if (back)
                let_go_quit_page(p, true);
            return false;
        }
        return true;
    }

    const bool popup =
        q.stage == kQuitAsk || q.stage == kQuitRefused || q.stage == kQuitResuming || q.stage == kQuitQuitting;
    if (popup)
        track_device(p, buttons);
    const bool f10_open = popup && vodka_settings_take(p, buttons, now);
    if (popup && !f10_open) {
        int pick = -1;
        const std::vector<Act> acts = quit_input(p, draw, buttons, now, pick);
        QuitDo todo = kQuitStay;
        std::string quit_why;   // Quit anyway: why it couldn't save
        {
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            QuitPopup& Q = p.quit;
            if (Q.stage == q.stage) {
                if (pick >= 0 && pick < static_cast<int>(quit_buttons(Q).size()))
                    Q.button = pick;
                for (const Act act : acts) {
                    todo = quit_act(Q, act);
                    if (todo != kQuitStay)
                        break;
                }
                if (todo == kQuitGoBack) {
                    logs.push_back({VISE_LOG_INFO, std::string("Save & Quit: back to the pause menu (from ") +
                                                       stage_name(Q.stage) + ")"});
                    Q.stage = kQuitLeaving;
                    Q.since = now;
                    p.quit_let_go_at = 0.0;
                }
                if (todo == kQuitGoQuit) {
                    quit_why = Q.stage == kQuitRefused ? "it can't save: " + Q.refusal.why
                                                       : "the last try didn't save: " + Q.tried_why;
                    Q.stage = kQuitQuitting;
                    Q.since = now;
                    Q.button = 0;
                    Q.close_failed = false;
                }
            }
            q = Q;
        }
        if (todo == kQuitGoQuit) {
            // Quit anyway: the game's window is told to close now, from the
            // pause menu (VODKA ends the game; no save is made). The popup
            // keeps the pause menu's commands while it goes.
            p.quit_closed = true;
            const HWND window = game_window();
            const bool posted = window && PostMessageW(window, WM_CLOSE, 0, 0);
            const DWORD error = posted ? 0 : GetLastError();
            if (!posted) {
                std::lock_guard<std::mutex> lock(p.quit_mutex);
                if (p.quit.stage == kQuitQuitting)
                    p.quit.close_failed = true;
                q = p.quit;
            }
            // The autosaves as they are now, for the log: none should follow.
            const std::vector<std::wstring> folders = saves_folders();
            std::string where;
            for (const AutosaveBox& b : autosaves(folders))
                where += (where.empty() ? "" : ", ") + utf8(leaf(b.path)) + " at v" + std::to_string(b.version);
            logs.push_back({posted ? VISE_LOG_INFO : VISE_LOG_WARN,
                            "Save & Quit: Quit anyway pressed (" + quit_why + "): " +
                                (posted    ? std::string("the game closes without saving (its window's close)")
                                 : !window ? std::string("the game's window wasn't found: the popup asks for the game "
                                                         "to be closed by hand")
                                           : "the game's window didn't take the close (Windows error " +
                                                 std::to_string(error) + "): the popup asks for the game to be closed "
                                                                         "by hand") +
                                "; the autosave now: " +
                                (folders.empty() ? std::string("no saves folder found")
                                                 : where.empty() ? std::string("none yet")
                                                                 : where)});
        }
        if (todo == kQuitGoSave) {
            // The autosaves as they are now (the game is paused: none is
            // written meanwhile), then the pause menu closes.
            const std::vector<std::wstring> folders = saves_folders();
            const std::vector<AutosaveBox> before = autosaves(folders);
            const bool front = game_in_front();
            const uint32_t vk = vodka_menu_key(p.quit_controls);
            {
                std::lock_guard<std::mutex> lock(p.quit_mutex);
                if (p.quit.stage == kQuitAsk) {
                    p.quit.stage = kQuitResuming;
                    p.quit.since = now;
                    p.quit_before = before;
                    p.quit_have_saves = !folders.empty();
                }
                q = p.quit;
            }
            std::string where;
            for (const AutosaveBox& b : before)
                where += (where.empty() ? "" : ", ") + utf8(leaf(b.path)) + " at v" + std::to_string(b.version);
            if (vk && front) {
                p.menu_vk = vk;
                p.menu_quiet_until = now + 0.6;
                tap_key(vk);
            }
            logs.push_back({VISE_LOG_INFO,
                            std::string("Save & Quit pressed: ") +
                                (vk && front ? "the pause menu closes (" + key_cap(vk, p.quit_layouts) +
                                                   ", VODKA's Menu key, pressed for the game)"
                                             : !vk ? std::string("VODKA has no key for Menu: the popup asks for the "
                                                                 "pause menu to be closed")
                                                   : std::string("the game's window isn't in front: the popup asks "
                                                                 "for the pause menu to be closed")) +
                                "; the autosave now: " +
                                (folders.empty() ? std::string("no saves folder found (VISE's count of saves goes)")
                                                 : where.empty() ? std::string("none yet")
                                                                 : where)});
        }
        write_logs(logs);
        logs.clear();
    }
    if (f10_open)
        return true;   // VODKA's settings (F10) show while they are open: the popup steps aside
    if (draw->size < offsetof(vise_draw_api_v1, measure_text) + sizeof(void*) || !draw->draw_rect ||
        !draw->draw_rect_outline || !draw->draw_text || !draw->measure_text)
        return true;
    if (q.stage == kQuitOff)
        return false;
    q.pad = p.pad_used.load(std::memory_order_relaxed);
    p.quit_layout = draw_quit(overlay_painter(p, draw), draw->viewport_width, draw->viewport_height, q, now);
    return true;
}

// The overlay thread, every frame: the page's keys and buttons, then the page.
void VISE_CALL on_hud(void* user, const vise_draw_api_v1* draw)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p || !draw)
        return;
    std::lock_guard<std::mutex> lock(p->mutex);
    wheel_hook_while(*p, p->open && !p->closing);
    if (quit_hud(*p, draw))
        return;   // Save & Quit's popup or note is up (the page can't be: one pause row at a time)
    if (!p->open && !p->closing)
        return;
    if (const uint32_t frames = p->ran.exchange(0)) {
        close_with_menu(*p, frames);
        return;
    }
    const double now = seconds();
    const WORD buttons = pad_buttons(p->pad, now);
    if (p->closing) {
        // The pause menu gets its commands back once the keys that close the
        // page were let go a moment: the same press must not go back there.
        // (A closes it too now: Ok on the way out; a click, the mouse's buttons.)
        bool held = (buttons & (XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_X | XINPUT_GAMEPAD_Y |
                                XINPUT_GAMEPAD_START)) != 0;
        for (const auto& k : p->keys)
            held = held || key_down(k.first);
        held = held || key_down(VK_LBUTTON) || key_down(VK_RBUTTON);
        if (held)
            p->let_go_at = 0.0;
        else if (p->let_go_at == 0.0)
            p->let_go_at = now;
        else if (now - p->let_go_at >= 0.12)
            finish_close(*p);
        p->pad.prev = buttons;
        p->events.clear();
        return;
    }
    track_device(*p, buttons);
    const bool f10_open = vodka_settings_take(*p, buttons, now);
    if (!f10_open) {
        take_keys(*p, now);
        // A key let go while its message went astray counts again too.
        p->wait_up.erase(std::remove_if(p->wait_up.begin(), p->wait_up.end(), [](uint32_t vk) { return !key_down(vk); }),
                         p->wait_up.end());
        take_pad(*p, buttons, now);
        take_mouse(*p, draw, now);
    }
    // A mod's settings shown (its Settings tab) and closed go to the log too.
    if (p->page.mode != p->mode_said || (p->page.mode == kWindow && p->page.mod != p->mod_said)) {
        if (p->page.mode == kWindow && !p->page.mods.empty())
            write_log(VISE_LOG_INFO, "settings shown: " + p->page.mods[static_cast<std::size_t>(p->page.mod)].name);
        else if (p->mode_said == kWindow)
            write_log(VISE_LOG_INFO, "settings closed: the info again");
        p->mode_said = p->page.mode;
        p->mod_said = p->page.mod;
    }
    // What the page says goes to the log too (a refused key, a swap).
    if (p->page.status != p->said) {
        p->said = p->page.status;
        if (!p->said.empty())
            write_log(VISE_LOG_INFO, "page says: " + p->said);
    }
    if (p->page.close) {
        start_close(*p);
        return;
    }
    if (f10_open && !can_clip(draw))
        return;   // VODKA's settings (F10) show while they are open: the page steps aside (a VISE before 0.9)
    if (draw->size < offsetof(vise_draw_api_v1, measure_text) + sizeof(void*) || !draw->draw_rect ||
        !draw->draw_rect_outline || !draw->draw_text || !draw->measure_text)
        return;
    p->page.pad = p->pad_used.load(std::memory_order_relaxed);
    const Painter paint = overlay_painter(*p, draw);
    const float W = draw->viewport_width, H = draw->viewport_height;
    if (!f10_open) {
        p->layout = draw_page(paint, W, H, p->page, now);
        return;
    }
    // VODKA's settings (F10) are open: the page stays, drawn around them
    // (VISE draws over VODKA: not where they are) and dimmed, as they have
    // the keys, the mouse and the pad.
    const int percent = vodka_menu_percent(*p, now);
    const Box hole = vodka_settings_box(W, H, percent);
    if (!p->f10_around_told) {
        p->f10_around_told = true;
        char line[200];
        std::snprintf(line, sizeof line,
                      "the page stays up around VODKA's settings: %.0f x %.0f at %.0f, %.0f (their size %d%%, on a "
                      "%.0f x %.0f screen); logged once",
                      hole.w, hole.h, hole.x, hole.y, percent, W, H);
        write_log(VISE_LOG_INFO, line);
    }
    for (const Box& band : bands_around(hole, W, H)) {
        draw->push_clip_rect(draw->ctx, static_cast<float>(band.x), static_cast<float>(band.y),
                             static_cast<float>(band.w), static_cast<float>(band.h));
        p->layout = draw_page(paint, W, H, p->page, now);
        paint.fill(band, {0.0f, 0.0f, 0.0f, kAroundDim}, 0.0f);
        draw->pop_clip_rect(draw->ctx);
    }
}

// An event for the scripts, from any thread: VISE queues it, and they get it
// at their next tick (none while the pause menu is up).
void emit_event(Plugin& p, const std::string& name, const std::string& json)
{
    if (!p.have_emit)
        return;
    const vise_status_t status = p.host->emit_event(p.host->ctx, {name.data(), name.size()},
                                                    {json.data(), json.size()}, VISE_EVENT_EMIT_DEFERRED);
    if (status != VISE_OK)
        write_log(VISE_LOG_WARN, "the event " + name + " could not be sent (" + status_name(status) + ")");
}

// Street Scene's race script asked for its settings (it loaded): they go to
// it from its storage file, unless its phone app's script is there to send
// them.
void send_street(Plugin& p)
{
    if (p.runner.empty())
        return;
    const std::wstring scripts = p.runner + L"\\scripts";
    if (GetFileAttributesW((scripts + L"\\" + from_utf8(kStreetApp)).c_str()) != INVALID_FILE_ATTRIBUTES) {
        write_log(VISE_LOG_INFO, std::string("Street Scene's race script asked for its settings: its phone app (") +
                                     kStreetApp + ") sends them");
        return;
    }
    const std::wstring file = street_file(scripts);
    const auto bytes = read_file(file);
    if (bytes && !json_members(*bytes))
        write_log(VISE_LOG_WARN, "Street Scene: '" + utf8(file) + "' isn't the JSON it should be: its race script "
                                 "gets its defaults");
    const std::string payload = street_payload(bytes ? *bytes : std::string{});
    emit_event(p, "street_race:settings", payload);
    write_log(VISE_LOG_INFO, "Street Scene's race script asked for its settings: sent " + payload +
                                 (bytes ? std::string{} : std::string(" (its defaults: no settings file yet)")));
}

// The script thread: Street Scene's race script's events.
void VISE_CALL on_event(void* user, vise_str_view_t name, vise_str_view_t payload)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p || g_plugin != p || !name.data)
        return;
    const std::string event(name.data, name.len);
    if (event == "street_race:hello") {
        if (!p->street_alive.exchange(true))
            write_log(VISE_LOG_INFO, "Street Scene's race script runs: Call for a Race goes on the phone's home");
        send_street(*p);
    } else if (event == "street_race:rep") {
        auto texts = street_rep_texts(payload.data ? std::string(payload.data, payload.len) : std::string{});
        if (texts.first.empty())
            return;
        std::lock_guard<std::mutex> lock(p->street_mutex);
        p->street_rep = std::move(texts);
    }
}

// The game window's thread: keys go to the overlay thread while the page is up.
void VISE_CALL on_key(void* user, uint32_t vk, int32_t down, uint32_t modifiers)
{
    auto* p = static_cast<Plugin*>(user);
    if (p && down && !(modifiers & VISE_KEY_MOD_REPEAT))
        p->pad_used.store(false, std::memory_order_relaxed);   // a key: the keyboard is what is used now
    if (!p || (!p->consuming.load() && !p->quit_consuming.load()))
        return;
    std::lock_guard<std::mutex> lock(p->mutex);
    if ((!p->open && !p->quit_consuming.load()) || p->events.size() >= 64)
        return;
    p->events.push_back({vk, down != 0, (modifiers & VISE_KEY_MOD_REPEAT) != 0,
                         modifiers & (VISE_KEY_MOD_SHIFT | VISE_KEY_MOD_CTRL | VISE_KEY_MOD_ALT)});
}

// How recently the frame count moved for a pick of the row not to be one: the
// game runs then, and no pause menu is up. A real pick comes some time after
// the pause menu opened (Map has its focus first).
constexpr double kGameRuns = 0.3;

// A/Enter on the row: the page opens, and the pause menu's commands go to it.
int32_t VISE_CALL on_select(void* user, vise_handle_t entry)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p)
        return 0;
    // VISE keeps the row's focus after the game closed its pause menu with
    // the row highlighted, and gives the row the Accept of other screens: the
    // phone's apps. The game runs then (its frame count moves); 0 sends the
    // Accept on to the game, and the app opens.
    const double moved = p->frame_moved_at.load();
    if (moved > 0.0 && seconds() - moved < kGameRuns) {
        if (!p->told_passed.exchange(true))
            write_log(VISE_LOG_INFO, "an Accept came to the row while the game runs (VISE kept the row's focus after "
                                     "the pause menu closed): it went on to the game, and the page stays closed "
                                     "(logged once)");
        return 0;
    }
    // The mods installed, the keyboard and VODKA's keys as they are now.
    Env env;
    env.layouts = keyboard_layouts();
    env.controls = vodka_controls(p->runner);
    env.read = [](const std::wstring& path) { return read_file(path); };
    env.write = [](const std::wstring& path, const std::string& bytes, std::string* error) {
        return write_file(path, bytes, error);
    };
    env.log = [](const std::string& text) { write_log(VISE_LOG_INFO, text); };
    env.list = [](const std::wstring& folder) { return list_folder(folder); };
    const auto files = std::make_shared<const std::vector<std::wstring>>(loaded_files());
    env.loaded = [files](const std::wstring& path) { return is_loaded(*files, path); };
    env.version = [](const std::wstring& path) { return file_version(path); };
    env.size = [](const std::wstring& path) { return file_size(path); };
    env.head = [](const std::wstring& path, DWORD n) { return read_head(path, n); };
    env.tail = [](const std::wstring& path, DWORD n) { return read_tail(path, n); };
    env.move = [](const std::wstring& from, const std::wstring& to, std::string* error) {
        return move_path(from, to, error);
    };
    env.open_link = [](const std::string& url) { return open_link(url); };
    env.restart = [p](std::string* error) { return restart_game(*p, error); };
    if (!p->root.empty())
        env.backups = p->root + L"\\" + kOwnFolder + L"\\backups";
    env.backed_up = p->backed_up;
    env.turned = p->turned;
    env.off = p->off;
    env.emit = [p](const std::string& name, const std::string& json) { emit_event(*p, name, json); };
    env.street_rep = [p] {
        std::lock_guard<std::mutex> lock(p->street_mutex);
        return p->street_rep;
    };
    env.vise_keys = vise_own_keys_in(p->runner, parent(p->self));   // 3.5.2: VISE's own keys (F4 opens its menu too)
    Places at;
    at.user_mods = p->root;
    at.homes = settings_homes();
    const std::wstring exe_dir = parent(module_path(nullptr));
    if (!exe_dir.empty())
        at.runner_mods = exe_dir + L"\\mods";
    else if (!p->runner.empty())
        at.runner_mods = p->runner + L"\\mods";
    at.plugins = parent(p->self);
    at.self = leaf(p->self);
    {
        std::lock_guard<std::mutex> lock(p->mutex);
        at.turned = *p->turned;
    }
    if (!p->runner.empty()) {
        at.scripts = p->runner + L"\\scripts";
        at.vise_own = vise_own_plugins(read_file(p->runner + L"\\vise-bundle.json"));
        at.vise_log = read_head(p->runner + L"\\vise.log", 512 * 1024);
    } else {
        at.vise_own = vise_own_plugins(std::nullopt);
    }
    const double started = seconds();
    std::vector<ModRow> mods = find_mods(at, env);
    std::string names;
    for (const ModRow& m : mods) {
        int settings = 0;
        for (const Row& r : m.rows)
            settings += r.kind == Row::kHeading || r.kind == Row::kDefaults || r.kind == Row::kUndo ||
                                r.kind == Row::kInfo || r.kind == Row::kAction
                            ? 0
                            : 1;
        names += (names.empty() ? "" : ", ") + m.name + (m.version.empty() ? "" : " " + m.version) +
                 (!m.on ? " (off)" : m.running ? "" : " (not running)") + (settings ? ": " + std::to_string(settings) + " settings" : "");
    }
    char took[32];
    std::snprintf(took, sizeof took, "%.0f ms", (seconds() - started) * 1000.0);
    const std::size_t count = mods.size();
    int kept = 0;
    {
        std::lock_guard<std::mutex> lock(p->mutex);
        p->page = Page{};
        p->said.clear();
        p->page.mods = std::move(mods);
        p->page.root = p->root;
        p->page.layouts = env.layouts;
        p->keys = menu_keys(env.controls);
        p->page.back_key = back_key_name(p->keys);
        p->page.alt_key = alt_key_name(p->keys, p->page.layouts);
        p->env = std::move(env);
        // What was changed and not saved when it closed on the Menu button.
        if (!p->pending.empty()) {
            kept = apply_pending(p->page, p->pending, p->env);
            p->pending.clear();
            if (kept > 0)
                say(p->page,
                    std::to_string(kept) + (kept == 1 ? " mod has changes" : " mods have changes") +
                        " from before, not saved yet.",
                    kPlain);
        }
        p->layout = PageLayout{};
        p->mouse_seen = false;
        std::tie(p->mouse_left, p->mouse_right) = mouse_buttons();   // held now: a click once let go
        p->events.clear();
        p->wait_up.clear();
        for (const auto& k : p->keys) {
            if (key_down(k.first) && std::find(p->wait_up.begin(), p->wait_up.end(), k.first) == p->wait_up.end())
                p->wait_up.push_back(k.first);
        }
        // Buttons held now (A, which picked the row) count once let go.
        p->pad.prev = pad_buttons(p->pad, seconds());
        p->pad.held = -1;
        // What picked the row is what is used now: the pad's A, or a key or
        // a click (VODKA makes them the game's A).
        const auto [left, right] = mouse_buttons();
        if (p->pad.prev & XINPUT_GAMEPAD_A)
            p->pad_used = true;
        else if (!p->wait_up.empty() || left || right)
            p->pad_used = false;
        p->device_buttons = p->pad.prev;
        p->page.pad = p->pad_used.load();
        p->open = true;
        p->closing = false;
    }
    p->consuming = true;
    p->ran = 0;
    p->openings.fetch_add(1);
    p->watching = p->have_tick;
    const vise_status_t status = p->host->set_pause_page_active(p->host->ctx, entry, 1);
    if (status != VISE_OK) {
        write_log(VISE_LOG_WARN, std::string("the page could not take the pause menu's buttons (") +
                                     status_name(status) + "); it stays closed");
        p->watching = false;
        p->consuming = false;
        std::lock_guard<std::mutex> lock(p->mutex);
        p->open = false;
        return 1;
    }
    write_log(VISE_LOG_INFO, "page opened: " + std::to_string(count) + " mod(s) found in " + took +
                                 (names.empty() ? std::string{} : " (" + names + ")") +
                                 (kept ? "; the changes of " + std::to_string(kept) + " not saved before are back"
                                       : std::string{}));
    return 1;
}

// A/Enter on Save & Quit: the question, or why the game can't save now
// (from the script tick's last reading, just before the pause menu opened).
int32_t VISE_CALL on_quit_select(void* user, vise_handle_t entry)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p)
        return 0;
    // An Accept while the game runs: not a pick of the row (see on_select).
    const double moved = p->frame_moved_at.load();
    if (moved > 0.0 && seconds() - moved < kGameRuns)
        return 0;
    const double now = seconds();
    QuitPopup was;
    SaveCheck check;
    {
        std::lock_guard<std::mutex> lock(p->quit_mutex);
        was = p->quit;
        check = p->check;
    }
    if (was.stage != kQuitOff && was.stage != kQuitFailed) {
        write_log(VISE_LOG_INFO, std::string("Save & Quit picked while ") + stage_name(was.stage) + ": nothing more");
        return 1;
    }
    const std::optional<Refusal> refusal = save_refusal(check);
    bool tried = false;
    p->quit_closed = false;   // a close told to the game before (Quit anyway that didn't close) is over
    {
        std::lock_guard<std::mutex> lock(p->mutex);
        if (p->open || p->closing)
            return 1;   // Manage Mods' page has the pause menu's commands
        p->quit_controls = vodka_controls(p->runner);
        p->quit_layouts = keyboard_layouts();
        p->keys = menu_keys(p->quit_controls);
        p->events.clear();
        p->wait_up.clear();
        for (const auto& k : p->keys) {
            if (key_down(k.first) && std::find(p->wait_up.begin(), p->wait_up.end(), k.first) == p->wait_up.end())
                p->wait_up.push_back(k.first);
        }
        p->pad.prev = pad_buttons(p->pad, now);   // A, which picked the row, counts once let go
        p->pad.held = -1;
        p->mouse_seen = false;
        std::tie(p->mouse_left, p->mouse_right) = mouse_buttons();
        // What picked the row is what is used now (3.3.0).
        if (p->pad.prev & XINPUT_GAMEPAD_A)
            p->pad_used = true;
        else if (!p->wait_up.empty() || p->mouse_left || p->mouse_right)
            p->pad_used = false;
        p->device_buttons = p->pad.prev;
        p->quit_layout = QuitLayout{};
        p->quit_let_go_at = 0.0;
        const uint32_t menu = vodka_menu_key(p->quit_controls);
        std::lock_guard<std::mutex> lock2(p->quit_mutex);
        QuitPopup& q = p->quit;
        q = QuitPopup{};
        q.stage = refusal ? kQuitRefused : kQuitAsk;
        q.refusal = refusal ? *refusal : Refusal{};
        q.back_key = back_key_name(p->keys) == "Esc" ? "Esc" : "Backspace";
        q.menu_key = menu ? key_cap(menu, p->quit_layouts) : std::string{};
        q.pad = p->pad_used.load();
        q.since = now;
        q.page = true;
        q.tried = p->quit_tried;
        q.tried_why = p->quit_tried_why;
        tried = q.tried;
    }
    p->quit_consuming = true;
    const vise_status_t status = p->host->set_pause_page_active(p->host->ctx, entry, 1);
    if (status != VISE_OK) {
        write_log(VISE_LOG_WARN, std::string("Save & Quit: the popup could not take the pause menu's buttons (") +
                                     status_name(status) + "); it stays closed");
        p->quit_consuming = false;
        std::lock_guard<std::mutex> lock(p->quit_mutex);
        p->quit = QuitPopup{};
        return 1;
    }
    write_log(VISE_LOG_INFO, std::string("Save & Quit picked: ") + check_words(check) +
                                 (refusal ? "; the game can't save now: " + refusal->why : std::string("; asks first")) +
                                 (refusal ? "; Ok or Quit anyway"
                                  : tried ? "; Quit anyway offered too (a try didn't save)"
                                          : ""));
    return 1;
}

// The pause menu's commands while the popup is up: all its own. The Menu key
// isn't one of them: the game takes it past VISE's router (run sq4: none came
// after Save & Quit pressed it, and the pause menu closed 0.5 s on).
int32_t VISE_CALL on_quit_command(void* user, vise_handle_t, const vise_pause_command_v1*)
{
    auto* p = static_cast<Plugin*>(user);
    return p && p->quit_consuming.load() ? 1 : 0;
}

// Puts Save & Quit in the pause menu, right below Manage Mods: VISE_OK, or why not.
vise_status_t add_quit_row(Plugin& p)
{
    vise_pause_entry_desc_v1 desc{};
    desc.size = sizeof desc;
    desc.flags = 0;
    desc.label = {kQuitLabel, sizeof kQuitLabel - 1};
    desc.on_select = &on_quit_select;
    desc.on_command = &on_quit_command;
    desc.user = &p;
    vise_handle_t entry{};
    const vise_status_t status = p.host->register_pause_entry(p.host->ctx, &desc, &entry);
    if (status == VISE_OK) {
        p.quit_entry = entry;
        p.have_quit_entry = true;
    }
    return status;
}

// The game went on at least a few frames since this stage's first tick.
bool quit_ran_on(Plugin& p, uint32_t frame)
{
    if (!p.quit_tick_start) {
        p.quit_tick_start = true;
        p.quit_frame = frame;
        return false;
    }
    return frame - p.quit_frame >= 3u;
}

// Not saved after all: a note says why a while, and the game goes on.
void quit_fail(Plugin& p, const Refusal& r, const std::string& log)
{
    {
        std::lock_guard<std::mutex> lock(p.quit_mutex);
        p.quit.stage = kQuitFailed;
        p.quit.refusal = r;
        p.quit_tried = true;   // the next pick offers Quit anyway beside Save & Quit
        p.quit_tried_why = r.why;
        p.quit.since = seconds();
        p.quit.until = p.quit.since + kQuitNoteTime;
    }
    write_log(VISE_LOG_WARN, "Save & Quit: not saved, the game goes on: " + log);
}

// The script tick, after the frame count (Save & Quit's part): while nothing
// is up, whether the game could save now; with the popup up, whether the game
// went on behind it; once Save & Quit was pressed, the save, and the game's
// close once the save is on disk.
void quit_tick(Plugin& p, uint32_t frame, double dt)
{
    if (!p.have_quit_entry.load())
        return;
    const double now = seconds();
    QuitStage stage;
    {
        std::lock_guard<std::mutex> lock(p.quit_mutex);
        stage = p.quit.stage;
    }
    if (stage != p.quit_tick_stage) {
        p.quit_tick_stage = stage;
        p.quit_tick_start = false;   // each stage's frames from its own first tick
    }
    switch (stage) {
    case kQuitOff:
    case kQuitFailed:
    case kQuitLeaving:
        if (now - p.check_at >= 0.2 || p.check_at == 0.0) {
            const SaveCheck c = read_check(p);
            p.check_at = now;
            const std::string words = check_words(c);
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            p.check = c;
            if (words != p.check_said) {
                p.check_said = words;
                p.check_changed = true;
            }
        }
        if (p.check_changed) {
            // What it reads now, in the log as it changes (a few times a minute at most).
            if (now - p.check_logged_at >= 10.0) {
                p.check_logged_at = now;
                p.check_changed = false;
                std::string words;
                {
                    std::lock_guard<std::mutex> lock(p.quit_mutex);
                    words = p.check_said;
                }
                const std::string place = player_place(p);
                write_log(VISE_LOG_INFO, "Save & Quit reads: " + words + (place.empty() ? "" : " (" + place + ")"));
            }
        }
        return;
    case kQuitAsk:
    case kQuitRefused:
    case kQuitQuitting:
        // The game runs behind the popup: it closed its pause menu.
        if (quit_ran_on(p, frame)) {
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            p.quit.menu_gone = true;
        }
        return;
    case kQuitResuming: {
        if (!quit_ran_on(p, frame))
            return;
        double waited = 0.0;
        {
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            p.quit.menu_gone = true;
            waited = now - p.quit.since;
        }
        // The pause menu is closed: once more whether the game can save, then the save.
        const SaveCheck c = read_check(p);
        {
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            p.check = c;
        }
        if (const auto r = save_refusal(c)) {
            quit_fail(p, *r, "it can't save now (" + check_words(c) + ")");
            return;
        }
        vise_native_ctx_v1 call{};
        p.quit_have_writes = native(p, kSaveWrites, "VISE::_STORY_SAVE_WRITE_COUNT", {}, call);
        p.quit_writes = p.quit_have_writes ? call.returns[0] : 0;
        p.quit_writes_at = 0.0;
        const bool asked = native(p, kRequestSave, "MISC::_REQUEST_SCRIPT_SAVE", {}, call);
        const bool taken = asked && truth(call);
        if (!taken) {
            quit_fail(p, {"The game didn't take the save.", "Move to a peaceful area to be able to save."},
                      asked ? "MISC::_REQUEST_SCRIPT_SAVE said no" : "VISE refused MISC::_REQUEST_SCRIPT_SAVE");
            return;
        }
        p.quit_played = 0.0;
        p.quit_next_look = 0.0;
        p.quit_new.clear();
        p.quit_new_version = 0;
        p.quit_new_bytes = 0;
        p.quit_steady_since = 0.0;
        {
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            if (p.quit.stage == kQuitResuming) {
                p.quit.stage = kQuitSaving;
                p.quit.since = now;
            }
        }
        const std::string place = player_place(p);
        char after[48];
        std::snprintf(after, sizeof after, "the pause menu closed %.1f s after the press; ", waited);
        write_log(VISE_LOG_INFO, "Save & Quit: the game took the save (" + std::string(after) + check_words(c) +
                                     (p.quit_have_writes ? "; VISE's count of story saves: " + std::to_string(p.quit_writes)
                                                         : std::string("; no count of saves from VISE")) +
                                     (place.empty() ? "" : "; " + place) + "); the game closes once it is on disk");
        return;
    }
    case kQuitSaving: {
        p.quit_played += std::clamp(dt, 0.0, 0.25);   // seconds of play (none while the pause menu is up)
        bool done = false;
        std::string how;
        if (now >= p.quit_next_look) {
            p.quit_next_look = now + 0.25;
            std::vector<AutosaveBox> before;
            bool have_saves = false;
            {
                std::lock_guard<std::mutex> lock(p.quit_mutex);
                before = p.quit_before;
                have_saves = p.quit_have_saves;
            }
            if (have_saves) {
                const std::vector<AutosaveBox> boxes = autosaves(saves_folders());
                if (const AutosaveBox* b = newer_autosave(before, boxes)) {
                    if (b->path != p.quit_new || b->version != p.quit_new_version || b->bytes != p.quit_new_bytes) {
                        if (p.quit_new_version == 0)
                            write_log(VISE_LOG_INFO, "Save & Quit: the save is coming in: " + utf8(leaf(b->path)) +
                                                         "\\v" + std::to_string(b->version) + " (" +
                                                         std::to_string(b->bytes) + " bytes so far)");
                        p.quit_new = b->path;
                        p.quit_new_version = b->version;
                        p.quit_new_bytes = b->bytes;
                        p.quit_steady_since = now;
                    } else if (b->bytes > 0 && now - p.quit_steady_since >= kQuitSteady) {
                        done = true;
                        how = utf8(leaf(b->path)) + "\\v" + std::to_string(b->version) + ", " +
                              std::to_string(b->bytes) + " bytes";
                    }
                }
            }
            if (!have_saves && p.quit_have_writes) {
                // No saves folder found: VISE's count of the story saves the
                // game sent to storage going up, and a moment more for the files.
                vise_native_ctx_v1 call{};
                if (native(p, kSaveWrites, "VISE::_STORY_SAVE_WRITE_COUNT", {}, call) && call.returns[0] > p.quit_writes) {
                    if (p.quit_writes_at == 0.0)
                        p.quit_writes_at = now;
                    else if (now - p.quit_writes_at >= 2.0) {
                        done = true;
                        how = "VISE counted the save (no saves folder found to look in)";
                    }
                }
            }
        }
        if (done) {
            {
                std::lock_guard<std::mutex> lock(p.quit_mutex);
                p.quit.stage = kQuitClosing;
                p.quit.since = now;
                p.quit.until = now + 0.6;
            }
            write_log(VISE_LOG_INFO, "Save & Quit: saved (" + how + "); the game closes");
            return;
        }
        if (p.quit_played >= kQuitSaveWait) {
            bool have_saves = false;
            {
                std::lock_guard<std::mutex> lock(p.quit_mutex);
                have_saves = p.quit_have_saves;
            }
            quit_fail(p, {"The save didn't reach the disk in time.", "Try again in a moment."},
                      "nothing on disk after " + std::to_string(static_cast<int>(kQuitSaveWait)) + " s of play" +
                          (have_saves ? std::string{} : std::string(" (no saves folder found; VISE's count stayed)")));
        }
        return;
    }
    case kQuitClosing: {
        double at = 0.0;
        {
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            at = p.quit.until;
        }
        if (now >= at && !p.quit_closed.exchange(true)) {
            const HWND window = game_window();
            const bool posted = window && PostMessageW(window, WM_CLOSE, 0, 0);
            write_log(posted ? VISE_LOG_INFO : VISE_LOG_WARN,
                      posted ? std::string("Save & Quit: the game closes now (its window's close)")
                             : "Save & Quit: the game's window didn't take the close (Windows error " +
                                   std::to_string(GetLastError()) + "); close the game yourself, the save is done");
        }
        return;
    }
    }
}

// The script tick: at its first run the row (once the game has loaded), then
// at each run the game's frame count: when it last moved (on_select), and
// while the page is up, whether the game went on behind it. Natives are
// called here only (VISE's script thread).
constexpr uint64_t kGetFrameCount = 0x030EFF3E882056A7ull;   // MISC::GET_FRAME_COUNT

// --------------------------------------------- Call for a Race (3.3.0) ----

// VISE's game UI table for native plugins (vise_core_get_gameui_api): the
// phone's tiles. False: this VISE has none (logged).
using GetGameUiApi = int(VISE_CALL*)(void* out_api, uint32_t api_size);

// The table, once: tried again every 2 seconds while VISE has none to give
// yet (30 times); one without phone tiles is given up on.
void get_gameui(Plugin& p, double now)
{
    if (p.have_gameui || p.gameui_refused || now < p.gameui_next)
        return;
    p.gameui_next = now + 2.0;
    HMODULE core = GetModuleHandleW(L"vise_core.dll");
    const auto get = core ? reinterpret_cast<GetGameUiApi>(GetProcAddress(core, "vise_core_get_gameui_api")) : nullptr;
    vise_gameui_api_v1 table{};
    const bool given = get && get(&table, static_cast<uint32_t>(sizeof table)) == 1;
    if (core && !get) {
        p.gameui_refused = true;
    } else if (given && (table.version != VISE_GAMEUI_API_VERSION || !table.ctx ||
                         table.size < offsetof(vise_gameui_api_v1, picture_rgba) + sizeof(void*) ||
                         !table.phone_app_add || !table.phone_app_remove || !table.phone_app_poll ||
                         !table.picture_rgba)) {
        p.gameui_refused = true;
    } else if (given) {
        p.gameui = table;
        p.have_gameui = true;
        return;
    } else if (++p.gameui_tries >= 30) {
        p.gameui_refused = true;
    }
    if (p.gameui_refused)
        write_log(VISE_LOG_WARN, "this VISE gives plugins no phone tiles (its game UI table" +
                                     std::string(given ? " is older: version " + std::to_string(table.version) + ", " +
                                                             std::to_string(table.size) + " bytes"
                                                       : " isn't there") +
                                     "): no Call for a Race tile on the phone");
}

constexpr char kRaceApp[] = "managemods_race_call";
constexpr char kRaceLabel[] = "Call for a Race";

void add_race_tile(Plugin& p, double now)
{
    if (!p.race_icon) {
        static const std::vector<uint8_t> icon = race_icon(128);   // drawn here: Street Scene's file isn't read
        uint64_t key = 0;
        const vise_status_t status =
            p.gameui.picture_rgba(p.gameui.ctx, kRaceApp, 128, 128, icon.data(), icon.size(), &key);
        if (status != VISE_OK || !key) {
            if (++p.race_tries == 30)
                write_log(VISE_LOG_INFO, std::string("Call for a Race: waiting to make the tile's icon (") +
                                             status_name(status) + ")");
            p.race_next = now + 1.0;
            return;
        }
        p.race_icon = key;
    }
    uint32_t id = 0;
    const vise_status_t status = p.gameui.phone_app_add(p.gameui.ctx, kRaceApp, kRaceLabel, p.race_icon, &id);
    if (id != 0 && (status == VISE_OK || status == VISE_ERR_UNAVAILABLE)) {
        p.race_tile = id;
        write_log(VISE_LOG_INFO, "Call for a Race: a tile on the phone's home (id " + std::to_string(id) + ")");
        return;
    }
    if (++p.race_tries == 30)
        write_log(VISE_LOG_INFO, std::string("Call for a Race: waiting to add the tile (") + status_name(status) + ")");
    p.race_next = now + (status == VISE_ERR_NOT_SUPPORTED ? 2.0 : 1.0);
}

// The script tick: the tile while Street Scene's race script runs (it said
// hello, and its file is still in the scripts folder: turned off, it goes);
// a tap sends it street_race:call, as the row of its settings did before.
void race_tile(Plugin& p)
{
    const double now = seconds();
    if (now >= p.race_check) {
        p.race_check = now + 2.0;
        const bool in_place = !p.runner.empty() &&
                              GetFileAttributesW((p.runner + L"\\scripts\\street_scene.luau").c_str()) !=
                                  INVALID_FILE_ATTRIBUTES;
        if (!in_place && p.street_alive.exchange(false))
            write_log(VISE_LOG_INFO, "Street Scene's race script is no longer in the scripts folder: Call for a Race "
                                     "leaves the phone");
    }
    if (!p.street_alive.load()) {
        if (p.race_tile && p.have_gameui) {
            const vise_status_t status = p.gameui.phone_app_remove(p.gameui.ctx, p.race_tile);
            write_log(VISE_LOG_INFO, std::string("Call for a Race: the tile is gone from the phone (") +
                                         status_name(status) + ")");
            p.race_tile = 0;
        }
        return;
    }
    get_gameui(p, now);
    if (!p.have_gameui)
        return;
    if (!p.race_tile) {
        if (now >= p.race_next)
            add_race_tile(p, now);
        return;
    }
    uint32_t opened = 0;
    if (p.gameui.phone_app_poll(p.gameui.ctx, p.race_tile, &opened) == VISE_OK && opened != 0) {
        emit_event(p, "street_race:call", std::string());
        write_log(VISE_LOG_INFO, "Call for a Race tapped on the phone: sent to Street Scene's race script");
    }
}

vise_status_t add_row(Plugin& p);

void VISE_CALL on_tick(void* user, double dt)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p)
        return;
    // The row, once the game has loaded (the top of this file says why).
    if (p->row_pending.exchange(false)) {
        const vise_status_t status = add_row(*p);
        if (status == VISE_OK)
            write_log(VISE_LOG_INFO, std::string("\"") + kRowLabel + "\" is in the pause menu now");
        else
            write_log(VISE_LOG_WARN, std::string("VISE refused the pause menu row (") + status_name(status) +
                                         "); Manage Mods is not in the pause menu");
        // Save & Quit, right below it (3.2.0).
        const vise_status_t quit = add_quit_row(*p);
        if (quit == VISE_OK)
            write_log(VISE_LOG_INFO, std::string("\"") + kQuitLabel + "\" is in the pause menu now, below \"" +
                                         kRowLabel + "\"");
        else
            write_log(VISE_LOG_WARN, std::string("VISE refused the Save & Quit row (") + status_name(quit) +
                                         "); Save & Quit is not in the pause menu");
    }
    if (g_plugin != p)
        return;   // a tick a moment past shutdown calls no native
    race_tile(*p);
    if (const double now = seconds(); now >= p->off_check) {
        p->off_check = now + 2.0;
        keep_off(*p->off, [](const std::string& text) { write_log(VISE_LOG_INFO, text); });
    }
    vise_native_ctx_v1 call{};
    call.size = sizeof call;
    if (p->host->invoke_native(p->host->ctx, kGetFrameCount, &call) != VISE_OK || call.return_count < 1) {
        if (!p->tick_failed) {
            p->tick_failed = true;
            write_log(VISE_LOG_WARN, "the game's frame count could not be read: if the game closes its pause menu "
                                     "behind the page, the page stays up until it is closed");
        }
        return;
    }
    const uint32_t frame = static_cast<uint32_t>(call.returns[0]);
    if (!p->tick_have_frame || frame != p->tick_frame)
        p->frame_moved_at.store(seconds());
    p->tick_frame = frame;
    p->tick_have_frame = true;
    quit_tick(*p, frame, dt);
    if (!p->watching.load())
        return;
    const uint32_t opening = p->openings.load();
    if (opening != p->tick_opening) {
        p->tick_opening = opening;
        p->tick_have_start = false;
    }
    if (!p->tick_have_start) {
        p->tick_have_start = true;
        p->tick_start = frame;
        return;
    }
    // A few frames, not one: the pause menu is up while it stands still.
    if (frame - p->tick_start >= 3u && p->ran.load() == 0)
        p->ran = frame - p->tick_start;
}

// The pause menu's commands while the page is up: all the page's.
int32_t VISE_CALL on_command(void* user, vise_handle_t, const vise_pause_command_v1* command)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p || !p->consuming.load())
        return 0;
    if (command) {
        std::lock_guard<std::mutex> lock(p->seen_mutex);
        if (p->seen.size() < 32 &&
            std::find(p->seen.begin(), p->seen.end(), command->event_rva) == p->seen.end()) {
            p->seen.push_back(command->event_rva);
            char line[160];
            std::snprintf(line, sizeof line,
                          "pause menu command 0x%llX (%s) kept from the pause menu while the page was up (logged once)",
                          static_cast<unsigned long long>(command->event_rva),
                          command->kind == VISE_PAUSE_CMD_ACCEPT ? "accept" : "other");
            write_log(VISE_LOG_INFO, line);
        }
    }
    return 1;
}

// Puts the row in the pause menu (a VISE pause entry): VISE_OK, or why not.
vise_status_t add_row(Plugin& p)
{
    vise_pause_entry_desc_v1 desc{};
    desc.size = sizeof desc;
    desc.flags = 0;
    desc.label = {kRowLabel, sizeof kRowLabel - 1};
    desc.on_select = &on_select;
    desc.on_command = &on_command;
    desc.user = &p;
    vise_handle_t entry{};
    const vise_status_t status = p.host->register_pause_entry(p.host->ctx, &desc, &entry);
    if (status == VISE_OK) {
        p.entry = entry;
        p.have_entry = true;
    }
    return status;
}

} // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info)
{
    if (!host || !info || host->abi_major != VISE_ABI_MAJOR ||
        host->size < offsetof(vise_host_api_v1, query_capability) + sizeof(host->query_capability) || !host->log ||
        !host->query_capability)
        return VISE_ERR_ABI_MISMATCH;
    static constexpr char name[] = "ManageMods";
    static constexpr char author[] = "ManageMods";
    info->size = sizeof(*info);
    info->abi_major = VISE_ABI_MAJOR;
    info->abi_minor = 0;   // the calls past 1.0 are checked one by one below
    info->name = {name, sizeof name - 1};
    info->version = {kVersion, std::char_traits<char>::length(kVersion)};
    info->author = {author, sizeof author - 1};

    if (g_plugin)
        return VISE_ERR_ALREADY_REGISTERED;
    auto* p = new (std::nothrow) Plugin();
    if (!p)
        return VISE_ERR_OUT_OF_MEMORY;
    p->host = host;
    p->root = mods_root();
    p->self = plugin_path();
    p->runner = p->self.empty() ? std::wstring{} : parent(parent(p->self));
    g_plugin = p;
    // Never unloaded: a callback of ours may run a moment past shutdown.
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                       reinterpret_cast<LPCWSTR>(&on_hud), &self);

    const std::string prefix = std::string("v") + kVersion + ": ";
    // Street Scene's race script gets its settings from here (2.1.0), with
    // the row or without it (events: VISE ABI 1.3).
    if (host->size >= offsetof(vise_host_api_v1, emit_event) + sizeof(void*) && host->subscribe_event &&
        host->unsubscribe_event && host->emit_event) {
        static constexpr char hello[] = "street_race:hello", rep[] = "street_race:rep";
        p->have_hello =
            host->subscribe_event(host->ctx, {hello, sizeof hello - 1}, &on_event, p, &p->hello_handle) == VISE_OK;
        p->have_rep = host->subscribe_event(host->ctx, {rep, sizeof rep - 1}, &on_event, p, &p->rep_handle) == VISE_OK;
        p->have_emit = true;
    }
    if (!p->have_hello && !p->runner.empty() &&
        GetFileAttributesW((p->runner + L"\\scripts\\street_scene.luau").c_str()) != INVALID_FILE_ATTRIBUTES)
        write_log(VISE_LOG_WARN, prefix + "VISE gave no events: Street Scene's race script can't get its settings "
                                          "from here");
    const bool calls = host->size >= offsetof(vise_host_api_v1, return_to_pause_entry) + sizeof(void*) &&
                       host->register_hud && host->unregister_hud && host->register_key && host->unregister_key &&
                       host->register_pause_entry && host->unregister_pause_entry && host->set_pause_page_active &&
                       host->return_to_pause_entry;
    if (!calls) {
        write_log(VISE_LOG_WARN, prefix + "this VISE has no pause menu rows for plugins (VISE ABI 1.5); Manage Mods "
                                          "is not in the pause menu");
        return VISE_OK;
    }
    int32_t present = 0;
    static constexpr char capability[] = "pause_menu";
    if (host->query_capability(host->ctx, {capability, sizeof capability - 1}, &present) != VISE_OK || !present) {
        write_log(VISE_LOG_WARN, prefix + "VISE's pause menu rows are off in this run (its log's game ui lines say "
                                          "why); Manage Mods is not in the pause menu");
        return VISE_OK;
    }
    // The backdrop's canvas (VISE's UI drawing table); a plain one without.
    if (HMODULE core = GetModuleHandleW(L"vise_core.dll")) {
        const auto get = reinterpret_cast<GetUiBridge>(GetProcAddress(core, "vise_core_get_ui_bridge"));
        UiBridge bridge;
        constexpr std::size_t needed = offsetof(UiBridge, destroy_canvas) + sizeof(bridge.destroy_canvas);
        if (get && get(&bridge, static_cast<uint32_t>(sizeof bridge)) == 1 && bridge.size >= needed &&
            bridge.create_canvas && bridge.update_canvas && bridge.draw_canvas && bridge.destroy_canvas) {
            p->bridge = bridge;
            p->have_bridge = true;
        }
    }
    p->have_hud = host->register_hud(host->ctx, &on_hud, p, &p->hud_handle) == VISE_OK;
    p->have_key = host->register_key(host->ctx, &on_key, p, &p->key_handle) == VISE_OK;
    // The tick watches the game's frames while the page is up (natives: ABI 1.1).
    if (host->size >= offsetof(vise_host_api_v1, invoke_native) + sizeof(void*) && host->register_tick &&
        host->unregister_tick && host->invoke_native)
        p->have_tick = host->register_tick(host->ctx, &on_tick, p, &p->tick_handle) == VISE_OK;
    if (!p->have_hud || !p->have_key) {
        write_log(VISE_LOG_WARN, prefix + "VISE gave no " + (p->have_hud ? "keys" : "overlay drawing") +
                                     "; Manage Mods is not in the pause menu");
        if (p->have_hud)
            host->unregister_hud(host->ctx, p->hud_handle);
        if (p->have_key)
            host->unregister_key(host->ctx, p->key_handle);
        if (p->have_tick)
            host->unregister_tick(host->ctx, p->tick_handle);
        p->have_hud = p->have_key = p->have_tick = false;
        return VISE_OK;
    }
    // The row waits for the first script tick, once the game has loaded (the
    // top of this file says why); without a tick it is added now.
    if (p->have_tick) {
        p->row_pending = true;
    } else {
        const vise_status_t status = add_row(*p);
        if (status != VISE_OK) {
            write_log(VISE_LOG_WARN, prefix + "VISE refused the pause menu row (" + status_name(status) +
                                         "); Manage Mods is not in the pause menu");
            return VISE_OK;
        }
    }
    const auto controls = vodka_controls(p->runner);
    write_log(VISE_LOG_INFO, prefix + "\"" + kRowLabel + "\" " +
                                 (p->have_tick ? "joins the pause menu, below Settings, with \"" + std::string(kQuitLabel) +
                                                   "\" below it, once the game has loaded"
                                               : "is in the pause menu, below Settings") +
                                 "; mods from '" + utf8(p->root) + "'; " +
                                 (controls.empty() ? std::string("VODKA's bindings.ini not read")
                                                   : "VODKA's bindings.ini has " + std::to_string(controls.size()) +
                                                         " keys") +
                                 (p->have_bridge ? "" : "; no canvas for the backdrop (a plain one is drawn)") +
                                 (p->have_tick ? "" : "; no script tick (the page can't see the game go on, and Save & Quit "
                                                       "isn't added: it saves on the tick)"));
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host)
{
    Plugin* p = g_plugin;
    if (!p || p->host != host)
        return;
    p->row_pending = false;   // a tick a moment past shutdown adds no row
    {
        // The wheel's hook goes (the overlay thread would remove it, if it
        // drew again).
        std::lock_guard<std::mutex> lock(p->mutex);
        if (g_wheel_hook) {
            g_wheel_counts.store(false, std::memory_order_relaxed);
            UnhookWindowsHookEx(g_wheel_hook);
            g_wheel_hook = nullptr;
        }
    }
    if (p->have_entry)
        (void)host->unregister_pause_entry(host->ctx, p->entry);
    if (p->have_quit_entry)
        (void)host->unregister_pause_entry(host->ctx, p->quit_entry);
    if (p->have_key)
        (void)host->unregister_key(host->ctx, p->key_handle);
    if (p->have_hud)
        (void)host->unregister_hud(host->ctx, p->hud_handle);
    if (p->have_tick)
        (void)host->unregister_tick(host->ctx, p->tick_handle);
    if (p->have_hello)
        (void)host->unsubscribe_event(host->ctx, p->hello_handle);
    if (p->have_rep)
        (void)host->unsubscribe_event(host->ctx, p->rep_handle);
    {
        // The backdrop goes back to VISE (it frees it once the GPU is done).
        std::lock_guard<std::mutex> lock(p->mutex);
        if (p->canvas && p->have_bridge) {
            p->bridge.destroy_canvas(p->bridge.ctx, p->canvas);
            p->canvas = 0;
        }
    }
    g_plugin = nullptr;
    // A callback may still be running on its thread: the plugin's memory
    // stays (the module is pinned as well).
    if (!p->have_key && !p->have_hud && !p->have_entry && !p->have_quit_entry && !p->have_tick && !p->have_hello &&
        !p->have_rep)
        delete p;
}

// ---------------------------------------- the start menu's door (3.4.0) ----
// Start Menu (a VODKA mod: its own menu over the game's start screen) opens
// the page from its Manage Mods row before the game has loaded, through the
// functions below (API 1). All are called on its one thread, only while its
// menu is up. VISE has loaded this plugin by then: the page finds the mods
// as it does in the game, and logs to VISE's log.

namespace {

// The pages Start Menu holds (one at a time, as it opens them).
std::vector<StartMenuPage*> g_start_pages;
// What the page turned on or off and the settings files it backed up, when
// VISE didn't load this plugin (shared with the game's page when it did).
std::shared_ptr<std::vector<std::wstring>> g_start_turned = std::make_shared<std::vector<std::wstring>>();
std::shared_ptr<std::vector<std::wstring>> g_start_backed_up = std::make_shared<std::vector<std::wstring>>();

StartMenuPage* start_page_of(void* handle)
{
    const auto it = std::find(g_start_pages.begin(), g_start_pages.end(), static_cast<StartMenuPage*>(handle));
    return it == g_start_pages.end() ? nullptr : *it;
}

// Opens a web page in the browser for Start Menu's window, on a thread of its
// own. False: not a web page.
bool open_link_for(const std::string& url, HWND owner)
{
    if (url.compare(0, 8, "https://") != 0)
        return false;
    const std::wstring wide = from_utf8(url);
    std::thread([wide, owner] {
        const HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        const HWND parent_window = owner && IsWindow(owner) ? owner : nullptr;
        const auto result = reinterpret_cast<INT_PTR>(
            ShellExecuteW(parent_window, L"open", wide.c_str(), nullptr, nullptr, SW_SHOWNORMAL));
        if (result <= 32)
            write_log(VISE_LOG_WARN, "the browser couldn't open " + utf8(wide) + " (" + std::to_string(result) + ")");
        if (SUCCEEDED(co))
            CoUninitialize();
    }).detach();
    return true;
}

// Save & Restart from the start menu: the restart helper waits for the game
// to end, then starts it the way it was started. Start Menu closes the game
// itself (no WM_CLOSE here) once the page says 2.
bool start_restart(const std::wstring& root, const std::wstring& self, std::string* error)
{
    const auto fail = [error](const std::string& why) {
        if (error)
            *error = why;
        return false;
    };
    if (self.empty())
        return fail("this plugin's file wasn't found");
    wchar_t system[MAX_PATH] = {};
    const UINT n = GetSystemDirectoryW(system, MAX_PATH);
    if (n == 0 || n >= MAX_PATH)
        return fail("Windows' folder wasn't found");
    const std::wstring log = root.empty() ? std::wstring{} : root + L"\\" + kOwnFolder + L"\\restart.log";
    const HelperLine start = game_start(log);
    std::string why;
    if (!start_restart_helper(std::wstring(system) + L"\\rundll32.exe", L"\"" + self + L"\",RestartGame ",
                              GetCurrentProcess(), start, &why))
        return fail("the restart helper couldn't start: " + why);
    restart_log(log, "restart: Save & Restart pressed in the start menu; Start Menu closes the game, and it starts "
                     "again once it has ended: " +
                         utf8(start.command));
    write_log(VISE_LOG_INFO, "Save & Restart from the start menu: Start Menu closes the game, and it starts again once "
                             "it has ended (" +
                                 (log.empty() ? std::string("no log") : "log: " + utf8(log)) + ")");
    return true;
}

StartMenuPage* open_start_page(int32_t flags, HWND owner)
{
    Plugin* p = g_plugin;
    const std::wstring self = p && !p->self.empty() ? p->self : plugin_path();
    const std::wstring root = p ? p->root : mods_root();
    const std::wstring runner = p && !p->runner.empty() ? p->runner : self.empty() ? std::wstring{} : parent(parent(self));
    Env env;
    env.layouts = keyboard_layouts();
    env.controls = vodka_controls(runner);
    env.read = [](const std::wstring& path) { return read_file(path); };
    env.write = [](const std::wstring& path, const std::string& bytes, std::string* error) {
        return write_file(path, bytes, error);
    };
    env.log = [](const std::string& text) { write_log(VISE_LOG_INFO, text); };
    env.list = [](const std::wstring& folder) { return list_folder(folder); };
    const auto files = std::make_shared<const std::vector<std::wstring>>(loaded_files());
    env.loaded = [files](const std::wstring& path) { return is_loaded(*files, path); };
    env.version = [](const std::wstring& path) { return file_version(path); };
    env.size = [](const std::wstring& path) { return file_size(path); };
    env.head = [](const std::wstring& path, DWORD n) { return read_head(path, n); };
    env.tail = [](const std::wstring& path, DWORD n) { return read_tail(path, n); };
    env.move = [](const std::wstring& from, const std::wstring& to, std::string* error) {
        return move_path(from, to, error);
    };
    env.open_link = [owner](const std::string& url) { return open_link_for(url, owner); };
    env.restart = [root, self](std::string* error) { return start_restart(root, self, error); };
    if (!root.empty())
        env.backups = root + L"\\" + kOwnFolder + L"\\backups";
    env.backed_up = p ? p->backed_up : g_start_backed_up;
    env.turned = p ? p->turned : g_start_turned;
    if (p)
        env.off = p->off;   // 3.5.3: the script tick looks after them once the game has loaded
    // No scripts run before the game has loaded: Street Scene's settings are
    // saved to its file only, and its race script reads them as it starts.
    env.emit = [](const std::string&, const std::string&) {};
    env.street_rep = [] { return std::pair<std::string, std::string>{}; };
    env.vise_keys = vise_own_keys_in(runner, parent(self));   // 3.5.2: VISE's own keys (F4 opens its menu too)
    Places at;
    at.user_mods = root;
    at.homes = settings_homes();
    const std::wstring exe_dir = parent(module_path(nullptr));
    if (!exe_dir.empty())
        at.runner_mods = exe_dir + L"\\mods";
    else if (!runner.empty())
        at.runner_mods = runner + L"\\mods";
    at.plugins = parent(self);
    at.self = leaf(self);
    if (p) {
        std::lock_guard<std::mutex> lock(p->mutex);
        at.turned = *p->turned;
    } else {
        at.turned = *g_start_turned;
    }
    if (!runner.empty()) {
        at.scripts = runner + L"\\scripts";
        at.vise_own = vise_own_plugins(read_file(runner + L"\\vise-bundle.json"));
        at.vise_log = read_head(runner + L"\\vise.log", 512 * 1024);
    } else {
        at.vise_own = vise_own_plugins(std::nullopt);
    }
    const double started = seconds();
    std::vector<ModRow> mods = find_mods(at, env);
    std::string names;
    for (const ModRow& m : mods)
        names += (names.empty() ? "" : ", ") + m.name + (m.version.empty() ? "" : " " + m.version) +
                 (!m.on ? " (off)" : m.running ? "" : " (not running)");
    char took[32];
    std::snprintf(took, sizeof took, "%.0f ms", (seconds() - started) * 1000.0);
    const std::size_t count = mods.size();
    auto s = std::make_unique<StartMenuPage>();
    start_page_open(*s, std::move(mods), root, std::move(env), (flags & 1) != 0, (flags & 2) == 0);
    write_log(VISE_LOG_INFO, "page opened from the start menu: " + std::to_string(count) + " mod(s) found in " + took +
                                 (names.empty() ? std::string{} : " (" + names + ")") +
                                 ((flags & 2) != 0 ? std::string(", no key hints") : std::string{}));
    g_start_pages.push_back(s.get());
    return s.release();
}

} // namespace

// The start menu's API's version: 1.
extern "C" __declspec(dllexport) int32_t ManageModsStartApi()
{
    return 1;
}

// Opens the page. flags: 1 = draw the game's Settings look over its own
// backdrop; 0 = the start menu's look over the picture handed to Draw.
// 2 (3.5.0, with either): no key hints at the foot. Builds before 3.5.0 take
// only flag 1 and draw the hints.
// menu_window: Start Menu's window, owning what the page opens (a GitHub
// page in the browser). Null: it couldn't open.
extern "C" __declspec(dllexport) void* ManageModsStartOpen(int32_t flags, void* menu_window)
{
    try {
        return open_start_page(flags, static_cast<HWND>(menu_window));
    } catch (...) {
        write_log(VISE_LOG_WARN, "the page couldn't open from the start menu");
        return nullptr;
    }
}

// An input from Start Menu's window (a StartInput: keys, the mouse, the pad).
// Not 0: the picture changed (draw it again).
extern "C" __declspec(dllexport) int32_t ManageModsStartInput(void* page, int32_t kind, int32_t a, int32_t b, int32_t c)
{
    StartMenuPage* s = start_page_of(page);
    if (!s)
        return 0;
    try {
        return start_input(*s, kind, a, b, c, seconds());
    } catch (...) {
        write_log(VISE_LOG_WARN, "the start menu's page couldn't take an input");
        return 0;
    }
}

// Draws the page over Start Menu's picture: BGRA, top down, `stride` bytes a
// row. 0: drawn.
extern "C" __declspec(dllexport) int32_t ManageModsStartDraw(void* page, uint8_t* bgra, int32_t w, int32_t h, int32_t stride)
{
    StartMenuPage* s = start_page_of(page);
    if (!s)
        return -1;
    try {
        return start_draw(*s, bgra, w, h, stride, seconds()) ? 0 : -1;
    } catch (...) {
        write_log(VISE_LOG_WARN, "the start menu's page couldn't be drawn");
        return -1;
    }
}

// 0: open; 1: closed (back to the menu); 2: Save & Restart (saved; the
// restart helper waits for the game to end: Start Menu closes the game).
extern "C" __declspec(dllexport) int32_t ManageModsStartState(void* page)
{
    StartMenuPage* s = start_page_of(page);
    return s ? start_state(*s) : 1;
}

// Lets the page go (changes not saved yet are dropped, as Cancel drops them).
extern "C" __declspec(dllexport) void ManageModsStartClose(void* page)
{
    StartMenuPage* s = start_page_of(page);
    if (!s)
        return;
    g_start_pages.erase(std::remove(g_start_pages.begin(), g_start_pages.end(), s), g_start_pages.end());
    try {
        const int state = start_state(*s);
        start_drop(*s);
        write_log(VISE_LOG_INFO, std::string("page closed from the start menu") +
                                     (state == 2 ? ": the game restarts" : state == 1 ? "" : " (as Cancel)"));
    } catch (...) {
    }
    delete s;
}
#else // MODSETTINGS_TEST: a console test of the parts that need no game.

#include <wincodec.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

namespace {

int failures = 0;

void check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++failures;
}

bool save_png(IWICImagingFactory* factory, const std::wstring& path, const std::vector<uint8_t>& rgba, UINT w, UINT h)
{
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    if (FAILED(factory->CreateStream(&stream)) || FAILED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) ||
        FAILED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) ||
        FAILED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)) ||
        FAILED(encoder->CreateNewFrame(&frame, nullptr)) || FAILED(frame->Initialize(nullptr)) ||
        FAILED(frame->SetSize(w, h)))
        return false;
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppRGBA;
    if (FAILED(frame->SetPixelFormat(&format)))
        return false;
    std::vector<uint8_t> pixels = rgba;
    if (format != GUID_WICPixelFormat32bppRGBA) {
        for (std::size_t i = 0; i + 3 < pixels.size(); i += 4)
            std::swap(pixels[i], pixels[i + 2]);
    }
    return SUCCEEDED(frame->WritePixels(h, w * 4, static_cast<UINT>(pixels.size()), pixels.data())) &&
           SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}

// A picture file as RGBA (WIC). False: it couldn't be read.
bool load_picture(IWICImagingFactory* factory, const std::wstring& path, std::vector<uint8_t>& rgba, UINT& w, UINT& h)
{
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> converter;
    if (!factory ||
        FAILED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand,
                                                  &decoder)) ||
        FAILED(decoder->GetFrame(0, &frame)) || FAILED(factory->CreateFormatConverter(&converter)) ||
        FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0,
                                     WICBitmapPaletteTypeCustom)) ||
        FAILED(converter->GetSize(&w, &h)) || w == 0 || h == 0)
        return false;
    rgba.assign(static_cast<std::size_t>(w) * h * 4u, 0);
    return SUCCEEDED(converter->CopyPixels(nullptr, w * 4, static_cast<UINT>(rgba.size()), rgba.data()));
}

// A picture the page is painted into, its own: RGBA. The pause menu behind
// it something not purple, to see it is hidden.
struct TestCanvas : PixelCanvas {
    std::vector<uint8_t> rgba;

    TestCanvas(int width, int height) : rgba(static_cast<std::size_t>(width) * height * 4u)
    {
        for (std::size_t i = 0; i < rgba.size(); i += 4) {
            rgba[i] = 20;
            rgba[i + 1] = 160;
            rgba[i + 2] = 60;
            rgba[i + 3] = 255;
        }
        px = rgba.data();
        w = width;
        h = height;
        stride = static_cast<std::ptrdiff_t>(width) * 4;
        ri = 0;
        bi = 2;
    }
};

// Text in Segoe UI sized as VISE's overlay (ImGui) sizes it.
using TestText = GdiText;

// The page drawn the way VISE's overlay draws it.
Painter test_painter(TestCanvas& canvas, TestText& text, bool backdrop)
{
    return cpu_painter(canvas, text, backdrop, false);
}

// What Start Menu draws behind the page (3.4.0): its sunset (`path`)
// stretched over w x h, RGBA; none: a dark plum.
std::vector<uint8_t> start_backdrop(IWICImagingFactory* factory, const std::wstring& path, int w, int h)
{
    std::vector<uint8_t> out(static_cast<std::size_t>(w) * h * 4u, 0);
    std::vector<uint8_t> src;
    UINT sw = 0, sh = 0;
    if (!path.empty() && load_picture(factory, path, src, sw, sh)) {
        PixelCanvas c(out.data(), w, h, static_cast<std::ptrdiff_t>(w) * 4, false);
        c.picture({0, 0, static_cast<double>(w), static_cast<double>(h)}, src, static_cast<int>(sw), static_cast<int>(sh));
    } else {
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                uint8_t* p = &out[(static_cast<std::size_t>(y) * w + x) * 4u];
                const double t = static_cast<double>(y) / h;
                p[0] = static_cast<uint8_t>(34 + 40 * t);
                p[1] = static_cast<uint8_t>(13 + 10 * t);
                p[2] = static_cast<uint8_t>(30 + 12 * t);
            }
        }
    }
    for (std::size_t i = 3; i < out.size(); i += 4)
        out[i] = 255;
    return out;
}

// The start menu's page drawn by start_draw over `back` (as Start Menu hands
// it its picture: BGRA), saved as `file` (RGBA). False: not drawn or saved.
bool paint_start(IWICImagingFactory* factory, StartMenuPage& s, const std::vector<uint8_t>& back, int w, int h,
                 const std::wstring& file)
{
    std::vector<uint8_t> pixels = back;
    for (std::size_t i = 0; i + 3 < pixels.size(); i += 4)
        std::swap(pixels[i], pixels[i + 2]);
    const bool drawn = start_draw(s, pixels.data(), w, h, w * 4, 100.0);
    for (std::size_t i = 0; i + 3 < pixels.size(); i += 4)
        std::swap(pixels[i], pixels[i + 2]);
    return drawn && factory && save_png(factory, file, pixels, static_cast<UINT>(w), static_cast<UINT>(h));
}

// Start Menu's picture behind the page (3.5.0's previews), as its art_size()
// and darken() make it (Start Menu 1.2.0 to 1.4.0): `path`, its
// background.jpg, scaled by WIC's high quality cubic to cover w x h and cut
// evenly; then half its light kept, less toward the left edge and a little
// less at the top and bottom, green and blue a little less than red; the
// medium vignette; a 4x4 ordered dither. RGBA; empty: not read.
std::vector<uint8_t> menu_picture(IWICImagingFactory* factory, const std::wstring& path, int w, int h)
{
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> converter;
    ComPtr<IWICBitmap> picture;
    ComPtr<IWICBitmapScaler> scaler;
    if (!factory || w <= 0 || h <= 0 ||
        FAILED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand,
                                                  &decoder)) ||
        FAILED(decoder->GetFrame(0, &frame)) || FAILED(factory->CreateFormatConverter(&converter)) ||
        FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0.0,
                                     WICBitmapPaletteTypeCustom)) ||
        FAILED(factory->CreateBitmapFromSource(converter.Get(), WICBitmapCacheOnLoad, &picture)))
        return {};
    UINT iw = 0, ih = 0;
    picture->GetSize(&iw, &ih);
    if (iw == 0 || ih == 0 || FAILED(factory->CreateBitmapScaler(&scaler)))
        return {};
    const double scale = std::max(static_cast<double>(w) / iw, static_cast<double>(h) / ih);
    const UINT sw = std::max<UINT>(static_cast<UINT>(w), static_cast<UINT>(std::ceil(iw * scale)));
    const UINT sh = std::max<UINT>(static_cast<UINT>(h), static_cast<UINT>(std::ceil(ih * scale)));
    HRESULT hr = scaler->Initialize(picture.Get(), sw, sh, WICBitmapInterpolationModeHighQualityCubic);
    if (FAILED(hr))
        hr = scaler->Initialize(picture.Get(), sw, sh, WICBitmapInterpolationModeFant);
    std::vector<uint8_t> px(static_cast<std::size_t>(w) * h * 4u);
    const WICRect cut{static_cast<INT>((sw - static_cast<UINT>(w)) / 2), static_cast<INT>((sh - static_cast<UINT>(h)) / 2), w, h};
    if (FAILED(hr) || FAILED(scaler->CopyPixels(&cut, static_cast<UINT>(w) * 4, static_cast<UINT>(px.size()), px.data())))
        return {};
    // Start Menu's darken(), with its settings: 50% of the light, the medium
    // vignette (0.80, from 0.45 to 1.30).
    const double light = 0.50, strength = 0.80, inner = 0.45, outer = 1.30;
    std::vector<uint32_t> col(static_cast<std::size_t>(w)), row(static_cast<std::size_t>(h));
    std::vector<double> dx2(static_cast<std::size_t>(w)), dy2(static_cast<std::size_t>(h));
    for (int x = 0; x < w; ++x) {
        const double t = 2.0 * (x + 0.5) / w - 1.0;
        dx2[static_cast<std::size_t>(x)] = t * t;
    }
    for (int y = 0; y < h; ++y) {
        const double t = 2.0 * (y + 0.5) / h - 1.0;
        dy2[static_cast<std::size_t>(y)] = t * t;
    }
    const auto vignette = [&](int x, int y) -> uint64_t {
        const double r = std::sqrt(dx2[static_cast<std::size_t>(x)] + dy2[static_cast<std::size_t>(y)]);
        if (strength <= 0 || r <= inner)
            return 65536;
        double t = std::min(1.0, (r - inner) / (outer - inner));
        t = t * t * (3.0 - 2.0 * t);
        return static_cast<uint64_t>(65536.0 * (1.0 - strength * t));
    };
    const double reach = 0.62 * w;
    for (int x = 0; x < w; ++x) {
        const double t = x < reach ? 1.0 - x / reach : 0.0;
        col[static_cast<std::size_t>(x)] = static_cast<uint32_t>(65536.0 * (1.0 - 0.42 * std::pow(t, 1.5)));
    }
    for (int y = 0; y < h; ++y) {
        const double t = std::fabs(2.0 * (y + 0.5) / h - 1.0);
        row[static_cast<std::size_t>(y)] = static_cast<uint32_t>(65536.0 * light * (1.0 - 0.16 * t * t));
    }
    constexpr uint64_t kGreen = 57672, kBlue = 60948;   // 0.88 and 0.93 of red's, 16.16
    constexpr uint8_t kBayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    for (int y = 0; y < h; ++y) {
        uint8_t* p = px.data() + static_cast<std::size_t>(y) * w * 4u;
        const uint64_t ry = row[static_cast<std::size_t>(y)];
        for (int x = 0; x < w; ++x, p += 4) {
            const uint64_t f = (((ry * col[static_cast<std::size_t>(x)]) >> 16) * vignette(x, y)) >> 16;
            const uint64_t dither = (static_cast<uint64_t>(kBayer[y & 3][x & 3]) * 2 + 1) << 11;
            p[0] = static_cast<uint8_t>((p[0] * ((f * kBlue) >> 16) + dither) >> 16);
            p[1] = static_cast<uint8_t>((p[1] * ((f * kGreen) >> 16) + dither) >> 16);
            p[2] = static_cast<uint8_t>((p[2] * f + dither) >> 16);
            p[3] = 255;
        }
    }
    for (std::size_t i = 0; i + 3 < px.size(); i += 4)   // BGRA to RGBA
        std::swap(px[i], px[i + 2]);
    return px;
}

bool inside(const Box& inner, const Box& outer, double slack = 0.5)
{
    return inner.x >= outer.x - slack && inner.y >= outer.y - slack && inner.x + inner.w <= outer.x + outer.w + slack &&
           inner.y + inner.h <= outer.y + outer.h + slack;
}

bool overlap(const Box& a, const Box& b)
{
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

void remove_folder(const std::wstring& folder)
{
    WIN32_FIND_DATAW found{};
    HANDLE search = FindFirstFileW((folder + L"\\*").c_str(), &found);
    if (search != INVALID_HANDLE_VALUE) {
        do {
            const std::wstring name = found.cFileName;
            if (name == L"." || name == L"..")
                continue;
            if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                remove_folder(folder + L"\\" + name);
            else
                DeleteFileW((folder + L"\\" + name).c_str());
        } while (FindNextFileW(search, &found));
        FindClose(search);
    }
    RemoveDirectoryW(folder.c_str());
}

std::string file_text(const std::wstring& path)
{
    const auto bytes = read_file(path);
    return bytes ? *bytes : std::string{};
}

// PhoneWallpaper 1.5.0's modsettings.ini, as it writes it (checked against
// PhoneWallpaper's own test as well).
const char kPhoneWallpaperInfo[] =
    "; What the pause menu's Mod Settings page (ModSettings.asi) shows of PhoneWallpaper.\r\n"
    "[mod]\r\n"
    "name=Phone Wallpaper\r\n"
    "version=1.5.0\r\n"
    "about=Your camera photos as the phone's wallpaper.\r\n"
    "file=PhoneWallpaper.ini\r\n"
    "live=1\r\n"
    "\r\n"
    "[key]\r\n"
    "id=gallery_key\r\n"
    "name=Wallpaper window\r\n"
    "about=With a photo open in the Gallery: opens the wallpaper window. In the window: sets the wallpaper.\r\n"
    "default=P\r\n"
    "\r\n"
    "[key]\r\nid=move_left_key\r\nname=Move left\r\nabout=In the wallpaper window.\r\ndefault=J\r\n"
    "[key]\r\nid=move_right_key\r\nname=Move right\r\ndefault=L\r\n"
    "[key]\r\nid=move_up_key\r\nname=Move up\r\ndefault=I\r\n"
    "[key]\r\nid=move_down_key\r\nname=Move down\r\ndefault=K\r\n"
    "[key]\r\nid=zoom_out_key\r\nname=Zoom out\r\ndefault=U\r\n"
    "[key]\r\nid=zoom_in_key\r\nname=Zoom in\r\ndefault=O\r\n"
    "[key]\r\nid=fit_key\r\nname=Fit the photo\r\ndefault=\xC3\x96\r\n"
    "[key]\r\nid=cancel_key\r\nname=Cancel\r\ndefault=N\r\n";

const char kSettings[] =
    "; PhoneWallpaper (VISE plugin PhoneWallpaper.asi): settings, read at game start.\r\n"
    "camera=1\r\n"
    "gallery_key=P\r\n"
    "; move_left_key=X is a comment\r\n"
    "move_left_key=J\r\n"
    "move_right_key = L\r\n"
    "move_up_key=I\r\n"
    "move_down_key=K\r\n"
    "zoom_out_key=U\r\n"
    "zoom_in_key=O\r\n"
    "fit_key=\xC3\x96\r\n"
    "cancel_key=N\r\n";

} // namespace

namespace {

// Settings files in the styles mods write them (made up for the tests).

// Notes above each setting, "name: ..." first (an achievements mod's style).
const char kToasts[] =
    "; Toasts for a mod. Also changed in the game: open the list, then Settings.\n"
    "; language: auto (Windows' language) or en, de, fi\n"
    "language = auto\n"
    "; theme: plain, dark or light\n"
    "theme = plain\n"
    "; corner: where it shows: auto, top-left, top-right, bottom-left, bottom-right (auto: the theme's)\n"
    "corner = auto\n"
    "; sound: on or off\n"
    "sound = on\n"
    "; volume: how loud, 0 to 100\n"
    "volume = 80\n"
    "; scale: its size, 0.6 to 2.0\n"
    "scale = 1\n"
    "; seconds: how long it stays, 2 to 15\n"
    "seconds = 5.5\n"
    "; key: opens the list: one key or up to three held together, like F11 or Ctrl+Shift+A\n"
    ";      (larp takes F6, F7, F8, F9, F10)\n"
    "key = F11\n"
    "; pad: buttons held together, like LB+RB+Down\n"
    "pad = LB+RB+Down\n";

// [sections], shared notes, keys in their own names (a weather mod's style).
const char kWeather[] =
    "; Weather Test\n"
    "; Lines starting with ; are notes. Change a value, save, and restart the game.\n"
    "\n"
    "[weather]\n"
    "; 1 = on, 0 = the whole mod off.\n"
    "enabled = 1\n"
    "\n"
    "; Percent of the time in fair spells.\n"
    "fair_share = 40\n"
    "\n"
    "; How long a spell lasts, in hours.\n"
    "spell_hours_min = 4\n"
    "spell_hours_max = 48\n"
    "\n"
    "; How restless it is:\n"
    ";   low     = each lasts 3 to 8 hours\n"
    ";   medium  = 2.5 to 7 hours\n"
    ";   high    = 2 to 6 hours\n"
    "variance = high\n"
    "\n"
    "; One weather all the time, e.g. force = Rain (or Fog, ...). none = as usual.\n"
    "force = none\n"
    "\n"
    "[dev]\n"
    "; Keys. Names: PageUp, PageDown, Home, End, Delete, Insert,\n"
    "; F1 to F12, NumPad0 to NumPad9, or a hex code like 0x21.\n"
    "; next weather: the next weather now\n"
    "; storm:        a storm now\n"
    "key_next_weather = PageUp\n"
    "key_storm = PageDown\n"
    "\n"
    "; What the storm key starts with: Clouds, Rain, Thunder, Tropical storm, Fog.\n"
    "storm = Tropical storm\n";

// '#' notes, no spaces, settings named within others' notes (an editor mod's style).
const char kEditor[] =
    "# editor.ini - read again whenever it changes (no restart needed)\r\n"
    "# 0: off. 1: she wears the chosen look\r\n"
    "enabled=0\r\n"
    "# 0 = force, 1 = request + apply, 2 = plain only\r\n"
    "apply_mode=1\r\n"
    "period=1.0\r\n"
    "# what a click copies (0 everything, 1 clothes, 2 body, 3 head; the chips set it). copy_any_sex=1 (test) "
    "applies to Body only\r\n"
    "copy_mode=0\r\n"
    "copy_any_sex=0\r\n"
    "# Walking style: 1 on, 0 the game's own walk. walk_style_fight=1 (test): the game's own while aiming.\r\n"
    "# walk_motion=1 (test): their walk animations too\r\n"
    "walk_style=1\r\n"
    "walk_style_fight=1\r\n"
    "walk_motion=0\r\n"
    "# Custom colour (test), add up: 1 tile, 2 tint, 4 own block. 0 off\r\n"
    "garment_any=0\r\n"
    "# skin_gain: strength in percent (100 default; more if a line stays)\r\n"
    "skin_gain=100\r\n"
    "# the key that opens the editor: a name (F1 to F24, INSERT, HOME, END, PAUSE) or a\r\n"
    "# virtual-key code such as 0x7A\r\n"
    "editor_key=F5\r\n"
    "# the menu language: en = English, or a pack's code\r\n"
    "# language=en\r\n"
    "# stock hair (hex): the person's hair\r\n"
    "stock=02b84ee7,afa8b4c2\r\n"
    "add=\r\n";

// PhoneWallpaper's settings file with its other settings.
const char kSettingsMore[] =
    "; PhoneWallpaper (VISE plugin PhoneWallpaper.asi): settings, read at game start.\r\n"
    ";\r\n"
    "; camera: 1 offers the photos taken with the phone's Camera app, 0 does not.\r\n"
    "camera=1\r\n"
    "; pictures: a folder of your own pictures to offer as well. Empty: none.\r\n"
    "pictures=\r\n"
    "; aspect: width / height of the part shown. The phone's screen is about 0.64.\r\n"
    "aspect=0.64\r\n"
    "; max_height: the tallest a wallpaper is kept, in pixels (up to 2048).\r\n"
    "max_height=1280\r\n"
    "gallery_key=P\r\n"
    "move_left_key=J\r\n"
    "move_right_key = L\r\n"
    "move_up_key=I\r\n"
    "move_down_key=K\r\n"
    "zoom_out_key=U\r\n"
    "zoom_in_key=O\r\n"
    "fit_key=\xC3\x96\r\n"
    "cancel_key=N\r\n";

const Entry* entry(const IniFile& ini, const wchar_t* key)
{
    for (const Entry& e : ini.entries) {
        if (same_word(e.key, key))
            return &e;
    }
    return nullptr;
}

std::wstring notes_text(const IniFile& ini, const wchar_t* key)
{
    const Entry* e = entry(ini, key);
    return e ? paragraph(e->notes) : L"<none>";
}

const Row* row_named(const ModRow& m, const wchar_t* id)
{
    for (const Row& r : m.rows) {
        if (same_word(r.id, id))
            return &r;
    }
    return nullptr;
}

int row_index(const ModRow& m, const wchar_t* id)
{
    for (std::size_t i = 0; i < m.rows.size(); ++i) {
        if (same_word(m.rows[i].id, id))
            return static_cast<int>(i);
    }
    return -1;
}

int mod_index(const Page& page, const char* name)
{
    for (std::size_t i = 0; i < page.mods.size(); ++i) {
        if (page.mods[i].name == name)
            return static_cast<int>(i);
    }
    return -1;
}

std::wstring value_in(const std::wstring& path, const wchar_t* section, const wchar_t* key)
{
    const IniFile ini = read_ini(file_text(path));
    for (const Entry& e : ini.entries) {
        if (same_word(e.key, key) && same_word(e.section, section))
            return e.value;
    }
    return L"<none>";
}

const char* kind_name(Row::Kind kind)
{
    switch (kind) {
    case Row::kHeading: return "heading";
    case Row::kKey: return "key";
    case Row::kChoice: return "choice";
    case Row::kNumber: return "number";
    case Row::kText: return "text";
    case Row::kDefaults: return "defaults";
    case Row::kUndo: return "undo";
    case Row::kInfo: return "info";
    case Row::kAction: return "action";
    default: return "?";
    }
}

// The page's mods as found on this computer (read only), printed.
void print_real(const std::wstring& runner, const std::wstring& pictures, const std::wstring& start_back,
                const std::wstring& menu_back)
{
    Env env;
    env.layouts = keyboard_layouts();
    if (const auto bindings = read_file(runner + L"\\bindings.ini"))
        env.controls = read_controls(*bindings);
    env.read = [](const std::wstring& path) { return read_file(path); };
    env.write = [](const std::wstring&, const std::string&, std::string* error) {
        if (error)
            *error = "read only";
        return false;
    };
    env.log = [](const std::string&) {};
    env.list = [](const std::wstring& folder) { return list_folder(folder); };
    const std::string log = read_head(runner + L"\\vise.log", 512 * 1024);
    env.loaded = [log](const std::wstring& path) {
        // VISE's log names the plugins it loaded ("loaded plugin 'X.asi'", and
        // since 0.9.1 "loaded plain ASI 'X.asi'" for an .asi without
        // vise_plugin_init, as ViceLiving); VODKA's mods in place are taken as loaded.
        const std::string low = lower_ascii(log);
        if (lower(parent(path)).find(L"\\plugins") != std::wstring::npos) {
            const std::string name = lower_ascii("'" + utf8(leaf(path)) + "'");
            return low.find("loaded plugin " + name) != std::string::npos ||
                   low.find("loaded plain asi " + name) != std::string::npos;
        }
        return path_exists(path);
    };
    env.version = [](const std::wstring& path) { return file_version(path); };
    env.size = [](const std::wstring& path) { return file_size(path); };
    env.head = [](const std::wstring& path, DWORD n) { return read_head(path, n); };
    env.tail = [](const std::wstring& path, DWORD n) { return read_tail(path, n); };
    Places at;
    at.user_mods = mods_root();
    at.homes = settings_homes();
    at.runner_mods = runner + L"\\mods";
    at.plugins = runner + L"\\plugins";
    at.scripts = runner + L"\\scripts";
    at.self = L"ManageMods.asi";
    at.vise_own = vise_own_plugins(read_file(runner + L"\\vise-bundle.json"));
    at.vise_log = log;
    const auto mods = find_mods(at, env);
    for (const ModRow& m : mods) {
        std::printf("\n== %s %s | %s | %s | %s | %s | file %s | takes %d | why %s\n", m.name.c_str(),
                    m.version.empty() ? "(no version)" : m.version.c_str(), m.on ? "on" : "off", kind_words(m.kind),
                    m.state.c_str(), m.link.empty() ? "(no page)" : m.link.c_str(), utf8(m.file).c_str(),
                    static_cast<int>(m.takes), m.why.c_str());
        for (const ModFile& f : m.files)
            std::printf("   %s %s\n", f.on ? "in place" : "parked  ", utf8(f.on ? f.on_path : f.off_path).c_str());
        if (!m.needs.empty())
            std::printf("   needs: %s\n", m.needs.c_str());
        if (!m.problem.empty())
            std::printf("   problem: %s\n", m.problem.c_str());
        for (const Row& r : m.rows) {
            std::string extra;
            if (r.kind == Row::kChoice) {
                for (const auto& c : r.choices)
                    extra += (extra.empty() ? "[" : "|") + utf8(c);
                extra += "]";
            } else if (r.kind == Row::kNumber) {
                char range[96];
                std::snprintf(range, sizeof range, "step %g%s%g..%s%g", r.step, r.has_min ? "" : "~", r.min,
                              r.has_max ? "" : "~", r.max);
                extra = range;
            } else if (r.kind == Row::kKey && !r.declared) {
                char style[96];
                std::snprintf(style, sizeof style, "hex %d combos %d chars %d F1-F%d numpad '%s'", r.style.hex,
                              r.style.combos, r.style.chars, r.style.f_max, utf8(r.style.numpad).c_str());
                extra = style;
            }
            std::printf("   %-8s %-24s = %-18s %s\n            %s\n", kind_name(r.kind), r.label.c_str(),
                        shown(r, env.layouts).c_str(), extra.c_str(), r.about.c_str());
        }
    }
    if (pictures.empty())
        return;
    // The page as it would look with these mods (nothing saved, nothing moved).
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    ComPtr<IWICImagingFactory> factory;
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
    TestText gdi;
    const auto picture = [&](Page& pg, const wchar_t* name) {
        TestCanvas canvas(1920, 1080);
        draw_page(test_painter(canvas, gdi, true), 1920.0f, 1080.0f, pg, 100.0);
        const bool saved = factory && save_png(factory.Get(), pictures + L"\\" + name + L".png", canvas.rgba, 1920, 1080);
        std::printf("%s %s.png\n", saved ? "painted" : "couldn't paint", utf8(name).c_str());
    };
    const auto keys = menu_keys(env.controls);
    Page page;
    page.mods = mods;
    page.layouts = env.layouts;
    page.root = at.user_mods;
    page.back_key = back_key_name(keys);
    page.alt_key = alt_key_name(keys, env.layouts);
    picture(page, L"real_list");
    const auto index_of = [&page](const char* name) {
        for (std::size_t i = 0; i < page.mods.size(); ++i)
            if (page.mods[i].name == name)
                return static_cast<int>(i);
        return 0;
    };
    Page panel = page;
    panel.mod = index_of("Phone Wallpaper");
    picture(panel, L"real_panel");
    Page window = panel;
    open_window(window);
    picture(window, L"real_window");
    Page turned = page;
    turned.mod = index_of("vi_radio");
    set_on(turned, turned.mod, false);
    picture(turned, L"real_turned_off");
    leave(turned);
    picture(turned, L"real_leave");
    // 3.4.0: the same pages as the start menu shows them, over its sunset.
    const auto start_picture = [&](const Page& pg, int w, int h, const wchar_t* name) {
        StartMenuPage s;
        s.page = pg;
        s.page.start = true;
        s.keys = start_keys(env.controls);
        s.page.back_key = back_key_name(s.keys);
        s.env = env;
        const bool saved = paint_start(factory.Get(), s, start_backdrop(factory.Get(), start_back, w, h), w, h,
                                       pictures + L"\\" + name + L".png");
        std::printf("%s %s.png\n", saved ? "painted" : "couldn't paint", utf8(name).c_str());
    };
    start_picture(page, 1920, 1080, L"start_real_list");
    start_picture(panel, 1920, 1080, L"start_real_info");
    start_picture(window, 1920, 1080, L"start_real_settings");
    start_picture(turned, 1920, 1080, L"start_real_leave");
    Page restart_lit = turned;
    restart_lit.button = kLeaveRestart;
    start_picture(restart_lit, 1920, 1080, L"start_real_leave_restart");
    start_picture(window, 2560, 1440, L"start_real_settings_1440p");
    Page pad_page = window;
    pad_page.pad = true;
    start_picture(pad_page, 1920, 1080, L"start_real_settings_pad");
    // 3.5.0: the start menu's look with its dark boxes, over Start Menu's own
    // picture (`menu_back`: its background.jpg, made as Start Menu makes it):
    // the list with Phone Lock Screen highlighted (else the first mod), with
    // the key hints and without them (Open's flag 2); its settings shown; the
    // question on the way out; the pad's hints; other screen sizes.
    if (menu_back.empty())
        return;
    const auto menu_shot = [&](const Page& pg, int w, int h, bool hints, const wchar_t* name) {
        StartMenuPage s;
        s.page = pg;
        s.page.start = true;
        s.page.hints = hints;
        s.keys = start_keys(env.controls);
        s.page.back_key = back_key_name(s.keys);
        s.env = env;
        const auto back = menu_picture(factory.Get(), menu_back, w, h);
        const bool saved = !back.empty() && paint_start(factory.Get(), s, back, w, h, pictures + L"\\" + name + L".png");
        std::printf("%s %s.png\n", saved ? "painted" : "couldn't paint", utf8(name).c_str());
    };
    {
        const auto back = menu_picture(factory.Get(), menu_back, 2560, 1440);
        const bool saved = !back.empty() && save_png(factory.Get(), pictures + L"\\menu_back_2560x1440.png", back, 2560, 1440);
        std::printf("%s menu_back_2560x1440.png\n", saved ? "painted" : "couldn't paint");
    }
    Page lock = page;
    lock.mod = index_of("Phone Lock Screen");   // its name since its modsettings.ini (2026-12-21)
    if (page.mods.empty() || page.mods[static_cast<std::size_t>(lock.mod)].name != "Phone Lock Screen")
        lock.mod = index_of("PhoneLockScreen");
    menu_shot(lock, 2560, 1440, true, L"start350_boxes_2560x1440");
    menu_shot(lock, 2560, 1440, false, L"start350_nohints_2560x1440");
    Page lock_settings = lock;
    open_window(lock_settings);
    menu_shot(lock_settings, 2560, 1440, true, L"start350_boxes_settings_2560x1440");
    menu_shot(lock_settings, 2560, 1440, false, L"start350_nohints_settings_2560x1440");
    menu_shot(turned, 2560, 1440, true, L"start350_boxes_leave_2560x1440");
    Page lock_pad = lock;
    lock_pad.pad = true;
    menu_shot(lock_pad, 2560, 1440, true, L"start350_boxes_pad_2560x1440");
    menu_shot(lock, 1920, 1080, true, L"start350_boxes_1920x1080");
    menu_shot(lock, 3440, 1440, true, L"start350_boxes_3440x1440");
    menu_shot(lock, 1280, 1024, true, L"start350_boxes_1280x1024");
}

} // namespace

int wmain(int argc, wchar_t** argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);   // all of it, even if a test crashes
    // The restart's helper (as rundll32 runs it in the game) and a process
    // that stands for the game, for the helper's test.
    {
        const std::wstring line = GetCommandLineW(), flag = L" --restart-helper ";
        const auto at = line.find(flag);
        if (at != std::wstring::npos)
            return run_restart_helper(line.substr(at + flag.size()));
    }
    if (argc >= 3 && std::wstring(argv[1]) == L"--sleep") {
        Sleep(static_cast<DWORD>(_wtoi(argv[2])));
        return 0;
    }
    if (argc >= 3 && std::wstring(argv[1]) == L"--real") {
        SetConsoleOutputCP(CP_UTF8);
        print_real(argv[2], argc >= 4 ? argv[3] : L"", argc >= 5 ? argv[4] : L"", argc >= 6 ? argv[5] : L"");
        return 0;
    }
    const std::wstring pictures = argc >= 2 ? argv[1] : L"";   // the pictures' folder (none: no pictures)
    const std::wstring asi = argc >= 3 ? argv[2] : L"";   // ManageMods.asi, for the helper's test under rundll32
    const std::wstring start_back = argc >= 4 ? argv[3] : L"";   // Start Menu's sunset, behind the start menu's pictures
    const std::vector<HKL> layouts = keyboard_layouts();
    std::vector<HKL> finnish, us;
    for (HKL layout : layouts) {
        const auto id = HIWORD(reinterpret_cast<uintptr_t>(layout));
        if (id == 0x040B)
            finnish.push_back(layout);
        if (id == 0x0409)
            us.push_back(layout);
    }

    // --- keys ---
    check(key_text('J', layouts) == L"J" && key_text('7', layouts) == L"7" && key_text(VK_NUMPAD4, layouts) == L"Num4" &&
              key_text(VK_F11, layouts) == L"F11" && key_text(VK_PRIOR, layouts) == L"PageUp" &&
              key_text(VK_NEXT, layouts) == L"PageDown" && key_text(VK_DELETE, layouts) == L"Delete" &&
              key_text(VK_HOME, layouts) == L"Home" && key_text(VK_END, layouts) == L"End",
          "keys with names of their own are written by them");
    check(key_text(VK_F5, layouts).empty() && key_text(VK_F10, layouts).empty() && key_text(VK_INSERT, layouts).empty() &&
              key_text(VK_RETURN, layouts).empty() &&
              key_text(VK_ESCAPE, layouts).empty() &&
              key_text(VK_SHIFT, layouts).empty() && key_text(VK_ADD, layouts).empty() &&
              key_text(VK_OEM_4, layouts).empty() && key_text(VK_OEM_6, layouts).empty(),
          "VODKA's and VISE's keys and keys a settings file can't name have no name");
    for (uint32_t vk = 1; vk < 256; ++vk) {
        const auto text = key_text(vk, layouts);
        if (!text.empty() && key_code(text, layouts) != vk) {
            std::printf("  key 0x%02X -> '%s' -> 0x%02X\n", vk, utf8(text).c_str(), key_code(text, layouts));
            check(false, "every key's name reads back as that key");
        }
    }
    check(!vodka_key(VK_F7, layouts).empty() && !vodka_key(VK_INSERT, layouts).empty() &&
              !vodka_key(VK_SCROLL, layouts).empty() && !vodka_key(VK_OEM_6, layouts).empty() &&
              vodka_key('J', layouts).empty(),
          "VODKA's F-keys and [ ], VISE's Insert and ViceHook's Scroll Lock are refused with a reason");
    if (finnish.empty()) {
        std::printf("skip Finnish keys: no Finnish keyboard layout\n");
    } else {
        check(key_text(VK_OEM_3, finnish) == L"Ö" && key_text(VK_OEM_7, finnish) == L"Ä" &&
                  key_text(VK_OEM_PLUS, finnish) == L"+" && key_text(VK_OEM_MINUS, finnish) == L"-" &&
                  key_text(VK_OEM_102, finnish) == L"<" && key_text(VK_OEM_5, finnish) == L"§",
              "Finnish layout: o-umlaut, a-umlaut, + - < and the section sign are written as the characters");
        check(key_code(key_text(VK_OEM_3, finnish), finnish) == VK_OEM_3, "Finnish layout: o-umlaut reads back");
        check(key_text(VK_OEM_6, finnish).empty() && vodka_key(VK_OEM_6, finnish).find("\xC3\x85") == 0,
              "Finnish layout: a-ring (VODKA's ]) is refused by its own name");
        check(key_cap(VK_OEM_3, finnish) == "\xC3\x96", "Finnish layout: o-umlaut's cap");
    }
    check(same_key('4', VK_NUMPAD4) && same_key(VK_NUMPAD4, '4') && !same_key('4', '5') && !same_key(0, 0),
          "a digit and its number pad key are one key");
    {
        uint32_t vk = 0, held = 0;
        check(read_key(L"Ctrl+Shift+A", layouts, vk, held) && vk == 'A' &&
                  held == (VISE_KEY_MOD_CTRL | VISE_KEY_MOD_SHIFT) && combo_cap(vk, held, layouts) == "Ctrl+Shift+A",
              "Ctrl+Shift+A: A with Ctrl and Shift held");
        check(read_key(L"F5", layouts, vk, held) && vk == VK_F5 && read_key(L"0x7A", layouts, vk, held) &&
                  vk == VK_F11 && read_key(L"NumPad7", layouts, vk, held) && vk == VK_NUMPAD7 &&
                  read_key(L"INSERT", layouts, vk, held) && vk == VK_INSERT && read_key(L"pgdn", layouts, vk, held) &&
                  vk == VK_NEXT && !read_key(L"Mouse4", layouts, vk, held) && !read_key(L"", layouts, vk, held),
              "a mod's key as its file names it: F5, 0x7A, NumPad7, INSERT, pgdn (not Mouse4)");
    }

    // --- settings files ---
    {
        const std::string out = set_lines(kSettings, {{"move_left_key", "H"}, {"MOVE_RIGHT_KEY", "\xC3\x96"}});
        const Pairs pairs = read_pairs(out);
        check(lookup(pairs, L"move_left_key") == L"H" && lookup(pairs, L"move_right_key") == L"Ö" &&
                  lookup(pairs, L"gallery_key") == L"P",
              "set_lines changes the keys named, by any case");
        check(out.find("; move_left_key=X is a comment\r\n") != std::string::npos &&
                  out.find("move_right_key = \xC3\x96\r\n") != std::string::npos &&
                  out.find("move_left_key=H\r\n") != std::string::npos,
              "set_lines keeps comments, and the spaces round '='");
        std::string expected = kSettings;
        expected.replace(expected.find("move_left_key=J"), 15, "move_left_key=H");
        expected.replace(expected.find("move_right_key = L"), 18, "move_right_key = \xC3\x96");
        check(out == expected, "set_lines changes nothing else");
        const std::string added = set_lines("a=1", {{"b", "2"}});
        check(added == "a=1\r\nb=2\r\n", "a key no line names is added at the end, the file's last line ended");
        const std::string lf = set_lines("a=1\nb=2\n", {{"b", "3"}, {"c", "4"}});
        check(lf == "a=1\nb=3\nc=4\n", "a file with LF line ends keeps them");
        const std::string bom = set_lines("\xEF\xBB\xBF" "fit_key=N\r\n", {{"fit_key", "\xC3\x96"}});
        check(bom == "\xEF\xBB\xBF" "fit_key=\xC3\x96\r\n", "a UTF-8 mark stays, and the first line's key is found");
        const std::string twice = set_lines("k=1\r\n[x]\r\nk=2\r\n", {{"k", "3"}});
        check(twice == "k=3\r\n[x]\r\nk=3\r\n", "every line naming the key gets the value");
        const std::string ansi = set_lines("name=\xE4\xF6\r\nk=1\r\n", {{"k", "2"}});
        check(ansi == "name=\xE4\xF6\r\nk=2\r\n", "an ANSI line stays as its bytes were");
        check(set_lines("", {{"k", "1"}}) == "k=1\r\n", "an empty file gets the key");
    }

    // --- modsettings.ini ---
    {
        const ModInfo info = read_mod_info(std::string("\xEF\xBB\xBF") + kPhoneWallpaperInfo);
        check(info.name == "Phone Wallpaper" && info.version == "1.5.0" && info.file == L"PhoneWallpaper.ini" &&
                  info.live && info.keys.size() == 9,
              "modsettings.ini: the mod and its 9 keys");
        check(info.keys[0].id == "gallery_key" && info.keys[0].name == "Wallpaper window" &&
                  info.keys[0].default_text == L"P" && info.keys[7].default_text == L"Ö" &&
                  info.keys[8].id == "cancel_key",
              "modsettings.ini: keys in order, with their defaults");
        const ModInfo odd = read_mod_info("[mod]\nname=X\nlive=0\n[key]\nname=no id\n[key]\nid=k\nrefuse=F1, f2\n"
                                          "[other]\nid=ignored\n");
        check(!odd.live && odd.keys.size() == 1 && odd.keys[0].name == "k" && odd.keys[0].refuse.size() == 2,
              "modsettings.ini: a key needs an id, its name is the id without one, other sections are ignored");
    }

    // --- VODKA's bindings ---
    {
        const char bindings[] =
            "# Save to reload bindings while playing, or use F10 -> Controls.\r\n"
            "Sensitivity = 0.135\r\nNativeAim = 1\r\nPrompts = auto\r\nHeadlights = H\r\nHandbrake = Space\r\n"
            "Sprint = none\r\nRT = Mouse1\r\nA = Shift, Enter\r\nB = R, Backspace\r\nX = Space, X\r\nY = F\r\nMenu = Esc\r\n"
            "DpadUp = Up\r\nDpadRight = E, Right\r\nLookLeft = J\r\nMoveUp = W\r\nQuickThrow = G\r\nLB = Tab\r\n";
        const auto controls = read_controls(bindings);
        check(controls_of(controls, 'J') == "Look left" && controls_of(controls, VK_RETURN) == "A button" &&
                  controls_of(controls, 'R') == "B button" && controls_of(controls, VK_SPACE) == "Handbrake and X button" &&
                  controls_of(controls, 'E') == "D-pad right" && controls_of(controls, 'W') == "Move forward" &&
                  controls_of(controls, 'G') == "Quick throw" && controls_of(controls, VK_TAB) == "LB" &&
                  controls_of(controls, VK_ESCAPE) == "Menu button" && controls_of(controls, '1').empty() &&
                  controls_of(controls, 'P').empty(),
              "bindings.ini: which game control a key is (numbers and words are not keys)");
        const auto keys = menu_keys(controls);
        const auto act_of = [&keys](uint32_t vk) {
            for (const auto& k : keys) {
                if (k.first == vk)
                    return static_cast<int>(k.second);
            }
            return -1;
        };
        check(act_of(VK_SHIFT) == kAccept && act_of(VK_RETURN) == kAccept && act_of('R') == kBack &&
                  act_of(VK_BACK) == kBack && act_of(VK_ESCAPE) == kClose && act_of('X') == kExtra &&
                  act_of(VK_SPACE) == kExtra && act_of('E') == kRight && act_of(VK_UP) == kUp && act_of('J') == -1 &&
                  act_of(VK_TAB) == -1 && plain_vk(VK_LSHIFT) == VK_SHIFT && plain_vk('J') == 'J',
              "the page answers the keys VODKA gives the menus' A, B, X, Menu and D-pad");
        check(back_key_name(keys) == "Backspace", "Esc is VODKA's Menu key: the page names Backspace for Back");
        check(act_of('F') == kAlt && alt_key_name(keys, layouts) == "F" && alt_key_name(menu_keys({}), layouts).empty(),
              "VODKA's Y key (F) opens a mod's GitHub page");
        const auto plain = menu_keys({});
        const auto plain_act = [&plain](uint32_t vk) {
            for (const auto& k : plain) {
                if (k.first == vk)
                    return static_cast<int>(k.second);
            }
            return -1;
        };
        check(plain_act(VK_ESCAPE) == kBack && plain_act(VK_BACK) == kBack && plain_act(VK_RETURN) == kAccept &&
                  plain_act(VK_DOWN) == kDown && back_key_name(plain) == "Esc",
              "without VODKA's keys: Esc and Backspace go back, and the page names Esc");
    }

    {
        // set_entry: only the value changes.
        const std::string ini = "\xEF\xBB\xBF; notes\r\n[a]\r\nk = 1   ; one\r\nq=\"x y\" # quoted\r\n[b]\r\nk=2\r\nempty=\r\n";
        const auto one = set_entry(ini, L"a", L"K", L"15");
        check(one && *one == "\xEF\xBB\xBF; notes\r\n[a]\r\nk = 15   ; one\r\nq=\"x y\" # quoted\r\n[b]\r\nk=2\r\nempty=\r\n",
              "set_entry: the value in its section only, its spaces and comment kept");
        const auto two = set_entry(ini, L"b", L"k", L"3");
        check(two && two->find("[b]\r\nk=3\r\n") != std::string::npos && two->find("k = 1   ; one") != std::string::npos,
              "set_entry: the same key in another section");
        const auto quoted = set_entry(ini, L"a", L"q", L"z");
        check(quoted && quoted->find("q=\"z\" # quoted\r\n") != std::string::npos, "set_entry: quotes kept");
        const auto empty = set_entry(ini, L"b", L"empty", L"Home");
        check(empty && empty->find("empty=Home\r\n") != std::string::npos, "set_entry: an empty value");
        check(!set_entry(ini, L"b", L"q", L"1") && !set_entry(ini, L"", L"k", L"1"), "set_entry: no such entry, nothing");
        const auto latin = set_entry("name=\xE4\r\nk=1\r\n", L"", L"name", L"\xF6");
        check(latin && *latin == "name=\xF6\r\nk=1\r\n", "set_entry: an ANSI file stays ANSI");
    }
    {
        const IniFile toasts = read_ini(kToasts, L"toasts.ini");
        check(toasts.entries.size() == 9 &&notes_text(toasts, L"theme") == L"plain, dark or light" &&
                  notes_text(toasts, L"language") == L"auto (Windows' language) or en, de, fi" &&
                  notes_text(toasts, L"key") ==
                      L"opens the list: one key or up to three held together, like F11 or Ctrl+Shift+A (larp takes "
                      L"F6, F7, F8, F9, F10)",
              "notes: each setting's own, without its name");
        const IniFile weather = read_ini(kWeather, L"weather.ini");
        check(notes_text(weather, L"spell_hours_max") == L"How long a spell lasts, in hours." &&
                  notes_text(weather, L"key_next_weather") == L"the next weather now" &&
                  notes_text(weather, L"key_storm") == L"a storm now" &&
                  entry(weather, L"key_storm")->block.find(L"F1 to F12") != std::wstring::npos &&
                  entry(weather, L"storm")->section == L"dev" && entry(weather, L"enabled")->section == L"weather",
              "notes: shared by settings that start alike, each key's own part, its section");
        check(takes_of(weather.comments) == Takes::kAtStart && takes_of(read_ini(kToasts).comments) == Takes::kUnknown,
              "when a mod takes a change: restart, or not said");
        const IniFile editor = read_ini(kEditor, L"editor.ini");
        check(takes_of(editor.comments) == Takes::kAtOnce, "read again: at once");
        check(notes_text(editor, L"enabled") == L"0: off. 1: she wears the chosen look" &&
                  notes_text(editor, L"period") == L"" &&
                  notes_text(editor, L"copy_mode") ==
                      L"what a click copies (0 everything, 1 clothes, 2 body, 3 head; the chips set it)." &&
                  notes_text(editor, L"copy_any_sex") == L"copy_any_sex=1 (test) applies to Body only" &&
                  notes_text(editor, L"walk_style") == L"Walking style: 1 on, 0 the game's own walk." &&
                  notes_text(editor, L"walk_style_fight") ==
                      L"walk_style_fight=1 (test): the game's own while aiming." &&
                  notes_text(editor, L"walk_motion") == L"walk_motion=1 (test): their walk animations too" &&
                  notes_text(editor, L"skin_gain") == L"strength in percent (100 default; more if a line stays)" &&
                  notes_text(editor, L"stock") == L"stock hair (hex): the person's hair" &&
                  notes_text(editor, L"add") == L"",
              "notes: the file's title left out, a setting put aside ends notes, each setting's part of shared notes");
        if (notes_text(editor, L"copy_mode") !=
            L"what a click copies (0 everything, 1 clothes, 2 body, 3 head; the chips set it).") {
            for (const wchar_t* k : {L"enabled", L"period", L"copy_mode", L"copy_any_sex", L"walk_style",
                                     L"walk_style_fight", L"walk_motion", L"skin_gain", L"stock", L"add"})
                std::printf("  %s: '%s'\n", utf8(k).c_str(), utf8(notes_text(editor, k)).c_str());
        }
    }
    {
        // What each setting is.
        ModRow m;
        m.file = L"x";
        Env env;
        env.layouts = layouts;
        env.read = [](const std::wstring& path) -> std::optional<std::string> {
            if (path == L"toasts.ini")
                return std::string(kToasts);
            if (path == L"weather.ini")
                return std::string(kWeather);
            if (path == L"editor.ini")
                return std::string(kEditor);
            return std::nullopt;
        };
        m.file = L"toasts.ini";
        load_settings(m, env);
        const Row* language = row_named(m, L"language");
        const Row* corner = row_named(m, L"corner");
        const Row* volume = row_named(m, L"volume");
        const Row* scale = row_named(m, L"scale");
        const Row* seconds = row_named(m, L"seconds");
        const Row* key = row_named(m, L"key");
        const Row* pad = row_named(m, L"pad");
        check(language && language->kind == Row::kChoice && language->choices.size() == 4 &&
                  language->choices[3] == L"fi" && corner && corner->kind == Row::kChoice &&
                  corner->choices.size() == 5 && row_named(m, L"theme")->choices.size() == 3 &&
                  row_named(m, L"sound")->choices == std::vector<std::wstring>({L"on", L"off"}),
              "choices from the notes: listed, after a colon, with 'or'");
        check(volume && volume->kind == Row::kNumber && volume->min == 0 && volume->max == 100 && volume->step == 1 &&
                  scale && scale->kind == Row::kNumber && scale->min == 0.6 && scale->max == 2.0 &&
                  std::fabs(scale->step - 0.1) < 1e-9 && seconds && seconds->kind == Row::kNumber &&
                  seconds->decimals == 1 && seconds->max == 15,
              "numbers with their ranges and steps");
        check(key && key->kind == Row::kKey && key->vk == VK_F11 && key->style.combos && key->style.f_max == 24 &&
                  key->label == "Key" && pad && pad->kind == Row::kText,
              "a key that may be held with others; button combos are text");
        m.file = L"weather.ini";
        load_settings(m, env);
        check(m.rows.size() >= 2 && m.rows[0].kind == Row::kHeading && m.rows[0].label == "Weather" &&
                  row_named(m, L"enabled")->kind == Row::kChoice && is_toggle(*row_named(m, L"enabled")) &&
                  row_named(m, L"variance")->choices == std::vector<std::wstring>({L"low", L"medium", L"high"}) &&
                  row_named(m, L"force")->kind == Row::kText && row_named(m, L"storm")->choices.size() == 5 &&
                  row_named(m, L"fair_share")->kind == Row::kNumber && row_named(m, L"fair_share")->has_min &&
                  !row_named(m, L"fair_share")->has_max,
              "sections as headings; on/off, named choices, a setting named in a note isn't a choice");
        const Row* next = row_named(m, L"key_next_weather");
        check(next && next->kind == Row::kKey && next->vk == VK_PRIOR && next->label == "Next weather key" &&
                  next->about == "The next weather now" && next->style.hex && next->style.f_max == 12 &&
                  next->style.numpad == L"NumPad" && !next->style.combos,
              "a key with the names its notes give");
        m.file = L"editor.ini";
        load_settings(m, env);
        check(is_toggle(*row_named(m, L"enabled")) &&
                  row_named(m, L"apply_mode")->choices == std::vector<std::wstring>({L"0", L"1", L"2"}) &&
                  row_named(m, L"period")->kind == Row::kNumber && row_named(m, L"period")->decimals == 1 &&
                  row_named(m, L"copy_mode")->choices.size() == 4 && is_toggle(*row_named(m, L"copy_any_sex")) &&
                  is_toggle(*row_named(m, L"walk_style")) && is_toggle(*row_named(m, L"walk_motion")) &&
                  row_named(m, L"garment_any")->kind == Row::kNumber &&
                  row_named(m, L"skin_gain")->kind == Row::kNumber && row_named(m, L"stock")->kind == Row::kText &&
                  row_named(m, L"add")->kind == Row::kText && shown(*row_named(m, L"add"), layouts) == "None",
              "numbered choices, 0/1 toggles, numbers to add up, text");
        const Row* editor_key = row_named(m, L"editor_key");
        check(editor_key && editor_key->vk == VK_F5 && editor_key->style.hex && editor_key->style.f_max == 24 &&
                  shown(*editor_key, layouts) == "F5",
              "a key the page wouldn't give (F5) still shows");
        check(utf8(meaning_of(row_named(m, L"copy_mode")->notes, L"1")) == "clothes" &&
                  utf8(meaning_of(row_named(m, L"apply_mode")->notes, L"2")) == "plain only",
              "what a value means, from the notes");
        check(row_named(m, L"copy_any_sex")->about == "copy_any_sex=1 (test) applies to Body only" &&
                  row_named(m, L"enabled")->about == "0: off. 1: she wears the chosen look",
              "notes that start with a setting's name keep it as written");
        check(row_words(m, *row_named(m, L"stock")) ==
                  "Stock hair (hex): the person's hair. The page can't type text: change it in editor.ini.",
              "a text row: what it is, and where to change it");
    }

    // --- versions and pages ---
    {
        const char raw[] = "Achievements\0\0\0\x05" "3.2.0\0phone-kit\0\0\0\x05" "0.3.0\0ViceUnbound v1.0.0";
        const std::string bin(raw, sizeof raw);
        check(version_after(bin, {"Achievements"}, 12, false, false, 2) == "3.2.0" &&
                  version_after(bin, {"phone-kit"}, 12, false, false, 2) == "0.3.0" &&
                  version_after(bin, {"ViceUnbound"}, 12, false, false, 2) == "1.0.0",
              "a version a few bytes after the mod's name in its file");
        check(version_after("Weather update 1.2.3 and 2.0", {"Weather"}, 12, false, false, 2).empty() &&
                  version_after("Toasts 1.2", {"Toasts"}, 12, false, false, 2).empty() &&
                  version_after("Toasts 41.2.3.4x", {"Toasts"}, 12, false, false, 2).empty() &&
                  version_after("xToasts 2.0.0", {"to"}, 12, false, false, 2).empty(),
              "not a version: words between, one dot, letters after it, a short name");
        check(version_after("[1] modmee core 0.37.0 loaded\n[2] modmee core 0.37.1 loaded\n[3] modmee: ok\n",
                            {"modmee"}, 20, true, true, 1) == "0.37.1" &&
                  version_after("[x] VarIable Weather Everywhere 0.1.1 started", {"VarIableWeather", "VarIable Weather Everywhere"},
                                20, true, true, 1) == "0.1.1",
              "a log: the last version written after the mod's name");
        check(update_check_version("[u] update: up to date (0.3.2; latest release v0.3.2)\n") == "0.3.2" &&
                  update_check_version("nothing").empty(),
              "a log's update check");
        check(update_check_version("[u] update: up to date (0.3.2; latest release v0.3.2)\n"
                                   "  94398 update: v0.3.3 downloaded (SHA-256 checked); it loads at the next game start "
                                   "(0.3.2 kept as vi_radio.asi.old until it has run a minute)\n") == "0.3.3" &&
                  update_check_version("update: v0.3.3 downloaded (SHA-256 checked)\n"
                                       "update: up to date (0.3.3; latest release v0.3.3)\n") == "0.3.3" &&
                  update_check_version("update: v0.3.3 downloaded\nupdate: up to date (0.3.2; latest release v0.3.3)\n") ==
                      "0.3.2" &&
                  update_check_version("update: up to date (0.3.2; x)\nupdate: v0.3.3 failed: no network\n") == "0.3.2" &&
                  update_check_version("update: v0.3.3 downloaded\n") == "0.3.3",
              "a release the mod downloaded into its place counts, the last update line wins (vi_radio 0.3.3)");
        check(script_version("-- x\nlocal VERSION = \"0.3.0\"\n") == "0.3.0" &&
                  script_version("local API_VERSION = \"9.9.9\"\nversion='1.2'\n") == "1.2" &&
                  script_version("version = 3\n").empty(),
              "a script's VERSION");
        check(github_page("https://github.com/IkBrian/VI-Presence.git/") == "github.com/IkBrian/VI-Presence" &&
                  github_page("http://www.github.com/a/b") == "github.com/a/b" && github_page("github.com/a").empty() &&
                  github_page("https://gitlab.com/a/b").empty() && github_page("github.com/a/b c").empty() &&
                  maker_of("github.com/jazzuui/PhoneWallpaper") == "jazzuui" && maker_of("").empty(),
              "a mod's GitHub page, and who made it");
        int known_pages = 0;
        for (const Known& k : kKnown)
            known_pages += github_page(k.link) == k.link ? 1 : 0;
        check(known_pages == static_cast<int>(std::size(kKnown)), "the pages the page knows are GitHub pages");
    }

    // --- finding the mods ---
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    const std::wstring root = std::wstring(temp) + L"managemods_test_" + std::to_wstring(GetCurrentProcessId());
    const std::wstring larp = root + L"\\larp", user = larp + L"\\mods", runner = root + L"\\runner";
    const std::wstring apps = runner + L"\\scripts\\phone_kit\\apps";
    const auto build_fixture = [&] {
        remove_folder(root);
        for (const std::wstring& f : {root, larp, user, user + L"\\PhoneWallpaper", user + L"\\Lonely", larp + L"\\toasts",
                                      runner, runner + L"\\mods", runner + L"\\plugins", runner + L"\\plugins\\.disabled",
                                      runner + L"\\scripts", runner + L"\\scripts\\.disabled", runner + L"\\scripts\\sub",
                                      runner + L"\\scripts\\phone_kit", apps, apps + L"\\living-cars", apps + L"\\other-app"})
            CreateDirectoryW(f.c_str(), nullptr);
        for (const std::wstring& f :
             {user + L"\\Toasts.dll", user + L"\\Parked.dll.disabled", user + L"\\Shared.asi", user + L"\\notes.txt",
              runner + L"\\mods\\Living.asi", runner + L"\\mods\\Shared.asi", runner + L"\\plugins\\Editor.asi",
              runner + L"\\plugins\\PhoneWallpaper.asi", runner + L"\\plugins\\ManageMods.asi",
              runner + L"\\plugins\\ModSettings.asi", runner + L"\\plugins\\vise-luau.asi", runner + L"\\plugins\\vise-menu.asi",
              runner + L"\\plugins\\Refused.asi", runner + L"\\plugins\\.disabled\\hello.asi",
              runner + L"\\plugins\\.disabled\\Sleeper.asi", runner + L"\\scripts\\street_scene.luau",
              runner + L"\\scripts\\street_scene_settings.luau", runner + L"\\scripts\\sub\\inner.luau",
              runner + L"\\scripts\\.disabled\\napping.luau"})
            write_file(f, "MZ");
        write_file(user + L"\\Weather.dll", std::string("MZ\0\0Weather\0\0v2.4.1\0", 20));
        write_file(user + L"\\VI-Presence.dll", std::string(189952, 'x'));
        write_file(runner + L"\\scripts\\lone_script.luau", "local VERSION = \"0.3.0\"\nprint('hi')\n");
        write_file(runner + L"\\mods\\Living.log", "[12:00] Living core 1.9.0 loaded\n[12:01] living: ok\n");
        write_file(apps + L"\\living-cars\\app.json", "{\"catalog\": \"{mods}/release/mods/Living/phone/cars.json\"}");
        write_file(apps + L"\\other-app\\app.json", "{\"name\": \"other\"}");
        write_file(user + L"\\Weather.ini", kWeather);
        write_file(larp + L"\\toasts\\config.ini", kToasts);
        write_file(runner + L"\\plugins\\editor.ini", kEditor);
        write_file(user + L"\\PhoneWallpaper\\modsettings.ini", kPhoneWallpaperInfo);
        write_file(user + L"\\PhoneWallpaper\\PhoneWallpaper.ini", kSettingsMore);
        write_file(user + L"\\Lonely\\modsettings.ini",
                   "[mod]\r\nname=Lonely Mod\r\nfile=lonely.ini\r\nlive=0\r\n[key]\r\nid=go\r\nname=Go\r\ndefault=G\r\n"
                   "refuse=H\r\n");
    };
    build_fixture();

    const std::string vise_log =
        "[INFO] loaded plugin 'Editor.asi'\n"
        "[ERROR] plugin 'Refused.asi' rejected host ABI 1.8 (plugin declared ABI 1.7; vise_plugin_init returned "
        "abi_mismatch)\n";
    Places at;
    at.user_mods = user;
    at.runner_mods = runner + L"\\mods";
    at.plugins = runner + L"\\plugins";
    at.scripts = runner + L"\\scripts";
    at.self = L"ManageMods.asi";
    at.vise_own = vise_own_plugins(std::string("{\"bundled_plugins\": [\"plugins/vise-luau.asi\", "
                                               "\"plugins/vise-menu.asi\"]}"));
    at.vise_log = vise_log;

    Env env;
    env.layouts = finnish.empty() ? layouts : finnish;
    env.controls = read_controls("LookLeft = J\r\nA = Shift, Enter\r\nHeadlights = H\r\nX = Space, X\r\nY = F\r\n");
    std::vector<std::string> logged;
    env.read = [](const std::wstring& path) { return read_file(path); };
    env.write = [](const std::wstring& path, const std::string& bytes, std::string* error) {
        return write_file(path, bytes, error);
    };
    env.log = [&logged](const std::string& text) { logged.push_back(text); };
    env.list = [](const std::wstring& folder) { return list_folder(folder); };
    const std::wstring loaded_user_shared = lower(user + L"\\Shared.asi");
    env.loaded = [&](const std::wstring& path) {
        const std::wstring low = lower(path), name = lower(leaf(path));
        if (name == L"shared.asi")
            return low == loaded_user_shared;
        return name == L"toasts.dll" || name == L"weather.dll" || name == L"editor.asi" ||
               name == L"phonewallpaper.asi" || name == L"vise-luau.asi" || name == L"vi-presence.dll";
    };
    env.version = [](const std::wstring& path) { return lower(leaf(path)) == L"toasts.dll" ? std::string("3.2.0") : std::string(); };
    env.size = [](const std::wstring& path) { return file_size(path); };
    env.head = [](const std::wstring& path, DWORD n) { return read_head(path, n); };
    env.tail = [](const std::wstring& path, DWORD n) { return read_tail(path, n); };
    env.move = [](const std::wstring& from, const std::wstring& to, std::string* error) { return move_path(from, to, error); };
    std::vector<std::string> opened;
    env.open_link = [&opened](const std::string& url) {
        opened.push_back(url);
        return true;
    };
    int restarts = 0;
    std::string restart_error;
    env.restart = [&](std::string* error) {
        ++restarts;
        if (restart_error.empty())
            return true;
        if (error)
            *error = restart_error;
        return false;
    };
    env.backups = user + L"\\ManageMods\\backups";

    std::vector<ModRow> found = find_mods(at, env);
    {
        std::string names;
        for (const ModRow& m : found)
            names += (names.empty() ? "" : ", ") + m.name + (m.want_on ? "" : " (off)");
        std::printf("  found: %s\n", names.c_str());
        check(names == "Editor, Living, Lonely Mod, Lone script, Phone Wallpaper, Refused, Shared, Street Scene, "
                       "Toasts, VI-Presence, Weather, Napping (off), Parked (off), Sleeper (off)",
              "every mod, turned on first, then off, each by name (with settings or not): not VISE's own, not this "
              "one (nor Mod Settings)");
        bool groups_kept = true;
        for (const ModRow& m : found)
            groups_kept = groups_kept && m.group == group_of(m);
        check(groups_kept, "each mod knows its group");
        Page probe;
        probe.mods = found;
        const auto get = [&](const char* name) -> const ModRow& {
            const int i = mod_index(probe, name);
            static const ModRow none;
            return i < 0 ? none : probe.mods[static_cast<std::size_t>(i)];
        };
        check(get("Toasts").version == "3.2.0" && get("Weather").version == "2.4.1" && get("Living").version == "1.9.0" &&
                  get("Lone script").version == "0.3.0" && get("VI-Presence").version == "1.0.0" &&
                  get("Phone Wallpaper").version == "1.5.0" && get("Editor").version.empty(),
              "versions: the file's own, after its name in it, its log, a script's VERSION, a release by size, "
              "modsettings.ini's");
        check(get("VI-Presence").link == "github.com/IkBrian/VI-Presence" &&
                  get("VI-Presence").about.find("Discord") != std::string::npos && get("Toasts").link.empty(),
              "a mod the page knows: its name, what it does, its GitHub page");
        check(get("Toasts").running && lower(get("Toasts").file) == lower(larp + L"\\toasts\\config.ini") &&
                  lower(get("Weather").file) == lower(user + L"\\Weather.ini") &&
                  lower(get("Editor").file) == lower(runner + L"\\plugins\\editor.ini"),
              "settings files beside a mod, and in a folder of its name above the mods folder");
        const ModRow& living = get("Living");
        check(!living.running && living.state == "Not running: VODKA didn't load it" &&
                  living.problem == "It has no settings file the page can find." && get("Shared").running &&
                  lower(get("Shared").files[0].on_path) == loaded_user_shared,
              "a mod VODKA didn't load; one name in both mods folders is the first one's");
        check(living.files.size() == 2 && living.files[1].folder && living.files[1].on &&
                  lower(living.files[1].on_path) == lower(apps + L"\\living-cars") &&
                  lower(living.files[1].off_path) == lower(apps + L"\\.disabled\\living-cars"),
              "a mod's Phone Kit app is one of its files (its app.json names the mod's folder)");
        // A VISE plugin's Phone Kit apps by its folder in plugins\ (VISE 0.9.1
        // moved the runner's .asi mods there with their folders), in either
        // slash, with or without the old mods\ path beside it; a longer name
        // isn't the mod's folder (3.2.1).
        {
            const std::wstring top = root + L"_apps", run2 = top + L"\\runner";
            const std::wstring apps2 = run2 + L"\\scripts\\phone_kit\\apps";
            remove_folder(top);
            for (const std::wstring& f : {top, run2, run2 + L"\\mods", run2 + L"\\plugins", run2 + L"\\scripts",
                                          run2 + L"\\scripts\\phone_kit", apps2, apps2 + L"\\estate-homes",
                                          apps2 + L"\\estate-shops", apps2 + L"\\estate-cars", apps2 + L"\\stranger"})
                CreateDirectoryW(f.c_str(), nullptr);
            write_file(run2 + L"\\plugins\\Estate.asi", "MZ");
            write_file(apps2 + L"\\estate-homes\\app.json",
                       "{\"catalog\": \"{mods}/release/plugins/Estate/phone/homes.json\"}");
            write_file(apps2 + L"\\estate-shops\\app.json",
                       "{\"catalog\": [\"{mods}/release/plugins/Estate/phone/shops.json\", "
                       "\"{mods}/release/mods/Estate/phone/shops.json\"]}");
            write_file(apps2 + L"\\estate-cars\\app.json",
                       "{\"catalog\": \"{mods}\\\\release\\\\plugins\\\\Estate\\\\phone\\\\cars.json\"}");
            write_file(apps2 + L"\\stranger\\app.json",
                       "{\"catalog\": \"{mods}/release/plugins/EstateAgent/phone/list.json\"}");
            Places at2;
            at2.runner_mods = run2 + L"\\mods";
            at2.plugins = run2 + L"\\plugins";
            at2.scripts = run2 + L"\\scripts";
            at2.self = L"ManageMods.asi";
            at2.vise_own = vise_own_plugins(std::nullopt);
            const std::vector<ModRow> found2 = find_mods(at2, env);
            const ModRow* estate = nullptr;
            for (const ModRow& m : found2) {
                if (m.name == "Estate")
                    estate = &m;
            }
            std::vector<std::wstring> on2, off2;
            if (estate) {
                for (const ModFile& f : estate->files) {
                    on2.push_back(lower(f.on_path));
                    off2.push_back(lower(f.off_path));
                }
            }
            const auto has = [](const std::vector<std::wstring>& list, const std::wstring& path) {
                return std::find(list.begin(), list.end(), lower(path)) != list.end();
            };
            check(estate && estate->kind == kVisePlugin && estate->files.size() == 4 &&
                      has(off2, run2 + L"\\plugins\\.disabled\\Estate.asi") && has(on2, apps2 + L"\\estate-homes") &&
                      has(off2, apps2 + L"\\.disabled\\estate-homes") && has(on2, apps2 + L"\\estate-shops") &&
                      has(on2, apps2 + L"\\estate-cars") && !has(on2, apps2 + L"\\stranger"),
                  "a VISE plugin's Phone Kit apps: by its folder in plugins\\ (VISE 0.9.1) as well as in mods\\, "
                  "either slash; not an app of a longer name's folder");
            remove_folder(top);
        }
        // 3.5.3: ViceLiving 1.17: its helper plugin and its phone's script are
        // its files, with one switch for the three; its phone is its own (no
        // Phone Kit needed). What it puts back while it runs on after it was
        // turned off is turned off again.
        {
            const std::wstring top = root + L"_viceliving", run3 = top + L"\\runner";
            const std::wstring mods3 = run3 + L"\\mods", plugins3 = run3 + L"\\plugins", scripts3 = run3 + L"\\scripts";
            const std::wstring apps3 = scripts3 + L"\\phone_kit\\apps";
            const std::wstring own = plugins3 + L"\\ViceLiving.asi", link = plugins3 + L"\\ViceLivingLink.asi";
            const std::wstring phone = scripts3 + L"\\vice_living_phone.luau";
            const std::wstring own_off = plugins3 + L"\\.disabled\\ViceLiving.asi";
            const std::wstring link_off = plugins3 + L"\\.disabled\\ViceLivingLink.asi";
            const std::wstring phone_off = scripts3 + L"\\.disabled\\vice_living_phone.luau";
            const std::string phone_text = "-- Vice Living's phone\nlocal VERSION = \"1.16\"\n";
            const auto there = [](std::initializer_list<const std::wstring*> paths) {
                return std::all_of(paths.begin(), paths.end(), [](const std::wstring* p) { return path_exists(*p); });
            };
            const auto gone = [](std::initializer_list<const std::wstring*> paths) {
                return std::none_of(paths.begin(), paths.end(), [](const std::wstring* p) { return path_exists(*p); });
            };
            remove_folder(top);
            for (const std::wstring& f : {top, run3, mods3, plugins3, scripts3, scripts3 + L"\\phone_kit", apps3})
                CreateDirectoryW(f.c_str(), nullptr);
            write_file(own, std::string(2729472, 'x'));   // 1.17's size
            // The helper: a real .dll, to have it loaded as the game has it.
            wchar_t system[MAX_PATH] = {};
            GetSystemDirectoryW(system, MAX_PATH);
            const bool have_link = CopyFileW((std::wstring(system) + L"\\version.dll").c_str(), link.c_str(), FALSE) != 0;
            write_file(phone, phone_text);
            Places at3;
            at3.user_mods = mods3;
            at3.runner_mods = mods3;
            at3.plugins = plugins3;
            at3.scripts = scripts3;
            at3.self = L"ManageMods.asi";
            at3.vise_own = vise_own_plugins(std::nullopt);
            at3.vise_log = "[ERROR] plugin 'ViceLivingLink.asi' rejected host ABI 1.8 (plugin declared ABI 1.9; "
                           "vise_plugin_init returned abi_mismatch)\n";
            bool link_loads = true;
            Env le = env;
            le.turned = std::make_shared<std::vector<std::wstring>>();
            le.off = std::make_shared<OffFiles>();
            le.loaded = [&link_loads](const std::wstring& path) {
                const std::wstring name = lower(leaf(path));
                return name == L"viceliving.asi" || name == L"vise-luau.asi" || (link_loads && name == L"vicelivinglink.asi");
            };
            std::vector<std::string> said;
            le.log = [&said](const std::string& text) { said.push_back(text); };
            const auto find3 = [&] { return find_mods(at3, le); };
            const auto turn3 = [&](bool on) {   // its switch, then Ok
                Page p;
                p.mods = find3();
                if (p.mods.empty())
                    return false;
                set_on(p, 0, on);
                return commit(p, le) && !any_changes(p) && p.mods[0].on == on;
            };

            std::vector<ModRow> rows = find3();
            check(have_link && rows.size() == 1 && rows[0].name == "ViceLiving" && rows[0].kind == kVisePlugin &&
                      rows[0].files.size() == 3 && lower(rows[0].files[0].on_path) == lower(own) &&
                      lower(rows[0].files[1].on_path) == lower(link) && lower(rows[0].files[2].on_path) == lower(phone) &&
                      rows[0].on && rows[0].running && rows[0].state == "Running" && rows[0].why.empty(),
                  "3.5.3: ViceLiving's helper plugin and its phone's script are its files: one row");
            check(rows[0].version == "1.17" && rows[0].needs.empty(),
                  "3.5.3: its own file's release (1.17) before its phone's script (1.16); it needs no Phone Kit");
            link_loads = false;
            rows = find3();
            check(rows.size() == 1 && rows[0].running &&
                      rows[0].why.find("ViceLivingLink.asi: rejected host ABI 1.8 (") == 0 &&
                      mod_words(rows[0], false).find(" VISE's log: ViceLivingLink.asi: rejected host ABI 1.8 (") !=
                          std::string::npos,
                  "3.5.3: its helper refused by VISE: its row says so, and why");
            link_loads = true;
            write_file(own, "MZ");
            rows = find3();
            check(rows.size() == 1 && rows[0].version == "1.16",
                  "3.5.3: a file the page doesn't know: the version its phone's script says");

            // Off, with the helper loaded as the game has it: all three.
            HMODULE held = LoadLibraryExW(link.c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
            check(held && turn3(false) && gone({&own, &link, &phone}) && there({&own_off, &link_off, &phone_off}) &&
                      le.off->files.size() == 2,
                  "3.5.3: ViceLiving turned off: its three files, the helper the game has loaded too");
            keep_off(*le.off, le.log);
            check(gone({&own, &link, &phone}) && le.off->files.size() == 2, "3.5.3: nothing back: nothing to do");
            // It was turned off in the start menu: it runs once the game has
            // loaded, and puts the two back from its own folder.
            said.clear();
            CopyFileW(link_off.c_str(), link.c_str(), FALSE);
            write_file(phone, phone_text);
            keep_off(*le.off, le.log);
            check(gone({&own, &link, &phone}) && there({&own_off, &link_off, &phone_off}) &&
                      file_text(phone_off) == phone_text && le.off->files.empty() && said.size() == 2 &&
                      said[0].find("ViceLiving: '") == 0 && said[0].find("ViceLivingLink.asi' was back") != std::string::npos,
                  "3.5.3: the two it put back are turned off again, the helper's turned-off file still loaded");
            write_file(phone, phone_text);
            keep_off(*le.off, le.log);
            check(there({&phone, &phone_off}), "3.5.3: each once: put back again, it stays");
            if (held)
                FreeLibrary(held);

            // That file is there twice, the same: on, then off again.
            rows = find3();
            check(rows.size() == 1 && !rows[0].on && rows[0].files.size() == 3, "3.5.3: a file there twice counts once");
            check(turn3(true) && there({&own, &link, &phone, &phone_off}) && gone({&own_off, &link_off}) &&
                      le.off->files.empty(),
                  "3.5.3: ViceLiving turned on again");
            check(turn3(false) && gone({&own, &link, &phone}) && there({&own_off, &link_off, &phone_off}),
                  "3.5.3: off again: the same file there already is no obstacle, one of the two goes");

            // Another version put back: never over the one turned off.
            said.clear();
            write_file(phone, "-- another version\n");
            for (int i = 0; i < 4; ++i)
                keep_off(*le.off, le.log);
            const bool waits = said.empty() && le.off->files.size() == 2;
            keep_off(*le.off, le.log);
            check(waits && said.size() == 1 && said[0].find("can't be turned off again: there is a vice_living_phone.luau "
                                                            "there already") != std::string::npos &&
                      le.off->files.size() == 1 && there({&phone}) && file_text(phone_off) == phone_text,
                  "3.5.3: another version put back: not over the one turned off; five tries, then it stays");
            DeleteFileW(phone.c_str());
            // The mod itself put back by hand: its files are left alone.
            CopyFileW(own_off.c_str(), own.c_str(), FALSE);
            CopyFileW(link_off.c_str(), link.c_str(), FALSE);
            keep_off(*le.off, le.log);
            check(there({&own, &link}) && le.off->files.empty() && said.size() == 1,
                  "3.5.3: its own file back too: someone put the mod there, and nothing is touched");

            // ViceLiving 1.13, with its helper of then and its Phone Kit apps.
            for (const std::wstring* f : {&own_off, &link, &link_off, &phone, &phone_off})
                DeleteFileW(f->c_str());
            write_file(own, std::string(2373120, 'x'));
            write_file(link, "MZ link");
            CreateDirectoryW((apps3 + L"\\living-homes").c_str(), nullptr);
            write_file(apps3 + L"\\living-homes\\app.json",
                       "{\"catalog\": \"{mods}/release/plugins/ViceLiving/phone/homes.json\"}");
            rows = find3();
            check(rows.size() == 1 && rows[0].files.size() == 3 && rows[0].files[2].folder && rows[0].version == "1.13" &&
                      rows[0].needs == "Phone Kit",
                  "3.5.3: ViceLiving 1.13, its helper but no phone of its own: it needs Phone Kit still");

            // A copy of it turned off in the mods folder too: the helper and
            // the script go with the one that is on.
            remove_folder(apps3 + L"\\living-homes");
            write_file(phone, phone_text);
            write_file(mods3 + L"\\ViceLiving.asi.disabled", "MZ");
            rows = find3();
            const auto on_row = std::find_if(rows.begin(), rows.end(), [](const ModRow& m) { return m.on; });
            check(rows.size() == 2 && on_row != rows.end() && on_row->kind == kVisePlugin && on_row->files.size() == 3 &&
                      on_row->needs.empty() && rows[1].files.size() == 1 && !rows[1].on && rows[1].kind == kVodkaMod,
                  "3.5.3: in both folders, off in one: its helper and its script go with the one that is on");
            DeleteFileW((mods3 + L"\\ViceLiving.asi.disabled").c_str());

            // The helper without its mod.
            DeleteFileW(own.c_str());
            DeleteFileW(phone.c_str());
            rows = find3();
            check(rows.size() == 1 && rows[0].name == "ViceLivingLink" && rows[0].files.size() == 1,
                  "3.5.3: the helper without its mod: a row of its own");
            remove_folder(top);
        }
        check(!get("Refused").running && get("Refused").why.find("rejected host ABI 1.8") == 0,
              "a plugin VISE refused, and why, from its log");
        const ModRow& street = get("Street Scene");
        check(street.state == "Running" && street.files.size() == 2 && street.kind == kViseScript &&
                  street.problem == kStreetAppNote && !street.street && get("Lone script").running,
              "scripts: a script of another's name is part of it; Street Scene with its phone app: the app has "
              "its settings");
        const ModRow& parked = get("Parked");
        check(!parked.on && !parked.want_on && parked.state == "Off" && parked.kind == kVodkaMod &&
                  lower(parked.files[0].off_path) == lower(user + L"\\Parked.dll.disabled") &&
                  lower(parked.files[0].on_path) == lower(user + L"\\Parked.dll"),
              "a VODKA mod turned off: X.dll.disabled");
        check(!get("Sleeper").on && get("Sleeper").kind == kVisePlugin &&
                  lower(get("Sleeper").files[0].off_path) == lower(runner + L"\\plugins\\.disabled\\Sleeper.asi") &&
                  !get("Napping").on && get("Napping").kind == kViseScript &&
                  lower(get("Napping").files[0].on_path) == lower(runner + L"\\scripts\\napping.luau"),
              "a VISE plugin or script turned off: in its .disabled folder (VISE's own there is left out)");
        const ModRow& pw = get("Phone Wallpaper");
        check(pw.rows.size() == 9 + 1 + 4 + 1 && pw.rows[9].kind == Row::kHeading && pw.rows[9].label == "More settings" &&
                  pw.rows.back().kind == Row::kDefaults && pw.takes == Takes::kAtStart &&
                  is_toggle(*row_named(pw, L"camera")) && row_named(pw, L"max_height")->max == 2048 &&
                  row_named(pw, L"max_height")->step == 10 && pw.disk && !pw.draft,
              "a mod with a modsettings.ini: its keys, then its other settings, then Restore default keys");
        check(!get("Lonely Mod").running && get("Lonely Mod").state == "Its plugin wasn't found" &&
                  get("Lonely Mod").files.empty() && get("Lonely Mod").rows.size() == 2,
              "a modsettings.ini without its mod still shows");
    }

    const auto in_draft = [](const ModRow& m, const wchar_t* section, const wchar_t* key) {
        const IniFile ini = read_ini(settings_text(m).value_or(std::string{}));
        for (const Entry& e : ini.entries) {
            if (same_word(e.key, key) && same_word(e.section, section))
                return e.value;
        }
        return std::wstring(L"<none>");
    };
    const auto fresh_page = [&](Env& e) {
        Page p;
        p.root = user;
        p.layouts = e.layouts;
        p.back_key = "Backspace";
        p.alt_key = "F";
        at.turned = e.turned ? *e.turned : std::vector<std::wstring>{};
        p.mods = find_mods(at, e);
        return p;
    };
    double now = 100.0;
    const auto open_mod = [&](Page& p, const char* name) {
        p.mode = kList;
        p.mod = mod_index(p, name);
        p.status.clear();
        page_act(p, kAccept, env, now);
        return p.mode == kWindow;
    };
    // The window's Ok, then the list.
    const auto keep_window = [&](Page& p) {
        p.capture = false;
        p.on_buttons = true;
        p.button = 0;
        page_act(p, kAccept, env, now);
    };
    // Out of the page by a button of the question asked on the way out.
    const auto leave_by = [&](Page& p, int button) {
        p.mode = kList;
        page_act(p, kBack, env, now);
        if (p.mode == kLeave) {
            p.button = button;
            page_act(p, kAccept, env, now);
        }
    };

    // --- a mod's settings window ---
    {
        Page page = fresh_page(env);
        page.mod = mod_index(page, "Living");
        page_act(page, kAccept, env, now);
        check(page.mode == kList && page.status == "It has no settings file the page can find.",
              "A on a mod without settings: why, and the list stays");
        page_act(page, kDown, env, now);
        check(page.mod == mod_index(page, "Lonely Mod") && page.status.empty(), "down: the next mod");

        // Toasts: choices, numbers, a key held with others, text; nothing saved yet.
        const std::wstring toasts_ini = larp + L"\\toasts\\config.ini";
        check(open_mod(page, "Toasts"), "A on a mod: its settings window");
        ModRow& t = page.mods[static_cast<std::size_t>(page.mod)];
        check(page.row == row_index(t, L"language") && !page.on_buttons, "the window: its first setting");
        page_act(page, kRight, env, now);
        check(in_draft(t, L"", L"language") == L"en" && settings_text(t)->find("\nlanguage = en\n") != std::string::npos &&
                  file_text(toasts_ini) == kToasts && page.status == "Language is now en." && page.tone == kGood,
              "right: the next choice, with the file's spaces, kept by the page; the file not written yet");
        page_act(page, kLeft, env, now);
        page_act(page, kLeft, env, now);
        check(in_draft(t, L"", L"language") == L"fi", "left from the first choice: the last");
        page_act(page, kDown, env, now);
        page_act(page, kAccept, env, now);
        check(in_draft(t, L"", L"theme") == L"dark", "A on a choice: the next one");
        page.row = row_index(t, L"volume");
        page_act(page, kRight, env, now);
        check(in_draft(t, L"", L"volume") == L"81", "right on a number: one step up");
        page.repeats = 25;
        page_act(page, kRight, env, now);
        page_act(page, kRight, env, now);
        page.repeats = 0;
        check(in_draft(t, L"", L"volume") == L"100" && page.status.find("highest") == std::string::npos,
              "held long: ten steps at once, up to its highest");
        page_act(page, kRight, env, now);
        check(in_draft(t, L"", L"volume") == L"100" && page.status.find("highest") != std::string::npos,
              "at its highest it stays, and says so");
        page.row = row_index(t, L"scale");
        page_act(page, kRight, env, now);
        check(in_draft(t, L"", L"scale") == L"1.1", "a number with a decimal: steps of 0.1");
        page.row = row_index(t, L"seconds");
        for (int i = 0; i < 40; ++i)
            page_act(page, kLeft, env, now);
        check(in_draft(t, L"", L"seconds") == L"2.0", "down to its lowest, 2");
        page.row = row_index(t, L"key");
        page_act(page, kAccept, env, now);
        check(page.capture, "A on a key: waits for one");
        page_key(page, VK_LCONTROL, VISE_KEY_MOD_CTRL, env);
        check(page.capture, "Ctrl alone: still waiting");
        page_key(page, 'J', VISE_KEY_MOD_CTRL | VISE_KEY_MOD_SHIFT, env);
        check(!page.capture && in_draft(t, L"", L"key") == L"Ctrl+Shift+J" &&
                  shown(*row_named(t, L"key"), env.layouts) == "Ctrl+Shift+J",
              "keys held together, as the mod writes them");
        page_act(page, kAccept, env, now);
        page_key(page, VK_F7, 0, env);
        check(page.capture && page.tone == kWarn, "F7 refused");
        page_key(page, VK_F12, 0, env);
        check(!page.capture && in_draft(t, L"", L"key") == L"F12", "F12 alone");
        page.row = row_index(t, L"pad");
        page_act(page, kAccept, env, now);
        check(page.status.find("can't type text") != std::string::npos && in_draft(t, L"", L"pad") == L"LB+RB+Down",
              "text: the page says where to change it");
        check(t.rows.back().kind != Row::kUndo && file_text(toasts_ini) == kToasts && changed(t),
              "nothing saved yet: no Undo changes, the file as it was");
        page.row = first_row(t);
        page_act(page, kUp, env, now);
        check(page.on_buttons && page.button == 0, "up from the first setting: Ok and Cancel");
        page_act(page, kDown, env, now);
        check(!page.on_buttons && page.row == first_row(t), "down from them: the first setting");
        page_act(page, kBack, env, now);
        check(page.mode == kWindow && page.on_buttons && page.button == 0 && page.status.find("Keep the changes?") == 0,
              "B with changes: to Ok and Cancel first");
        page_act(page, kRight, env, now);
        page_act(page, kRight, env, now);
        check(page.button == 0, "left and right between Ok and Cancel");
        page_act(page, kAccept, env, now);
        check(page.mode == kList && settings_changed(t) && file_text(toasts_ini) == kToasts &&
                  page.status.find("saved when you leave") != std::string::npos,
              "Ok: the changes kept, saved once the page is left");

        // Weather: Cancel drops what the window changed.
        const std::wstring weather_ini = user + L"\\Weather.ini";
        check(open_mod(page, "Weather"), "Weather's window");
        ModRow& w = page.mods[static_cast<std::size_t>(page.mod)];
        check(page.row == row_index(w, L"enabled"), "the first setting under the first heading");
        page_act(page, kAccept, env, now);
        check(in_draft(w, L"weather", L"enabled") == L"0" && page.status == "Enabled is now Off.", "a toggle: on to off");
        page_act(page, kBack, env, now);
        page_act(page, kRight, env, now);
        page_act(page, kAccept, env, now);
        check(page.mode == kList && !settings_changed(w) && in_draft(w, L"weather", L"enabled") == L"1" &&
                  page.status == "The changes to Weather's settings are dropped.",
              "Cancel: what the window changed is dropped");
        open_mod(page, "Weather");
        ModRow& w2 = page.mods[static_cast<std::size_t>(page.mod)];
        page.row = row_index(w2, L"variance");
        page_act(page, kRight, env, now);
        check(in_draft(w2, L"weather", L"variance") == L"low" &&
                  page.status.find("(each lasts 3 to 8 hours)") != std::string::npos,
              "after the last choice the first, and what it means");
        page.row = row_index(w2, L"key_next_weather");
        const auto press = [&](uint32_t vk) {
            page_act(page, kAccept, env, now);
            page_key(page, vk, 0, env);
            return in_draft(page.mods[static_cast<std::size_t>(page.mod)], L"dev", L"key_next_weather");
        };
        check(press(VK_HOME) == L"Home" && press('J') == L"0x4A" && press(VK_F11) == L"F11" && press(VK_F13) == L"0x7C" &&
                  press(VK_NUMPAD5) == L"NumPad5" && press(VK_DELETE) == L"Delete",
              "a key as the mod's notes name keys: Home, J as 0x4A, F11, F13 as 0x7C, NumPad5, Delete");
        check(press(VK_NEXT) == L"PageDown" && in_draft(w2, L"dev", L"key_storm") == L"Delete" &&
                  page.status.find("Storm key took Del") != std::string::npos,
              "a key another key of the mod has: they swap");
        check(press(VK_INSERT) == L"PageDown" && page.capture && page.status.find("VISE") != std::string::npos,
              "Insert is VISE's menu key");
        page_key(page, VK_ESCAPE, 0, env);
        check(!page.capture, "Esc cancels the wait");
        // 3.5.2: VISE's own keys as its settings say (vise_own_keys).
        {
            using V = std::vector<uint32_t>;
            const auto vks = [](const std::vector<std::pair<uint32_t, std::string>>& keys) {
                V v;
                for (const auto& k : keys)
                    v.push_back(k.first);
                return v;
            };
            check(vks(vise_own_keys(std::nullopt, false, true, std::nullopt, true)) == V{VK_INSERT, VK_F4},
                  "VISE's keys by default: Insert and F4 open its menu, Insert reloads ViceHook");
            check(vks(vise_own_keys(std::nullopt, true, true, std::nullopt, false)) == V{VK_INSERT},
                  "with Kerosene.asi beside vise-menu.asi, Insert alone opens the menu");
            check(vks(vise_own_keys(std::string("{\"version\": 1, \"ui\": {\"toggle_vk\": 115}}"), false, true,
                                    std::string("[keys]\r\nreload_key=145\r\n"), true)) == V{VK_F4, VK_INSERT, VK_SCROLL},
                  "the menu on F4 (Insert kept), ViceHook's reload on Scroll Lock");
            check(vks(vise_own_keys(std::string("{\"ui\":{\"toggle_vk\":36}}"), false, true, std::nullopt, true)) ==
                      V{VK_HOME, VK_INSERT},
                  "the menu on Home: Home, and Insert as ViceHook's reload");
            check(vks(vise_own_keys(std::string("{\"ui\":{\"toggle_vk\":65}}"), false, true,
                                    std::string("[keys]\nreload_key=192\n"), true)) == V{VK_INSERT, VK_F4},
                  "a menu key VISE doesn't allow (A), and ~ to reload: VISE's own defaults");
            check(vks(vise_own_keys(std::nullopt, false, false, std::string("[keys]\nreload_key = 0x7A ; F11\n"), true)) ==
                          V{VK_F11} &&
                      vks(vise_own_keys(std::nullopt, false, false, std::string("[keys]\nreload_key=\n"), true)) ==
                          V{VK_INSERT},
                  "ViceHook.ini's number in hex, and an empty one: ViceHook's Insert");
            check(vks(vise_own_keys(std::nullopt, true, true, std::string("[keys]\nreload_key=0\n"), true)) ==
                          V{VK_INSERT} &&
                      vise_own_keys(std::nullopt, false, false, std::nullopt, false).empty(),
                  "reload_key=0: no reload key; no vise-menu.asi and no ViceHook.dll: no keys of theirs");
        }
        const auto refused = [&](uint32_t vk, const char* why) {
            const bool kept = press(vk) == L"PageDown" && page.capture && page.status.find(why) != std::string::npos;
            page_key(page, VK_ESCAPE, 0, env);
            return kept && !page.capture;
        };
        env.vise_keys = vise_own_keys(std::nullopt, false, true, std::nullopt, true);
        check(refused(VK_F4, "F4 opens VISE's menu."), "F4 is refused: it opens VISE's menu too, as Insert does");
        env.vise_keys = vise_own_keys(std::string("{\"ui\":{\"toggle_vk\":36}}"), false, true,
                                      std::string("[keys]\r\nreload_key=122\r\n"), true);
        check(refused(VK_HOME, "Home opens VISE's menu.") && refused(VK_F11, "F11 reloads ViceHook.") &&
                  press(VK_F4) == L"F4" && press(VK_NEXT) == L"PageDown",
              "the keys VISE's and ViceHook's settings name are refused; F4 is free then");
        env.vise_keys.clear();
        page.row = row_index(w2, L"force");
        page_act(page, kUp, env, now);
        check(page.row == row_index(w2, L"variance"), "up: the setting above");
        page.row = row_index(w2, L"key_next_weather");
        page_act(page, kUp, env, now);
        check(page.row == row_index(w2, L"force"), "up over a heading: the setting above it");
        keep_window(page);

        // Phone Wallpaper: modsettings.ini's keys, and its other settings.
        const std::wstring pw_ini = user + L"\\PhoneWallpaper\\PhoneWallpaper.ini";
        open_mod(page, "Phone Wallpaper");
        ModRow& pw = page.mods[static_cast<std::size_t>(page.mod)];
        page_act(page, kDown, env, now);
        page_act(page, kAccept, env, now);
        check(page.capture && page.status.find("Move left") != std::string::npos, "A on a key: waits for one");
        page_key(page, VK_RETURN, 0, env);
        check(page.capture && page.status.find("A button") != std::string::npos, "Enter is refused as the game's A button");
        page_key(page, 'H', VISE_KEY_MOD_SHIFT, env);
        check(!page.capture && pw.rows[1].vk == 'H' && pw.rows[1].held == 0 &&
                  lookup(read_pairs(*settings_text(pw)), L"move_left_key") == L"H" &&
                  page.status.find("Headlights") != std::string::npos,
              "H for Move left (Shift ignored), the game's Headlights said");
        page_act(page, kAccept, env, now);
        page_key(page, 'O', 0, env);
        check(lookup(read_pairs(*settings_text(pw)), L"move_left_key") == L"O" &&
                  lookup(read_pairs(*settings_text(pw)), L"zoom_in_key") == L"H" &&
                  page.status.find("Zoom in took H") != std::string::npos,
              "a key another key has is swapped with it");
        page_act(page, kExtra, env, now);
        check(pw.rows[1].vk == 'J' && lookup(read_pairs(*settings_text(pw)), L"move_left_key") == L"J",
              "X gives a key its default");
        if (!finnish.empty()) {
            page.row = 7;
            page_act(page, kAccept, env, now);
            page_key(page, VK_OEM_7, 0, env);
            check(lookup(read_pairs(*settings_text(pw)), L"fit_key") == L"\u00C4" && pw.rows[7].vk == VK_OEM_7,
                  "a key named by its character is written as it (\xC3\x84)");
        }
        page.row = row_index(pw, L"aspect");
        page_act(page, kRight, env, now);
        check(lookup(read_pairs(*settings_text(pw)), L"aspect") == L"0.65", "its other settings: aspect up a step");
        page.row = row_index(pw, L"camera");
        page_act(page, kAccept, env, now);
        check(lookup(read_pairs(*settings_text(pw)), L"camera") == L"0" && page.status.find("Camera is now Off.") == 0,
              "camera off");
        int defaults = -1;
        for (std::size_t i = 0; i < pw.rows.size(); ++i) {
            if (pw.rows[i].kind == Row::kDefaults)
                defaults = static_cast<int>(i);
        }
        page.row = defaults;
        page_act(page, kAccept, env, now);
        const Pairs restored = read_pairs(*settings_text(pw));
        check(lookup(restored, L"zoom_in_key") == L"O" && lookup(restored, L"fit_key") == L"\u00D6" &&
                  lookup(restored, L"camera") == L"0" && page.tone == kGood,
              "Restore default keys: the keys only, at one press");
        keep_window(page);

        // Lonely Mod: a refused key; no settings file yet.
        open_mod(page, "Lonely Mod");
        page_act(page, kAccept, env, now);
        page_key(page, 'H', 0, env);
        check(page.capture && page.status.find("can't use H") != std::string::npos, "a key the mod refuses");
        page_key(page, 'B', 0, env);
        check(!page.capture && lookup(read_pairs(*settings_text(page.mods[static_cast<std::size_t>(page.mod)])), L"go") == L"B",
              "a mod with no settings file yet: one is made for it");
        {
            Page menu = page;
            page_act(menu, kAccept, env, now);
            page_act(menu, kClose, env, now);
            check(menu.close && !menu.capture, "Menu closes the page, even while it waits for a key");
        }
        keep_window(page);
        // Other mods with the same key.
        open_mod(page, "Editor");
        ModRow& ed = page.mods[static_cast<std::size_t>(page.mod)];
        page.row = row_index(ed, L"editor_key");
        page_act(page, kAccept, env, now);
        page_key(page, 'B', 0, env);
        check(in_draft(ed, L"", L"editor_key") == L"0x42" &&
                  page.status.find("Lonely Mod uses it too (Go)") != std::string::npos,
              "a key another mod has is said");
        page.row = row_index(ed, L"copy_mode");
        page_act(page, kRight, env, now);
        check(page.status == "Copy mode is now 1 (clothes).", "a numbered choice and what it means");
        check(repeats(page, kUp) && !repeats(page, kLeft), "left and right don't repeat on a choice");
        page.row = row_index(ed, L"period");
        check(repeats(page, kRight), "they repeat on a number");
        keep_window(page);

        // Leaving: the question, then Ok saves it all.
        check(any_changes(page) && changes_words(page) ==
                                       "You changed the settings of Editor, Lonely Mod, Phone Wallpaper, Toasts and Weather.",
              "what changed, in words");
        check(change_count(page) == 5, "five mods' settings: five changes");
        page_act(page, kBack, env, now);
        check(page.mode == kLeave && page.button == kLeaveOk && !page.close, "B with changes: the question first");
        page_act(page, kLeft, env, now);
        check(page.button == kLeaveCancel, "left from Ok: round to Cancel");
        page_act(page, kRight, env, now);
        page_act(page, kBack, env, now);
        check(page.mode == kList && !page.close && any_changes(page), "B: back to the list, the changes kept");
        leave_by(page, kLeaveOk);
        check(page.close && !page.restart && !any_changes(page), "Ok: saved, and the page closes");
        check(value_in(toasts_ini, L"", L"language") == L"fi" && value_in(toasts_ini, L"", L"theme") == L"dark" &&
                  value_in(toasts_ini, L"", L"volume") == L"100" && value_in(toasts_ini, L"", L"key") == L"F12" &&
                  file_text(toasts_ini).find("\nlanguage = fi\n") != std::string::npos &&
                  value_in(weather_ini, L"weather", L"enabled") == L"1" &&
                  value_in(weather_ini, L"weather", L"variance") == L"low" &&
                  value_in(weather_ini, L"dev", L"key_next_weather") == L"PageDown" &&
                  lookup(read_pairs(file_text(pw_ini)), L"camera") == L"0" &&
                  lookup(read_pairs(file_text(user + L"\\Lonely\\lonely.ini")), L"go") == L"B" &&
                  value_in(runner + L"\\plugins\\editor.ini", L"", L"editor_key") == L"0x42",
              "the files written as the windows left them");
        check(backed_up(env, toasts_ini) && read_file(backup_path(env, toasts_ini)).value_or("") == kToasts,
              "a copy of each file from before kept (Undo changes)");
        bool told = false;
        for (const std::string& line : logged)
            told = told || (line.find("Toasts: ") == 0 && line.find("saved in") != std::string::npos);
        check(told, "what was saved is logged");

        // Undo changes: the file back as it was, once saved.
        Page again = fresh_page(env);
        open_mod(again, "Toasts");
        ModRow& t2 = again.mods[static_cast<std::size_t>(again.mod)];
        check(t2.rows.back().kind == Row::kUndo && in_draft(t2, L"", L"language") == L"fi", "Undo changes is there now");
        again.row = static_cast<int>(t2.rows.size()) - 1;
        page_act(again, kAccept, env, now);
        check(*settings_text(t2) == kToasts && in_draft(t2, L"", L"language") == L"auto" && file_text(toasts_ini) != kToasts,
              "Undo changes: as it was before, kept by the page");
        keep_window(again);
        leave_by(again, kLeaveOk);
        check(file_text(toasts_ini) == kToasts, "and saved: the file as it was, byte for byte");
    }

    // --- the arrows as mod keys, and keys the game gets nothing of (PhoneWallpaper 1.6.0) ---
    {
        check(key_code(L"Left", env.layouts) == VK_LEFT && key_code(L"right", env.layouts) == VK_RIGHT &&
                  key_code(L"Up", env.layouts) == VK_UP && key_code(L"DOWN", env.layouts) == VK_DOWN,
              "the arrows by name");
        check(key_label(VK_LEFT) == "Left" && key_label(VK_DOWN) == "Down" && key_text(VK_UP, env.layouts) == L"Up" &&
                  key_text(VK_RIGHT, env.layouts) == L"Right",
              "the arrows named and written back");
        // modsettings.ini as an early PhoneWallpaper 1.6.0 build wrote it (its keys; about= cut short).
        const char kWallpaper16[] =
            "[mod]\r\nname=Phone Wallpaper\r\nversion=1.6.0\r\nfile=PhoneWallpaper.ini\r\nlive=1\r\n"
            "[key]\r\nid=gallery_key\r\nname=Wallpaper window\r\ndefault=P\r\nrefuse=Left, Right, Up, Down\r\n"
            "[key]\r\nid=move_left_key\r\nname=Move left\r\ndefault=Left\r\nalone=1\r\n"
            "[key]\r\nid=move_right_key\r\nname=Move right\r\ndefault=Right\r\nalone=1\r\n"
            "[key]\r\nid=move_up_key\r\nname=Move up\r\ndefault=Up\r\nalone=1\r\n"
            "[key]\r\nid=move_down_key\r\nname=Move down\r\ndefault=Down\r\nalone=1\r\n"
            "[key]\r\nid=zoom_out_key\r\nname=Zoom out\r\ndefault=U\r\nalone=1\r\n"
            "[key]\r\nid=zoom_in_key\r\nname=Zoom in\r\ndefault=O\r\nalone=1\r\n"
            "[key]\r\nid=fit_key\r\nname=Fit the photo\r\ndefault=\xC3\x96\r\nalone=1\r\n"
            "[key]\r\nid=cancel_key\r\nname=Cancel\r\ndefault=N\r\nalone=0\r\n";
        const ModInfo info16 = read_mod_info(kWallpaper16);
        check(info16.keys.size() == 9 && !info16.keys[0].alone && info16.keys[0].refuse.size() == 4 &&
                  info16.keys[1].alone && info16.keys[7].alone && !info16.keys[8].alone,
              "alone=1 read; alone=0 and none are not");
        write_file(user + L"\\PhoneWallpaper\\modsettings.ini", kWallpaper16);
        write_file(user + L"\\PhoneWallpaper\\PhoneWallpaper.ini",
                   "gallery_key=P\r\nmove_left_key=Left\r\nmove_right_key=Right\r\nmove_up_key=Up\r\n"
                   "move_down_key=Down\r\nzoom_out_key=U\r\nzoom_in_key=O\r\nfit_key=\xC3\x96\r\ncancel_key=N\r\n");
        Env arrows = env;
        arrows.controls = read_controls("DpadUp = Up\r\nDpadDown = Down\r\nDpadLeft = Left\r\nDpadRight = E, Right\r\n"
                                        "Headlights = H\r\n");
        Page page = fresh_page(arrows);
        check(open_mod(page, "Phone Wallpaper"), "Phone Wallpaper 1.6.0's window");
        ModRow& pw = page.mods[static_cast<std::size_t>(page.mod)];
        const int left = row_index(pw, L"move_left_key"), right = row_index(pw, L"move_right_key"),
                  gallery = row_index(pw, L"gallery_key");
        check(left >= 0 && right >= 0 && gallery >= 0 && pw.rows[left].vk == VK_LEFT && pw.rows[right].vk == VK_RIGHT &&
                  shown(pw.rows[left], arrows.layouts) == "Left" && pw.rows[left].default_vk == VK_LEFT,
              "its move keys show as the arrows, not blank");
        check(pw.rows[left].alone && !pw.rows[gallery].alone && pw.rows[gallery].refuse.size() == 4,
              "the rows carry alone=1 and the Gallery key's refused arrows");
        page.row = left;
        page_act(page, kAccept, arrows, now);
        page_key(page, VK_RIGHT, 0, arrows);
        check(!page.capture && lookup(read_pairs(*settings_text(pw)), L"move_left_key") == L"Right" &&
                  lookup(read_pairs(*settings_text(pw)), L"move_right_key") == L"Left" &&
                  page.status == "Move left is now Right. Move right took Left.",
              "an arrow for an alone key: taken, swapped, no word of the game's D-pad");
        page.row = gallery;
        page_act(page, kAccept, arrows, now);
        page_key(page, VK_LEFT, 0, arrows);
        check(page.capture && page.status.find("can't use Left") != std::string::npos,
              "the Gallery key refuses the arrows (the Gallery uses them)");
        page_key(page, 'H', 0, arrows);
        check(!page.capture && page.status.find("The game also uses H for Headlights under VODKA.") != std::string::npos,
              "a key that isn't alone: the game's use of it is still said");
        page.row = row_index(pw, L"cancel_key");
        page_act(page, kAccept, arrows, now);
        page_key(page, VK_UP, 0, arrows);
        check(!page.capture && page.status.find("The game also uses Up for D-pad up under VODKA.") != std::string::npos,
              "an arrow for a key that isn't alone (alone=0): the game's D-pad is said, as for a letter");
        page.row = left;
        page_act(page, kExtra, arrows, now);
        check(lookup(read_pairs(*settings_text(pw)), L"move_left_key") == L"Left", "X gives an arrow default back");
        build_fixture();   // PhoneWallpaper 1.5.2's files again, for the tests below
    }

    // modsettings.ini as PhoneWallpaper 1.6.0 writes it now: ten keys, about= only for the
    // zoom keys, which have none by default (default= empty).
    const char kWallpaperSpace[] =
        "[mod]\r\nname=Phone Wallpaper\r\nversion=1.6.0\r\nfile=PhoneWallpaper.ini\r\nlive=1\r\n"
        "[key]\r\nid=gallery_key\r\nname=Wallpaper window\r\ndefault=P\r\nrefuse=Left, Right, Up, Down, Space\r\n"
        "[key]\r\nid=move_left_key\r\nname=Move left\r\ndefault=Left\r\nalone=1\r\n"
        "[key]\r\nid=move_right_key\r\nname=Move right\r\ndefault=Right\r\nalone=1\r\n"
        "[key]\r\nid=move_up_key\r\nname=Move up\r\ndefault=Up\r\nalone=1\r\n"
        "[key]\r\nid=move_down_key\r\nname=Move down\r\ndefault=Down\r\nalone=1\r\n"
        "[key]\r\nid=zoom_out_key\r\nname=Zoom out\r\nabout=In the wallpaper window: shows more of the "
        "photo. None by default: the mouse wheel and Num - zoom out.\r\ndefault=\r\nalone=1\r\n"
        "[key]\r\nid=zoom_in_key\r\nname=Zoom in\r\nabout=In the wallpaper window: shows less of the "
        "photo, bigger. None by default: the mouse wheel and Num + zoom in.\r\ndefault=\r\nalone=1\r\n"
        "[key]\r\nid=fit_key\r\nname=Fit the photo\r\ndefault=F\r\nalone=1\r\n"
        "[key]\r\nid=set_key\r\nname=Set as wallpaper\r\ndefault=Space\r\nalone=1\r\n"
        "[key]\r\nid=cancel_key\r\nname=Cancel\r\ndefault=R\r\nalone=1\r\n";
    // PhoneWallpaper.ini's keys as 1.6.0 writes them at its first start.
    const char kWallpaperSpaceKeys[] =
        "gallery_key=P\r\nmove_left_key=Left\r\nmove_right_key=Right\r\nmove_up_key=Up\r\nmove_down_key=Down\r\n"
        "zoom_out_key=\r\nzoom_in_key=\r\nfit_key=F\r\nset_key=Space\r\ncancel_key=R\r\n";
    // --- Space as a mod key (PhoneWallpaper 1.6.0's Set as wallpaper) ---
    {
        check(key_code(L"Space", env.layouts) == VK_SPACE && key_code(L"space", env.layouts) == VK_SPACE &&
                  key_label(VK_SPACE) == "Space" && key_text(VK_SPACE, env.layouts) == L"Space",
              "Space by name, named and written back");
        const ModInfo info = read_mod_info(kWallpaperSpace);
        check(info.keys.size() == 10 && info.keys[0].refuse.size() == 5 && info.keys[8].alone &&
                  info.keys[5].default_text.empty() && info.keys[6].default_text.empty(),
              "ten keys; the Gallery key refuses Space too; the zoom keys' default= is empty");
        write_file(user + L"\\PhoneWallpaper\\modsettings.ini", kWallpaperSpace);
        write_file(user + L"\\PhoneWallpaper\\PhoneWallpaper.ini", kWallpaperSpaceKeys);
        Env space = env;
        space.controls = read_controls("Handbrake = Space\r\nX = Space\r\nHeadlights = H\r\n");
        Page page = fresh_page(space);
        check(open_mod(page, "Phone Wallpaper"), "Phone Wallpaper 1.6.0's window, with Set as wallpaper");
        ModRow& pw = page.mods[static_cast<std::size_t>(page.mod)];
        const int set = row_index(pw, L"set_key"), fit = row_index(pw, L"fit_key"), gallery = row_index(pw, L"gallery_key");
        check(set >= 0 && fit >= 0 && gallery >= 0 && pw.rows[set].vk == VK_SPACE &&
                  shown(pw.rows[set], space.layouts) == "Space" && pw.rows[set].default_vk == VK_SPACE,
              "Set as wallpaper shows as Space, not blank");
        // While the page waits for a key, Space is the new key (not X's On/Off).
        page.row = fit;
        page_act(page, kAccept, space, now);
        page_key(page, VK_SPACE, 0, space);
        check(!page.capture && lookup(read_pairs(*settings_text(pw)), L"fit_key") == L"Space" &&
                  lookup(read_pairs(*settings_text(pw)), L"set_key") == L"F" &&
                  page.status.find("is now Space") != std::string::npos && page.status.find("took F") != std::string::npos &&
                  page.status.find("The game also uses") == std::string::npos,
              "Space for an alone key: taken, swapped, no word of the game's handbrake");
        page.row = gallery;
        page_act(page, kAccept, space, now);
        page_key(page, VK_SPACE, 0, space);
        check(page.capture && page.status.find("can't use Space") != std::string::npos,
              "the Gallery key refuses Space (the Gallery uses it)");
        page_key(page, VK_ESCAPE, 0, space);
        check(!page.capture && lookup(read_pairs(*settings_text(pw)), L"gallery_key") == L"P", "Esc: the Gallery key stays P");
        page.row = fit;
        page_act(page, kExtra, space, now);
        check(lookup(read_pairs(*settings_text(pw)), L"fit_key") == L"F" &&
                  lookup(read_pairs(*settings_text(pw)), L"set_key") == L"Space",
              "X gives Fit its F back, and Set as wallpaper its Space");
        // A key with none by default (1.6.0's zoom keys, default= empty).
        const int zoom_out = row_index(pw, L"zoom_out_key"), zoom_in = row_index(pw, L"zoom_in_key");
        check(zoom_out >= 0 && zoom_in >= 0 && pw.rows[zoom_out].declared && !pw.rows[zoom_out].default_vk &&
                  !pw.rows[zoom_out].vk && shown(pw.rows[zoom_out], space.layouts) == "None" &&
                  shown(pw.rows[zoom_in], space.layouts) == "None",
              "the zoom keys: none by default, shown as None");
        check(row_words(pw, pw.rows[zoom_out]).find("None by default: the mouse wheel") != std::string::npos &&
                  row_words(pw, pw.rows[zoom_out]).find("Default:") == std::string::npos,
              "a zoom key's info line: the mod's own words on it, no Default: of a key");
        page.row = zoom_out;
        page_act(page, kExtra, space, now);
        check(page.status.find("Zoom out already has its default: no key.") == 0 && page.tone == kPlain &&
                  lookup(read_pairs(*settings_text(pw)), L"zoom_out_key").empty(),
              "X on a zoom key with no key: it says that is its default, and changes nothing");
        page_act(page, kAccept, space, now);
        page_key(page, 'U', 0, space);
        check(!page.capture && lookup(read_pairs(*settings_text(pw)), L"zoom_out_key") == L"U" &&
                  shown(pw.rows[zoom_out], space.layouts) == "U",
              "Zoom out set to U");
        page_act(page, kExtra, space, now);
        check(page.status.find("Zoom out is back to its default: no key.") == 0 && page.tone == kGood &&
                  !pw.rows[zoom_out].vk && shown(pw.rows[zoom_out], space.layouts) == "None" &&
                  settings_text(pw)->find("zoom_out_key=\r\n") != std::string::npos,
              "X on it now: no key again, and zoom_out_key= stays in the file, empty");
        page.row = zoom_in;
        page_act(page, kAccept, space, now);
        page_key(page, 'O', 0, space);
        page.row = fit;
        page_act(page, kAccept, space, now);
        page_key(page, 'G', 0, space);
        check(lookup(read_pairs(*settings_text(pw)), L"zoom_in_key") == L"O" &&
                  lookup(read_pairs(*settings_text(pw)), L"fit_key") == L"G",
              "Zoom in set to O, Fit to G");
        int defaults = -1;
        for (std::size_t i = 0; i < pw.rows.size(); ++i) {
            if (pw.rows[i].kind == Row::kDefaults)
                defaults = static_cast<int>(i);
        }
        page.row = defaults;
        page_act(page, kAccept, space, now);
        const Pairs restored = read_pairs(*settings_text(pw));
        check(lookup(restored, L"zoom_in_key").empty() && lookup(restored, L"zoom_out_key").empty() &&
                  lookup(restored, L"fit_key") == L"F" && lookup(restored, L"set_key") == L"Space" &&
                  shown(pw.rows[zoom_in], space.layouts) == "None" && shown(pw.rows[fit], space.layouts) == "F",
              "Restore default keys: the zoom keys none again, Fit F");
        build_fixture();   // PhoneWallpaper 1.5.2's files again, for the tests below
    }

    // --- VODKA's own settings (F10): the page leaves them the input ---
    {
        const HINSTANCE self = GetModuleHandleW(nullptr);
        WNDCLASSW game_class{};
        game_class.lpfnWndProc = DefWindowProcW;
        game_class.hInstance = self;
        game_class.lpszClassName = L"ManageModsTestGame";
        WNDCLASSW input_class = game_class;
        input_class.lpszClassName = L"VodkaSettingsInput";
        check(RegisterClassW(&game_class) != 0 && RegisterClassW(&input_class) != 0, "test window classes");
        HWND game = CreateWindowExW(0, L"ManageModsTestGame", L"game", WS_OVERLAPPEDWINDOW, 0, 0, 640, 360, nullptr,
                                    nullptr, self, nullptr);
        check(game && !vodka_settings_in(game), "no VODKA input window in the game's: no settings open");
        HWND other = CreateWindowExW(0, L"ManageModsTestGame", L"child", WS_CHILD, 0, 0, 10, 10, game, nullptr, self,
                                     nullptr);
        check(other && !vodka_settings_in(game), "another child window: still none");
        HWND input = CreateWindowExW(WS_EX_NOPARENTNOTIFY, L"VodkaSettingsInput", nullptr, WS_CHILD | WS_VISIBLE, 0, 0,
                                     640, 360, game, nullptr, self, nullptr);
        check(input && vodka_settings_in(game), "VODKA's input window in the game's: its settings are open");
        check(!vodka_settings_in(other) && !vodka_settings_in(nullptr), "only the window it sits in counts");
        DestroyWindow(input);
        check(!vodka_settings_in(game), "the input window gone: the settings closed");
        DestroyWindow(game);
        check(!vodka_settings_in(game), "a window that is gone: none");
        UnregisterClassW(L"VodkaSettingsInput", self);
        UnregisterClassW(L"ManageModsTestGame", self);
    }

    // --- turning mods on and off ---
    {
        Page page = fresh_page(env);
        page.mod = mod_index(page, "Living");
        const int living_at = page.mod;
        page_act(page, kLeft, env, now);
        ModRow* living = &page.mods[static_cast<std::size_t>(page.mod)];
        check(living->name == "Living" && !living->want_on && living->on && page.mod == living_at &&
                  living->group == 0 && page.status == "Living turns off when the game restarts.",
              "left: off; it stays where it is while the page is up (in its group as it opened), the highlight on it");
        {
            std::vector<ModRow> next = page.mods;
            sort_mods(next);
            int pos = -1, last_on = -1;
            for (std::size_t i = 0; i < next.size(); ++i) {
                if (next[i].name == "Living")
                    pos = static_cast<int>(i);
                if (next[i].want_on)
                    last_on = static_cast<int>(i);
            }
            check(pos > last_on && next[static_cast<std::size_t>(pos)].group == 1 && next[static_cast<std::size_t>(pos) + 1].name == "Napping",
                  "the next time the page opens it is among the mods turned off, by its name");
        }
        page_act(page, kLeft, env, now);
        check(!page.mods[static_cast<std::size_t>(page.mod)].want_on && page.mods[static_cast<std::size_t>(page.mod)].name == "Living",
              "left again: it stays off");
        check(change_count(page) == 1, "one mod turned off: one change, 'the change'");
        page.mod = mod_index(page, "Parked");
        const int parked_at = page.mod;
        page_act(page, kRight, env, now);
        check(page.mods[static_cast<std::size_t>(page.mod)].name == "Parked" && page.mods[static_cast<std::size_t>(page.mod)].want_on &&
                  page.mod == parked_at && page.mods[static_cast<std::size_t>(page.mod)].group == 1,
              "right: on; it stays among the mods turned off until the page opens again");
        {
            std::vector<ModRow> next = page.mods;
            sort_mods(next);
            int pos = -1;
            for (std::size_t i = 0; i < next.size(); ++i)
                pos = next[i].name == "Parked" ? static_cast<int>(i) : pos;
            const std::size_t i = static_cast<std::size_t>(pos);
            check(pos > 0 && next[i].group == 0 && next[i - 1].name == "Lone script" && next[i + 1].name == "Phone Wallpaper",
                  "the next time: among the mods turned on, by its name");
        }
        page.mod = mod_index(page, "Sleeper");
        page_act(page, kExtra, env, now);
        page.mod = mod_index(page, "Napping");
        page_act(page, kExtra, env, now);
        check(page.mods[static_cast<std::size_t>(page.mod)].want_on &&
                  page.status == "Napping starts once saved, when you're back in the game.",
              "X turns it the other way; a script starts once the game goes on");
        page.mod = mod_index(page, "VI-Presence");
        page_act(page, kExtra, env, now);
        page.mod = mod_index(page, "Shared");
        page_act(page, kExtra, env, now);
        page.mod = mod_index(page, "Shared");
        page_act(page, kExtra, env, now);
        check(page.status == "Shared stays on." && !changed(page.mods[static_cast<std::size_t>(mod_index(page, "Shared"))]),
              "on and off again: no change");
        check(changes_words(page) == "You turned off Living and VI-Presence, and turned on Napping, Parked and Sleeper.",
              "the question says what changes");
        check(change_count(page) == 5, "five changes: the restart line says 'the changes'");
        page_act(page, kAlt, env, now);
        check(opened.empty() && page.status == "The page knows no GitHub page of Shared.", "Y on a mod without a page");
        page.mod = mod_index(page, "VI-Presence");
        page_act(page, kAlt, env, now);
        check(opened.size() == 1 && opened[0] == "https://github.com/IkBrian/VI-Presence" &&
                  page.status == "github.com/IkBrian/VI-Presence opens in your browser.",
              "Y: the mod's GitHub page in the browser");
        leave_by(page, kLeaveOk);
        check(page.close, "Ok: saved");
        check(!path_exists(runner + L"\\mods\\Living.asi") && path_exists(runner + L"\\mods\\Living.asi.disabled") &&
                  !path_exists(apps + L"\\living-cars") && path_exists(apps + L"\\.disabled\\living-cars\\app.json") &&
                  path_exists(user + L"\\Parked.dll") && !path_exists(user + L"\\Parked.dll.disabled") &&
                  path_exists(runner + L"\\plugins\\Sleeper.asi") && path_exists(runner + L"\\scripts\\napping.luau") &&
                  path_exists(user + L"\\VI-Presence.dll.disabled") && path_exists(apps + L"\\other-app"),
              "the files moved: X.dll.disabled, a plugin or script out of .disabled, a mod's phone app with it");
        check(env.turned->size() == 5, "the mods turned this run are kept");
        Page next = fresh_page(env);
        const auto get = [&](const char* name) -> const ModRow& { return next.mods[static_cast<std::size_t>(mod_index(next, name))]; };
        check(!get("Living").on && get("Living").files.size() == 2 && !get("Living").files[1].on &&
                  get("Parked").on && !get("Parked").running && get("Parked").state == "On: it starts when the game restarts" &&
                  tag_of(get("Parked")) == "After restart" && !get("VI-Presence").on && get("VI-Presence").running &&
                  get("VI-Presence").state == "Off: it runs until the game restarts" &&
                  tag_of(get("VI-Presence")) == "Until restart" && tag_of(get("Toasts")).empty() &&
                  tag_of(get("Refused")) == "Not running",
              "found again: as turned, and what runs until the game restarts");
        // Back on, and Living's app with it.
        next.mod = mod_index(next, "Living");
        page_act(next, kRight, env, now);
        leave_by(next, kLeaveOk);
        check(path_exists(runner + L"\\mods\\Living.asi") && path_exists(apps + L"\\living-cars\\app.json") &&
                  !path_exists(apps + L"\\.disabled\\living-cars"),
              "turned on again: its files back");

        // A file that can't move: the ones moved before it go back.
        CreateDirectoryW((apps + L"\\.disabled").c_str(), nullptr);
        write_file(apps + L"\\.disabled\\living-cars", "in the way");
        Page stuck = fresh_page(env);
        stuck.mod = mod_index(stuck, "Living");
        page_act(stuck, kLeft, env, now);
        leave_by(stuck, kLeaveOk);
        check(!stuck.close && stuck.mode == kList && stuck.tone == kWarn &&
                  stuck.status == "Couldn't save Living (living-cars: there is a living-cars there already). The rest is "
                                  "saved." &&
                  path_exists(runner + L"\\mods\\Living.asi") && !path_exists(runner + L"\\mods\\Living.asi.disabled") &&
                  path_exists(apps + L"\\living-cars\\app.json"),
              "a move refused: the mod's other files back where they were, and the page says so");
        DeleteFileW((apps + L"\\.disabled\\living-cars").c_str());

        // Cancel drops it all.
        const std::string weather_before = file_text(user + L"\\Weather.ini");
        Page cancel = fresh_page(env);
        cancel.mod = mod_index(cancel, "Toasts");
        page_act(cancel, kLeft, env, now);
        open_mod(cancel, "Weather");
        page_act(cancel, kAccept, env, now);
        keep_window(cancel);
        leave_by(cancel, kLeaveCancel);
        check(cancel.close && !any_changes(cancel) && cancel.mods[static_cast<std::size_t>(mod_index(cancel, "Toasts"))].want_on &&
                  path_exists(user + L"\\Toasts.dll") && file_text(user + L"\\Weather.ini") == weather_before,
              "Cancel: nothing saved, nothing moved");

        // Save & Restart: saved, then the game restarts.
        Page restart = fresh_page(env);
        restart.mod = mod_index(restart, "Toasts");
        page_act(restart, kLeft, env, now);
        restart_error = "the game's window wasn't found";
        leave_by(restart, kLeaveRestart);
        check(restarts == 1 && !restart.close && restart.mode == kList && restart.tone == kWarn &&
                  restart.status == "Saved. The game couldn't restart (the game's window wasn't found): restart it yourself." &&
                  path_exists(user + L"\\Toasts.dll.disabled"),
              "Save & Restart where the game can't restart: saved, and the page says so");
        Page restart2 = fresh_page(env);
        restart2.mod = mod_index(restart2, "Toasts");
        page_act(restart2, kRight, env, now);
        restart_error.clear();
        leave_by(restart2, kLeaveRestart);
        check(restarts == 2 && restart2.close && restart2.restart && path_exists(user + L"\\Toasts.dll"),
              "Save & Restart: saved, the game restarts, the page closes");
        Page quiet = fresh_page(env);
        page_act(quiet, kBack, env, now);
        check(quiet.close && quiet.mode == kList && restarts == 2, "B with nothing changed: no question, the page closes");

        // Closed by the Menu button: what changed is kept for the next time.
        Page menu = fresh_page(env);
        menu.mod = mod_index(menu, "Toasts");
        page_act(menu, kLeft, env, now);
        open_mod(menu, "Weather");
        page_act(menu, kAccept, env, now);
        keep_window(menu);
        page_act(menu, kClose, env, now);
        const std::vector<Pending> pending = pending_of(menu);
        check(menu.close && pending.size() == 2 && path_exists(user + L"\\Toasts.dll"), "Menu: closed, nothing saved");
        Page back = fresh_page(env);
        check(apply_pending(back, pending, env) == 2 &&
                  !back.mods[static_cast<std::size_t>(mod_index(back, "Toasts"))].want_on &&
                  in_draft(back.mods[static_cast<std::size_t>(mod_index(back, "Weather"))], L"weather", L"enabled") == L"0",
              "opened again: the changes are back, not saved yet");
        write_file(user + L"\\Weather.ini", std::string(kWeather) + "; changed meanwhile\r\n");
        Page changed_meanwhile = fresh_page(env);
        check(apply_pending(changed_meanwhile, pending, env) == 1 &&
                  !settings_changed(changed_meanwhile.mods[static_cast<std::size_t>(mod_index(changed_meanwhile, "Weather"))]),
              "a file changed meanwhile: its changes are dropped");
        write_file(user + L"\\Weather.ini", kWeather);

        // A mod another needs.
        Page needs;
        ModRow kit, living_app;
        kit.name = "Phone Kit";
        kit.key = L"phonekit";
        kit.files.push_back({L"x\\phone-kit.asi", L"x\\.disabled\\phone-kit.asi", true, false});
        living_app.name = "ViceLiving";
        living_app.key = L"viceliving";
        living_app.needs = "Phone Kit";
        living_app.files.push_back({L"y\\ViceLiving.asi", L"y\\ViceLiving.asi.disabled", false, false});
        living_app.on = living_app.want_on = false;
        needs.mods = {kit, living_app};
        sort_mods(needs.mods);
        needs.mod = mod_index(needs, "ViceLiving");
        page_act(needs, kRight, env, now);
        check(needs.tone == kGood, "turned on with what it needs on: fine");
        needs.mod = mod_index(needs, "Phone Kit");
        page_act(needs, kLeft, env, now);
        check(needs.tone == kWarn && needs.status.find("ViceLiving needs it.") != std::string::npos,
              "turning off a mod another needs: said");
        needs.mod = mod_index(needs, "ViceLiving");
        page_act(needs, kLeft, env, now);
        page_act(needs, kRight, env, now);
        check(needs.tone == kWarn && needs.status.find("It needs Phone Kit, which is off.") != std::string::npos,
              "turning on a mod whose need is off: said");
    }
    {
        Page empty;
        page_act(empty, kAccept, env, 0.0);
        page_act(empty, kBack, env, 0.0);
        check(empty.close, "the empty page closes on B");
        Page empty2;
        page_act(empty2, kClose, env, 0.0);
        check(empty2.close, "the empty page closes on Menu");
    }

    // --- Street Scene: its settings here once its phone app is gone ---
    const std::string street_kept =
        "{\"set_accept\":2,\"set_cops\":3,\"set_rivals\":3,\"set_rubber\":false,\"set_sound\":3,\"set_spots\":1}";
    const std::wstring st_runner = root + L"\\runner2", st_json = st_runner + L"\\scripts\\.data\\street_scene_settings.json";
    for (const std::wstring& f : {st_runner, st_runner + L"\\plugins", st_runner + L"\\scripts",
                                  st_runner + L"\\scripts\\.data"})
        CreateDirectoryW(f.c_str(), nullptr);
    write_file(st_runner + L"\\plugins\\vise-luau.asi", "MZ");
    write_file(st_runner + L"\\scripts\\street_scene.luau", "-- race");
    write_file(st_runner + L"\\scripts\\street_scene_settings.luau.before-mod-settings", "-- app");
    write_file(st_json, street_kept);
    Places st_at;
    st_at.plugins = st_runner + L"\\plugins";
    st_at.scripts = st_runner + L"\\scripts";
    st_at.self = L"ManageMods.asi";
    st_at.vise_own = at.vise_own;
    std::vector<std::pair<std::string, std::string>> sent;
    const auto street_env = [&](const wchar_t* backups) {
        Env e = env;
        e.loaded = [](const std::wstring& path) { return lower(leaf(path)) == L"vise-luau.asi"; };
        e.emit = [&sent](const std::string& name, const std::string& json) { sent.emplace_back(name, json); };
        e.street_rep = [] { return std::make_pair(std::string("Rookie  (120)"), std::string("Street at 200")); };
        e.backups = root + L"\\" + backups;
        e.backed_up = std::make_shared<std::vector<std::wstring>>();
        return e;
    };
    Env st_env = street_env(L"street_backups");
    {
        const auto members = json_members(street_kept);
        check(members && members->size() == 6 && (*members)[3].first == "set_rubber" &&
                  (*members)[3].second == "false" && json_object_text(*members) == street_kept,
              "Street Scene: its storage file read, and written back as it was");
        const auto odd = json_members("\xEF\xBB\xBF { \"a\" : \"x\\\"y\\u00e4\\ud83d\\ude00\" , \"b\": [1, {\"c\": \"]\"}], "
                                      "\"d\": null }\r\n");
        check(odd && odd->size() == 3 && json_text((*odd)[0].second) == std::string("x\"y\xC3\xA4\xF0\x9F\x98\x80") &&
                  (*odd)[1].second == "[1, {\"c\": \"]\"}]" && (*odd)[2].second == "null",
              "JSON: strings with escapes, lists and objects as written, null");
        check(!json_members("") && !json_members("[1]") && !json_members("{\"a\":1,}") &&
                  !json_members("{\"a\":1} x") && !json_members("{\"a\" 1}") && !json_members("{\"a\":\"open}") &&
                  !json_members("{\"a\":[1}") && json_members("{}") && json_members(" {} ")->empty(),
              "JSON: what isn't one object is refused");
        check(street_payload(street_kept) == "{\"spots\":1,\"rivals\":3,\"accept\":2,\"cops\":3,\"rubber\":false,\"sound\":3}",
              "Street Scene: its race script's settings event, from the file");
        check(street_payload("") == "{\"spots\":3,\"rivals\":3,\"accept\":2,\"cops\":3,\"rubber\":true,\"sound\":3}" &&
                  street_payload("not json") == street_payload("") &&
                  street_payload("{\"set_spots\":9,\"set_rivals\":2.5,\"set_rubber\":0,\"set_cops\":\"2\"}") ==
                      street_payload(""),
              "Street Scene: its phone app's defaults for what the file doesn't say, or says wrong");
        check(street_rep_texts("{\"rep\":120,\"tier\":\"Rookie\",\"boss\":false,\"next_name\":\"Street\",\"next_at\":200}") ==
                      std::make_pair(std::string("Rookie  (120)"), std::string("Street at 200")) &&
                  street_rep_texts("{\"rep\":950.0,\"tier\":\"Legend\",\"boss\":true,\"next_name\":\"\",\"next_at\":0}")
                          .second == "A boss racer wants you" &&
                  street_rep_texts("{\"rep\":950,\"tier\":\"Legend\",\"boss\":false,\"next_name\":\"\",\"next_at\":0}")
                          .second == "Top tier" &&
                  street_rep_texts("nope").first.empty(),
              "Street Scene: the rep and the next tier, as its phone app wrote them");

        Page sp;
        sp.mods = find_mods(st_at, st_env);
        sp.layouts = st_env.layouts;
        check(sp.mods.size() == 1 && sp.mods[0].name == "Street Scene" && sp.mods[0].link == "github.com/null-pointer-it/vise-street-scene",
              "Street Scene found; its phone app's script, put aside, is no mod");
        {
            const ModRow& sm = sp.mods[0];
            check(sm.street && lower(sm.file) == lower(st_json) && sm.running && sm.takes == Takes::kOnResume &&
                      sm.problem.empty() && sm.note.empty(),
                  "Street Scene without its phone app: its settings are here, in its storage file");
            std::string labels;
            for (const Row& r : sm.rows)
                labels += (labels.empty() ? "" : "|") + r.label + (r.kind == Row::kHeading ? "#" : "") +
                          (r.text.empty() ? "" : "=" + utf8(r.text));
            std::printf("  street scene: %s\n", labels.c_str());
            check(labels == "Street Rep#|Rep=Rookie  (120)|Next=Street at 200|Race Spots#|"
                            "Race Spots=Off|Rivals=Up to 3|Racing#|Drivers Accept=Sometimes|Cops=Normal|"
                            "Rubber Banding=0|Sounds=Normal|How To Race#|Honk Races|Race Spots|Car Meets",
                  "Street Scene's rows: its rep, its settings as the file has them, how to race (Call for a Race is "
                  "a phone tile since 3.3.0)");
            check(row_index(sm, L"call") < 0, "no Call for a Race row");
            check(mod_words(sm, true) == "A opens its settings." &&
                      mod_words(sm, false) == "Enter or a click opens its settings.",
                  "the list says what opens its settings: the pad's A, or Enter and a click");
        }
        const double t = 200.0;
        page_act(sp, kAccept, st_env, t);
        check(sp.mode == kWindow && sp.row == 1 &&
                  row_words(sp.mods[0], sp.mods[0].rows[1]) == "Win races to earn rep. Losing costs a little.",
              "A: its window, its first row, Rep, and what it means");
        page_act(sp, kAccept, st_env, t);
        page_act(sp, kRight, st_env, t);
        check(sent.empty() && sp.status.empty(), "Rep is to read: A and right do nothing");
        sp.row = row_index(sp.mods[0], L"set_spots");
        page_act(sp, kRight, st_env, t);
        check(*settings_text(sp.mods[0]) ==
                      "{\"set_accept\":2,\"set_cops\":3,\"set_rivals\":3,\"set_rubber\":false,\"set_sound\":3,\"set_spots\":2}" &&
                  read_file(st_json).value_or("") == street_kept && sent.empty() && sp.status == "Race Spots is now Rare.",
              "Race Spots to Rare: kept by the page, nothing sent yet");
        sp.row = row_index(sp.mods[0], L"set_rubber");
        page_act(sp, kAccept, st_env, t);
        check(settings_text(sp.mods[0])->find("\"set_rubber\":true") != std::string::npos &&
                  sp.status == "Rubber Banding is now On.",
              "Rubber Banding on");
        sp.on_buttons = true;
        sp.button = 0;
        page_act(sp, kAccept, st_env, t);
        sp.mode = kList;
        page_act(sp, kBack, st_env, t);
        page_act(sp, kAccept, st_env, t);
        check(sp.close && read_file(st_json).value_or("") ==
                              "{\"set_accept\":2,\"set_cops\":3,\"set_rivals\":3,\"set_rubber\":true,\"set_sound\":3,\"set_spots\":2}" &&
                  sent.size() == 1 && sent[0].first == "street_race:settings" &&
                  sent[0].second == "{\"spots\":2,\"rivals\":3,\"accept\":2,\"cops\":3,\"rubber\":true,\"sound\":3}",
              "saved on the way out: the file, and the race script gets the settings");
        Page undo;
        undo.mods = find_mods(st_at, st_env);
        page_act(undo, kAccept, st_env, t);
        undo.row = static_cast<int>(undo.mods[0].rows.size()) - 1;
        check(undo.mods[0].rows.back().kind == Row::kUndo, "Undo changes is there after saving");
        page_act(undo, kAccept, st_env, t);
        undo.on_buttons = true;
        undo.button = 0;
        page_act(undo, kAccept, st_env, t);
        undo.mode = kList;
        page_act(undo, kBack, st_env, t);
        page_act(undo, kAccept, st_env, t);
        check(read_file(st_json).value_or("") == street_kept && sent.size() == 2 && sent[1].second == street_payload(street_kept),
              "Undo changes, saved: the file as it was, and the race script gets it");

        // No file yet: the defaults, and saving makes the file (and .data).
        remove_folder(st_runner + L"\\scripts\\.data");
        Env fresh_env = street_env(L"fresh_backups");
        Page fresh;
        fresh.mods = find_mods(st_at, fresh_env);
        check(row_named(fresh.mods[0], L"set_spots")->text == L"Normal" &&
                  row_named(fresh.mods[0], L"set_rubber")->text == L"1",
              "no file yet: its phone app's defaults");
        page_act(fresh, kAccept, fresh_env, t);
        fresh.row = row_index(fresh.mods[0], L"set_cops");
        page_act(fresh, kLeft, fresh_env, t);
        fresh.on_buttons = true;
        page_act(fresh, kAccept, fresh_env, t);
        page_act(fresh, kBack, fresh_env, t);
        page_act(fresh, kAccept, fresh_env, t);
        check(read_file(st_json).value_or("") == "{\"set_cops\":2}" && sent.size() == 3 &&
                  sent[2].second == "{\"spots\":3,\"rivals\":3,\"accept\":2,\"cops\":2,\"rubber\":true,\"sound\":3}",
              "saving makes the file");

        // A file that isn't JSON: the defaults (said in the log); saving
        // replaces it, and Undo changes has it back.
        write_file(st_json, "{oops");
        Env bad_env = street_env(L"bad_backups");
        const std::size_t logged_before = logged.size();
        Page bad;
        bad.mods = find_mods(st_at, bad_env);
        bool told = false;
        for (std::size_t i = logged_before; i < logged.size(); ++i)
            told = told || logged[i].find("isn't the JSON it should be") != std::string::npos;
        check(told && row_named(bad.mods[0], L"set_sound")->text == L"Normal", "a file that isn't JSON: defaults, and the log says why");
        page_act(bad, kAccept, bad_env, t);
        bad.row = row_index(bad.mods[0], L"set_sound");
        page_act(bad, kRight, bad_env, t);
        bad.on_buttons = true;
        page_act(bad, kAccept, bad_env, t);
        page_act(bad, kBack, bad_env, t);
        page_act(bad, kAccept, bad_env, t);
        check(read_file(st_json).value_or("") == "{\"set_sound\":4}", "saving replaces it");
        Page bad2;
        bad2.mods = find_mods(st_at, bad_env);
        page_act(bad2, kAccept, bad_env, t);
        bad2.row = static_cast<int>(bad2.mods[0].rows.size()) - 1;
        page_act(bad2, kAccept, bad_env, t);
        bad2.on_buttons = true;
        page_act(bad2, kAccept, bad_env, t);
        page_act(bad2, kBack, bad_env, t);
        page_act(bad2, kAccept, bad_env, t);
        check(read_file(st_json).value_or("") == "{oops" && sent.back().second == street_payload(""),
              "and Undo changes puts it back (the race script gets the defaults)");
        write_file(st_json, street_kept);
    }

    // 3.5.0: no "1 / 13" under the list in the game's look either (the user:
    // "Remove the mod count from the in-game Manage Mods as well"): with more
    // mods than fit, the place where 3.4.0 drew it (36, 870), between the list
    // and the restart notice, looks as it does with two mods (all fit).
    build_fixture();
    {
        TestText gdi, few_gdi;
        TestCanvas canvas(1920, 1080), few_canvas(1920, 1080);
        const Painter paint = test_painter(canvas, gdi, false);
        const Painter few_paint = test_painter(few_canvas, few_gdi, false);
        Page many = fresh_page(env);
        Page few = fresh_page(env);
        while (!many.mods.empty() && many.mods.size() < 14)
            many.mods.push_back(many.mods.front());
        while (few.mods.size() > 2)
            few.mods.pop_back();
        const PageLayout L = draw_page(paint, 1920, 1080, many, now);
        const PageLayout F = draw_page(few_paint, 1920, 1080, few, now);
        int differ = 0;
        for (int y = 850; y < 905; ++y)
            for (int x = 30; x < 240; ++x) {
                const std::size_t i = (static_cast<std::size_t>(y) * 1920u + static_cast<std::size_t>(x)) * 4u;
                if (std::abs(canvas.rgba[i] - few_canvas.rgba[i]) + std::abs(canvas.rgba[i + 1] - few_canvas.rgba[i + 1]) +
                        std::abs(canvas.rgba[i + 2] - few_canvas.rgba[i + 2]) > 3)
                    ++differ;
            }
        const bool ok = L.mod_bar.count > L.mod_bar.room && L.mod_bar.room > 0 && F.mod_bar.count <= F.mod_bar.room &&
                        differ == 0 && L.notice.y > 905;
        if (!ok)
            std::printf("     (mods %d of %d shown, two mods: %d of %d; %d pixels differ; the notice at y %.0f)\n",
                        L.mod_bar.room, L.mod_bar.count, F.mod_bar.room, F.mod_bar.count, differ, L.notice.y);
        check(ok, "3.5.0: no \"1 / 13\" in the game's look either: with more mods than fit, nothing is drawn between "
                  "the list and the restart notice");
    }

    // 3.5.0: no "1 / 10" left of Ok under a mod's settings either, in both
    // looks (the user: "the settings panel count can go as well, and if it's
    // in the startup manage mods settings page also, remove it"): with more
    // settings than fit (the Editor's, made longer), that place looks the same
    // on their first setting as on their second, where 3.4.0 drew "1 / n",
    // then "2 / n".
    build_fixture();
    for (const bool start_look : {false, true}) {
        TestText first_gdi, second_gdi;
        TestCanvas first_canvas(1920, 1080), second_canvas(1920, 1080);
        Painter first_paint = test_painter(first_canvas, first_gdi, false);
        Painter second_paint = test_painter(second_canvas, second_gdi, false);
        first_paint.start_look = second_paint.start_look = start_look;
        Page sp = fresh_page(env);
        sp.mod = mod_index(sp, "Editor");
        bool placed = sp.mod >= 0;
        int first = -1, second = -1, differ = 0;
        PageLayout A, B;
        if (placed) {
            open_window(sp);
            ModRow& editor = sp.mods[static_cast<std::size_t>(sp.mod)];
            const int copy_mode = row_index(editor, L"copy_mode");
            while (copy_mode >= 0 && editor.rows.size() < 24)
                editor.rows.push_back(editor.rows[static_cast<std::size_t>(copy_mode)]);
            for (int r = 0; r < static_cast<int>(editor.rows.size()) && second < 0; ++r) {
                if (!selectable(editor.rows[static_cast<std::size_t>(r)]))
                    continue;
                (first < 0 ? first : second) = r;
            }
            sp.row = first;
            A = draw_page(first_paint, 1920, 1080, sp, now);
            sp.row = second;
            B = draw_page(second_paint, 1920, 1080, sp, now);
            placed = second >= 0 && sp.mode == kWindow && A.buttons.size() == 2 && B.buttons.size() == 2 &&
                     A.row_bar.count > A.row_bar.room && A.row_bar.room > 1 &&
                     std::abs(B.buttons[0].y - A.buttons[0].y) < 0.5;
        }
        if (placed) {
            const Box ok = A.buttons[0];
            const int x0 = static_cast<int>(A.window.x), x1 = static_cast<int>(ok.x) - 2;
            const int y0 = static_cast<int>(ok.y), y1 = static_cast<int>(ok.y + ok.h);
            placed = x1 - x0 > 100 && y1 - y0 > 20 && x0 >= 0 && y0 >= 0 && y1 <= 1080;
            for (int y = y0; placed && y < y1; ++y)
                for (int x = x0; x < x1; ++x) {
                    const std::size_t i = (static_cast<std::size_t>(y) * 1920u + static_cast<std::size_t>(x)) * 4u;
                    if (std::abs(first_canvas.rgba[i] - second_canvas.rgba[i]) +
                            std::abs(first_canvas.rgba[i + 1] - second_canvas.rgba[i + 1]) +
                            std::abs(first_canvas.rgba[i + 2] - second_canvas.rgba[i + 2]) > 3)
                        ++differ;
                }
        }
        if (!placed || differ != 0)
            std::printf("     (%s look: settings %d of %d shown, rows %d and %d; %d pixels differ left of Ok)\n",
                        start_look ? "the start menu's" : "the game's", A.row_bar.room, A.row_bar.count, first, second,
                        differ);
        check(placed && differ == 0, start_look ? "3.5.0: no \"1 / 10\" left of Ok under a mod's settings in the start "
                                                  "menu's look"
                                                : "3.5.0: no \"1 / 10\" left of Ok under a mod's settings in the game's "
                                                  "look either");
    }

    // --- the mouse ---
    build_fixture();
    {
        TestText gdi;
        TestCanvas canvas(1920, 1080);
        const Painter paint = test_painter(canvas, gdi, false);
        Env mouse_env = env;
        mouse_env.turned = std::make_shared<std::vector<std::wstring>>();
        Page mp = fresh_page(mouse_env);
        const auto center = [](const Box& b) { return std::make_pair(b.x + b.w / 2, b.y + b.h / 2); };
        PageLayout L = draw_page(paint, 1920, 1080, mp, now);
        const int living_row = mod_index(mp, "Living") - L.mod_first;
        check(L.mod_first == 0 && living_row >= 0 && living_row < static_cast<int>(L.switches.size()) &&
                  inside(L.switches[static_cast<std::size_t>(living_row)], L.mod_rows[static_cast<std::size_t>(living_row)]),
              "each row's switch is in its row");
        if (living_row < 0 || living_row >= static_cast<int>(L.switches.size())) {
            std::printf("FAIL the mouse test can't go on (%d rows shown)\n", static_cast<int>(L.switches.size()));
            return 1;
        }
        auto [sx, sy] = center(L.switches[static_cast<std::size_t>(living_row)]);
        page_click(mp, L, sx, sy, false, mouse_env, now);
        check(!mp.mods[static_cast<std::size_t>(mp.mod)].want_on && mp.mods[static_cast<std::size_t>(mp.mod)].name == "Living" &&
                  mp.mod == living_row && mp.mode == kList,
              "a click on a switch: the mod turns off and stays where it is, the highlight on it");
        mp.mod = 0;   // the list back at its top
        L = draw_page(paint, 1920, 1080, mp, now);
        page_hover(mp, L, L.mod_rows[2].x + 40, L.mod_rows[2].y + 10);
        check(mp.mod == L.mod_first + 2, "the mouse over a mod: it's highlighted");
        page_click(mp, L, L.mod_rows[0].x + 40, L.mod_rows[0].y + 10, false, mouse_env, now);
        check(mp.mode == kWindow && mp.mod == L.mod_first && mp.mods[static_cast<std::size_t>(mp.mod)].name == "Editor",
              "a click on a mod: its settings window");
        L = draw_page(paint, 1920, 1080, mp, now);
        check(L.window.w > 0 && L.buttons.size() == 2 && !L.rows.empty(), "the window's rows and buttons");
        if (L.buttons.size() != 2) {
            std::printf("FAIL the mouse test can't go on\n");
            return 1;
        }
        page_hover(mp, L, L.buttons[1].x + 5, L.buttons[1].y + 5);
        check(mp.on_buttons && mp.button == 1, "the mouse over Cancel: it's highlighted");
        const ModRow& editor = mp.mods[static_cast<std::size_t>(mp.mod)];
        const int copy_mode = row_index(editor, L"copy_mode");
        if (copy_mode >= L.row_first && copy_mode < L.row_first + static_cast<int>(L.rows.size())) {
            const Box& row = L.rows[static_cast<std::size_t>(copy_mode - L.row_first)];
            page_click(mp, L, row.x + 30, row.y + 10, false, mouse_env, now);
            check(mp.row == copy_mode && in_draft(mp.mods[static_cast<std::size_t>(mp.mod)], L"", L"copy_mode") == L"1",
                  "a click on a setting: A on it");
        } else {
            check(false, "Copy mode is on the window's first screen");
        }
        L = draw_page(paint, 1920, 1080, mp, now);
        std::tie(sx, sy) = center(L.buttons[0]);
        page_click(mp, L, sx, sy, false, mouse_env, now);
        check(mp.mode == kList && settings_changed(mp.mods[static_cast<std::size_t>(mp.mod)]), "a click on Ok: kept");
        L = draw_page(paint, 1920, 1080, mp, now);
        int hint_back = -1, hint_toggle = -1;
        for (std::size_t i = 0; i < L.hint_boxes.size(); ++i) {
            if (L.hint_boxes[i].second == kBack)
                hint_back = static_cast<int>(i);
            if (L.hint_boxes[i].second == kExtra)
                hint_toggle = static_cast<int>(i);
        }
        check(hint_back >= 0 && hint_toggle >= 0, "the hints for Back and On / Off are there");
        if (hint_toggle < 0)
            return 1;
        bool hints_apart = true;
        for (std::size_t i = 0; i + 1 < L.hint_boxes.size(); ++i)
            hints_apart = hints_apart && !overlap(L.hint_boxes[i].first, L.hint_boxes[i + 1].first);
        check(hints_apart, "the hints apart");
        std::tie(sx, sy) = center(L.hint_boxes[static_cast<std::size_t>(hint_toggle)].first);
        const bool was_on = mp.mods[static_cast<std::size_t>(mp.mod)].want_on;
        const std::string toggled = mp.mods[static_cast<std::size_t>(mp.mod)].name;
        page_click(mp, L, sx, sy, false, mouse_env, now);
        check(mp.mods[static_cast<std::size_t>(mp.mod)].name == toggled && mp.mods[static_cast<std::size_t>(mp.mod)].want_on != was_on,
              "a click on a hint: what it says (On / Off)");
        mp.mod = mod_index(mp, "VI-Presence");
        L = draw_page(paint, 1920, 1080, mp, now);
        check(L.link.w > 0 && inside(L.link, L.panel), "the GitHub page in the panel");
        std::tie(sx, sy) = center(L.link);
        const std::size_t before = opened.size();
        page_click(mp, L, sx, sy, false, mouse_env, now);
        check(opened.size() == before + 1 && opened.back() == "https://github.com/IkBrian/VI-Presence", "a click on it opens it");
        page_click(mp, L, 5, 5, true, mouse_env, now);
        check(mp.mode == kLeave, "a right click is B: the question, as things changed");
        L = draw_page(paint, 1920, 1080, mp, now);
        check(L.buttons.size() == 3 && inside(L.buttons[0], L.window) && inside(L.buttons[2], L.window),
              "the question's three buttons");
        if (L.buttons.size() != 3) {
            std::printf("FAIL the mouse test can't go on\n");
            return 1;
        }
        page_hover(mp, L, L.buttons[1].x + 5, L.buttons[1].y + 5);
        check(mp.button == kLeaveRestart, "the mouse over Save & Restart");
        std::tie(sx, sy) = center(L.buttons[2]);
        page_click(mp, L, sx, sy, false, mouse_env, now);
        check(mp.close && !any_changes(mp) && path_exists(user + L"\\Shared.asi") &&
                  file_text(runner + L"\\plugins\\editor.ini") == kEditor,
              "a click on Cancel: nothing saved, the page closes");
    }

    // --- the wheel and the scrollbars ---
    build_fixture();
    {
        TestText gdi;
        TestCanvas canvas(1920, 1080);
        const Painter paint = test_painter(canvas, gdi, false);
        Env wheel_env = env;
        wheel_env.turned = std::make_shared<std::vector<std::wstring>>();
        const auto center = [](const Box& b) { return std::make_pair(b.x + b.w / 2, b.y + b.h / 2); };
        Page few = fresh_page(wheel_env);
        few.mods.resize(3);
        PageLayout L = draw_page(paint, 1920, 1080, few, now);
        check(L.mod_bar.track.w == 0.0 && L.mod_bar.thumb.w == 0.0, "a list that fits has no scrollbar");
        page_wheel(few, L, -3, false, 0.0, 0.0);
        check(few.mod_top == 0 && few.mod == 0, "and the wheel leaves it be");

        Page wp = fresh_page(wheel_env);
        const int weather = mod_index(wp, "Weather");
        for (int i = 0; i < 8; ++i) {
            ModRow m = wp.mods[static_cast<std::size_t>(weather)];
            m.name = "Mod number " + std::to_string(i + 1);
            wp.mods.push_back(m);
        }
        sort_mods(wp.mods);
        const int count = static_cast<int>(wp.mods.size());
        wp.mod = 0;
        L = draw_page(paint, 1920, 1080, wp, now);
        const int room = L.mod_bar.room;
        check(L.mod_bar.track.w > 0.0 && L.mod_bar.count == count && room == static_cast<int>(L.mod_rows.size()) &&
                  room > 2 && room < count,
              "a list that doesn't fit: a scrollbar");
        check(L.mod_bar.track.x >= L.list.x + L.list.w && L.mod_bar.grab.x >= L.list.x + L.list.w &&
                  L.mod_bar.grab.x + L.mod_bar.grab.w <= L.panel.x && std::fabs(L.mod_bar.track.y - L.list.y) < 1.0 &&
                  L.mod_bar.track.y + L.mod_bar.track.h <= L.list.y + L.list.h + 1.0,
              "right of the list, as high as its rows, apart from the panel");
        check(inside(L.mod_bar.thumb, L.mod_bar.track) && std::fabs(L.mod_bar.thumb.y - L.mod_bar.track.y) < 0.5 &&
                  std::fabs(L.mod_bar.thumb.h - L.mod_bar.track.h * room / count) < 1.0,
              "its thumb at the top, as long as the part shown");

        page_wheel(wp, L, -1, false, 0.0, 0.0);
        check(wp.mod_top == 1 && wp.mod == 1, "a notch down: the list a row down, the highlight in sight");
        L = draw_page(paint, 1920, 1080, wp, now);
        check(wp.mod_top == 1 && L.mod_first == 1 && L.mod_bar.thumb.y > L.mod_bar.track.y,
              "and it stays there, its thumb lower");
        page_wheel(wp, L, -100, false, 0.0, 0.0);
        L = draw_page(paint, 1920, 1080, wp, now);
        check(wp.mod_top == count - room && wp.mod >= wp.mod_top && wp.mod < wp.mod_top + room &&
                  std::fabs(L.mod_bar.thumb.y + L.mod_bar.thumb.h - (L.mod_bar.track.y + L.mod_bar.track.h)) < 0.5,
              "a long turn: to the end of the list, no further, the thumb at the foot");
        {
            const auto [x3, y3] = center(L.mod_rows[3]);
            page_wheel(wp, L, 2, true, x3, y3);
            check(wp.mod_top == count - room - 2 && wp.mod == wp.mod_top + 3,
                  "two notches up over the list: two rows up, the highlight the mod under the mouse");
        }
        L = draw_page(paint, 1920, 1080, wp, now);
        check(wp.mod_top == count - room - 2, "and the list stays put");
        wp.mod = wp.mod_top + room - 1;
        L = draw_page(paint, 1920, 1080, wp, now);
        page_act(wp, kDown, wheel_env, now);
        L = draw_page(paint, 1920, 1080, wp, now);
        check(wp.mod_top == count - room - 1 && wp.mod == wp.mod_top + room - 1,
              "the keys after it: the list follows the highlight");
        page_hover(wp, L, L.mod_bar.grab.x + 2, L.mod_bar.track.y + 5);
        check(wp.bar_hover == kModBar, "the mouse over the scrollbar: it lights up");
        page_hover(wp, L, L.mod_rows[0].x + 40, L.mod_rows[0].y + 10);
        check(wp.bar_hover == kNoBar, "and not once it's off it");

        page_wheel(wp, L, 100, false, 0.0, 0.0);
        L = draw_page(paint, 1920, 1080, wp, now);
        check(wp.mod_top == 0, "back to the top");
        {
            const double tx = L.mod_bar.track.x + L.mod_bar.track.w / 2;
            const int before_mod = wp.mod;
            page_click(wp, L, tx, L.mod_bar.thumb.y + 10, false, wheel_env, now);
            check(wp.drag == kModBar && wp.mod_top == 0 && wp.mod == before_mod && wp.mode == kList,
                  "a press on the thumb takes it, and nothing else");
            page_drag(wp, L, L.mod_bar.thumb.y + 10 + (L.mod_bar.track.h - L.mod_bar.thumb.h) / (count - room) + 1);
            check(wp.mod_top == 1 && wp.mod >= 1, "dragged a row's worth: the list a row down");
            page_drag(wp, L, L.mod_bar.track.y + L.mod_bar.track.h + 300);
            check(wp.mod_top == count - room && wp.mod >= wp.mod_top && wp.mod < wp.mod_top + room,
                  "dragged past the foot: the end of the list, the highlight in sight");
            page_drag(wp, L, L.mod_bar.track.y - 300);
            check(wp.mod_top == 0 && wp.mod < room, "and past the top: its start");
            wp.drag = kNoBar;   // let go
            L = draw_page(paint, 1920, 1080, wp, now);
            page_click(wp, L, tx, L.mod_bar.track.y + L.mod_bar.track.h - 3, false, wheel_env, now);
            check(wp.drag == kModBar && wp.mod_top == count - room, "a press on the rail: the thumb jumps there");
            wp.drag = kNoBar;
        }
        L = draw_page(paint, 1920, 1080, wp, now);
        {
            bool apart = !L.switches.empty();
            for (const Box& sw : L.switches)
                apart = apart && !overlap(sw, L.mod_bar.grab);
            check(apart, "the switches apart from the scrollbar");
        }

        // The settings window: the Editor's, made longer (Cancel drops it),
        // a heading put in its middle.
        wp.mod = mod_index(wp, "Editor");
        open_window(wp);
        ModRow& editor = wp.mods[static_cast<std::size_t>(wp.mod)];
        const int copy_mode = row_index(editor, L"copy_mode");
        while (copy_mode >= 0 && editor.rows.size() < 24)
            editor.rows.push_back(editor.rows[static_cast<std::size_t>(copy_mode)]);
        Row heading;
        heading.kind = Row::kHeading;
        heading.label = "More";
        const int h = 5;
        editor.rows.insert(editor.rows.begin() + h, heading);
        const int rows = static_cast<int>(editor.rows.size());
        L = draw_page(paint, 1920, 1080, wp, now);
        const int wroom = L.row_bar.room;
        check(L.row_bar.track.w > 0.0 && L.row_bar.count == rows && wroom < rows && wroom > h + 1 &&
                  L.row_bar.track.x >= L.rows[0].x + L.rows[0].w && inside(L.row_bar.grab, L.window) &&
                  !overlap(L.row_bar.grab, L.rows[0]),
              "the window's settings: a scrollbar right of them, in the window");
        page_wheel(wp, L, -h, false, 0.0, 0.0);
        L = draw_page(paint, 1920, 1080, wp, now);
        check(wp.row_top == h && wp.row >= h && wp.row < h + wroom && selectable(editor.rows[static_cast<std::size_t>(wp.row)]),
              "the wheel moves the settings, the highlight on one in sight");
        {
            const auto [x0, y0] = center(L.rows[0]);
            page_wheel(wp, L, -1, true, x0, y0);
            check(wp.row_top == h + 1 && wp.row == h + 1, "a notch more, the mouse on the top row: that row");
        }
        L = draw_page(paint, 1920, 1080, wp, now);
        check(wp.row_top == h + 1, "the heading above doesn't pull the list back");
        {
            const int above = next_row(editor, h + 1, -1);
            const int above_top =
                above > 0 && editor.rows[static_cast<std::size_t>(above - 1)].kind == Row::kHeading ? above - 1 : above;
            page_act(wp, kUp, wheel_env, now);
            L = draw_page(paint, 1920, 1080, wp, now);
            check(above < h && wp.row == above && wp.row_top == above_top,
                  "Up from it: the row above the heading, the list with it");
        }
        page_act(wp, kDown, wheel_env, now);
        L = draw_page(paint, 1920, 1080, wp, now);
        page_wheel(wp, L, -1, false, 0.0, 0.0);
        page_act(wp, kDown, wheel_env, now);
        L = draw_page(paint, 1920, 1080, wp, now);
        check(wp.row >= wp.row_top && wp.row < wp.row_top + wroom, "the keys after the wheel: the highlight in sight");
        wp.capture = true;
        const int top_now = wp.row_top;
        page_wheel(wp, L, -2, false, 0.0, 0.0);
        check(wp.row_top == top_now, "waiting for a key, the wheel does nothing");
        wp.capture = false;
        {
            const double tx = L.row_bar.track.x + L.row_bar.track.w / 2;
            page_click(wp, L, tx, L.row_bar.track.y + L.row_bar.track.h - 2, false, wheel_env, now);
            check(wp.drag == kRowBar && wp.row_top == rows - wroom && wp.row >= wp.row_top && wp.mode == kWindow,
                  "the window's scrollbar pressed at its foot: the last settings");
            page_drag(wp, L, L.row_bar.track.y - 50);
            check(wp.row_top == 0 && wp.row < wroom, "dragged up: the first");
            wp.drag = kNoBar;
        }
        wp.on_buttons = true;
        wp.button = 1;
        L = draw_page(paint, 1920, 1080, wp, now);
        page_wheel(wp, L, -100, false, 0.0, 0.0);
        check(wp.on_buttons && wp.button == 1 && wp.row_top == rows - wroom && wp.row >= wp.row_top,
              "the highlight on Cancel: the wheel moves the settings, Cancel keeps it");
        close_window(wp, false);
        L = draw_page(paint, 1920, 1080, wp, now);
        wp.drag = kRowBar;
        page_drag(wp, L, 500);
        check(wp.drag == kNoBar, "a scrollbar held as its list goes: let go");
        set_on(wp, wp.mod, !wp.mods[static_cast<std::size_t>(wp.mod)].want_on);
        page_act(wp, kBack, wheel_env, now);
        check(wp.mode == kLeave, "a change, then Back: the question");
        L = draw_page(paint, 1920, 1080, wp, now);
        const int top_before = wp.mod_top, mode_before = wp.mode;
        page_wheel(wp, L, -1, false, 0.0, 0.0);
        check(wp.mod_top == top_before && wp.mode == mode_before, "the question on the way out: the wheel does nothing");
    }

    // --- Save & Restart's helper ---
    {
        HelperLine h;
        h.handle = 1234;
        h.app = L"C:\\Windows\\System32\\cmd.exe";
        h.cwd = L"C:\\game dir";
        h.log = L"C:\\logs\\restart.log";
        h.command = L"\"C:\\Windows\\System32\\cmd.exe\" /d /c \"\"%AL_EXE%\" %AL_ARGS% >>\"%AL_LOG%\" 2>&1\"";
        const auto back = read_helper_line(helper_line(h));
        check(back && back->handle == 1234 && back->app == h.app && back->cwd == h.cwd && back->log == h.log &&
                  back->command == h.command,
              "the helper's line, written and read back");
        check(!read_helper_line(L"x \"a\" \"b\" \"c\" d") && !read_helper_line(L"12 \"a\" \"b\"") &&
                  !read_helper_line(L"12 \"a\" \"b\" \"c\" "),
              "a line that isn't one is refused");
        wchar_t self_path[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, self_path, MAX_PATH);
        SetEnvironmentVariableW(L"AL_EXE", L"C:\\game\\vodka.exe");
        SetEnvironmentVariableW(L"AL_LOG", L"C:\\game\\game.log");
        const HelperLine al = game_start(L"log");
        SetEnvironmentVariableW(L"AL_EXE", nullptr);
        SetEnvironmentVariableW(L"AL_LOG", nullptr);
        const HelperLine plain = game_start(L"log");
        check(lower(leaf(al.app)) == L"cmd.exe" &&
                  al.command == L"\"" + al.app + L"\" /d /c \"\"%AL_EXE%\" %AL_ARGS% >>\"%AL_LOG%\" 2>&1\"" &&
                  lower(al.cwd) == lower(parent(self_path)) && plain.app == self_path &&
                  plain.command == GetCommandLineW() && al.log == L"log",
              "the game started again as it was: AmericasLauncher's line through cmd, else its own");

        const auto spawn_sleeper = [&](int ms) -> HANDLE {
            STARTUPINFOW si{};
            si.cb = sizeof si;
            PROCESS_INFORMATION pi{};
            std::wstring cmd = L"\"" + std::wstring(self_path) + L"\" --sleep " + std::to_wstring(ms);
            if (!CreateProcessW(self_path, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi))
                return nullptr;
            CloseHandle(pi.hThread);
            return pi.hProcess;
        };
        wchar_t system[MAX_PATH] = {};
        GetSystemDirectoryW(system, MAX_PATH);
        const std::wstring cmd_exe = std::wstring(system) + L"\\cmd.exe", rlog = root + L"\\ManageMods\\restart.log";
        const auto plan = [&](const std::wstring& marker) {
            HelperLine p;
            p.app = cmd_exe;
            p.cwd = root;
            p.log = rlog;
            p.command = L"\"" + cmd_exe + L"\" /d /c \"echo restarted>\"" + marker + L"\"\"";
            return p;
        };
        const auto run_helper = [&](const std::wstring& program, const std::wstring& args, const std::wstring& marker,
                                    const char* what) {
            HANDLE sleeper = spawn_sleeper(1500);
            std::string error;
            const bool started = sleeper && start_restart_helper(program, args, sleeper, plan(marker), &error);
            const bool early = path_exists(marker);
            for (int i = 0; i < 100 && started && !path_exists(marker); ++i)
                Sleep(100);
            const bool ended = sleeper && WaitForSingleObject(sleeper, 0) == WAIT_OBJECT_0;
            if (sleeper)
                CloseHandle(sleeper);
            if (!error.empty())
                std::printf("  helper: %s\n", error.c_str());
            check(started && !early && ended && file_text(marker).find("restarted") == 0, what);
        };
        run_helper(self_path, L"--restart-helper ", root + L"\\restarted.txt",
                   "the helper waits for the game to end, then starts it");
        check(file_text(rlog).find("was started again") != std::string::npos, "and logs it");
        if (!asi.empty()) {
            run_helper(std::wstring(system) + L"\\rundll32.exe", L"\"" + asi + L"\",RestartGame ",
                       root + L"\\restarted_rundll32.txt", "rundll32 running the plugin's RestartGame does it too");
        }
        HANDLE late = spawn_sleeper(5000);
        HANDLE dup = nullptr;
        DuplicateHandle(GetCurrentProcess(), late, GetCurrentProcess(), &dup, SYNCHRONIZE, FALSE, 0);
        HelperLine waits = plan(root + L"\\restarted_late.txt");
        waits.handle = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(dup));
        const int gave_up = run_restart_helper(helper_line(waits), 300);
        check(gave_up == 3 && !path_exists(root + L"\\restarted_late.txt") &&
                  file_text(rlog).find("didn't end within") != std::string::npos,
              "a game that doesn't end: not started again, and logged");
        if (late) {
            TerminateProcess(late, 0);
            CloseHandle(late);
        }
    }

    // --- Save & Quit (3.2.0): when the game can't save, the popup's buttons, the saves on disk ---
    {
        SaveCheck none;
        const auto unread = save_refusal(none);
        check(unread && unread->why.find("hasn't seen the game") != std::string::npos,
              "Save & Quit: nothing read yet, no save");
        SaveCheck calm;
        calm.have = true;
        calm.player = true;
        check(!save_refusal(calm), "Save & Quit: the player in a calm spot can save");
        check(check_words(calm) == "wanted 0, fighting 0", "Save & Quit: a calm reading in words");
        SaveCheck c = calm;
        c.wanted = 2;
        auto r = save_refusal(c);
        check(r && r->why == "The police are after you (2 stars)." &&
                  r->what == "Lose the police and move to a peaceful area to be able to save.",
              "Save & Quit: the police after you (2 stars): lose them, a peaceful area");
        c.wanted = 1;
        r = save_refusal(c);
        check(r && r->why == "The police are after you (1 star).", "Save & Quit: one star, said so");
        c = calm;
        c.fighting = 3;
        r = save_refusal(c);
        check(r && r->why == "You are in a fight." && r->what == "Move to a peaceful area to be able to save.",
              "Save & Quit: in a fight: move to a peaceful area");
        c = calm;
        c.mission = true;
        r = save_refusal(c);
        check(r && r->why == "A mission is on." && r->what.find("Finish or leave the mission") == 0,
              "Save & Quit: a mission on: finish or leave it");
        c = calm;
        c.cutscene = true;
        check(save_refusal(c) && save_refusal(c)->why == "A cutscene is playing.", "Save & Quit: a cutscene");
        c = calm;
        c.saving = true;
        check(save_refusal(c) && save_refusal(c)->why == "The game is saving already.", "Save & Quit: a save under way");
        c = calm;
        c.dead = true;
        c.wanted = 3;
        c.fighting = 2;
        check(save_refusal(c) && save_refusal(c)->why == "The player is dead or dying.",
              "Save & Quit: dead comes before the police and the fight");
        check(check_words(c) == "wanted 3, fighting 2, dead", "Save & Quit: a busy reading in words");
        c = calm;
        c.player = false;
        check(save_refusal(c) && save_refusal(c)->why == "The player isn't in the world yet.", "Save & Quit: no player");
        c = calm;
        c.arrested = true;
        check(save_refusal(c) && save_refusal(c)->why == "The player is being arrested.", "Save & Quit: being arrested");

        QuitPopup q;
        q.stage = kQuitAsk;
        check(quit_act(q, kRight) == kQuitStay && q.button == 1, "Save & Quit: Right goes to Cancel");
        check(quit_act(q, kRight) == kQuitStay && q.button == 0, "Save & Quit: Right again, back to Save & Quit");
        check(quit_act(q, kLeft) == kQuitStay && q.button == 1, "Save & Quit: Left from Save & Quit, round to Cancel");
        check(quit_act(q, kAccept) == kQuitGoBack, "Save & Quit: A on Cancel, back to the pause menu");
        q.button = 0;
        check(quit_act(q, kAccept) == kQuitGoSave, "Save & Quit: A on Save & Quit saves and quits");
        check(quit_act(q, kBack) == kQuitGoBack, "Save & Quit: B, back to the pause menu");
        check(quit_act(q, kClose) == kQuitGoBack, "Save & Quit: Menu, back (the game closes its pause menu too)");
        check(quit_act(q, kExtra) == kQuitStay && quit_act(q, kAlt) == kQuitStay, "Save & Quit: X and Y do nothing");
        q.stage = kQuitRefused;
        q.button = 0;
        check(quit_act(q, kAccept) == kQuitGoBack && quit_act(q, kBack) == kQuitGoBack,
              "Save & Quit: can't save: Ok and B go back");
        check(quit_act(q, kRight) == kQuitStay && q.button == 1 && quit_act(q, kAccept) == kQuitGoQuit,
              "Save & Quit: can't save: Right goes to Quit anyway, and A on it quits without saving");
        check(quit_act(q, kBack) == kQuitGoBack && quit_act(q, kClose) == kQuitGoBack,
              "Save & Quit: can't save: B and Menu go back from Quit anyway too");
        check(quit_act(q, kLeft) == kQuitStay && q.button == 0 && quit_act(q, kLeft) == kQuitStay && q.button == 1,
              "Save & Quit: can't save: Left goes round between Ok and Quit anyway");
        check(quit_buttons(q) == std::vector<QuitButton>{kButtonOk, kButtonQuitAnyway} &&
                  std::string(quit_button_label(kButtonQuitAnyway)) == "Quit anyway" &&
                  std::string(quit_button_words(kButtonQuitAnyway)) == "Closes the game now. The game will not be saved.",
              "Save & Quit: can't save: Ok and Quit anyway, which says the game will not be saved");
        q.stage = kQuitAsk;
        q.tried = true;
        q.tried_why = "The game didn't take the save.";
        q.button = 0;
        check(quit_buttons(q) == std::vector<QuitButton>{kButtonSave, kButtonQuitAnyway, kButtonCancel},
              "Save & Quit: after a try that didn't save, Quit anyway between Save & Quit and Cancel");
        check(quit_act(q, kRight) == kQuitStay && q.button == 1 && quit_act(q, kAccept) == kQuitGoQuit,
              "Save & Quit: ... Right, A: Quit anyway");
        check(quit_act(q, kRight) == kQuitStay && q.button == 2 && quit_act(q, kAccept) == kQuitGoBack,
              "Save & Quit: ... Right again, A: Cancel");
        check(quit_act(q, kRight) == kQuitStay && q.button == 0 && quit_act(q, kAccept) == kQuitGoSave,
              "Save & Quit: ... round to Save & Quit, A: it tries again");
        check(quit_act(q, kLeft) == kQuitStay && q.button == 2, "Save & Quit: ... Left from Save & Quit, round to Cancel");
        q.tried = false;
        q.button = 5;
        check(quit_act(q, kAccept) == kQuitGoBack && q.button == 1,
              "Save & Quit: a highlight past the buttons (three before, two now) is the last one, Cancel");
        q.stage = kQuitQuitting;
        q.button = 0;
        check(quit_buttons(q).empty() && quit_act(q, kAccept) == kQuitStay && quit_act(q, kBack) == kQuitStay &&
                  quit_act(q, kClose) == kQuitStay,
              "Save & Quit: closing the game (Quit anyway): no buttons, nothing goes back");
        q.close_failed = true;
        check(quit_buttons(q) == std::vector<QuitButton>{kButtonOk} && quit_act(q, kRight) == kQuitStay && q.button == 0 &&
                  quit_act(q, kAccept) == kQuitGoBack && quit_act(q, kBack) == kQuitGoBack,
              "Save & Quit: the game didn't close: Ok and B go back to the pause menu");
        check(std::string(stage_name(kQuitQuitting)) == "quitting without saving", "Save & Quit: the new stage's name");
        q.close_failed = false;
        q.button = 0;
        q.stage = kQuitResuming;
        check(quit_act(q, kAccept) == kQuitStay && quit_act(q, kClose) == kQuitStay && quit_act(q, kBack) == kQuitGoBack,
              "Save & Quit: closing the pause menu: only B (cancel) does anything");
        for (const QuitStage stage : {kQuitSaving, kQuitClosing, kQuitFailed, kQuitLeaving, kQuitOff}) {
            q.stage = stage;
            check(quit_act(q, kAccept) == kQuitStay && quit_act(q, kBack) == kQuitStay,
                  (std::string("Save & Quit: no buttons while ") + stage_name(stage)).c_str());
        }

        check(vodka_menu_key({}) == VK_ESCAPE, "Save & Quit: no bindings.ini read: VODKA's Menu is Esc");
        check(vodka_menu_key(read_controls("[Controller]\r\nMenu = Esc\r\nB = R, Backspace\r\n")) == VK_ESCAPE,
              "Save & Quit: bindings.ini's Menu = Esc");
        check(vodka_menu_key(read_controls("[Controller]\r\nMenu = F2\r\n")) == VK_F2, "Save & Quit: Menu moved to F2");
        check(vodka_menu_key(read_controls("[Controller]\r\nB = R, Backspace\r\n")) == 0,
              "Save & Quit: bindings.ini without a Menu key: none to press");

        check(version_of(L"v3011") == 3011 && version_of(L"V7") == 7 && version_of(L"v") == 0 &&
                  version_of(L"x12") == 0 && version_of(L"v12a") == 0 && version_of(L"v99999999999") == 0,
              "Save & Quit: version folders by name");

        // A saves folder as VODKA keeps it, in a data folder of the test's own.
        const std::wstring data = root + L"\\quitdata";
        const std::wstring saves = data + L"\\7952987A\\saves";
        const std::wstring user_box = saves + L"\\0009000000000001\\00000000-0000-0000-0000-00007952987a";
        const std::wstring other_box = saves + L"\\1\\0009000000000001\\00000000-0000-0000-0000-00007952987a";
        for (const std::wstring& f :
             {data, data + L"\\7952987A", saves, saves + L"\\0009000000000001", user_box, user_box + L"\\SARC0015~f3ad35e1a05a7da0",
              user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v3011", user_box + L"\\SARC0000~f3a9b4e1a0576c96",
              user_box + L"\\SARC0000~f3a9b4e1a0576c96\\v25", saves + L"\\1", saves + L"\\1\\0009000000000001", other_box,
              other_box + L"\\SARC0015~f3ad35e1a05a7da0", other_box + L"\\SARC0015~f3ad35e1a05a7da0\\v1",
              data + L"\\achievements"})
            CreateDirectoryW(f.c_str(), nullptr);
        write_file(user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v3011\\data", std::string(300, 'x'));
        write_file(user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v3011\\header", std::string(40, 'h'));
        write_file(user_box + L"\\SARC0000~f3a9b4e1a0576c96\\v25\\data", std::string(500, 'm'));
        write_file(other_box + L"\\SARC0015~f3ad35e1a05a7da0\\v1\\data", std::string(10, 'o'));
        const std::wstring was_data = env_var(L"LARP_DATA_DIR");
        SetEnvironmentVariableW(L"LARP_DATA_DIR", (data + L"\\").c_str());
        const std::vector<std::wstring> folders = saves_folders();
        check(folders.size() == 1 && lower(folders[0]) == lower(saves), "Save & Quit: the saves folder from LARP_DATA_DIR");
        const std::vector<AutosaveBox> before = autosaves(folders);
        const auto box_of = [](const std::vector<AutosaveBox>& boxes, const std::wstring& path) -> const AutosaveBox* {
            for (const AutosaveBox& b : boxes) {
                if (lower(b.path) == lower(path))
                    return &b;
            }
            return nullptr;
        };
        const AutosaveBox* mine = box_of(before, user_box + L"\\SARC0015~f3ad35e1a05a7da0");
        const AutosaveBox* other = box_of(before, other_box + L"\\SARC0015~f3ad35e1a05a7da0");
        check(before.size() == 2 && mine && other, "Save & Quit: both autosave containers found, no manual save");
        check(mine && mine->version == 3011 && mine->bytes == 340, "Save & Quit: the autosave's last version and its bytes");
        check(other && other->version == 1 && other->bytes == 10, "Save & Quit: the other user's autosave");
        check(!newer_autosave(before, autosaves(folders)), "Save & Quit: nothing new yet");
        // The game writes a new version and drops the old one.
        CreateDirectoryW((user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v3012").c_str(), nullptr);
        const AutosaveBox* coming = nullptr;
        std::vector<AutosaveBox> after = autosaves(folders);
        coming = newer_autosave(before, after);
        check(coming && coming->version == 3012 && coming->bytes == 0, "Save & Quit: a new version folder, empty so far");
        write_file(user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v3012\\data", std::string(320, 'y'));
        write_file(user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v3012\\header", std::string(40, 'h'));
        remove_folder(user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v3011");
        after = autosaves(folders);
        coming = newer_autosave(before, after);
        check(coming && coming->version == 3012 && coming->bytes == 360 && lower(coming->path) == lower(mine ? mine->path : L""),
              "Save & Quit: the new save, its files in");
        // A manual save doesn't count; a first autosave in a new container does.
        CreateDirectoryW((user_box + L"\\SARC0000~f3a9b4e1a0576c96\\v26").c_str(), nullptr);
        check(newer_autosave(after, autosaves(folders)) == nullptr, "Save & Quit: a manual save is not the autosave");
        const std::wstring fresh = saves + L"\\0009000000000002\\00000000-0000-0000-0000-00007952987a";
        for (const std::wstring& f : {saves + L"\\0009000000000002", fresh, fresh + L"\\SARC0015~aa", fresh + L"\\SARC0015~aa\\v1"})
            CreateDirectoryW(f.c_str(), nullptr);
        const std::vector<AutosaveBox> later = autosaves(folders);
        coming = newer_autosave(after, later);
        check(coming && coming->version == 1 && lower(leaf(coming->path)) == L"sarc0015~aa",
              "Save & Quit: a first autosave in a container not there before");
        SetEnvironmentVariableW(L"LARP_DATA_DIR", nullptr);
        const std::wstring was_local = env_var(L"LOCALAPPDATA");
        SetEnvironmentVariableW(L"LOCALAPPDATA", root.c_str());
        check(saves_folders().empty(), "Save & Quit: no data folder: no saves folder");
        SetEnvironmentVariableW(L"LOCALAPPDATA", was_local.empty() ? nullptr : was_local.c_str());
        SetEnvironmentVariableW(L"LARP_DATA_DIR", was_data.empty() ? nullptr : was_data.c_str());
    }

    // --- 3.3.0: the pad or the keyboard, VODKA's settings' box, Call for a Race's icon ---
    build_fixture();
    {
        check(ini_value("[picture]\n; keep\npanel_position = default\nmenu_scale = 110%\n", "menu_scale") == "110%" &&
                  ini_value("[picture]\r\nMenu_Scale=85% ; smaller\r\n", "menu_scale") == "85%" &&
                  ini_value("; menu_scale = 90%\n", "menu_scale").empty() && ini_value("", "menu_scale").empty(),
              "an ini file's value, in any section, notes left out");
        check(menu_percent("default") == 100 && menu_percent("85%") == 85 && menu_percent(" 110 % ") == 110 &&
                  menu_percent("0.85") == 85 && menu_percent("115") == 115 && menu_percent("75%") == 75 &&
                  menu_percent("74") == 0 && menu_percent("116%") == 0 && menu_percent("1.2") == 0 &&
                  menu_percent("big") == 0 && menu_percent("") == 0 && menu_percent("nan") == 0,
              "VODKA's Settings menu size read as VODKA reads it (default, 75 to 115, with or without %, 0.75 to 1.15)");
        const auto same = [](const Box& a, const Box& b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; };
        check(same(vodka_settings_box(2560, 1440, 100), {432, 216, 1696, 1008}) &&
                  same(vodka_settings_box(1920, 1080, 100), {324, 162, 1272, 756}) &&
                  same(vodka_settings_box(1280, 720, 115), {152, 70, 975, 580}) &&
                  same(vodka_settings_box(3440, 1440, 100), {872, 216, 1696, 1008}),
              "VODKA's settings where VODKA puts them (1440p as seen in the game, 1080p, 720p at 115%, ultrawide)");
        {
            const Box hole = vodka_settings_box(1920, 1080, 100);
            const auto bands = bands_around(hole, 1920, 1080);
            double area = 0;
            bool apart = true;
            for (const Box& b : bands) {
                area += b.w * b.h;
                apart = apart && !overlap(b, hole);
                for (const Box& c : bands)
                    apart = apart && (&b == &c || !overlap(b, c));
            }
            check(bands.size() == 4 && apart && std::abs(area + hole.w * hole.h - 1920.0 * 1080.0) < 0.5,
                  "the page around VODKA's settings: four bands, none over them or each other, the rest of the screen");
            const auto whole = bands_around({}, 1920, 1080);
            check(whole.size() == 1 && same(whole[0], {0, 0, 1920, 1080}) &&
                      bands_around({0, 0, 1920, 1080}, 1920, 1080).empty(),
                  "nothing in the way: the whole screen; all of it in the way: nothing");
        }
        {
            const auto icon = race_icon(128);
            const auto px = [&](int x, int y) {
                const uint8_t* q = &icon[(static_cast<std::size_t>(y) * 128 + static_cast<std::size_t>(x)) * 4u];
                return (static_cast<uint32_t>(q[0]) << 24) | (static_cast<uint32_t>(q[1]) << 16) |
                       (static_cast<uint32_t>(q[2]) << 8) | q[3];
            };
            check(icon.size() == 128u * 128u * 4u && (px(0, 0) & 0xFF) == 0 && px(64, 12) == 0xFA468CFFu &&
                      px(36, 36) == 0xFFFFFFFFu && px(48, 36) == 0x14141CFFu && px(26, 100) == 0x14141CFFu,
                  "Call for a Race's icon: pink, rounded, a chequered flag on its pole");
        }
        {
            // A release the page knows by size comes before the mod's own log.
            ModRow vw;
            vw.name = "VarIable Weather Everywhere";
            vw.key = L"variableweather";
            vw.kind = kVodkaMod;
            ModFile f;
            f.on = true;
            f.on_path = L"C:\\mods\\VarIableWeather.dll";
            vw.files.push_back(f);
            Env ve;
            ve.version = [](const std::wstring&) { return std::string(); };
            ve.head = [](const std::wstring&, DWORD) { return std::string(); };
            ve.tail = [](const std::wstring& path, DWORD) {
                return lower(path) == L"c:\\mods\\variableweather.log"
                           ? std::string("[04:15:22.987] VarIable Weather Everywhere 0.1.1 loaded from C:\\mods\n")
                           : std::string();
            };
            uint64_t size = 405504;
            ve.size = [&size](const std::wstring&) { return size; };
            check(find_version(vw, ve) == "0.2.2", "VarIable Weather 0.2.2's file: its release, not the 0.1.1 its log names");
            size = 413696;
            check(find_version(vw, ve) == "0.2.3", "3.5.3: VarIable Weather 0.2.3's file");
            {
                ModRow vu;
                vu.name = "ViceUnbound";
                vu.key = L"viceunbound";
                vu.kind = kVisePlugin;
                ModFile uf;
                uf.on = true;
                uf.on_path = L"C:\\plugins\\ViceUnbound.asi";
                vu.files.push_back(uf);
                size = 141824;
                check(find_version(vu, ve) == "1.0.1", "3.5.3: ViceUnbound 1.0.1's file");
            }
            size = 400000;
            check(find_version(vw, ve) == "0.1.1", "a file the page doesn't know: the version its log names");
        }
        {
            // A mod's settings in VODKA's data folder (LARP_DATA_DIR\<name>,
            // where Achievements keeps them while the launcher sets it) before
            // the larp folder's (its place without LARP_DATA_DIR); the mods
            // folder the launcher hands over can be the one beside vodka.exe.
            const std::wstring data = root + L"\\homedata", beside = runner + L"\\mods";
            for (const std::wstring& f : {data, data + L"\\trophies", larp + L"\\trophies"})
                CreateDirectoryW(f.c_str(), nullptr);
            write_file(data + L"\\trophies\\config.ini", "[general]\r\ntoasts=1\r\n");
            write_file(larp + L"\\trophies\\config.ini", "[general]\r\ntoasts=0\r\n");
            Places hp;
            hp.user_mods = beside;
            hp.runner_mods = beside;
            const std::wstring dll = beside + L"\\Trophies.dll";
            check(settings_file(dll, hp, env).empty(),
                  "the mods folder beside vodka.exe and no homes: no settings found (3.2.1 lost Achievements' so)");
            hp.homes = {data, larp};
            check(lower(settings_file(dll, hp, env)) == lower(data + L"\\trophies\\config.ini"),
                  "a mod's settings: VODKA's data folder's before the larp folder's");
            hp.homes = {larp};
            check(lower(settings_file(dll, hp, env)) == lower(larp + L"\\trophies\\config.ini"),
                  "a mod's settings without LARP_DATA_DIR: the larp folder's");
            const std::wstring was = env_var(L"LARP_DATA_DIR"), local = env_var(L"LOCALAPPDATA");
            SetEnvironmentVariableW(L"LARP_DATA_DIR", (data + L"\\").c_str());
            std::vector<std::wstring> homes = settings_homes();
            check(homes.size() == 2 && lower(homes[0]) == lower(data) && lower(homes[1]) == lower(local + L"\\larp"),
                  "settings_homes: LARP_DATA_DIR (no slash after it), then the larp folder");
            SetEnvironmentVariableW(L"LARP_DATA_DIR", nullptr);
            homes = settings_homes();
            check(homes.size() == 1 && lower(homes[0]) == lower(local + L"\\larp"),
                  "settings_homes without LARP_DATA_DIR: the larp folder only");
            SetEnvironmentVariableW(L"LARP_DATA_DIR", was.empty() ? nullptr : was.c_str());
        }
        {
            // The tabs under the mod's name: Info shown (white, dark words),
            // Settings outlined and brighter under the mouse. A click on
            // Settings shows the mod's settings in the panel (Settings white
            // then), a click on Info its info again, the changes kept. Beside
            // them the list: the wheel moves nothing there, a click on another
            // mod shows its settings, a click on a switch goes back to the
            // list. Settings greyed out without settings: a click says why.
            TestText tg;
            TestCanvas tc(1920, 1080);
            Painter tpaint = test_painter(tc, tg, false);
            Rgba info_ink{}, settings_ink{};
            bool info_drawn = false, settings_drawn = false, facts_drawn = false;
            std::vector<std::pair<Box, Rgba>> fills;
            const auto tab_text = tpaint.text;
            const auto tab_fill = tpaint.fill;
            // The tabs' words: the first INFO and SETTINGS drawn (the facts
            // below name the settings file).
            tpaint.text = [&](double x, double y, const std::string& s, float size, int32_t weight, Rgba c) {
                if (s == kInfoTab && !info_drawn) {
                    info_ink = c;
                    info_drawn = true;
                }
                if (s == kSettingsTab && !settings_drawn) {
                    settings_ink = c;
                    settings_drawn = true;
                }
                facts_drawn = facts_drawn || s == "VERSION";
                tab_text(x, y, s, size, weight, c);
            };
            tpaint.fill = [&](const Box& b, Rgba c, float r) {
                fills.emplace_back(b, c);
                tab_fill(b, c, r);
            };
            const auto tab_draw = [&](Page& pg) {
                info_drawn = settings_drawn = facts_drawn = false;
                fills.clear();
                return draw_page(tpaint, 1920, 1080, pg, now);
            };
            // How opaque a box was filled (its last fill; -1: none).
            const auto fill_of = [&](const Box& b) {
                float a = -1.0f;
                for (const auto& [fb, fc] : fills) {
                    if (fb.x == b.x && fb.y == b.y && fb.w == b.w && fb.h == b.h)
                        a = fc.a;
                }
                return a;
            };
            const auto mid = [](const Box& b) { return std::make_pair(b.x + b.w / 2, b.y + b.h / 2); };
            Page tp = fresh_page(env);
            const int weather = mod_index(tp, "Weather");
            tp.mod = weather;
            PageLayout tl = tab_draw(tp);
            check(info_drawn && settings_drawn && tl.info_tab.w > 0 && tl.settings_tab.w > 0 && tl.info_tab.y > 236.6 &&
                      inside(tl.info_tab, tl.panel) && inside(tl.settings_tab, tl.panel) &&
                      tl.info_tab.x + tl.info_tab.w < tl.settings_tab.x && tl.info_tab.y == tl.settings_tab.y,
                  "the tabs under the mod's name in the info panel: Info, then Settings");
            check(info_ink.r < 0.5f && fill_of(tl.info_tab) > 0.99f && settings_ink.r > 0.9f && settings_ink.a > 0.99f &&
                      fill_of(tl.settings_tab) < 0.2f && facts_drawn && tl.rows.empty(),
                  "its info shown: Info white with dark words; Settings outlined, white words (the mod has settings)");
            const float settings_rest = fill_of(tl.settings_tab);
            const auto [sx, sy] = mid(tl.settings_tab);
            const auto [ix, iy] = mid(tl.info_tab);
            page_hover(tp, tl, sx, sy);
            tl = tab_draw(tp);
            check(tp.tab_hover == kTabSettings && fill_of(tl.settings_tab) > settings_rest + 0.05f && settings_ink.r > 0.9f &&
                      info_ink.r < 0.5f,
                  "the mouse over Settings: it brightens (Info is still the one shown)");
            page_hover(tp, tl, tl.mod_rows[0].x + 40, tl.mod_rows[0].y + 10);
            check(tp.tab_hover == kNoTab, "and not once the mouse is off it");
            tp.mod = weather;
            tl = tab_draw(tp);
            page_click(tp, tl, sx, sy, false, env, now);
            tl = tab_draw(tp);
            check(tp.mode == kWindow && tp.mod == weather && settings_ink.r < 0.5f && fill_of(tl.settings_tab) > 0.99f &&
                      info_ink.r > 0.9f && fill_of(tl.info_tab) < 0.2f && !tl.rows.empty() &&
                      inside(tl.rows[0], tl.panel) && tl.rows[0].y >= tl.settings_tab.y + tl.settings_tab.h &&
                      !facts_drawn && tl.buttons.size() == 2 && inside(tl.buttons[1], tl.panel),
                  "a click on Settings: the mod's settings in the panel under the tabs (Settings white, Info outlined), "
                  "Ok and Cancel under them, the facts gone");
            check(tl.mod_rows.size() > 1 && inside(tl.list, {0, 0, 1920, 1080}) && !overlap(tl.window, tl.list),
                  "the mod list still beside them");
            tp.row = row_index(tp.mods[static_cast<std::size_t>(weather)], L"variance");
            page_act(tp, kLeft, env, now);
            check(window_changed(tp), "a setting changed there");
            tl = tab_draw(tp);
            page_hover(tp, tl, ix, iy);
            tl = tab_draw(tp);
            check(tp.tab_hover == kTabInfo && fill_of(tl.info_tab) > 0.2f && info_ink.r > 0.9f,
                  "the mouse over Info: it brightens");
            page_click(tp, tl, ix, iy, false, env, now);
            tl = tab_draw(tp);
            check(tp.mode == kList && tp.mod == weather && settings_changed(tp.mods[static_cast<std::size_t>(weather)]) &&
                      info_ink.r < 0.5f && facts_drawn && tl.rows.empty() && tl.buttons.empty() &&
                      tp.status.find("saved when you leave") != std::string::npos,
                  "a click on Info: the mod's info again, the change kept (as Ok)");
            page_click(tp, tl, ix, iy, false, env, now);
            check(tp.mode == kList, "a click on Info with the info shown: nothing");
            page_click(tp, tl, sx, sy, false, env, now);
            tl = tab_draw(tp);
            check(tp.mode == kWindow && settings_changed(tp.mods[static_cast<std::size_t>(weather)]),
                  "Settings again: the change still there");
            {
                const int top_before = tp.row_top, row_before = tp.row;
                page_wheel(tp, tl, -3, true, tl.mod_rows[0].x + 40, tl.mod_rows[0].y + 10);
                check(tp.row_top == top_before && tp.row == row_before && tp.mode == kWindow && tp.mod == weather,
                      "the wheel over the list beside the settings: nothing moves");
                page_hover(tp, tl, tl.mod_rows[0].x + 40, tl.mod_rows[0].y + 10);
                check(tp.mod == weather && tp.mode == kWindow, "the mouse over the list: the settings stay");
            }
            const auto row_of = [&](int at) {
                const int i = at - tl.mod_first;
                return i >= 0 && i < static_cast<int>(tl.mod_rows.size()) ? tl.mod_rows[static_cast<std::size_t>(i)] : Box{};
            };
            {
                const Box here = row_of(weather);
                page_click(tp, tl, here.x + 40, here.y + 10, false, env, now);
                check(here.w > 0 && tp.mode == kWindow && tp.mod == weather, "a click on the mod shown: its settings stay");
            }
            const int toasts = mod_index(tp, "Toasts");
            {
                const Box other = row_of(toasts);
                page_click(tp, tl, other.x + 40, other.y + 10, false, env, now);
                check(other.w > 0 && tp.mode == kWindow && tp.mod == toasts &&
                          settings_changed(tp.mods[static_cast<std::size_t>(weather)]),
                      "a click on another mod: its settings, the first one's change kept");
            }
            tl = tab_draw(tp);
            const int presence = mod_index(tp, "VI-Presence");
            {
                const int i = presence - tl.mod_first;
                const bool shown = i >= 0 && i < static_cast<int>(tl.switches.size());
                const Box sw = shown ? tl.switches[static_cast<std::size_t>(i)] : Box{};
                const bool was_on = tp.mods[static_cast<std::size_t>(presence)].want_on;
                page_click(tp, tl, sw.x + sw.w / 2, sw.y + sw.h / 2, false, env, now);
                check(shown && tp.mode == kList && tp.mod == presence &&
                          tp.mods[static_cast<std::size_t>(presence)].want_on != was_on,
                      "a click on a switch beside the settings: back to the list, that mod turned on or off");
                set_on(tp, presence, was_on);
            }
            tp.mod = presence;
            tl = tab_draw(tp);
            check(!has_rows(tp.mods[static_cast<std::size_t>(tp.mod)]) && settings_ink.a < 0.5f && info_ink.r < 0.5f &&
                      fill_of(tl.settings_tab) < 0.1f,
                  "a mod without settings: its Settings tab is greyed out (Info shown)");
            page_hover(tp, tl, sx, sy);
            tl = tab_draw(tp);
            check(settings_ink.a < 0.5f && fill_of(tl.settings_tab) < 0.1f, "and stays grey under the mouse");
            page_click(tp, tl, sx, sy, false, env, now);
            check(tp.mode == kList && tp.status == "It has no settings file the page can find.",
                  "a click on a greyed-out tab: why, and the info stays");
        }
        // The hints name what is used now: the pad's buttons or the keyboard's.
        TestText gdi;
        TestCanvas canvas(1920, 1080);
        std::vector<std::string> drawn;
        Painter rec = test_painter(canvas, gdi, false);
        const auto plain_text = rec.text;
        rec.text = [&drawn, plain_text](double x, double y, const std::string& s, float size, int32_t weight, Rgba c) {
            drawn.push_back(s);
            plain_text(x, y, s, size, weight, c);
        };
        const auto has = [&drawn](const char* s) { return std::find(drawn.begin(), drawn.end(), s) != drawn.end(); };
        const auto has_alt = [](const PageLayout& L) {
            return std::any_of(L.hint_boxes.begin(), L.hint_boxes.end(), [](const auto& h) { return h.second == kAlt; });
        };
        Page dp = fresh_page(env);
        dp.mod = mod_index(dp, "VI-Presence");
        dp.pad = false;
        PageLayout L = draw_page(rec, 1920, 1080, dp, now);
        check(has("Space") && has("Backspace") && !has("X") && !has("Y") && !has("B") && !has("GitHub") && !has_alt(L) &&
                  L.link.w > 0,
              "the keyboard and the mouse: Space and Backspace named, no GitHub button (its link is a click)");
        drawn.clear();
        dp.pad = true;
        L = draw_page(rec, 1920, 1080, dp, now);
        check(has("X") && has("Y") && has("GitHub") && has("B") && !has("Space") && !has("Backspace") && has_alt(L),
              "the pad: X, Y for GitHub and B named, none of the keyboard's");
        drawn.clear();
        dp.mod = mod_index(dp, "Toasts");
        L = draw_page(rec, 1920, 1080, dp, now);
        check(has("A") && !has("Enter") && has("A opens its settings."), "the pad on a mod with settings: A opens them");
        drawn.clear();
        dp.pad = false;
        L = draw_page(rec, 1920, 1080, dp, now);
        check(has("Enter") && !has("A") && has("Enter or a click opens its settings."),
              "the keyboard on a mod with settings: Enter or a click opens them");
        QuitPopup q;
        q.stage = kQuitAsk;
        q.since = 90.0;
        q.back_key = "Backspace";
        q.menu_key = "Esc";
        drawn.clear();
        q.pad = true;
        draw_quit(rec, 1920, 1080, q, 100.0);
        check(has("A") && has("B") && !has("Enter") && !has("Backspace"), "Save & Quit on the pad: A and B");
        drawn.clear();
        q.pad = false;
        draw_quit(rec, 1920, 1080, q, 100.0);
        check(has("Enter") && has("Backspace") && !has("A") && !has("B"), "Save & Quit on the keyboard: Enter and Backspace");
    }

    // --- drawing ---
    build_fixture();
    if (!pictures.empty()) {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        ComPtr<IWICImagingFactory> factory;
        CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
        TestText gdi;
        Env draw_env = env;
        draw_env.turned = std::make_shared<std::vector<std::wstring>>();
        Page base = fresh_page(draw_env);
        const auto paint_one = [&](Page& pg, int w, int h, const std::wstring& name, bool backdrop) {
            TestCanvas canvas(w, h);
            const PageLayout L = draw_page(test_painter(canvas, gdi, backdrop), static_cast<float>(w),
                                           static_cast<float>(h), pg, 100.0);
            bool covered = true;
            for (std::size_t i = 0; i < canvas.rgba.size() && covered; i += 4)
                covered = !(canvas.rgba[i] == 20 && canvas.rgba[i + 1] == 160 && canvas.rgba[i + 2] == 60);
            check(covered, "the page hides the pause menu");
            const Box screen{0, 0, static_cast<double>(w), static_cast<double>(h)};
            bool in = inside(L.panel, screen) && inside(L.list, screen) && inside(L.hints, screen) &&
                      inside(L.notice, screen) && (L.window.w == 0.0 || inside(L.window, screen));
            for (const Box& b : L.rows)
                in = in && inside(b, L.window);
            for (const Box& b : L.buttons)
                in = in && inside(b, L.window);
            for (std::size_t i = 0; i < L.switches.size(); ++i)
                in = in && inside(L.switches[i], L.mod_rows[i]);
            check(in, "the page's parts are where they belong");
            check(!overlap(L.list, L.panel) && !overlap(L.hints, L.panel) && !overlap(L.notice, L.list) &&
                      !overlap(L.notice, L.hints) && (L.info.h == 0.0 || !overlap(L.info, L.hints)),
                  "the list, the panel, the notice and the hints apart");
            bool rows_fit = true;
            for (const Box& b : L.rows)
                rows_fit = rows_fit && (L.info.h == 0.0 || b.y + b.h <= L.info.y + 1.0);
            for (const Box& b : L.buttons)
                rows_fit = rows_fit && (L.info.h == 0.0 || L.window.w == 0.0 || !overlap(b, L.info));
            check(rows_fit, "the settings end above the status lines, the buttons apart from them");
            check((L.mod_bar.track.w == 0.0 ||
                   (inside(L.mod_bar.grab, screen) && inside(L.mod_bar.thumb, L.mod_bar.track) &&
                    !overlap(L.mod_bar.grab, L.list) && !overlap(L.mod_bar.grab, L.panel))) &&
                      (L.row_bar.track.w == 0.0 ||
                       (inside(L.row_bar.grab, L.window) && inside(L.row_bar.thumb, L.row_bar.track) &&
                        (L.rows.empty() || !overlap(L.row_bar.grab, L.rows[0])))),
                  "the scrollbars beside their lists, their thumbs on them");
            check(save_png(factory.Get(), pictures + L"\\" + name + L".png", canvas.rgba, static_cast<UINT>(w),
                           static_cast<UINT>(h)),
                  "page painted");
        };
        const struct {
            int w, h;
            const wchar_t* name;
        } sizes[] = {{1920, 1080, L"1080p"}, {2560, 1440, L"1440p"}, {1280, 720, L"720p"},
                     {2560, 1080, L"ultrawide"}, {1440, 1080, L"4x3"}};
        for (const auto& size : sizes) {
            Page list = base;
            list.mod = mod_index(list, "Toasts");
            paint_one(list, size.w, size.h, std::wstring(L"list_") + size.name, true);
        }
        {
            Page pad_list = base;
            pad_list.mod = mod_index(pad_list, "VI-Presence");
            pad_list.pad = true;
            paint_one(pad_list, 1920, 1080, L"list_pad", true);
            // The tabs: Settings brighter under the mouse; greyed out for a
            // mod without settings; Info brighter under the mouse while the
            // settings are shown.
            Page tab_lit = base;
            tab_lit.mod = mod_index(tab_lit, "Weather");
            tab_lit.tab_hover = kTabSettings;
            paint_one(tab_lit, 1920, 1080, L"tab_lit", true);
            Page tab_grey = base;
            tab_grey.mod = mod_index(tab_grey, "VI-Presence");
            tab_grey.tab_hover = kTabSettings;
            paint_one(tab_grey, 1920, 1080, L"tab_grey", true);
            Page info_lit = base;
            info_lit.mod = mod_index(info_lit, "Weather");
            open_window(info_lit);
            info_lit.tab_hover = kTabInfo;
            paint_one(info_lit, 1920, 1080, L"tab_info_lit", true);
            // VODKA's settings (F10) open: the page around them, darkened
            // (drawn here as VISE does it: in bands, VODKA's panel then over
            // the hole, a dark stand-in for it).
            for (const auto& size : {std::make_pair(1920, 1080), std::make_pair(2560, 1440)}) {
                TestCanvas canvas(size.first, size.second);
                const float W = static_cast<float>(size.first), H = static_cast<float>(size.second);
                const Painter paint = test_painter(canvas, gdi, true);
                const Box hole = vodka_settings_box(W, H, 100);
                Page around = base;
                around.mod = mod_index(around, "Toasts");
                draw_page(paint, W, H, around, 100.0);
                for (int y = static_cast<int>(hole.y); y < static_cast<int>(hole.y + hole.h); ++y)
                    for (int x = static_cast<int>(hole.x); x < static_cast<int>(hole.x + hole.w); ++x) {
                        uint8_t* q = &canvas.rgba[(static_cast<std::size_t>(y) * size.first + x) * 4u];
                        q[0] = 24, q[1] = 26, q[2] = 32;
                    }
                for (const Box& band : bands_around(hole, W, H))
                    paint.fill(band, {0.0f, 0.0f, 0.0f, kAroundDim}, 0.0f);
                check(save_png(factory.Get(),
                               pictures + L"\\f10_around_" + std::to_wstring(size.second) + L"p.png", canvas.rgba,
                               static_cast<UINT>(size.first), static_cast<UINT>(size.second)),
                      "the page around VODKA's settings painted");
            }
            std::vector<uint8_t> icon = race_icon(128);
            check(save_png(factory.Get(), pictures + L"\\race_icon.png", icon, 128, 128), "Call for a Race's icon painted");
        }
        {
            Page changed_list = base;
            changed_list.mod = mod_index(changed_list, "Living");
            set_on(changed_list, changed_list.mod, false);
            changed_list.mod = mod_index(changed_list, "Parked");
            set_on(changed_list, changed_list.mod, true);
            changed_list.mod = mod_index(changed_list, "VI-Presence");
            changed_list.status.clear();
            paint_one(changed_list, 1920, 1080, L"list_changed", true);
            changed_list.mod = mod_index(changed_list, "Living");
            set_on(changed_list, changed_list.mod, true);
            set_on(changed_list, changed_list.mod, false);
            paint_one(changed_list, 1920, 1080, L"list_turned_off", true);
        }
        const auto window = [&](const char* mod, const wchar_t* row) {
            Page p = base;
            p.mod = mod_index(p, mod);
            open_window(p);
            p.row = row_index(p.mods[static_cast<std::size_t>(p.mod)], row);
            return p;
        };
        Page toasts = window("Toasts", L"theme");
        paint_one(toasts, 1920, 1080, L"window_toasts_choice", true);
        Page scale = window("Toasts", L"scale");
        paint_one(scale, 1920, 1080, L"window_toasts_number", true);
        Page weather = window("Weather", L"key_storm");
        paint_one(weather, 1920, 1080, L"window_weather_keys", true);
        Page waiting = window("Weather", L"key_next_weather");
        waiting.capture = true;
        say(waiting, "Press a key for Next weather key. B or Backspace cancels.", kPlain);
        paint_one(waiting, 1920, 1080, L"window_capture", true);
        Page editor = window("Editor", L"stock");
        paint_one(editor, 1920, 1080, L"window_editor_scrolled", true);
        check(editor.row_top > 0, "a long list of settings scrolls to the highlight");
        Page pw_keys = window("Phone Wallpaper", L"move_left_key");
        say(pw_keys, "Move left is now H. The game also uses H for Headlights under VODKA.", kGood);
        paint_one(pw_keys, 2560, 1440, L"window_pw_1440p", true);
        {
            // PhoneWallpaper 1.6.0's window: the zoom keys have none by default.
            write_file(user + L"\\PhoneWallpaper\\modsettings.ini", kWallpaperSpace);
            write_file(user + L"\\PhoneWallpaper\\PhoneWallpaper.ini", kWallpaperSpaceKeys);
            Page pw16 = fresh_page(draw_env);
            check(open_mod(pw16, "Phone Wallpaper"), "Phone Wallpaper 1.6.0's window, to draw");
            ModRow& m16 = pw16.mods[static_cast<std::size_t>(pw16.mod)];
            pw16.row = row_index(m16, L"zoom_out_key");
            say(pw16, "Zoom out is back to its default: no key.", kGood);
            paint_one(pw16, 1920, 1080, L"window_pw16_zoom_none", true);
            build_fixture();
        }
        Page pw_buttons = window("Phone Wallpaper", L"camera");
        pw_buttons.on_buttons = true;
        say(pw_buttons, "Keep the changes? Ok keeps them, Cancel drops them.", kPlain);
        paint_one(pw_buttons, 1920, 1080, L"window_buttons", true);
        Page refused = window("Phone Wallpaper", L"move_left_key");
        refused.capture = true;
        say(refused, "Enter is the game's A button under VODKA. Pick another key.", kWarn);
        paint_one(refused, 1280, 720, L"window_refused_720p", true);
        for (const std::wstring& f : {st_runner, st_runner + L"\\plugins", st_runner + L"\\scripts",
                                      st_runner + L"\\scripts\\.data"})
            CreateDirectoryW(f.c_str(), nullptr);
        write_file(st_runner + L"\\plugins\\vise-luau.asi", "MZ");
        write_file(st_runner + L"\\scripts\\street_scene.luau", "-- race");
        write_file(st_json, street_kept);
        const std::vector<ModRow> street_found = find_mods(st_at, st_env);
        check(street_found.size() == 1, "Street Scene for the pictures");
        Page street = base;
        street.mod = mod_index(street, "Street Scene");
        if (!street_found.empty())
            street.mods[static_cast<std::size_t>(street.mod)] = street_found[0];
        paint_one(street, 1920, 1080, L"street_list", true);
        open_window(street);
        street.row = row_index(street.mods[static_cast<std::size_t>(street.mod)], L"call");
        paint_one(street, 1920, 1080, L"window_street_call", true);
        Page leave = base;
        leave.mod = mod_index(leave, "Living");
        set_on(leave, leave.mod, false);
        open_mod(leave, "Toasts");
        page_act(leave, kRight, draw_env, now);
        keep_window(leave);
        leave.mode = kList;
        page_act(leave, kBack, draw_env, now);
        for (int b = 0; b < 3; ++b) {
            leave.button = b;
            paint_one(leave, 1920, 1080, std::wstring(L"leave_") + (b == 0 ? L"ok" : b == 1 ? L"restart" : L"cancel"), true);
        }
        leave.button = kLeaveRestart;
        paint_one(leave, 1280, 720, L"leave_restart_720p", true);
        Page off = base;
        off.mod = mod_index(off, "Refused");
        paint_one(off, 1920, 1080, L"refused_plugin", true);
        Page plain = toasts;
        paint_one(plain, 1920, 1080, L"plain_backdrop", false);
        Page none;
        none.root = user;
        paint_one(none, 1920, 1080, L"empty", true);
        Page many = base;
        for (int i = 0; i < 8; ++i) {
            ModRow m = base.mods[static_cast<std::size_t>(mod_index(base, "Weather"))];
            m.name = "Mod number " + std::to_string(i + 1);
            many.mods.push_back(m);
        }
        sort_mods(many.mods);
        many.mod = static_cast<int>(many.mods.size()) - 1;
        paint_one(many, 1920, 1080, L"many_mods", true);
        check(many.mod_top > 0, "a long list of mods scrolls to the highlight");
        many.mod = 0;
        paint_one(many, 1920, 1080, L"many_mods_top", true);
        {
            TestCanvas scratch(1920, 1080);
            const PageLayout ml = draw_page(test_painter(scratch, gdi, true), 1920, 1080, many, 100.0);
            page_wheel(many, ml, -3, true, ml.mod_rows[2].x + 40, ml.mod_rows[2].y + 10);
        }
        many.bar_hover = kModBar;
        paint_one(many, 1920, 1080, L"many_mods_wheel_hover", true);
        many.drag = kModBar;
        paint_one(many, 2560, 1440, L"many_mods_dragged_1440p", true);
        many.drag = kNoBar;
        many.bar_hover = kNoBar;
        Page long_window = window("Editor", L"stock");
        long_window.bar_hover = kRowBar;
        paint_one(long_window, 1280, 720, L"window_editor_bar_720p", true);
        // Save & Quit's popup over the pause menu, and its notes over the game (3.2.0).
        {
            const auto paint_quit = [&](const QuitPopup& q, int w, int h, const std::wstring& name, double now) {
                TestCanvas canvas(w, h);
                const QuitLayout L =
                    draw_quit(test_painter(canvas, gdi, false), static_cast<float>(w), static_cast<float>(h), q, now);
                const Box screen{0, 0, static_cast<double>(w), static_cast<double>(h)};
                bool in = L.window.w > 0.0 && inside(L.window, screen);
                for (const Box& b : L.buttons)
                    in = in && inside(b, L.window);
                for (const auto& hb : L.hint_boxes)
                    in = in && inside(hb.first, L.window);
                bool apart = true;
                for (const Box& b : L.buttons) {
                    for (const auto& hb : L.hint_boxes)
                        apart = apart && !overlap(b, hb.first);
                }
                for (std::size_t i = 1; i < L.hint_boxes.size(); ++i)
                    apart = apart && L.hint_boxes[i - 1].first.x + L.hint_boxes[i - 1].first.w <= L.hint_boxes[i].first.x + 1.0;
                check(in, ("Save & Quit: the parts of " + utf8(name) + " where they belong").c_str());
                check(apart, ("Save & Quit: the buttons and hints of " + utf8(name) + " apart").c_str());
                check(save_png(factory.Get(), pictures + L"\\" + name + L".png", canvas.rgba, static_cast<UINT>(w),
                               static_cast<UINT>(h)),
                      ("Save & Quit: " + utf8(name) + " painted").c_str());
                return L;
            };
            QuitPopup ask;
            ask.stage = kQuitAsk;
            ask.since = 90.0;
            const QuitLayout al = paint_quit(ask, 1920, 1080, L"quit_ask", 100.0);
            check(al.buttons.size() == 2 && al.hint_boxes.size() == 3, "Save & Quit: the question has two buttons, three hints");
            ask.button = 1;
            paint_quit(ask, 2560, 1080, L"quit_ask_cancel_ultrawide", 100.0);
            ask.button = 0;
            // The mouse on it: over Cancel, a click on Save & Quit, the right button, a hint.
            if (al.buttons.size() == 2 && al.hint_boxes.size() == 3) {
                QuitPopup m = ask;
                quit_hover(m, al, al.buttons[1].x + 10, al.buttons[1].y + 10);
                check(m.button == 1, "Save & Quit: the mouse over Cancel highlights it");
                check(quit_click(m, al, al.buttons[0].x + 10, al.buttons[0].y + 10, false) == kQuitGoSave && m.button == 0,
                      "Save & Quit: a click on Save & Quit saves and quits");
                check(quit_click(m, al, 5, 5, true) == kQuitGoBack, "Save & Quit: the right button is B");
                check(quit_click(m, al, al.hint_boxes[2].first.x + 4, al.hint_boxes[2].first.y + 4, false) == kQuitGoBack,
                      "Save & Quit: a click on the Back hint goes back");
                check(quit_click(m, al, 5, 5, false) == kQuitStay, "Save & Quit: a click beside it does nothing");
            }
            SaveCheck fight;
            fight.have = fight.player = true;
            fight.fighting = 2;
            QuitPopup no = ask;
            no.stage = kQuitRefused;
            no.refusal = *save_refusal(fight);
            const QuitLayout nl2 = paint_quit(no, 1920, 1080, L"quit_cant_save_fight", 100.0);
            check(nl2.buttons.size() == 2 && nl2.hint_boxes.size() == 3,
                  "Save & Quit: can't save: Ok and Quit anyway, three hints");
            if (nl2.buttons.size() == 2) {
                QuitPopup m = no;
                quit_hover(m, nl2, nl2.buttons[1].x + 10, nl2.buttons[1].y + 10);
                check(m.button == 1, "Save & Quit: the mouse over Quit anyway highlights it");
                check(quit_click(m, nl2, nl2.buttons[1].x + 10, nl2.buttons[1].y + 10, false) == kQuitGoQuit,
                      "Save & Quit: a click on Quit anyway quits without saving");
                check(quit_click(m, nl2, nl2.buttons[0].x + 10, nl2.buttons[0].y + 10, false) == kQuitGoBack &&
                          m.button == 0,
                      "Save & Quit: a click on Ok goes back");
            }
            no.button = 1;
            paint_quit(no, 1920, 1080, L"quit_cant_save_quit_anyway", 100.0);
            paint_quit(no, 1280, 720, L"quit_cant_save_quit_anyway_720p", 100.0);
            no.button = 0;
            SaveCheck police = fight;
            police.fighting = 0;
            police.wanted = 3;
            no.refusal = *save_refusal(police);
            paint_quit(no, 2560, 1440, L"quit_cant_save_police_1440p", 100.0);
            SaveCheck mission = fight;
            mission.fighting = 0;
            mission.mission = true;
            no.refusal = *save_refusal(mission);
            paint_quit(no, 1280, 720, L"quit_cant_save_mission_720p", 100.0);
            QuitPopup going = ask;
            going.stage = kQuitResuming;
            going.since = 99.5;
            paint_quit(going, 1920, 1080, L"quit_closing_menu", 100.0);
            going.since = 90.0;
            paint_quit(going, 1440, 1080, L"quit_closing_menu_late_4x3", 100.0);
            QuitPopup again = ask;
            again.tried = true;
            again.tried_why = "The save didn't reach the disk in time.";
            again.button = 1;
            const QuitLayout tl = paint_quit(again, 1920, 1080, L"quit_ask_after_a_failed_try", 100.0);
            check(tl.buttons.size() == 3 && tl.hint_boxes.size() == 3,
                  "Save & Quit: after a try that didn't save: three buttons, three hints");
            paint_quit(again, 1280, 720, L"quit_ask_after_a_failed_try_720p", 100.0);
            paint_quit(again, 2560, 1080, L"quit_ask_after_a_failed_try_ultrawide", 100.0);
            QuitPopup quitting = ask;
            quitting.stage = kQuitQuitting;
            quitting.since = 99.0;
            const QuitLayout ql = paint_quit(quitting, 1920, 1080, L"quit_anyway_closing", 100.0);
            check(ql.buttons.empty() && ql.hint_boxes.empty(), "Save & Quit: closing the game: no buttons, no hints");
            quitting.close_failed = true;
            const QuitLayout qf = paint_quit(quitting, 2560, 1440, L"quit_anyway_didnt_close_1440p", 100.0);
            check(qf.buttons.size() == 1 && qf.hint_boxes.size() == 2, "Save & Quit: the game didn't close: Ok, two hints");
            QuitPopup saving = ask;
            saving.stage = kQuitSaving;
            saving.since = 99.0;
            const QuitLayout sl = paint_quit(saving, 1920, 1080, L"quit_note_saving", 100.0);
            check(sl.buttons.empty() && sl.hint_boxes.empty() && sl.window.y < 1080 * 0.25,
                  "Save & Quit: the saving note, at the top, no buttons");
            QuitPopup saved = saving;
            saved.stage = kQuitClosing;
            paint_quit(saved, 1920, 1080, L"quit_note_saved", 100.0);
            QuitPopup failed = saving;
            failed.stage = kQuitFailed;
            failed.refusal = *save_refusal(fight);
            paint_quit(failed, 1920, 1080, L"quit_note_couldnt_save", 100.0);
            failed.refusal = {"The save didn't reach the disk in time.", "Try again in a moment."};
            paint_quit(failed, 1280, 720, L"quit_note_not_in_time_720p", 100.0);
        }
        factory.Reset();
        CoUninitialize();
    }
    // --- from the start menu (3.4.0) ---
    build_fixture();
    {
        Env se = env;
        se.turned = std::make_shared<std::vector<std::wstring>>();
        se.backed_up = std::make_shared<std::vector<std::wstring>>();
        se.controls = read_controls("A = Shift, Enter\r\nB = R, Backspace\r\nX = Space, X\r\nY = F\r\nMenu = Esc\r\n");
        int start_emits = 0;
        se.emit = [&start_emits](const std::string&, const std::string&) { ++start_emits; };
        const auto open_start = [&](StartMenuPage& s) {
            at.turned.clear();
            start_page_open(s, find_mods(at, se), user, se, false);
        };
        const auto key = [&](StartMenuPage& s, uint32_t vk, int held = 0, bool repeat = false) {
            return start_input(s, kStartKeyDown, static_cast<int>(vk), held, repeat ? 1 : 0, now);
        };
        const auto key_up = [&](StartMenuPage& s, uint32_t vk) { return start_input(s, kStartKeyUp, static_cast<int>(vk), 0, 0, now); };
        {
            StartMenuPage s;
            open_start(s);
            const auto act_of = [&s](uint32_t vk) {
                for (const auto& k : s.keys)
                    if (k.first == vk)
                        return static_cast<int>(k.second);
                return -1;
            };
            check(s.page.start && s.page.mode == kList && !s.page.mods.empty() && start_state(s) == 0,
                  "3.4.0: the start menu's page opens on the list");
            check(act_of(VK_ESCAPE) == kBack && act_of(VK_BACK) == kBack && act_of(VK_RETURN) == kAccept &&
                      std::none_of(s.keys.begin(), s.keys.end(), [](const auto& k) { return k.second == kClose; }) &&
                      s.page.back_key == "Esc",
                  "3.4.0: from the start menu, Menu (Esc) is Back: no key closes the page at once, and Esc is named for Back");
            check(key(s, VK_RETURN, 0, true) == 0 && s.page.mode == kList,
                  "3.4.0: Enter held as the page opened (it picked the row) does nothing until let go");
            check(key(s, VK_DOWN) == 1 && s.page.mod == 1 && key(s, VK_DOWN, 0, true) == 1 && s.page.mod == 2,
                  "3.4.0: Down moves the highlight, and repeats while held");
            check(key(s, VK_DOWN, VISE_KEY_MOD_ALT) == 0 && s.page.mod == 2 && key(s, 'Q') == 0 && s.page.mod == 2,
                  "3.4.0: Alt with a key (Alt+F4 is Start Menu's) and keys of nothing do nothing");
            key_up(s, VK_RETURN);
            s.page.mod = mod_index(s.page, "Phone Wallpaper");
            check(key(s, VK_RETURN) == 1 && s.page.mode == kWindow, "3.4.0: Enter shows the mod's settings");
            const ModRow& pw = s.page.mods[static_cast<std::size_t>(s.page.mod)];
            int key_row = -1;
            for (std::size_t r = 0; r < pw.rows.size() && key_row < 0; ++r)
                if (pw.rows[r].kind == Row::kKey)
                    key_row = static_cast<int>(r);
            s.page.row = key_row;
            key_up(s, VK_RETURN);
            const std::string key_before = key_row >= 0 ? shown(pw.rows[static_cast<std::size_t>(key_row)], s.page.layouts) : "";
            check(key_row >= 0 && key(s, VK_RETURN) == 1 && s.page.capture, "3.4.0: Enter on a key waits for the new key");
            check(key(s, VK_ESCAPE) == 1 && !s.page.capture && s.page.mode == kWindow && start_state(s) == 0 &&
                      shown(s.page.mods[static_cast<std::size_t>(s.page.mod)].rows[static_cast<std::size_t>(key_row)],
                            s.page.layouts) == key_before,
                  "3.4.0: Esc while waiting for a key cancels it: the key as it was, the settings still shown");
            key_up(s, VK_RETURN);
            key_up(s, VK_ESCAPE);
            check(key(s, VK_ESCAPE) == 1 && s.page.mode == kList && start_state(s) == 0,
                  "3.4.0: Esc in a mod's settings goes back to the list");
            key_up(s, VK_ESCAPE);
            check(key(s, VK_ESCAPE) == 1 && s.page.close && start_state(s) == 1,
                  "3.4.0: Esc with nothing changed: back to the start menu, no question");
            check(key(s, VK_DOWN) == 0, "3.4.0: a closed page takes nothing");
        }
        // The way out: Ok, Save & Restart, Cancel, and Start Menu letting go.
        const int restarts_before = restarts;
        {
            StartMenuPage s;
            open_start(s);
            s.page.mod = mod_index(s.page, "Toasts");
            check(key(s, VK_SPACE) == 1 && !s.page.mods[static_cast<std::size_t>(s.page.mod)].want_on,
                  "3.4.0: Space turns a mod off");
            key_up(s, VK_SPACE);
            check(key(s, VK_ESCAPE) == 1 && s.page.mode == kLeave && s.page.button == kLeaveOk && start_state(s) == 0,
                  "3.4.0: Esc with a change asks first, Ok lit");
            key_up(s, VK_ESCAPE);
            check(key(s, VK_RETURN) == 1 && start_state(s) == 1 && path_exists(user + L"\\Toasts.dll.disabled") &&
                      restarts == restarts_before,
                  "3.4.0: Ok saves and goes back to the start menu (the mod turned off), no restart");
        }
        {
            StartMenuPage s;
            open_start(s);
            s.page.mod = mod_index(s.page, "Toasts");
            key(s, VK_SPACE);
            key_up(s, VK_SPACE);
            key(s, VK_ESCAPE);
            key_up(s, VK_ESCAPE);
            restart_error = "no helper";
            check(key(s, VK_RIGHT) == 1 && s.page.button == kLeaveRestart && key(s, VK_RETURN) == 1 &&
                      start_state(s) == 0 && s.page.mode == kList && restarts == restarts_before + 1 &&
                      s.page.status == "Saved. The game couldn't restart (no helper): restart it yourself." &&
                      path_exists(user + L"\\Toasts.dll"),
                  "3.4.0: Save & Restart where the helper couldn't start: saved, the page stays and says so");
            restart_error.clear();
            key_up(s, VK_RETURN);
            key(s, VK_SPACE);
            key_up(s, VK_SPACE);
            key(s, VK_ESCAPE);
            key_up(s, VK_ESCAPE);
            key(s, VK_RIGHT);
            check(key(s, VK_RETURN) == 1 && start_state(s) == 2 && restarts == restarts_before + 2 &&
                      path_exists(user + L"\\Toasts.dll.disabled"),
                  "3.4.0: Save & Restart: saved, the helper started, the page says 2 (Start Menu closes the game)");
        }
        {
            StartMenuPage s;
            open_start(s);
            s.page.mod = mod_index(s.page, "Toasts");
            key(s, VK_SPACE);
            key_up(s, VK_SPACE);
            key(s, VK_ESCAPE);
            key_up(s, VK_ESCAPE);
            key(s, VK_RIGHT);
            key_up(s, VK_RIGHT);
            key(s, VK_RIGHT);
            check(s.page.button == kLeaveCancel && key(s, VK_RETURN) == 1 && start_state(s) == 1 &&
                      path_exists(user + L"\\Toasts.dll.disabled") && !path_exists(user + L"\\Toasts.dll"),
                  "3.4.0: Cancel: nothing saved, nothing moved, back to the start menu");
        }
        {
            StartMenuPage s;
            open_start(s);
            s.page.mod = mod_index(s.page, "Toasts");
            key(s, VK_SPACE);
            const bool changed = any_changes(s.page);
            start_drop(s);
            check(changed && s.page.close && start_state(s) == 1 && !any_changes(s.page) &&
                      path_exists(user + L"\\Toasts.dll.disabled"),
                  "3.4.0: Start Menu letting go of the page drops what changed, as Cancel");
            check(start_emits == 0, "3.4.0: no events to scripts from the start menu");
        }
        // The pad.
        {
            StartMenuPage s;
            open_start(s);
            const auto pad = [&](int buttons, double at_time, int lx = 0, int ly = 0) {
                return start_input(s, kStartPad, buttons, lx, ly, at_time);
            };
            pad(XINPUT_GAMEPAD_A, 10.0);
            check(s.page.pad && s.page.mode == kList && s.page.mod == 0,
                  "3.4.0: A held as the page opened makes the pad what is used, and does nothing until let go");
            pad(0, 10.1);
            check(pad(XINPUT_GAMEPAD_DPAD_DOWN, 10.2) == 1 && s.page.mod == 1, "3.4.0: the pad's Down moves the highlight");
            pad(XINPUT_GAMEPAD_DPAD_DOWN, 10.5);
            const int held_one = s.page.mod;
            pad(XINPUT_GAMEPAD_DPAD_DOWN, 10.61);
            const int held_two = s.page.mod;
            pad(XINPUT_GAMEPAD_DPAD_DOWN, 10.65);
            const int held_three = s.page.mod;
            pad(XINPUT_GAMEPAD_DPAD_DOWN, 10.71);
            check(held_one == 1 && held_two == 2 && held_three == 2 && s.page.mod == 3,
                  "3.4.0: held, it repeats after 0.4 s, then every 0.09 s");
            pad(0, 10.8);
            check(pad(0, 10.9, 0, -30000) == 1 && s.page.mod == 4, "3.4.0: the left stick tilted down is Down");
            pad(0, 11.0);
            key(s, VK_UP);
            check(!s.page.pad && s.page.mod == 3, "3.4.0: a key makes the keyboard what is used");
            pad(XINPUT_GAMEPAD_START, 11.1);
            check(s.page.pad && start_state(s) == 1, "3.4.0: Start (Menu) is Back: nothing changed, the page closes");
        }
        // The mouse, and the picture.
        {
            StartMenuPage s;
            open_start(s);
            const int w = 1920, h = 1080, stride = w * 4 + 32;
            std::vector<uint8_t> pic(static_cast<std::size_t>(stride) * h, 0x5a);
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x) {
                    uint8_t* p = &pic[static_cast<std::size_t>(y) * stride + static_cast<std::size_t>(x) * 4u];
                    p[0] = 40;
                    p[1] = 30;
                    p[2] = 90;
                    p[3] = 255;
                }
            const std::vector<uint8_t> clean = pic;
            check(start_draw(s, pic.data(), w, h, stride, now) && !s.layout.mod_rows.empty(),
                  "3.4.0: the page draws into Start Menu's picture");
            bool padding = true;
            for (int y = 0; y < h && padding; ++y)
                for (int i = w * 4; i < stride; ++i)
                    padding = padding && pic[static_cast<std::size_t>(y) * stride + static_cast<std::size_t>(i)] == 0x5a;
            const auto at_px = [&](const std::vector<uint8_t>& v, int x, int y) {
                return &v[static_cast<std::size_t>(y) * stride + static_cast<std::size_t>(x) * 4u];
            };
            const int gap_x = static_cast<int>((s.layout.list.x + s.layout.list.w + s.layout.panel.x) / 2.0) + 30;
            check(padding && std::memcmp(at_px(pic, gap_x, 640), at_px(clean, gap_x, 640), 4) == 0 &&
                      std::memcmp(at_px(pic, w / 2, 20), at_px(clean, w / 2, 20), 4) == 0,
                  "3.4.0: the start menu's look leaves its picture where the page has nothing (no backdrop; the top "
                  "middle free for its card), and the rows' ends past the width alone");
            // 3.5.0: its parts in dark boxes (the list's, the details', the
            // boxes under them), the title, the gaps and the hints on the
            // picture; the hints in Start Menu's grey, nothing whiter.
            {
                const auto darker = [&](int x, int y) { return at_px(pic, x, y)[2] + 30 < at_px(clean, x, y)[2]; };
                const Box& hb = s.layout.hints;
                bool grey = hb.w > 0.0, inked = false;
                for (int y = static_cast<int>(hb.y); y < static_cast<int>(hb.y + hb.h); ++y)
                    for (int x = static_cast<int>(hb.x); x < static_cast<int>(hb.x + hb.w); ++x) {
                        const uint8_t* p = at_px(pic, x, y);
                        grey = grey && p[2] <= 142 && p[1] <= 136 && p[0] <= 150;
                        inked = inked || p[2] >= 110;
                    }
                // (48, 48): where a box behind the title would be, left of
                // its first letter; (100, 158): the list's box's top line;
                // y 820: between the boxes above and the boxes under them.
                const uint8_t* top = at_px(pic, 100, 158);
                const bool coral = std::abs(top[2] - 245) <= 2 && std::abs(top[1] - 126) <= 2 && std::abs(top[0] - 86) <= 2;
                check(!darker(48, 48) && darker(25, 500) && darker(1140, 500) && darker(1890, 790) && !darker(1083, 500) &&
                          !darker(100, 820) && !darker(1880, 820) && coral &&
                          !darker(static_cast<int>(hb.x) - 10, static_cast<int>(hb.y + hb.h / 2)) &&
                          std::abs(hb.x + hb.w - 1880) < 0.5 && std::abs(hb.h - 28) < 0.5 && grey && inked,
                      "3.5.0: the start menu's look (the user's pick, D lined up): the title on the picture; plum "
                      "boxes behind the list and the details, a coral line along their tops, apart from the boxes "
                      "under them; the hints as Start Menu's (28 high, in its grey, on the picture with no box, "
                      "ending 40 in from the right)");
                // No "4 / 13" in the start menu's look: with more mods than
                // fit, the restart notice keeps its place under the list.
                {
                    StartMenuPage many;
                    open_start(many);
                    while (!many.page.mods.empty() && many.page.mods.size() < 12)
                        many.page.mods.push_back(many.page.mods.front());
                    std::vector<uint8_t> drawn = clean;
                    check(start_draw(many, drawn.data(), w, h, stride, now) &&
                              many.layout.mod_bar.count > many.layout.mod_bar.room && many.layout.mod_bar.room > 0 &&
                              std::abs(many.layout.notice.y - 828) < 0.5,
                          "3.5.0: no \"4 / 13\" in the start menu's look: with more mods than fit, the restart notice "
                          "stays at the list's foot");
                }
                StartMenuPage q;
                open_start(q);
                q.page.hints = false;
                std::vector<uint8_t> bare = clean;
                check(start_draw(q, bare.data(), w, h, stride, now) && q.layout.hints.w == 0.0 && q.layout.hint_boxes.empty() &&
                          std::memcmp(at_px(bare, 1890, 1040), at_px(clean, 1890, 1040), 4) == 0 &&
                          std::memcmp(at_px(bare, 1500, 1032), at_px(clean, 1500, 1032), 4) == 0,
                      "3.5.0: no key hints (Open's flag 2): none drawn, no box, nothing to click");
            }
            check(!start_draw(s, pic.data(), w, h, w * 4 - 4, now) && !start_draw(s, nullptr, w, h, stride, now),
                  "3.4.0: no picture, or rows too short: not drawn");
            const Box r1 = s.layout.mod_rows[1], r2 = s.layout.mod_rows[2];
            const int x1 = static_cast<int>(r1.x + 200), y1 = static_cast<int>(r1.y + r1.h / 2);
            check(start_input(s, kStartMove, x1, y1, 0, now) == 0 && s.page.mod == 0,
                  "3.4.0: the mouse first seen moves nothing");
            check(start_input(s, kStartMove, x1 + 4, y1, 0, now) == 1 && s.page.mod == 1 && !s.page.pad,
                  "3.4.0: the mouse moved over a mod highlights it");
            check(start_input(s, kStartMove, x1 + 6, y1, 0, now) == 0, "3.4.0: a move that changes nothing: no new picture");
            const Box tab = s.layout.settings_tab;
            start_input(s, kStartMove, static_cast<int>(r2.x + 200), static_cast<int>(r2.y + r2.h / 2), 0, now);
            check(s.page.mod == 2, "3.4.0: the highlight follows the mouse");
            start_draw(s, pic.data(), w, h, stride, now);
            check(start_input(s, kStartButtonDown, static_cast<int>(r2.x + 200), static_cast<int>(r2.y + r2.h / 2), 1, now) == 1 &&
                      start_state(s) == 1,
                  "3.4.0: the right button is Back: nothing changed, the page closes");
            (void)tab;
        }
        {
            StartMenuPage s;
            open_start(s);
            s.own_backdrop = true;
            const int w = 1280, h = 720;
            std::vector<uint8_t> pic(static_cast<std::size_t>(w) * h * 4u, 0);
            check(start_draw(s, pic.data(), w, h, w * 4, now), "3.4.0: flag 1: the game's look over its own backdrop");
            bool covered = true;
            for (std::size_t i = 0; i < pic.size() && covered; i += 4)
                covered = !(pic[i] == 0 && pic[i + 1] == 0 && pic[i + 2] == 0);
            check(covered, "3.4.0: flag 1: the backdrop covers all of the picture");
        }
        if (!pictures.empty()) {
            CoInitializeEx(nullptr, COINIT_MULTITHREADED);
            ComPtr<IWICImagingFactory> factory;
            CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
            StartMenuPage s;
            open_start(s);
            const auto back = start_backdrop(factory.Get(), start_back, 1920, 1080);
            check(paint_start(factory.Get(), s, back, 1920, 1080, pictures + L"\\start_list.png"),
                  "3.4.0: the start menu's list painted");
            s.page.mod = mod_index(s.page, "Phone Wallpaper");
            key(s, VK_RETURN);
            check(paint_start(factory.Get(), s, back, 1920, 1080, pictures + L"\\start_settings.png"),
                  "3.4.0: a mod's settings painted in the start menu's look");
            key_up(s, VK_RETURN);
            key(s, VK_ESCAPE);
            key_up(s, VK_ESCAPE);
            s.page.mod = mod_index(s.page, "Toasts");
            key(s, VK_SPACE);
            key(s, VK_ESCAPE);
            check(s.page.mode == kLeave && paint_start(factory.Get(), s, back, 1920, 1080, pictures + L"\\start_leave.png"),
                  "3.4.0: the question on the way out painted in the start menu's look");
            start_drop(s);
            factory.Reset();
            CoUninitialize();
        }
    }
    // The plugin's own door for Start Menu, loaded outside VISE (as Start
    // Menu would find it, with no VISE: nothing logged).
    build_fixture();
    if (!asi.empty()) {
        const std::wstring copy = runner + L"\\plugins\\ManageMods.asi";
        const bool copied = CopyFileW(asi.c_str(), copy.c_str(), FALSE) != 0;
        const std::wstring mods_was = env_var(L"LARP_MODS_DIR");
        SetEnvironmentVariableW(L"LARP_MODS_DIR", user.c_str());
        HMODULE dll = copied ? LoadLibraryW(copy.c_str()) : nullptr;
        check(dll != nullptr, "3.4.0: the plugin loads outside VISE");
        if (dll) {
            using ApiFn = int32_t (*)();
            using OpenFn = void* (*)(int32_t, void*);
            using InputFn = int32_t (*)(void*, int32_t, int32_t, int32_t, int32_t);
            using DrawFn = int32_t (*)(void*, uint8_t*, int32_t, int32_t, int32_t);
            using StateFn = int32_t (*)(void*);
            using CloseFn = void (*)(void*);
            const auto api = reinterpret_cast<ApiFn>(GetProcAddress(dll, "ManageModsStartApi"));
            const auto open = reinterpret_cast<OpenFn>(GetProcAddress(dll, "ManageModsStartOpen"));
            const auto input = reinterpret_cast<InputFn>(GetProcAddress(dll, "ManageModsStartInput"));
            const auto draw = reinterpret_cast<DrawFn>(GetProcAddress(dll, "ManageModsStartDraw"));
            const auto state = reinterpret_cast<StateFn>(GetProcAddress(dll, "ManageModsStartState"));
            const auto close = reinterpret_cast<CloseFn>(GetProcAddress(dll, "ManageModsStartClose"));
            check(api && open && input && draw && state && close && api() == 1,
                  "3.4.0: the start menu's six functions are there, API 1");
            if (api && open && input && draw && state && close) {
                void* page = open(0, nullptr);
                check(page != nullptr && state(page) == 0, "3.4.0: Start Menu opens the page (the mods from LARP_MODS_DIR)");
                std::vector<uint8_t> pic(1280u * 720u * 4u, 40);
                const std::vector<uint8_t> clean = pic;
                check(draw(page, pic.data(), 1280, 720, 1280 * 4) == 0 && pic != clean && draw(page, nullptr, 1280, 720, 1280 * 4) == -1,
                      "3.4.0: it draws into Start Menu's picture (none: -1)");
                check(input(page, kStartKeyDown, VK_DOWN, 0, 0) == 1 && state(page) == 0,
                      "3.4.0: a key moves the highlight, the page stays open");
                check(input(page, kStartKeyDown, VK_ESCAPE, 0, 0) == 1 && state(page) == 1,
                      "3.4.0: Esc with nothing changed: back to the start menu");
                close(page);
                check(state(page) == 1 && input(page, kStartKeyDown, VK_DOWN, 0, 0) == 0 &&
                          draw(page, pic.data(), 1280, 720, 1280 * 4) == -1,
                      "3.4.0: a page let go is gone: its handle counts for nothing");
                close(page);   // twice: nothing
                void* own = open(1, nullptr);
                std::vector<uint8_t> dark(640u * 360u * 4u, 0);
                check(own != nullptr && draw(own, dark.data(), 640, 360, 640 * 4) == 0 && dark[0] + dark[1] + dark[2] > 0,
                      "3.4.0: flag 1: the game's look over its own backdrop");
                close(own);
                // 3.5.0: flag 2, no key hints: the page's foot right of its
                // middle is left to Start Menu's picture (with the hints it
                // isn't); the flag goes with flag 1 too.
                {
                    const auto foot_changed = [&](int32_t flags) {
                        void* p = open(flags, nullptr);
                        std::vector<uint8_t> foot(1280u * 720u * 4u, 40);
                        const std::vector<uint8_t> was = foot;
                        const bool drawn = p && draw(p, foot.data(), 1280, 720, 1280 * 4) == 0;
                        if (p)
                            close(p);
                        if (!drawn)
                            return -1;
                        int changed = 0;
                        for (int y = 690; y < 712; ++y)
                            for (int x = 700; x < 1268; ++x)
                                changed += std::memcmp(&foot[(static_cast<std::size_t>(y) * 1280u + x) * 4u],
                                                       &was[(static_cast<std::size_t>(y) * 1280u + x) * 4u], 4) != 0;
                        return changed;
                    };
                    const int with = foot_changed(0), without = foot_changed(2);
                    check(with > 200 && without == 0, "3.5.0: flag 2: no key hints at the page's foot (flag 0: hints)");
                    void* both = open(3, nullptr);
                    std::vector<uint8_t> dim(640u * 360u * 4u, 0);
                    check(both != nullptr && draw(both, dim.data(), 640, 360, 640 * 4) == 0,
                          "3.5.0: flags 1 and 2 together: the game's look without hints");
                    if (both)
                        close(both);
                }
                check(input(nullptr, kStartKeyDown, VK_DOWN, 0, 0) == 0 && state(nullptr) == 1, "3.4.0: no page: nothing");
            }
            FreeLibrary(dll);
        }
        SetEnvironmentVariableW(L"LARP_MODS_DIR", mods_was.empty() ? nullptr : mods_was.c_str());
        DeleteFileW(copy.c_str());
    }
    remove_folder(root);
    std::printf("%s (%d failed)\n", failures ? "FAILED" : "all passed", failures);
    return failures ? 1 : 0;
}

#endif
