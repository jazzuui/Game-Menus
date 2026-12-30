// ModSettings.asi: the pause menu's "Mod Settings" page. A VISE native plugin
// for GTA VI (1.0.2.1) running under VODKA.
//
// Adds a "Mod Settings" row to the game's pause menu, below Settings (a VISE
// pause entry: VISE copies the Settings row for it). The row is added at the
// plugin's first script tick, once the game has loaded, not when VISE loads
// the plugin (1.0.1). While a plugin row is there, VISE (0.7.0 to 0.9.0 at
// least) also copies it into any list shaped like the pause list, and a list
// the game reads while it starts has that shape: the copy doubled the dark
// pill behind the app names on the phone's home screen. The game reads the
// pause list itself each time the pause menu opens, so a row added later is
// there all the same. Without a script tick the row is added at once.
//
// Picking the row opens a page shaped like the game's Settings page: every
// mod installed, by name, on the left under INSTALLED MODS, and the
// highlighted mod's settings on the right, where each can be changed: a key
// (pick it, press the new one), one of a few values or a number (left and
// right), on or off. The page is drawn on VISE's overlay over the pause menu.
// While it is open the pause menu's own commands go to the page alone (VISE's
// on_command) and the game stays paused. B or Backspace goes back; from the
// list it closes the page, and the pause menu is as it was. The Menu button
// (Start; Esc under VODKA) is not one of those commands: the game closes its
// pause menu on it even with the page up, so it closes the page as well. The
// script tick watches the game's frame count while the page is up (it stands
// still in the pause menu) and closes the page if the game goes on behind it
// anyway.
//
// A/Enter on other screens (2.0.1). VISE remembers which of its pause rows has
// the focus and lets go of it only when the row loses it: when the game closes
// its pause menu with the row highlighted, the row keeps it, and VISE then
// gives the row each Accept that goes through the game's UI router, the
// phone's apps included (until the pause menu opens again). The script tick
// reads the frame count at every tick, and a pick while it moved within the
// last 0.3 s (the game runs: no pause menu) goes on to the game.
//
// Street Scene (2.1.0). Its settings were on the phone, in the app of its
// street_scene_settings.luau. With that script gone from the scripts folder
// they are on this page, kept where the script kept them (VISE's storage of
// it, scripts\.data\street_scene_settings.json), and they go to the race
// script, street_scene.luau, on its own events: street_race:settings at each
// change and whenever the race script asks (street_race:hello, as it loads),
// street_race:call for Call for a Race. Its rep is shown as the race script
// last sent it (street_race:rep). Scripts don't run while the pause menu is
// up, so the race script takes a change when the game goes on; the file has
// it at once. With street_scene_settings.luau still there, its app has the
// settings and the page leaves them be.
//
// Mods (2.0), looked for each time the page opens: VODKA's (the .dll and
// .asi files in the mods folder, LARP_MODS_DIR or %LOCALAPPDATA%\larp\mods,
// and in the mods folder beside vodka.exe), VISE's plugins (plugins\*.asi,
// not VISE's own) and VISE's scripts (scripts\*.luau). Whether the game has
// each loaded, and why VISE refused one (its log). A mod's settings: the
// keys its modsettings.ini lists (a folder of the mods folder named after
// it: modsettings.hpp), and every setting of its settings file, found by
// its name beside it, in a folder of its name, or in the larp folder. The
// notes above a setting say what it is: a key, one of a few values, a
// number and its range, on or off; anything else is shown, not changed. A
// change is written into that one line of the file (the rest of the file
// stays as it was, its spaces and comments too); a copy of the file from
// before the page first changed it is kept (Undo changes) under the mods
// folder's ModSettings\backups. A modsettings.ini key of a mod with live=1
// works at once, another at its next start; for any other setting the
// file's notes say when the mod reads it again.
//
// Keys: the ones modsettings.hpp lists (what a settings file can name), and
// for a mod not made for the page the names its file's notes use (PageUp,
// F11, NumPad5, 0x7A, Ctrl+Shift+A). Not VODKA's F5-F10 and [ ], VISE's
// Insert or ViceHook's Scroll Lock, nor a key a settings file has no name
// for (the arrows, Enter, Space ...: VODKA's controller keys). VODKA's key
// bindings (bindings.ini, beside the plugins folder) say which game control
// a key also is; the page says so when a key is set to one, and names
// another mod with that key. Two keys of one mod are never one key: a key
// another of the mod's keys has is swapped with it.
//
// Input: the page reads the keyboard through VISE's key callback and pads
// through XInput itself: the pause menu's commands name only Accept. The key
// that closes the page has to be let go before the pause menu takes commands
// again, so the same press does not go back in the pause menu as well.
//
// Build: build.cmd (MSVC, x64), with vise.h and modsettings.hpp.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <xinput.h>

#include <vise.h>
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
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace modsettings;

constexpr const char* kVersion = "2.1.0";
constexpr char kRowLabel[] = "Mod Settings";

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

// kClose: the Menu button (Start; Esc under VODKA). The game closes its pause
// menu on it even while the page is up, so the page closes at once too.
enum Act { kUp = 0, kDown, kLeft, kRight, kAccept, kBack, kExtra, kClose };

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
    KeyStyle style;
    // One of `choices`:
    std::vector<std::wstring> choices;
    // A number:
    bool has_min = false, has_max = false;
    double min = 0.0, max = 0.0, step = 1.0;
    int decimals = 0;
};

struct ModRow {
    std::string name;
    std::string version;
    std::string about;
    std::string state;             // "Running", "Not running: ...", "A VISE script"
    std::string why;               // why VISE didn't load it, as its log says
    bool running = true;
    std::wstring key;              // its name to match by (match_name)
    std::wstring folder;           // its folder in the mods folder, when that has a modsettings.ini
    std::wstring file;             // its settings file ("": none)
    bool street = false;           // Street Scene's: `file` is its script storage (JSON), and a change goes to its race script too
    Takes takes = Takes::kUnknown; // when it takes a change to that file
    bool live = true;              // modsettings.ini: it takes a changed key at once
    std::vector<KeyInfo> declared; // modsettings.ini's keys
    std::vector<Row> rows;         // its settings (headings between), Restore default keys, Undo changes
    std::string note;              // where else its settings are
    std::string problem;           // why it has no settings here
};

struct Page {
    std::vector<ModRow> mods;
    std::vector<HKL> layouts;      // the keyboard's, for naming keys
    std::wstring root;             // the mods folder
    int mod = 0;                   // the mod highlighted
    bool in_rows = false;          // the highlight is in the mod's settings
    int row = 0;                   // its row there
    bool capture = false;          // waiting for a key for `row`
    double confirm_until = 0.0;    // Restore default keys or Undo changes asked once: done by another press until then
    int repeats = 0;               // left or right held this many steps: bigger steps for a number
    std::string status;            // the last thing done, or what to do now
    Tone tone = kPlain;
    bool close = false;            // the page asks to be closed
    std::string back_key = "Esc";  // the keyboard's Back key, as the page names it (Backspace when Esc is Menu)
    int mod_top = 0;               // the first row shown, when a list scrolls
    int row_top = 0;
};

// What the page works with: the keyboard's layouts, VODKA's controls, files.
struct Env {
    std::vector<HKL> layouts;
    std::vector<Control> controls;
    std::function<std::optional<std::string>(const std::wstring&)> read;
    std::function<bool(const std::wstring&, const std::string&, std::string*)> write;
    std::function<void(const std::string&)> log;
    // A folder's names (true: a folder), whether the game has a file loaded,
    // a file's version (its version resource).
    std::function<std::vector<std::pair<std::wstring, bool>>(const std::wstring&)> list;
    std::function<bool(const std::wstring&)> loaded;
    std::function<std::string(const std::wstring&)> version;
    // Copies of settings files as they were before the page first changed
    // them while the game runs (Undo changes): their folder, and the files
    // copied (lower case).
    std::wstring backups;
    std::shared_ptr<std::vector<std::wstring>> backed_up = std::make_shared<std::vector<std::wstring>>();
    // VISE's events: one sent to the scripts (name, JSON payload; they get it
    // once the game goes on), and Street Scene's rep and next tier as its race
    // script last sent them (empty: not yet).
    std::function<void(const std::string&, const std::string&)> emit;
    std::function<std::pair<std::string, std::string>()> street_rep;
};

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

// Street Scene's rows: its rep, Call for a Race, its settings and how to
// race, as its phone app had them, then Undo changes (once changed).
void street_rows(ModRow& m, const Env& env)
{
    m.rows.clear();
    m.takes = Takes::kOnResume;
    JsonMembers members;
    if (const auto bytes = env.read(m.file)) {
        if (auto parsed = json_members(*bytes))
            members = std::move(*parsed);
        else if (env.log)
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
    heading("Race");
    Row call;
    call.kind = Row::kAction;
    call.id = L"call";
    call.label = "Call for a Race";
    call.hint = "Call";
    call.about = "Racers pull up right behind you once you're back in the game. Hold the horn to start, then choose "
                 "the finish.";
    m.rows.push_back(std::move(call));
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
    std::optional<std::string> bytes;
    if (!m.file.empty())
        bytes = env.read(m.file);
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

// ------------------------------------------------- finding the mods ----
//
// Each time the page opens, every mod there is: VODKA's (the .dll and .asi
// files in the mods folder and in the mods folder beside vodka.exe; one file
// of a name), VISE's plugins (plugins\*.asi, not VISE's own nor this one) and
// VISE's scripts (scripts\*.luau; a script whose name starts with a mod's is
// that mod's, as phone_kit_runtime is Phone Kit's). Whether the game has each
// loaded; why VISE didn't load one, from its log. A mod's settings file: the
// one its modsettings.ini names, else <name>.ini (or .toml) beside it, in a
// folder of its name there, in the mods folder, or in the larp folder above
// it (larp\achievements\config.ini).

struct Places {
    std::wstring user_mods;              // the mods folder: LARP_MODS_DIR, or %LOCALAPPDATA%\larp\mods
    std::wstring runner_mods;            // the mods folder beside vodka.exe
    std::wstring plugins;                // VISE's plugins folder
    std::wstring scripts;                // VISE's scripts folder
    std::wstring self;                   // this plugin's file name (left out)
    std::vector<std::wstring> vise_own;  // VISE's own plugins' file names, lower case (left out)
    std::string vise_log;                // VISE's log, as far as it was read
};

// What the page says of the mods it knows: their names, what they are, where
// else their settings are.
struct Known {
    const wchar_t* key;   // match_name of its file's name
    const char* name;
    const char* about;
    const char* note;
};

const Known kKnown[] = {
    {L"achievements", "Achievements", "Achievements to unlock, with a toast for each and a list of them all.",
     "Its list has these settings too: open the list, then Settings."},
    {L"modmee", "ModMee", "Gives Lucia the look of another person, picked in its editor.", nullptr},
    {L"phonekit", "Phone Kit", "Lets mods add apps of their own to the phone.", nullptr},
    {L"streetscene", "Street Scene", "Street races against rivals in free roam.", nullptr},
    {L"variableweather", "VarIable Weather Everywhere",
     "Spells of clouds, rain, thunder and storms between the game's own weather.", nullptr},
    {L"vipresence", "VI-Presence", "Shows what you're doing in the game on your Discord profile.", nullptr},
    {L"viradio", "vi_radio", "A radio station of its own, playing Spotify or your own music.", nullptr},
    {L"viceliving", "ViceLiving", "Homes, businesses, cars and furniture to buy through its apps on the phone.",
     nullptr},
    {L"viceunbound", "ViceUnbound", "No altitude limit and no map limit.", nullptr},
};

const Known* known(const std::wstring& key)
{
    for (const Known& k : kKnown) {
        if (key == k.key)
            return &k;
    }
    return nullptr;
}

// A file's name without its folder or its last extension.
std::wstring stem_of(const std::wstring& path)
{
    const std::wstring name = leaf(path);
    const auto dot = name.rfind(L'.');
    return dot == std::wstring::npos || dot == 0 ? name : name.substr(0, dot);
}

// A name for a mod the page doesn't know: its file's, my_mod as "My mod".
std::string name_of(const std::wstring& stem)
{
    if ((has(stem, L"_") || has(stem, L"-")) && stem == lower(stem)) {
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

// The settings file of the mod `path`; empty: none found.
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

// The mods there are, by name (letters and digits only, any case: VI-Presence
// after ViceUnbound).
std::vector<ModRow> find_mods(const Places& at, const Env& env)
{
    struct Found {
        std::wstring path;
        int kind;   // 0: VODKA's, 1: a VISE plugin, 2: a VISE script
    };
    std::vector<Found> found;
    std::vector<std::wstring> names;   // VODKA loads one file of a name
    const auto scan = [&](const std::wstring& folder, int kind) {
        if (folder.empty() || !env.list)
            return;
        auto entries = env.list(folder);
        std::sort(entries.begin(), entries.end(),
                  [](const auto& a, const auto& b) { return lower(a.first) < lower(b.first); });
        for (const auto& [name, is_folder] : entries) {
            const std::wstring low = lower(name);
            if (is_folder)
                continue;
            const bool wanted = kind == 2   ? ends_with(low, L".luau")
                                : kind == 1 ? ends_with(low, L".asi")
                                            : ends_with(low, L".dll") || ends_with(low, L".asi");
            if (!wanted || low == lower(at.self) || listed(at.vise_own, low) || runtime_file(low))
                continue;
            if (kind == 0) {
                if (listed(names, low))
                    continue;
                names.push_back(low);
            }
            found.push_back({folder + L"\\" + name, kind});
        }
    };
    scan(at.user_mods, 0);
    if (lower(at.runner_mods) != lower(at.user_mods))
        scan(at.runner_mods, 0);
    scan(at.plugins, 1);
    scan(at.scripts, 2);

    std::vector<ModRow> mods;
    const bool scripts_run = env.loaded && env.loaded(at.plugins + L"\\vise-luau.asi");
    const auto make = [&](const Found& f) {
        ModRow m;
        const std::wstring stem = stem_of(f.path);
        m.key = match_name(stem);
        const Known* k = known(m.key);
        m.name = k ? k->name : name_of(stem);
        m.about = k && k->about ? k->about : "";
        m.note = k && k->note ? k->note : "";
        if (f.kind == 2) {
            m.running = scripts_run;
            m.state = scripts_run ? "A VISE script" : "Not running: VISE's scripts plugin isn't loaded";
        } else if (env.loaded && env.loaded(f.path)) {
            m.state = "Running";
        } else {
            m.running = false;
            m.state = f.kind == 1 ? "Not running: VISE didn't load it" : "Not running: VODKA didn't load it";
            if (f.kind == 1)
                m.why = plugin_reason(at.vise_log, leaf(f.path));
        }
        if (f.kind != 2 && env.version)
            m.version = env.version(f.path);
        m.file = settings_file(f.path, at, env);
        return m;
    };
    for (const Found& f : found) {
        if (f.kind != 2)
            mods.push_back(make(f));
    }
    // Scripts, shortest names first: street_scene_settings joins street_scene.
    std::vector<Found> scripts;
    for (const Found& f : found) {
        if (f.kind == 2)
            scripts.push_back(f);
    }
    std::stable_sort(scripts.begin(), scripts.end(),
                     [](const Found& a, const Found& b) { return stem_of(a.path).size() < stem_of(b.path).size(); });
    for (const Found& f : scripts) {
        const std::wstring key = match_name(stem_of(f.path));
        const bool part = std::any_of(mods.begin(), mods.end(),
                                      [&](const ModRow& m) { return m.key.size() >= 4 && starts_with(key, m.key); });
        if (!part)
            mods.push_back(make(f));
    }
    // Street Scene: its settings here, in its script storage, unless its phone
    // app's script is still there to show them.
    for (ModRow& m : mods) {
        if (m.key != L"streetscene" || at.scripts.empty())
            continue;
        const bool app = std::any_of(found.begin(), found.end(), [](const Found& f) {
            return f.kind == 2 && lower(leaf(f.path)) == from_utf8(kStreetApp);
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
        if (m.problem.empty())
            build_rows(m, env);
        if (has_rows(m) || !m.problem.empty())
            continue;
        if (!m.note.empty())
            m.problem = m.note;
        else if (m.file.empty())
            m.problem = "It has no settings file the page can find.";
        else
            m.problem = "Its settings file, " + utf8(leaf(m.file)) + ", has no settings in it.";
    }
    std::sort(mods.begin(), mods.end(), [](const ModRow& a, const ModRow& b) {
        const std::wstring x = match_name(from_utf8(a.name)), y = match_name(from_utf8(b.name));
        if (x != y)
            return x < y;
        return lower(from_utf8(a.name)) < lower(from_utf8(b.name));
    });
    return mods;
}

// ----------------------------------------------------- changing them ----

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

// When the mod takes a change of row `r`, as the page says it.
std::string takes_words(const ModRow& m, const Row& r)
{
    const Takes takes = r.declared ? (m.live ? Takes::kAtOnce : Takes::kAtStart) : m.takes;
    if (takes == Takes::kAtStart)
        return " " + m.name + " takes it when the game starts again.";
    if (takes == Takes::kOnResume)
        return " " + m.name + " takes it when you're back in the game.";
    if (takes == Takes::kUnknown)
        return " " + m.name + " may take it only when the game starts again.";
    return {};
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
    if (std::none_of(m.rows.begin(), m.rows.end(), [](const Row& r) { return r.kind == Row::kUndo; })) {
        Row u;
        u.kind = Row::kUndo;
        u.label = "Undo changes";
        m.rows.push_back(std::move(u));
    }
}

// Sends Street Scene's settings, as `file_text` (its storage file) has them,
// to its race script (it gets them once the game goes on).
void street_send(const Env& env, const std::string& file_text)
{
    if (env.emit)
        env.emit("street_race:settings", street_payload(file_text));
}

// Writes new values for Street Scene's rows into its storage file (its other
// members as they were; a file that isn't JSON is replaced, a copy kept for
// Undo changes) and sends them all to its race script.
bool street_save(ModRow& m, const std::vector<std::pair<int, std::wstring>>& values, const Env& env,
                 std::string& error)
{
    const auto before = env.read(m.file);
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
    const std::string text = json_object_text(members);
    if (before)
        keep_backup(env, m, *before);
    CreateDirectoryW(parent(m.file).c_str(), nullptr);
    if (!env.write(m.file, text, &error))
        return false;
    for (std::size_t i = 0; i < values.size(); ++i) {
        Row& r = m.rows[static_cast<std::size_t>(values[i].first)];
        r.text = values[i].second;
        env.log(m.name + ": " + utf8(r.id) + "=" + raws[i] + " (" + shown(r, env.layouts) + ") in '" +
                utf8(m.file) + "'");
    }
    street_send(env, text);
    return true;
}

// Writes new values for rows of `m` into its settings file: a key of
// modsettings.ini by set_lines, any other setting in its own line. False:
// `error` says why not.
bool save_rows(ModRow& m, const std::vector<std::pair<int, std::wstring>>& values, const Env& env, std::string& error)
{
    if (m.street)
        return street_save(m, values, env, error);
    const auto before = env.read(m.file);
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
        const auto changed = set_entry(text, r.section, r.id, value);
        if (!changed) {
            error = utf8(r.id) + " isn't in it any more";
            return false;
        }
        text = *changed;
    }
    if (!declared.empty())
        text = set_lines(text, declared);
    if (before)
        keep_backup(env, m, *before);
    if (!env.write(m.file, text, &error))
        return false;
    for (const auto& [index, value] : values) {
        Row& r = m.rows[static_cast<std::size_t>(index)];
        r.text = value;
        env.log(m.name + ": " + utf8(r.id) + "=" + utf8(value) + " in '" + utf8(m.file) + "'");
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
        if (&o == &m)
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
    if (!save_rows(m, values, env, error)) {
        say(page, "Couldn't save " + utf8(leaf(m.file)) + ": " + error + ".", kWarn);
        env.log(m.name + ": couldn't save '" + utf8(m.file) + "': " + error);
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
    if (const std::string game = controls_of(env.controls, vk); !game.empty() && !held)
        message += " The game also uses " + key_cap(vk, env.layouts) + " for " + game + " under VODKA.";
    message += others_with(page, m, vk, held);
    message += takes_words(m, now);
    say(page, message, kGood);
    return true;
}

void give_default(Page& page, ModRow& m, int index, Env& env)
{
    Row& k = m.rows[static_cast<std::size_t>(index)];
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

void restore_defaults(Page& page, ModRow& m, Env& env)
{
    std::vector<std::pair<int, std::wstring>> values;
    for (std::size_t i = 0; i < m.rows.size(); ++i) {
        if (m.rows[i].declared)
            values.emplace_back(static_cast<int>(i), m.rows[i].default_text);
    }
    std::string error;
    if (!save_rows(m, values, env, error)) {
        say(page, "Couldn't save " + utf8(leaf(m.file)) + ": " + error + ".", kWarn);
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

// Puts the mod's settings file back as it was before the page first changed
// it while the game runs.
void undo(Page& page, ModRow& m, Env& env)
{
    const auto copy = env.read(backup_path(env, m.file));
    std::string error;
    if (!copy) {
        say(page, "The copy of " + utf8(leaf(m.file)) + " from before is gone.", kWarn);
        return;
    }
    if (!env.write(m.file, *copy, &error)) {
        say(page, "Couldn't put back " + utf8(leaf(m.file)) + ": " + error + ".", kWarn);
        return;
    }
    env.log(m.name + ": '" + utf8(m.file) + "' put back as it was before the page changed it");
    build_rows(m, env);
    if (m.street)
        street_send(env, *copy);
    page.row = std::clamp(page.row, 0, std::max(0, static_cast<int>(m.rows.size()) - 1));
    if (!m.rows.empty() && !selectable(m.rows[static_cast<std::size_t>(page.row)]))
        page.row = next_row(m, page.row, 1);
    say(page, utf8(leaf(m.file)) + " is back as it was before the page changed it." +
                  (m.takes == Takes::kAtStart    ? " " + m.name + " takes it when the game starts again."
                   : m.takes == Takes::kOnResume ? " " + m.name + " takes it when you're back in the game."
                                                 : ""),
        kGood);
}

// A row that does something (kAction): Street Scene's Call for a Race.
void do_action(Page& page, ModRow& m, const Row& r, Env& env)
{
    if (!(m.street && r.id == L"call"))
        return;
    if (!m.running) {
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
    if (!save_rows(m, {{index, value}}, env, error)) {
        say(page, "Couldn't save " + utf8(leaf(m.file)) + ": " + error + ".", kWarn);
        env.log(m.name + ": couldn't save '" + utf8(m.file) + "': " + error);
        return;
    }
    const Row& now = m.rows[static_cast<std::size_t>(index)];
    std::string message = now.label + " is now " + shown(now, env.layouts);
    if (now.kind == Row::kChoice && !is_toggle(now)) {
        if (const std::wstring meaning = meaning_of(now.notes, value); !meaning.empty())
            message += " (" + utf8(meaning) + ")";
    }
    say(page, message + "." + takes_words(m, now), kGood);
}

// A button or a key's action on the page (not while it waits for a key).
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
    ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
    if (page.capture) {
        const Row& k = m.rows[static_cast<std::size_t>(page.row)];
        if (act == kBack) {
            page.capture = false;
            say(page, k.label + " stays " + shown(k, env.layouts) + ".", kPlain);
        } else {
            say(page, "Press a key on the keyboard for " + k.label + ". B or " + page.back_key + " cancels.", kPlain);
        }
        return;
    }
    const bool confirmed = page.confirm_until > now;
    page.confirm_until = 0.0;
    page.status.clear();
    if (!page.in_rows) {
        switch (act) {
        case kUp:
        case kDown:
            page.mod = wrap_index(page.mod + (act == kUp ? -1 : 1), static_cast<int>(page.mods.size()));
            page.row = 0;
            page.row_top = 0;
            break;
        case kAccept:
        case kRight:
            if (!has_rows(m)) {
                say(page, m.problem, kPlain);
            } else {
                page.in_rows = true;
                page.row = first_row(m);
                page.row_top = 0;
            }
            break;
        case kBack: page.close = true; break;
        default: break;
        }
        return;
    }
    if (!has_rows(m)) {
        page.in_rows = false;
        return;
    }
    page.row = std::clamp(page.row, 0, static_cast<int>(m.rows.size()) - 1);
    if (!selectable(m.rows[static_cast<std::size_t>(page.row)]))
        page.row = next_row(m, page.row, 1);
    const Row& r = m.rows[static_cast<std::size_t>(page.row)];
    switch (act) {
    case kUp: page.row = next_row(m, page.row, -1); break;
    case kDown: page.row = next_row(m, page.row, 1); break;
    case kBack: page.in_rows = false; break;
    case kLeft:
    case kRight:
        if (r.kind == Row::kChoice || r.kind == Row::kNumber)
            change(page, m, page.row, act == kRight ? 1 : -1, env);
        break;
    case kAccept:
        switch (r.kind) {
        case Row::kKey:
            page.capture = true;
            say(page, "Press a key for " + r.label + ". B or " + page.back_key + " cancels.", kPlain);
            break;
        case Row::kChoice: change(page, m, page.row, 1, env); break;
        case Row::kNumber: say(page, "Left and right change " + r.label + ".", kPlain); break;
        case Row::kText:
            say(page, "The page can't type text: " + r.label + " can be changed in " + utf8(leaf(m.file)) + ".",
                kPlain);
            break;
        case Row::kDefaults: {
            int keys = 0;
            for (const Row& o : m.rows)
                keys += o.declared ? 1 : 0;
            if (confirmed) {
                restore_defaults(page, m, env);
            } else {
                page.confirm_until = now + 4.0;
                say(page, "Press A or Enter again to give all " + std::to_string(keys) + " keys of " + m.name +
                              " their defaults.",
                    kWarn);
            }
            break;
        }
        case Row::kUndo:
            if (confirmed) {
                undo(page, m, env);
            } else {
                page.confirm_until = now + 4.0;
                say(page, "Press A or Enter again to put " + utf8(leaf(m.file)) +
                              " back as it was before the page changed it.",
                    kWarn);
            }
            break;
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

// Whether holding `act` repeats it: up and down always, left and right on a number.
bool repeats(const Page& page, Act act)
{
    if (act == kUp || act == kDown)
        return true;
    if ((act != kLeft && act != kRight) || !page.in_rows || page.capture || page.mods.empty())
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
    if (!page.capture || page.mods.empty())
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
};

// The game's Settings page, measured (VISE's ui_kit_look.luau, 1041 high,
// here in 1080-high units): words, the ink on a highlight, the pink rule.
const Rgba kText{249 / 255.0f, 249 / 255.0f, 249 / 255.0f, 1.0f};
const Rgba kInk{32 / 255.0f, 32 / 255.0f, 44 / 255.0f, 1.0f};
const Rgba kPink{253 / 255.0f, 138 / 255.0f, 180 / 255.0f, 1.0f};

Rgba alpha(Rgba c, float a)
{
    c.a *= a;
    return c;
}

// The backdrop: the purple of the game's Settings page, lit from the upper
// left, darker to the edges and at the foot (behind the button hints).
std::vector<uint8_t> make_backdrop(uint32_t w, uint32_t h)
{
    std::vector<uint8_t> rgba(static_cast<std::size_t>(w) * h * 4u);
    for (uint32_t y = 0; y < h; ++y) {
        for (uint32_t x = 0; x < w; ++x) {
            const double u = (x + 0.5) / w, v = (y + 0.5) / h;
            const double dx = (u - 0.30) / 1.00, dy = (v - 0.32) / 0.85;
            const double d = std::sqrt(dx * dx + dy * dy);
            double k = std::clamp(1.0 - 0.60 * std::pow(d, 1.3), 0.12, 1.0);
            const double foot = std::clamp((v - 0.82) / 0.18, 0.0, 1.0);
            k *= 1.0 - 0.30 * foot * foot;
            const double bright[3] = {116, 66, 120}, dark[3] = {30, 16, 40};
            uint8_t* p = &rgba[(static_cast<std::size_t>(y) * w + x) * 4u];
            for (int i = 0; i < 3; ++i)
                p[i] = static_cast<uint8_t>(std::clamp(dark[i] + (bright[i] - dark[i]) * k + 0.5, 0.0, 255.0));
            p[3] = 255;
        }
    }
    return rgba;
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

// Where the page's parts went (for the tests).
struct PageLayout {
    double scale = 1.0;
    Box frame;            // the 16:9 frame the page is laid out in
    Box list;             // the mod list's rows
    Box panel;            // the right-hand panel
    std::vector<Box> mod_rows;
    std::vector<Box> rows;   // the highlighted mod's settings shown
    Box hints;            // the button hints, all of them
    Box info;             // the status / description lines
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

// What the info lines say of the highlighted mod, or of its highlighted row.
std::string info_words(const Page& page, const ModRow& m)
{
    if (!page.in_rows) {
        std::string text;
        if (!has_rows(m)) {
            text = m.problem;
        } else {
            text = "Press A or Enter to change its settings.";
            const bool keys_only = std::all_of(m.rows.begin(), m.rows.end(), [](const Row& r) {
                return r.kind != Row::kChoice && r.kind != Row::kNumber && r.kind != Row::kText && !(r.kind == Row::kKey && !r.declared);
            });
            const Takes takes = keys_only ? (m.live ? Takes::kAtOnce : Takes::kAtStart) : m.takes;
            if (takes == Takes::kAtOnce)
                text += " Changes work at once.";
            else if (takes == Takes::kAtStart)
                text += " Changes work when the game starts again.";
            else if (takes == Takes::kOnResume)
                text += " Changes work when you're back in the game.";
            if (!m.note.empty())
                text += " " + m.note;
        }
        if (!m.why.empty())
            text += " VISE's log: " + m.why + ".";
        return text;
    }
    if (page.row < 0 || page.row >= static_cast<int>(m.rows.size()))
        return {};
    const Row& r = m.rows[static_cast<std::size_t>(page.row)];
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
    case Row::kNumber: {
        std::string text = r.about.empty() ? r.label + "." : r.about;
        return text;
    }
    case Row::kText:
        return (r.about.empty() ? std::string() : sentence(r.about) + " ") + "The page can't type text: change it in " +
               utf8(leaf(m.file)) + ".";
    case Row::kDefaults: return "Gives every key of " + m.name + " its default.";
    case Row::kUndo:
        return "Puts " + utf8(leaf(m.file)) + " back as it was before the page first changed it, this time the game "
               "runs.";
    case Row::kInfo:
    case Row::kAction: return r.about.empty() ? r.label + "." : r.about;
    default: return {};
    }
}

PageLayout draw_page(const Painter& paint, float W, float H, Page& page, double now)
{
    PageLayout L;
    const double s = std::min(W / 1920.0, H / 1080.0);
    const double ox = (W - 1920.0 * s) / 2.0, oy = (H - 1080.0 * s) / 2.0;
    L.scale = s;
    L.frame = {ox, oy, 1920.0 * s, 1080.0 * s};
    const auto X = [&](double v) { return ox + v * s; };
    const auto Y = [&](double v) { return oy + v * s; };
    const auto px = [&](double v) { return static_cast<float>(v * s); };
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
        const auto lines = wrap(paint, t, px(size), weight, width * s, 1);
        return lines.empty() ? std::string() : lines[0];
    };
    const auto caps_of = [](const std::string& t) { return utf8(upper(from_utf8(t))); };

    // The backdrop, over the whole screen: the pause menu is not seen.
    const Box screen{0.0, 0.0, W, H};
    if (!paint.backdrop || !paint.backdrop(screen)) {
        paint.fill(screen, {72 / 255.0f, 40 / 255.0f, 82 / 255.0f, 1.0f}, 0.0f);
        paint.fill({0.0, H * 0.82, W, H * 0.18}, {0.0f, 0.0f, 0.0f, 0.18f}, 0.0f);
    }

    // The game's Settings page (VISE's ui_kit_look.luau, in 1080-high units):
    // the title; the list from 143 to 830, its heading in a block 94 high,
    // rows 68.5 apart with a line under each, "2 / 9" under it when it
    // scrolls; the detail of the highlighted row from 1158, its title level
    // with the heading, a pink rule under it, then its words; the button
    // hints at the foot.
    words(34, 33, "MOD SETTINGS", 49, VISE_TEXT_WEIGHT_BOLD, kText);

    const double list_x0 = 33, list_x1 = 996, text_x = 51;
    const double head_top = 143, rows_top = head_top + 94.4, pitch = 68.5, bar_h = 67.4, rows_bottom = 830;
    words(text_x, 194, "INSTALLED MODS", 47, VISE_TEXT_WEIGHT_BOLD, kText);
    const int mod_count = static_cast<int>(page.mods.size());
    const int mod_room = std::max(1, static_cast<int>((rows_bottom - rows_top) / pitch));
    page.mod = wrap_index(page.mod, std::max(mod_count, 1));
    if (page.mod < page.mod_top)
        page.mod_top = page.mod;
    if (page.mod >= page.mod_top + mod_room)
        page.mod_top = page.mod - mod_room + 1;
    page.mod_top = std::clamp(page.mod_top, 0, std::max(0, mod_count - mod_room));
    L.list = {X(list_x0), Y(rows_top), (list_x1 - list_x0) * s, mod_room * pitch * s};
    if (mod_count == 0)
        words(text_x, rows_top + (pitch - 17.6) / 2, "No mods were found.", 33.5, VISE_TEXT_WEIGHT_REGULAR,
              alpha(kText, 0.6f));
    for (int i = page.mod_top; i < std::min(mod_count, page.mod_top + mod_room); ++i) {
        const ModRow& m = page.mods[static_cast<std::size_t>(i)];
        const double top = rows_top + (i - page.mod_top) * pitch;
        const bool lit = i == page.mod;
        const Box row{X(list_x0), Y(top), (list_x1 - list_x0) * s, bar_h * s};
        L.mod_rows.push_back(row);
        // The highlight: white while the list has it, faint while the settings do.
        if (lit)
            paint.fill(row, page.in_rows ? alpha(kText, 0.16f) : kText, 0.0f);
        paint.fill({X(list_x0), Y(top + pitch) - hair, (list_x1 - list_x0) * s, hair}, alpha(kText, 0.2f), 0.0f);
        const Rgba c = lit && !page.in_rows ? kInk : kText;
        // At the right: its version, or that it isn't running.
        const std::string right = m.running ? m.version : std::string("Not running");
        double right_w = 0.0;
        if (!right.empty()) {
            right_w = width_of(right, 30, VISE_TEXT_WEIGHT_REGULAR);
            const Rgba rc = m.running ? alpha(c, 0.62f) : lit && !page.in_rows ? alpha(kInk, 0.8f) : kPink;
            words(list_x1 - 34 - right_w, top + (pitch - 15.8) / 2, right, 30, VISE_TEXT_WEIGHT_REGULAR, rc);
        }
        const double name_room = list_x1 - 34 - right_w - 30 - text_x;
        words(text_x, top + (pitch - 17.6) / 2, one_line(m.name, 33.5, VISE_TEXT_WEIGHT_REGULAR, name_room), 33.5,
              VISE_TEXT_WEIGHT_REGULAR, c);
    }
    if (mod_count > mod_room) {
        const std::string count = std::to_string(page.mod + 1) + " / " + std::to_string(mod_count);
        words(36, 870, count, 33.5, VISE_TEXT_WEIGHT_REGULAR, kText);
    }

    // The detail: the mod's name, what it is, whether it runs and its
    // settings file, its settings (the highlighted one white, its value at
    // the right), then what the highlight does or what was just done.
    const double p0 = 1158, pw = 716, p1 = p0 + pw;
    const double info_top = 852, info_pitch = 37;   // the status lines' capitals
    const int info_lines = 4;
    L.panel = {X(p0), Y(160), pw * s, (info_top + info_lines * info_pitch - 160) * s};
    const auto rule = [&](double y) {
        const double solid = 235.5, fade = 501;
        paint.fill({X(p0), Y(y), solid * s, 2 * s}, kPink, 0.0f);
        const int steps = 32;
        for (int i = 0; i < steps; ++i) {
            const double a = 1.0 - (i + 0.5) / steps;
            paint.fill({X(p0 + solid + fade * i / steps), Y(y), fade / steps * s + 0.5, 2 * s},
                       alpha(kPink, static_cast<float>(a)), 0.0f);
        }
    };
    const auto body = [&](const std::string& text, double top, int max_lines, Rgba c) {
        const auto lines = wrap(paint, text, px(33.5), VISE_TEXT_WEIGHT_REGULAR, (pw - 40) * s, max_lines);
        for (std::size_t i = 0; i < lines.size(); ++i)
            words(p0, top + 38.4 * static_cast<double>(i), lines[i], 33.5, VISE_TEXT_WEIGHT_REGULAR, c);
        return top + 38.4 * static_cast<double>(lines.size());
    };
    std::string info_text;
    Tone info_tone = kPlain;
    if (mod_count == 0) {
        words(p0, 194, "MOD SETTINGS", 47, VISE_TEXT_WEIGHT_BOLD, kText);
        rule(236.6);
        body("Mods are looked for in " + folder_words(page.root) +
                 ", in the mods folder beside vodka.exe, and in VISE's plugins and scripts folders.",
             271.8, 6, alpha(kText, 0.9f));
    } else {
        ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
        words(p0, 194, one_line(caps_of(m.name), 47, VISE_TEXT_WEIGHT_BOLD, pw), 47, VISE_TEXT_WEIGHT_BOLD, kText);
        rule(236.6);
        double y = 271.8;
        if (!m.about.empty())
            y = body(m.about, y, 2, alpha(kText, 0.9f));
        // Whether it runs, and its settings file.
        std::string state = m.state;
        if (!m.file.empty())
            state += (state.empty() ? "" : "  \xC2\xB7  ") + utf8(leaf(m.file));
        if (!state.empty()) {
            words(p0, y + 2, one_line(state, 26, VISE_TEXT_WEIGHT_REGULAR, pw - 20), 26, VISE_TEXT_WEIGHT_REGULAR,
                  m.running ? alpha(kText, 0.6f) : alpha(kPink, 0.9f));
            y += 36;
        }
        // The settings.
        const double kp = 50, kbar = 48, rows_y = y + 8;
        const int rows = static_cast<int>(m.rows.size());
        const int room = std::max(1, static_cast<int>((info_top - 30 - rows_y) / kp));
        if (page.in_rows && rows > 0) {
            page.row = std::clamp(page.row, 0, rows - 1);
            if (page.row < page.row_top)
                page.row_top = page.row;
            if (page.row >= page.row_top + room)
                page.row_top = page.row - room + 1;
            // A heading right above the highlight shows with it.
            if (page.row_top == page.row && page.row > 0 &&
                m.rows[static_cast<std::size_t>(page.row - 1)].kind == Row::kHeading)
                page.row_top = page.row - 1;
        }
        page.row_top = std::clamp(page.row_top, 0, std::max(0, rows - room));
        const bool asked = page.confirm_until > now;
        for (int r = page.row_top; r < std::min(rows, page.row_top + room); ++r) {
            const Row& row = m.rows[static_cast<std::size_t>(r)];
            const double top = rows_y + (r - page.row_top) * kp;
            const Box box{X(p0), Y(top), pw * s, kbar * s};
            L.rows.push_back(box);
            const double cap_top = top + (kbar - 15.8) / 2;
            if (row.kind == Row::kHeading) {
                words(p0 + 2, top + kbar - 13.2 - 8, one_line(caps_of(row.label), 25, VISE_TEXT_WEIGHT_BOLD, pw - 4),
                      25, VISE_TEXT_WEIGHT_BOLD, kPink);
                paint.fill({X(p0), Y(top + kp) - hair, pw * s, hair}, alpha(kPink, 0.35f), 0.0f);
                continue;
            }
            const bool lit = page.in_rows && r == page.row;
            if (lit)
                paint.fill(box, kText, 0.0f);
            paint.fill({X(p0), Y(top + kp) - hair, pw * s, hair}, alpha(kText, 0.14f), 0.0f);
            const Rgba c = lit ? kInk : kText;
            // The value at the right: a key in a cap (pink while the page
            // waits for a new one), a choice or a number between arrows
            // while highlighted, text dimmed.
            double value_w = 0.0;
            if (row.kind == Row::kKey) {
                const bool waiting = lit && page.capture;
                const std::string label =
                    waiting ? std::string("Press a key")
                            : one_line(shown(row, page.layouts), 25, VISE_TEXT_WEIGHT_SEMIBOLD, 300);
                const double lw = width_of(label, 25, VISE_TEXT_WEIGHT_SEMIBOLD);
                const double cw = std::max(40.0, lw + 26), ch = 36;
                const Box cap{X(p1 - 10 - cw), Y(top + (kbar - ch) / 2), cw * s, ch * s};
                const Rgba fill = waiting ? kPink : lit ? kInk : alpha(kText, row.vk ? 0.92f : 0.35f);
                const Rgba ink = waiting ? kInk : lit ? kText : kInk;
                paint.fill(cap, fill, static_cast<float>(5 * s));
                words(p1 - 10 - cw + (cw - lw) / 2, top + (kbar - 13.2) / 2, label, 25, VISE_TEXT_WEIGHT_SEMIBOLD,
                      ink);
                value_w = cw + 10;
            } else if (row.kind == Row::kChoice || row.kind == Row::kNumber || row.kind == Row::kText ||
                       (row.kind == Row::kInfo && !trim(row.text).empty())) {
                // A numbered choice with what its number means ("1 · clothes").
                std::string full = shown(row, page.layouts);
                if (row.kind == Row::kChoice && !is_toggle(row) && is_number(trim(row.text))) {
                    if (const std::wstring meaning = meaning_of(row.notes, row.text); !meaning.empty())
                        full += "  \xC2\xB7  " + utf8(meaning);
                }
                const std::string v = one_line(full, 28, VISE_TEXT_WEIGHT_REGULAR, 330);
                const bool arrows = lit && (row.kind == Row::kChoice || row.kind == Row::kNumber);
                const std::string t = arrows ? "\xE2\x80\xB9   " + v + "   \xE2\x80\xBA" : v;
                const double tw = width_of(t, 28, VISE_TEXT_WEIGHT_REGULAR);
                const Rgba vc = row.kind == Row::kText   ? alpha(c, 0.5f)
                                : row.kind == Row::kInfo ? alpha(c, 0.75f)
                                : lit                    ? kInk
                                                         : alpha(kText, 0.85f);
                words(p1 - 14 - tw, top + (kbar - 14.7) / 2, t, 28, VISE_TEXT_WEIGHT_REGULAR, vc);
                value_w = tw + 14;
            }
            const bool pending = (row.kind == Row::kDefaults || row.kind == Row::kUndo) && asked && !lit;
            words(p0 + 16, cap_top, one_line(row.label, 30, VISE_TEXT_WEIGHT_REGULAR, pw - 16 - value_w - 24), 30,
                  VISE_TEXT_WEIGHT_REGULAR, pending ? kPink : c);
        }
        if (rows > room) {
            int at = 0, all = 0;
            for (int r = 0; r < rows; ++r) {
                if (!selectable(m.rows[static_cast<std::size_t>(r)]))
                    continue;
                ++all;
                if (r <= page.row)
                    ++at;
            }
            const std::string count =
                page.in_rows ? std::to_string(std::max(at, 1)) + " / " + std::to_string(all)
                             : std::to_string(all) + " settings";
            const double w = width_of(count, 26, VISE_TEXT_WEIGHT_REGULAR);
            words(p1 - 10 - w, rows_y + room * kp + 6, count, 26, VISE_TEXT_WEIGHT_REGULAR, alpha(kText, 0.6f));
        }
        // What the highlight does, or what was just done.
        if (!page.status.empty()) {
            info_text = page.status;
            info_tone = page.tone;
        } else {
            info_text = info_words(page, m);
        }
    }
    if (!info_text.empty()) {
        const Rgba c = info_tone == kWarn ? kPink : info_tone == kGood ? kText : alpha(kText, 0.75f);
        const auto lines = wrap(paint, info_text, px(28), VISE_TEXT_WEIGHT_SEMIBOLD, pw * s, info_lines);
        L.info = {X(p0), Y(info_top - 8), pw * s, (static_cast<double>(lines.size()) * info_pitch + 4) * s};
        for (std::size_t i = 0; i < lines.size(); ++i)
            words(p0, info_top + info_pitch * static_cast<double>(i), lines[i], 28, VISE_TEXT_WEIGHT_SEMIBOLD, c);
    }

    // The button hints, bottom right: the buttons in an outlined cap, then
    // what they do.
    std::vector<std::pair<std::string, std::string>> hints;
    const std::string back = "B / " + page.back_key;
    const std::pair<std::string, std::string> move{"Up / Down", "Move"}, sides{"Left / Right", "Change"};
    if (page.capture) {
        hints = {{back, "Cancel"}};
    } else if (mod_count == 0) {
        hints = {{back, "Back"}};
    } else if (!page.in_rows) {
        const ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
        hints = {move};
        if (has_rows(m))
            hints.push_back({"A / Enter", "Settings"});
        hints.push_back({back, "Back"});
    } else {
        const ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
        const Row::Kind kind = page.row >= 0 && page.row < static_cast<int>(m.rows.size())
                                   ? m.rows[static_cast<std::size_t>(page.row)].kind
                                   : Row::kText;
        switch (kind) {
        case Row::kKey:
            hints = {move, {"A / Enter", "Change"}};
            if (m.rows[static_cast<std::size_t>(page.row)].declared)
                hints.push_back({"X / Space", "Default"});
            break;
        case Row::kChoice:
        case Row::kNumber: hints = {move, sides}; break;
        case Row::kDefaults: hints = {move, {"A / Enter", "Restore"}}; break;
        case Row::kUndo: hints = {move, {"A / Enter", "Undo"}}; break;
        case Row::kAction: hints = {move, {"A / Enter", m.rows[static_cast<std::size_t>(page.row)].hint}}; break;
        default: hints = {move}; break;
        }
        hints.push_back({back, "Back"});
    }
    const double hint_cap = 1028, button_size = 25, word_size = 28;
    double right = 1920 - 34, left = right;
    for (auto it = hints.rbegin(); it != hints.rend(); ++it) {
        const double ww = width_of(it->second, word_size, VISE_TEXT_WEIGHT_REGULAR);
        words(right - ww, hint_cap, it->second, word_size, VISE_TEXT_WEIGHT_REGULAR, kText);
        const double bw = width_of(it->first, button_size, VISE_TEXT_WEIGHT_SEMIBOLD);
        const double cap_w = bw + 18, cap_x = right - ww - 12 - cap_w;
        paint.outline({X(cap_x), Y(hint_cap - 11), cap_w * s, 37 * s}, alpha(kText, 0.75f), static_cast<float>(5 * s),
                      static_cast<float>(std::max(1.0, 1.5 * s)));
        words(cap_x + 9, hint_cap, it->first, button_size, VISE_TEXT_WEIGHT_SEMIBOLD, kText);
        left = cap_x;
        right = cap_x - 34;
    }
    L.hints = {X(left), Y(hint_cap - 11), (1920 - 34 - left) * s, 37 * s};
    return L;
}

} // namespace

namespace {

// The keys that work the page: the keys VODKA gives the menus' buttons
// (bindings.ini: A, B, X, Menu and the D-pad), so the page answers what the
// game's menus answer, then the arrows, Enter, Space, Esc and Backspace where
// VODKA gives them nothing. A Menu key (Esc under VODKA) closes the page: the
// game closes its pause menu on that button even while the page is up.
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
    } buttons[] = {{L"a", kAccept},  {L"b", kBack},        {L"x", kExtra},       {L"menu", kClose},
                   {L"dpadup", kUp}, {L"dpaddown", kDown}, {L"dpadleft", kLeft}, {L"dpadright", kRight}};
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
    uint32_t canvas = 0;                // the backdrop
    bool canvas_tried = false;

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
};

Plugin* g_plugin = nullptr;

void write_log(vise_log_level_t level, const std::string& text)
{
    if (!g_plugin || !g_plugin->host || !g_plugin->host->log)
        return;
    const std::string line = "[ModSettings] " + text;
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
    write_log(VISE_LOG_INFO, "page closed");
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
    return paint;
}

// The overlay thread, every frame: the page's keys and buttons, then the page.
void VISE_CALL on_hud(void* user, const vise_draw_api_v1* draw)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p || !draw)
        return;
    std::lock_guard<std::mutex> lock(p->mutex);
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
        bool held = (buttons & (XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_START)) != 0;
        for (const auto& k : p->keys)
            held = held || ((k.second == kBack || k.second == kClose) && key_down(k.first));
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
    take_keys(*p, now);
    // A key let go while its message went astray counts again too.
    p->wait_up.erase(std::remove_if(p->wait_up.begin(), p->wait_up.end(), [](uint32_t vk) { return !key_down(vk); }),
                     p->wait_up.end());
    take_pad(*p, buttons, now);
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
    if (draw->size < offsetof(vise_draw_api_v1, measure_text) + sizeof(void*) || !draw->draw_rect ||
        !draw->draw_rect_outline || !draw->draw_text || !draw->measure_text)
        return;
    draw_page(overlay_painter(*p, draw), draw->viewport_width, draw->viewport_height, p->page, now);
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
    if (!p || !p->consuming.load())
        return;
    std::lock_guard<std::mutex> lock(p->mutex);
    if (!p->open || p->events.size() >= 64)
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
    if (!p->root.empty())
        env.backups = p->root + L"\\ModSettings\\backups";
    env.backed_up = p->backed_up;
    env.emit = [p](const std::string& name, const std::string& json) { emit_event(*p, name, json); };
    env.street_rep = [p] {
        std::lock_guard<std::mutex> lock(p->street_mutex);
        return p->street_rep;
    };
    Places at;
    at.user_mods = p->root;
    const std::wstring exe_dir = parent(module_path(nullptr));
    if (!exe_dir.empty())
        at.runner_mods = exe_dir + L"\\mods";
    else if (!p->runner.empty())
        at.runner_mods = p->runner + L"\\mods";
    at.plugins = parent(p->self);
    at.self = leaf(p->self);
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
                 (m.running ? "" : " (not running)") + (settings ? ": " + std::to_string(settings) + " settings" : "");
    }
    char took[32];
    std::snprintf(took, sizeof took, "%.0f ms", (seconds() - started) * 1000.0);
    const std::size_t count = mods.size();
    {
        std::lock_guard<std::mutex> lock(p->mutex);
        p->page = Page{};
        p->said.clear();
        p->page.mods = std::move(mods);
        p->page.root = p->root;
        p->page.layouts = env.layouts;
        p->keys = menu_keys(env.controls);
        p->page.back_key = back_key_name(p->keys);
        p->env = std::move(env);
        p->events.clear();
        p->wait_up.clear();
        for (const auto& k : p->keys) {
            if (key_down(k.first) && std::find(p->wait_up.begin(), p->wait_up.end(), k.first) == p->wait_up.end())
                p->wait_up.push_back(k.first);
        }
        // Buttons held now (A, which picked the row) count once let go.
        p->pad.prev = pad_buttons(p->pad, seconds());
        p->pad.held = -1;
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
                                 (names.empty() ? std::string{} : " (" + names + ")"));
    return 1;
}

// The script tick: at its first run the row (once the game has loaded), then
// at each run the game's frame count: when it last moved (on_select), and
// while the page is up, whether the game went on behind it. Natives are
// called here only (VISE's script thread).
constexpr uint64_t kGetFrameCount = 0x030EFF3E882056A7ull;   // MISC::GET_FRAME_COUNT

vise_status_t add_row(Plugin& p);

void VISE_CALL on_tick(void* user, double)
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
                                         "); Mod Settings is not in the pause menu");
    }
    if (g_plugin != p)
        return;   // a tick a moment past shutdown calls no native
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
    static constexpr char name[] = "ModSettings";
    static constexpr char author[] = "ModSettings";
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
        write_log(VISE_LOG_WARN, prefix + "this VISE has no pause menu rows for plugins (VISE ABI 1.5); Mod Settings "
                                          "is not in the pause menu");
        return VISE_OK;
    }
    int32_t present = 0;
    static constexpr char capability[] = "pause_menu";
    if (host->query_capability(host->ctx, {capability, sizeof capability - 1}, &present) != VISE_OK || !present) {
        write_log(VISE_LOG_WARN, prefix + "VISE's pause menu rows are off in this run (its log's game ui lines say "
                                          "why); Mod Settings is not in the pause menu");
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
                                     "; Mod Settings is not in the pause menu");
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
                                         "); Mod Settings is not in the pause menu");
            return VISE_OK;
        }
    }
    const auto controls = vodka_controls(p->runner);
    write_log(VISE_LOG_INFO, prefix + "\"" + kRowLabel + "\" " +
                                 (p->have_tick ? "joins the pause menu, below Settings, once the game has loaded"
                                               : "is in the pause menu, below Settings") +
                                 "; mods from '" + utf8(p->root) + "'; " +
                                 (controls.empty() ? std::string("VODKA's bindings.ini not read")
                                                   : "VODKA's bindings.ini has " + std::to_string(controls.size()) +
                                                         " keys") +
                                 (p->have_bridge ? "" : "; no canvas for the backdrop (a plain one is drawn)") +
                                 (p->have_tick ? "" : "; no script tick (the page can't see the game go on)"));
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host)
{
    Plugin* p = g_plugin;
    if (!p || p->host != host)
        return;
    p->row_pending = false;   // a tick a moment past shutdown adds no row
    if (p->have_entry)
        (void)host->unregister_pause_entry(host->ctx, p->entry);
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
    if (!p->have_key && !p->have_hud && !p->have_entry && !p->have_tick && !p->have_hello && !p->have_rep)
        delete p;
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

// A picture the page is painted into the way VISE's overlay draws it: text
// in Segoe UI sized as ImGui sizes it (the whole line's height), the
// backdrop stretched smoothly.
struct TestCanvas {
    int w = 0, h = 0;
    std::vector<uint8_t> rgba;
    std::vector<Box> clips;

    TestCanvas(int width, int height) : w(width), h(height), rgba(static_cast<std::size_t>(width) * height * 4u)
    {
        // The pause menu behind: something not purple, to see it is hidden.
        for (std::size_t i = 0; i < rgba.size(); i += 4) {
            rgba[i] = 20;
            rgba[i + 1] = 160;
            rgba[i + 2] = 60;
            rgba[i + 3] = 255;
        }
    }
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
        if (x < 0 || y < 0 || x >= w || y >= h || a <= 0.0f)
            return;
        uint8_t* p = &rgba[(static_cast<std::size_t>(y) * w + x) * 4u];
        const float c[3] = {r, g, b};
        for (int i = 0; i < 3; ++i)
            p[i] = static_cast<uint8_t>(std::clamp(p[i] * (1.0f - a) + c[i] * 255.0f * a + 0.5f, 0.0f, 255.0f));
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
                const double px = x + 0.5, py = y + 0.5;
                if (r > 0.0) {
                    const double cx = std::clamp(px, b.x + r, b.x + b.w - r);
                    const double cy = std::clamp(py, b.y + r, b.y + b.h - r);
                    if ((px - cx) * (px - cx) + (py - cy) * (py - cy) > r * r)
                        continue;
                }
                fn(x, y);
            }
        }
    }
    void fill(const Box& b, Rgba c, float rounding)
    {
        each(b, rounding, [&](int x, int y) { blend(x, y, c.r, c.g, c.b, c.a); });
    }
    void outline(const Box& b, Rgba c, float rounding, float t)
    {
        (void)rounding;
        const Box bands[4] = {{b.x - t / 2, b.y - t / 2, b.w + t, t},
                              {b.x - t / 2, b.y + b.h - t / 2, b.w + t, t},
                              {b.x - t / 2, b.y + t / 2, t, b.h - t},
                              {b.x + b.w - t / 2, b.y + t / 2, t, b.h - t}};
        for (const Box& band : bands)
            fill(band, c, 0.0f);
    }
    // A small picture stretched over the box, read between its pixels.
    void picture(const Box& b, const std::vector<uint8_t>& src, int sw, int sh)
    {
        each(b, 0.0f, [&](int x, int y) {
            const double u = (x + 0.5 - b.x) / b.w * sw - 0.5, v = (y + 0.5 - b.y) / b.h * sh - 0.5;
            const int x0 = std::clamp(static_cast<int>(std::floor(u)), 0, sw - 1), x1 = std::min(x0 + 1, sw - 1);
            const int y0 = std::clamp(static_cast<int>(std::floor(v)), 0, sh - 1), y1 = std::min(y0 + 1, sh - 1);
            const double fx = std::clamp(u - std::floor(u), 0.0, 1.0), fy = std::clamp(v - std::floor(v), 0.0, 1.0);
            float c[3];
            for (int i = 0; i < 3; ++i) {
                const auto at = [&](int xx, int yy) { return src[(static_cast<std::size_t>(yy) * sw + xx) * 4u + i]; };
                const double top = at(x0, y0) * (1 - fx) + at(x1, y0) * fx;
                const double bottom = at(x0, y1) * (1 - fx) + at(x1, y1) * fx;
                c[i] = static_cast<float>((top * (1 - fy) + bottom * fy) / 255.0);
            }
            blend(x, y, c[0], c[1], c[2], 1.0f);
        });
    }
};

struct TestText {
    HDC dc = CreateCompatibleDC(nullptr);
    ~TestText() { DeleteDC(dc); }
    // ImGui's size is the font's whole height (ascent and descent), which
    // GDI takes as a positive height.
    HFONT font(float size, int32_t weight)
    {
        return CreateFontW(static_cast<int>(std::lround(size)), 0, 0, 0,
                           weight == VISE_TEXT_WEIGHT_BOLD       ? FW_BOLD
                           : weight == VISE_TEXT_WEIGHT_SEMIBOLD ? FW_SEMIBOLD
                                                                 : FW_NORMAL,
                           FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    }
    void measure(const std::string& s, float size, int32_t weight, float& w, float& h)
    {
        HFONT f = font(size, weight);
        HGDIOBJ old = SelectObject(dc, f);
        const std::wstring text = from_utf8(s);
        SIZE extent{};
        GetTextExtentPoint32W(dc, text.c_str(), static_cast<int>(text.size()), &extent);
        SelectObject(dc, old);
        DeleteObject(f);
        w = static_cast<float>(extent.cx);
        h = static_cast<float>(extent.cy);
    }
    void draw(TestCanvas& canvas, double x, double y, const std::string& s, float size, int32_t weight, Rgba c)
    {
        float tw = 0.0f, th = 0.0f;
        measure(s, size, weight, tw, th);
        const int w = static_cast<int>(tw) + 4, h = static_cast<int>(th) + 4;
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof info.bmiHeader;
        info.bmiHeader.biWidth = w;
        info.bmiHeader.biHeight = -h;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        void* bits = nullptr;
        HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!bitmap)
            return;
        HGDIOBJ old_bitmap = SelectObject(dc, bitmap);
        std::memset(bits, 0, static_cast<std::size_t>(w) * h * 4u);
        HFONT f = font(size, weight);
        HGDIOBJ old_font = SelectObject(dc, f);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        const std::wstring text = from_utf8(s);
        TextOutW(dc, 0, 0, text.c_str(), static_cast<int>(text.size()));
        GdiFlush();
        const Box clip = canvas.clip();
        const auto* px = static_cast<const uint8_t*>(bits);
        for (int j = 0; j < h; ++j) {
            for (int i = 0; i < w; ++i) {
                const int cx = static_cast<int>(std::lround(x)) + i, cy = static_cast<int>(std::lround(y)) + j;
                if (cx + 0.5 < clip.x || cx + 0.5 > clip.x + clip.w || cy + 0.5 < clip.y || cy + 0.5 > clip.y + clip.h)
                    continue;
                const float cover = px[(static_cast<std::size_t>(j) * w + i) * 4u + 1] / 255.0f;
                canvas.blend(cx, cy, c.r, c.g, c.b, c.a * cover);
            }
        }
        SelectObject(dc, old_font);
        DeleteObject(f);
        SelectObject(dc, old_bitmap);
        DeleteObject(bitmap);
    }
};

Painter test_painter(TestCanvas& canvas, TestText& text, bool backdrop)
{
    Painter paint;
    paint.fill = [&canvas](const Box& b, Rgba c, float r) { canvas.fill(b, c, r); };
    paint.outline = [&canvas](const Box& b, Rgba c, float r, float t) { canvas.outline(b, c, r, t); };
    paint.text = [&canvas, &text](double x, double y, const std::string& s, float size, int32_t weight, Rgba c) {
        text.draw(canvas, x, y, s, size, weight, c);
    };
    paint.measure = [&text](const std::string& s, float size, int32_t weight, float& w, float& h) {
        text.measure(s, size, weight, w, h);
    };
    paint.backdrop = [&canvas, backdrop](const Box& b) {
        if (!backdrop)
            return false;
        static const auto pixels = make_backdrop(128, 72);
        canvas.picture(b, pixels, 128, 72);
        return true;
    };
    return paint;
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
    default: return "?";
    }
}

// The page's mods as found on this computer (read only), printed.
void print_real(const std::wstring& runner)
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
        // VISE's log names the plugins it loaded; VODKA's mods are taken as loaded.
        const std::string low = lower_ascii(log);
        if (lower(parent(path)).find(L"\\plugins") != std::wstring::npos)
            return low.find(lower_ascii("loaded plugin '" + utf8(leaf(path)) + "'")) != std::string::npos;
        return true;
    };
    env.version = [](const std::wstring& path) { return file_version(path); };
    Places at;
    at.user_mods = mods_root();
    at.runner_mods = runner + L"\\mods";
    at.plugins = runner + L"\\plugins";
    at.scripts = runner + L"\\scripts";
    at.self = L"ModSettings.asi";
    at.vise_own = vise_own_plugins(read_file(runner + L"\\vise-bundle.json"));
    at.vise_log = log;
    const auto mods = find_mods(at, env);
    for (const ModRow& m : mods) {
        std::printf("\n== %s %s | %s | file %s | takes %d | why %s\n", m.name.c_str(), m.version.c_str(),
                    m.state.c_str(), utf8(m.file).c_str(), static_cast<int>(m.takes), m.why.c_str());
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
}

} // namespace

int wmain(int argc, wchar_t** argv)
{
    if (argc >= 3 && std::wstring(argv[1]) == L"--real") {
        SetConsoleOutputCP(CP_UTF8);
        print_real(argv[2]);
        return 0;
    }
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
              key_text(VK_RETURN, layouts).empty() && key_text(VK_SPACE, layouts).empty() &&
              key_text(VK_LEFT, layouts).empty() && key_text(VK_ESCAPE, layouts).empty() &&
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
            "Sprint = none\r\nRT = Mouse1\r\nA = Shift, Enter\r\nB = R, Backspace\r\nX = Space, X\r\nMenu = Esc\r\n"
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
        build_rows(m, env);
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
        build_rows(m, env);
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
        build_rows(m, env);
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
        {
            Page p;
            p.mods = {m};
            p.in_rows = true;
            p.row = row_index(m, L"stock");
            check(info_words(p, p.mods[0]) ==
                      "Stock hair (hex): the person's hair. The page can't type text: change it in editor.ini.",
                  "a text row: what it is, and where to change it");
        }
    }

    // --- finding the mods ---
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    const std::wstring root = std::wstring(temp) + L"modsettings_test_" + std::to_wstring(GetCurrentProcessId());
    remove_folder(root);
    const std::wstring larp = root + L"\\larp", user = larp + L"\\mods", runner = root + L"\\runner";
    for (const std::wstring& f : {root, larp, user, user + L"\\PhoneWallpaper", user + L"\\Lonely", larp + L"\\toasts",
                                  runner, runner + L"\\mods", runner + L"\\plugins", runner + L"\\plugins\\.disabled",
                                  runner + L"\\scripts", runner + L"\\scripts\\sub"})
        CreateDirectoryW(f.c_str(), nullptr);
    for (const std::wstring& f : {user + L"\\Toasts.dll", user + L"\\Weather.dll", user + L"\\Parked.dll.disabled",
                                  user + L"\\Shared.asi", user + L"\\notes.txt", runner + L"\\mods\\Living.asi",
                                  runner + L"\\mods\\Shared.asi", runner + L"\\plugins\\Editor.asi",
                                  runner + L"\\plugins\\PhoneWallpaper.asi", runner + L"\\plugins\\ModSettings.asi",
                                  runner + L"\\plugins\\vise-luau.asi", runner + L"\\plugins\\vise-menu.asi",
                                  runner + L"\\plugins\\Refused.asi", runner + L"\\plugins\\.disabled\\hello.asi",
                                  runner + L"\\scripts\\street_scene.luau", runner + L"\\scripts\\street_scene_settings.luau",
                                  runner + L"\\scripts\\lone_script.luau", runner + L"\\scripts\\sub\\inner.luau"})
        write_file(f, "MZ");
    write_file(user + L"\\Weather.ini", kWeather);
    write_file(larp + L"\\toasts\\config.ini", kToasts);
    write_file(runner + L"\\plugins\\editor.ini", kEditor);
    write_file(user + L"\\PhoneWallpaper\\modsettings.ini", kPhoneWallpaperInfo);
    write_file(user + L"\\PhoneWallpaper\\PhoneWallpaper.ini", kSettingsMore);
    write_file(user + L"\\Lonely\\modsettings.ini",
               "[mod]\r\nname=Lonely Mod\r\nfile=lonely.ini\r\nlive=0\r\n[key]\r\nid=go\r\nname=Go\r\ndefault=G\r\n"
               "refuse=H\r\n");

    const std::string vise_log =
        "[INFO] loaded plugin 'Editor.asi'\n"
        "[ERROR] plugin 'Refused.asi' rejected host ABI 1.8 (plugin declared ABI 1.7; vise_plugin_init returned "
        "abi_mismatch)\n";
    Places at;
    at.user_mods = user;
    at.runner_mods = runner + L"\\mods";
    at.plugins = runner + L"\\plugins";
    at.scripts = runner + L"\\scripts";
    at.self = L"ModSettings.asi";
    at.vise_own = vise_own_plugins(std::string("{\"bundled_plugins\": [\"plugins/vise-luau.asi\", "
                                               "\"plugins/vise-menu.asi\"]}"));
    at.vise_log = vise_log;

    Env env;
    env.layouts = finnish.empty() ? layouts : finnish;
    env.controls = read_controls("LookLeft = J\r\nA = Shift, Enter\r\nHeadlights = H\r\nX = Space, X\r\n");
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
               name == L"phonewallpaper.asi" || name == L"vise-luau.asi";
    };
    env.version = [](const std::wstring& path) { return lower(leaf(path)) == L"toasts.dll" ? std::string("3.2.0") : std::string(); };
    env.backups = user + L"\\ModSettings\\backups";

    std::vector<ModRow> found = find_mods(at, env);
    {
        std::string names;
        for (const ModRow& m : found)
            names += (names.empty() ? "" : ", ") + m.name;
        std::printf("  found: %s\n", names.c_str());
        check(names == "Editor, Living, Lonely Mod, Lone script, Phone Wallpaper, Refused, Shared, Street Scene, "
                       "Toasts, Weather",
              "every mod, by name: not VISE's own, this one, parked ones, a folder's or a second file of a name");
        Page probe;
        probe.mods = found;
        const auto get = [&](const char* name) -> const ModRow& {
            const int i = mod_index(probe, name);
            static const ModRow none;
            return i < 0 ? none : probe.mods[static_cast<std::size_t>(i)];
        };
        check(get("Toasts").version == "3.2.0" && get("Toasts").running &&
                  lower(get("Toasts").file) == lower(larp + L"\\toasts\\config.ini") &&
                  lower(get("Weather").file) == lower(user + L"\\Weather.ini") &&
                  lower(get("Editor").file) == lower(runner + L"\\plugins\\editor.ini"),
              "settings files beside a mod, and in a folder of its name above the mods folder");
        check(!get("Living").running && get("Living").state == "Not running: VODKA didn't load it" &&
                  get("Living").problem == "It has no settings file the page can find." && get("Shared").running,
              "a mod VODKA didn't load; one name in both mods folders is the first one's");
        check(!get("Refused").running && get("Refused").why.find("rejected host ABI 1.8") == 0,
              "a plugin VISE refused, and why, from its log");
        check(get("Street Scene").state == "A VISE script" && get("Street Scene").problem.find("phone") != std::string::npos &&
                  get("Lone script").running,
              "scripts: a script of another's name is part of it; a mod's settings elsewhere are said");
        const ModRow& pw = get("Phone Wallpaper");
        check(pw.version == "1.5.0" && pw.rows.size() == 9 + 1 + 4 + 1 && pw.rows[9].kind == Row::kHeading &&
                  pw.rows[9].label == "More settings" && pw.rows.back().kind == Row::kDefaults &&
                  pw.takes == Takes::kAtStart && is_toggle(*row_named(pw, L"camera")) &&
                  row_named(pw, L"max_height")->max == 2048 && row_named(pw, L"max_height")->step == 10,
              "a mod with a modsettings.ini: its keys, then its other settings, then Restore default keys");
        check(!get("Lonely Mod").running && get("Lonely Mod").state == "Its plugin wasn't found" &&
                  get("Lonely Mod").rows.size() == 2,
              "a modsettings.ini without its mod still shows");
        check(!get("Street Scene").street && get("Street Scene").problem == kStreetAppNote,
              "Street Scene with its phone app's script there: the app has its settings");
    }

    // --- Street Scene (2.1.0): its settings here once its phone app is gone ---
    const std::string street_kept =
        "{\"set_accept\":3,\"set_cops\":2,\"set_rivals\":2,\"set_rubber\":false,\"set_sound\":4,\"set_spots\":3}";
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
    st_at.self = L"ModSettings.asi";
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
        check(street_payload(street_kept) == "{\"spots\":3,\"rivals\":2,\"accept\":3,\"cops\":2,\"rubber\":false,\"sound\":4}",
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
        check(sp.mods.size() == 1 && sp.mods[0].name == "Street Scene",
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
            check(labels == "Street Rep#|Rep=Rookie  (120)|Next=Street at 200|Race#|Call for a Race|Race Spots#|"
                            "Race Spots=Normal|Rivals=Up to 2|Racing#|Drivers Accept=Often|Cops=Low|"
                            "Rubber Banding=0|Sounds=Loud|How To Race#|Honk Races|Race Spots|Car Meets",
                  "Street Scene's rows: its rep, Call for a Race, its settings as the file has them, how to race");
            sp.in_rows = false;
            sp.mod = 0;
            check(info_words(sp, sm) == "Press A or Enter to change its settings. Changes work when you're back in "
                                        "the game.",
                  "the list says when its changes work");
        }
        const double t = 200.0;
        page_act(sp, kAccept, st_env, t);
        check(sp.in_rows && sp.row == 1 && info_words(sp, sp.mods[0]) == "Win races to earn rep. Losing costs a little.",
              "A: its first row, Rep, and what it means");
        page_act(sp, kAccept, st_env, t);
        page_act(sp, kRight, st_env, t);
        check(sent.empty() && sp.status.empty(), "Rep is to read: A and right do nothing");
        sp.row = row_index(sp.mods[0], L"set_spots");
        page_act(sp, kRight, st_env, t);
        check(read_file(st_json).value_or("") ==
                  "{\"set_accept\":3,\"set_cops\":2,\"set_rivals\":2,\"set_rubber\":false,\"set_sound\":4,\"set_spots\":4}",
              "Race Spots to Often: its number in the file, the rest as it was");
        check(sent.size() == 1 && sent[0].first == "street_race:settings" &&
                  sent[0].second == "{\"spots\":4,\"rivals\":2,\"accept\":3,\"cops\":2,\"rubber\":false,\"sound\":4}",
              "the change goes to the race script");
        check(sp.status == "Race Spots is now Often. Street Scene takes it when you're back in the game." &&
                  sp.tone == kGood && sp.mods[0].rows.back().kind == Row::kUndo,
              "the page says so, and Undo changes is there");
        sp.row = row_index(sp.mods[0], L"set_rubber");
        page_act(sp, kAccept, st_env, t);
        check(read_file(st_json).value_or("").find("\"set_rubber\":true") != std::string::npos && sent.size() == 2 &&
                  sent[1].second.find("\"rubber\":true") != std::string::npos &&
                  sp.status == "Rubber Banding is now On. Street Scene takes it when you're back in the game.",
              "Rubber Banding on: true in the file and to the race script");
        sp.row = row_index(sp.mods[0], L"call");
        page_act(sp, kAccept, st_env, t);
        check(sent.size() == 3 && sent[2].first == "street_race:call" && sent[2].second.empty() &&
                  sp.status.find("Racers pull up right behind you once you're back in the game.") == 0,
              "Call for a Race goes to the race script");
        sp.row = static_cast<int>(sp.mods[0].rows.size()) - 1;
        page_act(sp, kAccept, st_env, t);
        page_act(sp, kAccept, st_env, t + 1.0);
        check(read_file(st_json).value_or("") == street_kept && sent.size() == 4 &&
                  sent[3].first == "street_race:settings" && sent[3].second == street_payload(street_kept),
              "Undo changes: the file as it was, and the race script gets it");
        check(row_named(sp.mods[0], L"set_spots")->text == L"Normal" && row_named(sp.mods[0], L"set_rubber")->text == L"0" &&
                  sp.status.find("Street Scene takes it when you're back in the game.") != std::string::npos,
              "and the rows show it");

        // Not running: Call for a Race says so and sends nothing.
        Page off = sp;
        off.mods[0].running = false;
        off.mods[0].state = "Not running: VISE's scripts plugin isn't loaded";
        off.row = row_index(off.mods[0], L"call");
        page_act(off, kAccept, st_env, t);
        check(sent.size() == 4 && off.tone == kWarn && off.status.find("isn't running") != std::string::npos,
              "Call for a Race with Street Scene not running: said, not sent");

        // No file yet: the defaults, and a change makes the file (and .data).
        remove_folder(st_runner + L"\\scripts\\.data");
        Env fresh_env = street_env(L"fresh_backups");
        Page fresh;
        fresh.mods = find_mods(st_at, fresh_env);
        check(row_named(fresh.mods[0], L"set_spots")->text == L"Normal" &&
                  row_named(fresh.mods[0], L"set_rubber")->text == L"1",
              "no file yet: its phone app's defaults");
        fresh.in_rows = true;
        fresh.row = row_index(fresh.mods[0], L"set_cops");
        page_act(fresh, kLeft, fresh_env, t);
        check(read_file(st_json).value_or("") == "{\"set_cops\":2}" && fresh.mods[0].rows.back().kind != Row::kUndo &&
                  sent.size() == 5 && sent[4].second == "{\"spots\":3,\"rivals\":3,\"accept\":2,\"cops\":2,\"rubber\":true,\"sound\":3}",
              "a change makes the file; nothing to undo");

        // A file that isn't JSON: the defaults (said in the log); a change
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
        bad.in_rows = true;
        bad.row = row_index(bad.mods[0], L"set_sound");
        page_act(bad, kRight, bad_env, t);
        check(read_file(st_json).value_or("") == "{\"set_sound\":4}" && bad.mods[0].rows.back().kind == Row::kUndo,
              "a change replaces it");
        bad.row = static_cast<int>(bad.mods[0].rows.size()) - 1;
        page_act(bad, kAccept, bad_env, t);
        page_act(bad, kAccept, bad_env, t + 1.0);
        check(read_file(st_json).value_or("") == "{oops" && sent.back().second == street_payload(""),
              "and Undo changes puts it back (the race script gets the defaults)");
        write_file(st_json, street_kept);
    }

    // --- the page ---
    Page page;
    page.root = user;
    page.layouts = env.layouts;
    page.mods = found;
    double now = 100.0;
    {
        // The list.
        page.mod = mod_index(page, "Living");
        page_act(page, kAccept, env, now);
        check(!page.in_rows && page.status == "It has no settings file the page can find.",
              "A on a mod without settings: why, and the list stays");
        page_act(page, kDown, env, now);
        check(page.mod == mod_index(page, "Lonely Mod") && page.status.empty(), "down: the next mod");

        // Toasts: choices, numbers, a key held with others, text, undo.
        const std::wstring toasts_ini = larp + L"\\toasts\\config.ini";
        page.mod = mod_index(page, "Toasts");
        ModRow& t = page.mods[static_cast<std::size_t>(page.mod)];
        page_act(page, kAccept, env, now);
        check(page.in_rows && page.row == row_index(t, L"language"), "A on a mod: its first setting");
        page_act(page, kRight, env, now);
        check(value_in(toasts_ini, L"", L"language") == L"en" &&
                  file_text(toasts_ini).find("\nlanguage = en\n") != std::string::npos && page.tone == kGood &&
                  page.status.find("may take it only when the game starts again") != std::string::npos,
              "right: the next choice, written with the file's spaces; the page says it may need a restart");
        page_act(page, kLeft, env, now);
        page_act(page, kLeft, env, now);
        check(value_in(toasts_ini, L"", L"language") == L"fi", "left from the first choice: the last");
        page_act(page, kDown, env, now);
        page_act(page, kAccept, env, now);
        check(value_in(toasts_ini, L"", L"theme") == L"dark", "A on a choice: the next one");
        page.row = row_index(t, L"volume");
        page_act(page, kRight, env, now);
        check(value_in(toasts_ini, L"", L"volume") == L"81", "right on a number: one step up");
        page.repeats = 25;
        page_act(page, kRight, env, now);
        page_act(page, kRight, env, now);
        page.repeats = 0;
        check(value_in(toasts_ini, L"", L"volume") == L"100" && page.status.find("highest") == std::string::npos,
              "held long: ten steps at once, up to its highest");
        page_act(page, kRight, env, now);
        check(value_in(toasts_ini, L"", L"volume") == L"100" && page.status.find("highest") != std::string::npos,
              "at its highest it stays, and says so");
        page.row = row_index(t, L"scale");
        page_act(page, kRight, env, now);
        check(value_in(toasts_ini, L"", L"scale") == L"1.1", "a number with a decimal: steps of 0.1");
        page.row = row_index(t, L"seconds");
        for (int i = 0; i < 40; ++i)
            page_act(page, kLeft, env, now);
        check(value_in(toasts_ini, L"", L"seconds") == L"2.0", "down to its lowest, 2");
        page.row = row_index(t, L"key");
        page_act(page, kAccept, env, now);
        check(page.capture, "A on a key: waits for one");
        page_key(page, VK_LCONTROL, VISE_KEY_MOD_CTRL, env);
        check(page.capture, "Ctrl alone: still waiting");
        page_key(page, 'J', VISE_KEY_MOD_CTRL | VISE_KEY_MOD_SHIFT, env);
        check(!page.capture && value_in(toasts_ini, L"", L"key") == L"Ctrl+Shift+J" &&
                  shown(*row_named(t, L"key"), env.layouts) == "Ctrl+Shift+J",
              "keys held together, as the mod writes them");
        page_act(page, kAccept, env, now);
        page_key(page, VK_F7, 0, env);
        check(page.capture && page.tone == kWarn, "F7 refused");
        page_key(page, VK_F12, 0, env);
        check(!page.capture && value_in(toasts_ini, L"", L"key") == L"F12", "F12 alone");
        page.row = row_index(t, L"pad");
        page_act(page, kAccept, env, now);
        check(page.status.find("can't type text") != std::string::npos && value_in(toasts_ini, L"", L"pad") == L"LB+RB+Down",
              "text: the page says where to change it");
        // Undo changes: the file back as it was.
        check(t.rows.back().kind == Row::kUndo && backed_up(env, toasts_ini), "the first change kept a copy: Undo changes");
        page.row = static_cast<int>(t.rows.size()) - 1;
        page_act(page, kAccept, env, now);
        check(page.confirm_until > now && file_text(toasts_ini) != kToasts, "Undo asks for a second press");
        page_act(page, kAccept, env, now + 1.0);
        check(file_text(toasts_ini) == kToasts && value_in(toasts_ini, L"", L"language") == L"auto" &&
                  shown(*row_named(t, L"language"), env.layouts) == "auto" && t.rows.back().kind == Row::kUndo,
              "the second press puts the file back as it was, byte for byte");
        page_act(page, kBack, env, now);
        check(!page.in_rows && !page.close, "B: back to the list");

        // Weather: keys in the names the mod's notes give.
        const std::wstring weather_ini = user + L"\\Weather.ini";
        page.mod = mod_index(page, "Weather");
        ModRow& w = page.mods[static_cast<std::size_t>(page.mod)];
        page_act(page, kAccept, env, now);
        check(page.row == row_index(w, L"enabled"), "the first setting under the first heading");
        page_act(page, kAccept, env, now);
        check(value_in(weather_ini, L"weather", L"enabled") == L"0" &&
                  page.status == "Enabled is now Off. Weather takes it when the game starts again.",
              "a toggle: on to off, and the mod takes it when the game starts again");
        page.row = row_index(w, L"variance");
        page_act(page, kRight, env, now);
        check(value_in(weather_ini, L"weather", L"variance") == L"low" &&
                  page.status.find("(each lasts 3 to 8 hours)") != std::string::npos,
              "after the last choice the first, and what it means");
        page.row = row_index(w, L"key_next_weather");
        const auto press = [&](uint32_t vk) {
            page_act(page, kAccept, env, now);
            page_key(page, vk, 0, env);
            return value_in(weather_ini, L"dev", L"key_next_weather");
        };
        check(press(VK_HOME) == L"Home" && press('J') == L"0x4A" && press(VK_F11) == L"F11" && press(VK_F13) == L"0x7C" &&
                  press(VK_NUMPAD5) == L"NumPad5" && press(VK_DELETE) == L"Delete",
              "a key as the mod's notes name keys: Home, J as 0x4A, F11, F13 as 0x7C, NumPad5, Delete");
        check(press(VK_NEXT) == L"PageDown" && value_in(weather_ini, L"dev", L"key_storm") == L"Delete" &&
                  page.status.find("Storm key took Del") != std::string::npos,
              "a key another key of the mod has: they swap");
        check(press(VK_INSERT) == L"PageDown" && page.capture && page.status.find("VISE") != std::string::npos,
              "Insert is VISE's menu key");
        page_key(page, VK_ESCAPE, 0, env);
        check(!page.capture, "Esc cancels the wait");
        page.row = row_index(w, L"force");
        page_act(page, kUp, env, now);
        check(page.row == row_index(w, L"variance"), "up: the setting above");
        page.row = row_index(w, L"key_next_weather");
        page_act(page, kUp, env, now);
        check(page.row == row_index(w, L"force"), "up over a heading: the setting above it");
        page_act(page, kBack, env, now);

        // Phone Wallpaper: modsettings.ini's keys, and its other settings.
        const std::wstring pw_ini = user + L"\\PhoneWallpaper\\PhoneWallpaper.ini";
        page.mod = mod_index(page, "Phone Wallpaper");
        ModRow& pw = page.mods[static_cast<std::size_t>(page.mod)];
        page_act(page, kAccept, env, now);
        page_act(page, kDown, env, now);
        page_act(page, kAccept, env, now);
        check(page.capture && page.status.find("Move left") != std::string::npos, "A on a key: waits for one");
        page_key(page, VK_RETURN, 0, env);
        check(page.capture && page.status.find("A button") != std::string::npos, "Enter is refused as the game's A button");
        page_key(page, 'H', VISE_KEY_MOD_SHIFT, env);
        check(!page.capture && pw.rows[1].vk == 'H' && pw.rows[1].held == 0 &&
                  lookup(read_pairs(file_text(pw_ini)), L"move_left_key") == L"H" &&
                  page.status.find("Headlights") != std::string::npos &&
                  page.status.find("when the game starts") == std::string::npos,
              "H for Move left (Shift ignored), the game's Headlights said, taken at once");
        page_act(page, kAccept, env, now);
        page_key(page, 'O', 0, env);
        check(lookup(read_pairs(file_text(pw_ini)), L"move_left_key") == L"O" &&
                  lookup(read_pairs(file_text(pw_ini)), L"zoom_in_key") == L"H" &&
                  page.status.find("Zoom in took H") != std::string::npos,
              "a key another key has is swapped with it");
        page_act(page, kExtra, env, now);
        check(pw.rows[1].vk == 'J' && lookup(read_pairs(file_text(pw_ini)), L"move_left_key") == L"J",
              "X gives a key its default");
        if (!finnish.empty()) {
            page.row = 7;
            page_act(page, kAccept, env, now);
            page_key(page, VK_OEM_7, 0, env);
            check(lookup(read_pairs(file_text(pw_ini)), L"fit_key") == L"Ä" && pw.rows[7].vk == VK_OEM_7,
                  "a key named by its character is written as it (\xC3\x84)");
        }
        page.row = row_index(pw, L"aspect");
        page_act(page, kRight, env, now);
        check(lookup(read_pairs(file_text(pw_ini)), L"aspect") == L"0.65" &&
                  page.status.find("takes it when the game starts again") != std::string::npos,
              "its other settings: aspect up a step, taken when the game starts");
        page.row = row_index(pw, L"camera");
        page_act(page, kAccept, env, now);
        check(lookup(read_pairs(file_text(pw_ini)), L"camera") == L"0" && page.status.find("Camera is now Off.") == 0,
              "camera off");
        int defaults = -1;
        for (std::size_t i = 0; i < pw.rows.size(); ++i) {
            if (pw.rows[i].kind == Row::kDefaults)
                defaults = static_cast<int>(i);
        }
        page.row = defaults;
        page_act(page, kAccept, env, now);
        page_act(page, kAccept, env, now + 1.0);
        const Pairs restored = read_pairs(file_text(pw_ini));
        check(lookup(restored, L"zoom_in_key") == L"O" && lookup(restored, L"fit_key") == L"Ö" &&
                  lookup(restored, L"camera") == L"0" && page.tone == kGood,
              "Restore default keys: the keys only");
        check(pw.rows.back().kind == Row::kUndo, "Undo changes after Restore default keys");
        page_act(page, kBack, env, now);

        // Lonely Mod: refused key, not live.
        page.mod = mod_index(page, "Lonely Mod");
        page_act(page, kAccept, env, now);
        page_act(page, kAccept, env, now);
        page_key(page, 'H', 0, env);
        check(page.capture && page.status.find("can't use H") != std::string::npos, "a key the mod refuses");
        page_key(page, 'B', 0, env);
        check(!page.capture && page.status.find("when the game starts again") != std::string::npos &&
                  lookup(read_pairs(file_text(user + L"\\Lonely\\lonely.ini")), L"go") == L"B",
              "a mod that isn't live: its new settings file, and the page says when it takes it");
        {
            Page menu = page;
            page_act(menu, kAccept, env, now);
            page_act(menu, kClose, env, now);
            check(menu.close && !menu.capture, "Menu closes the page, even while it waits for a key");
        }
        // Other mods with the same key.
        page.mod = mod_index(page, "Editor");
        ModRow& ed = page.mods[static_cast<std::size_t>(page.mod)];
        page_act(page, kAccept, env, now);
        page.row = row_index(ed, L"editor_key");
        page_act(page, kAccept, env, now);
        page_key(page, 'B', 0, env);
        check(value_in(runner + L"\\plugins\\editor.ini", L"", L"editor_key") == L"0x42" &&
                  page.status.find("Lonely Mod uses it too (Go)") != std::string::npos &&
                  page.status.find("takes it") == std::string::npos,
              "a key another mod has is said; a mod that reads again takes it at once");
        page.row = row_index(ed, L"copy_mode");
        page_act(page, kRight, env, now);
        check(page.status == "Copy mode is now 1 (clothes).", "a numbered choice and what it means");
        check(repeats(page, kUp) && !repeats(page, kLeft), "left and right don't repeat on a choice");
        page.row = row_index(ed, L"period");
        check(repeats(page, kRight), "they repeat on a number");
        page_act(page, kBack, env, now);
        page_act(page, kBack, env, now);
        check(page.close, "B in the list closes the page");
        check(!logged.empty(), "changes are logged");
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

    // --- drawing ---
    if (argc >= 2) {
        const std::wstring out = argv[1];
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        ComPtr<IWICImagingFactory> factory;
        CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
        TestText gdi;
        write_file(larp + L"\\toasts\\config.ini", kToasts);
        write_file(user + L"\\Weather.ini", kWeather);
        write_file(runner + L"\\plugins\\editor.ini", kEditor);
        write_file(user + L"\\PhoneWallpaper\\PhoneWallpaper.ini", kSettingsMore);
        Page base;
        base.root = user;
        base.layouts = env.layouts;
        base.back_key = "Backspace";   // as under VODKA, where Esc is Menu
        base.mods = find_mods(at, env);
        const auto paint_one = [&](Page& pg, int w, int h, const std::wstring& name, bool backdrop) {
            TestCanvas canvas(w, h);
            const PageLayout L = draw_page(test_painter(canvas, gdi, backdrop), static_cast<float>(w),
                                           static_cast<float>(h), pg, 100.0);
            bool covered = true;
            for (std::size_t i = 0; i < canvas.rgba.size() && covered; i += 4)
                covered = !(canvas.rgba[i] == 20 && canvas.rgba[i + 1] == 160 && canvas.rgba[i + 2] == 60);
            check(covered, "the page hides the pause menu");
            const Box screen{0, 0, static_cast<double>(w), static_cast<double>(h)};
            bool in = inside(L.panel, screen) && inside(L.list, screen) && inside(L.hints, screen);
            for (const Box& b : L.rows)
                in = in && inside(b, screen);
            check(in, "the page's parts are on the screen");
            check(!overlap(L.list, L.panel) && !overlap(L.hints, L.panel) &&
                      (L.info.h == 0.0 || !overlap(L.info, L.hints)),
                  "the list, the panel, the status lines and the hints apart");
            bool rows_fit = true;
            for (const Box& b : L.rows)
                rows_fit = rows_fit && (L.info.h == 0.0 || b.y + b.h <= L.info.y + 1.0);
            check(rows_fit, "the settings end above the status lines");
            check(save_png(factory.Get(), out + L"\\" + name + L".png", canvas.rgba, static_cast<UINT>(w),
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
        const auto open = [&](const char* mod, const wchar_t* row) {
            Page p = base;
            p.mod = mod_index(p, mod);
            p.in_rows = true;
            p.row = row_index(p.mods[static_cast<std::size_t>(p.mod)], row);
            return p;
        };
        Page toasts = open("Toasts", L"theme");
        paint_one(toasts, 1920, 1080, L"toasts_choice", true);
        Page scale = open("Toasts", L"scale");
        paint_one(scale, 1920, 1080, L"toasts_number", true);
        Page weather = open("Weather", L"key_storm");
        paint_one(weather, 1920, 1080, L"weather_keys_scrolled", true);
        Page waiting = open("Weather", L"key_next_weather");
        waiting.capture = true;
        say(waiting, "Press a key for Next weather key. B or Backspace cancels.", kPlain);
        paint_one(waiting, 1920, 1080, L"weather_capture", true);
        Page editor = open("Editor", L"stock");
        paint_one(editor, 1920, 1080, L"editor_scrolled", true);
        check(editor.row_top > 0, "a long list of settings scrolls to the highlight");
        Page pw = open("Phone Wallpaper", L"camera");
        paint_one(pw, 1920, 1080, L"pw_more_settings", true);
        Page pw_keys = open("Phone Wallpaper", L"move_left_key");
        say(pw_keys, "Move left is now H. The game also uses H for Headlights under VODKA.", kGood);
        paint_one(pw_keys, 2560, 1440, L"pw_done_1440p", true);
        Page refused = open("Phone Wallpaper", L"move_left_key");
        refused.capture = true;
        say(refused, "Enter is the game's A button under VODKA. Pick another key.", kWarn);
        paint_one(refused, 1280, 720, L"pw_refused_720p", true);
        Page script = base;
        script.mod = mod_index(script, "Street Scene");
        paint_one(script, 1920, 1080, L"street_scene", true);
        // Street Scene's own rows (2.1.0).
        Page street = base;
        street.mod = mod_index(street, "Street Scene");
        street.mods[static_cast<std::size_t>(street.mod)] = find_mods(st_at, st_env)[0];
        ModRow& street_mod = street.mods[static_cast<std::size_t>(street.mod)];
        paint_one(street, 1920, 1080, L"street_list", true);
        street.in_rows = true;
        street.row = row_index(street_mod, L"call");
        paint_one(street, 1920, 1080, L"street_call", true);
        street.row = row_index(street_mod, L"set_spots");
        say(street, "Race Spots is now Often. Street Scene takes it when you're back in the game.", kGood);
        paint_one(street, 1920, 1080, L"street_changed", true);
        street.status.clear();
        street.row = static_cast<int>(street_mod.rows.size()) - 2;
        paint_one(street, 1920, 1080, L"street_how_to", true);
        street.row = 1;
        paint_one(street, 1280, 720, L"street_rep_720p", true);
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
        many.mod = static_cast<int>(many.mods.size()) - 1;
        paint_one(many, 1920, 1080, L"many_mods", true);
        check(many.mod_top > 0, "a long list of mods scrolls to the highlight");
        factory.Reset();
        CoUninitialize();
    }
    remove_folder(root);
    std::printf("%s (%d failed)\n", failures ? "FAILED" : "all passed", failures);
    return failures ? 1 : 0;
}

#endif
