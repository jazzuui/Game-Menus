// Start Menu 1.8.0: a VODKA mod. A Start game / Saves / Settings / Mods /
// Quit menu under the game's logo, in place of the game's start screen.
//
// What it does
//   VODKA starts the game on its start screen (-skipToIIS): a navy screen
//   with ACCOUNT PICKER (F) and PLAYER (Shift) at the bottom right, where
//   Enter, Shift or a click starts the game. From the moment the game's
//   window appears, this mod covers it with a menu at the left middle, on a
//   darkened picture (StartMenu\background.jpg beside the mod), under the
//   game's logo (StartMenu\logo.png, with its own transparency; without
//   it, no logo), the logo and the rows together in the window's middle:
//     Start game   starts the game: once the start screen is up, the mod
//                  presses A for the game (Enter, which VODKA's bindings.ini
//                  binds to A), shows "Loading" meanwhile and steps aside
//                  when the game's loading screen comes. While VODKA's
//                  shader progress is up it waits, so the game starts with
//                  its pipelines made; Esc goes back to the menu
//                  meanwhile. Under it: the playthrough
//                  it goes on with, its newest save's mission and its story
//                  % ("Playthrough 1  ·  A Quiet Beginning  ·  12%").
//     Saves        the playthroughs: each a story of its own, with its own
//                  story saves (autosave and manual saves), its name (F2
//                  renames it), story %, newest save and when. One picked
//                  is made current at Start game: the game sees only its
//                  saves, its in-game Load and Save as ever. New
//                  playthrough starts the story from the beginning. Game
//                  settings, achievements and mods are shared. Its rows
//                  in a slightly smaller type than the menu's; its keys at
//                  the bottom right, each in a small box.
//     Settings     nothing yet (a place for the game's settings later).
//     Mods         opens Manage Mods' page in the menu, in the menu's look,
//                  to turn mods on or off and change their settings before
//                  the game loads; its Save & Restart closes the game and
//                  Manage Mods starts it again with the changes. Only with
//                  Manage Mods 3.4.0 or later (a VISE plugin); without it
//                  the row isn't there. (Called Manage Mods up to 1.7.0; the
//                  row in the pause menu is "Mods" too from Manage Mods
//                  3.10.0 on.)
//     Quit         closes the game without starting it, as closing its
//                  window does.
//   Keys: Up/Down or W/S move; Enter, Space or Shift picks; Esc goes back
//   from the Saves page, and from Start game while it waits; Alt+F4 quits.
//   The mouse: point and click. The menu is for the keyboard and the mouse: a
//   controller does nothing in it (up to 1.5.1 one did), nor does it reach
//   the game behind it.
//   The port the game runs in shows small at the top right with its version
//   ("VODKA CONTINUED 1.1.3", "VODKA 0.8.1"), read anew at every start.
//   While the title's shaders are prepared, VODKA shows its progress at the
//   top middle of the game's picture ("Loading shaders from the cache",
//   "N of M pipelines ready" and a bar), where the menu would cover it: the
//   menu shows that card in the same place until VODKA takes it away, and
//   Start game waits for that.
//
// How
//   A DLL in VODKA's mods folder (the one the launcher names in
//   LARP_MODS_DIR, else mods beside vodka.exe), which VODKA loads before the
//   game starts. No VISE; vodka.exe isn't changed on disk.
//   - The menu is a window of its own, laid exactly over the game window's
//     picture. It is a tool window, which VODKA never takes for the game's
//     (larp-gpu host.rs, title_window), and has no taskbar button.
//   - VODKA takes any window of its process in front as the game's: the
//     menu's keys would reach the game, and VODKA could hold the mouse
//     pointer for looking around. So while the menu is up, three entries of
//     vodka.exe's import table point at the mod (larp-hle gameinput.rs,
//     gameinput/mnk.rs): GetForegroundWindow answers another program's
//     window (VODKA sees the game as after Alt-Tab), GetAsyncKeyState no key
//     or mouse button down, XInputGetState Xbox controllers at rest. They
//     are put back when the menu has gone. PhoneWallpaper holds the game's
//     input the same way.
//   - The start screen is recognised in the game window's picture
//     (PrintWindow): black while the game starts, then navy with white
//     prompts at the bottom right, then the loading screen's artwork once A
//     is pressed. Start game presses A only while that screen is up and a
//     window of the game is in front: for 250 ms, VODKA sees the menu in
//     front and Enter down. Again after 4 s if the
//     screen stays, 6 times at most. The menu steps aside once the screen
//     has changed.
//   - VODKA's shader progress card is found in the same pictures: a dark
//     panel at the top middle on the game's flat black or navy. While it is
//     there, the picture is taken every 0.25 s and the card copied into the
//     menu, its rounded corners over the menu's picture.
//   - Start game waits while that card is up: A is pressed once it has been
//     gone for a second. VODKA takes it away when its startup queue has been
//     empty for 3 s (larp-gpu pipeline/make.rs, progress). Only the progress
//     is waited for, by its size: VODKA's warnings and its limiter bar come
//     in the same place. One that looks the same for 3 minutes is stuck:
//     Start game goes on without it.
//   - Manage Mods' page: the menu finds ManageMods.asi's exports among the
//     process's modules (ManageModsStartApi answering 1, and the rest). The
//     page draws itself on the menu's picture and hears the menu's keys
//     and mouse while it is open (all its buttons: Manage Mods 3.9.0 and
//     later), all on the menu's thread. On
//     Save & Restart Manage Mods starts its helper, which waits for the game
//     to end and starts it again; the menu closes the game as Quit does.
//   - The port's name and version: the program's own, where its version
//     resource names them (Vodka Continued's: "Vodka Continued", "1.1.3").
//     More than one port runs as vodka.exe, though, and that has none. But
//     the launcher builds such a port in its source's folder: vodka.exe is
//     <checkout>\target\<profile>\. So the name
//     is that of the repository the checkout came from (.git\config, origin),
//     else of the launcher's folder for the port (sources\vodka), else the
//     program's own. The version is the source's, which the port itself
//     shows: apps\larp\Cargo.toml ([package] version), else the launcher's
//     record beside it (.launcher-source, tag=v0.8.1); neither: the name alone.
//   - Playthroughs: see "playthroughs" below. The story % comes from Start
//     Menu Progress (StartMenuProgress.asi, a VISE plugin, optional).
//   - If the start screen doesn't come (within 10 minutes of Start game, the
//     time VODKA's progress is up not counted, or the game shows something
//     else for a minute before it), the menu steps aside and the game is as
//     it is without the mod.
//   Limits: a PlayStation controller (VODKA reads it over HID) and every
//   controller with SDL3.dll beside vodka.exe still reach the game while the
//   menu is up. Mods that read keys themselves (VISE's) still see them.
//
// StartMenu\StartMenu.log, beside the mod, says what happened.

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define WINVER 0x0A00
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <share.h>
#include <wincodec.h>
#include <xinput.h>
#include <psapi.h>
#ifdef STARTMENU_TEST
#include <dwmapi.h>
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <climits>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "playthrough_files.h"   // the story saves and the playthroughs' folders, shared with Start Menu Progress

#ifndef PW_RENDERFULLCONTENT
#define PW_RENDERFULLCONTENT 0x00000002
#endif

namespace {

constexpr char kVersion[] = "1.8.0";
constexpr wchar_t kWindowClass[] = L"StartMenuWindow";

HMODULE g_module = nullptr;   // this DLL (the test program in tests)
std::wstring g_folder;        // the mod's folder: <mods>\StartMenu

#ifdef STARTMENU_TEST
// Tests: windows kept off the desktop (DWM cloaks them; they still draw).
bool g_test_cloak = false;
void test_cloak(HWND w)
{
    BOOL on = TRUE;
    if (g_test_cloak)
        DwmSetWindowAttribute(w, DWMWA_CLOAK, &on, sizeof(on));
}
#endif

// ------------------------------------------------------------------ the log --
std::mutex g_log_mutex;
FILE* g_log = nullptr;
const uint64_t g_t0 = GetTickCount64();

void log_line(const char* format, ...)
{
    std::lock_guard<std::mutex> lock(g_log_mutex);
    FILE* out = g_log;
#ifdef STARTMENU_TEST
    if (!out)
        out = stdout;
#endif
    if (!out)
        return;
    SYSTEMTIME st{};
    GetLocalTime(&st);
    std::fprintf(out, "%02u:%02u:%02u.%03u +%.3fs  ", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds,
                 double(GetTickCount64() - g_t0) / 1000.0);
    va_list args;
    va_start(args, format);
    std::vfprintf(out, format, args);
    va_end(args);
    std::fputc('\n', out);
    std::fflush(out);
}

std::string utf8(const std::wstring& text)
{
    if (text.empty())
        return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0, nullptr, nullptr);
    std::string out(size_t(std::max(n, 0)), '\0');
    if (n > 0)
        WideCharToMultiByte(CP_UTF8, 0, text.data(), int(text.size()), out.data(), n, nullptr, nullptr);
    return out;
}

std::wstring module_path(HMODULE module)
{
    std::wstring path(32768, L'\0');
    path.resize(GetModuleFileNameW(module, path.data(), DWORD(path.size())));
    return path;
}

std::wstring folder_of(const std::wstring& path)
{
    const size_t slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? L"." : path.substr(0, slash);
}

std::wstring file_name(const std::wstring& path)
{
    const size_t slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? path : path.substr(slash + 1);
}

// ------------------------------------------------- holding the game's input --
// vodka.exe calls GetForegroundWindow and GetAsyncKeyState (user32.dll) and
// XInputGetState (xinput1_4.dll) through its import table. While the menu is
// up those entries point here; otherwise these functions pass through. A mod
// that points an entry elsewhere after this one finds these functions there
// and calls them: they stay in place then, passing through.

using KeyFn = SHORT(WINAPI*)(int);
using FrontFn = HWND(WINAPI*)();
using PadFn = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);

std::atomic<bool> g_holding{false};
std::atomic<uint64_t> g_press_until{0};   // GetTickCount64: the press for the game lasts until then
std::atomic<uint32_t> g_pad_epoch{0};     // moves the packet numbers when the hold starts or ends
std::atomic<HWND> g_elsewhere{nullptr};   // the window VODKA is told is in front
std::atomic<KeyFn> g_key_was{nullptr};    // what the entries held before
std::atomic<FrontFn> g_front_was{nullptr};
std::atomic<PadFn> g_pad_was{nullptr};
KeyFn g_key_real = nullptr;               // user32's own
FrontFn g_front_real = nullptr;

struct Slot {
    void** at;
    void* was;
    void* ours;
    const char* name;
    bool told;
};
std::vector<Slot> g_slots;   // the entries pointed here

bool pressing()
{
    return GetTickCount64() < g_press_until.load(std::memory_order_relaxed);
}

void find_user32()
{
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (!user32)
        user32 = LoadLibraryW(L"user32.dll");
    if (!user32)
        return;
    g_key_real = reinterpret_cast<KeyFn>(GetProcAddress(user32, "GetAsyncKeyState"));
    g_front_real = reinterpret_cast<FrontFn>(GetProcAddress(user32, "GetForegroundWindow"));
}

// The window in front, whatever the entries say.
HWND real_front()
{
    if (!g_front_real)
        find_user32();
    return g_front_real ? g_front_real() : nullptr;
}

SHORT WINAPI held_key(int vk)
{
    if (g_holding.load(std::memory_order_relaxed))
        return vk == VK_RETURN && pressing() ? SHORT(-32768) : SHORT(0);
    KeyFn was = g_key_was.load(std::memory_order_relaxed);
    if (!was || was == &held_key)
        was = g_key_real;
    return was && was != &held_key ? was(vk) : SHORT(0);
}

HWND WINAPI held_front()
{
    if (g_holding.load(std::memory_order_relaxed))
        return pressing() ? real_front() : g_elsewhere.load(std::memory_order_relaxed);
    FrontFn was = g_front_was.load(std::memory_order_relaxed);
    if (!was || was == &held_front)
        was = g_front_real;
    return was && was != &held_front ? was() : nullptr;
}

// A controller: at rest while the menu is up.
DWORD WINAPI held_pad(DWORD index, XINPUT_STATE* state)
{
    const PadFn was = g_pad_was.load(std::memory_order_relaxed);
    if (!was || was == &held_pad)
        return ERROR_DEVICE_NOT_CONNECTED;
    const DWORD result = was(index, state);
    if (result == ERROR_SUCCESS && state) {
        if (g_holding.load(std::memory_order_relaxed))
            state->Gamepad = XINPUT_GAMEPAD{};
        // A packet number of its own whenever the hold changes the answer.
        state->dwPacketNumber += g_pad_epoch.load(std::memory_order_relaxed);
    }
    return result;
}

// The import table entries through which `module` calls `name` of `dll`: by
// that name, or any entry holding `now` (its address). From PhoneWallpaper.
std::vector<void**> import_slots(HMODULE module, const char* dll, const char* name, const void* now)
{
    std::vector<void**> slots;
    auto* const base = reinterpret_cast<uint8_t*>(module);
    if (!base)
        return slots;
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        return slots;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR_MAGIC)
        return slots;
    const IMAGE_DATA_DIRECTORY& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress || dir.Size < sizeof(IMAGE_IMPORT_DESCRIPTOR))
        return slots;
    for (auto* d = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); d->Name; ++d) {
        const bool from_dll = _stricmp(reinterpret_cast<const char*>(base + d->Name), dll) == 0;
        auto* const iat = reinterpret_cast<IMAGE_THUNK_DATA*>(base + d->FirstThunk);
        const auto* const names =
            d->OriginalFirstThunk ? reinterpret_cast<const IMAGE_THUNK_DATA*>(base + d->OriginalFirstThunk) : nullptr;
        for (size_t i = 0; iat[i].u1.Function; ++i) {
            bool match = now && reinterpret_cast<const void*>(iat[i].u1.Function) == now;
            if (!match && from_dll && names && names[i].u1.AddressOfData && !IMAGE_SNAP_BY_ORDINAL(names[i].u1.Ordinal)) {
                const auto* by_name = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + names[i].u1.AddressOfData);
                match = std::strcmp(reinterpret_cast<const char*>(by_name->Name), name) == 0;
            }
            if (match)
                slots.push_back(reinterpret_cast<void**>(&iat[i].u1.Function));
        }
    }
    return slots;
}

bool set_slot(void** slot, void* value)
{
    DWORD old = 0;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old))
        return false;
    InterlockedExchangePointer(slot, value);
    DWORD ignored = 0;
    VirtualProtect(slot, sizeof(void*), old, &ignored);
    return true;
}

template <class Fn>
int point_entries(HMODULE module, const char* dll, const char* name, void* now, void* ours, std::atomic<Fn>& was_out)
{
    int pointed = 0;
    for (void** slot : import_slots(module, dll, name, now)) {
        void* const was = *slot;
        if (was == ours)
            continue;
        if (!was_out.load())
            was_out.store(reinterpret_cast<Fn>(was));
        if (!set_slot(slot, ours)) {
            log_line("could not point an import entry for %s at the mod (error %lu)", name, GetLastError());
            continue;
        }
        g_slots.push_back(Slot{slot, was, ours, name, false});
        ++pointed;
    }
    return pointed;
}

void set_holding(bool on)
{
    if (g_holding.exchange(on) != on)
        g_pad_epoch.fetch_add(1);
}

// Holds the game's input from now on. False: VODKA would still see keys or
// the menu in front (the menu works, but so does the game).
bool hold_input()
{
    find_user32();
    // Another program's window: Explorer's desktop, else the desktop itself.
    HWND elsewhere = GetShellWindow();
    DWORD pid = 0;
    if (elsewhere)
        GetWindowThreadProcessId(elsewhere, &pid);
    if (!elsewhere || pid == GetCurrentProcessId())
        elsewhere = GetDesktopWindow();
    g_elsewhere.store(elsewhere);
    HMODULE exe = GetModuleHandleW(nullptr);
    HMODULE xinput = GetModuleHandleW(L"xinput1_4.dll");
    void* const pad_now = xinput ? reinterpret_cast<void*>(GetProcAddress(xinput, "XInputGetState")) : nullptr;
    set_holding(true);
    const int fronts = point_entries<FrontFn>(exe, "user32.dll", "GetForegroundWindow",
                                              reinterpret_cast<void*>(g_front_real),
                                              reinterpret_cast<void*>(&held_front), g_front_was);
    const int keys = point_entries<KeyFn>(exe, "user32.dll", "GetAsyncKeyState", reinterpret_cast<void*>(g_key_real),
                                          reinterpret_cast<void*>(&held_key), g_key_was);
    const int pads = point_entries<PadFn>(exe, "xinput1_4.dll", "XInputGetState", pad_now,
                                          reinterpret_cast<void*>(&held_pad), g_pad_was);
    log_line("holding the game's input: import entries of %s pointed at the mod: GetForegroundWindow %d, "
             "GetAsyncKeyState %d, XInputGetState %d",
             utf8(file_name(module_path(nullptr))).c_str(), fronts, keys, pads);
    if (!fronts)
        log_line("no GetForegroundWindow entry: VODKA sees the menu as the game's window");
    if (!keys)
        log_line("no GetAsyncKeyState entry: the game sees the menu's keys too, and Start game can't press A");
    if (!pads)
        log_line("no XInputGetState entry: an Xbox controller reaches the game too");
    return fronts > 0 && keys > 0;
}

// Lets go of the game's input: the entries pointed here are put back; those
// another mod has pointed elsewhere since stay, passing through.
void let_go_input()
{
    set_holding(false);
    g_press_until.store(0);
    int back = 0, left = 0;
    for (const Slot& s : g_slots) {
        if (*s.at == s.ours && set_slot(s.at, s.was))
            ++back;
        else
            ++left;
    }
    g_slots.clear();
    if (left)
        log_line("the game's input is let go: %d import entries put back, %d left passing through (another mod "
                 "points them elsewhere since)",
                 back, left);
    else
        log_line("the game's input is let go: %d import entries put back", back);
}

// Says (once each) when another mod has pointed an entry elsewhere since.
void check_slots()
{
    for (Slot& s : g_slots) {
        if (!s.told && *s.at != s.ours) {
            s.told = true;
            log_line("another mod has pointed vodka.exe's %s entry elsewhere since: the hold works through it only "
                     "if it calls the mod",
                     s.name);
        }
    }
}

// -------------------------------------------------- recognising the screen --
// The game's start screen is a plain navy (34, 34, 46) with the prompts in
// white at the bottom right; before it the picture is black, after A the
// loading screen has artwork in the middle.

enum class Screen { Unknown, Black, Navy, Start, Other };

const char* screen_name(Screen s)
{
    switch (s) {
    case Screen::Black: return "black";
    case Screen::Navy: return "navy without prompts";
    case Screen::Start: return "the start screen";
    case Screen::Other: return "something else";
    default: return "unknown";
    }
}

struct Look {
    int median[3] = {};   // r, g, b: the middle's usual colour
    int even = 0;         // % of the middle's samples within 12 of it
    int bright = 0;       // white samples at the bottom right
    int brightest = 0;    // the middle's brightest channel
};

Screen classify(const uint8_t* bgra, int w, int h, size_t stride, Look* look)
{
    Look l;
    if (!bgra || w < 64 || h < 64) {
        if (look)
            *look = l;
        return Screen::Unknown;
    }
    auto at = [&](int x, int y) { return bgra + size_t(y) * stride + size_t(x) * 4; };
    // The middle of the picture: 24 x 14 samples, from a fifth of the height
    // down. VODKA shows its shader progress and notices across the top
    // ("Loading shaders from the cache" reached 9% of the height at 1440p).
    constexpr int kCols = 24, kRows = 14;
    std::vector<int> ch[3];
    for (auto& c : ch)
        c.reserve(kCols * kRows);
    for (int j = 0; j < kRows; ++j) {
        for (int i = 0; i < kCols; ++i) {
            const int x = std::clamp(int(w * (0.20 + 0.60 * (i + 0.5) / kCols)), 0, w - 1);
            const int y = std::clamp(int(h * (0.20 + 0.60 * (j + 0.5) / kRows)), 0, h - 1);
            const uint8_t* p = at(x, y);
            ch[0].push_back(p[2]);
            ch[1].push_back(p[1]);
            ch[2].push_back(p[0]);
            l.brightest = std::max<int>(l.brightest, std::max<int>(p[0], std::max<int>(p[1], p[2])));
        }
    }
    const size_t n = ch[0].size();
    for (int c = 0; c < 3; ++c) {
        std::vector<int> sorted = ch[c];
        std::nth_element(sorted.begin(), sorted.begin() + n / 2, sorted.end());
        l.median[c] = sorted[n / 2];
    }
    size_t even = 0;
    for (size_t k = 0; k < n; ++k) {
        bool alike = true;
        for (int c = 0; c < 3; ++c)
            alike = alike && std::abs(ch[c][k] - l.median[c]) <= 12;
        even += alike ? 1 : 0;
    }
    l.even = int(even * 100 / n);
    // The bottom right corner: the prompts' white letters and key caps.
    for (int y = int(h * 0.85); y < h; y += 2) {
        for (int x = int(w * 0.55); x < w; x += 2) {
            const uint8_t* p = at(x, y);
            if (std::min<int>(p[0], std::min<int>(p[1], p[2])) >= 170)
                ++l.bright;
        }
    }
    if (look)
        *look = l;
    if (l.brightest <= 10 && l.bright == 0)
        return Screen::Black;
    const int top = std::max(l.median[0], std::max(l.median[1], l.median[2]));
    const bool navy = l.even >= 97 && top >= 14 && top <= 100 && l.median[2] >= l.median[0] + 3 &&
                      l.median[2] >= l.median[1] + 3;
    if (navy)
        return l.bright >= 12 ? Screen::Start : Screen::Navy;
    return Screen::Other;
}

// A 32-bit top-down DIB section and its DC.
struct Dib {
    HDC dc = nullptr;
    HBITMAP bmp = nullptr;
    HGDIOBJ old = nullptr;
    uint8_t* bits = nullptr;
    int w = 0, h = 0;

    bool make(int width, int height)
    {
        free();
        HDC screen = GetDC(nullptr);
        dc = CreateCompatibleDC(screen);
        ReleaseDC(nullptr, screen);
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth = width;
        bi.bmiHeader.biHeight = -height;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* p = nullptr;
        bmp = dc ? CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &p, nullptr, 0) : nullptr;
        if (!dc || !bmp || !p) {
            free();
            return false;
        }
        old = SelectObject(dc, bmp);
        bits = static_cast<uint8_t*>(p);
        w = width;
        h = height;
        return true;
    }
    void free()
    {
        if (dc && old)
            SelectObject(dc, old);
        if (bmp)
            DeleteObject(bmp);
        if (dc)
            DeleteDC(dc);
        *this = Dib{};
    }
};

// Takes the game window's picture and says what it shows.
bool grab_screen(HWND window, Dib& dib, Screen* screen, Look* look)
{
    RECT rc{};
    if (!GetClientRect(window, &rc) || rc.right < 64 || rc.bottom < 64)
        return false;
    if ((rc.right != dib.w || rc.bottom != dib.h || !dib.dc) && !dib.make(rc.right, rc.bottom))
        return false;
    if (!PrintWindow(window, dib.dc, PW_CLIENTONLY | PW_RENDERFULLCONTENT))
        return false;
    GdiFlush();
    *screen = classify(dib.bits, dib.w, dib.h, size_t(dib.w) * 4, look);
    return true;
}

// ------------------------------------------ VODKA's shader progress card --
// While the title's pipelines are made, VODKA draws a card at the top middle
// of the game's picture (larp-overlay notice.rs, placed by larp-gpu
// overlay/fit.rs): a dark panel 400 of its units across (512 pixels at
// 1440p), a 1-unit outline, corners of 10 units, its text 18 units in:
// "Loading shaders from the cache", "N of M pipelines ready" and a bar. The
// menu would cover it, so it is found in the game's picture and copied into
// the menu, in the same place.

struct Card {
    int x = 0, y = 0, w = 0, h = 0;   // in the game's picture
    uint8_t bg[3] = {};               // the game's flat colour around it (b, g, r)
    bool progress = false;            // VODKA's shader progress, not another notice of its
};

// Whether a notice of cw x ch at the top of a picture h high is VODKA's
// shader progress: always 400 units across and at least 54 high (notice.rs,
// progress). Its warnings come in the same place and are at least 600 across
// (their icon, text and keys), its limiter bar is 38 high. A unit is 0.64
// pixels at 720 lines and grows with them, but is never under 11 / 13.5 (fit.rs,
// notice): the bounds take in a 720-line picture stretched to the window.
bool is_progress(int cw, int ch, int h)
{
    const double k = std::max(h, 720) / 720.0;
    return cw >= 388 * 0.64 * k && cw <= 412 * (11.0 / 13.5) * k && ch >= 51 * 0.64 * k;
}

// Within `most` of each other: the channels' differences summed.
bool alike(const uint8_t* a, const uint8_t* b, int most = 6)
{
    return std::abs(a[0] - b[0]) + std::abs(a[1] - b[1]) + std::abs(a[2] - b[2]) <= most;
}

// VODKA's card at the top middle of the game's picture, on the game's flat
// colour (black, or the start screen's navy): centred across, never that
// colour down its middle (its panel, letters on it or its bar), the colour
// all around it, and a flat panel between its outline and its text.
bool find_card(const uint8_t* bgra, int w, int h, size_t stride, Card* card)
{
    if (!bgra || w < 320 || h < 240)
        return false;
    auto at = [&](int x, int y) { return bgra + size_t(y) * stride + size_t(x) * 4; };
    const int mid = w / 2;
    const uint8_t* bg = at(mid, 0);
    for (int x = w / 4; x < w * 3 / 4; x += 4)   // the top edge: the game's colour, flat
        if (!alike(at(x, 0), bg))
            return false;
    int top = -1;
    for (int y = 1; y < h / 3 && top < 0; ++y)
        if (!alike(at(mid, y), bg))
            top = y;
    if (top < 0)
        return false;
    int bottom = top;
    while (bottom + 1 < h && bottom - top < h / 4 && !alike(at(mid, bottom + 1), bg))
        ++bottom;
    const int ch = bottom - top + 1;
    if (ch < 16 || ch > h / 4 || bottom + 3 >= h)
        return false;
    // Its sides: from the middle outward to 6 pixels of the game's colour in
    // a row (between letters and around them the panel shows).
    auto side = [&](int y, int step) {
        int last = mid, run = 0;
        for (int x = mid; x >= 0 && x < w && run < 6; x += step) {
            if (alike(at(x, y), bg)) {
                ++run;
            } else {
                run = 0;
                last = x;
            }
        }
        return last;
    };
    int left = mid, right = mid;
    for (int k = 1; k <= 3; ++k) {
        left = std::min(left, side(top + ch * k / 4, -1));
        right = std::max(right, side(top + ch * k / 4, 1));
    }
    const int cw = right - left + 1;
    if (cw < w / 8 || cw > w * 9 / 10 || ch * 2 > cw || std::abs(left + right - (w - 1)) > 4 || left < 3 ||
        right + 3 >= w)
        return false;
    if (!alike(at(left - 3, top + ch / 2), bg) || !alike(at(right + 3, top + ch / 2), bg) ||
        !alike(at(mid, bottom + 2), bg))
        return false;
    // The panel 12 units in from each side, between the outline and the
    // text: one colour down the card's middle half, not the game's.
    for (const int x : {left + cw * 3 / 100, right - cw * 3 / 100}) {
        const uint8_t* panel = at(x, top + ch / 4);
        if (alike(panel, bg))
            return false;
        for (int y = top + ch / 4; y <= top + ch * 3 / 4; ++y)
            if (!alike(at(x, y), panel))
                return false;
    }
    card->x = left;
    card->y = top;
    card->w = cw;
    card->h = ch;
    std::memcpy(card->bg, bg, 3);
    card->progress = is_progress(cw, ch, h);
    return true;
}

// ----------------------------------------------------------------- drawing --
// GDI and WIC only, on the processor: nothing here makes a Direct3D device in
// the game's process.

// The menu's rows, top to bottom: Start game, Saves (the playthroughs),
// Settings (nothing yet: a place for this menu's own later), Mods (when
// Manage Mods can show its page here), Quit.
enum RowKind { kRowStart = 0, kRowSaves, kRowMods, kRowQuit, kRowSettings, kRowKinds };
const wchar_t* const kLabels[kRowKinds] = {L"Start game", L"Saves", L"Mods", L"Quit", L"Settings"};

// Under Start game: the playthrough Start game goes on with (or why it
// couldn't, warn); empty: no line.
std::wstring g_line;
bool g_line_warn = false;
constexpr wchar_t kDot[] = L"  \u00b7  ";   // between the parts of a line

struct Rows {
    int n = 2;
    int kind[kRowKinds] = {kRowStart, kRowQuit, kRowQuit, kRowQuit, kRowQuit};
    int find(int k) const
    {
        for (int i = 0; i < n; ++i)
            if (kind[i] == k)
                return i;
        return -1;
    }
};

Rows rows_with(bool mods, bool saves = false)
{
    Rows r;
    r.n = 0;
    r.kind[r.n++] = kRowStart;
    if (saves)
        r.kind[r.n++] = kRowSaves;
    r.kind[r.n++] = kRowSettings;
    if (mods)
        r.kind[r.n++] = kRowMods;
    r.kind[r.n++] = kRowQuit;
    return r;
}

struct Art {
    IWICImagingFactory* wic = nullptr;
    IWICBitmap* picture = nullptr;   // the background, decoded (32bppPBGRA)
    Dib base;                        // the darkened picture, the window's size
    Dib back;                        // base and the menu
    HFONT font = nullptr;
    int font_px = 0;
    std::wstring face;               // the font in use
    int weight = FW_NORMAL;          // its weight
    int ascent = 0, cap = 0;         // its ascent and capitals' height, pixels
    int label_ws[kRowKinds] = {};    // each label's width, pixels
    HFONT note_font = nullptr;       // the port and its version at the top right
    int note_px = 0;
    HFONT sub_font = nullptr;        // the line under Start game
    int sub_px = 0;
    HFONT list_font = nullptr;       // the Saves page's rows: the menu's type, smaller
    int list_px = 0;
    int list_ascent = 0, list_cap = 0;
    HFONT detail_font = nullptr;     // the Saves page's second lines
    int detail_px = 0;
    HFONT tag_font = nullptr;        // "current" on the Saves page
    int tag_px = 0;
    HFONT head_font = nullptr;       // the Saves page's heading: the menu's type, bigger
    int head_px = 0;
    HFONT key_font = nullptr;        // the keys and what they do, at the bottom right
    int key_px = 0;
    IWICBitmap* logo = nullptr;      // the game's logo (logo.png), decoded (32bppPBGRA); none: no logo
    std::vector<uint8_t> logo_px;    // the logo at the window's size, premultiplied BGRA
    int logo_w = 0, logo_h = 0;
};

struct FontChoice {
    const wchar_t* face;
    int weight;
};

// Bahnschrift (Windows' DIN-like type) first, Segoe UI if it's missing.
constexpr FontChoice kFonts[] = {
    {L"Bahnschrift SemiBold", FW_NORMAL},
    {L"Bahnschrift", FW_SEMIBOLD},
    {L"Segoe UI Semibold", FW_NORMAL},
    {L"Segoe UI", FW_SEMIBOLD},
};

HFONT make_font(int px, const wchar_t* face, int weight)
{
    LOGFONTW lf{};
    lf.lfHeight = -px;
    lf.lfWeight = weight;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfOutPrecision = OUT_TT_PRECIS;
    lf.lfQuality = ANTIALIASED_QUALITY;
    wcsncpy_s(lf.lfFaceName, face, _TRUNCATE);
    return CreateFontIndirectW(&lf);
}

// The first of kFonts Windows has (asked for a face it hasn't, it gives
// another one).
void choose_font(Art& a, int px)
{
    if (a.font && a.font_px == px)
        return;
    if (a.font)
        DeleteObject(a.font);
    a.font = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    std::wstring forced;
#ifdef STARTMENU_TEST
    forced.resize(256);
    forced.resize(GetEnvironmentVariableW(L"STARTMENU_FONT", forced.data(), 256));
#endif
    for (const FontChoice& f : kFonts) {
        const wchar_t* face = forced.empty() ? f.face : forced.c_str();
        HFONT font = make_font(px, face, forced.empty() ? f.weight : FW_NORMAL);
        if (!font)
            continue;
        HGDIOBJ was = SelectObject(dc, font);
        wchar_t got[LF_FACESIZE] = {};
        GetTextFaceW(dc, LF_FACESIZE, got);
        if (_wcsicmp(got, face) == 0 || !forced.empty()) {
            TEXTMETRICW tm{};
            GetTextMetricsW(dc, &tm);
            a.ascent = tm.tmAscent;
            a.cap = tm.tmAscent - tm.tmInternalLeading;
            // The capitals' height: the top of H above the baseline.
            GLYPHMETRICS gm{};
            const MAT2 same{{0, 1}, {0, 0}, {0, 0}, {0, 1}};
            if (GetGlyphOutlineW(dc, L'H', GGO_METRICS, &gm, 0, nullptr, &same) != GDI_ERROR && gm.gmptGlyphOrigin.y > 0)
                a.cap = gm.gmptGlyphOrigin.y;
            for (int k = 0; k < kRowKinds; ++k) {
                SIZE size{};
                GetTextExtentPoint32W(dc, kLabels[k], int(std::wcslen(kLabels[k])), &size);
                a.label_ws[k] = size.cx;
            }
            SelectObject(dc, was);
            if (a.face != got)
                log_line("menu font: %s, %d px", utf8(got).c_str(), px);
            a.face = got;
            a.weight = forced.empty() ? f.weight : FW_NORMAL;
            a.font = font;
            a.font_px = px;
            break;
        }
        SelectObject(dc, was);
        DeleteObject(font);
    }
    DeleteDC(dc);
}

// A small font: Bahnschrift, else Segoe UI, px high (semi: SemiBold), into
// font and font_px.
void choose_small_font(HFONT& font, int& font_px, int px, bool semi = false)
{
    if (font && font_px == px)
        return;
    if (font)
        DeleteObject(font);
    font = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    for (const wchar_t* face : {L"Bahnschrift", L"Segoe UI"}) {
        HFONT f = make_font(px, face, semi ? FW_SEMIBOLD : FW_NORMAL);
        if (!f)
            continue;
        HGDIOBJ was = SelectObject(dc, f);
        wchar_t got[LF_FACESIZE] = {};
        GetTextFaceW(dc, LF_FACESIZE, got);
        SelectObject(dc, was);
        if (_wcsicmp(got, face) == 0) {
            font = f;
            font_px = px;
            break;
        }
        DeleteObject(f);
    }
    DeleteDC(dc);
}

// The font of the port at the top right: Bahnschrift, else Segoe UI, regular, px high.
void choose_note_font(Art& a, int px)
{
    choose_small_font(a.note_font, a.note_px, px);
}

// The Saves page's heading: the menu's own type, px high.
void choose_head_font(Art& a, int px)
{
    if (a.head_font && a.head_px == px)
        return;
    if (a.head_font)
        DeleteObject(a.head_font);
    a.head_font = a.face.empty() ? nullptr : make_font(px, a.face.c_str(), a.weight);
    a.head_px = a.head_font ? px : 0;
}

// The Saves page's rows: the menu's own type, px high, with its ascent and
// capitals' height. A little smaller than the menu's.
void choose_list_font(Art& a, int px)
{
    if (a.list_font && a.list_px == px)
        return;
    if (a.list_font)
        DeleteObject(a.list_font);
    a.list_font = a.face.empty() ? nullptr : make_font(px, a.face.c_str(), a.weight);
    a.list_px = a.list_ascent = a.list_cap = 0;
    if (!a.list_font)
        return;
    a.list_px = px;
    HDC dc = CreateCompatibleDC(nullptr);
    HGDIOBJ was = SelectObject(dc, a.list_font);
    TEXTMETRICW tm{};
    GetTextMetricsW(dc, &tm);
    a.list_ascent = tm.tmAscent;
    a.list_cap = tm.tmAscent - tm.tmInternalLeading;
    GLYPHMETRICS gm{};
    const MAT2 same{{0, 1}, {0, 0}, {0, 0}, {0, 1}};
    if (GetGlyphOutlineW(dc, L'H', GGO_METRICS, &gm, 0, nullptr, &same) != GDI_ERROR && gm.gmptGlyphOrigin.y > 0)
        a.list_cap = gm.gmptGlyphOrigin.y;
    SelectObject(dc, was);
    DeleteDC(dc);
}

// A picture file decoded to 32bppPBGRA (its transparency kept), or null;
// *why: what went wrong.
IWICBitmap* load_picture(IWICImagingFactory* wic, const std::wstring& file, HRESULT* why)
{
    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* converter = nullptr;
    IWICBitmap* bitmap = nullptr;
    HRESULT hr = wic->CreateDecoderFromFilename(file.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand,
                                                &decoder);
    if (SUCCEEDED(hr))
        hr = decoder->GetFrame(0, &frame);
    if (SUCCEEDED(hr))
        hr = wic->CreateFormatConverter(&converter);
    if (SUCCEEDED(hr))
        hr = converter->Initialize(frame, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0.0,
                                   WICBitmapPaletteTypeCustom);
    if (SUCCEEDED(hr))
        hr = wic->CreateBitmapFromSource(converter, WICBitmapCacheOnLoad, &bitmap);
    if (converter)
        converter->Release();
    if (frame)
        frame->Release();
    if (decoder)
        decoder->Release();
    if (FAILED(hr) && bitmap) {
        bitmap->Release();
        bitmap = nullptr;
    }
    if (why)
        *why = hr;
    return bitmap;
}

bool art_init(Art& a)
{
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&a.wic)))) {
        a.wic = nullptr;
        log_line("Windows' picture decoders (WIC) can't be used: a plain background, no logo");
        return false;
    }
    // The game's logo above Start game: logo.png beside the mod.
    const std::wstring logo = g_folder + L"\\logo.png";
    if (GetFileAttributesW(logo.c_str()) != INVALID_FILE_ATTRIBUTES) {
        HRESULT hr = S_OK;
        a.logo = load_picture(a.wic, logo, &hr);
        UINT w = 0, h = 0;
        if (a.logo)
            a.logo->GetSize(&w, &h);
        if (a.logo && w && h) {
            log_line("logo: logo.png, %ux%u", w, h);
        } else {
            if (a.logo)
                a.logo->Release();
            a.logo = nullptr;
            log_line("logo.png can't be read (0x%08lx): no logo", hr);
        }
    } else {
        log_line("no logo.png in %s: no logo", utf8(g_folder).c_str());
    }
    for (const wchar_t* name : {L"background.jpg", L"background.jpeg", L"background.png", L"background.bmp"}) {
        const std::wstring file = g_folder + L"\\" + name;
        if (GetFileAttributesW(file.c_str()) == INVALID_FILE_ATTRIBUTES)
            continue;
        HRESULT hr = S_OK;
        a.picture = load_picture(a.wic, file, &hr);
        if (a.picture) {
            UINT w = 0, h = 0;
            a.picture->GetSize(&w, &h);
            log_line("picture: %s, %ux%u", utf8(name).c_str(), w, h);
            return true;
        }
        a.picture = nullptr;
        log_line("picture %s can't be read (0x%08lx)", utf8(name).c_str(), hr);
    }
    log_line("no picture in %s: a plain dark background", utf8(g_folder).c_str());
    return true;
}

void art_free(Art& a)
{
    a.base.free();
    a.back.free();
    if (a.font)
        DeleteObject(a.font);
    a.font = nullptr;
    if (a.note_font)
        DeleteObject(a.note_font);
    a.note_font = nullptr;
    if (a.sub_font)
        DeleteObject(a.sub_font);
    a.sub_font = nullptr;
    if (a.tag_font)
        DeleteObject(a.tag_font);
    a.tag_font = nullptr;
    if (a.head_font)
        DeleteObject(a.head_font);
    a.head_font = nullptr;
    if (a.list_font)
        DeleteObject(a.list_font);
    a.list_font = nullptr;
    if (a.detail_font)
        DeleteObject(a.detail_font);
    a.detail_font = nullptr;
    if (a.key_font)
        DeleteObject(a.key_font);
    a.key_font = nullptr;
    if (a.picture)
        a.picture->Release();
    a.picture = nullptr;
    if (a.logo)
        a.logo->Release();
    a.logo = nullptr;
    a.logo_px.clear();
    a.logo_w = a.logo_h = 0;
    if (a.wic)
        a.wic->Release();
    a.wic = nullptr;
}

// A black vignette around the picture: its light is kept in full inside
// `inner` and falls smoothly to 1 - strength at `outer`, on an ellipse the
// shape of the window (1 is the middle of each side, 1.41 the corners).
struct Vignette {
    const char* name;
    double strength, inner, outer;
};
constexpr Vignette kVignettes[] = {
    {"none", 0.0, 1.0, 2.0},
    {"light", 0.55, 0.55, 1.40},
    {"medium", 0.80, 0.45, 1.30},
    {"strong", 1.00, 0.38, 1.22},
};
Vignette g_vignette = kVignettes[2];   // medium
double g_light = 0.50;                 // the share of the picture's light kept, over all
                                       // (0.66 at first, then 0.45, 0.55)

// How much of the picture's light is kept: 66% over all, down to 38% at the
// left edge (where the menu is), a little less at the top and bottom; green
// and blue a little less than red, for a deeper sunset rather than a greyer
// one (plain darkening turns the yellow sun olive). Then the vignette.
void darken(Dib& d)
{
    const int w = d.w, h = d.h;
    std::vector<uint32_t> col(static_cast<size_t>(w)), row(static_cast<size_t>(h));
    std::vector<double> dx2(static_cast<size_t>(w)), dy2(static_cast<size_t>(h));
    for (int x = 0; x < w; ++x) {
        const double t = 2.0 * (x + 0.5) / w - 1.0;
        dx2[size_t(x)] = t * t;
    }
    for (int y = 0; y < h; ++y) {
        const double t = 2.0 * (y + 0.5) / h - 1.0;
        dy2[size_t(y)] = t * t;
    }
    const Vignette v = g_vignette;
    auto vignette = [&](int x, int y) -> uint64_t {
        const double r = std::sqrt(dx2[size_t(x)] + dy2[size_t(y)]);
        if (v.strength <= 0 || r <= v.inner)
            return 65536;
        double t = std::min(1.0, (r - v.inner) / (v.outer - v.inner));
        t = t * t * (3.0 - 2.0 * t);
        return uint64_t(65536.0 * (1.0 - v.strength * t));
    };
    const double reach = 0.62 * w;
    for (int x = 0; x < w; ++x) {
        const double t = x < reach ? 1.0 - x / reach : 0.0;
        col[size_t(x)] = uint32_t(65536.0 * (1.0 - 0.42 * std::pow(t, 1.5)));
    }
    for (int y = 0; y < h; ++y) {
        const double t = std::fabs(2.0 * (y + 0.5) / h - 1.0);
        row[size_t(y)] = uint32_t(65536.0 * g_light * (1.0 - 0.16 * t * t));
    }
    constexpr uint64_t kGreen = 57672, kBlue = 60948;   // 0.88 and 0.93 of red's, 16.16
    // Rounded with a 4x4 ordered dither, so the smooth dark gradients (the
    // vignette's corners) show no steps.
    constexpr uint8_t kBayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    for (int y = 0; y < h; ++y) {
        uint8_t* p = d.bits + size_t(y) * w * 4;
        const uint64_t ry = row[size_t(y)];
        for (int x = 0; x < w; ++x, p += 4) {
            const uint64_t f = (((ry * col[size_t(x)]) >> 16) * vignette(x, y)) >> 16;
            const uint64_t dither = (uint64_t(kBayer[y & 3][x & 3]) * 2 + 1) << 11;   // (b + 0.5) / 16 of a level
            p[0] = uint8_t((p[0] * ((f * kBlue) >> 16) + dither) >> 16);
            p[1] = uint8_t((p[1] * ((f * kGreen) >> 16) + dither) >> 16);
            p[2] = uint8_t((p[2] * f + dither) >> 16);
            p[3] = 255;
        }
    }
}

// Without a picture: the start screen's navy, deeper to the left.
void plain_background(Dib& d)
{
    for (int y = 0; y < d.h; ++y) {
        uint8_t* p = d.bits + size_t(y) * d.w * 4;
        for (int x = 0; x < d.w; ++x, p += 4) {
            const double t = 0.55 + 0.45 * x / std::max(1, d.w - 1);
            p[0] = uint8_t(46 * t);
            p[1] = uint8_t(34 * t);
            p[2] = uint8_t(34 * t);
            p[3] = 255;
        }
    }
}

// The logo's height, as a share of the window's.
double g_logo_share = 0.19;

// The logo at its height for a window h pixels high (smoothly scaled, its
// transparency kept), into a.logo_px; none without a logo.
void size_logo(Art& a, int h)
{
    a.logo_px.clear();
    a.logo_w = a.logo_h = 0;
    if (!a.logo || !a.wic || h <= 0)
        return;
    UINT iw = 0, ih = 0;
    a.logo->GetSize(&iw, &ih);
    if (!iw || !ih)
        return;
    const UINT lh = UINT(std::max(1L, std::lround(h * g_logo_share)));
    const UINT lw = UINT(std::max(1L, std::lround(double(iw) * lh / ih)));
    IWICBitmapScaler* scaler = nullptr;
    HRESULT hr = a.wic->CreateBitmapScaler(&scaler);
    if (SUCCEEDED(hr)) {
        hr = scaler->Initialize(a.logo, lw, lh, WICBitmapInterpolationModeHighQualityCubic);
        if (FAILED(hr))
            hr = scaler->Initialize(a.logo, lw, lh, WICBitmapInterpolationModeFant);
    }
    std::vector<uint8_t> px;
    if (SUCCEEDED(hr)) {
        px.resize(size_t(lw) * lh * 4);
        hr = scaler->CopyPixels(nullptr, lw * 4, UINT(px.size()), px.data());
    }
    if (scaler)
        scaler->Release();
    if (FAILED(hr)) {
        log_line("the logo can't be scaled to %ux%u (0x%08lx): no logo", lw, lh, hr);
        return;
    }
    // Smooth scaling can ring past an edge: no colour stronger than its cover.
    for (size_t i = 0; i < px.size(); i += 4)
        for (size_t c = 0; c < 3; ++c)
            px[i + c] = std::min(px[i + c], px[i + 3]);
    a.logo_px = std::move(px);
    a.logo_w = int(lw);
    a.logo_h = int(lh);
}

// The logo with its top left at x, y over what d shows (premultiplied).
void blend_logo(Dib& d, const Art& a, int x, int y)
{
    for (int j = 0; j < a.logo_h; ++j) {
        const int dy = y + j;
        if (dy < 0 || dy >= d.h)
            continue;
        const uint8_t* s = a.logo_px.data() + size_t(j) * a.logo_w * 4;
        uint8_t* row = d.bits + size_t(dy) * d.w * 4;
        for (int i = 0; i < a.logo_w; ++i, s += 4) {
            const int dx = x + i;
            if (dx < 0 || dx >= d.w || s[3] == 0)
                continue;
            uint8_t* p = row + size_t(dx) * 4;
            const int keep = 255 - s[3];
            for (int c = 0; c < 3; ++c)
                p[c] = uint8_t(std::min(255, s[c] + (p[c] * keep + 127) / 255));
        }
    }
}

// The picture scaled to cover w x h (cut evenly at the sides or the top and
// bottom), darkened. False: no memory for it.
bool art_size(Art& a, int w, int h)
{
    if (w <= 0 || h <= 0)
        return false;
    if (a.base.w == w && a.base.h == h && a.base.bits && a.back.bits)
        return true;
    if (!a.base.make(w, h) || !a.back.make(w, h)) {
        a.base.free();
        a.back.free();
        log_line("no memory for a %dx%d picture", w, h);
        return false;
    }
    bool drawn = false;
    if (a.picture && a.wic) {
        UINT iw = 0, ih = 0;
        a.picture->GetSize(&iw, &ih);
        const double scale = std::max(double(w) / iw, double(h) / ih);
        const UINT sw = std::max<UINT>(UINT(w), UINT(std::ceil(iw * scale))),
                   sh = std::max<UINT>(UINT(h), UINT(std::ceil(ih * scale)));
        IWICBitmapScaler* scaler = nullptr;
        HRESULT hr = a.wic->CreateBitmapScaler(&scaler);
        if (SUCCEEDED(hr)) {
            hr = scaler->Initialize(a.picture, sw, sh, WICBitmapInterpolationModeHighQualityCubic);
            if (FAILED(hr))
                hr = scaler->Initialize(a.picture, sw, sh, WICBitmapInterpolationModeFant);
        }
        if (SUCCEEDED(hr)) {
            const WICRect cut{INT((sw - UINT(w)) / 2), INT((sh - UINT(h)) / 2), w, h};
            hr = scaler->CopyPixels(&cut, UINT(w) * 4, UINT(w) * UINT(h) * 4, a.base.bits);
        }
        if (scaler)
            scaler->Release();
        drawn = SUCCEEDED(hr);
        if (!drawn)
            log_line("the picture can't be scaled to %dx%d (0x%08lx)", w, h, hr);
    }
    if (drawn)
        darken(a.base);
    else
        plain_background(a.base);
    // The type a little smaller than 1.3.0's: 36 px at 1080p, was 42; the lines under it to match.
    choose_font(a, std::max(12, int(std::lround(36.0 * h / 1080.0))));
    choose_note_font(a, std::max(10, int(std::lround(19.0 * h / 1080.0))));
    choose_small_font(a.sub_font, a.sub_px, std::max(10, int(std::lround(20.0 * h / 1080.0))));
    // The Saves page: its rows 32 px, a little smaller than the menu's 36,
    // their second lines and "current" to match.
    choose_list_font(a, std::max(11, int(std::lround(32.0 * h / 1080.0))));
    choose_small_font(a.detail_font, a.detail_px, std::max(9, int(std::lround(18.0 * h / 1080.0))));
    choose_small_font(a.tag_font, a.tag_px, std::max(9, int(std::lround(16.0 * h / 1080.0))), true);
    choose_head_font(a, std::max(14, int(std::lround(48.0 * h / 1080.0))));
    // The keys' hints, small.
    choose_small_font(a.key_font, a.key_px, std::max(9, int(std::lround(15.0 * h / 1080.0))));
    size_logo(a, h);
    return true;
}

// Mods: Manage Mods' page is open in the menu. Restarting: the game closes
// for Manage Mods' Save & Restart. Saves: the Saves page is open.
enum class Mode { Menu, Starting, Closing, Leaving, Mods, Restarting, Saves };

struct View {
    Mode mode = Mode::Menu;
    int selected = 0;
    int dots = 0;
    Rows rows;
};

// Where the menu's rows are, for a window h pixels high.
struct Layout {
    double s = 1;     // pixels per 1080p pixel
    int left = 0;     // the text's left edge
    int row_h = 0;
    int n = 0;        // rows
    int label_w = 0;  // the widest of their labels, pixels
    int center[kRowKinds] = {};
    int extra = 0;     // room for the line under Start game
    int line_row = -1; // Start game's row, when it has its line
    int logo_x = 0, logo_y = 0, logo_h = 0;   // the logo's top left and height (0: none)
};

// The rows one under another, with the line under Start game pushing the
// rows under it lower, and the logo above them: the logo's top to the last
// row's capitals' foot in the window's middle (without a logo, the rows as
// 1.3.0 had them).
Layout layout_for(const Art& a, int h, const Rows& rows)
{
    Layout l;
    l.s = h / 1080.0;
    l.left = int(std::lround(150 * l.s));
    l.row_h = int(std::lround(a.font_px * 1.62));
    l.n = rows.n;
    const int start = rows.find(kRowStart);
    l.extra = !g_line.empty() && start >= 0 && start + 1 < rows.n ? int(std::lround(l.row_h * 0.42)) : 0;
    l.line_row = g_line.empty() ? -1 : start;
    const int span = (rows.n - 1) * l.row_h + l.extra;   // the first row's middle to the last's
    l.logo_h = a.logo_px.empty() ? 0 : a.logo_h;
    const int gap = l.logo_h ? int(std::lround(l.row_h * 0.95)) : 0;   // the logo's foot to Start game's capitals
    const int block = l.logo_h + gap + a.cap + span;
    l.logo_x = l.left;
    l.logo_y = h / 2 - block / 2;
    const int top = l.logo_h ? l.logo_y + l.logo_h + gap + a.cap / 2 : h / 2 - span / 2;
    for (int i = 0; i < rows.n; ++i) {
        l.center[i] = top + i * l.row_h + (i > start ? l.extra : 0);
        l.label_w = std::max(l.label_w, a.label_ws[rows.kind[i]]);
    }
    return l;
}

// The rectangle a row answers the mouse in (Start game's takes in its line).
RECT row_rect(const Layout& l, int row)
{
    return RECT{l.left - int(40 * l.s), l.center[row] - l.row_h / 2, l.left + l.label_w + int(60 * l.s),
                l.center[row] + l.row_h / 2 + (row == l.line_row ? l.extra : 0)};
}

// White blended over the selected row: strongest at the left, gone at x1,
// softened at the top and bottom.
void band(Dib& d, int x0, int y0, int x1, int y1, double strength)
{
    x0 = std::max(0, x0);
    y0 = std::max(0, y0);
    x1 = std::min(d.w, x1);
    y1 = std::min(d.h, y1);
    if (x1 <= x0 || y1 <= y0)
        return;
    const double hh = (y1 - y0) / 2.0;
    for (int y = y0; y < y1; ++y) {
        const double v = 1.0 - std::pow(std::fabs((y + 0.5 - y0) - hh) / hh, 6.0);
        uint8_t* p = d.bits + (size_t(y) * d.w + x0) * 4;
        for (int x = x0; x < x1; ++x, p += 4) {
            const double u = 1.0 - double(x - x0) / (x1 - x0);
            const int k = int(256 * strength * v * u * u);
            for (int c = 0; c < 3; ++c)
                p[c] = uint8_t(p[c] + (((255 - p[c]) * k) >> 8));
        }
    }
}

void bar(Dib& d, int x0, int y0, int x1, int y1, COLORREF colour)
{
    const uint8_t bgr[3] = {GetBValue(colour), GetGValue(colour), GetRValue(colour)};
    for (int y = std::max(0, y0); y < std::min(d.h, y1); ++y) {
        uint8_t* p = d.bits + (size_t(y) * d.w + std::max(0, x0)) * 4;
        for (int x = std::max(0, x0); x < std::min(d.w, x1); ++x, p += 4)
            for (int c = 0; c < 3; ++c)
                p[c] = bgr[c];
    }
}

constexpr COLORREF kAccent = RGB(255, 158, 74);   // the picture's sun
constexpr COLORREF kText = RGB(255, 255, 255);
constexpr COLORREF kTextDim = RGB(166, 160, 172);
constexpr COLORREF kNote = RGB(140, 134, 148);   // the port and its version
constexpr COLORREF kWarn = RGB(245, 126, 86);    // the picture's coral glow: something went wrong
constexpr COLORREF kCurrent = RGB(245, 126, 86); // "current" on the Saves page
constexpr COLORREF kSubLit = RGB(214, 206, 218); // a lit row's second line
constexpr COLORREF kSelect = RGB(245, 126, 86);  // a name selected while renaming (Ctrl+A): the coral

// The port the game runs in and its version ("VODKA 0.8.1"), read at the start;
// empty: nothing shown.
std::wstring g_port;

// The highlighted row's bar, in the picture's colours (its wine #972c4d,
// rose sky #c14551 and coral glow #f57e56): from the window's left edge, or
// from just left of the text, to past the longest text; its colour goes
// from `from` at its left to `to` where the text ends; then a tail that
// fades out, or a clean end with rounded corners.
struct Highlight {
    const char* name;
    bool from_edge;
    COLORREF from, to;
    double opacity;   // the bar's cover, 0..1
    double tail;      // 1080p pixels of fade after the text (0: a clean end)
    double radius;    // its corners' radius, 1080p pixels
    COLORREF line = 0;     // a thin line along its bottom edge, like the glints on the water
    double line_px = 0;    // its height, 1080p pixels (0: none)
};
constexpr Highlight kHighlights[] = {
    {"sunset", true, RGB(0x8f, 0x2a, 0x48), RGB(0xc1, 0x45, 0x51), 0.92, 170, 0},
    {"floating", false, RGB(0x9a, 0x2f, 0x4e), RGB(0xc1, 0x45, 0x51), 0.92, 0, 7},
    {"glow", true, RGB(0xa8, 0x36, 0x50), RGB(0xf5, 0x7e, 0x56), 0.90, 170, 0},
    {"before", false, 0, 0, 0, 0, 0},   // the earlier white band and orange mark
    // The shadows' plum and wine (darker than the sky), a coral glint below.
    {"deep", true, RGB(0x3d, 0x1a, 0x37), RGB(0x6b, 0x24, 0x43), 0.86, 110, 0, RGB(0xf5, 0x7e, 0x56), 2.5},
    // deep, redder in steps (the hue where the text ends: deep 334, plumwine
    // 338, wine 342, crimson 349, red 354 degrees; the sky's rose is 354), as
    // light as it. plumwine: halfway from deep to wine.
    {"plumwine", true, RGB(0x3e, 0x1a, 0x32), RGB(0x6f, 0x23, 0x3e), 0.86, 110, 0, RGB(0xf5, 0x7e, 0x56), 2.5},
    {"wine", true, RGB(0x40, 0x1a, 0x2c), RGB(0x73, 0x22, 0x3a), 0.86, 110, 0, RGB(0xf5, 0x7e, 0x56), 2.5},
    {"crimson", true, RGB(0x42, 0x1a, 0x26), RGB(0x78, 0x24, 0x34), 0.86, 110, 0, RGB(0xf5, 0x7e, 0x56), 2.5},
    {"red", true, RGB(0x44, 0x1b, 0x22), RGB(0x7c, 0x27, 0x2f), 0.86, 110, 0, RGB(0xf5, 0x7e, 0x56), 2.5},
};
constexpr bool same_name(const char* a, const char* b)
{
    return *a == *b && (*a == 0 || same_name(a + 1, b + 1));
}
// deep (plum), on the darker background.
constexpr size_t kDefaultHighlight = 4;
static_assert(same_name(kHighlights[kDefaultHighlight].name, "deep"), "the default highlight is deep (plum)");
Highlight g_highlight = kHighlights[kDefaultHighlight];

// A pixel's cover by a rectangle with rounded corners, smoothed over a pixel
// (a signed distance: negative inside).
double box_cover(double x, double y, double x0, double y0, double x1, double y1, double r)
{
    const double hx = (x1 - x0) / 2, hy = (y1 - y0) / 2;
    r = std::min(r, std::min(hx, hy));
    const double qx = std::fabs(x - (x0 + hx)) - (hx - r), qy = std::fabs(y - (y0 + hy)) - (hy - r);
    const double out = std::hypot(std::max(qx, 0.0), std::max(qy, 0.0)) + std::min(std::max(qx, qy), 0.0) - r;
    return std::clamp(0.5 - out, 0.0, 1.0);
}

// The bar from y0 to y1; text_w: the longest text's width.
void highlight_box(Dib& d, const Layout& l, double y0, double y1, int text_w, const Highlight& hl)
{
    const double text_end = l.left + text_w + 28 * l.s;
    const double x0 = hl.from_edge ? 0.0 : l.left - 30 * l.s;
    const double tail = hl.tail * l.s;
    const double x1 = text_end + tail;
    const double r = hl.radius * l.s;
    const double from[3] = {double(GetBValue(hl.from)), double(GetGValue(hl.from)), double(GetRValue(hl.from))};
    const double to[3] = {double(GetBValue(hl.to)), double(GetGValue(hl.to)), double(GetRValue(hl.to))};
    for (int y = std::max(0, int(y0) - 1); y < std::min(d.h, int(y1) + 1); ++y) {
        uint8_t* p = d.bits + (size_t(y) * d.w + std::max(0, int(x0) - 1)) * 4;
        for (int x = std::max(0, int(x0) - 1); x < std::min(d.w, int(std::ceil(x1)) + 1); ++x, p += 4) {
            const double px = x + 0.5, py = y + 0.5;
            // A clean end: the box's own edge; with a tail, the box runs on
            // and the tail fades it.
            double cover = box_cover(px, py, hl.from_edge ? x0 - r - 2 : x0, y0, tail > 0 ? x1 + r + 2 : x1, y1, r);
            if (cover <= 0)
                continue;
            if (tail > 0 && px > text_end) {
                double t = std::min(1.0, (px - text_end) / tail);
                cover *= 1.0 - t * t * (3.0 - 2.0 * t);
            }
            const double u = std::clamp((px - x0) / std::max(1.0, text_end - x0), 0.0, 1.0);
            const double k = hl.opacity * cover;
            for (int c = 0; c < 3; ++c) {
                const double want = from[c] + (to[c] - from[c]) * u;
                p[c] = uint8_t(std::lround(p[c] + (want - p[c]) * k));
            }
            // The glint: along the bottom edge, coming in from the window's
            // edge to full under the text, going with the tail.
            const double lh = hl.line_px * l.s;
            if (lh > 0 && py > y1 - lh - 1) {
                const double inside = std::clamp(std::min(py - (y1 - lh) + 0.5, y1 - py + 0.5), 0.0, 1.0);
                double fade_in = std::clamp(px / std::max(1.0, double(l.left)), 0.0, 1.0);
                fade_in = fade_in * fade_in * (3.0 - 2.0 * fade_in);
                double gk = inside * fade_in;
                if (tail > 0 && px > text_end) {
                    double t = std::min(1.0, (px - text_end) / tail);
                    gk *= 1.0 - t * t * (3.0 - 2.0 * t);
                }
                const double line[3] = {double(GetBValue(hl.line)), double(GetGValue(hl.line)), double(GetRValue(hl.line))};
                for (int c = 0; c < 3; ++c)
                    p[c] = uint8_t(std::lround(p[c] + (line[c] - p[c]) * gk));
            }
        }
    }
}

// The bar under the row whose middle is at cy.
void highlight_bar(Dib& d, const Layout& l, int cy, int text_w, const Highlight& hl)
{
    const int bh = int(std::lround(l.row_h * 0.78));
    const double y0 = cy - bh / 2;
    highlight_box(d, l, y0, y0 + bh, text_w, hl);
}

// The running port and its version, small at the top right (at the bottom right
// before 1.4.0; a fixed "VODKA" before 1.6.0).
void draw_port(Art& a, Dib& d, double s)
{
    if (g_port.empty() || !a.note_font)
        return;
    SelectObject(d.dc, a.note_font);
    SetTextColor(d.dc, kNote);
    SetTextAlign(d.dc, TA_RIGHT | TA_TOP | TA_NOUPDATECP);
    TextOutW(d.dc, d.w - int(std::lround(40 * s)), int(std::lround(32 * s)), g_port.c_str(), int(g_port.size()));
}

void draw_menu(Art& a, const View& v)
{
    Dib& d = a.back;
    if (!d.bits || !a.base.bits || !a.font)
        return;
    GdiFlush();
    std::memcpy(d.bits, a.base.bits, size_t(d.w) * d.h * 4);
    const Rows& rows = v.rows;
    const Layout l = layout_for(a, d.h, rows);
    if (l.logo_h)
        blend_logo(d, a, l.logo_x, l.logo_y);
    std::wstring text[kRowKinds];
    bool shown[kRowKinds] = {};
    for (int i = 0; i < rows.n; ++i) {
        text[i] = kLabels[rows.kind[i]];
        shown[i] = true;
    }
    int lit = std::clamp(v.selected, 0, rows.n - 1);
    // While something is under way only its row shows, counting dots.
    const int lit_kind = rows.kind[lit];
    int busy = -1;
    const wchar_t* doing = L"";
    if (v.mode == Mode::Starting || (v.mode == Mode::Leaving && lit_kind != kRowQuit)) {
        busy = rows.find(kRowStart);
        doing = L"Loading";
    } else if (v.mode == Mode::Closing || (v.mode == Mode::Leaving && lit_kind == kRowQuit)) {
        busy = rows.find(kRowQuit);
        doing = L"Closing";
    } else if (v.mode == Mode::Restarting) {
        busy = rows.find(kRowMods);
        doing = L"Restarting";
    }
    if (busy >= 0) {
        for (int i = 0; i < rows.n; ++i)
            shown[i] = i == busy;
        text[busy] = doing + std::wstring(size_t(v.dots), L'.');
        lit = busy;
    }
    HGDIOBJ was = SelectObject(d.dc, a.font);
    {
        const int cy = l.center[lit];
        if (std::strcmp(g_highlight.name, "before") == 0) {
            const int bh = int(l.row_h * 0.86);
            band(d, l.left - int(34 * l.s), cy - bh / 2, l.left + int(600 * l.s), cy + bh / 2, 0.18);
            const int bar_h = std::max(4, a.cap);
            const int bar_w = std::max(3, int(std::lround(5 * l.s)));
            const int bx = l.left - int(std::lround(22 * l.s));
            bar(d, bx, cy - bar_h / 2, bx + bar_w, cy - bar_h / 2 + bar_h, kAccent);
        } else {
            // As long as the longest text it can hold, so the bar keeps its
            // size while "Loading..." counts its dots.
            int text_w = l.label_w;
            for (const wchar_t* t : {L"Loading...", L"Closing...", v.mode == Mode::Restarting ? L"Restarting..." : L""}) {
                SIZE size{};
                if (GetTextExtentPoint32W(d.dc, t, int(std::wcslen(t)), &size))
                    text_w = std::max<int>(text_w, size.cx);
            }
            highlight_bar(d, l, cy, text_w, g_highlight);
        }
    }
    GdiFlush();
    SetBkMode(d.dc, TRANSPARENT);
    SetTextAlign(d.dc, TA_LEFT | TA_TOP | TA_NOUPDATECP);
    for (int i = 0; i < rows.n; ++i) {
        if (!shown[i])
            continue;
        SetTextColor(d.dc, i == lit ? kText : kTextDim);
        const int top = l.center[i] + a.cap / 2 - a.ascent;   // the capitals' middle on the row's
        TextOutW(d.dc, l.left, top, text[i].c_str(), int(text[i].size()));
    }
    // The playthrough Start game goes on with, under it, while its row shows.
    if (l.line_row >= 0 && shown[l.line_row] && a.sub_font) {
        SelectObject(d.dc, a.sub_font);
        SetTextColor(d.dc, g_line_warn ? kWarn : kTextDim);
        SetTextAlign(d.dc, TA_LEFT | TA_TOP | TA_NOUPDATECP);
        const int y = l.center[l.line_row] + a.cap / 2 + int(std::lround(16 * l.s));
        TextOutW(d.dc, l.left, y, g_line.c_str(), int(g_line.size()));
        SelectObject(d.dc, a.font);
    }
    draw_port(a, d, l.s);
    SelectObject(d.dc, was);
    GdiFlush();
}

// The Saves page as it is drawn: a row for each playthrough (its name; under
// it its story %, its newest save's mission and when), then New playthrough
// and Back.
struct SavesView {
    std::vector<std::wstring> names;     // the playthroughs'
    std::vector<std::wstring> details;   // their second lines
    int current = -1;                    // the picked one's row: "current" after its name
    int selected = 0;
    int top = 0;                         // the first row shown (rows out of sight)
    int editing = -1;                    // the row whose name is being typed, or -1
    std::wstring edit;                   // what's typed
    bool caret = true;
    bool all = false;                    // the whole name selected (Ctrl+A)
};

const wchar_t* const kNewLabel = L"New playthrough";
const wchar_t* const kNewDetail = L"The story from the beginning";
const wchar_t* const kBackLabel = L"Back";

// Where the Saves page's rows are, for a window h pixels high: around the
// middle when they all fit, else from a quarter down with the lit row in
// sight (*first: the first row shown, kept between draws).
struct PageLayout {
    double s = 1;
    int left = 0;
    int row_h = 0;               // a one-line row
    int n = 0;
    int first = 0, last = -1;    // the rows shown
    std::vector<int> top, h;     // each shown row's top and height
    int heading_y = 0;           // the heading's baseline
    bool above = false, below = false;
};

// The room between the heading's baseline and the first row's top, rows.
constexpr double kHeadingGap = 0.55;

PageLayout page_layout(const Art& a, int h, int n, int selected, int* first)
{
    PageLayout l;
    l.s = h / 1080.0;
    l.left = int(std::lround(150 * l.s));
    l.row_h = int(std::lround((a.list_px ? a.list_px : a.font_px) * 1.62));
    l.n = n;
    if (n <= 0)
        return l;
    const int tall = int(std::lround(l.row_h * 1.6));
    auto height = [&](int i) { return i == n - 1 ? l.row_h : tall; };   // Back: one line
    const int area_top = int(std::lround(h * 0.25)), area_bottom = h - int(std::lround(130 * l.s));
    const int area = std::max(l.row_h, area_bottom - area_top);
    l.top.assign(size_t(n), 0);
    l.h.assign(size_t(n), 0);
    int total = 0;
    for (int i = 0; i < n; ++i)
        total += height(i);
    int f = std::clamp(*first, 0, n - 1);
    selected = std::clamp(selected, 0, n - 1);
    auto last_from = [&](int from) {
        int y = 0, i = from;
        while (i < n && y + height(i) <= area)
            y += height(i++);
        return std::max(from, i - 1);
    };
    int y = 0;
    if (total <= area) {
        f = 0;
        l.last = n - 1;
        // The heading and the rows together in the middle: the rows lower by
        // half the heading's room (its capitals, about 0.7 of its type's
        // size, and the gap under them).
        const int heading = int(std::lround(0.7 * a.head_px + l.row_h * kHeadingGap));
        y = std::max(area_top, h / 2 - total / 2 + heading / 2);
        y = std::max(area_top, std::min(y, area_bottom - total));   // never into the keys
    } else {
        if (selected < f)
            f = selected;
        while (f < selected && last_from(f) < selected)
            ++f;
        l.last = last_from(f);
        y = area_top;
    }
    l.first = f;
    for (int i = l.first; i <= l.last; ++i) {
        l.top[size_t(i)] = y;
        l.h[size_t(i)] = height(i);
        y += height(i);
    }
    l.above = l.first > 0;
    l.below = l.last < n - 1;
    l.heading_y = l.top[size_t(l.first)] - int(std::lround(l.row_h * kHeadingGap));
    *first = l.first;
    return l;
}

int text_width(HDC dc, HFONT font, const std::wstring& text)
{
    HGDIOBJ was = SelectObject(dc, font);
    SIZE size{};
    GetTextExtentPoint32W(dc, text.c_str(), int(text.size()), &size);
    SelectObject(dc, was);
    return int(size.cx);
}

// A small triangle pointing up or down (rows out of sight), its middle at x, y.
void arrow(HDC dc, int x, int y, int size, bool up, COLORREF colour)
{
    const POINT p[3] = {{x - size, up ? y + size / 2 : y - size / 2},
                        {x + size, up ? y + size / 2 : y - size / 2},
                        {x, up ? y - size / 2 : y + size / 2}};
    HBRUSH b = CreateSolidBrush(colour);
    HGDIOBJ was_b = SelectObject(dc, b), was_p = SelectObject(dc, GetStockObject(NULL_PEN));
    Polygon(dc, p, 3);
    SelectObject(dc, was_b);
    SelectObject(dc, was_p);
    DeleteObject(b);
}

// How the pages show what the keys do: each key in a box, as Manage Mods'
// page shows its keys, in the menu's grey; or not at all (tests only now).
// Boxed, small, at the bottom right.
enum class Hints { Boxed, None };
Hints g_hints = Hints::Boxed;

struct KeyHint {
    const wchar_t* key;
    const wchar_t* does;
};

// A key's box: a rounded rectangle with a border `line` wide in `colour`,
// the picture inside darkened by `fill` (0..1); smoothed edges.
void key_box(Dib& d, double x0, double y0, double x1, double y1, double r, double line, COLORREF colour, double fill)
{
    const double c[3] = {double(GetBValue(colour)), double(GetGValue(colour)), double(GetRValue(colour))};
    for (int y = std::max(0, int(y0) - 1); y < std::min(d.h, int(std::ceil(y1)) + 1); ++y) {
        uint8_t* p = d.bits + (size_t(y) * d.w + std::max(0, int(x0) - 1)) * 4;
        for (int x = std::max(0, int(x0) - 1); x < std::min(d.w, int(std::ceil(x1)) + 1); ++x, p += 4) {
            const double px = x + 0.5, py = y + 0.5;
            const double outer = box_cover(px, py, x0, y0, x1, y1, r);
            if (outer <= 0)
                continue;
            const double inner = box_cover(px, py, x0 + line, y0 + line, x1 - line, y1 - line, std::max(0.0, r - line));
            const double edge = std::max(0.0, outer - inner);
            for (int k = 0; k < 3; ++k) {
                double v = p[k] * (1.0 - fill * inner);
                v += (c[k] - v) * edge;
                p[k] = uint8_t(std::lround(std::clamp(v, 0.0, 255.0)));
            }
        }
    }
}

// A box with rounded corners in colour over what's there, alpha of it (0..1).
void tint_box(Dib& d, double x0, double y0, double x1, double y1, double r, COLORREF colour, double alpha)
{
    const double c[3] = {double(GetBValue(colour)), double(GetGValue(colour)), double(GetRValue(colour))};
    for (int y = std::max(0, int(y0) - 1); y < std::min(d.h, int(std::ceil(y1)) + 1); ++y) {
        uint8_t* p = d.bits + (size_t(y) * d.w + std::max(0, int(x0) - 1)) * 4;
        for (int x = std::max(0, int(x0) - 1); x < std::min(d.w, int(std::ceil(x1)) + 1); ++x, p += 4) {
            const double cover = alpha * box_cover(x + 0.5, y + 0.5, x0, y0, x1, y1, r);
            if (cover <= 0)
                continue;
            for (int k = 0; k < 3; ++k)
                p[k] = uint8_t(std::lround(std::clamp(p[k] + (c[k] - p[k]) * cover, 0.0, 255.0)));
        }
    }
}

// The capitals' height of the font selected into dc, pixels.
int cap_height(HDC dc)
{
    TEXTMETRICW tm{};
    GetTextMetricsW(dc, &tm);
    int cap = tm.tmAscent - tm.tmInternalLeading;
    GLYPHMETRICS gm{};
    const MAT2 same{{0, 1}, {0, 0}, {0, 0}, {0, 1}};
    if (GetGlyphOutlineW(dc, L'H', GGO_METRICS, &gm, 0, nullptr, &same) != GDI_ERROR && gm.gmptGlyphOrigin.y > 0)
        cap = gm.gmptGlyphOrigin.y;
    return cap;
}

// The keys and what they do in a row ending at x = right, the boxes'
// middle at y = mid (window pixels; sizes 1080p pixels times s): each key
// in its box, what it does after it. The same numbers as Manage Mods' page
// uses for its keys in the start menu (the same in
// both): boxes 28 high, 8 padding, corners 4, darkened 35% inside, a
// line round(3s)/2 whole pixels (at least 1); key and word alike, 15 px;
// 9 from a box to its word, 28 between pairs; the callers put the row's
// end 40 in from the right and its middle 40 up from the bottom.
void draw_hints(Art& a, Dib& d, double s, int right, double mid, const std::vector<KeyHint>& hints)
{
    if (g_hints == Hints::None || !a.key_font || hints.empty())
        return;
    HGDIOBJ was = SelectObject(d.dc, a.key_font);
    const int y = int(std::lround(mid + cap_height(d.dc) / 2.0));   // the baseline: the capitals' middle on mid
    const double h = std::round(28 * s), pad = std::round(8 * s), r = 4 * s;
    const double line = std::max(1.0, std::floor(std::round(3 * s) / 2));
    const double word_gap = std::round(9 * s), pair_gap = std::round(28 * s);
    std::vector<double> box_w, word_w;
    double total = 0;
    for (size_t i = 0; i < hints.size(); ++i) {
        box_w.push_back(std::max(h, std::round(text_width(d.dc, a.key_font, hints[i].key) + 2 * pad)));
        word_w.push_back(text_width(d.dc, a.key_font, hints[i].does));
        total += box_w.back() + word_gap + word_w.back() + (i + 1 < hints.size() ? pair_gap : 0);
    }
    struct Place {
        double x0, x1;
        int does_x;
    };
    std::vector<Place> at;
    double cx = std::round(right - total);
    for (size_t i = 0; i < hints.size(); ++i) {
        const Place p{cx, cx + box_w[i], int(std::lround(cx + box_w[i] + word_gap))};
        at.push_back(p);
        cx = p.does_x + word_w[i] + pair_gap;
    }
    const double y0 = std::round(mid - h / 2), y1 = y0 + h;   // on whole pixels
    GdiFlush();
    for (const Place& p : at)
        key_box(d, p.x0, y0, p.x1, y1, r, line, kNote, 0.35);
    SetBkMode(d.dc, TRANSPARENT);
    SetTextColor(d.dc, kNote);
    for (size_t i = 0; i < hints.size(); ++i) {
        SetTextAlign(d.dc, TA_CENTER | TA_BASELINE | TA_NOUPDATECP);
        TextOutW(d.dc, int(std::lround((at[i].x0 + at[i].x1) / 2)), y, hints[i].key, int(std::wcslen(hints[i].key)));
        SetTextAlign(d.dc, TA_LEFT | TA_BASELINE | TA_NOUPDATECP);
        TextOutW(d.dc, at[i].does_x, y, hints[i].does, int(std::wcslen(hints[i].does)));
    }
    SelectObject(d.dc, was);
}

void draw_saves(Art& a, const SavesView& v)
{
    Dib& d = a.back;
    if (!d.bits || !a.base.bits || !a.list_font || !a.detail_font || !a.tag_font)
        return;
    GdiFlush();
    std::memcpy(d.bits, a.base.bits, size_t(d.w) * d.h * 4);
    const int np = int(v.names.size()), n = np + 2;
    int first = v.top;
    const PageLayout pl = page_layout(a, d.h, n, v.selected, &first);
    Layout l;   // for the bar
    l.s = pl.s;
    l.left = pl.left;
    l.row_h = pl.row_h;
    const int tag_gap = int(std::lround(20 * pl.s));
    auto name_of = [&](int i) -> std::wstring {
        if (i < np)
            return i == v.editing ? v.edit : v.names[size_t(i)];
        return i == np ? kNewLabel : kBackLabel;
    };
    auto detail_of = [&](int i) -> std::wstring {
        if (i < np)
            return i == v.editing ? std::wstring(L"Type a new name") : v.details[size_t(i)];
        return i == np ? kNewDetail : L"";
    };
    // The bar as long as the longest text of any row, so it keeps its size.
    int text_w = 0;
    for (int i = 0; i < n; ++i) {
        int w = text_width(d.dc, a.list_font, name_of(i));
        if (i == v.current && i != v.editing)
            w += tag_gap + text_width(d.dc, a.tag_font, L"current");
        text_w = std::max({text_w, w, text_width(d.dc, a.detail_font, detail_of(i))});
    }
    text_w = std::min(text_w, std::max(pl.left, int(d.w * 0.62) - pl.left));
    if (v.selected >= pl.first && v.selected <= pl.last) {
        const size_t i = size_t(v.selected);
        const double y0 = pl.top[i] + pl.row_h * 0.11, y1 = pl.top[i] + pl.h[i] - pl.row_h * 0.11;
        if (std::strcmp(g_highlight.name, "before") == 0)
            band(d, pl.left - int(34 * pl.s), int(y0), pl.left + int(600 * pl.s), int(y1), 0.18);
        else
            highlight_box(d, l, y0, y1, text_w, g_highlight);
    }
    GdiFlush();
    HGDIOBJ was = SelectObject(d.dc, a.tag_font);
    SetBkMode(d.dc, TRANSPARENT);
    // The heading: the page's title, bigger than its rows.
    SelectObject(d.dc, a.head_font ? a.head_font : a.font);
    SetTextColor(d.dc, kText);
    SetTextAlign(d.dc, TA_LEFT | TA_BASELINE | TA_NOUPDATECP);
    SetTextCharacterExtra(d.dc, int(std::lround(2 * pl.s)));
    TextOutW(d.dc, pl.left, pl.heading_y, L"SAVES", 5);
    SetTextCharacterExtra(d.dc, 0);
    for (int i = pl.first; i <= pl.last; ++i) {
        const bool lit = i == v.selected;
        const int cy = pl.top[size_t(i)] + pl.row_h / 2;   // the name's capitals' middle
        const std::wstring name = name_of(i);
        SelectObject(d.dc, a.list_font);
        const int name_w = text_width(d.dc, a.list_font, name);
        if (i == v.editing && v.all && !name.empty()) {
            // The whole name selected (Ctrl+A): behind it a box of the
            // menu's coral, half seen through; no caret.
            GdiFlush();
            const double pad = std::round(4 * pl.s);
            tint_box(d, pl.left - pad, cy - a.list_cap / 2.0 - std::round(7 * pl.s), pl.left + name_w + pad,
                     cy + a.list_cap / 2.0 + std::round(8 * pl.s), 3 * pl.s, kSelect, 0.5);
        }
        SetTextColor(d.dc, lit ? kText : kTextDim);
        SetTextAlign(d.dc, TA_LEFT | TA_TOP | TA_NOUPDATECP);
        TextOutW(d.dc, pl.left, cy + a.list_cap / 2 - a.list_ascent, name.c_str(), int(name.size()));
        if (i == v.editing && v.caret && !v.all) {
            const int cx = pl.left + name_w + int(std::lround(5 * pl.s));
            RECT caret{cx, cy - a.list_cap / 2 - int(std::lround(4 * pl.s)), cx + std::max(2, int(std::lround(3 * pl.s))),
                       cy + a.list_cap / 2 + int(std::lround(4 * pl.s))};
            HBRUSH white = CreateSolidBrush(kText);
            FillRect(d.dc, &caret, white);
            DeleteObject(white);
        }
        if (i == v.current && i != v.editing) {
            SelectObject(d.dc, a.tag_font);
            SetTextColor(d.dc, kCurrent);
            SetTextAlign(d.dc, TA_LEFT | TA_BASELINE | TA_NOUPDATECP);
            TextOutW(d.dc, pl.left + name_w + tag_gap, cy + a.list_cap / 2, L"current", 7);
        }
        const std::wstring detail = detail_of(i);
        if (!detail.empty()) {
            SelectObject(d.dc, a.detail_font);
            SetTextColor(d.dc, lit ? kSubLit : kNote);
            SetTextAlign(d.dc, TA_LEFT | TA_TOP | TA_NOUPDATECP);
            TextOutW(d.dc, pl.left, cy + a.list_cap / 2 + int(std::lround(14 * pl.s)), detail.c_str(), int(detail.size()));
        }
    }
    const int arrow_x = pl.left - int(std::lround(52 * pl.s)), arrow_size = std::max(4, int(std::lround(9 * pl.s)));
    if (pl.above)
        arrow(d.dc, arrow_x, pl.top[size_t(pl.first)] + pl.row_h / 2, arrow_size, true, kTextDim);
    if (pl.below)
        arrow(d.dc, arrow_x, pl.top[size_t(pl.last)] + pl.row_h / 2, arrow_size, false, kTextDim);
    // What the keys do, at the bottom right (as on Manage Mods' page).
    // The words with a capital, as Manage Mods' page writes its own.
    const std::vector<KeyHint> hints =
        v.editing >= 0 ? std::vector<KeyHint>{{L"Enter", L"Keep"}, {L"Esc", L"Cancel"}}
                       : std::vector<KeyHint>{{L"Enter", L"Pick"}, {L"F2", L"Rename"}, {L"Esc", L"Back"}};
    // The middle unrounded, as Manage Mods' page places it (its 1040 of 1080).
    draw_hints(a, d, pl.s, d.w - int(std::lround(40 * pl.s)), d.h - 40 * pl.s, hints);
    draw_port(a, d, pl.s);
    SelectObject(d.dc, was);
    GdiFlush();
}

// The card as the watcher last saw it, for the menu to draw; none while
// at.w is 0.
struct CardShot {
    Card at;
    int pic_w = 0, pic_h = 0;    // the game's picture it was in
    std::vector<uint8_t> px;     // at.w x at.h, BGRA, as in the picture
};
std::mutex g_card_mutex;
CardShot g_card;
UINT g_card_msg = 0;   // posted to the menu: the card has changed

// The card's pixels from the game's picture (w x h), for the menu. Whether
// it looks different from the one kept before (a digit, a bit of its bar).
bool keep_card(const uint8_t* bgra, int w, int h, const Card& c)
{
    std::lock_guard<std::mutex> lock(g_card_mutex);
    const bool same_size = g_card.at.w == c.w && g_card.at.h == c.h;
    g_card.at = c;
    g_card.pic_w = w;
    g_card.pic_h = h;
    g_card.px.resize(size_t(c.w) * c.h * 4);
    int different = 0;
    for (int y = 0; y < c.h; ++y) {
        const uint8_t* now = bgra + (size_t(c.y + y) * w + c.x) * 4;
        uint8_t* kept = g_card.px.data() + size_t(y) * c.w * 4;
        for (int x = 0; same_size && x < c.w; ++x)
            different += alike(now + size_t(x) * 4, kept + size_t(x) * 4, 24) ? 0 : 1;
        std::memcpy(kept, now, size_t(c.w) * 4);
    }
    return !same_size || different >= 3;
}

void drop_card()
{
    std::lock_guard<std::mutex> lock(g_card_mutex);
    g_card = CardShot{};
}

// Where the card goes in a menu picture of dw x dh: where the game has it,
// or centred across at the same height while the sizes differ. Empty if none.
RECT card_place(const CardShot& c, int dw, int dh)
{
    if (c.at.w <= 0 || c.at.h <= 0)
        return RECT{};
    int x = c.at.x;
    const int y = c.at.y;
    if (c.pic_w != dw || c.pic_h != dh)
        x = (dw - c.at.w) / 2;
    if (x < 0 || y < 0 || x + c.at.w > dw || y + c.at.h > dh)
        return RECT{};
    return RECT{x, y, x + c.at.w, y + c.at.h};
}

// How much of its pixel (i, j) the card covers: all, but at its corners,
// rounded by 10 of its 400 units across.
double card_cover(int i, int j, int w, int h)
{
    const double r = std::clamp(w / 40.0, 1.0, std::max(1.0, h / 2.0));
    const double px = i + 0.5, py = j + 0.5;
    const double cx = px < r ? r : (px > w - r ? w - r : px);
    const double cy = py < r ? r : (py > h - r ? h - r : py);
    return std::clamp(r - std::hypot(px - cx, py - cy) + 0.5, 0.0, 1.0);
}

// The card on the menu's picture, as VODKA drew it over the game's colour,
// with the menu's picture in place of that colour where its rounded corners
// let it through: card + (1 - cover) x (menu - game's colour). Returns where.
RECT draw_card(Dib& d)
{
    std::lock_guard<std::mutex> lock(g_card_mutex);
    const CardShot& c = g_card;
    const RECT r = card_place(c, d.w, d.h);
    if (r.right <= r.left || !d.bits || c.px.size() < size_t(c.at.w) * c.at.h * 4)
        return RECT{};
    GdiFlush();
    for (int j = 0; j < c.at.h; ++j) {
        const uint8_t* src = c.px.data() + size_t(j) * c.at.w * 4;
        uint8_t* dst = d.bits + (size_t(r.top + j) * d.w + r.left) * 4;
        for (int i = 0; i < c.at.w; ++i, src += 4, dst += 4) {
            const double through = 1.0 - card_cover(i, j, c.at.w, c.at.h);
            for (int k = 0; k < 3; ++k) {
                const long v = std::lround(src[k] + through * (double(dst[k]) - c.at.bg[k]));
                dst[k] = uint8_t(std::clamp(v, 0L, 255L));
            }
        }
    }
    return r;
}

// ----------------------------------------------------------- the watcher --
// A thread of its own takes the game window's picture: every 0.5 s until the
// start screen is first seen, then every second while the menu waits; every
// 0.25 s after Start game, pressing A for the game while the start screen is
// up, until it has gone; and every 0.25 s while VODKA's shader progress card
// is in it, copying the card for the menu.

UINT g_done_msg = 0;   // wParam: why the watching ended (Ended)
UINT g_seen_msg = 0;   // the start screen is up for the first time
std::atomic<bool> g_seen_start{false};
enum Ended : WPARAM { kGaveUp = 0, kStarted = 1, kGone = 2 };

// Start game asked for by the menu, then A pressed for the game by the
// watcher. The menu can take it back only while A hasn't been pressed.
enum StartState : int { kNotAsked = 0, kAsked, kPressed };
std::atomic<int> g_start{kNotAsked};

// Start game waits while VODKA's shader progress is up: while
// they are built, the game can be very slow.
uint64_t g_progress_gone_ms = 1000;      // out of the pictures this long: gone, not just missed in one
uint64_t g_progress_stuck_ms = 180000;   // looking the same this long: stuck (VODKA's log says so after 30 s)
uint64_t g_no_start_ms = 600000;         // no start screen this long after Start game: the menu steps aside

// The progress over the watcher's pictures; times in GetTickCount64's ms.
struct ProgressWait {
    uint64_t seen = 0;    // when it was last in a picture; 0: never
    uint64_t moved = 0;   // when it last looked different
    int misses = 0;       // pictures in a row without it

    bool gone(uint64_t now) const { return !seen || (misses >= 2 && now - seen >= g_progress_gone_ms); }
    bool stuck(uint64_t now) const { return now - moved >= g_progress_stuck_ms; }
    bool holds(uint64_t now) const { return !gone(now) && !stuck(now); }
    void picture(uint64_t now, bool up, bool different)
    {
        if (!up) {
            ++misses;
            return;
        }
        if (different || gone(now))
            moved = now;
        seen = now;
        misses = 0;
    }
};

std::atomic<bool> g_watch_stop{false};
HANDLE g_watch_wake = nullptr;
HANDLE g_watch_thread = nullptr;
HWND g_watch_game = nullptr;
HWND g_watch_reply = nullptr;
bool g_any_front = false;   // tests: press without a window of this process in front

bool ours_in_front()
{
    if (g_any_front)
        return true;
    const HWND front = real_front();
    DWORD pid = 0;
    if (front)
        GetWindowThreadProcessId(front, &pid);
    return pid == GetCurrentProcessId();
}

DWORD WINAPI watch_thread(void*)
{
    const HWND game = g_watch_game;
    if (DPI_AWARENESS_CONTEXT dpi = GetWindowDpiAwarenessContext(game))
        SetThreadDpiAwarenessContext(dpi);
    Dib dib;
    Screen last = Screen::Unknown;
    bool seen_start = false, told_front = false;
    uint64_t asked_at = 0, last_press = 0, fail_since = 0, other_since = 0;
    int presses = 0, gone = 0;   // gone: pictures in a row without the start screen, once it was seen
    uint64_t gone_since = 0;     // since when
    bool card_up = false;        // VODKA's card is in the menu
    int card_misses = 0, card_seen = 0;
    Card card_was;
    ProgressWait progress;
    uint64_t wait_from = 0;      // since when Start game waits for VODKA's progress; 0: it doesn't
    unsigned long long shots = 0;
    double shot_ms = 0, shot_most = 0;
    LARGE_INTEGER freq{};
    QueryPerformanceFrequency(&freq);
    auto end = [&](Ended why) {
        if (g_watch_reply)
            PostMessageW(g_watch_reply, g_done_msg, why, 0);
    };
    while (!g_watch_stop.load()) {
        const bool asked = g_start.load() != kNotAsked;
        WaitForSingleObject(g_watch_wake, asked || card_up ? 250 : (seen_start ? 1000 : 500));
        if (g_watch_stop.load())
            break;
        const uint64_t now = GetTickCount64();
        if (g_start.load() == kNotAsked) {   // or taken back: Esc while it waits, or the game is being closed
            asked_at = 0;
            wait_from = 0;
        } else if (!asked_at) {
            asked_at = now;
            gone = 0;
            gone_since = 0;
        }
        if (!IsWindow(game)) {
            log_line("the game's window is gone");
            end(kGone);
            break;
        }
        if (IsIconic(game))
            continue;
        Screen screen = Screen::Unknown;
        Look look;
        LARGE_INTEGER t0{}, t1{};
        QueryPerformanceCounter(&t0);
        const bool grabbed = grab_screen(game, dib, &screen, &look);
        QueryPerformanceCounter(&t1);
        if (grabbed && freq.QuadPart) {
            const double ms = double(t1.QuadPart - t0.QuadPart) * 1000.0 / double(freq.QuadPart);
            ++shots;
            shot_ms += ms;
            shot_most = std::max(shot_most, ms);
        }
        if (!grabbed) {
            if (!fail_since) {
                fail_since = now;
                log_line("the game window's picture can't be taken (error %lu)", GetLastError());
            }
            if (!ours_in_front())
                fail_since = now;   // nobody at the game (a locked PC): the 10 s count once it is in front again
            if (asked_at && now - fail_since >= 10000) {
                log_line("no picture of the game window for 10 s: the menu steps aside");
                end(kGaveUp);
                break;
            }
            continue;
        }
        if (fail_since)
            log_line("the game window's picture can be taken again");
        fail_since = 0;
        if (screen != last) {
            log_line("the game shows %s (middle %d,%d,%d, %d%% even; %d white at the bottom right)", screen_name(screen),
                     look.median[0], look.median[1], look.median[2], look.even, look.bright);
            last = screen;
        }
        // VODKA's shader progress card, into the menu; gone after 2 pictures
        // without it.
        Card card;
        const bool found = find_card(dib.bits, dib.w, dib.h, size_t(dib.w) * 4, &card);
        const bool different = found && keep_card(dib.bits, dib.w, dib.h, card);
        progress.picture(now, found && card.progress, different);
        if (found) {
            if (!card_up)
                log_line("VODKA's shader progress shows: %dx%d at %d,%d of the game's %dx%d, on %d,%d,%d; in the menu too",
                         card.w, card.h, card.x, card.y, dib.w, dib.h, card.bg[2], card.bg[1], card.bg[0]);
            else if (card.w != card_was.w || card.h != card_was.h || card.x != card_was.x || card.y != card_was.y)
                log_line("VODKA's shader progress: now %dx%d at %d,%d of the game's %dx%d", card.w, card.h, card.x,
                         card.y, dib.w, dib.h);
            card_was = card;
            card_up = true;
            card_misses = 0;
            ++card_seen;
            if (g_watch_reply && g_card_msg)
                PostMessageW(g_watch_reply, g_card_msg, 0, 0);
        } else if (card_up && ++card_misses >= 2) {
            drop_card();
            card_up = false;
            log_line("VODKA's shader progress has gone (%d pictures with it): gone from the menu", card_seen);
            card_seen = 0;
            if (g_watch_reply && g_card_msg)
                PostMessageW(g_watch_reply, g_card_msg, 0, 0);
        }
        if (screen == Screen::Start) {
            seen_start = true;
            if (!g_seen_start.exchange(true) && g_watch_reply && g_seen_msg)
                PostMessageW(g_watch_reply, g_seen_msg, 0, 0);
        }
        other_since = screen == Screen::Other ? (other_since ? other_since : now) : 0;
        // The start screen gone: the game is loading (after A, or by itself):
        // 3 pictures and 0.4 s without it after Start game, else 9 s. While
        // Start game waits, which can take long, black doesn't say so: a
        // locked PC or a display asleep can give that.
        if (screen == Screen::Start || !seen_start) {
            gone = 0;
            gone_since = 0;
        } else {
            ++gone;
            gone_since = gone_since ? gone_since : now;
        }
        if (gone >= 3 && now - gone_since >= (asked_at ? 400u : 9000u) && (!wait_from || screen == Screen::Other)) {
            log_line(presses ? "the start screen has gone: the game is loading"
                             : "the game has left its start screen by itself");
            end(kStarted);
            break;
        }
        if (!seen_start && other_since && now - other_since >= 60000) {
            log_line("the game shows no start screen, something else for a minute: the menu steps aside");
            end(kGaveUp);
            break;
        }
        if (!asked_at)
            continue;
        if (!seen_start && now - std::max(asked_at, progress.seen) >= g_no_start_ms) {
            log_line("no start screen %llu minutes after Start game: the menu steps aside",
                     static_cast<unsigned long long>(g_no_start_ms / 60000));
            end(kGaveUp);
            break;
        }
        if (screen != Screen::Start || (presses && now - last_press < 4000))
            continue;
        if (progress.holds(now)) {
            if (!wait_from) {
                wait_from = now;
                log_line("Start game waits until VODKA's shader progress has gone");
            }
            continue;
        }
        if (wait_from) {
            log_line(progress.gone(now) ? "VODKA's shader progress has gone: Start game goes on, after %.1f s"
                                        : "VODKA's shader progress is stuck: Start game goes on without it, after %.1f s",
                     double(now - wait_from) / 1000.0);
            wait_from = 0;
        }
        if (!ours_in_front()) {
            if (!told_front)
                log_line("waiting to press A: no window of the game is in front");
            told_front = true;
            continue;
        }
        if (presses >= 6) {
            log_line("the start screen took no A in 6 presses: the menu steps aside");
            end(kGaveUp);
            break;
        }
        int state = kAsked;
        if (!g_start.compare_exchange_strong(state, kPressed) && state != kPressed)
            continue;   // taken back since this picture
        g_press_until.store(now + 250);
        last_press = now;
        ++presses;
        told_front = false;
        log_line("pressed A for the game (Enter) (%d)", presses);
    }
    if (shots)
        log_line("pictures of the game: %llu, %.1f ms each on average, %.1f ms at most", shots, shot_ms / double(shots),
                 shot_most);
    dib.free();
    return 0;
}

void start_watching(HWND game, HWND reply)
{
    drop_card();
    g_watch_game = game;
    g_watch_reply = reply;
    g_watch_stop.store(false);
    g_watch_wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    g_watch_thread = CreateThread(nullptr, 0, &watch_thread, nullptr, 0, nullptr);
}

void stop_watching()
{
    g_watch_stop.store(true);
    if (g_watch_wake)
        SetEvent(g_watch_wake);
}

void join_watching()
{
    stop_watching();
    if (g_watch_thread) {
        if (WaitForSingleObject(g_watch_thread, 5000) == WAIT_TIMEOUT)
            log_line("the watcher is still taking a picture; left to end by itself");
        CloseHandle(g_watch_thread);
        g_watch_thread = nullptr;
    }
    if (g_watch_wake)
        CloseHandle(g_watch_wake);
    g_watch_wake = nullptr;
}

// ---------------------------------------------------------------- the menu --

constexpr UINT_PTR kTimerFollow = 1, kTimerFade = 3, kTimerDots = 4, kTimerClose = 5, kTimerCaret = 6;
// The menu shown in full: 254 of 255. A window that lets anything through
// never covers the game's completely, so Windows keeps taking the game's
// frames and its picture (PrintWindow) stays current; 1/255 doesn't show.
constexpr double kShown = 254.0 / 255.0;

// --------------------------------------------- the port and its version --

std::string read_small(const std::wstring& file, DWORD most = 65536)
{
    std::string out;
    HANDLE f = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return out;
    out.resize(most);
    DWORD got = 0;
    if (!ReadFile(f, out.data(), most, &got, nullptr))
        got = 0;
    out.resize(got);
    CloseHandle(f);
    return out;
}

std::string trimmed(const std::string& s)
{
    const size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos)
        return {};
    return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}

// `key = "value"` in a TOML file's [section]; empty if it isn't a plain
// string there (`version.workspace = true` isn't).
std::string toml_string(const std::string& text, const std::string& section, const std::string& key)
{
    std::string current;
    size_t at = 0;
    while (at < text.size()) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos)
            end = text.size();
        const std::string line = trimmed(text.substr(at, end - at));
        at = end + 1;
        if (line.empty() || line[0] == '#')
            continue;
        if (line[0] == '[') {
            const size_t close = line.find(']');
            current = close == std::string::npos ? std::string() : trimmed(line.substr(1, close - 1));
            continue;
        }
        if (current != section || line.compare(0, key.size(), key) != 0)
            continue;
        size_t p = key.size();
        while (p < line.size() && (line[p] == ' ' || line[p] == '\t'))
            ++p;
        if (p >= line.size() || line[p] != '=')
            continue;
        ++p;
        while (p < line.size() && (line[p] == ' ' || line[p] == '\t'))
            ++p;
        if (p >= line.size() || line[p] != '"')
            return {};
        const size_t q = line.find('"', p + 1);
        return q == std::string::npos ? std::string() : line.substr(p + 1, q - p - 1);
    }
    return {};
}

// A version as the ports' are: a digit first, then digits, letters, dots,
// dashes or pluses, 32 at most.
bool version_like(const std::string& v)
{
    if (v.empty() || v.size() > 32 || v[0] < '0' || v[0] > '9')
        return false;
    for (const char c : v)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '.' || c == '-' ||
              c == '+'))
            return false;
    return true;
}

// A text of a program's version resource (L"ProductName"), in the first
// language it is written in; empty: no such resource, or not that text.
std::string program_text(const std::wstring& exe, const wchar_t* key)
{
    // Windows' own version.dll, by its full path: mods put one of their own
    // beside a game's program.
    static const HMODULE dll = [] {
        wchar_t system[MAX_PATH] = {};
        const UINT n = GetSystemDirectoryW(system, MAX_PATH);
        return n && n < MAX_PATH ? LoadLibraryW((std::wstring(system) + L"\\version.dll").c_str()) : HMODULE{};
    }();
    if (!dll)
        return {};
    const auto size = reinterpret_cast<DWORD(WINAPI*)(LPCWSTR, LPDWORD)>(GetProcAddress(dll, "GetFileVersionInfoSizeW"));
    const auto info =
        reinterpret_cast<BOOL(WINAPI*)(LPCWSTR, DWORD, DWORD, LPVOID)>(GetProcAddress(dll, "GetFileVersionInfoW"));
    const auto query = reinterpret_cast<BOOL(WINAPI*)(LPCVOID, LPCWSTR, LPVOID*, PUINT)>(GetProcAddress(dll, "VerQueryValueW"));
    if (!size || !info || !query)
        return {};
    DWORD unused = 0;
    const DWORD n = size(exe.c_str(), &unused);
    if (!n || n > 65536)
        return {};
    std::vector<uint8_t> data(n);
    void* at = nullptr;
    UINT length = 0;
    if (!info(exe.c_str(), 0, n, data.data()) || !query(data.data(), L"\\VarFileInfo\\Translation", &at, &length) ||
        !at || length < 2 * sizeof(WORD))
        return {};
    const WORD* const language = static_cast<const WORD*>(at);
    wchar_t name[80];
    std::swprintf(name, 80, L"\\StringFileInfo\\%04x%04x\\%ls", unsigned(language[0]), unsigned(language[1]), key);
    if (!query(data.data(), name, &at, &length) || !at || !length)
        return {};
    const wchar_t* const said = static_cast<const wchar_t*>(at);
    return utf8(std::wstring(said, wcsnlen(said, length)));
}

// The name a program gives itself, if it can stand at the top right: letters,
// digits, spaces, dots, dashes and underscores, 40 at most, a letter first;
// else empty.
std::string product_name(const std::wstring& exe)
{
    const std::string s = trimmed(program_text(exe, L"ProductName"));
    if (s.empty() || s.size() > 40 || !((s[0] >= 'a' && s[0] <= 'z') || (s[0] >= 'A' && s[0] <= 'Z')))
        return {};
    for (const char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == ' ' || c == '.' ||
              c == '-' || c == '_'))
            return {};
    return s;
}

// The source checkout a port's program was built in, where it is
// <checkout>\target\<profile>\vodka.exe; empty if it isn't in one.
std::wstring checkout_of(const std::wstring& exe)
{
    const std::wstring target = folder_of(folder_of(exe));
    return _wcsicmp(file_name(target).c_str(), L"target") == 0 ? folder_of(target) : std::wstring();
}

// The start of a text that can stand in a port's name: letters, digits, dots,
// dashes and underscores, 40 at most, from a letter on; else empty.
std::string name_start(const std::string& s)
{
    const auto letter = [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); };
    size_t n = 0;
    while (n < s.size() && n < 40 &&
           (letter(s[n]) || (n && ((s[n] >= '0' && s[n] <= '9') || s[n] == '.' || s[n] == '-' || s[n] == '_'))))
        ++n;
    return s.substr(0, n);
}

// The name of the repository a checkout came from, from its .git\config: the
// last part of origin's address, without ".git"
// ("https://host/owner/vodka.git": "vodka"). Nothing else of the
// address is kept or logged: a password can stand in it. Empty: no origin, or
// that part isn't a name.
std::string origin_name(const std::string& config)
{
    bool origin = false;
    size_t at = 0;
    while (at < config.size()) {
        size_t end = config.find('\n', at);
        if (end == std::string::npos)
            end = config.size();
        const std::string line = trimmed(config.substr(at, end - at));
        at = end + 1;
        if (!line.empty() && line[0] == '[') {
            origin = line == "[remote \"origin\"]";
            continue;
        }
        const size_t eq = line.find('=');
        if (!origin || eq == std::string::npos || trimmed(line.substr(0, eq)) != "url")
            continue;
        std::string url = trimmed(line.substr(eq + 1));
        while (!url.empty() && (url.back() == '/' || url.back() == '\\'))
            url.pop_back();
        if (url.size() > 4 && url.compare(url.size() - 4, 4, ".git") == 0)
            url.resize(url.size() - 4);
        const size_t cut = url.find_last_of("/\\:");
        const std::string name = cut == std::string::npos ? std::string() : url.substr(cut + 1);
        return name_start(name) == name ? name : std::string();
    }
    return {};
}

// The name of the port whose program this is, and where it was read: what the
// program calls itself; else that of the
// repository its checkout came from; else of its folder among the launcher's
// (sources\vodka, but not custom, custom2 and custom3, which hold any
// repository); else its file's.
std::string port_name_for(const std::wstring& exe, std::wstring* from)
{
    if (const std::string own = product_name(exe); !own.empty()) {
        if (from)
            *from = exe;
        return own;
    }
    const std::wstring root = checkout_of(exe);
    if (!root.empty()) {
        const std::wstring config = root + L"\\.git\\config";
        std::string name = origin_name(read_small(config));
        if (!name.empty()) {
            if (from)
                *from = config;
            return name;
        }
        name = utf8(file_name(root));
        if (_wcsicmp(file_name(folder_of(root)).c_str(), L"sources") == 0 &&
            _wcsnicmp(file_name(root).c_str(), L"custom", 6) != 0 && name_start(name) == name) {
            if (from)
                *from = root;
            return name;
        }
    }
    if (from)
        *from = exe;
    const std::string file = utf8(file_name(exe));
    return name_start(file.substr(0, file.rfind('.')));
}

// What the top right shows: the port's name in capitals, as VODKA's F10 menu
// writes its own, and its version if that is known ("VODKA CONTINUED 1.1.3").
std::wstring port_text(std::string name, const std::string& version)
{
    for (char& c : name)
        if (c >= 'a' && c <= 'z')
            c = char(c - 'a' + 'A');
    if (!name.empty() && !version.empty())
        name += ' ';
    name += version;
    return std::wstring(name.begin(), name.end());
}

// The version of the port whose program this is, and where it was read: the
// program's own; else its source checkout's. Empty
// if the program isn't in a checkout's target\<profile> folder, or
// neither file there names one.
std::string port_version_for(const std::wstring& exe, std::wstring* from)
{
    if (!product_name(exe).empty()) {
        for (const wchar_t* key : {L"ProductVersion", L"FileVersion"}) {
            const std::string own = trimmed(program_text(exe, key));
            if (!version_like(own))
                continue;
            if (from)
                *from = exe;
            return own;
        }
    }
    const std::wstring root = checkout_of(exe);
    if (root.empty())
        return {};
    const std::wstring cargo = root + L"\\apps\\larp\\Cargo.toml";
    const std::string toml = read_small(cargo);
    std::string v = toml_string(toml, "package", "version");
    if (v.empty() && toml.find("version.workspace") != std::string::npos) {
        v = toml_string(read_small(root + L"\\Cargo.toml"), "workspace.package", "version");
        if (version_like(v) && from)
            *from = root + L"\\Cargo.toml";
    } else if (version_like(v) && from) {
        *from = cargo;
    }
    if (version_like(v))
        return v;
    const std::wstring record = root + L"\\.launcher-source";
    const std::string source = read_small(record, 4096);
    size_t at = 0;
    while (at < source.size()) {
        size_t end = source.find('\n', at);
        if (end == std::string::npos)
            end = source.size();
        const std::string line = trimmed(source.substr(at, end - at));
        at = end + 1;
        if (line.compare(0, 4, "tag=") != 0)
            continue;
        std::string tag = trimmed(line.substr(4));
        if (!tag.empty() && (tag[0] == 'v' || tag[0] == 'V'))
            tag.erase(0, 1);
        if (version_like(tag)) {
            if (from)
                *from = record;
            return tag;
        }
    }
    return {};
}

// ------------------------------------------------------------ playthroughs --
// Each playthrough is a story of its own, with its own story saves. The
// game's saves are VODKA's (larp-hle xgamesave.rs): in
// <data>\7952987A\saves\0009000000000001\<configuration>\, "the game's save
// folder", one folder per container named <name>~<16 hex digits>. SARC0000
// and up are the manual saves, SARC0015 the autosave: the story saves.
// Player and SettingsProfileSettings are shared by every playthrough. VODKA
// reads the folder anew for every save call and keeps nothing in between.
//   The current playthrough's story saves are in the game's save folder;
// every other one's wait in its folder in saves\playthroughs\, where VODKA
// never looks (it reads only the configuration's folder) and which the
// launcher's backups of saves\ take along. saves\playthroughs\
// playthroughs.ini names the playthroughs and says which is current.
//   Each folder is named for its playthrough (since 1.4.0): its number, the
// mission of its newest story save and its story %, "1 - A Quiet Beginning
// 12%" (playthrough_files.h). Start Menu names them at every start and
// after a switch; Start Menu Progress renames the current one's while the
// game plays, when its mission or % changes (that folder holds only its
// progress.ini then). A folder is found by its number: of two with the
// same number (a copy), the one named as it should be; if that can't be
// told, the playthrough can't be switched to or from and nothing of it is
// renamed.
//   The game reads its story
// saves only after Start game: while it starts, before its start screen, it
// lists the containers and reads only Player and the settings. So a pick is
// carried out at Start game: once the start screen is up, and before A is
// pressed for the game, the current story saves move to their
// playthrough's folder and the picked one's move in (whole folders renamed
// on one drive). A switch under way is written in playthroughs.ini first,
// so one cut short is finished or undone at the next start. A playthrough
// with no story saves starts the story anew.
//   The story %: Start Menu Progress (StartMenuProgress.asi, a VISE plugin)
// hears the % the game sets while it plays and writes it to the current
// playthrough's progress.ini; the menu shows the last one written.

std::wstring wide(const std::string& text)
{
    if (text.empty())
        return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0);
    std::wstring out(size_t(std::max(n, 0)), L'\0');
    if (n > 0)
        MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), out.data(), n);
    return out;
}

using ptf::folders_in;   // (playthrough_files.h)
using ptf::is_file;
using ptf::is_folder;

bool exists(const std::wstring& path)
{
    return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

std::wstring env_var(const wchar_t* name)
{
    std::wstring v(32768, L'\0');
    const DWORD n = GetEnvironmentVariableW(name, v.data(), DWORD(v.size()));
    v.resize(n < v.size() ? n : 0);
    return v;
}

// Inside a VODKA checkout: a .larp-root file in the folder or above it.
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

// VODKA's data folder, as VODKA finds it (larp-core config.rs):
// LARP_DATA_DIR; else a "data" folder beside vodka.exe, when it isn't
// inside a VODKA checkout; else %LOCALAPPDATA%\larp\data.
std::wstring larp_data_folder()
{
    const std::wstring set = env_var(L"LARP_DATA_DIR");
    if (!set.empty())
        return set;
    const std::wstring beside = folder_of(module_path(nullptr)) + L"\\data";
    if (is_folder(beside) && !in_checkout(beside))
        return beside;
    const std::wstring local = env_var(L"LOCALAPPDATA");
    return local.empty() ? std::wstring() : local + L"\\larp\\data";
}

// The game's save folder, its story saves and their headers, and the
// playthroughs' folder names: playthrough_files.h, shared with Start Menu
// Progress.
using ptf::find_game_folder;
using ptf::folder_name;
using ptf::folder_number;
using ptf::FolderTurn;
using ptf::kConfigFolder;
using ptf::kTitleFolder;
using ptf::kUserFolder;
using ptf::mission_of;
using ptf::read_save;
using ptf::read_saves;
using ptf::Save;
using ptf::story_save_name;
using ptf::story_saves_in;

struct IniSection {
    std::string name;
    std::vector<std::pair<std::string, std::string>> keys;
    std::string get(const char* key) const
    {
        for (const auto& kv : keys)
            if (kv.first == key)
                return kv.second;
        return {};
    }
};

std::vector<IniSection> parse_ini(const std::string& text)
{
    std::vector<IniSection> out;
    size_t at = text.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
    while (at < text.size()) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos)
            end = text.size();
        const std::string line = trimmed(text.substr(at, end - at));
        at = end + 1;
        if (line.empty() || line[0] == ';' || line[0] == '#')
            continue;
        if (line.front() == '[' && line.back() == ']') {
            out.push_back({trimmed(line.substr(1, line.size() - 2)), {}});
            continue;
        }
        const size_t eq = line.find('=');
        if (eq != std::string::npos && !out.empty())
            out.back().keys.emplace_back(trimmed(line.substr(0, eq)), trimmed(line.substr(eq + 1)));
    }
    return out;
}

// A whole number, at most 9 digits; -1 if it isn't one.
long whole(const std::string& s)
{
    if (s.empty() || s.size() > 9)
        return -1;
    long v = 0;
    for (const char c : s) {
        if (c < '0' || c > '9')
            return -1;
        v = v * 10 + (c - '0');
    }
    return v;
}

// "12.49" (the decimal point a dot, whatever the language); false if not a
// number like that.
bool decimal(const std::string& s, double* out)
{
    double v = 0, unit = 0;
    bool any = false;
    for (const char c : s) {
        if (c == '.' && unit == 0) {
            unit = 0.1;
        } else if (c >= '0' && c <= '9') {
            any = true;
            if (unit == 0) {
                v = v * 10 + (c - '0');
            } else {
                v += (c - '0') * unit;
                unit /= 10;
            }
        } else {
            return false;
        }
    }
    if (any)
        *out = v;
    return any;
}

// The file written whole or not at all: beside it first, then put in its place.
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

struct Playthrough {
    int id = 0;
    std::wstring name;
    uint64_t created = 0;
    std::vector<Save> saves;    // its story saves, as last read
    double story = -1;          // story %, as Start Menu Progress last wrote it; -1: not known
    double overall = -1;        // the game's overall completion %
    uint64_t progress_at = 0;   // when that was
    std::wstring folder;        // its folder's name in saves\playthroughs ("1 - A Quiet Beginning 12%"); empty: none yet
    int clash = 0;              // folders with its number that can't be told apart (2 or more), else 0
    const Save* newest() const { return ptf::newest_save(saves); }
};

struct Store {
    bool ready = false;       // read, and nothing cut short left over
    std::wstring saves;       // <data>\7952987A\saves
    std::wstring home;        // saves\playthroughs
    std::wstring game;        // the game's save folder; empty until the game has made it
    int current = 0;          // the playthrough whose story saves are in the game's save folder
    int picked = 0;           // the one picked: made current at Start game
    int next = 1;             // the next new one's number
    std::vector<Playthrough> list;
    Playthrough* find(int id)
    {
        for (Playthrough& p : list)
            if (p.id == id)
                return &p;
        return nullptr;
    }
};

Store g_store;

// A playthrough's folder: the one found or named for it, else its number
// alone (made when needed, named after).
std::wstring folder_for(const Store& st, const Playthrough& p)
{
    return st.home + L"\\" + (p.folder.empty() ? std::to_wstring(p.id) : p.folder);
}

// playthroughs.ini; `switching`: a switch under way ("1>2 out", "1>2 in").
// folders=named tells Start Menu Progress (1.1.0 and later) that it names the
// current playthrough's folder too, as Start Menu (1.4.0 and later) does.
bool write_index(const Store& st, const std::string& switching = {})
{
    std::string t =
        "; Start Menu's playthroughs (StartMenu.dll 1.3.0 and later). The current\r\n"
        "; one's story saves are in the game's save folder, each other one's in its\r\n"
        "; folder here, named for it: its number, the mission of its newest save and\r\n"
        "; its story % (found by the number). Picked: made current at Start game.\r\n"
        "[state]\r\n";
    t += "current=" + std::to_string(st.current) + "\r\n";
    t += "picked=" + std::to_string(st.picked) + "\r\n";
    t += "next=" + std::to_string(st.next) + "\r\n";
    t += "folders=named\r\n";
    if (!switching.empty())
        t += "switching=" + switching + "\r\n";
    for (const Playthrough& p : st.list) {
        t += "\r\n[" + std::to_string(p.id) + "]\r\n";
        t += "name=" + utf8(p.name) + "\r\n";
        t += "created=" + std::to_string(p.created) + "\r\n";
    }
    if (write_whole(st.home + L"\\playthroughs.ini", t))
        return true;
    log_line("playthroughs: playthroughs.ini can't be written (error %lu)", GetLastError());
    return false;
}

// Moves a folder on the same drive; while something has a file of it open
// (VODKA reading it), tries again for up to 2 s.
bool move_folder(const std::wstring& from, const std::wstring& to, DWORD* error)
{
    for (int i = 0; i < 20; ++i) {
        if (MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_WRITE_THROUGH))
            return true;
        *error = GetLastError();
        if (*error != ERROR_SHARING_VIOLATION && *error != ERROR_ACCESS_DENIED && *error != ERROR_LOCK_VIOLATION)
            return false;
        Sleep(100);
    }
    return false;
}

// Every story save in `from` to `to`; false (and the error) at the first
// that doesn't move, the rest left where they are.
bool move_all(const std::wstring& from, const std::wstring& to, DWORD* error, std::wstring* stuck)
{
    for (const std::wstring& s : story_saves_in(from)) {
        if (exists(to + L"\\" + s)) {
            *error = ERROR_ALREADY_EXISTS;
            *stuck = s;
            return false;
        }
        if (!move_folder(from + L"\\" + s, to + L"\\" + s, error)) {
            *stuck = s;
            return false;
        }
    }
    return true;
}

// The game's save folder, made if the game hasn't made it yet (its own
// configuration's name).
bool game_folder(Store& st)
{
    if (!st.game.empty() && is_folder(st.game))
        return true;
    st.game = find_game_folder(st.saves);
    if (!st.game.empty())
        return true;
    const std::wstring user = st.saves + L"\\" + kUserFolder;
    CreateDirectoryW(user.c_str(), nullptr);
    st.game = user + L"\\" + kConfigFolder;
    if (CreateDirectoryW(st.game.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS)
        return true;
    st.game.clear();
    return false;
}

// A switch cut short ("A>B out" or "A>B in"): out, A's saves were leaving:
// back in, A stays current; in, B's were coming: the rest in, B current.
bool finish_switch(Store& st, const std::string& switching)
{
    const size_t gt = switching.find('>'), sp = switching.find(' ');
    const long a = gt == std::string::npos ? -1 : whole(switching.substr(0, gt));
    const long b = gt == std::string::npos || sp == std::string::npos ? -1 : whole(switching.substr(gt + 1, sp - gt - 1));
    const std::string phase = sp == std::string::npos ? std::string() : switching.substr(sp + 1);
    if (a <= 0 || b <= 0 || !st.find(int(a)) || !st.find(int(b)) || (phase != "out" && phase != "in") || !game_folder(st)) {
        log_line("playthroughs: a switch was cut short (%s) and can't be told apart: left as it is", switching.c_str());
        return false;
    }
    DWORD error = 0;
    std::wstring stuck;
    const bool back = phase == "out";
    const int from = back ? int(a) : int(b);
    if (st.find(from)->clash) {
        log_line("playthroughs: a switch cut short (%s) can't be %s: %d folders have playthrough %d's number", switching.c_str(),
                 back ? "undone" : "finished", st.find(from)->clash, from);
        return false;
    }
    if (!move_all(folder_for(st, *st.find(from)), st.game, &error, &stuck)) {
        log_line("playthroughs: a switch cut short (%s) can't be %s: %s doesn't move (error %lu)", switching.c_str(),
                 back ? "undone" : "finished", utf8(stuck).c_str(), error);
        return false;
    }
    st.current = from;
    write_index(st);
    log_line("playthroughs: a switch cut short (%s) %s: playthrough %d is current", switching.c_str(),
             back ? "undone" : "finished", from);
    return true;
}

// Start Menu Progress's progress.ini in a playthrough's folder: its story %
// (and the overall %, and when), as the game last set them.
void read_progress_in(const std::wstring& folder, Playthrough& p)
{
    p.story = p.overall = -1;
    p.progress_at = 0;
    for (const IniSection& s : parse_ini(read_small(folder + L"\\progress.ini", 8192))) {
        if (s.name != "progress")
            continue;
        double v = 0;
        if (decimal(s.get("story"), &v) && v <= 100)
            p.story = v;
        if (decimal(s.get("overall"), &v) && v <= 100)
            p.overall = v;
        const std::string t = s.get("time");
        p.progress_at = t.empty() || t.size() > 12 ? 0 : std::strtoull(t.c_str(), nullptr, 10);
    }
}

// Each playthrough's folder, by its number: the only one with it; of
// several (a copy of one, "... - Copy"), the one named as it should be for
// the saves and % in it. If that can't be told: none, and `clash`.
void find_folders(Store& st)
{
    const std::vector<std::wstring> names = folders_in(st.home);
    for (Playthrough& p : st.list) {
        const std::vector<std::wstring> mine = ptf::folders_for(names, p.id);
        p.folder.clear();
        const int was = p.clash;
        p.clash = 0;
        if (mine.size() <= 1) {
            p.folder = mine.empty() ? std::wstring() : mine.front();
            continue;
        }
        std::vector<std::wstring> right;
        for (const std::wstring& f : mine) {
            Playthrough q;
            read_progress_in(st.home + L"\\" + f, q);
            const std::vector<Save> saves = read_saves(p.id == st.current ? st.game : st.home + L"\\" + f);
            if (folder_name(p.id, ptf::newest_save(saves), q.story) == f)
                right.push_back(f);
        }
        if (right.size() == 1) {
            p.folder = right.front();
            continue;
        }
        p.clash = int(mine.size());
        if (was != p.clash)
            log_line("playthroughs: %d folders have playthrough %d's number (\"%s\", \"%s\"...) and can't be told apart: it "
                     "can't be switched to or from until one of them goes",
                     p.clash, p.id, utf8(mine[0]).c_str(), utf8(mine[1]).c_str());
    }
}

// Each playthrough's folder, then its story saves (where they are now) and
// its %. Two folders with its number: no saves or % known.
void refresh(Store& st)
{
    if (st.game.empty())
        st.game = find_game_folder(st.saves);
    find_folders(st);
    for (Playthrough& p : st.list) {
        p.saves.clear();
        p.story = p.overall = -1;
        p.progress_at = 0;
        if (p.id == st.current)
            p.saves = read_saves(st.game);
        else if (!p.clash && !p.folder.empty())
            p.saves = read_saves(folder_for(st, p));
        if (!p.clash && !p.folder.empty())
            read_progress_in(folder_for(st, p), p);
    }
}

// Each folder named for its playthrough as it is now ("1 - A Quiet
// Beginning 12%"; playthrough_files.h), made if it isn't there. One that
// can't be renamed now (something has a file of it open) keeps its name
// until the next time. Not those with two folders.
void name_folders(Store& st)
{
    for (Playthrough& p : st.list) {
        if (p.clash)
            continue;
        const std::wstring want = folder_name(p.id, p.newest(), p.story);
        if (p.folder == want)
            continue;
        const std::wstring to = st.home + L"\\" + want;
        if (p.folder.empty()) {
            if (CreateDirectoryW(to.c_str(), nullptr) || is_folder(to)) {
                p.folder = want;
            } else {
                const DWORD error = GetLastError();
                log_line("playthroughs: %s's folder \"%s\" can't be made (error %lu)", utf8(p.name).c_str(),
                         utf8(want).c_str(), error);
            }
            continue;
        }
        if (MoveFileExW((st.home + L"\\" + p.folder).c_str(), to.c_str(), MOVEFILE_WRITE_THROUGH)) {
            log_line("playthroughs: %s's folder \"%s\" is now \"%s\"", utf8(p.name).c_str(), utf8(p.folder).c_str(),
                     utf8(want).c_str());
            p.folder = want;
        } else {
            const DWORD error = GetLastError();
            log_line("playthroughs: %s's folder \"%s\" can't be renamed \"%s\" now (error %lu): next time",
                     utf8(p.name).c_str(), utf8(p.folder).c_str(), utf8(want).c_str(), error);
        }
    }
}

// Reads playthroughs.ini, making it when it isn't there (playthrough 1:
// the story saves in the game's save folder now), finishes or undoes a
// switch cut short, reads each playthrough's saves and %, then names their
// folders.
bool load_store(Store& st)
{
    st = Store{};
    const std::wstring data = larp_data_folder();
    if (data.empty()) {
        log_line("playthroughs: VODKA's data folder isn't known (no LARP_DATA_DIR, no LOCALAPPDATA): no Saves row");
        return false;
    }
    // (Start Menu Progress renames folders only while the game plays, never
    // before its start screen: the turn is free here.)
    const FolderTurn turn(5000);
    if (!turn.held())
        log_line("playthroughs: Start Menu Progress kept the folders busy for 5 s; going on");
    st.saves = data + L"\\" + kTitleFolder + L"\\saves";
    st.home = st.saves + L"\\playthroughs";
    st.game = find_game_folder(st.saves);
    const std::wstring index = st.home + L"\\playthroughs.ini";
    std::string switching;
    bool named = true;   // playthroughs.ini says folders=named (written by 1.4.0 and later)
    if (is_file(index)) {
        const std::string text = read_small(index, 1 << 20);
        for (const IniSection& s : parse_ini(text)) {
            if (s.name == "state") {
                st.current = int(whole(s.get("current")));
                st.picked = int(whole(s.get("picked")));
                st.next = int(whole(s.get("next")));
                switching = s.get("switching");
                named = s.get("folders") == "named";
                continue;
            }
            const long id = whole(s.name);
            if (id <= 0 || st.find(int(id)))
                continue;
            Playthrough p;
            p.id = int(id);
            p.name = wide(s.get("name"));
            if (p.name.empty())
                p.name = L"Playthrough " + std::to_wstring(id);
            const std::string c = s.get("created");
            p.created = c.empty() || c.size() > 12 ? 0 : std::strtoull(c.c_str(), nullptr, 10);
            st.list.push_back(p);
        }
        if (st.list.empty() || !st.find(st.current)) {
            log_line("playthroughs: playthroughs.ini names no current playthrough (%d of %zu): no Saves row; the file is "
                     "left as it is",
                     st.current, st.list.size());
            return false;
        }
        std::sort(st.list.begin(), st.list.end(), [](const Playthrough& x, const Playthrough& y) { return x.id < y.id; });
        if (!st.find(st.picked))
            st.picked = st.current;
        st.next = std::max(st.next, st.list.back().id + 1);
    } else {
        // (At a port's very first start there is no saves folder yet: VODKA
        // makes it with the first save, the title's folder when it starts.)
        CreateDirectoryW(st.saves.c_str(), nullptr);
        if (!CreateDirectoryW(st.home.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) {
            log_line("playthroughs: %s can't be made (error %lu): no Saves row", utf8(st.home).c_str(), GetLastError());
            return false;
        }
        // Playthroughs' folders here but no playthroughs.ini (it was
        // deleted): each is a playthrough again; the current one is the
        // first without story saves of its own, or a new one.
        for (const std::wstring& f : folders_in(st.home)) {
            const int id = folder_number(f);
            if (id <= 0 || st.find(id))
                continue;
            Playthrough p;
            p.id = int(id);
            p.name = L"Playthrough " + std::to_wstring(id);
            st.list.push_back(p);
            if (!st.current && story_saves_in(st.home + L"\\" + f).empty())
                st.current = int(id);
        }
        std::sort(st.list.begin(), st.list.end(), [](const Playthrough& x, const Playthrough& y) { return x.id < y.id; });
        st.next = st.list.empty() ? 1 : st.list.back().id + 1;
        if (!st.current) {
            Playthrough p;
            p.id = st.next++;
            p.name = L"Playthrough " + std::to_wstring(p.id);
            p.created = unix_now();
            st.list.push_back(p);
            st.current = p.id;
        }
        st.picked = st.current;
        if (!write_index(st))
            return false;
        log_line(st.list.size() == 1 ? "playthroughs: started; %s is the story saves in the game's save folder now"
                                     : "playthroughs: playthroughs.ini made anew from the folders; %s is current",
                 utf8(st.find(st.current)->name).c_str());
    }
    find_folders(st);
    if (!switching.empty() && !finish_switch(st, switching))
        return false;
    refresh(st);
    name_folders(st);
    if (!named && write_index(st))   // 1.3.0's: from now on Start Menu Progress names the current one's folder too
        log_line("playthroughs: playthroughs.ini now says the folders are named for their playthroughs");
    st.ready = true;
    return true;
}

// The picked playthrough made current: the current one's story saves to
// its folder, the picked one's into the game's save folder. Only while the
// game shows its start screen (before Start game reaches it). False (and
// why, for the menu) if it can't: everything is put back as it was.
bool switch_to_picked(Store& st, std::string* why)
{
    const int from = st.current, to = st.picked;
    if (from == to)
        return true;
    if (!st.find(to) || !st.find(from)) {
        *why = "it isn't listed";
        return false;
    }
    if (!game_folder(st)) {
        *why = "the game's save folder can't be made";
        return false;
    }
    const FolderTurn turn(3000);
    if (!turn.held()) {
        *why = "the saves are in use";
        log_line("playthroughs: can't switch %d -> %d: Start Menu Progress keeps the folders busy", from, to);
        return false;
    }
    find_folders(st);   // as they are now
    for (const int id : {from, to})
        if (st.find(id)->clash) {
            *why = "two folders in playthroughs have the same number";
            log_line("playthroughs: can't switch %d -> %d: %d folders have playthrough %d's number", from, to,
                     st.find(id)->clash, id);
            return false;
        }
    const std::wstring from_dir = folder_for(st, *st.find(from)), to_dir = folder_for(st, *st.find(to));
    CreateDirectoryW(from_dir.c_str(), nullptr);
    CreateDirectoryW(to_dir.c_str(), nullptr);
    const std::vector<std::wstring> out = story_saves_in(st.game), in = story_saves_in(to_dir);
    for (const std::wstring& s : out)
        if (exists(from_dir + L"\\" + s)) {
            *why = "its saves' folder isn't empty";
            log_line("playthroughs: can't switch %d -> %d: %s is in both the game's save folder and playthrough %d's",
                     from, to, utf8(s).c_str(), from);
            return false;
        }
    const std::string tag = std::to_string(from) + ">" + std::to_string(to);
    if (!write_index(st, tag + " out")) {
        *why = "playthroughs.ini can't be written";
        return false;
    }
    const uint64_t t0 = GetTickCount64();
    DWORD error = 0;
    std::wstring stuck;
    auto fail = [&](const char* what) {
        *why = error == ERROR_SHARING_VIOLATION || error == ERROR_ACCESS_DENIED || error == ERROR_LOCK_VIOLATION
                   ? "the saves are in use"
                   : "a save can't be moved";
        log_line("playthroughs: can't switch %d -> %d: %s %s (error %lu)", from, to, what, utf8(stuck).c_str(), error);
    };
    if (!move_all(st.game, from_dir, &error, &stuck)) {
        fail("the current story save doesn't move out:");
        DWORD e2 = 0;
        std::wstring s2;
        if (move_all(from_dir, st.game, &e2, &s2))
            write_index(st);   // as before; else "out" stays, for the next start
        return false;
    }
    if (!write_index(st, tag + " in")) {
        DWORD e2 = 0;
        std::wstring s2;
        if (move_all(from_dir, st.game, &e2, &s2))
            write_index(st);
        *why = "playthroughs.ini can't be written";
        return false;
    }
    if (!move_all(to_dir, st.game, &error, &stuck)) {
        fail("the picked story save doesn't move in:");
        // Back as before: the picked one's out again, then the current one's
        // in. Whatever doesn't move stays noted for the next start.
        bool undone = true;
        for (const std::wstring& s : in) {
            DWORD e2 = 0;
            if (exists(st.game + L"\\" + s) && !move_folder(st.game + L"\\" + s, to_dir + L"\\" + s, &e2))
                undone = false;
        }
        if (undone && write_index(st, tag + " out")) {
            DWORD e2 = 0;
            std::wstring s2;
            if (move_all(from_dir, st.game, &e2, &s2))
                write_index(st);
        }
        return false;
    }
    st.current = to;
    write_index(st);   // if this fails, "in" is noted: the next start finishes it
    log_line("playthroughs: %s -> %s: %zu story save%s out, %zu in, %llu ms", utf8(st.find(from)->name).c_str(),
             utf8(st.find(to)->name).c_str(), out.size(), out.size() == 1 ? "" : "s", in.size(),
             (unsigned long long)(GetTickCount64() - t0));
    refresh(st);
    name_folders(st);   // the one parked now, named for its saves
    return true;
}

// A new playthrough, picked: Start game starts the story from the beginning.
// Its folder: "<number> - New story".
int new_playthrough(Store& st)
{
    const FolderTurn turn(3000);
    Playthrough p;
    p.id = st.next++;
    p.name = L"Playthrough " + std::to_wstring(p.id);
    p.created = unix_now();
    const std::wstring want = folder_name(p.id, nullptr, -1);
    if (CreateDirectoryW((st.home + L"\\" + want).c_str(), nullptr) || is_folder(st.home + L"\\" + want))
        p.folder = want;
    st.list.push_back(p);
    st.picked = p.id;
    write_index(st);
    refresh(st);
    log_line("playthroughs: %s is new and picked: Start game starts the story from the beginning", utf8(p.name).c_str());
    return p.id;
}

// Picked: made current at Start game.
bool pick_playthrough(Store& st, int id)
{
    Playthrough* p = st.find(id);
    if (!p)
        return false;
    st.picked = id;
    log_line(id == st.current ? "playthroughs: %s picked (it is current)"
                              : "playthroughs: %s picked: made current at Start game",
             utf8(p->name).c_str());
    return write_index(st);
}

// A name, trimmed, at most 32 characters; an empty one changes nothing.
bool rename_playthrough(Store& st, int id, std::wstring name)
{
    Playthrough* p = st.find(id);
    const size_t a = name.find_first_not_of(L" \t"), b = name.find_last_not_of(L" \t");
    name = a == std::wstring::npos ? std::wstring() : name.substr(a, b - a + 1);
    if (name.size() > 32)
        name.resize(32);
    if (!p || name.empty() || name == p->name)
        return false;
    log_line("playthroughs: %s is now called %s", utf8(p->name).c_str(), utf8(name).c_str());
    p->name = name;
    return write_index(st);
}

// 12.49: "12%" (whole, rounded down: 100% only at 100, as in the folders'
// names) or "12.5%" (for the log).
std::wstring percent_text(double v, bool tenths)
{
    if (tenths) {
        const long t = std::lround(v * 10);
        return std::to_wstring(t / 10) + (t % 10 ? L"." + std::to_wstring(t % 10) : L"") + L"%";
    }
    return std::to_wstring(ptf::whole_percent(v)) + L"%";
}

// When a save was made, in local time: "today 14:05", "yesterday 22:30",
// "5 Nov", "5 Nov 2025".
std::wstring when_text(uint64_t unix)
{
    if (!unix)
        return {};
    const uint64_t ticks = (unix + 11644473600ull) * 10000000ull;
    FILETIME ft{DWORD(ticks), DWORD(ticks >> 32)};
    SYSTEMTIME utc{}, at{}, now{};
    if (!FileTimeToSystemTime(&ft, &utc) || !SystemTimeToTzSpecificLocalTime(nullptr, &utc, &at))
        return {};
    GetLocalTime(&now);
    auto day = [](const SYSTEMTIME& s) {
        FILETIME f{};
        SYSTEMTIME d = s;
        d.wHour = d.wMinute = d.wSecond = d.wMilliseconds = 0;
        SystemTimeToFileTime(&d, &f);
        return ((uint64_t(f.dwHighDateTime) << 32) | f.dwLowDateTime) / (864000000000ull);
    };
    const uint64_t days = day(now) - std::min(day(now), day(at));
    wchar_t text[64];
    static const wchar_t* const months[] = {L"Jan", L"Feb", L"Mar", L"Apr", L"May", L"Jun",
                                            L"Jul", L"Aug", L"Sep", L"Oct", L"Nov", L"Dec"};
    if (days == 0)
        swprintf_s(text, L"today %02u:%02u", at.wHour, at.wMinute);
    else if (days == 1)
        swprintf_s(text, L"yesterday %02u:%02u", at.wHour, at.wMinute);
    else if (at.wYear == now.wYear)
        swprintf_s(text, L"%u %s", at.wDay, months[(at.wMonth + 11) % 12]);
    else
        swprintf_s(text, L"%u %s %u", at.wDay, months[(at.wMonth + 11) % 12], at.wYear);
    return text;
}

// Under Start game: "Playthrough 1  ·  A Quiet Beginning  ·  12%" (the
// mission before the %).
std::wstring line_for(const Playthrough& p)
{
    std::wstring t = p.name;
    const Save* s = p.newest();
    if (!s)   // no saves: Start game starts the story again, whatever % it reached
        return t + kDot + L"New story";
    if (!mission_of(s->title).empty())
        t += kDot + mission_of(s->title);
    if (p.story >= 0)
        t += kDot + percent_text(p.story, false);
    return t;
}

// On the Saves page, under its name, in the same order:
// "A Quiet Beginning  ·  12% story  ·  today 14:05".
std::wstring detail_for(const Playthrough& p)
{
    std::wstring t;
    auto add = [&](const std::wstring& part) {
        if (part.empty())
            return;
        if (!t.empty())
            t += kDot;
        t += part;
    };
    if (p.clash)   // a copy of its folder beside it, and which is which can't be told
        return L"Two folders in playthroughs have its number";
    const Save* s = p.newest();
    if (!s)   // no saves: the story starts again, whatever % it reached
        return L"No saves yet: a new story";
    add(mission_of(s->title));
    if (p.story >= 0)
        add(percent_text(p.story, false) + L" story");
    add(when_text(s->when));
    return t;
}

// ------------------------------------------------------ Manage Mods' page --
// Manage Mods (ManageMods.asi 3.4.0 and later, a VISE plugin) can show its
// page in the menu: these exports of it, API 1, all called on the menu's
// thread. The page draws itself over the menu's picture, in the menu's look
// (flags 0), and is told the menu's keys and mouse.
struct MmApi {
    int32_t (*api)() = nullptr;
    void* (*open)(int32_t flags, void* menu_window) = nullptr;
    int32_t (*input)(void* page, int32_t kind, int32_t a, int32_t b, int32_t c) = nullptr;
    int32_t (*draw)(void* page, uint8_t* bgra, int32_t w, int32_t h, int32_t stride) = nullptr;
    int32_t (*state)(void* page) = nullptr;
    void (*close)(void* page) = nullptr;
    int32_t (*buttons)() = nullptr;     // since 3.9.0: how many mouse buttons input takes (5); before: two
};

// ManageModsStartInput's kinds (7, a controller, isn't sent any more, 1.6.0),
// ManageModsStartState's answers.
enum MmInput { kMmKeyDown = 1, kMmKeyUp, kMmMove, kMmButtonDown, kMmButtonUp, kMmWheel, kMmAway = 8 };
enum MmState { kMmOpen = 0, kMmClosed, kMmRestart };

struct Mm {
    MmApi api;
    bool found = false;
    HMODULE module = nullptr;           // held while the menu is up
    uint64_t look_until = 0;            // looked for again until then, if not there at first
    void* page = nullptr;               // the page, while open
    std::vector<uint8_t> picture;       // the menu's picture with the page on it
    int pic_w = 0, pic_h = 0;
    bool dirty = true;                  // the page has changed since it was drawn
    WPARAM held_vk = 0;                 // the key that opened the page, until it is let go
    int wheel = 0;                      // wheel turns not yet a whole notch
    double draw_ms_most = 0;
};

// Manage Mods' exports, from whichever module of the process has them.
bool find_manage_mods(Mm& mm)
{
    HMODULE modules[512];
    DWORD bytes = 0;
    if (!K32EnumProcessModules(GetCurrentProcess(), modules, sizeof(modules), &bytes))
        return false;
    const DWORD count = std::min<DWORD>(bytes / sizeof(HMODULE), DWORD(sizeof(modules) / sizeof(modules[0])));
    for (DWORD i = 0; i < count; ++i) {
        const auto api = reinterpret_cast<int32_t (*)()>(GetProcAddress(modules[i], "ManageModsStartApi"));
        if (!api)
            continue;
        const std::string name = utf8(file_name(module_path(modules[i])));
        const int32_t version = api();
        MmApi f;
        f.api = api;
        f.open = reinterpret_cast<decltype(f.open)>(GetProcAddress(modules[i], "ManageModsStartOpen"));
        f.input = reinterpret_cast<decltype(f.input)>(GetProcAddress(modules[i], "ManageModsStartInput"));
        f.draw = reinterpret_cast<decltype(f.draw)>(GetProcAddress(modules[i], "ManageModsStartDraw"));
        f.state = reinterpret_cast<decltype(f.state)>(GetProcAddress(modules[i], "ManageModsStartState"));
        f.close = reinterpret_cast<decltype(f.close)>(GetProcAddress(modules[i], "ManageModsStartClose"));
        f.buttons = reinterpret_cast<decltype(f.buttons)>(GetProcAddress(modules[i], "ManageModsStartButtons"));
        if (version != 1 || !f.open || !f.input || !f.draw || !f.state || !f.close) {
            log_line("%s has Manage Mods' page in a form this menu doesn't know (API %d%s): no Manage Mods row",
                     name.c_str(), int(version), version == 1 ? ", exports missing" : "");
            mm.look_until = 0;
            return false;
        }
        HMODULE held = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(api), &held);
        mm.api = f;
        mm.module = held;
        mm.found = true;
        mm.look_until = 0;
        log_line("Manage Mods' page can open from the menu (%s)", name.c_str());
        return true;
    }
    return false;
}

// The Saves page while it is open.
struct SavesPage {
    int selected = 0;
    int top = 0;               // the first row shown
    int editing = -1;          // the row being renamed, or -1
    std::wstring edit;         // the name typed so far
    bool caret = true;
    bool all = false;          // the whole name selected (Ctrl+A): a letter typed takes its place
    int pressed = -1;          // the row the mouse button went down on
    int wheel = 0;             // wheel turns not yet a whole notch
};

struct Ui {
    HWND game = nullptr;
    HWND wnd = nullptr;
    Mode mode = Mode::Menu;
    int selected = 0;
    int dots = 0;
    int pressed_row = -1;
    POINT mouse{LONG_MIN, LONG_MIN};
    RECT at{};   // the game's picture on the screen
    double alpha = 0, alpha_from = 0, alpha_to = 0;
    uint64_t fade_start = 0, fade_ms = 1;
    Art art;
    HWINEVENTHOOK hook = nullptr;
    int close_posts = 0;
    int ticks = 0;
    bool left = false;
    RECT card{};   // where VODKA's card was last drawn
    Rows rows;     // the menu's rows
    Mm mm;         // Manage Mods' page
    SavesPage sp;  // the Saves page
    bool switch_wait = false;   // Start game: the picked playthrough waits for the start screen
};

Ui g_ui;

void redraw(Ui& ui)
{
    if (ui.wnd)
        InvalidateRect(ui.wnd, nullptr, FALSE);
}

bool game_rect(HWND game, RECT* out)
{
    RECT rc{};
    if (!GetClientRect(game, &rc) || rc.right <= 0 || rc.bottom <= 0)
        return false;
    POINT tl{0, 0}, br{rc.right, rc.bottom};
    if (!ClientToScreen(game, &tl) || !ClientToScreen(game, &br))
        return false;
    *out = RECT{tl.x, tl.y, br.x, br.y};
    return true;
}

// Whether the game's window is above the menu's.
bool game_above(const Ui& ui)
{
    for (HWND w = GetWindow(ui.wnd, GW_HWNDPREV); w; w = GetWindow(w, GW_HWNDPREV))
        if (w == ui.game)
            return true;
    return false;
}

// The menu right above the game's window, topmost when it is.
void keep_above(Ui& ui)
{
    const bool game_top = (GetWindowLongPtrW(ui.game, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
    const bool ours_top = (GetWindowLongPtrW(ui.wnd, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
    if (game_top != ours_top)
        SetWindowPos(ui.wnd, game_top ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    if (game_above(ui)) {
        HWND above = GetWindow(ui.game, GW_HWNDPREV);
        SetWindowPos(ui.wnd, above ? above : HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
}

// Puts a window in front, with the keyboard. Tests never take it from the
// desktop.
bool take_front(HWND w)
{
#ifdef STARTMENU_TEST
    (void)w;
    return false;
#else
    return SetForegroundWindow(w) != FALSE;
#endif
}

void bring_forward(Ui& ui)
{
    SetWindowPos(ui.wnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    take_front(ui.wnd);
}

void fade_to(Ui& ui, double to, uint64_t ms)
{
    ui.alpha_from = ui.alpha;
    ui.alpha_to = to;
    ui.fade_start = GetTickCount64();
    ui.fade_ms = std::max<uint64_t>(ms, 1);
    SetTimer(ui.wnd, kTimerFade, 15, nullptr);
}

// The menu goes: the game's input is let go, the game's window comes in front
// (when the menu's was), the menu's window is destroyed.
void close_page(Ui& ui, const char* why);

void leave(Ui& ui)
{
    if (ui.left)
        return;
    ui.left = true;
    close_page(ui, "the menu has gone, nothing saved");
    stop_watching();
    const bool ours_front = real_front() == ui.wnd;
    let_go_input();
    if (ui.hook)
        UnhookWinEvent(ui.hook);
    ui.hook = nullptr;
    if (ours_front && IsWindow(ui.game) && !IsIconic(ui.game))
        take_front(ui.game);
    DestroyWindow(ui.wnd);
}

void step_aside(Ui& ui, const char* why)
{
    if (ui.mode == Mode::Leaving || ui.left)
        return;
    log_line("the menu steps aside: %s", why);
    if (ui.switch_wait) {
        ui.switch_wait = false;
        log_line("playthroughs: the picked playthrough wasn't made current (no start screen): next time");
    }
    close_page(ui, "the menu steps aside, nothing saved");
    if (ui.mode == Mode::Saves) {   // a name being typed isn't kept
        ui.sp.editing = -1;
        KillTimer(ui.wnd, kTimerCaret);
        ui.selected = 0;
    }
    if (ui.mode == Mode::Closing || ui.mode == Mode::Restarting)
        ui.selected = 0;   // the game shows again; say nothing about closing
    ui.mode = Mode::Leaving;
    KillTimer(ui.wnd, kTimerClose);
    fade_to(ui, 0.0, 220);
}

// Closes the game (Quit, or Manage Mods' Save & Restart), saying so on its row.
void close_game(Ui& ui, Mode mode, const char* why)
{
    ui.mode = mode;
    ui.selected = std::max(0, ui.rows.find(mode == Mode::Restarting ? kRowMods : kRowQuit));
    ui.dots = 0;
    log_line("%s", why);
    g_start.store(kNotAsked);
    PostMessageW(ui.game, WM_CLOSE, 0, 0);
    ui.close_posts = 1;
    SetTimer(ui.wnd, kTimerDots, 400, nullptr);
    SetTimer(ui.wnd, kTimerClose, 10000, nullptr);
    redraw(ui);
}

void quit_game(Ui& ui)
{
    close_game(ui, Mode::Closing, "Quit: closing the game");
}

// Shift, Ctrl and Alt as the page is told them: 1, 2, 4.
int32_t modifiers()
{
    return (GetKeyState(VK_SHIFT) < 0 ? 1 : 0) | (GetKeyState(VK_CONTROL) < 0 ? 2 : 0) |
           (GetKeyState(VK_MENU) < 0 ? 4 : 0);
}

void close_page(Ui& ui, const char* why)
{
    Mm& mm = ui.mm;
    if (!mm.page)
        return;
    mm.api.close(mm.page);
    mm.page = nullptr;
    mm.picture.clear();
    mm.picture.shrink_to_fit();
    mm.pic_w = mm.pic_h = 0;
    if (ui.wnd && GetCapture() == ui.wnd)
        ReleaseCapture();
    log_line("Manage Mods' page is closed: %s (drawn in %.1f ms at most)", why, mm.draw_ms_most);
}

// After the page was told something: closed, the menu again; Save & Restart,
// the game closes, and Manage Mods' helper starts it again.
void page_state(Ui& ui)
{
    Mm& mm = ui.mm;
    if (!mm.page || ui.mode != Mode::Mods)
        return;
    const int32_t st = mm.api.state(mm.page);
    if (st == kMmOpen)
        return;
    if (st == kMmRestart) {
        close_page(ui, "Save & Restart");
        close_game(ui, Mode::Restarting, "Manage Mods' Save & Restart: closing the game, which Manage Mods starts again");
    } else {
        close_page(ui, "left");
        ui.mode = Mode::Menu;
        ui.selected = std::max(0, ui.rows.find(kRowMods));
        redraw(ui);
    }
}

void tell_page(Ui& ui, int32_t kind, int32_t a, int32_t b = 0, int32_t c = 0)
{
    Mm& mm = ui.mm;
    if (!mm.page || ui.mode != Mode::Mods)
        return;
    if (mm.api.input(mm.page, kind, a, b, c)) {
        mm.dirty = true;
        redraw(ui);
    }
    page_state(ui);
}

// vk: the key that opened it, or 0.
void open_page(Ui& ui, WPARAM vk)
{
    Mm& mm = ui.mm;
    if (!mm.found || mm.page)
        return;
    void* page = mm.api.open(0, ui.wnd);
    if (!page) {
        log_line("Manage Mods' page didn't open");
        return;
    }
    mm.page = page;
    mm.dirty = true;
    mm.held_vk = vk;
    mm.wheel = 0;
    mm.draw_ms_most = 0;
    ui.mode = Mode::Mods;
    log_line("Manage Mods' page is open");
    redraw(ui);
}

// A key for the page. The key that opened it isn't, until it is let go.
void page_key(Ui& ui, WPARAM vk, LPARAM lp, bool down)
{
    const bool repeat = (lp & (LPARAM(1) << 30)) != 0;
    if (ui.mm.held_vk && vk == ui.mm.held_vk) {
        if (!down) {
            ui.mm.held_vk = 0;
            return;
        }
        if (repeat)
            return;
        ui.mm.held_vk = 0;   // pressed anew: let go meanwhile
    }
    if (down)
        tell_page(ui, kMmKeyDown, int32_t(vk), modifiers(), repeat ? 1 : 0);
    else
        tell_page(ui, kMmKeyUp, int32_t(vk));
}

// The page on the menu's picture, into ui.art.back. False: it can't be drawn
// (no memory): the menu is drawn instead.
bool draw_page(Ui& ui)
{
    Mm& mm = ui.mm;
    Dib& back = ui.art.back;
    if (!mm.page || !back.bits || !ui.art.base.bits)
        return false;
    const size_t bytes = size_t(back.w) * back.h * 4;
    if (mm.pic_w != back.w || mm.pic_h != back.h) {
        try {
            mm.picture.assign(bytes, 0);
        } catch (const std::bad_alloc&) {
            mm.picture.clear();
            mm.pic_w = mm.pic_h = 0;
            return false;
        }
        mm.pic_w = back.w;
        mm.pic_h = back.h;
        mm.dirty = true;
    }
    GdiFlush();
    if (mm.dirty) {
        std::memcpy(mm.picture.data(), ui.art.base.bits, bytes);
        LARGE_INTEGER f{}, t0{}, t1{};
        QueryPerformanceFrequency(&f);
        QueryPerformanceCounter(&t0);
        mm.api.draw(mm.page, mm.picture.data(), back.w, back.h, back.w * 4);
        QueryPerformanceCounter(&t1);
        const double ms = double(t1.QuadPart - t0.QuadPart) * 1000.0 / double(f.QuadPart);
        if (mm.draw_ms_most == 0)
            log_line("Manage Mods' page drawn at %dx%d in %.1f ms", back.w, back.h, ms);
        mm.draw_ms_most = std::max(mm.draw_ms_most, ms);
        mm.dirty = false;
    }
    std::memcpy(back.bits, mm.picture.data(), bytes);
    return true;
}

// ---------------------------------------------------------- the Saves page --
// Up/Down or W/S move; Enter or Space picks (the playthrough is made current
// at Start game); F2 renames: a name typed, Enter keeps it, Esc doesn't;
// Esc or Backspace goes back. The mouse: point and click, the
// wheel moves, a right click renames.

// The line under Start game: the picked playthrough.
void set_line()
{
    g_line_warn = false;
    const Playthrough* p = g_store.ready ? g_store.find(g_store.picked) : nullptr;
    g_line = p ? line_for(*p) : std::wstring();
}

int saves_rows()
{
    return int(g_store.list.size()) + 2;
}

SavesView saves_view(const Ui& ui)
{
    SavesView v;
    for (const Playthrough& p : g_store.list) {
        v.names.push_back(p.name);
        v.details.push_back(detail_for(p));
        if (p.id == g_store.picked)
            v.current = int(v.names.size()) - 1;
    }
    v.selected = ui.sp.selected;
    v.top = ui.sp.top;
    v.editing = ui.sp.editing;
    v.edit = ui.sp.edit;
    v.caret = ui.sp.caret;
    v.all = ui.sp.all;
    return v;
}

// The first row shown, so the lit one is in sight.
void keep_in_sight(Ui& ui)
{
    if (!ui.art.base.bits || !ui.art.font)
        return;
    int first = ui.sp.top;
    page_layout(ui.art, ui.art.base.h, saves_rows(), ui.sp.selected, &first);
    ui.sp.top = first;
}

void open_saves(Ui& ui)
{
    if (!g_store.ready || ui.mode != Mode::Menu)
        return;
    refresh(g_store);
    SavesPage sp;
    for (size_t i = 0; i < g_store.list.size(); ++i)
        if (g_store.list[i].id == g_store.picked)
            sp.selected = int(i);
    ui.sp = sp;
    ui.mode = Mode::Saves;
    keep_in_sight(ui);
    const Playthrough* cur = g_store.find(g_store.picked);
    log_line("the Saves page is open: %zu playthrough%s, %s picked", g_store.list.size(),
             g_store.list.size() == 1 ? "" : "s", cur ? utf8(cur->name).c_str() : "none");
    redraw(ui);
}

void end_editing(Ui& ui)
{
    ui.sp.editing = -1;
    ui.sp.edit.clear();
    ui.sp.all = false;
    if (ui.wnd)
        KillTimer(ui.wnd, kTimerCaret);
}

// Back to the menu, kind's row lit.
void close_saves(Ui& ui, int kind, const char* why)
{
    if (ui.mode != Mode::Saves)
        return;
    end_editing(ui);
    if (ui.wnd && GetCapture() == ui.wnd)
        ReleaseCapture();
    ui.mode = Mode::Menu;
    ui.selected = std::max(0, ui.rows.find(kind));
    set_line();
    log_line("the Saves page is closed: %s", why);
    redraw(ui);
}

void saves_select(Ui& ui, int row)
{
    row = std::clamp(row, 0, saves_rows() - 1);
    if (ui.mode != Mode::Saves || ui.sp.editing >= 0 || row == ui.sp.selected)
        return;
    ui.sp.selected = row;
    keep_in_sight(ui);
    redraw(ui);
}

void start_rename(Ui& ui)
{
    const int i = ui.sp.selected;
    if (ui.mode != Mode::Saves || ui.sp.editing >= 0 || i < 0 || i >= int(g_store.list.size()))
        return;
    ui.sp.editing = i;
    ui.sp.edit = g_store.list[size_t(i)].name;
    ui.sp.caret = true;
    ui.sp.all = false;
    SetTimer(ui.wnd, kTimerCaret, 530, nullptr);
    redraw(ui);
}

void finish_rename(Ui& ui, bool keep)
{
    const int i = ui.sp.editing;
    if (i < 0)
        return;
    if (keep && i < int(g_store.list.size()))
        rename_playthrough(g_store, g_store.list[size_t(i)].id, ui.sp.edit);
    end_editing(ui);
    redraw(ui);
}

// Ctrl+A while a name is being typed: the whole name selected (an empty one
// has nothing to select).
void select_name(Ui& ui)
{
    if (ui.sp.editing < 0 || ui.sp.edit.empty() || ui.sp.all)
        return;
    ui.sp.all = true;
    redraw(ui);
}

// A row of the page picked: a playthrough (made current at Start game), New
// playthrough (a new one, picked), Back.
void saves_pick(Ui& ui, int row)
{
    if (ui.mode != Mode::Saves)
        return;
    if (ui.sp.editing >= 0) {
        finish_rename(ui, true);
        return;
    }
    const int np = int(g_store.list.size());
    if (row < 0 || row >= np + 2)
        return;
    if (row == np + 1) {
        close_saves(ui, kRowSaves, "Back");
        return;
    }
    if (row == np)
        new_playthrough(g_store);
    else
        pick_playthrough(g_store, g_store.list[size_t(row)].id);
    close_saves(ui, kRowStart, "picked");
}

void saves_key(Ui& ui, WPARAM vk, LPARAM lp)
{
    const bool repeat = (lp & (LPARAM(1) << 30)) != 0;
    if (ui.sp.editing >= 0) {
        if (vk == VK_RETURN && !repeat) {
            finish_rename(ui, true);
        } else if (vk == VK_ESCAPE && !repeat) {
            finish_rename(ui, false);
        } else if (vk == 'A' && GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_MENU) >= 0) {
            select_name(ui);   // Ctrl+A (not AltGr+A); its character, 1, comes after (saves_char)
        } else if ((vk == VK_BACK || vk == VK_DELETE) && ui.sp.all) {
            ui.sp.edit.clear();   // the selected name gone
            ui.sp.all = false;
            ui.sp.caret = true;
            redraw(ui);
        } else if (vk == VK_BACK && !ui.sp.edit.empty()) {
            ui.sp.edit.pop_back();
            ui.sp.caret = true;
            redraw(ui);
        } else if ((vk == VK_LEFT || vk == VK_RIGHT || vk == VK_HOME || vk == VK_END) && ui.sp.all) {
            ui.sp.all = false;   // let go: the caret after the name, where it always is
            ui.sp.caret = true;
            redraw(ui);
        }
        return;
    }
    switch (vk) {
    case VK_UP:
    case 'W':
        saves_select(ui, ui.sp.selected - 1);
        break;
    case VK_DOWN:
    case 'S':
        saves_select(ui, ui.sp.selected + 1);
        break;
    case VK_HOME:
    case VK_PRIOR:
        saves_select(ui, 0);
        break;
    case VK_END:
    case VK_NEXT:
        saves_select(ui, saves_rows() - 1);
        break;
    case VK_RETURN:
    case VK_SPACE:
        if (!repeat)
            saves_pick(ui, ui.sp.selected);
        break;
    case VK_F2:   // (a letter key would also type itself into the name)
        if (!repeat)
            start_rename(ui);
        break;
    case VK_ESCAPE:
    case VK_BACK:
        if (!repeat)
            close_saves(ui, kRowSaves, "Esc");
        break;
    default:
        break;
    }
}

// A letter typed while a name is being typed: 32 at most; with the whole
// name selected, in its place. Ctrl+A comes as its character, 1: the whole
// name selected.
void saves_char(Ui& ui, wchar_t c)
{
    if (ui.mode != Mode::Saves || ui.sp.editing < 0)
        return;
    if (c == 1) {
        select_name(ui);
        return;
    }
    if (c < 32 || c == 127)
        return;
    if (ui.sp.all) {
        ui.sp.edit.clear();
        ui.sp.all = false;
    }
    if (ui.sp.edit.size() >= 32)
        return;
    ui.sp.edit.push_back(c);
    ui.sp.caret = true;
    redraw(ui);
}

int saves_row_at(Ui& ui, int x, int y)
{
    if (!ui.art.base.bits || !ui.art.font)
        return -1;
    int first = ui.sp.top;
    const PageLayout pl = page_layout(ui.art, ui.art.base.h, saves_rows(), ui.sp.selected, &first);
    if (x < pl.left - int(40 * pl.s) || x > int(ui.art.base.w * 0.62))
        return -1;
    for (int i = pl.first; i <= pl.last; ++i)
        if (y >= pl.top[size_t(i)] && y < pl.top[size_t(i)] + pl.h[size_t(i)])
            return i;
    return -1;
}

void ask_start(Ui& ui)
{
    (void)ui;
    g_start.store(kAsked);
    if (g_watch_wake)
        SetEvent(g_watch_wake);
}

// Esc after Start game: the menu again, while the game hasn't been
// given A (it can wait for minutes for VODKA's shader progress).
void take_start_back(Ui& ui, const char* how)
{
    int state = kAsked;
    if (ui.mode != Mode::Starting || (!ui.switch_wait && !g_start.compare_exchange_strong(state, kNotAsked)))
        return;
    ui.switch_wait = false;
    ui.mode = Mode::Menu;
    ui.dots = 0;
    KillTimer(ui.wnd, kTimerDots);
    log_line("%s: back to the menu, the game isn't started", how);
    redraw(ui);
}

// Start game with a playthrough picked that isn't current: made current now
// (the start screen is up, the game hasn't read its story saves). False if
// it can't be: the menu again, why under Start game.
bool switch_now(Ui& ui)
{
    std::string why;
    if (switch_to_picked(g_store, &why)) {
        set_line();
        redraw(ui);
        return true;
    }
    const Playthrough* p = g_store.find(g_store.picked);
    g_line = L"Couldn't switch to " + (p ? p->name : std::wstring(L"it")) + L": " + wide(why) +
             L". Start game tries again.";
    g_line_warn = true;
    ui.mode = Mode::Menu;
    ui.dots = 0;
    KillTimer(ui.wnd, kTimerDots);
    redraw(ui);
    return false;
}

// The row picked: Start game, Saves, Settings, Manage Mods or Quit; vk: the
// key used, or 0.
void activate(Ui& ui, int row, WPARAM vk = 0)
{
    if (ui.mode != Mode::Menu || row < 0 || row >= ui.rows.n)
        return;
    if (ui.rows.kind[row] == kRowSettings) {   // nothing yet
        log_line("Settings: nothing to open yet");
        return;
    }
    if (ui.rows.kind[row] == kRowMods) {
        open_page(ui, vk);
        return;
    }
    if (ui.rows.kind[row] == kRowSaves) {
        open_saves(ui);
        return;
    }
    if (ui.rows.kind[row] == kRowStart) {
        ui.mode = Mode::Starting;
        ui.selected = row;
        ui.dots = 0;
        log_line("Start game");
        SetTimer(ui.wnd, kTimerDots, 400, nullptr);
        if (g_store.ready && g_store.picked != g_store.current) {
            const Playthrough* p = g_store.find(g_store.picked);
            if (!g_seen_start.load()) {
                ui.switch_wait = true;
                log_line("playthroughs: %s is made current once the start screen is up",
                         p ? utf8(p->name).c_str() : "?");
                redraw(ui);
                return;
            }
            if (!switch_now(ui))
                return;
        }
        set_line();
        ask_start(ui);
        redraw(ui);
    } else {
        quit_game(ui);
    }
}

void select_row(Ui& ui, int row)
{
    row = std::clamp(row, 0, ui.rows.n - 1);
    if (ui.mode == Mode::Menu && row != ui.selected) {
        ui.selected = row;
        redraw(ui);
    }
}

int row_at(Ui& ui, int x, int y)
{
    if (!ui.art.base.bits || !ui.art.font)
        return -1;
    const Layout l = layout_for(ui.art, ui.art.base.h, ui.rows);
    for (int i = 0; i < l.n; ++i) {
        const RECT r = row_rect(l, i);
        if (x >= r.left && x < r.right && y >= r.top && y < r.bottom)
            return i;
    }
    return -1;
}

// Manage Mods found after the menu came up: its row between the others,
// the same row lit.
void add_mods_row(Ui& ui)
{
    const int kind = ui.rows.kind[std::clamp(ui.selected, 0, ui.rows.n - 1)];
    ui.rows = rows_with(true, g_store.ready);
    ui.selected = std::max(0, ui.rows.find(kind));
    redraw(ui);
}

// Follows the game's window: its place and size, minimised or not, gone.
void follow(Ui& ui)
{
    if (!IsWindow(ui.game)) {
        log_line("the game's window is gone");
        leave(ui);
        return;
    }
    if (!ui.mm.found && ui.mm.look_until && ui.mode == Mode::Menu) {
        if (GetTickCount64() >= ui.mm.look_until) {
            ui.mm.look_until = 0;
            log_line("no Manage Mods page here (Manage Mods 3.4.0 or later isn't loaded): Start game and Quit");
        } else if (find_manage_mods(ui.mm)) {
            add_mods_row(ui);
        }
    }
    if (++ui.ticks % 10 == 0)
        check_slots();
    const bool hidden = IsIconic(ui.game) || !IsWindowVisible(ui.game);
    if (hidden) {
        if (IsWindowVisible(ui.wnd))
            ShowWindow(ui.wnd, SW_HIDE);
        return;
    }
    if (!IsWindowVisible(ui.wnd))
        ShowWindow(ui.wnd, SW_SHOWNA);
    RECT r{};
    if (game_rect(ui.game, &r) && std::memcmp(&r, &ui.at, sizeof(r)) != 0) {
        ui.at = r;
        SetWindowPos(ui.wnd, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
        // All of it at the new size: Windows would only draw the new edges,
        // next to the old size's picture (the game goes full screen just
        // after its window shows).
        redraw(ui);
        log_line("the game's picture: %ldx%ld at %ld,%ld", r.right - r.left, r.bottom - r.top, r.left, r.top);
    }
    keep_above(ui);
}

void CALLBACK on_foreground(HWINEVENTHOOK, DWORD event, HWND hwnd, LONG, LONG, DWORD, DWORD)
{
    Ui& ui = g_ui;
    if (event != EVENT_SYSTEM_FOREGROUND || !ui.wnd || ui.left || ui.mode == Mode::Leaving)
        return;
    if (hwnd == ui.game && !IsIconic(ui.game))
        bring_forward(ui);
}

void paint(Ui& ui, HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(hwnd, &ps);
    RECT rc{};
    GetClientRect(hwnd, &rc);
    if (art_size(ui.art, rc.right, rc.bottom)) {
        if (ui.mode == Mode::Saves)
            draw_saves(ui.art, saves_view(ui));
        else if (!(ui.mode == Mode::Mods && draw_page(ui)))
            draw_menu(ui.art, View{ui.mode, ui.selected, ui.dots, ui.rows});
        ui.card = draw_card(ui.art.back);
        BitBlt(dc, 0, 0, rc.right, rc.bottom, ui.art.back.dc, 0, 0, SRCCOPY);
    } else {
        FillRect(dc, &rc, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
    }
    EndPaint(hwnd, &ps);
}

void on_key(Ui& ui, WPARAM vk, LPARAM lp)
{
    if (ui.mode == Mode::Mods) {
        page_key(ui, vk, lp, true);
        return;
    }
    if (ui.mode == Mode::Saves) {
        saves_key(ui, vk, lp);
        return;
    }
    const bool repeat = (lp & (LPARAM(1) << 30)) != 0;
    if (ui.mode == Mode::Starting && (vk == VK_ESCAPE || vk == VK_BACK) && !repeat)
        take_start_back(ui, "Esc");
    if (ui.mode != Mode::Menu)
        return;
    switch (vk) {
    case VK_UP:
    case 'W':
        select_row(ui, ui.selected - 1);
        break;
    case VK_DOWN:
    case 'S':
        select_row(ui, ui.selected + 1);
        break;
    case VK_RETURN:
    case VK_SPACE:
    case VK_SHIFT:
        if (!repeat)
            activate(ui, ui.selected, vk);
        break;
    default:
        break;
    }
}

LRESULT CALLBACK menu_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    Ui& ui = g_ui;
    if (msg == g_done_msg && g_done_msg) {
        if (wp == kGone)
            leave(ui);
        else if (ui.mode != Mode::Closing && ui.mode != Mode::Restarting)
            step_aside(ui, wp == kStarted ? "the game has started" : "the start screen wasn't recognised");
        return 0;
    }
    if (msg == g_seen_msg && g_seen_msg) {   // the start screen is up: a playthrough waiting is made current
        if (ui.switch_wait && ui.mode == Mode::Starting) {
            ui.switch_wait = false;
            if (switch_now(ui))
                ask_start(ui);
        }
        return 0;
    }
    if (msg == g_card_msg && g_card_msg) {   // VODKA's card: where it was and where it is now, drawn anew
        RECT rc{}, now{};
        GetClientRect(hwnd, &rc);
        {
            std::lock_guard<std::mutex> lock(g_card_mutex);
            now = card_place(g_card, rc.right, rc.bottom);
        }
        if (!IsRectEmpty(&ui.card))
            InvalidateRect(hwnd, &ui.card, FALSE);
        if (!IsRectEmpty(&now))
            InvalidateRect(hwnd, &now, FALSE);
        return 0;
    }
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        paint(ui, hwnd);
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) {
            SetCursor(LoadCursorW(nullptr, IDC_ARROW));
            return TRUE;
        }
        break;
    case WM_KEYDOWN:
        on_key(ui, wp, lp);
        return 0;
    case WM_CHAR:
        if (ui.mode == Mode::Saves)
            saves_char(ui, wchar_t(wp));
        return 0;
    case WM_KEYUP:
        if (ui.mode == Mode::Mods)
            page_key(ui, wp, lp, false);
        return 0;
    case WM_SYSKEYDOWN:   // Alt+F4 quits; F10 and Alt open no menu mode
        if (wp == VK_F4)
            SendMessageW(hwnd, WM_CLOSE, 0, 0);
        else if (ui.mode == Mode::Mods)
            page_key(ui, wp, lp, true);
        return 0;
    case WM_SYSKEYUP:
        if (ui.mode == Mode::Mods)
            page_key(ui, wp, lp, false);
        return 0;
    case WM_SYSCHAR:
        return 0;
    case WM_SYSCOMMAND:
        if ((wp & 0xFFF0) == SC_KEYMENU)
            return 0;
        break;
    case WM_MOUSEMOVE: {
        const POINT p{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        if (p.x != ui.mouse.x || p.y != ui.mouse.y) {   // moved, not a window shown under a still pointer
            ui.mouse = p;
            if (ui.mode == Mode::Mods) {
                tell_page(ui, kMmMove, p.x, p.y);
            } else if (ui.mode == Mode::Saves) {
                const int r = saves_row_at(ui, p.x, p.y);
                if (r >= 0)
                    saves_select(ui, r);
            } else {
                const int r = row_at(ui, p.x, p.y);
                if (r >= 0)
                    select_row(ui, r);
            }
        }
        return 0;
    }
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
        if (ui.mode == Mode::Mods) {
            SetCapture(hwnd);
            tell_page(ui, kMmButtonDown, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), msg == WM_RBUTTONDOWN ? 1 : 0);
            return 0;
        }
        if (ui.mode == Mode::Saves) {
            if (ui.sp.editing >= 0)
                finish_rename(ui, true);   // a click elsewhere keeps the name typed
            else if (msg == WM_LBUTTONDOWN)
                ui.sp.pressed = saves_row_at(ui, GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
            SetCapture(hwnd);
            return 0;
        }
        if (msg == WM_LBUTTONDOWN) {
            ui.pressed_row = row_at(ui, GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
            SetCapture(hwnd);
        }
        return 0;
    case WM_MBUTTONDOWN:
    case WM_XBUTTONDOWN:   // the page can wait for a key that may be any of the mouse's buttons (1.7.0)
        if (ui.mode == Mode::Mods && ui.mm.api.buttons && ui.mm.api.buttons() >= 5)
            tell_page(ui, kMmButtonDown, GET_X_LPARAM(lp), GET_Y_LPARAM(lp),
                      msg == WM_MBUTTONDOWN ? 2 : GET_XBUTTON_WPARAM(wp) == XBUTTON1 ? 3 : 4);
        return msg == WM_XBUTTONDOWN ? TRUE : 0;
    case WM_XBUTTONUP:   // (Windows would make "back" and "forward" of them)
        return TRUE;
    case WM_KILLFOCUS:   // another window has the keyboard (Alt+Tab): the page no longer waits for a key (1.7.0)
        if (ui.mode == Mode::Mods && ui.mm.api.buttons)
            tell_page(ui, kMmAway, 0);
        break;
    case WM_RBUTTONUP:
        if (ui.mode == Mode::Mods) {
            if (!(wp & MK_LBUTTON) && GetCapture() == hwnd)
                ReleaseCapture();
            tell_page(ui, kMmButtonUp, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), 1);
        } else if (ui.mode == Mode::Saves) {
            if (!(wp & MK_LBUTTON) && GetCapture() == hwnd)
                ReleaseCapture();
            const int r = saves_row_at(ui, GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
            if (r >= 0 && r < int(g_store.list.size()) && ui.sp.editing < 0) {   // a right click renames
                saves_select(ui, r);
                start_rename(ui);
            }
        }
        return 0;
    case WM_MOUSEWHEEL:
        if (ui.mode == Mode::Mods) {
            POINT p{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};   // on the screen
            ScreenToClient(hwnd, &p);
            ui.mm.wheel += GET_WHEEL_DELTA_WPARAM(wp);
            const int notches = ui.mm.wheel / WHEEL_DELTA;
            ui.mm.wheel -= notches * WHEEL_DELTA;
            if (notches)
                tell_page(ui, kMmWheel, notches, p.x, p.y);
        } else if (ui.mode == Mode::Saves) {
            ui.sp.wheel += GET_WHEEL_DELTA_WPARAM(wp);
            const int notches = ui.sp.wheel / WHEEL_DELTA;
            ui.sp.wheel -= notches * WHEEL_DELTA;
            if (notches)
                saves_select(ui, ui.sp.selected - notches);
        }
        return 0;
    case WM_LBUTTONUP: {
        if (ui.mode == Mode::Mods) {
            if (!(wp & MK_RBUTTON) && GetCapture() == hwnd)
                ReleaseCapture();
            tell_page(ui, kMmButtonUp, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), 0);
            return 0;
        }
        if (ui.mode == Mode::Saves) {
            if (!(wp & MK_RBUTTON) && GetCapture() == hwnd)
                ReleaseCapture();
            const int r = saves_row_at(ui, GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
            if (r >= 0 && r == ui.sp.pressed) {
                saves_select(ui, r);
                saves_pick(ui, r);
            }
            ui.sp.pressed = -1;
            return 0;
        }
        ReleaseCapture();
        const int r = row_at(ui, GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        if (r >= 0 && r == ui.pressed_row) {
            select_row(ui, r);
            activate(ui, r);
        }
        ui.pressed_row = -1;
        return 0;
    }
    case WM_TIMER:
        switch (wp) {
        case kTimerFollow:
            follow(ui);
            break;
        case kTimerDots:
            ui.dots = (ui.dots + 1) % 4;
            redraw(ui);
            break;
        case kTimerCaret:
            ui.sp.caret = !ui.sp.caret;
            redraw(ui);
            break;
        case kTimerClose:
            if (!IsWindow(ui.game))
                break;
            if (ui.close_posts < 3) {
                log_line("the game is still open: asking it to close again");
                PostMessageW(ui.game, WM_CLOSE, 0, 0);
                ++ui.close_posts;
            } else {
                step_aside(ui, "the game didn't close");
            }
            break;
        case kTimerFade: {
            const double t = std::min(1.0, double(GetTickCount64() - ui.fade_start) / double(ui.fade_ms));
            ui.alpha = ui.alpha_from + (ui.alpha_to - ui.alpha_from) * t;
            SetLayeredWindowAttributes(hwnd, 0, BYTE(std::lround(ui.alpha * 255)), LWA_ALPHA);
            if (t >= 1.0) {
                KillTimer(hwnd, kTimerFade);
                if (ui.mode == Mode::Leaving)
                    leave(ui);
            }
            break;
        }
        default:
            break;
        }
        return 0;
    case WM_CLOSE:   // Alt+F4
        if (ui.mode == Mode::Mods) {
            close_page(ui, "Alt+F4, nothing saved");
            ui.mode = Mode::Menu;
        }
        if (ui.mode == Mode::Saves)
            close_saves(ui, kRowQuit, "Alt+F4");
        if (ui.mode == Mode::Menu || ui.mode == Mode::Starting)
            quit_game(ui);
        else if ((ui.mode == Mode::Closing || ui.mode == Mode::Restarting) && IsWindow(ui.game))
            PostMessageW(ui.game, WM_CLOSE, 0, 0);
        return 0;
    case WM_DESTROY:
        ui.wnd = nullptr;
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

bool open_menu(Ui& ui)
{
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = &menu_proc;
    wc.hInstance = g_module;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kWindowClass;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        log_line("the menu's window class can't be made (error %lu)", GetLastError());
        return false;
    }
    if (!game_rect(ui.game, &ui.at))
        ui.at = RECT{0, 0, 1280, 720};
    ui.wnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_LAYERED, kWindowClass, L"Start Menu", WS_POPUP, ui.at.left,
                             ui.at.top, ui.at.right - ui.at.left, ui.at.bottom - ui.at.top, nullptr, nullptr, g_module,
                             nullptr);
    if (!ui.wnd) {
        log_line("the menu's window can't be made (error %lu)", GetLastError());
        return false;
    }
    SetLayeredWindowAttributes(ui.wnd, 0, 0, LWA_ALPHA);
#ifdef STARTMENU_TEST
    test_cloak(ui.wnd);
#endif
    POINT p{};
    GetCursorPos(&p);
    ScreenToClient(ui.wnd, &p);
    ui.mouse = p;
    ShowWindow(ui.wnd, SW_SHOWNA);
    keep_above(ui);
    if (!take_front(ui.wnd))
        log_line("the menu isn't in front yet: another program is (it comes in front with the game)");
    ui.hook = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, &on_foreground, 0, 0,
                              WINEVENT_OUTOFCONTEXT);
    SetTimer(ui.wnd, kTimerFollow, 100, nullptr);
    fade_to(ui, kShown, 200);
    log_line("the menu is up: %ldx%ld at %ld,%ld", ui.at.right - ui.at.left, ui.at.bottom - ui.at.top, ui.at.left,
             ui.at.top);
    return true;
}

// ------------------------------------------------------------ the game --

struct Find {
    DWORD pid = 0;
    HWND found = nullptr;
};

BOOL CALLBACK find_visit(HWND hwnd, LPARAM lp)
{
    auto* f = reinterpret_cast<Find*>(lp);
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid != f->pid || !IsWindowVisible(hwnd) || hwnd == g_ui.wnd)
        return TRUE;
    wchar_t cls[64] = {};
    GetClassNameW(hwnd, cls, 64);
    // The game's window: VODKA marks the windows the game makes (larp-hle
    // lifecycle.rs); the game's class is sgaWindowClass.
    if (!GetPropW(hwnd, L"larp.wndproc") && std::wcscmp(cls, L"sgaWindowClass") != 0)
        return TRUE;
    RECT rc{};
    GetClientRect(hwnd, &rc);
    if (rc.right < 320 || rc.bottom < 200)
        return TRUE;
    f->found = hwnd;
    return FALSE;
}

HWND find_game_window()
{
    Find f;
    f.pid = GetCurrentProcessId();
    EnumWindows(&find_visit, reinterpret_cast<LPARAM>(&f));
    return f.found;
}

// Waits for the game's window, shows the menu until it has done its part.
int run()
{
    Ui& ui = g_ui;
    if (!g_done_msg)
        g_done_msg = RegisterWindowMessageW(L"StartMenu.WatchingEnded");
    if (!g_card_msg)
        g_card_msg = RegisterWindowMessageW(L"StartMenu.Card");
    if (!g_seen_msg)
        g_seen_msg = RegisterWindowMessageW(L"StartMenu.StartScreenSeen");
    g_seen_start.store(false);
    ui.switch_wait = false;
    const uint64_t give_up = GetTickCount64() + 30ull * 60 * 1000;
    HWND game = nullptr;
    while (!(game = find_game_window())) {
        if (GetTickCount64() > give_up) {
            log_line("no game window in 30 minutes: nothing to do");
            return 1;
        }
        Sleep(100);
    }
    ui.game = game;
    // The game window's coordinates as it has them.
    if (DPI_AWARENESS_CONTEXT dpi = GetWindowDpiAwarenessContext(game))
        SetThreadDpiAwarenessContext(dpi);
    RECT r{};
    game_rect(game, &r);
    log_line("the game's window is up: %ldx%ld at %ld,%ld (DPI awareness %d)", r.right - r.left, r.bottom - r.top,
             r.left, r.top, int(GetAwarenessFromDpiAwarenessContext(GetWindowDpiAwarenessContext(game))));

    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    art_init(ui.art);
    hold_input();
    {
        const std::wstring exe = module_path(nullptr);
        std::wstring name_from, version_from;
        const std::string name = port_name_for(exe, &name_from), version = port_version_for(exe, &version_from);
        g_port = port_text(name, version);
        log_line("the port: %s (its name from %s; its version %s%s)", utf8(g_port).c_str(), utf8(name_from).c_str(),
                 version.empty() ? "isn't known here" : "from ", utf8(version_from).c_str());
    }
    if (load_store(g_store)) {
        const Playthrough* cur = g_store.find(g_store.current);
        const Playthrough* picked = g_store.find(g_store.picked);
        const Save* newest = cur ? cur->newest() : nullptr;
        log_line("playthroughs: %zu in %s; current %s (%zu story save%s%s%s%s), picked %s", g_store.list.size(),
                 utf8(g_store.home).c_str(), cur ? utf8(cur->name).c_str() : "?", cur ? cur->saves.size() : 0,
                 cur && cur->saves.size() == 1 ? "" : "s", newest ? ", newest " : "",
                 newest ? utf8(mission_of(newest->title)).c_str() : "",
                 cur && cur->story >= 0 ? (", story " + utf8(percent_text(cur->story, true))).c_str() : "",
                 picked ? utf8(picked->name).c_str() : "?");
        std::string folders;
        for (const Playthrough& p : g_store.list)
            folders += (folders.empty() ? "\"" : ", \"") + utf8(p.folder.empty() ? L"?" : p.folder) + "\"";
        log_line("playthroughs: their folders: %s", folders.c_str());
    }
    set_line();
    ui.mm.look_until = GetTickCount64() + 15000;
    if (!find_manage_mods(ui.mm) && ui.mm.look_until)
        log_line("Manage Mods' page: not found yet, looked for again for 15 s");
    ui.rows = rows_with(ui.mm.found, g_store.ready);
    if (!open_menu(ui)) {
        let_go_input();
        art_free(ui.art);
        if (SUCCEEDED(com))
            CoUninitialize();
        return 1;
    }
    start_watching(game, ui.wnd);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (!ui.left)
        let_go_input();
    close_page(ui, "the menu has gone, nothing saved");
    join_watching();
    art_free(ui.art);
    if (ui.mm.module)
        FreeLibrary(ui.mm.module);
    ui.mm.module = nullptr;
    if (SUCCEEDED(com))
        CoUninitialize();
    log_line("done");
    return 0;
}

DWORD WINAPI main_thread(void*)
{
    // Kept loaded: vodka.exe's import entries point here while the menu is up.
    HMODULE pinned = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                       reinterpret_cast<LPCWSTR>(&main_thread), &pinned);
    const std::wstring exe_name = file_name(module_path(nullptr));
    if (_wcsnicmp(exe_name.c_str(), L"vodka", 5) != 0)
        return 0;   // only in the ports whose program's name starts so (vodka.exe, vodka-continued.exe)
    g_folder = folder_of(module_path(g_module)) + L"\\StartMenu";
    CreateDirectoryW(g_folder.c_str(), nullptr);
    g_log = _wfsopen((g_folder + L"\\StartMenu.log").c_str(), L"w", _SH_DENYWR);
    log_line("Start Menu %s in %s", kVersion, utf8(exe_name).c_str());
    return DWORD(run());
}

}   // namespace

#ifndef STARTMENU_TEST

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = instance;
        DisableThreadLibraryCalls(instance);
        if (HANDLE thread = CreateThread(nullptr, 0, &main_thread, nullptr, 0, nullptr))
            CloseHandle(thread);
    }
    return TRUE;
}

#else   // STARTMENU_TEST: start_menu_test.exe, the parts that need no game.

namespace {

int g_failed = 0;

void check(bool ok, const char* what)
{
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    std::fflush(stdout);
    if (!ok)
        ++g_failed;
}

// A 32-bit BMP of a top-down BGRA picture.
bool write_bmp(const std::wstring& file, const uint8_t* bgra, int w, int h)
{
    FILE* f = nullptr;
    if (_wfopen_s(&f, file.c_str(), L"wb") != 0 || !f)
        return false;
    BITMAPFILEHEADER fh{};
    BITMAPINFOHEADER ih{};
    ih.biSize = sizeof(ih);
    ih.biWidth = w;
    ih.biHeight = -h;
    ih.biPlanes = 1;
    ih.biBitCount = 32;
    ih.biCompression = BI_RGB;
    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof(fh) + sizeof(ih);
    fh.bfSize = fh.bfOffBits + DWORD(w) * DWORD(h) * 4;
    std::fwrite(&fh, sizeof(fh), 1, f);
    std::fwrite(&ih, sizeof(ih), 1, f);
    std::fwrite(bgra, 4, size_t(w) * h, f);
    std::fclose(f);
    return true;
}

// A picture file decoded to top-down BGRA.
bool load_picture(IWICImagingFactory* wic, const std::wstring& file, std::vector<uint8_t>* out, int* w, int* h)
{
    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* conv = nullptr;
    HRESULT hr = wic->CreateDecoderFromFilename(file.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand,
                                                &decoder);
    if (SUCCEEDED(hr))
        hr = decoder->GetFrame(0, &frame);
    if (SUCCEEDED(hr))
        hr = wic->CreateFormatConverter(&conv);
    if (SUCCEEDED(hr))
        hr = conv->Initialize(frame, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0.0,
                              WICBitmapPaletteTypeCustom);
    UINT pw = 0, ph = 0;
    if (SUCCEEDED(hr))
        hr = conv->GetSize(&pw, &ph);
    if (SUCCEEDED(hr)) {
        out->resize(size_t(pw) * ph * 4);
        hr = conv->CopyPixels(nullptr, pw * 4, UINT(out->size()), out->data());
    }
    if (conv)
        conv->Release();
    if (frame)
        frame->Release();
    if (decoder)
        decoder->Release();
    *w = int(pw);
    *h = int(ph);
    return SUCCEEDED(hr);
}

// start_menu_test render <folder with background.jpg> <out folder>
void test_render(const std::wstring& folder, const std::wstring& out)
{
    g_folder = folder;
    Art a;
    check(art_init(a) && a.picture, "the picture loads");
    const int sizes[][2] = {{2560, 1440}, {1920, 1080}, {3440, 1440}};
    for (const auto& s : sizes) {
        check(art_size(a, s[0], s[1]), "the picture covers the window");
        // Without Manage Mods: Start game, Settings, Quit; with it: Start
        // game, Settings, Manage Mods, Quit (no Saves row: no saves folder).
        // Without the port at the top right first, then with it.
        const Rows two = rows_with(false), three = rows_with(true);
        const struct {
            const wchar_t* name;
            View v;
            const wchar_t* port;
        } views[] = {
            {L"start", {Mode::Menu, 0, 0, two}, L""},
            {L"settings", {Mode::Menu, 1, 0, two}, L""},
            {L"quit", {Mode::Menu, 2, 0, two}, L""},
            {L"loading", {Mode::Starting, 0, 3, two}, L""},
            {L"closing", {Mode::Closing, 2, 2, two}, L""},
            {L"v-start", {Mode::Menu, 0, 0, two}, L"VODKA 0.8.1"},
            {L"3-start", {Mode::Menu, 0, 0, three}, L"VODKA 0.8.1"},
            {L"3-start-other", {Mode::Menu, 0, 0, three}, L"OTHER-PORT 0.8.1"},
            {L"3-start-name", {Mode::Menu, 0, 0, three}, L"VODKA"},
            {L"3-mods", {Mode::Menu, 2, 0, three}, L"VODKA 0.8.1"},
            {L"3-quit", {Mode::Menu, 3, 0, three}, L"VODKA 0.8.1"},
            {L"3-loading", {Mode::Starting, 0, 3, three}, L"VODKA 0.8.1"},
            {L"3-restarting", {Mode::Restarting, 2, 3, three}, L"VODKA 0.8.1"},
            {L"3-closing", {Mode::Closing, 3, 2, three}, L"VODKA 0.8.1"},
        };
        for (const auto& v : views) {
            g_port = v.port;
            draw_menu(a, v.v);
            const std::wstring file =
                out + L"\\menu-" + std::to_wstring(s[0]) + L"x" + std::to_wstring(s[1]) + L"-" + v.name + L".bmp";
            check(write_bmp(file, a.back.bits, a.back.w, a.back.h), utf8(file_name(file)).c_str());
        }
        // Another port changes the top right only: nothing else moves, and the
        // text still ends 40 (of 1080) from the right.
        for (const wchar_t* port : {L"OTHER-PORT 0.8.1", L"VODKA", L"VICTORY-SANDBAR 12.34.56-beta"}) {
            const double u = s[1] / 1080.0;
            const size_t bytes = size_t(a.back.w) * a.back.h * 4;
            g_port.clear();
            draw_menu(a, View{Mode::Menu, 0, 0, three});
            const std::vector<uint8_t> bare(a.back.bits, a.back.bits + bytes);
            g_port = port;
            draw_menu(a, View{Mode::Menu, 0, 0, three});
            RECT box{LONG_MAX, LONG_MAX, -1, -1};
            for (int y = 0; y < a.back.h; ++y)
                for (int x = 0; x < a.back.w; ++x)
                    if (std::memcmp(a.back.bits + (size_t(y) * a.back.w + x) * 4, &bare[(size_t(y) * a.back.w + x) * 4], 3))
                        box = RECT{std::min(box.left, LONG(x)), std::min(box.top, LONG(y)), std::max(box.right, LONG(x)),
                                   std::max(box.bottom, LONG(y))};
            std::printf("    %dx%d, %s: x %ld..%ld, y %ld..%ld\n", s[0], s[1], utf8(port).c_str(), box.left, box.right,
                        box.top, box.bottom);
            check(box.right >= 0 && std::abs(a.back.w - 1 - box.right - 40 * u) <= 3 * u && box.top >= 32 * u &&
                      box.bottom <= 60 * u && box.left > a.back.w * 62 / 100,
                  "another port's name changes the top right only, clear of the shader progress, and ends where VODKA's does");
        }
        for (const Rows& rows : {two, three}) {
            const Layout l = layout_for(a, s[1], rows);
            const RECT r0 = row_rect(l, 0);
            std::printf("    %dx%d, %d rows: font %s %d px (ascent %d, capitals %d, widest label %d); rows' middles at y",
                        s[0], s[1], rows.n, utf8(a.face).c_str(), a.font_px, a.ascent, a.cap, l.label_w);
            for (int i = 0; i < rows.n; ++i)
                std::printf(" %d", l.center[i]);
            std::printf(", %d high; text from x %d; Start game answers x %ld..%ld, y %ld..%ld\n", l.row_h, l.left,
                        r0.left, r0.right, r0.top, r0.bottom);
            for (int i = 0; i + 1 < rows.n; ++i)
                check(row_rect(l, i).bottom <= row_rect(l, i + 1).top, "the rows don't overlap");
            const int block_top = l.logo_h ? l.logo_y : l.center[0] - a.cap / 2;
            const int block_bottom = l.center[rows.n - 1] + a.cap / 2;
            check(std::abs((block_top + block_bottom) / 2 - s[1] / 2) <= 1,
                  l.logo_h ? "the logo and the rows together in the middle" : "the menu is in the middle");
            if (l.logo_h) {
                std::printf("    logo %dx%d at %d,%d\n", a.logo_w, a.logo_h, l.logo_x, l.logo_y);
                check(l.logo_y + l.logo_h <= row_rect(l, 0).top && l.logo_x == l.left,
                      "the logo above Start game, clear of it, at the rows' left");
                // Drawn: the menu's picture differs from the bare one inside it.
                draw_menu(a, View{Mode::Menu, 0, 0, rows});
                int changed = 0;
                for (int y = l.logo_y; y < l.logo_y + l.logo_h; y += 2)
                    for (int x = l.logo_x; x < l.logo_x + a.logo_w; x += 2) {
                        const size_t i = (size_t(y) * a.back.w + x) * 4;
                        changed += std::memcmp(a.back.bits + i, a.base.bits + i, 3) != 0;
                    }
                check(changed > a.logo_w * a.logo_h / 4 / 3, "the logo is drawn there");
            }
        }
    }
    art_free(a);
}

void remove_tree(const std::wstring& dir);

// A version resource with these texts, laid out as the resource compiler does:
// blocks of length, the value's length, the type and a name, each on 4 bytes.
struct VersionBlob {
    std::vector<uint8_t> b;
    void word(size_t v)
    {
        b.push_back(uint8_t(v));
        b.push_back(uint8_t(v >> 8));
    }
    void text(const std::wstring& s)
    {
        for (const wchar_t c : s)
            word(c);
        word(0);
    }
    void align()
    {
        while (b.size() % 4)
            b.push_back(0);
    }
    size_t open(size_t value, int type, const std::wstring& name)
    {
        align();
        const size_t at = b.size();
        word(0);
        word(value);
        word(size_t(type));
        text(name);
        align();
        return at;
    }
    void close(size_t at)
    {
        b[at] = uint8_t(b.size() - at);
        b[at + 1] = uint8_t((b.size() - at) >> 8);
    }
};

// Gives `file` (a program) a version resource with these texts, in English.
bool give_version(const std::wstring& file, const std::vector<std::pair<std::wstring, std::wstring>>& texts)
{
    VersionBlob v;
    VS_FIXEDFILEINFO fixed{};
    fixed.dwSignature = 0xFEEF04BD;
    fixed.dwStrucVersion = 0x10000;
    fixed.dwFileOS = 0x40004;   // Windows
    fixed.dwFileType = 1;       // a program
    const size_t root = v.open(sizeof(fixed), 0, L"VS_VERSION_INFO");
    v.b.insert(v.b.end(), reinterpret_cast<const uint8_t*>(&fixed), reinterpret_cast<const uint8_t*>(&fixed + 1));
    const size_t strings = v.open(0, 1, L"StringFileInfo"), english = v.open(0, 1, L"040904b0");
    for (const auto& t : texts) {
        const size_t at = v.open(t.second.size() + 1, 1, t.first);
        v.text(t.second);
        v.close(at);
    }
    v.close(english);
    v.close(strings);
    const size_t vars = v.open(0, 1, L"VarFileInfo"), language = v.open(4, 0, L"Translation");
    v.word(0x0409);
    v.word(1200);
    v.close(language);
    v.close(vars);
    v.close(root);
    HANDLE h = BeginUpdateResourceW(file.c_str(), FALSE);
    return h && UpdateResourceW(h, MAKEINTRESOURCEW(16), MAKEINTRESOURCEW(1), 0x0409, v.b.data(), DWORD(v.b.size())) &&
           EndUpdateResourceW(h, FALSE);
}

// start_menu_test version [vodka.exe]: the port's name and version as the menu
// reads them, for made-up checkouts and programs, and for that vodka.exe if
// one is named.
void test_version(int argc, wchar_t** argv)
{
    wchar_t temp[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, temp);
    const std::wstring base = std::wstring(temp) + L"start_menu_version_test";
    auto put = [](const std::wstring& file, const char* text) {
        const std::wstring dir = folder_of(file);
        for (size_t at = 0; (at = dir.find(L'\\', at + 1)) != std::wstring::npos;)
            CreateDirectoryW(dir.substr(0, at).c_str(), nullptr);
        CreateDirectoryW(dir.c_str(), nullptr);
        HANDLE f = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        DWORD wrote = 0;
        if (f != INVALID_HANDLE_VALUE) {
            WriteFile(f, text, DWORD(std::strlen(text)), &wrote, nullptr);
            CloseHandle(f);
        }
    };
    const auto wipe = [&] { remove_tree(base); };   // the test's own folder
    const std::wstring exe = base + L"\\a\\target\\release\\vodka.exe";
    std::wstring from;
    wipe();
    put(exe, "MZ");
    put(base + L"\\a\\apps\\larp\\Cargo.toml",
        "[package]\nname = \"vodka\"\nversion = \"0.8.1\"\nedition.workspace = true\n\n[dependencies]\nversion = \"9.9.9\"\n");
    put(base + L"\\a\\.launcher-source", "channel=stable\ntag=v0.7.6\n");
    check(port_version_for(exe, &from) == "0.8.1" && from.find(L"apps\\larp\\Cargo.toml") != std::wstring::npos,
          "apps\\larp\\Cargo.toml's [package] version first (0.8.1, not [dependencies]' or the launcher's)");
    put(base + L"\\a\\apps\\larp\\Cargo.toml", "[package]\nname = \"vodka\"\nversion.workspace = true\n");
    put(base + L"\\a\\Cargo.toml", "[workspace]\nmembers = []\n\n[workspace.package]\nversion = \"0.9.0\"\n");
    check(port_version_for(exe, &from) == "0.9.0", "a version taken from the workspace: the workspace's");
    DeleteFileW((base + L"\\a\\apps\\larp\\Cargo.toml").c_str());
    check(port_version_for(exe, &from) == "0.7.6" && from.find(L".launcher-source") != std::wstring::npos,
          "no Cargo.toml: the launcher's record, without its v (0.7.6)");
    put(base + L"\\a\\.launcher-source", "channel=stable\ntag=v0.8.2 ; rm -rf\n");
    check(port_version_for(exe, &from).empty(), "a tag that isn't a version: none");
    DeleteFileW((base + L"\\a\\.launcher-source").c_str());
    check(port_version_for(exe, &from).empty(), "neither file: none");
    check(port_version_for(base + L"\\vodka.exe", &from).empty(), "vodka.exe outside a target folder: none");

    // The port's name: of the repository its checkout came from.
    const std::wstring git = base + L"\\a\\.git\\config";
    const struct {
        const char* config;
        const char* name;
        const char* what;
    } configs[] = {
        {"[core]\n\tbare = false\n[remote \"origin\"]\n\turl = https://git.vodka.build/skuza/vodka\n"
         "\tfetch = +refs/tags/v0.8.1:refs/tags/v0.8.1\n",
         "vodka", "VODKA's own address: vodka"},
        {"[remote \"origin\"]\r\n\turl = https://host.example/someone/other-port\r\n", "other-port",
         "another port's address, Windows line ends: other-port"},
        {"[remote \"origin\"]\n\turl = https://host.example/someone/Other-Port.git/\n", "Other-Port",
         "an address ending in .git/: without it"},
        {"[remote \"origin\"]\n\turl = git@host.example:other-port.git\n", "other-port", "an ssh address"},
        {"[remote \"origin\"]\n\turl = D:\\\\ports\\\\other-port\n", "other-port", "a folder on this PC"},
        {"[remote \"upstream\"]\n\turl = https://git.vodka.build/skuza/vodka\n[remote \"origin\"]\n"
         "\tpushurl = https://host.example/someone/other\n\turl = https://host.example/someone/other-port\n"
         "[branch \"main\"]\n\tremote = origin\n",
         "other-port", "more than one address: origin's"},
        {"[remote \"origin\"]\n\turl = https://me:s3cret@host.example/someone/other-port\n", "other-port",
         "an address with a password in it: the name alone"},
        {"[remote \"origin\"]\n\turl = https://host.example/someone/vodka?token=s3cret\n", "vodka",
         "a last part that isn't a name: the program's instead"},
        {"[remote \"origin\"]\n\turl = https://host.example/someone/..\n", "vodka", "nor is this one"},
        {"[remote \"origin\"]\n\turl =\n", "vodka", "an empty address: the program's name"},
        {"[core]\n\tbare = false\n", "vodka", "no address: the program's name"},
        {"", "vodka", "an empty file: the program's name"},
    };
    for (const auto& c : configs) {
        put(git, c.config);
        from.clear();
        const std::string name = port_name_for(exe, &from);
        const bool own = std::strcmp(c.name, "vodka") == 0 && !std::strstr(c.config, "/skuza/vodka");
        check(name == c.name && from == (own ? exe : git), c.what);
    }
    DeleteFileW(git.c_str());
    // Without an address: of its folder among the launcher's.
    const std::wstring other = base + L"\\sources\\other-port";
    put(other + L"\\.launcher-source", "channel=stable\ntag=v0.8.1\n");
    check(port_name_for(other + L"\\target\\release\\vodka.exe", &from) == "other-port" && from == other,
          "no address, in the launcher's sources\\other-port: other-port");
    check(port_name_for(base + L"\\sources\\custom2\\target\\release\\vodka.exe", &from) == "vodka",
          "in its sources\\custom2, which holds any repository: the program's name");
    put(other + L"\\.git\\config", "[remote \"origin\"]\n\turl = https://host.example/someone/vodka-next\n");
    check(port_name_for(other + L"\\target\\release\\vodka.exe", &from) == "vodka-next",
          "the address comes before the launcher's folder");
    // Outside a checkout: the program's own.
    check(port_name_for(base + L"\\vodka.exe", &from) == "vodka" && from == base + L"\\vodka.exe",
          "vodka.exe outside a checkout: vodka");
    check(port_name_for(base + L"\\vodka (2).exe", &from) == "vodka", "\"vodka (2).exe\": vodka");
    // A program that names itself in its version resource, as Vodka Continued does.
    const std::wstring own = base + L"\\ports\\vodka-next\\vodka-next.exe";
    put(own, "");   // (its folder)
    const auto as = [&](const std::vector<std::pair<std::wstring, std::wstring>>& texts, const std::wstring& to) {
        return CopyFileW(module_path(nullptr).c_str(), to.c_str(), FALSE) && give_version(to, texts);
    };
    check(as({{L"CompanyName", L"Somebody"}, {L"ProductName", L"Vodka Next"}, {L"ProductVersion", L"1.2.3"}}, own),
          "(a program with a version resource of its own)");
    from.clear();
    check(port_name_for(own, &from) == "Vodka Next" && from == own, "a program that says its name: Vodka Next");
    from.clear();
    check(port_version_for(own, &from) == "1.2.3" && from == own, "and its version: 1.2.3");
    check(port_text(port_name_for(own, nullptr), port_version_for(own, nullptr)) == L"VODKA NEXT 1.2.3",
          "shown: VODKA NEXT 1.2.3");
    check(as({{L"ProductName", L" Vodka Next "}, {L"ProductVersion", L"next (abc)"}, {L"FileVersion", L"2.0.0-beta"}}, own) &&
              port_name_for(own, nullptr) == "Vodka Next" && port_version_for(own, nullptr) == "2.0.0-beta",
          "a product version that is none: the file's");
    check(as({{L"ProductName", L"Vodka\u2122 <Next>"}, {L"ProductVersion", L"1.2.3"}}, own) &&
              port_name_for(own, &from) == "vodka-next" && port_version_for(own, &from).empty(),
          "a name with other signs in it: the file's name, no version");
    check(as({{L"ProductName", L"Vodka Next"}, {L"ProductVersion", L"1.2.3"}}, exe) &&
              port_name_for(exe, &from) == "Vodka Next" && port_version_for(exe, &from) == "1.2.3" && from == exe,
          "in a checkout too: what the program says comes first");
    check(as({{L"ProductName", L"Vodka Next"}}, own) && port_name_for(own, &from) == "Vodka Next" &&
              port_version_for(own, &from).empty() && port_text(port_name_for(own, nullptr), "") == L"VODKA NEXT",
          "a name without a version: the name alone");
    // What is shown.
    check(port_text("vodka", "0.8.1") == L"VODKA 0.8.1", "shown: VODKA 0.8.1");
    check(port_text("Other-Port", "0.8.1") == L"OTHER-PORT 0.8.1", "shown: OTHER-PORT 0.8.1");
    check(port_text("other-port", "") == L"OTHER-PORT", "without a version: the name alone");
    check(port_text("", "").empty(), "nothing known: nothing shown");
    wipe();
    check(GetFileAttributesW(base.c_str()) == INVALID_FILE_ATTRIBUTES, "(the made-up checkouts are gone again)");
    if (argc > 2) {
        std::wstring name_from, version_from;
        const std::string name = port_name_for(argv[2], &name_from), version = port_version_for(argv[2], &version_from);
        std::printf("    %s: %s (its name from %s; its version from %s)\n", utf8(argv[2]).c_str(),
                    utf8(port_text(name, version)).c_str(), utf8(name_from).c_str(),
                    version.empty() ? "nowhere" : utf8(version_from).c_str());
        check(!name.empty() && !version.empty(), "the named vodka.exe's port and version are found");
    }
}

// start_menu_test vignette <folder> <out>: the background alone at 1920x1080
// and the menu on it at 2560x1440, for each vignette.
void test_vignette(const std::wstring& folder, const std::wstring& out)
{
    g_folder = folder;
    Art a;
    check(art_init(a) && a.picture, "the picture loads");
    for (const Vignette& v : kVignettes) {
        g_vignette = v;
        const std::wstring name(v.name, v.name + std::strlen(v.name));
        a.base.free();
        check(art_size(a, 1920, 1080), "the picture covers the window");
        const std::wstring bg = out + L"\\bg-" + name + L".bmp";
        check(write_bmp(bg, a.base.bits, a.base.w, a.base.h), utf8(file_name(bg)).c_str());
        a.base.free();
        check(art_size(a, 2560, 1440), "the picture covers the window");
        draw_menu(a, View{Mode::Menu, 0, 0});
        const std::wstring menu = out + L"\\menu-" + name + L"-2560x1440.bmp";
        check(write_bmp(menu, a.back.bits, a.back.w, a.back.h), utf8(file_name(menu)).c_str());
    }
    g_vignette = kVignettes[2];
    art_free(a);
}

// start_menu_test highlight <folder> <out>: each highlight at 2560x1440,
// Start game and Quit highlighted, and loading.
void test_highlight(const std::wstring& folder, const std::wstring& out)
{
    g_folder = folder;
    Art a;
    check(art_init(a) && a.picture, "the picture loads");
    check(art_size(a, 2560, 1440), "the picture covers the window");
    for (const Highlight& h : kHighlights) {
        g_highlight = h;
        const std::wstring name(h.name, h.name + std::strlen(h.name));
        const struct {
            const wchar_t* name;
            View v;
        } views[] = {{L"start", {Mode::Menu, 0, 0}}, {L"quit", {Mode::Menu, 1, 0}}, {L"loading", {Mode::Starting, 0, 3}}};
        for (const auto& v : views) {
            draw_menu(a, v.v);
            const std::wstring file = out + L"\\" + name + L"-" + v.name + L".bmp";
            check(write_bmp(file, a.back.bits, a.back.w, a.back.h), utf8(file_name(file)).c_str());
        }
    }
    g_highlight = kHighlights[kDefaultHighlight];
    art_free(a);
}

// start_menu_test look <folder> <out> <highlight> <light> <tag>: Start game
// and Quit highlighted at 2560x1440, with that highlight and that share of
// the picture's light kept: <out>\<tag>-start.bmp, <tag>-quit.bmp.
void test_look(const std::wstring& folder, const std::wstring& out, const std::wstring& style, double light,
               const std::wstring& tag)
{
    g_folder = folder;
    const Highlight* chosen = nullptr;
    for (const Highlight& h : kHighlights)
        if (style == std::wstring(h.name, h.name + std::strlen(h.name)))
            chosen = &h;
    check(chosen != nullptr, "the highlight is known");
    if (!chosen)
        return;
    g_highlight = *chosen;
    g_light = light;
    Art a;
    check(art_init(a) && a.picture, "the picture loads");
    check(art_size(a, 2560, 1440), "the picture covers the window");
    for (int row = 0; row < 2; ++row) {
        draw_menu(a, View{Mode::Menu, row, 0});
        const std::wstring file = out + L"\\" + tag + (row == 0 ? L"-start.bmp" : L"-quit.bmp");
        check(write_bmp(file, a.back.bits, a.back.w, a.back.h), utf8(file_name(file)).c_str());
    }
    art_free(a);
}

// start_menu_test classify <black|navy|start|other> <picture>...
void test_classify(int argc, wchar_t** argv)
{
    IWICImagingFactory* wic = nullptr;
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic));
    const std::string want = utf8(argv[2]);
    for (int i = 3; i < argc; ++i) {
        std::vector<uint8_t> px;
        int w = 0, h = 0;
        if (!wic || !load_picture(wic, argv[i], &px, &w, &h)) {
            check(false, utf8(argv[i]).c_str());
            continue;
        }
        Look look;
        const Screen s = classify(px.data(), w, h, size_t(w) * 4, &look);
        const char* got = s == Screen::Black  ? "black"
                          : s == Screen::Navy  ? "navy"
                          : s == Screen::Start ? "start"
                          : s == Screen::Other ? "other"
                                               : "unknown";
        char line[1024];
        std::snprintf(line, sizeof(line), "%s (%dx%d): %s (middle %d,%d,%d, %d%% even, %d white, brightest %d)",
                      utf8(file_name(argv[i])).c_str(), w, h, got, look.median[0], look.median[1], look.median[2],
                      look.even, look.bright, look.brightest);
        check(want == got, line);
    }
    if (wic)
        wic->Release();
}

// One of VODKA's notices other than its shader progress, uw x uh of its
// units: a dark panel with two lines of text, where the progress would be.
RECT fake_other(HDC dc, int w, int h, int uw, int uh)
{
    const double s = std::max(0.64 * h / 720.0, 11.0 / 13.5);
    const int cw = int(std::lround(uw * s)), ch = int(std::lround(uh * s));
    const RECT r{(w - cw) / 2, int(std::lround(13.0 * h / 720.0)), (w - cw) / 2 + cw,
                 int(std::lround(13.0 * h / 720.0)) + ch};
    HBRUSH fill = CreateSolidBrush(RGB(16, 15, 17));
    FillRect(dc, &r, fill);
    DeleteObject(fill);
    HFONT f = make_font(int(std::lround(14.5 * s)), L"Arial", FW_BOLD);
    HGDIOBJ was = SelectObject(dc, f);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(245, 242, 238));
    SetTextAlign(dc, TA_CENTER | TA_TOP | TA_NOUPDATECP);
    TextOutW(dc, w / 2, r.top + int(9 * s), L"VRAM nearly full, 11.2 GB", 25);
    SelectObject(dc, was);
    DeleteObject(f);
    return r;
}

// A card as VODKA draws it (unsmoothed): 400 x 90 of its units, 0.64 x
// h/720 pixels each (11/13.5 at least), 13 x h/720 from the top, centred (or
// `shift` aside); its bar `ready` percent along.
RECT fake_card(HDC dc, int w, int h, int ready, int shift = 0)
{
    const double s = std::max(0.64 * h / 720.0, 11.0 / 13.5);
    const int cw = int(std::lround(400 * s)), ch = int(std::lround(90 * s));
    const int x = (w - cw) / 2 + shift, y = int(std::lround(13.0 * h / 720.0));
    HBRUSH fill = CreateSolidBrush(RGB(16, 15, 17));
    HPEN line = CreatePen(PS_INSIDEFRAME, 1, RGB(42, 37, 34));
    HGDIOBJ old_brush = SelectObject(dc, fill), old_pen = SelectObject(dc, line);
    const int round = int(std::lround(20 * s));
    RoundRect(dc, x, y, x + cw, y + ch, round, round);
    SelectObject(dc, old_brush);
    SelectObject(dc, old_pen);
    DeleteObject(fill);
    DeleteObject(line);
    const int pad = int(std::lround(18 * s));
    HFONT title = make_font(int(std::lround(16 * s)), L"Arial", FW_BOLD);
    HFONT body = make_font(int(std::lround(13 * s)), L"Arial", FW_NORMAL);
    HGDIOBJ old_font = SelectObject(dc, title);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(245, 242, 238));
    SetTextAlign(dc, TA_LEFT | TA_TOP | TA_NOUPDATECP);
    const wchar_t head[] = L"Loading shaders from the cache";
    TextOutW(dc, x + pad, y + int(14 * s), head, int(std::wcslen(head)));
    wchar_t pct[16];
    swprintf_s(pct, L"%d%%", ready);
    SetTextAlign(dc, TA_RIGHT | TA_TOP | TA_NOUPDATECP);
    TextOutW(dc, x + cw - pad, y + int(14 * s), pct, int(std::wcslen(pct)));
    SelectObject(dc, body);
    SetTextColor(dc, RGB(168, 159, 150));
    SetTextAlign(dc, TA_LEFT | TA_TOP | TA_NOUPDATECP);
    wchar_t sub[64];
    swprintf_s(sub, L"%d of 95,000 pipelines ready", ready * 945);
    TextOutW(dc, x + pad, y + int(40 * s), sub, int(std::wcslen(sub)));
    SelectObject(dc, old_font);
    DeleteObject(title);
    DeleteObject(body);
    const int bar_y = y + int(std::lround(68 * s)), bar_h = std::max(2, int(std::lround(6 * s)));
    RECT track{x + pad, bar_y, x + cw - pad, bar_y + bar_h};
    HBRUSH tb = CreateSolidBrush(RGB(67, 59, 53));
    FillRect(dc, &track, tb);
    DeleteObject(tb);
    RECT done = track;
    done.right = track.left + (track.right - track.left) * std::clamp(ready, 0, 100) / 100;
    HBRUSH ab = CreateSolidBrush(RGB(249, 115, 22));
    FillRect(dc, &done, ab);
    DeleteObject(ab);
    return RECT{x, y, x + cw, y + ch};
}

// The start screen's prompts, white at the bottom right.
void fake_prompts(HDC dc, int w, int h)
{
    HFONT f = make_font(h / 30, L"Arial", FW_BOLD);
    HGDIOBJ was = SelectObject(dc, f);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    SetTextAlign(dc, TA_RIGHT | TA_BOTTOM | TA_NOUPDATECP);
    const wchar_t prompts[] = L"ACCOUNT PICKER  F    PLAYER  Shift";
    TextOutW(dc, w - w / 40, h - h / 40, prompts, int(std::wcslen(prompts)));
    SelectObject(dc, was);
    DeleteObject(f);
}

// Orange pixels (VODKA's bar) in a picture's rectangle.
int orange_in(const uint8_t* bgra, int w, const RECT& r)
{
    int n = 0;
    for (int y = r.top; y < r.bottom; ++y)
        for (int x = r.left; x < r.right; ++x) {
            const uint8_t* p = bgra + (size_t(y) * w + x) * 4;
            n += p[2] > 200 && p[1] > 80 && p[1] < 150 && p[0] < 70 ? 1 : 0;
        }
    return n;
}

// start_menu_test cards: VODKA-like cards drawn on black, navy and the start
// screen at several sizes are found where they are; none where there is
// none, off the middle, or on artwork.
void test_cards()
{
    const int sizes[][2] = {{1280, 720}, {1366, 768}, {1920, 1080}, {2560, 1440}, {3440, 1440}, {3840, 2160}};
    const char* const grounds[] = {"black", "navy", "the start screen"};
    for (const auto& s : sizes) {
        for (int g = 0; g < 3; ++g) {
            Dib d;
            if (!d.make(s[0], s[1])) {
                check(false, "a picture to draw on");
                continue;
            }
            const RECT all{0, 0, s[0], s[1]};
            HBRUSH b = CreateSolidBrush(g == 0 ? RGB(0, 0, 0) : RGB(32, 32, 44));
            FillRect(d.dc, &all, b);
            DeleteObject(b);
            if (g == 2)
                fake_prompts(d.dc, s[0], s[1]);
            GdiFlush();
            Card c;
            char what[200];
            std::snprintf(what, sizeof(what), "%dx%d, %s without a card: none found", s[0], s[1], grounds[g]);
            check(!find_card(d.bits, d.w, d.h, size_t(d.w) * 4, &c), what);
            const RECT want = fake_card(d.dc, s[0], s[1], 37);
            GdiFlush();
            const bool found = find_card(d.bits, d.w, d.h, size_t(d.w) * 4, &c);
            std::snprintf(what, sizeof(what), "%dx%d, %s: the card at %ld,%ld %ldx%ld found (%d,%d %dx%d)", s[0], s[1],
                          grounds[g], want.left, want.top, want.right - want.left, want.bottom - want.top, c.x, c.y, c.w,
                          c.h);
            check(found && std::abs(c.x - want.left) <= 1 && std::abs(c.y - want.top) <= 1 &&
                      std::abs(c.w - (want.right - want.left)) <= 1 && std::abs(c.h - (want.bottom - want.top)) <= 1,
                  what);
            check(c.progress, "it is told as the shader progress");
            if (g == 2) {
                Look look;
                check(classify(d.bits, d.w, d.h, size_t(d.w) * 4, &look) == Screen::Start,
                      "with the card on it, the start screen is still the start screen");
            }
            d.free();
        }
    }
    {   // Off the middle: not VODKA's.
        Dib d;
        d.make(1920, 1080);
        const RECT all{0, 0, 1920, 1080};
        HBRUSH b = CreateSolidBrush(RGB(32, 32, 44));
        FillRect(d.dc, &all, b);
        DeleteObject(b);
        fake_card(d.dc, 1920, 1080, 50, 60);
        GdiFlush();
        Card c;
        check(!find_card(d.bits, d.w, d.h, size_t(d.w) * 4, &c), "a card 60 px off the middle: not taken");
        d.free();
    }
    {   // On artwork (the game's loading screen, its world): none.
        Dib d;
        d.make(1920, 1080);
        for (int i = 0; i < 24; ++i) {
            HBRUSH s = CreateSolidBrush(RGB(40 + i * 8, 200 - i * 6, 90 + i * 4));
            RECT r{1920 * i / 24, 0, 1920 * (i + 1) / 24, 1080};
            FillRect(d.dc, &r, s);
            DeleteObject(s);
        }
        fake_card(d.dc, 1920, 1080, 50);
        GdiFlush();
        Card c;
        check(!find_card(d.bits, d.w, d.h, size_t(d.w) * 4, &c), "on artwork: not taken");
        d.free();
    }
    {   // Drawn on the menu: as the game has it inside, the menu's picture
        // outside its rounded corners, at the same place.
        Dib game, menu;
        game.make(2560, 1440);
        menu.make(2560, 1440);
        const RECT all{0, 0, 2560, 1440};
        HBRUSH b = CreateSolidBrush(RGB(32, 32, 44));
        FillRect(game.dc, &all, b);
        DeleteObject(b);
        const RECT want = fake_card(game.dc, 2560, 1440, 64);
        HBRUSH m = CreateSolidBrush(RGB(90, 40, 60));
        FillRect(menu.dc, &all, m);
        DeleteObject(m);
        GdiFlush();
        Card c;
        check(find_card(game.bits, game.w, game.h, size_t(game.w) * 4, &c), "the card is found for the menu");
        keep_card(game.bits, game.w, game.h, c);
        const RECT r = draw_card(menu);
        check(r.left == c.x && r.top == c.y && r.right == c.x + c.w && r.bottom == c.y + c.h,
              "drawn in the menu where the game has it");
        const uint8_t purple[3] = {60, 40, 90};
        check(alike(menu.bits + (size_t(c.y) * 2560 + c.x) * 4, purple, 3), "its corner: the menu's picture");
        const int mx = c.x + c.w / 3, my = c.y + c.h / 2;
        check(alike(menu.bits + (size_t(my) * 2560 + mx) * 4, game.bits + (size_t(my) * 2560 + mx) * 4, 0),
              "inside: as the game shows it");
        check(orange_in(menu.bits, 2560, r) == orange_in(game.bits, 2560, want) && orange_in(menu.bits, 2560, r) > 0,
              "its bar as long as the game's");
        check(!keep_card(game.bits, game.w, game.h, c), "kept again as it was: it doesn't look different");
        fake_card(game.dc, 2560, 1440, 65);
        GdiFlush();
        check(keep_card(game.bits, game.w, game.h, c), "one percent on: it looks different");
        Card taller = c;
        taller.h += 26;
        check(keep_card(game.bits, game.w, game.h, taller), "another size: it looks different");
        drop_card();
        const RECT none = draw_card(menu);
        check(IsRectEmpty(&none), "dropped: nothing drawn");
        check(keep_card(game.bits, game.w, game.h, c), "after that, back: it looks different");
        drop_card();
        game.free();
        menu.free();
    }
}

// start_menu_test wait: which of VODKA's notices Start game waits for, and
// until when, over pictures at made-up times.
void test_wait()
{
    // The progress by its size, as VODKA lays it out: its heights in units
    // (checking; counts and bar; with a detail line; with a warning; both),
    // on the window's own size and from 720 lines stretched to it.
    const int heights[] = {54, 90, 110, 116, 136};
    for (const int h : {600, 720, 768, 1080, 1371, 1440, 2160}) {
        const double unit = std::max(0.64 * h / 720.0, 11.0 / 13.5), stretched = 11.0 / 13.5 * std::max(h, 720) / 720.0;
        bool all = true, others = false;
        for (const double u : {unit, stretched}) {
            for (const int uh : heights)
                all = all && is_progress(int(std::lround(400 * u)), int(std::lround(uh * u)), h);
            for (const int uw : {200, 330, 400, 460, 600})   // the limiter bar
                others = others || is_progress(int(std::lround(uw * u)), int(std::lround(38 * u)), h);
            for (const int uw : {600, 640, 734, 768})   // warnings, one line and two
                for (const int uh : {74, 94})
                    others = others || is_progress(int(std::lround(uw * u)), int(std::lround(uh * u)), h);
        }
        char what[160];
        std::snprintf(what, sizeof(what), "%d lines: every shader progress told, no limiter bar or warning taken for it", h);
        check(all && !others, what);
    }
    check(is_progress(512, 116, 1440) && is_progress(512, 141, 1440) && is_progress(512, 70, 1440) &&
              is_progress(512, 115, 1440),
          "the sizes the game's runs logged at 2560x1440: 512 x 70, 115, 116 and 141");

    // Its time, a picture every 250 ms.
    ProgressWait p;
    check(p.gone(50000) && !p.holds(50000), "never seen: nothing to wait for");
    uint64_t now = 100000;
    p.picture(now, true, true);
    check(p.holds(now), "seen: waited for");
    p.picture(now += 250, false, false);
    check(p.holds(now), "missing from one picture: still waited for");
    p.picture(now += 250, false, false);
    p.picture(now += 250, false, false);
    check(p.holds(now), "0.75 s without it: still waited for");
    p.picture(now += 250, false, false);
    check(p.gone(now) && !p.holds(now), "a second without it: gone");
    p.picture(now += 250, true, true);
    check(p.holds(now), "back: waited for again");
    p.picture(now += 7000, false, false);
    check(p.holds(now), "one picture without it after 7 s without pictures (the game minimised): not gone yet");
    p.picture(now += 250, false, false);
    check(!p.holds(now), "a second one: gone");
    p.picture(now += 250, true, true);
    bool held = true;
    for (int i = 0; i < 4 * 3600; ++i) {   // an hour, a pipeline ready every 100 s
        p.picture(now += 250, true, i % 400 == 0);
        held = held && p.holds(now);
    }
    check(held, "an hour of it, something ready every 100 s: waited for all along");
    const uint64_t still = p.moved;
    while (p.holds(now) && now < still + 400000)
        p.picture(now += 250, true, false);
    std::printf("    the same for %.2f s\n", double(now - still) / 1000.0);
    check(now - still >= 180000 && now - still <= 180250, "the same for 3 minutes: stuck, no longer waited for");
    p.picture(now += 250, true, true);
    check(p.holds(now), "it moves again: waited for again");
    p.picture(now += 250, false, false);
    p.picture(now += 250, false, false);
    p.picture(now += 600, false, false);
    p.picture(now += 400000, true, false);
    check(p.holds(now), "back much later: a new one, not one stuck since then");
}

// start_menu_test card <yes|no> <pictures>: VODKA's card found in pictures
// of the game (or none).
void test_card(int argc, wchar_t** argv)
{
    IWICImagingFactory* wic = nullptr;
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic));
    const bool want = std::wcscmp(argv[2], L"yes") == 0;
    for (int i = 3; i < argc; ++i) {
        std::vector<uint8_t> px;
        int w = 0, h = 0;
        if (!wic || !load_picture(wic, argv[i], &px, &w, &h)) {
            check(false, utf8(argv[i]).c_str());
            continue;
        }
        Card c;
        const bool found = find_card(px.data(), w, h, size_t(w) * 4, &c);
        char line[1024];
        std::snprintf(line, sizeof(line), "%s (%dx%d): %s %dx%d at %d,%d on %d,%d,%d", utf8(file_name(argv[i])).c_str(),
                      w, h, found ? "card" : "no card", c.w, c.h, c.x, c.y, c.bg[2], c.bg[1], c.bg[0]);
        check(found == want, line);
    }
    if (wic)
        wic->Release();
}

// start_menu_test cardlook <folder> <picture of the game with VODKA's card>
// <out.bmp> [loading]: the menu at the picture's size, Start game lit, with
// the card; loading: while Start game waits for it, as the player has the
// menu (its playthrough, Manage Mods' row, the port).
void test_card_look(const std::wstring& folder, const std::wstring& picture, const std::wstring& out, bool loading)
{
    g_folder = folder;
    IWICImagingFactory* wic = nullptr;
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic));
    std::vector<uint8_t> px;
    int w = 0, h = 0;
    const bool loaded = wic && load_picture(wic, picture, &px, &w, &h);
    if (wic)
        wic->Release();
    check(loaded, "the game's picture loads");
    Card c;
    if (!loaded || !find_card(px.data(), w, h, size_t(w) * 4, &c)) {
        check(false, "VODKA's card is in it");
        return;
    }
    keep_card(px.data(), w, h, c);
    Art a;
    check(art_init(a) && a.picture, "the picture loads");
    check(art_size(a, w, h), "the picture covers the window");
    if (loading) {
        g_port = L"VODKA 0.8.1";
        g_line = L"Playthrough 1  \u00b7  A Quiet Beginning  \u00b7  12%";
        draw_menu(a, View{Mode::Starting, 0, 3, rows_with(true, true)});
    } else {
        draw_menu(a, View{Mode::Menu, 0, 0});
    }
    const RECT r = draw_card(a.back);
    check(r.left == c.x && r.top == c.y && r.right == c.x + c.w && r.bottom == c.y + c.h,
          "the card is drawn where the game has it");
    check(alike(a.back.bits + (size_t(c.y) * w + c.x) * 4, a.base.bits + (size_t(c.y) * w + c.x) * 4, 2),
          "outside its rounded corner: the menu's picture");
    const int mx = c.x + c.w * 3 / 100, my = c.y + c.h / 2;
    check(alike(a.back.bits + (size_t(my) * w + mx) * 4, px.data() + (size_t(my) * w + mx) * 4, 0),
          "on its panel: as the game shows it");
    check(write_bmp(out, a.back.bits, a.back.w, a.back.h), utf8(file_name(out)).c_str());
    drop_card();
    art_free(a);
}

// Calls through this program's import entries, as vodka.exe's calls go.
SHORT keys_through_imports(int vk)
{
    return GetAsyncKeyState(vk);
}
HWND front_through_imports()
{
    return GetForegroundWindow();
}
DWORD pad_through_imports(DWORD i, XINPUT_STATE* s)
{
    return XInputGetState(i, s);
}

// A controller on slot 0 with B and Up held.
DWORD WINAPI fake_pad(DWORD index, XINPUT_STATE* state)
{
    if (index != 0)
        return ERROR_DEVICE_NOT_CONNECTED;
    *state = XINPUT_STATE{};
    state->dwPacketNumber = 7;
    state->Gamepad.wButtons = XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_DPAD_UP;
    return ERROR_SUCCESS;
}

// A controller on slot 0 whose buttons the test sets.
std::atomic<WORD> g_script_buttons{0};
std::atomic<DWORD> g_script_packet{1};
DWORD WINAPI scripted_pad(DWORD index, XINPUT_STATE* state)
{
    if (index != 0)
        return ERROR_DEVICE_NOT_CONNECTED;
    *state = XINPUT_STATE{};
    state->dwPacketNumber = g_script_packet.load();
    state->Gamepad.wButtons = g_script_buttons.load();
    return ERROR_SUCCESS;
}
void set_buttons(WORD b)
{
    g_script_buttons.store(b);
    g_script_packet.fetch_add(1);
}

std::atomic<KeyFn> g_other_was{nullptr};
SHORT WINAPI other_mod_key(int vk)
{
    const KeyFn was = g_other_was.load();
    return was ? was(vk) : SHORT(0);
}

void reset_holds()
{
    g_key_was.store(nullptr);
    g_front_was.store(nullptr);
    g_pad_was.store(nullptr);
    g_press_until.store(0);
}

void test_imports()
{
    HMODULE self = GetModuleHandleW(nullptr);
    find_user32();
    const auto keys = import_slots(self, "user32.dll", "GetAsyncKeyState", reinterpret_cast<void*>(g_key_real));
    const auto fronts = import_slots(self, "user32.dll", "GetForegroundWindow", reinterpret_cast<void*>(g_front_real));
    HMODULE xinput = GetModuleHandleW(L"xinput1_4.dll");
    void* const pad_real = xinput ? reinterpret_cast<void*>(GetProcAddress(xinput, "XInputGetState")) : nullptr;
    const auto pads = import_slots(self, "xinput1_4.dll", "XInputGetState", pad_real);
    check(keys.size() == 1 && *keys.front() == reinterpret_cast<void*>(g_key_real), "the GetAsyncKeyState entry is found");
    check(fronts.size() == 1 && *fronts.front() == reinterpret_cast<void*>(g_front_real),
          "the GetForegroundWindow entry is found");
    check(pads.size() == 1 && *pads.front() == pad_real, "the XInputGetState entry is found");
    check(import_slots(nullptr, "user32.dll", "GetAsyncKeyState", nullptr).empty(), "no module: no entries");
    if (keys.size() != 1 || fronts.size() != 1 || pads.size() != 1)
        return;

    const HWND real = real_front();
    reset_holds();
    check(hold_input(), "the entries point at the mod");
    check(*keys.front() == reinterpret_cast<void*>(&held_key) && *fronts.front() == reinterpret_cast<void*>(&held_front) &&
              *pads.front() == reinterpret_cast<void*>(&held_pad),
          "each holds the mod's function");
    g_pad_was.store(&fake_pad);   // a controller to hold
    XINPUT_STATE st{};
    check(keys_through_imports(VK_RETURN) == 0 && keys_through_imports('A') == 0, "held: no key reads down");
    const HWND held = front_through_imports();
    DWORD pid = 0;
    GetWindowThreadProcessId(held, &pid);
    check(held && pid != GetCurrentProcessId(), "held: another program's window is in front");
    check(pad_through_imports(0, &st) == ERROR_SUCCESS && st.Gamepad.wButtons == 0, "held: the controller is at rest");
    const DWORD held_packet = st.dwPacketNumber;
    check(pad_through_imports(1, &st) == ERROR_DEVICE_NOT_CONNECTED, "held: an empty slot stays empty");

    g_press_until.store(GetTickCount64() + 300);   // pressing with Enter
    check(keys_through_imports(VK_RETURN) < 0, "pressing: Enter reads down");
    check(keys_through_imports(VK_SHIFT) == 0 && keys_through_imports(VK_LBUTTON) == 0, "pressing: nothing else");
    check(front_through_imports() == real, "pressing: the real window in front");
    check(pad_through_imports(0, &st) == ERROR_SUCCESS && st.Gamepad.wButtons == 0, "pressing Enter: no A");
    Sleep(350);
    check(keys_through_imports(VK_RETURN) == 0 && pad_through_imports(0, &st) == ERROR_SUCCESS &&
              st.Gamepad.wButtons == 0 && st.dwPacketNumber == held_packet && front_through_imports() == held,
          "after the press: held again");

    // Another mod points an entry elsewhere after this one: it stays, passing through.
    g_other_was.store(reinterpret_cast<KeyFn>(*keys.front()));
    set_slot(keys.front(), reinterpret_cast<void*>(&other_mod_key));
    check(keys_through_imports(VK_RETURN) == 0, "held through another mod's entry");
    check_slots();
    let_go_input();
    check(*keys.front() == reinterpret_cast<void*>(&other_mod_key), "the other mod's entry stays");
    check(*fronts.front() == reinterpret_cast<void*>(g_front_real) && *pads.front() == pad_real,
          "the other entries are put back");
    check(front_through_imports() == real_front(), "let go: the real window in front");
    check(held_pad(0, &st) == ERROR_SUCCESS && st.Gamepad.wButtons == (XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_DPAD_UP),
          "let go: left in another mod's chain, the mod's function passes the controller through");
    keys_through_imports(VK_RETURN);   // through the other mod and the mod's function to user32: no loop
    check(true, "passing through answers");
    set_slot(keys.front(), reinterpret_cast<void*>(g_key_real));
    reset_holds();
    check(hold_input(), "held again");
    let_go_input();
    check(*keys.front() == reinterpret_cast<void*>(g_key_real), "and put back");
}

// The whole menu over a stand-in game window: black, then the start screen
// (navy, white prompts), which turns to loading artwork when Enter reads down
// through this program's GetAsyncKeyState entry; or it closes on WM_CLOSE.
struct FakeGame {
    HWND wnd = nullptr;
    int phase = 0;   // 0 black, 1 the start screen, 2 loading
    uint64_t born = 0;
    bool closed = false;
    int fronts_ours = 0;   // GetForegroundWindow answers naming this program, while the menu was up
    bool resized = false;  // moved and made bigger at 0.5 s, as the game going full screen
    uint64_t card_from = 0, card_until = 0;   // VODKA's card at the top between these ages (ms); never if 0
    uint64_t gap_from = 0, gap_until = 0;     // but not between these
    int card_still = -1;        // its bar stands at this percent; -1: it grows
    bool card_other = false;    // a warning of VODKA's in its place
    uint64_t dark_from = 0, dark_until = 0;   // the whole picture black between these ages, as on a locked PC
    bool dark_drawn = false;
    uint64_t loaded_at = 0;     // the age at which Enter or A reached it
    bool card_drawn = false;
    RECT card_at{};
    uint64_t start_at = 1500;   // the start screen at this age (ms)
    std::wstring saves_dir;     // the game's save folder, if the test has one: its story saves
    std::vector<std::wstring> saves_at_start, saves_at_load;   // when the start screen came, when it loaded
} g_fake;

bool fake_card_now(uint64_t age)
{
    return g_fake.card_until && age >= g_fake.card_from && age < g_fake.card_until &&
           !(age >= g_fake.gap_from && age < g_fake.gap_until);
}

bool fake_dark_now(uint64_t age)
{
    return age >= g_fake.dark_from && age < g_fake.dark_until;
}

void fake_draw(HWND hwnd, HDC dc)
{
    RECT rc;
    GetClientRect(hwnd, &rc);
    const uint64_t age = GetTickCount64() - g_fake.born;
    if (fake_dark_now(age)) {
        FillRect(dc, &rc, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        return;
    }
    HBRUSH b = CreateSolidBrush(g_fake.phase == 0 ? RGB(0, 0, 0) : RGB(34, 34, 46));
    FillRect(dc, &rc, b);
    DeleteObject(b);
    if (g_fake.phase == 2) {   // artwork: stripes in the middle
        for (int i = 0; i < 12; ++i) {
            HBRUSH s = CreateSolidBrush(RGB(40 + i * 17, 200 - i * 12, 90 + i * 9));
            RECT r{rc.right * i / 12, rc.bottom / 8, rc.right * (i + 1) / 12, rc.bottom * 7 / 8};
            FillRect(dc, &r, s);
            DeleteObject(s);
        }
    }
    if (g_fake.phase == 1)
        fake_prompts(dc, rc.right, rc.bottom);
    if (fake_card_now(age) && g_fake.card_other)
        g_fake.card_at = fake_other(dc, rc.right, rc.bottom, 640, 94);
    else if (fake_card_now(age))
        g_fake.card_at = fake_card(dc, rc.right, rc.bottom,
                                   g_fake.card_still >= 0 ? g_fake.card_still
                                                          : int(std::min<uint64_t>(99, (age - g_fake.card_from) / 50)));
}

// Drawn aside, then put on the window in one piece, as a game shows whole
// pictures: drawn there step by step, a picture taken meanwhile could catch its
// card without its text, and count as the progress having moved.
void fake_paint(HWND hwnd, HDC dc)
{
    RECT rc;
    GetClientRect(hwnd, &rc);
    HDC aside = CreateCompatibleDC(dc);
    HBITMAP picture = CreateCompatibleBitmap(dc, std::max(1L, rc.right), std::max(1L, rc.bottom));
    HGDIOBJ was = SelectObject(aside, picture);
    fake_draw(hwnd, aside);
    BitBlt(dc, 0, 0, rc.right, rc.bottom, aside, 0, 0, SRCCOPY);
    SelectObject(aside, was);
    DeleteObject(picture);
    DeleteDC(aside);
}

LRESULT CALLBACK fake_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_TIMER: {
        const uint64_t age = GetTickCount64() - g_fake.born;
        if (!g_fake.resized && age >= 500) {
            RECT wr{};
            GetWindowRect(hwnd, &wr);
            SetWindowPos(hwnd, nullptr, wr.left - 40, wr.top - 40, 1366, 768, SWP_NOZORDER | SWP_NOACTIVATE);
            g_fake.resized = true;
            std::printf("    stand-in game: 1366x768, 40 px up and left, at %.2f s (as the game going full screen)\n",
                        age / 1000.0);
        }
        int phase = g_fake.phase;
        if (phase == 0 && age >= g_fake.start_at)
            phase = 1;
        XINPUT_STATE st{};
        if (phase == 1 && (keys_through_imports(VK_RETURN) < 0 ||
                           (pad_through_imports(0, &st) == ERROR_SUCCESS && (st.Gamepad.wButtons & XINPUT_GAMEPAD_A))))
            phase = 2;
        if (g_holding.load()) {
            DWORD pid = 0;
            GetWindowThreadProcessId(front_through_imports(), &pid);
            if (pid == GetCurrentProcessId() && !pressing())
                ++g_fake.fronts_ours;
        }
        const bool card_now = fake_card_now(age), dark_now = fake_dark_now(age);
        if (card_now || card_now != g_fake.card_drawn || dark_now != g_fake.dark_drawn) {   // its bar grows; drawn away when it ends
            g_fake.card_drawn = card_now;
            g_fake.dark_drawn = dark_now;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        if (phase != g_fake.phase) {
            if (phase == 2)
                g_fake.loaded_at = age;
            if (!g_fake.saves_dir.empty())
                (phase == 1 ? g_fake.saves_at_start : g_fake.saves_at_load) = story_saves_in(g_fake.saves_dir);
            g_fake.phase = phase;
            std::printf("    stand-in game: %s at %.2f s\n", phase == 1 ? "the start screen" : "loading", age / 1000.0);
            InvalidateRect(hwnd, nullptr, TRUE);
        }
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        fake_paint(hwnd, dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;   // WM_PAINT covers it all
    case WM_PRINTCLIENT:
        fake_draw(hwnd, reinterpret_cast<HDC>(wp));
        return 0;
    case WM_CLOSE:
        g_fake.closed = true;
        std::printf("    stand-in game: closed\n");
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        g_fake.wnd = nullptr;
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

DWORD WINAPI fake_game_thread(void* where)
{
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = &fake_proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"sgaWindowClass";
    RegisterClassExW(&wc);
    g_fake.born = GetTickCount64();
    const POINT* at = static_cast<const POINT*>(where);
    g_fake.wnd = CreateWindowExW(WS_EX_NOACTIVATE, L"sgaWindowClass", L"stand-in game", WS_POPUP, at->x, at->y, 1280, 720,
                                 nullptr, nullptr, wc.hInstance, nullptr);
    test_cloak(g_fake.wnd);
    ShowWindow(g_fake.wnd, SW_SHOWNA);
    SetTimer(g_fake.wnd, 1, 30, nullptr);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}

HWND wait_for_menu(uint64_t ms)
{
    const uint64_t until = GetTickCount64() + ms;
    while (GetTickCount64() < until) {
        for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, kWindowClass, nullptr)) != nullptr;) {
            DWORD pid = 0;   // this program's own: other tests may run at the same time
            GetWindowThreadProcessId(w, &pid);
            if (pid == GetCurrentProcessId())
                return w;
        }
        Sleep(20);
    }
    return nullptr;
}

void post_key(HWND w, WPARAM vk)
{
    PostMessageW(w, WM_KEYDOWN, vk, 1);
    PostMessageW(w, WM_KEYUP, vk, LPARAM(1) | (LPARAM(3) << 30));
}

// The menu's picture on its window (PrintWindow) against the picture it last
// drew: the whole window at the game's new size, with no part of an older one.
void check_whole_picture(HWND w)
{
    RECT rc{};
    GetClientRect(w, &rc);
    RECT game{};
    GetClientRect(g_fake.wnd, &game);
    check(rc.right == game.right && rc.bottom == game.bottom && g_ui.art.back.w == rc.right &&
              g_ui.art.back.h == rc.bottom,
          "after the game's window changed size, the menu and its picture have its size");
    Dib shot;
    if (!shot.make(rc.right, rc.bottom) || !PrintWindow(w, shot.dc, PW_CLIENTONLY | PW_RENDERFULLCONTENT)) {
        check(false, "the menu's window can be pictured");
        return;
    }
    GdiFlush();
    int samples = 0, off = 0;
    for (int y = 3; y < rc.bottom; y += 9) {
        for (int x = 3; x < rc.right; x += 9) {
            const uint8_t* a = shot.bits + (size_t(y) * shot.w + x) * 4;
            const uint8_t* b = g_ui.art.back.bits + (size_t(y) * g_ui.art.back.w + x) * 4;
            ++samples;
            if (std::abs(a[0] - b[0]) > 3 || std::abs(a[1] - b[1]) > 3 || std::abs(a[2] - b[2]) > 3)
                ++off;
        }
    }
    std::printf("    the menu's window against its picture: %d of %d samples differ\n", off, samples);
    check(off * 100 < samples, "the menu's window shows its whole picture at the new size (no seam)");
}

void post_mouse(HWND w, UINT msg, POINT p)
{
    PostMessageW(w, msg, msg == WM_LBUTTONDOWN ? MK_LBUTTON : 0, MAKELPARAM(p.x, p.y));
}

// The middle of a row's text, in the menu window.
POINT row_point(int row)
{
    const Layout l = layout_for(g_ui.art, g_ui.art.base.h, g_ui.rows);
    return POINT{l.left + l.label_w / 3, l.center[row]};
}

DWORD WINAPI run_thread(void*)
{
    return DWORD(run());
}

// start_menu_test flow <folder with background.jpg> start|quit [x y]
// For a dry run of the game test's driver: the stand-in game and the menu,
// logging to a file as the mod does, and nothing driven. Ends when the
// stand-in game is closed (Quit), or 40 s after the menu has stepped aside,
// or after 120 s.
bool use_test_copy();

void test_stage(const std::wstring& folder, const std::wstring& log)
{
    g_folder = folder;
    g_any_front = true;
    g_test_cloak = true;
    reset_holds();
    // From a test copy with Manage Mods' build beside this program, it is
    // loaded first, as VISE loads it: a dry run against the real page.
    const std::wstring mm_file = folder_of(module_path(nullptr)) + L"\\plugins\\ManageMods.asi";
    if (GetFileAttributesW(mm_file.c_str()) != INVALID_FILE_ATTRIBUTES && use_test_copy())
        std::printf("stage: Manage Mods' build %s\n", LoadLibraryW(mm_file.c_str()) ? "loaded" : "didn't load");
    g_log = _wfsopen(log.c_str(), L"w", _SH_DENYWR);
    POINT at{100, 100};
    HANDLE game = CreateThread(nullptr, 0, &fake_game_thread, &at, 0, nullptr);
    HANDLE menu = CreateThread(nullptr, 0, &run_thread, nullptr, 0, nullptr);
    const uint64_t until = GetTickCount64() + 120000;
    uint64_t gone_at = 0;
    while (GetTickCount64() < until && !g_fake.closed) {
        if (!gone_at && WaitForSingleObject(menu, 0) == WAIT_OBJECT_0)
            gone_at = GetTickCount64();
        if (gone_at && GetTickCount64() - gone_at > 40000)
            break;
        Sleep(50);
    }
    std::printf("stage: %s\n", g_fake.closed ? "the stand-in game was closed" : "over");
    if (g_fake.wnd && !g_fake.closed)
        PostMessageW(g_fake.wnd, WM_CLOSE, 0, 0);
    WaitForSingleObject(game, 5000);
    WaitForSingleObject(menu, 5000);
    if (g_log)
        std::fclose(g_log);
}

void test_mods_flow(const std::wstring& folder, const std::wstring& which, POINT at);
void test_mods_real(const std::wstring& folder, POINT at);

template <typename F>
bool wait_until(F done, uint64_t ms);

// start_menu_test flow <folder> wait...: Start game while VODKA's shader
// progress is up at the stand-in game's top, from 0.3 s to 7 s.
//   wait        "Loading" and no A while the progress is up; A once it has gone.
//   wait-blink  it is out of the picture for 0.6 s meanwhile: no A then.
//   wait-back   Esc meanwhile: the menu, and no A once the progress has
//               gone; Start game again starts at once.
//   wait-quit   Alt+F4 meanwhile closes the game, not started.
//   wait-stuck  the progress never changes: A after the limit (here 4 s).
//   wait-other  a warning of VODKA's in its place: not waited for.
//   wait-dark   the picture is black for 2.5 s meanwhile (a locked PC): the
//               menu stays and waits on.
//   wait-lost   the game's picture can't be taken for 11.5 s meanwhile, with
//               nobody at the game (a locked PC): the menu waits on.
//   wait-fails  the same with the game in front: the menu steps aside after
//               10 s.
//   wait-late   no start screen for longer than the limit (here 2 s), the
//               progress up: the menu stays.
//   wait-none   the same without the progress: the menu steps aside.
//   wait-race   no progress, Esc 0 to 16 ms after Enter, again and again:
//               the menu is back and the game not started, or the game
//               starts and the menu says so; never the one with the other.
BOOL WINAPI no_picture(HWND, HDC, UINT)
{
    SetLastError(ERROR_ACCESS_DENIED);
    return FALSE;
}

void test_wait_flow(const std::wstring& folder, const std::wstring& which, POINT at)
{
    g_folder = folder;
    g_any_front = true;
    reset_holds();
    const bool back = which == L"wait-back", quit = which == L"wait-quit",
               stuck = which == L"wait-stuck", other = which == L"wait-other", late = which == L"wait-late",
               none = which == L"wait-none", lost = which == L"wait-lost", fails = which == L"wait-fails";
    g_fake.card_from = 300;
    g_fake.card_until = none ? 0 : 7000;
    if (which == L"wait-blink") {
        g_fake.gap_from = 4000;
        g_fake.gap_until = 4600;
    } else if (which == L"wait-dark") {
        g_fake.dark_from = 3500;
        g_fake.dark_until = 6000;
        g_fake.card_until = 8000;
    } else if (lost || fails) {
        g_fake.card_until = lost ? 17000 : 30000;
    } else if (stuck) {
        g_fake.card_still = 40;
        g_fake.card_until = 30000;
        g_progress_stuck_ms = 4000;
    } else if (other) {
        g_fake.card_other = true;
        g_fake.card_until = 30000;
    } else if (late || none) {
        g_fake.start_at = late ? 6000 : 60000;
        g_no_start_ms = 2000;
    }
    HANDLE game = CreateThread(nullptr, 0, &fake_game_thread, &at, 0, nullptr);
    HANDLE menu = CreateThread(nullptr, 0, &run_thread, nullptr, 0, nullptr);
    const HWND w = wait_for_menu(8000);
    check(w != nullptr, "the menu comes up over the game's window");
    if (!w)
        return;
    auto age = [] { return GetTickCount64() - g_fake.born; };
    auto until_age = [&](uint64_t ms) {
        while (age() < ms)
            Sleep(10);
    };
    auto waiting = [&] {   // Start game asked for, nothing pressed, the menu there
        return IsWindow(w) && g_ui.mode == Mode::Starting && g_start.load() == kAsked && g_fake.phase != 2;
    };
    char what[200];
    if (!none)
        check(wait_until([&] { return !IsRectEmpty(&g_ui.card) && g_fake.resized; }, 4000), "VODKA's notice is in the menu");
    if (late || none)
        until_age(1200);
    else
        check(wait_until([] { return g_seen_start.load(); }, 5000), "(the start screen is up)");
    post_key(w, VK_RETURN);
    const uint64_t asked = age();
    if (other) {
        check(wait_until([] { return g_fake.phase == 2; }, 3000) && !IsRectEmpty(&g_fake.card_at),
              "a warning in the progress's place isn't waited for: the game starts");
        check(g_fake.loaded_at - asked < 1500, "at once");
    } else if (none) {
        check(wait_until([&] { return !IsWindow(w); }, 6000), "no start screen and no progress: the menu steps aside");
        check(age() - asked >= 1900, "after the limit");
        check(g_fake.phase == 0 && !g_holding.load(), "nothing pressed; the game's input is let go");
    } else {
        check(wait_until(waiting, 1000), "Enter: Start game, loading");
        if (stuck) {
            until_age(4000);
            check(waiting(), "the progress up: it waits");
            check(wait_until([] { return g_fake.phase == 2; }, 4000), "the progress the same for the limit: the game starts");
            std::snprintf(what, sizeof(what), "4 s after it last changed, with it still up (%.2f s)", g_fake.loaded_at / 1000.0);
            check(g_fake.loaded_at >= 4500 && g_fake.loaded_at <= 6500 && fake_card_now(age()), what);
        } else {
            until_age(3400);
            check(waiting() && !IsRectEmpty(&g_ui.card), "the progress up: it waits, the card in the menu");
            post_key(w, VK_DOWN);
            post_key(w, VK_RETURN);
            Sleep(150);
            check(waiting() && g_ui.selected == 0, "Down and Enter do nothing meanwhile");
        }
        if (which == L"wait-blink") {
            until_age(4550);
            check(waiting(), "the progress out of the picture for 0.55 s: it still waits");
        }
        if (which == L"wait-dark") {
            until_age(5900);
            check(waiting(), "the picture black for 2.4 s: the menu is still there and waits");
        }
        if (lost || fails) {
            const auto slots = import_slots(GetModuleHandleW(nullptr), "user32.dll", "PrintWindow", nullptr);
            check(slots.size() == 1, "(the program's entry for PrintWindow)");
            void* const was = slots.empty() ? nullptr : *slots[0];
            const uint64_t from = age();
            g_any_front = fails;
            if (was)
                set_slot(slots[0], reinterpret_cast<void*>(&no_picture));
            if (fails) {
                check(wait_until([&] { return !IsWindow(w); }, 14000), "no picture of the game in front: the menu steps aside");
                std::snprintf(what, sizeof(what), "after 10 s (%.2f s)", (age() - from) / 1000.0);
                check(age() - from >= 9900 && age() - from <= 11500, what);
                check(g_fake.phase == 1 && !g_holding.load(), "nothing pressed; the game's input is let go");
            } else {
                until_age(from + 11500);
                check(waiting(), "no picture for 11.5 s, nobody at the game: the menu is still there and waits");
            }
            if (was)
                set_slot(slots[0], was);
            if (lost) {
                Sleep(600);
                g_any_front = true;
                Sleep(300);
                check(waiting() && !IsRectEmpty(&g_ui.card), "somebody is back: it waits on, the card in the menu");
            }
        }
        if (late) {
            until_age(5800);
            check(waiting() && g_fake.phase == 0, "no start screen for 4 s, twice the limit, the progress up: it waits");
        }
        if (quit) {
            PostMessageW(w, WM_SYSKEYDOWN, VK_F4, 1 | (1 << 29));
            check(wait_until([] { return g_fake.closed; }, 3000), "Alt+F4: the game closes");
            check(g_fake.phase == 1 && g_start.load() == kNotAsked, "it wasn't started");
        }
        if (back) {
            post_key(w, VK_ESCAPE);
            check(wait_until([] { return g_ui.mode == Mode::Menu; }, 1000) && g_ui.selected == 0 &&
                      g_start.load() == kNotAsked,
                  "Esc: the menu again, Start game lit");
            post_key(w, VK_DOWN);
            check(wait_until([] { return g_ui.selected == 1; }, 1000), "Down moves again");
            post_key(w, VK_UP);
            check(wait_until([] { return g_ui.selected == 0; }, 1000), "Up: Start game");
        }
        if (back) {
            until_age(g_fake.card_until + 2500);
            check(IsWindow(w) && g_ui.mode == Mode::Menu && g_fake.phase == 1 && IsRectEmpty(&g_ui.card),
                  "the progress has gone: nothing is pressed for the game by itself");
            post_key(w, VK_RETURN);
            const uint64_t again = age();
            check(wait_until([] { return g_fake.phase == 2; }, 4000) && g_fake.loaded_at - again < 1000,
                  "Start game again: the game starts at once");
        }
        if (!stuck && !quit && !back && !fails) {
            until_age(g_fake.card_until - 100);
            check(waiting(), "as long as the progress is up: nothing pressed");
            check(wait_until([] { return g_fake.phase == 2; }, 6000), "the progress has gone: the game starts");
            std::snprintf(what, sizeof(what), "a second after it, not much later (%.2f s)",
                          (double(g_fake.loaded_at) - double(g_fake.card_until)) / 1000.0);
            check(g_fake.loaded_at >= g_fake.card_until + 700 && g_fake.loaded_at <= g_fake.card_until + 2500, what);
        }
    }
    check(wait_until([&] { return !IsWindow(w); }, 8000), "the menu has gone");
    check(!g_holding.load(), "the game's input is let go");
    if (g_fake.wnd)
        PostMessageW(g_fake.wnd, WM_CLOSE, 0, 0);
    check(WaitForSingleObject(menu, 8000) == WAIT_OBJECT_0, "the menu's thread has ended");
    check(WaitForSingleObject(game, 3000) == WAIT_OBJECT_0, "the stand-in game's thread has ended");
    CloseHandle(menu);
    CloseHandle(game);
}

void test_wait_race(const std::wstring& folder, POINT at)
{
    g_folder = folder;
    g_any_front = true;
    reset_holds();
    HANDLE game = CreateThread(nullptr, 0, &fake_game_thread, &at, 0, nullptr);
    HANDLE menu = CreateThread(nullptr, 0, &run_thread, nullptr, 0, nullptr);
    const HWND w = wait_for_menu(8000);
    check(w != nullptr && wait_until([] { return g_seen_start.load(); }, 5000), "(the menu and the start screen are up)");
    if (!w)
        return;
    int back = 0, tries = 0;
    bool wrong = false, started = false;
    for (int round = 0; round < 40 && !started && !wrong; ++round) {
        ++tries;
        post_key(w, VK_RETURN);
        Sleep(DWORD((round * 7 + GetCurrentProcessId() / 4) % 17));   // the first picture after Enter takes some 10 ms
        post_key(w, VK_ESCAPE);
        Sleep(120);
        const bool menu_back = g_ui.mode == Mode::Menu;
        if (menu_back) {
            ++back;
            Sleep(200);   // a press would have reached the stand-in game by now (it looks every 30 ms)
            wrong = g_fake.phase != 1 || g_ui.mode != Mode::Menu;
        } else {
            started = wait_until([] { return g_fake.phase == 2; }, 3000);
            wrong = !started;
        }
    }
    std::printf("    %d tries: Esc in time %d, the game started %d\n", tries, back, started ? 1 : 0);
    check(!wrong, "each time either the menu again or the game started, never both");
    check(started, "in the end the game started");
    check(wait_until([&] { return !IsWindow(w); }, 8000) && !g_holding.load(), "the menu has gone, the game's input let go");
    if (g_fake.wnd)
        PostMessageW(g_fake.wnd, WM_CLOSE, 0, 0);
    check(WaitForSingleObject(menu, 8000) == WAIT_OBJECT_0 && WaitForSingleObject(game, 3000) == WAIT_OBJECT_0,
          "both threads have ended");
    CloseHandle(menu);
    CloseHandle(game);
}

void test_flow(const std::wstring& folder, const std::wstring& which, POINT at)
{
    if (which == L"wait-race") {
        test_wait_race(folder, at);
        return;
    }
    if (which.compare(0, 4, L"wait") == 0) {
        test_wait_flow(folder, which, at);
        return;
    }
    if (which.compare(0, 4, L"mods") == 0) {
        test_mods_flow(folder, which, at);
        return;
    }
    g_folder = folder;
    g_any_front = true;
    reset_holds();
    if (which == L"card") {   // VODKA's card at the stand-in game's top from 0.3 s to 7 s
        g_fake.card_from = 300;
        g_fake.card_until = 7000;
    }
    HANDLE game = CreateThread(nullptr, 0, &fake_game_thread, &at, 0, nullptr);
    HANDLE menu = CreateThread(nullptr, 0, &run_thread, nullptr, 0, nullptr);
    const HWND w = wait_for_menu(8000);
    check(w != nullptr, "the menu comes up over the game's window");
    if (!w)
        return;
    // Nothing pressed until the game's window has changed size and the menu
    // has followed: only the change itself may redraw it.
    for (int i = 0; i < 100 && !g_fake.resized; ++i)
        Sleep(10);
    Sleep(400);
    check_whole_picture(w);
    check(keys_through_imports(VK_RETURN) == 0, "while the menu is up the game reads no keys");
    check(g_ui.rows.n == 3 && g_ui.rows.kind[1] == kRowSettings && g_ui.rows.kind[2] == kRowQuit,
          "the rows: Start game, Settings, Quit");
    post_key(w, VK_DOWN);
    Sleep(120);
    check(g_ui.selected == 1, "Down: Settings");
    post_key(w, VK_UP);
    Sleep(120);
    check(g_ui.selected == 0, "Up: Start game");
    post_key(w, VK_UP);
    Sleep(120);
    check(g_ui.selected == 0, "Up again: still Start game");
    post_key(w, 'S');
    Sleep(120);
    check(g_ui.selected == 1, "S: Settings");
    post_key(w, 'W');
    Sleep(120);
    check(g_ui.selected == 0, "W: Start game");
    if (which == L"click" || which == L"pad") {
        if (which == L"click") {
            post_mouse(w, WM_MOUSEMOVE, row_point(2));
            Sleep(120);
            check(g_ui.selected == 2, "the pointer on Quit: Quit");
            post_mouse(w, WM_MOUSEMOVE, row_point(0));
            Sleep(120);
            check(g_ui.selected == 0, "the pointer on Start game: Start game");
            post_mouse(w, WM_MOUSEMOVE, POINT{g_ui.art.base.w - 50, 60});
            Sleep(120);
            check(g_ui.selected == 0, "the pointer away from the rows: no change");
            post_mouse(w, WM_LBUTTONDOWN, row_point(1));
            post_mouse(w, WM_LBUTTONUP, row_point(1));
            Sleep(200);
            check(g_ui.mode == Mode::Menu && g_ui.selected == 1 && !g_fake.closed,
                  "a click on Settings: Settings lit, nothing else (nothing there yet)");
            post_mouse(w, WM_LBUTTONDOWN, row_point(2));
            post_mouse(w, WM_LBUTTONUP, row_point(2));
        } else {
            // A controller does nothing in the menu (1.6.0), and doesn't reach the start screen behind it.
            check(wait_until([] { return g_seen_start.load(); }, 5000), "(the start screen is up)");
            g_pad_was.store(&scripted_pad);
            for (const int b : {XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_START, XINPUT_GAMEPAD_B}) {
                set_buttons(WORD(b));
                Sleep(250);
                set_buttons(0);
                Sleep(80);
            }
            check(g_ui.mode == Mode::Menu && g_ui.selected == 0 && IsWindow(w), "a controller: nothing in the menu");
            check(g_fake.phase == 1 && !g_fake.closed, "nor in the game behind it");
            post_key(w, VK_RETURN);
            Sleep(120);
            check(g_ui.mode == Mode::Starting, "Enter: Start game");
            const uint64_t until = GetTickCount64() + 15000;
            while (GetTickCount64() < until && (IsWindow(w) || g_fake.phase != 2))
                Sleep(50);
            check(g_fake.phase == 2, "the stand-in game got Enter on its start screen");
            check(!IsWindow(w), "the menu has stepped aside");
            check(!g_holding.load(), "the game's input is let go");
            if (g_fake.wnd)
                PostMessageW(g_fake.wnd, WM_CLOSE, 0, 0);
        }
        if (which == L"click") {
            const uint64_t until = GetTickCount64() + 5000;
            while (GetTickCount64() < until && !g_fake.closed)
                Sleep(50);
            check(g_fake.closed, "a click on Quit closed the game's window");
        }
    } else if (which == L"card") {
        uint64_t until = GetTickCount64() + 4000;
        while (GetTickCount64() < until && IsRectEmpty(&g_ui.card))
            Sleep(20);
        Sleep(600);   // the game at its new size, and the card found there
        const RECT got = g_ui.card, want = g_fake.card_at;
        char what[200];
        std::snprintf(what, sizeof(what), "VODKA's card in the menu, where the game has it: %ld,%ld %ldx%ld (game %ld,%ld %ldx%ld)",
                      got.left, got.top, got.right - got.left, got.bottom - got.top, want.left, want.top,
                      want.right - want.left, want.bottom - want.top);
        check(!IsRectEmpty(&got) && std::abs(got.left - want.left) <= 1 && std::abs(got.top - want.top) <= 1 &&
                  std::abs(got.right - want.right) <= 1 && std::abs(got.bottom - want.bottom) <= 1,
              what);
        auto picture = [&](Dib& shot) {
            RECT rc{};
            GetClientRect(w, &rc);
            const bool ok = shot.make(rc.right, rc.bottom) && PrintWindow(w, shot.dc, PW_CLIENTONLY | PW_RENDERFULLCONTENT);
            GdiFlush();
            return ok;
        };
        Dib a, b;
        const bool pa = picture(a);
        Sleep(1000);
        const bool pb = picture(b);
        check(pa && pb, "the menu's window can be pictured");
        if (pa && pb && !IsRectEmpty(&got)) {
            const int px = got.left + (got.right - got.left) * 3 / 100, py = (got.top + got.bottom) / 2;
            const uint8_t* p = a.bits + (size_t(py) * a.w + px) * 4;
            const uint8_t panel[3] = {17, 15, 16};
            std::snprintf(what, sizeof(what), "the menu's window shows the card's panel (%d,%d,%d)", p[2], p[1], p[0]);
            check(alike(p, panel, 3), what);
            const int oa = orange_in(a.bits, a.w, got), ob = orange_in(b.bits, b.w, got);
            std::snprintf(what, sizeof(what), "the card's bar grows in the menu as in the game (%d, a second later %d orange pixels)",
                          oa, ob);
            check(oa > 0 && ob > oa, what);
        }
        until = g_fake.born + 7000 + 2500;
        while (GetTickCount64() < until && !IsRectEmpty(&g_ui.card))
            Sleep(20);
        check(IsRectEmpty(&g_ui.card), "gone from the menu soon after the game's");
        Sleep(300);
        Dib c;
        if (picture(c) && !IsRectEmpty(&got)) {
            const int px = got.left + (got.right - got.left) * 3 / 100, py = (got.top + got.bottom) / 2;
            check(alike(c.bits + (size_t(py) * c.w + px) * 4, g_ui.art.base.bits + (size_t(py) * g_ui.art.base.w + px) * 4, 3),
                  "where it was, the menu's picture again");
        }
        a.free();
        b.free();
        c.free();
        post_key(w, VK_RETURN);
        Sleep(120);
        check(g_ui.mode == Mode::Starting, "Enter: Start game, loading");
        until = GetTickCount64() + 15000;
        while (GetTickCount64() < until && (IsWindow(w) || g_fake.phase != 2))
            Sleep(50);
        check(g_fake.phase == 2, "the stand-in game got Enter on its start screen and is loading");
        check(!IsWindow(w), "the menu has stepped aside");
        check(!g_holding.load(), "the game's input is let go");
        if (g_fake.wnd)
            PostMessageW(g_fake.wnd, WM_CLOSE, 0, 0);
    } else if (which == L"start") {
        post_key(w, VK_RETURN);
        Sleep(120);
        check(g_ui.mode == Mode::Starting, "Enter: Start game, loading");
        post_key(w, VK_DOWN);
        Sleep(120);
        check(g_ui.selected == 0, "while loading, Down does nothing");
        const uint64_t until = GetTickCount64() + 15000;
        while (GetTickCount64() < until && (IsWindow(w) || g_fake.phase != 2))
            Sleep(50);
        check(g_fake.phase == 2, "the stand-in game got Enter on its start screen and is loading");
        check(!IsWindow(w), "the menu has stepped aside");
        check(!g_holding.load(), "the game's input is let go");
        check(g_fake.wnd && !g_fake.closed, "the game is still open");
        check(g_fake.fronts_ours == 0, "while the menu was up, the game never saw a window of its own in front");
        if (g_fake.wnd)
            PostMessageW(g_fake.wnd, WM_CLOSE, 0, 0);
    } else {
        post_key(w, VK_DOWN);
        Sleep(120);
        post_key(w, VK_RETURN);
        Sleep(200);
        check(g_ui.mode == Mode::Menu && g_ui.selected == 1 && !g_fake.closed,
              "Enter on Settings: nothing happens (nothing there yet)");
        post_key(w, VK_DOWN);
        Sleep(120);
        post_key(w, VK_RETURN);
        const uint64_t until = GetTickCount64() + 5000;
        while (GetTickCount64() < until && !g_fake.closed)
            Sleep(50);
        check(g_fake.closed, "Quit closed the game's window");
        check(g_fake.phase != 2, "the game didn't start");
        const uint64_t until2 = GetTickCount64() + 5000;
        while (GetTickCount64() < until2 && IsWindow(w))
            Sleep(50);
        check(!IsWindow(w), "the menu has gone with the game");
        check(!g_holding.load(), "the game's input is let go");
    }
    check(WaitForSingleObject(menu, 8000) == WAIT_OBJECT_0, "the menu's thread has ended");
    check(WaitForSingleObject(game, 3000) == WAIT_OBJECT_0, "the stand-in game's thread has ended");
    CloseHandle(menu);
    CloseHandle(game);
}

// What the stand-in Manage Mods was told (test\mm_standin.cpp's StandInLog).
struct StandInLog {
    int32_t api_version;
    int32_t opened, closed, draws, draw_w, draw_h;
    int32_t last_flags;
    void* last_window;
    int32_t key_downs, key_ups, last_key, last_mods, last_repeat, enter_downs, enter_ups;
    int32_t moves, last_x, last_y;
    int32_t button_downs, button_ups, last_button;
    int32_t wheel_notches, wheel_x, wheel_y;
    int32_t pad_calls, pad_held_calls, last_pad_buttons, last_lx, last_ly;
    int32_t buttons;   // what ManageModsStartButtons answers (1.7.0)
    int32_t aways;     // told that the menu's window lost the keyboard (1.7.0)
};

// The stand-in, loaded into this process as VISE loads Manage Mods.
StandInLog* load_standin()
{
    const std::wstring file = folder_of(module_path(nullptr)) + L"\\test\\standin\\ManageMods.asi";
    HMODULE m = LoadLibraryW(file.c_str());
    check(m != nullptr, "the stand-in Manage Mods loads (test\\standin\\ManageMods.asi)");
    return m ? reinterpret_cast<StandInLog*>(GetProcAddress(m, "g_standin")) : nullptr;
}

template <typename F>
bool wait_until(F done, uint64_t ms)
{
    const uint64_t until = GetTickCount64() + ms;
    while (GetTickCount64() < until) {
        if (done())
            return true;
        Sleep(10);
    }
    return done();
}

// The menu window's picture (PrintWindow) at x, y: its blue, green, red.
bool window_pixel(HWND w, int x, int y, uint8_t bgr[3])
{
    RECT rc{};
    GetClientRect(w, &rc);
    Dib shot;
    if (!shot.make(rc.right, rc.bottom) || !PrintWindow(w, shot.dc, PW_CLIENTONLY | PW_RENDERFULLCONTENT))
        return false;
    GdiFlush();
    const uint8_t* p = shot.bits + (size_t(y) * shot.w + x) * 4;
    std::memcpy(bgr, p, 3);
    return true;
}

void post_wheel(HWND w, int delta, POINT client)
{
    POINT s = client;
    ClientToScreen(w, &s);
    PostMessageW(w, WM_MOUSEWHEEL, MAKEWPARAM(0, WORD(SHORT(delta))), MAKELPARAM(s.x, s.y));
}

// start_menu_test flow <folder> mods|mods-old|mods-late: the Manage Mods row
// and page with the stand-in Manage Mods.
//   mods       the row (Start game still first and lit), the page opened by
//              a click and by Enter, everything the menu tells
//              it, closed back to the menu (O), Save & Restart (Q): the
//              game closed, the menu gone.
//   mods-old   a Manage Mods answering API 2: no row; Quit as before.
//   mods-late  Manage Mods loaded after the menu came up: the row comes,
//              Start game stays lit; Alt+F4 with the page open quits.
void test_mods_flow(const std::wstring& folder, const std::wstring& which, POINT at)
{
    if (which == L"mods-real") {
        test_mods_real(folder, at);
        return;
    }
    g_folder = folder;
    g_any_front = true;
    reset_holds();
    StandInLog* s = nullptr;
    if (which != L"mods-late") {
        s = load_standin();
        if (!s)
            return;
        if (which == L"mods-old")
            s->api_version = 2;
    }
    HANDLE game = CreateThread(nullptr, 0, &fake_game_thread, &at, 0, nullptr);
    HANDLE menu = CreateThread(nullptr, 0, &run_thread, nullptr, 0, nullptr);
    const HWND w = wait_for_menu(8000);
    check(w != nullptr, "the menu comes up over the game's window");
    if (!w)
        return;
    for (int i = 0; i < 100 && !g_fake.resized; ++i)
        Sleep(10);
    Sleep(400);
    check(g_ui.selected == 0, "Start game is the lit row when the menu comes");
    if (which == L"mods-old") {
        check(g_ui.rows.n == 3 && g_ui.rows.find(kRowMods) < 0 && g_ui.rows.kind[2] == kRowQuit,
              "Manage Mods with API 2: no Manage Mods row");
        post_key(w, VK_DOWN);
        post_key(w, VK_DOWN);
        Sleep(120);
        check(g_ui.selected == 2, "Down twice: Quit");
        post_key(w, VK_RETURN);
        check(wait_until([] { return g_fake.closed; }, 5000), "Quit closed the game's window");
        check(s->opened == 0, "the page was never opened");
    } else if (which == L"mods-late") {
        check(g_ui.rows.n == 3, "no Manage Mods yet: Start game, Settings and Quit");
        s = load_standin();
        if (!s)
            return;
        check(wait_until([] { return g_ui.rows.n == 4; }, 1000), "Manage Mods loaded: its row comes within a second");
        check(g_ui.selected == 0 && g_ui.rows.kind[2] == kRowMods && g_ui.rows.kind[3] == kRowQuit,
              "Start game still lit; Manage Mods between Settings and Quit");
        post_key(w, VK_DOWN);
        post_key(w, VK_DOWN);
        Sleep(120);
        check(g_ui.selected == 2, "Down twice: Manage Mods");
        post_key(w, VK_RETURN);
        check(wait_until([] { return g_ui.mode == Mode::Mods; }, 1000), "Enter: the page is open");
        SendMessageW(w, WM_CLOSE, 0, 0);   // as Alt+F4
        check(s->closed == 1, "Alt+F4 with the page open: the page is closed (nothing saved)");
        check(wait_until([] { return g_fake.closed; }, 5000), "Alt+F4 with the page open: the game closes");
    } else {
        check(g_ui.rows.n == 4 && g_ui.rows.kind[0] == kRowStart && g_ui.rows.kind[1] == kRowSettings &&
                  g_ui.rows.kind[2] == kRowMods && g_ui.rows.kind[3] == kRowQuit,
              "the rows: Start game, Settings, Mods, Quit");
        post_key(w, VK_DOWN);
        Sleep(120);
        check(g_ui.selected == 1, "Down: Settings");
        post_key(w, VK_RETURN);
        Sleep(200);
        check(g_ui.mode == Mode::Menu && g_ui.selected == 1 && s->opened == 0 && !g_fake.closed,
              "Enter on Settings: nothing happens (nothing there yet)");
        post_key(w, VK_DOWN);
        Sleep(120);
        check(g_ui.selected == 2, "Down: Manage Mods");
        post_key(w, VK_DOWN);
        Sleep(120);
        check(g_ui.selected == 3, "Down again: Quit");
        post_key(w, VK_DOWN);
        Sleep(120);
        check(g_ui.selected == 3, "Down once more: still Quit");
        post_key(w, VK_UP);
        Sleep(120);
        check(g_ui.selected == 2, "Up: Manage Mods");
        post_mouse(w, WM_MOUSEMOVE, row_point(3));
        Sleep(120);
        check(g_ui.selected == 3, "the pointer on Quit: Quit");
        post_mouse(w, WM_MOUSEMOVE, row_point(2));
        Sleep(120);
        check(g_ui.selected == 2, "the pointer on Manage Mods: Manage Mods");

        // The mouse: a click opens the page; the click that did isn't the page's. A controller tells it nothing.
        post_mouse(w, WM_LBUTTONDOWN, row_point(2));
        post_mouse(w, WM_LBUTTONUP, row_point(2));
        check(wait_until([] { return g_ui.mode == Mode::Mods; }, 1000), "a click on Manage Mods: the page is open");
        check(s->opened == 1 && s->last_flags == 0 && s->last_window == w,
              "opened once, flags 0 (the menu's look), with the menu's window");
        g_pad_was.store(&scripted_pad);
        set_buttons(XINPUT_GAMEPAD_B);
        Sleep(250);
        set_buttons(0);
        check(s->pad_calls == 0 && s->button_downs == 0 && s->button_ups == 0 && g_ui.mode == Mode::Mods,
              "neither that click nor a controller's buttons reach the page (1.6.0)");
        post_key(w, 'O');
        check(wait_until([] { return g_ui.mode == Mode::Menu; }, 1000), "O (the page closes): the menu again");
        check(s->closed == 1 && g_ui.selected == 2, "the page freed; Manage Mods still lit");
        Sleep(80);

        // The keyboard: Enter opens it; the Enter that did isn't the page's.
        post_key(w, VK_RETURN);
        check(wait_until([] { return g_ui.mode == Mode::Mods; }, 1000), "Enter on Manage Mods: the page is open again");
        Sleep(200);
        check(s->opened == 2 && s->enter_downs == 0 && s->enter_ups == 0,
              "the Enter that opened it reaches the page neither down nor up");
        check(keys_through_imports(VK_RETURN) == 0, "while the page is open the game reads no keys");
        check(s->draw_w == g_ui.art.back.w && s->draw_h == g_ui.art.back.h && s->draws >= 1,
              "the page drawn at the menu's size");
        uint8_t px[3] = {};
        RECT rc{};
        GetClientRect(w, &rc);
        check(window_pixel(w, rc.right / 2, rc.bottom / 2, px) && std::abs(px[0] - 60) <= 3 &&
                  std::abs(px[1] - 160) <= 3 && std::abs(px[2] - 20) <= 3,
              "the menu's window shows the page (its green box in the middle)");
        {
            const uint8_t* b = g_ui.art.base.bits + (size_t(rc.bottom / 8) * g_ui.art.base.w + rc.right / 8) * 4;
            check(window_pixel(w, rc.right / 8, rc.bottom / 8, px) && std::abs(px[0] - b[0]) <= 3 &&
                      std::abs(px[1] - b[1]) <= 3 && std::abs(px[2] - b[2]) <= 3,
                  "around the page, the menu's darkened picture (no rows drawn)");
        }
        const int keys_before = s->key_downs, ups_before = s->key_ups;
        post_key(w, VK_DOWN);
        check(wait_until([&] { return s->key_ups == ups_before + 1; }, 500) && s->key_downs == keys_before + 1 &&
                  s->last_key == VK_DOWN && s->last_repeat == 0,
              "Down: a key down and up for the page, not a repeat");
        PostMessageW(w, WM_KEYDOWN, VK_DOWN, LPARAM(1) | (LPARAM(1) << 30));
        check(wait_until([&] { return s->key_downs == keys_before + 2; }, 500) && s->last_repeat == 1,
              "Down held: told as a repeat");
        PostMessageW(w, WM_KEYUP, VK_DOWN, LPARAM(1) | (LPARAM(3) << 30));
        post_key(w, VK_RETURN);
        check(wait_until([&] { return s->enter_ups == 1; }, 500) && s->enter_downs == 1,
              "Enter pressed anew in the page: the page's");
        const int draws_before = s->draws;
        post_mouse(w, WM_MOUSEMOVE, POINT{300, 200});
        check(wait_until([&] { return s->last_x == 300 && s->last_y == 200; }, 500), "the pointer: told where");
        check(wait_until([&] { return s->draws > draws_before; }, 500), "a change: the page drawn anew");
        post_mouse(w, WM_LBUTTONDOWN, POINT{310, 210});
        post_mouse(w, WM_LBUTTONUP, POINT{310, 210});
        check(wait_until([&] { return s->button_ups == 1; }, 500) && s->button_downs == 1 && s->last_button == 0 &&
                  s->last_x == 310,
              "a click: down and up, the left button, where");
        PostMessageW(w, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(320, 220));
        PostMessageW(w, WM_RBUTTONUP, 0, MAKELPARAM(320, 220));
        check(wait_until([&] { return s->button_ups == 2; }, 500) && s->last_button == 1, "a right click: button 1");
        const auto more_buttons = [w] {
            PostMessageW(w, WM_MBUTTONDOWN, MK_MBUTTON, MAKELPARAM(330, 230));
            PostMessageW(w, WM_MBUTTONUP, 0, MAKELPARAM(330, 230));
            Sleep(80);
        };
        const auto side_button = [w](WORD which_one) {
            PostMessageW(w, WM_XBUTTONDOWN, MAKEWPARAM(which_one == XBUTTON1 ? MK_XBUTTON1 : MK_XBUTTON2, which_one),
                         MAKELPARAM(340, 240));
            PostMessageW(w, WM_XBUTTONUP, MAKEWPARAM(0, which_one), MAKELPARAM(340, 240));
            Sleep(80);
        };
        more_buttons();
        side_button(XBUTTON1);
        side_button(XBUTTON2);
        check(s->button_downs == 2 && s->last_button == 1 && g_ui.mode == Mode::Mods,
              "the mouse's other buttons: not told to a page that takes two (Manage Mods before 3.9.0) (1.7.0)");
        s->buttons = 5;
        more_buttons();
        check(s->button_downs == 3 && s->last_button == 2 && s->last_x == 330, "to one that takes five: the wheel's is button 2");
        side_button(XBUTTON1);
        check(s->button_downs == 4 && s->last_button == 3 && s->last_x == 340, "the side ones: button 3");
        side_button(XBUTTON2);
        check(s->button_downs == 5 && s->last_button == 4 && s->button_ups == 2, "and button 4");
        const int aways = s->aways;
        SendMessageW(w, WM_KILLFOCUS, 0, 0);
        check(s->aways == aways + 1 && g_ui.mode == Mode::Mods, "another window has the keyboard: told so (1.7.0)");
        post_wheel(w, 120, POINT{400, 300});
        check(wait_until([&] { return s->wheel_notches == 1; }, 500) && s->wheel_x == 400 && s->wheel_y == 300,
              "the wheel: a notch away from the user, where the pointer is");
        post_wheel(w, 60, POINT{400, 300});
        Sleep(100);
        check(s->wheel_notches == 1, "half a notch: not yet");
        post_wheel(w, 60, POINT{400, 300});
        check(wait_until([&] { return s->wheel_notches == 2; }, 500), "the other half: a notch");
        post_wheel(w, -240, POINT{400, 300});
        check(wait_until([&] { return s->wheel_notches == 0; }, 500), "two notches toward the user");
        post_key(w, 'O');
        check(wait_until([] { return g_ui.mode == Mode::Menu; }, 1000) && s->closed == 2 && g_ui.selected == 2,
              "O (the page closes): the menu again, Manage Mods lit");
        check(!g_fake.closed, "the game stays open");

        // Save & Restart: the menu closes the game.
        post_key(w, VK_RETURN);
        check(wait_until([] { return g_ui.mode == Mode::Mods; }, 1000), "Enter: the page once more");
        post_key(w, 'Q');
        check(wait_until([] { return g_fake.closed; }, 5000), "Q (Save & Restart): the menu closed the game's window");
        check(s->closed == 3, "the page freed before the game closed");
    }
    check(wait_until([&] { return !IsWindow(w); }, 5000), "the menu has gone with the game");
    check(!g_holding.load(), "the game's input is let go");
    check(WaitForSingleObject(menu, 8000) == WAIT_OBJECT_0, "the menu's thread has ended");
    check(WaitForSingleObject(game, 3000) == WAIT_OBJECT_0, "the stand-in game's thread has ended");
    CloseHandle(menu);
    CloseHandle(game);
}

// ------------------------------------- with Manage Mods' own build ----
//
// flow <folder> mods-real and mmdraw <folder> <out> run from a test copy of
// VODKA's folders that the run script makes: <copy>\vodka\target\release\
// holds this program and plugins\ManageMods.asi (Manage Mods' build), as
// vodka.exe and VISE's plugins sit; <copy>\vodka\apps\larp\Cargo.toml says
// version 0.8.1-copy, <copy>\vodka\.git\config that it came from a repository
// called other-port; <copy>\mods holds FixtureMod.dll (turned on) and a
// copy of Start Menu with its modsettings.ini; <copy>\data and <copy>\local
// are empty; <copy>\start-menu-test-copy.txt marks it. The test points
// Manage Mods there (LARP_MODS_DIR, LARP_DATA_DIR, LOCALAPPDATA) and gives
// its restart helper something harmless to start: AL_EXE, AL_ARGS and
// AL_LOG, the launcher's line, make it cmd writing a line into
// <copy>\al.log, once this program has ended.

std::wstring g_copy;   // the test copy's folder

bool use_test_copy()
{
    const std::wstring copy = folder_of(folder_of(folder_of(folder_of(module_path(nullptr)))));
    if (GetFileAttributesW((copy + L"\\start-menu-test-copy.txt").c_str()) == INVALID_FILE_ATTRIBUTES) {
        check(false, "this program runs from a test copy (<copy>\\vodka\\target\\release, start-menu-test-copy.txt)");
        return false;
    }
    g_copy = copy;
    wchar_t system[MAX_PATH] = {};
    GetSystemDirectoryW(system, MAX_PATH);
    SetEnvironmentVariableW(L"LARP_MODS_DIR", (copy + L"\\mods").c_str());
    SetEnvironmentVariableW(L"LARP_DATA_DIR", (copy + L"\\data").c_str());
    SetEnvironmentVariableW(L"LOCALAPPDATA", (copy + L"\\local").c_str());
    SetEnvironmentVariableW(L"AL_EXE", (std::wstring(system) + L"\\cmd.exe").c_str());
    SetEnvironmentVariableW(L"AL_ARGS", L"/d /c echo started again by the restart helper");
    SetEnvironmentVariableW(L"AL_LOG", (copy + L"\\al.log").c_str());
    std::printf("    the test copy: %s\n", utf8(copy).c_str());
    return true;
}

// A picture: BGRA, top down.
struct Shot {
    int w = 0, h = 0;
    std::vector<uint8_t> px;
    const uint8_t* at(int x, int y) const { return px.data() + (size_t(y) * w + x) * 4; }
};

// The menu window's picture (PrintWindow).
Shot window_shot(HWND w)
{
    Shot s;
    RECT rc{};
    GetClientRect(w, &rc);
    Dib d;
    if (rc.right <= 0 || rc.bottom <= 0 || !d.make(rc.right, rc.bottom) ||
        !PrintWindow(w, d.dc, PW_CLIENTONLY | PW_RENDERFULLCONTENT))
        return s;
    GdiFlush();
    s.w = rc.right;
    s.h = rc.bottom;
    s.px.assign(d.bits, d.bits + size_t(s.w) * s.h * 4);
    return s;
}

Shot bits_shot(const uint8_t* bits, int w, int h)
{
    Shot s;
    if (!bits || w <= 0 || h <= 0)
        return s;
    s.w = w;
    s.h = h;
    s.px.assign(bits, bits + size_t(w) * h * 4);
    return s;
}

// The pixels of a part of two pictures (x0..x1, y0..y1: shares of their
// size) that differ by more than 8 in a channel; -1: not comparable.
int shot_diff(const Shot& a, const Shot& b, double x0 = 0, double y0 = 0, double x1 = 1, double y1 = 1)
{
    if (a.px.empty() || a.w != b.w || a.h != b.h)
        return -1;
    int off = 0;
    for (int y = std::max(0, int(y0 * a.h)); y < std::min(a.h, int(y1 * a.h)); ++y)
        for (int x = std::max(0, int(x0 * a.w)); x < std::min(a.w, int(x1 * a.w)); ++x) {
            const uint8_t *p = a.at(x, y), *q = b.at(x, y);
            if (std::abs(p[0] - q[0]) > 8 || std::abs(p[1] - q[1]) > 8 || std::abs(p[2] - q[2]) > 8)
                ++off;
        }
    return off;
}

// Near-white pixels in a part of a picture (shares of its size).
int shot_whites(const Shot& s, double x0, double y0, double x1, double y1)
{
    int n = 0;
    if (s.px.empty())
        return n;
    for (int y = std::max(0, int(y0 * s.h)); y < std::min(s.h, int(y1 * s.h)); ++y)
        for (int x = std::max(0, int(x0 * s.w)); x < std::min(s.w, int(x1 * s.w)); ++x) {
            const uint8_t* p = s.at(x, y);
            if (p[0] > 200 && p[1] > 200 && p[2] > 200)
                ++n;
        }
    return n;
}

// start_menu_test flow <folder> mods-real (from the test copy): Manage Mods'
// own build in the menu.
//   - The row. Enter opens the page in the menu's look: its title at the top
//     left, the menu's picture around what it draws, the top middle left for
//     VODKA's card. Esc closes it at once, nothing changed: so the Enter that
//     opened it did nothing there (on a mod it shows its settings).
//   - A controller does nothing, in the menu (1.6.0) and on the page (Manage
//     Mods 3.8.0).
//   - The keyboard: the page as the first time; Down and Up; Space turns
//     FixtureMod off on the page, nothing saved; Esc asks first, Backspace
//     goes back; Cancel saves nothing; Ok saves (FixtureMod.dll.disabled);
//     Save & Restart saves (FixtureMod.dll again), starts Manage Mods'
//     restart helper (its restart.log), and the menu closes the game.
void test_mods_real(const std::wstring& folder, POINT at)
{
    g_folder = folder;
    g_any_front = true;
    reset_holds();
    if (!use_test_copy())
        return;
    const std::wstring on = g_copy + L"\\mods\\FixtureMod.dll", off = on + L".disabled";
    const auto is_on = [=] {
        return GetFileAttributesW(on.c_str()) != INVALID_FILE_ATTRIBUTES &&
               GetFileAttributesW(off.c_str()) == INVALID_FILE_ATTRIBUTES;
    };
    const auto is_off = [=] {
        return GetFileAttributesW(on.c_str()) == INVALID_FILE_ATTRIBUTES &&
               GetFileAttributesW(off.c_str()) != INVALID_FILE_ATTRIBUTES;
    };
    check(is_on(), "the test copy: FixtureMod.dll turned on");
    HMODULE m = LoadLibraryW((folder_of(module_path(nullptr)) + L"\\plugins\\ManageMods.asi").c_str());
    check(m != nullptr, "Manage Mods' build loads (plugins\\ManageMods.asi), as VISE loads it");
    if (!m)
        return;
    const auto api = reinterpret_cast<int32_t (*)()>(GetProcAddress(m, "ManageModsStartApi"));
    check(api && api() == 1, "it answers the start menu's API 1");
    HANDLE game = CreateThread(nullptr, 0, &fake_game_thread, &at, 0, nullptr);
    HANDLE menu = CreateThread(nullptr, 0, &run_thread, nullptr, 0, nullptr);
    const HWND w = wait_for_menu(8000);
    check(w != nullptr, "the menu comes up over the game's window");
    if (!w)
        return;
    for (int i = 0; i < 100 && !g_fake.resized; ++i)
        Sleep(10);
    Sleep(400);
    check(g_ui.selected == 0 && g_ui.rows.n == 4 && g_ui.rows.kind[1] == kRowSettings && g_ui.rows.kind[2] == kRowMods,
          "Start game lit; the rows: Start game, Settings, Mods, Quit");
    check(g_port == L"OTHER-PORT 0.8.1-copy",
          "the port, from the copy's .git\\config and apps\\larp\\Cargo.toml: OTHER-PORT 0.8.1-copy");
    const auto settle = [w] {
        Sleep(300);
        return window_shot(w);
    };
    const Shot base = bits_shot(g_ui.art.base.bits, g_ui.art.base.w, g_ui.art.base.h);

    // Enter opens the page; Esc closes it at once.
    post_key(w, VK_DOWN);
    post_key(w, VK_DOWN);
    Sleep(120);
    check(g_ui.selected == 2, "Down twice: Manage Mods");
    post_key(w, VK_RETURN);
    check(wait_until([] { return g_ui.mode == Mode::Mods; }, 2000), "Enter: Manage Mods' page is open");
    const Shot fresh = settle();
    check(fresh.w == base.w && fresh.h == base.h && fresh.w > 0, "the page is drawn at the menu's size");
    std::printf("    the page at %dx%d: drawn in %.1f ms at most\n", fresh.w, fresh.h, g_ui.mm.draw_ms_most);
    check(shot_whites(fresh, 0.01, 0.02, 0.17, 0.075) >= 40 && shot_whites(base, 0.01, 0.02, 0.17, 0.075) == 0,
          "the page is in the menu's window (its title, white, at the top left)");
    check(shot_diff(fresh, base, 0.39, 0, 0.61, 0.11) == 0,
          "the top middle is left to the menu's picture (VODKA's card's place)");
    bool around = true;
    for (const auto& p : {std::pair{0.97, 0.03}, std::pair{0.5, 0.975}, std::pair{0.004, 0.5}})
        around = around && shot_diff(fresh, base, p.first, p.second, p.first + 0.004, p.second + 0.006) == 0;
    check(around, "around what it draws, the menu's darkened picture (no backdrop of its own)");
    post_key(w, VK_ESCAPE);
    check(wait_until([] { return g_ui.mode == Mode::Menu; }, 1500) && g_ui.selected == 2,
          "Esc, nothing changed: the page closes at once (the Enter that opened it did nothing there); "
          "Manage Mods lit");
    check(shot_whites(settle(), 0.01, 0.02, 0.17, 0.075) == 0, "the menu's picture is back (no page)");

    // A controller.
    g_pad_was.store(&scripted_pad);
    const auto pad_press = [&](WORD b) {
        set_buttons(b);
        Sleep(150);
        set_buttons(0);
        Sleep(50);
    };
    pad_press(XINPUT_GAMEPAD_A);
    check(g_ui.mode == Mode::Menu && g_ui.selected == 2, "a controller's A on Manage Mods: nothing");
    post_key(w, VK_RETURN);
    check(wait_until([] { return g_ui.mode == Mode::Mods; }, 1000), "Enter: the page");
    const Shot by_keys = settle();
    pad_press(XINPUT_GAMEPAD_DPAD_DOWN);
    pad_press(XINPUT_GAMEPAD_A);
    pad_press(XINPUT_GAMEPAD_B);
    check(shot_diff(by_keys, fresh) == 0 && shot_diff(settle(), by_keys) == 0 && g_ui.mode == Mode::Mods,
          "a controller does nothing on the page");
    post_key(w, VK_ESCAPE);
    check(wait_until([] { return g_ui.mode == Mode::Menu; }, 1000) && g_ui.selected == 2,
          "Esc, nothing changed: the page closes; Manage Mods lit");

    // The keyboard; the leave question; Cancel.
    post_key(w, VK_RETURN);
    check(wait_until([] { return g_ui.mode == Mode::Mods; }, 1000), "Enter: the page again");
    check(shot_diff(settle(), fresh) == 0, "the page as the first time (the same picture)");
    post_key(w, VK_DOWN);
    check(shot_diff(settle(), fresh, 0, 0.15, 0.55, 0.85) > 100, "Down: the next mod lit");
    post_key(w, VK_UP);
    check(shot_diff(settle(), fresh) == 0, "Up: the first again, as it was");
    post_key(w, VK_SPACE);
    const Shot turned = settle();
    check(g_ui.mode == Mode::Mods && shot_diff(turned, fresh) > 100,
          "Space: the first mod (FixtureMod) switched off on the page");
    check(is_on(), "nothing saved while the page is up");
    post_key(w, VK_ESCAPE);
    const Shot asked = settle();
    check(g_ui.mode == Mode::Mods && shot_diff(asked, turned, 0.3, 0.3, 0.7, 0.7) > 1000,
          "Esc with a change: the page asks first (it stays open)");
    post_key(w, VK_BACK);
    const Shot backed = settle();
    // All as it was but the note under the mod's info: the switch's note
    // ("FixtureMod turns off when the game restarts.") gives way to the hint.
    const int back_diff = shot_diff(backed, turned, 0, 0, 1, 0.75) + shot_diff(backed, turned, 0, 0.75, 0.58, 1) +
                          shot_diff(backed, turned, 0.58, 0.86, 1, 1);
    std::printf("    after Backspace on the question: %d px differ from the page before it (%d with the note)\n",
                back_diff, shot_diff(backed, turned));
    check(g_ui.mode == Mode::Mods && back_diff == 0,
          "Backspace on the question: back to the page, as it was (but the note under the mod's info)");
    {
        const std::wstring shots = folder_of(g_copy) + L"\\out\\real-";
        for (const auto& [name, s] : {std::pair<const wchar_t*, const Shot*>{L"fresh", &fresh}, {L"turned", &turned}, {L"asked", &asked}, {L"backed", &backed}})
            write_bmp(shots + name + L".bmp", s->px.data(), s->w, s->h);
    }
    post_key(w, VK_ESCAPE);
    Sleep(200);
    post_key(w, VK_RIGHT);
    Sleep(120);
    post_key(w, VK_RIGHT);
    Sleep(120);
    post_key(w, VK_RETURN);
    check(wait_until([] { return g_ui.mode == Mode::Menu; }, 1500) && g_ui.selected == 2,
          "Cancel on the question: the page closes; Manage Mods lit");
    Sleep(200);
    check(is_on(), "Cancel: nothing saved (FixtureMod.dll as it was)");

    // Ok.
    post_key(w, VK_RETURN);
    check(wait_until([] { return g_ui.mode == Mode::Mods; }, 1000), "Enter: the page again");
    Sleep(200);
    post_key(w, VK_SPACE);
    Sleep(200);
    post_key(w, VK_ESCAPE);
    Sleep(200);
    post_key(w, VK_RETURN);   // Ok, lit first
    check(wait_until([] { return g_ui.mode == Mode::Menu; }, 1500), "Ok on the question: the page closes");
    check(wait_until(is_off, 1500), "Ok: saved (FixtureMod.dll.disabled)");
    check(!g_fake.closed, "the game stays open");

    // Save & Restart.
    post_key(w, VK_RETURN);
    check(wait_until([] { return g_ui.mode == Mode::Mods; }, 1000), "Enter: the page once more");
    Sleep(200);
    post_key(w, VK_DOWN);   // FixtureMod, turned off: after Start Menu now
    Sleep(200);
    post_key(w, VK_SPACE);
    Sleep(200);
    post_key(w, VK_ESCAPE);
    Sleep(200);
    post_key(w, VK_RIGHT);   // Save & Restart
    Sleep(200);
    post_key(w, VK_RETURN);
    check(wait_until([] { return g_fake.closed; }, 5000), "Save & Restart: the menu closed the game's window");
    check(is_on(), "Save & Restart: saved first (FixtureMod.dll turned on again)");
    const std::string log = read_small(g_copy + L"\\mods\\ManageMods\\restart.log");
    check(log.find("Save & Restart pressed in the start menu") != std::string::npos,
          "Manage Mods' restart helper started (its restart.log says so)");
    check(wait_until([&] { return !IsWindow(w); }, 5000), "the menu has gone with the game");
    check(!g_holding.load(), "the game's input is let go");
    check(WaitForSingleObject(menu, 8000) == WAIT_OBJECT_0, "the menu's thread has ended");
    check(WaitForSingleObject(game, 3000) == WAIT_OBJECT_0, "the stand-in game's thread has ended");
    CloseHandle(menu);
    CloseHandle(game);
    std::printf("    once this program has ended, the helper starts AL_EXE: see restart.log and al.log in the copy\n");
}

// start_menu_test mmdraw <folder> <out> (from the test copy): Manage Mods'
// page, by its own build, over the menu's picture at the sizes players
// have; how long a picture takes; page-<w>x<h>.bmp in <out>.
void test_mm_draw(const std::wstring& folder, const std::wstring& out)
{
    g_folder = folder;
    if (!use_test_copy())
        return;
    HMODULE m = LoadLibraryW((folder_of(module_path(nullptr)) + L"\\plugins\\ManageMods.asi").c_str());
    check(m != nullptr, "Manage Mods' build loads");
    Mm mm;
    check(m && find_manage_mods(mm), "the menu finds its exports (API 1)");
    if (!mm.found)
        return;
    Art a;
    check(art_init(a) && a.picture, "the menu's picture loads");
    const int sizes[][2] = {{1366, 768}, {1920, 1080}, {2560, 1440}, {3440, 1440}, {1280, 1024}};
    for (const auto& s : sizes) {
        if (!art_size(a, s[0], s[1])) {
            check(false, "the menu's picture at the size");
            continue;
        }
        void* page = mm.api.open(0, nullptr);
        check(page != nullptr, "the page opens");
        if (!page)
            continue;
        const Shot base = bits_shot(a.base.bits, a.base.w, a.base.h);
        Shot shot = base;
        double ms[3] = {};
        bool drawn = true;
        for (double& t : ms) {
            shot.px = base.px;
            LARGE_INTEGER f{}, t0{}, t1{};
            QueryPerformanceFrequency(&f);
            QueryPerformanceCounter(&t0);
            drawn = mm.api.draw(page, shot.px.data(), shot.w, shot.h, shot.w * 4) == 0 && drawn;
            QueryPerformanceCounter(&t1);
            t = double(t1.QuadPart - t0.QuadPart) * 1000.0 / double(f.QuadPart);
        }
        mm.api.close(page);
        // Its 16:9 place: the window's middle, as wide or as high as it.
        const double bw = std::min(double(s[0]), s[1] * 16.0 / 9.0), bh = bw * 9.0 / 16.0;
        const double bx = (s[0] - bw) / 2.0 / s[0], by = (s[1] - bh) / 2.0 / s[1], sw = bw / s[0], sh = bh / s[1];
        const int title = std::max(shot_whites(shot, bx + 0.01 * sw, by + 0.02 * sh, bx + 0.17 * sw, by + 0.075 * sh),
                                   shot_whites(shot, 0.01, 0.02, 0.17, 0.075));
        const int outside_x = bx > 0.01 ? shot_diff(shot, base, 0, 0, bx - 0.002, 1) +
                                              shot_diff(shot, base, 1 - bx + 0.002, 0, 1, 1)
                                        : 0;
        const int outside_y = by > 0.01 ? shot_diff(shot, base, 0, 0, 1, by - 0.002) +
                                              shot_diff(shot, base, 0, 1 - by + 0.002, 1, 1)
                                        : 0;
        std::printf("    %dx%d: drawn in %.1f, %.1f, %.1f ms; title %d white px; changed outside its 16:9 place: "
                    "%d px left/right, %d px above/below\n",
                    s[0], s[1], ms[0], ms[1], ms[2], title, outside_x, outside_y);
        check(drawn && title >= 40, "drawn: its title at the top left");
        check(shot_diff(shot, base, 0.39, 0, 0.61, 0.11) == 0, "the top middle left to the menu's picture (VODKA's card)");
        const std::wstring file = out + L"\\page-" + std::to_wstring(s[0]) + L"x" + std::to_wstring(s[1]) + L".bmp";
        check(write_bmp(file, shot.px.data(), shot.w, shot.h), utf8(file_name(file)).c_str());
    }
    art_free(a);
}

// ------------------------------------------------------------ playthroughs --

void put_file(const std::wstring& file, const std::string& text)
{
    HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    DWORD done = 0;
    if (h != INVALID_HANDLE_VALUE) {
        WriteFile(h, text.data(), DWORD(text.size()), &done, nullptr);
        CloseHandle(h);
    }
}

void make_folders(const std::wstring& dir)
{
    for (size_t at = 0; (at = dir.find(L'\\', at + 1)) != std::wstring::npos;)
        CreateDirectoryW(dir.substr(0, at).c_str(), nullptr);
    CreateDirectoryW(dir.c_str(), nullptr);
}

void remove_tree(const std::wstring& dir)
{
    WIN32_FIND_DATAW f{};
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &f);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!std::wcscmp(f.cFileName, L".") || !std::wcscmp(f.cFileName, L".."))
                continue;
            const std::wstring p = dir + L"\\" + f.cFileName;
            if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !(f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
                remove_tree(p);
            else if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                RemoveDirectoryW(p.c_str());
            else
                DeleteFileW(p.c_str());
        } while (FindNextFileW(h, &f));
        FindClose(h);
    }
    RemoveDirectoryW(dir.c_str());
}

// A container as VODKA writes one: <game>\<folder>\v<version>\manifest and
// its blobs, 0 (the data) and 1 (the header: the time at 0x10, the title in
// UTF-16 from 0x24, 296 bytes).
void fake_container(const std::wstring& game, const std::wstring& folder, int version, uint64_t when,
                    const std::wstring& title, const std::string& data)
{
    const std::wstring v = game + L"\\" + folder + L"\\v" + std::to_wstring(version);
    make_folders(v);
    std::string manifest;
    auto add = [&](const std::string& text) {
        const uint32_t n = uint32_t(text.size());
        manifest.append(reinterpret_cast<const char*>(&n), 4);
        manifest += text;
    };
    const std::string name = utf8(folder.substr(0, folder.find(L'~')));
    add(name);
    add(name);
    add("Save Game Data");
    add("Save Game Header");
    put_file(v + L"\\manifest", manifest);
    put_file(v + L"\\0", data);
    std::string header(296, '\0');
    std::memcpy(&header[0x10], &when, 8);
    for (size_t i = 0; i < title.size() && 0x24 + i * 2 + 1 < header.size(); ++i) {
        header[0x24 + i * 2] = char(title[i] & 0xFF);
        header[0x24 + i * 2 + 1] = char(title[i] >> 8);
    }
    put_file(v + L"\\1", header);
}

const wchar_t kManual[] = L"SARC0000~f3a9b4e1a0576c96";
const wchar_t kAuto[] = L"SARC0015~f3ad35e1a05a7da0";

// A made-up data folder (LARP_DATA_DIR) with saves like the game's:
// Player, the settings, a manual save and an autosave of A Quiet
// Beginning, and VODKA's leftovers. *game: the game's save folder.
std::wstring fake_data(const wchar_t* leaf, std::wstring* game, uint64_t* now)
{
    wchar_t temp[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, temp);
    const std::wstring root = std::wstring(temp) + leaf;
    remove_tree(root);
    const std::wstring data = root + L"\\data";
    *game = data + L"\\7952987A\\saves\\0009000000000001\\00000000-0000-0000-0000-00007952987a";
    make_folders(*game);
    *now = unix_now();
    fake_container(*game, L"Player~333dc56ddffd8ea0", 5, *now - 100, L"", "player");
    fake_container(*game, L"SettingsProfileSettings~0b4e25fca06268d0", 3, *now - 100, L"", "settings");
    fake_container(*game, kManual, 7, *now - 7200, L"A Quiet Beginning", "the manual save");
    fake_container(*game, kAuto, 1214, *now - 700, L"(Autosave) An older one", "older");
    fake_container(*game, kAuto, 1215, *now - 600, L"(Autosave) A Quiet Beginning", "the autosave");
    make_folders(*game + L"\\SARC0001~0123456789abcdef.gone");
    make_folders(*game + L"\\SARC0002~f3a9b4e1a0576c96.legacy");
    SetEnvironmentVariableW(L"LARP_DATA_DIR", data.c_str());
    return root;
}

std::string index_text(const Store& st)
{
    return read_small(st.home + L"\\playthroughs.ini", 1 << 20);
}

bool has_text(const std::string& text, const char* what)
{
    return text.find(what) != std::string::npos;
}

std::wstring title_in(const std::wstring& container)
{
    Save s;
    return read_save(container, &s) ? s.title : L"(unreadable)";
}

// A port's very first start (1.7.0): its title's folder is there, no saves
// folder yet. Then the folder's gone too: nothing is made, no Saves row.
void test_pt_first()
{
    wchar_t temp[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, temp);
    const std::wstring root = std::wstring(temp) + L"start_menu_pt_first", data = root + L"\\data",
                       title = data + L"\\7952987A";
    remove_tree(root);
    make_folders(title);
    SetEnvironmentVariableW(L"LARP_DATA_DIR", data.c_str());
    Store st;
    check(load_store(st) && st.ready && st.list.size() == 1 && st.current == 1 && st.picked == 1 && st.game.empty(),
          "a port's very first start: playthrough 1, no save folder of the game's yet (1.7.0)");
    check(is_file(title + L"\\saves\\playthroughs\\playthroughs.ini") &&
              is_folder(title + L"\\saves\\playthroughs\\1 - New story"),
          "its folders made in the new saves folder");
    check(line_for(*st.find(1)) == L"Playthrough 1  \u00b7  New story", "under Start game: Playthrough 1, New story");
    const std::wstring game = title + L"\\saves\\0009000000000001\\00000000-0000-0000-0000-00007952987a";
    make_folders(game);
    fake_container(game, kAuto, 1, unix_now(), L"(Autosave) A Quiet Beginning", "the first autosave");
    check(load_store(st) && st.list.size() == 1 && st.game == game && st.find(1)->saves.size() == 1 &&
              line_for(*st.find(1)) == L"Playthrough 1  \u00b7  A Quiet Beginning",
          "the next start: the game's save folder and its first save found");
    remove_tree(root);
    check(!load_store(st) && !st.ready && !is_folder(data), "no folder of the port's at all: nothing made, no Saves row");
}

// start_menu_test pt-store: the playthroughs on a made-up data folder.
void test_pt_store()
{
    test_pt_first();
    check(story_save_name(L"SARC0000~f3a9b4e1a0576c96") && story_save_name(L"sarc0015~F3AD35E1A05A7DA0"),
          "story saves: SARC..., ~ and 16 hex digits");
    check(!story_save_name(L"SARC0001~0123456789abcdef.gone") && !story_save_name(L"SARC0002~f3a9b4e1a0576c96.legacy") &&
              !story_save_name(L"SARC0000") && !story_save_name(L"SARC0000~f3a9b4e1a0576c9") &&
              !story_save_name(L"Player~333dc56ddffd8ea0") && !story_save_name(L"SARC0000~f3a9b4e1a0576c9x"),
          "not: VODKA's leftovers (.gone, .legacy), a name without its hash, Player, a wrong hash");
    std::wstring game;
    uint64_t now = 0;
    const std::wstring root = fake_data(L"start_menu_pt_store", &game, &now);
    Store& st = g_store;
    check(load_store(st) && st.ready, "first start: the playthroughs are made");
    const std::wstring home = st.home;
    check(st.list.size() == 1 && st.current == 1 && st.picked == 1 && st.next == 2 && st.find(1) &&
              st.find(1)->name == L"Playthrough 1",
          "Playthrough 1: the saves there now; current and picked");
    check(is_file(home + L"\\playthroughs.ini") && has_text(index_text(st), "folders=named\r\n"),
          "playthroughs.ini made (folders=named: Start Menu Progress names the current one's folder too)");
    check(st.find(1)->folder == L"1 - A Quiet Beginning" && is_folder(home + L"\\1 - A Quiet Beginning"),
          "its folder: \"1 - A Quiet Beginning\" (its newest save's mission; no % yet)");
    check(st.game == game, "the game's save folder found");
    const Playthrough* p1 = st.find(1);
    check(p1 && p1->saves.size() == 2, "its story saves: the manual save and the autosave (not Player, the settings, "
                                       "the leftovers)");
    check(p1 && p1->newest() && p1->newest()->title == L"(Autosave) A Quiet Beginning" && p1->newest()->when == now - 600,
          "the newest: the autosave, from its newest version's header");
    check(p1 && line_for(*p1) == L"Playthrough 1  \u00b7  A Quiet Beginning",
          "under Start game: Playthrough 1, A Quiet Beginning (no % yet)");
    put_file(home + L"\\1 - A Quiet Beginning\\progress.ini",
             "; written by Start Menu Progress\r\n[progress]\r\nstory=12.49\r\noverall=9.31\r\ntime=" + std::to_string(now) +
                 "\r\n");
    refresh(st);
    p1 = st.find(1);
    std::printf("    line: %s\n    page: %s\n", utf8(line_for(*p1)).c_str(), utf8(detail_for(*p1)).c_str());
    check(line_for(*p1) == L"Playthrough 1  \u00b7  A Quiet Beginning  \u00b7  12%", "with its %: 12%");
    check(detail_for(*p1) == L"A Quiet Beginning  \u00b7  12% story  \u00b7  " + when_text(now - 600),
          "on the Saves page: 12% story (a whole number), the mission, when");
    check(load_store(st) && st.list.size() == 1 && st.current == 1 && st.find(1)->story > 12.48 &&
              st.find(1)->overall > 9.30,
          "read again from its files: the same");
    const std::wstring f1 = home + L"\\1 - A Quiet Beginning 12%";
    check(st.find(1)->folder == L"1 - A Quiet Beginning 12%" && is_folder(f1) && !is_folder(home + L"\\1 - A Quiet Beginning"),
          "the next start: its folder renamed \"1 - A Quiet Beginning 12%\"");

    // A new playthrough, and the switch to it.
    const int id = new_playthrough(st);
    const std::wstring f2 = home + L"\\2 - New story";
    check(id == 2 && st.picked == 2 && st.current == 1 && st.next == 3 && st.find(2)->folder == L"2 - New story" &&
              is_folder(f2),
          "New playthrough: Playthrough 2, picked, its folder \"2 - New story\"; 1 stays current until Start game");
    check(line_for(*st.find(2)) == L"Playthrough 2  \u00b7  New story" &&
              detail_for(*st.find(2)) == L"No saves yet: a new story",
          "it says New story");
    {   // played without a save (a % but no saves): still a new story, no %
        Playthrough q = *st.find(2);
        q.story = 0.99;
        check(line_for(q) == L"Playthrough 2  \u00b7  New story" && detail_for(q) == L"No saves yet: a new story",
              "a % without saves: New story, no %");
    }
    check(has_text(index_text(st), "picked=2") && has_text(index_text(st), "current=1") &&
              has_text(index_text(st), "[2]\r\nname=Playthrough 2"),
          "playthroughs.ini says so");
    std::string why;
    check(switch_to_picked(st, &why) && st.current == 2, "Start game: the switch to Playthrough 2");
    check(story_saves_in(game).empty(), "the game's save folder: no story saves (the story from the beginning)");
    check(story_saves_in(f1).size() == 2, "Playthrough 1's in its folder, \"1 - A Quiet Beginning 12%\"");
    check(is_folder(game + L"\\Player~333dc56ddffd8ea0") && is_folder(game + L"\\SettingsProfileSettings~0b4e25fca06268d0") &&
              is_folder(game + L"\\SARC0001~0123456789abcdef.gone") && is_folder(game + L"\\SARC0002~f3a9b4e1a0576c96.legacy"),
          "Player, the settings and VODKA's leftovers stay");
    check(read_small(f1 + L"\\" + kAuto + L"\\v1215\\0", 100) == "the autosave" &&
              read_small(f1 + L"\\" + kAuto + L"\\v1214\\0", 100) == "older" &&
              title_in(f1 + L"\\" + kManual) == L"A Quiet Beginning",
          "their files whole, every version");
    check(has_text(index_text(st), "current=2") && !has_text(index_text(st), "switching"), "playthroughs.ini: current=2");
    check(read_small(f1 + L"\\progress.ini", 1000).find("story=12.49") != std::string::npos,
          "Playthrough 1's % stays with it");
    check(st.find(1)->folder == L"1 - A Quiet Beginning 12%" && st.find(2)->folder == L"2 - New story" && is_folder(f2),
          "both folders keep their names (their saves and % as before)");

    // Playthrough 2 played: an autosave of its own, and its % (Start Menu
    // Progress writes it to its folder).
    fake_container(game, kAuto, 1, now - 30, L"(Autosave) Prologue", "the prologue");
    put_file(f2 + L"\\progress.ini", "[progress]\r\nstory=0.99\r\noverall=0.50\r\n");
    refresh(st);
    check(line_for(*st.find(2)) == L"Playthrough 2  \u00b7  Prologue  \u00b7  0%",
          "Playthrough 2 played: its line says 0% (0.99, rounded down) and Prologue");
    check(line_for(*st.find(1)) == L"Playthrough 1  \u00b7  A Quiet Beginning  \u00b7  12%",
          "Playthrough 1's, from its folder: as before");

    // Back to 1: Playthrough 2's folder is named for its saves.
    check(pick_playthrough(st, 1) && st.picked == 1 && st.current == 2, "Playthrough 1 picked");
    check(switch_to_picked(st, &why) && st.current == 1, "the switch back to Playthrough 1");
    const std::wstring f2b = home + L"\\2 - Prologue 0%";
    check(st.find(2)->folder == L"2 - Prologue 0%" && is_folder(f2b) && !is_folder(f2),
          "Playthrough 2's folder, its autosave in it now: \"2 - Prologue 0%\"");
    check(story_saves_in(game).size() == 2 && title_in(game + L"\\" + kAuto) == L"(Autosave) A Quiet Beginning" &&
              read_small(game + L"\\" + kAuto + L"\\v1215\\0", 100) == "the autosave",
          "the game's save folder: Playthrough 1's saves, as they were");
    check(story_saves_in(f2b).size() == 1 && title_in(f2b + L"\\" + kAuto) == L"(Autosave) Prologue",
          "Playthrough 2's autosave in its folder");
    check(story_saves_in(f1).empty() && st.find(1)->folder == L"1 - A Quiet Beginning 12%",
          "nothing left in Playthrough 1's folder; its name as it was");

    // Names in the menu: the folders keep following the game.
    check(rename_playthrough(st, 2, L"  Lucia\u2019s run \u2013 \u00e4\u00e4kk\u00f6set  "), "a new name");
    check(load_store(st) && st.find(2)->name == L"Lucia\u2019s run \u2013 \u00e4\u00e4kk\u00f6set",
          "read again: the name, trimmed, its letters as they were (UTF-8)");
    check(st.find(2)->folder == L"2 - Prologue 0%", "its folder's name stays the game's: \"2 - Prologue 0%\"");
    check(!rename_playthrough(st, 2, L"   ") && st.find(2)->name == L"Lucia\u2019s run \u2013 \u00e4\u00e4kk\u00f6set",
          "an empty name: the old one stays");
    check(rename_playthrough(st, 1, std::wstring(40, L'x')) && st.find(1)->name.size() == 32, "a long one: 32 letters kept");
    rename_playthrough(st, 1, L"Playthrough 1");

    // A switch cut short while the current one's saves were leaving (1 -> 2:
    // the manual save out, then the power went): undone at the next start.
    st.picked = 2;
    write_index(st, "1>2 out");
    MoveFileExW((game + L"\\" + kManual).c_str(), (f1 + L"\\" + kManual).c_str(), 0);
    check(load_store(st) && st.current == 1 && story_saves_in(game).size() == 2 && story_saves_in(f1).empty() &&
              !has_text(index_text(st), "switching"),
          "cut short while leaving: undone at the next start, Playthrough 1 current with both saves");
    check(st.picked == 2, "Playthrough 2 still picked");
    // ... while the picked one's were coming in (1's all out, 2's not in yet):
    // finished at the next start.
    write_index(st, "1>2 in");
    for (const wchar_t* s : {kManual, kAuto})
        MoveFileExW((game + L"\\" + s).c_str(), (f1 + L"\\" + s).c_str(), 0);
    check(load_store(st) && st.current == 2 && story_saves_in(game).size() == 1 &&
              title_in(game + L"\\" + kAuto) == L"(Autosave) Prologue" && story_saves_in(f1).size() == 2 &&
              story_saves_in(f2b).empty() && !has_text(index_text(st), "switching"),
          "cut short while coming in: finished at the next start, Playthrough 2 current");
    check(st.find(1)->folder == L"1 - A Quiet Beginning 12%" && st.find(2)->folder == L"2 - Prologue 0%",
          "the folders' names as before");

    // A save in use: no switch, everything as it was.
    check(pick_playthrough(st, 1), "Playthrough 1 picked");
    HANDLE in_use = CreateFileW((f1 + L"\\" + kManual + L"\\v7\\0").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0,
                                nullptr);
    check(in_use != INVALID_HANDLE_VALUE, "(a file of Playthrough 1's manual save opened, not shared)");
    uint64_t t0 = GetTickCount64();
    const bool moved = switch_to_picked(st, &why);
    std::printf("    the switch with it open: %s after %llu ms (%s)\n", moved ? "done" : "not done",
                (unsigned long long)(GetTickCount64() - t0), why.c_str());
    check(!moved && why == "the saves are in use", "the picked one's save in use: no switch (the saves are in use)");
    check(st.current == 2 && story_saves_in(game).size() == 1 && title_in(game + L"\\" + kAuto) == L"(Autosave) Prologue" &&
              story_saves_in(f1).size() == 2 && story_saves_in(f2b).empty() && has_text(index_text(st), "current=2") &&
              !has_text(index_text(st), "switching"),
          "everything as it was: Playthrough 2 current, its autosave in the game's save folder");
    if (in_use != INVALID_HANDLE_VALUE)
        CloseHandle(in_use);
    in_use = CreateFileW((game + L"\\" + kAuto + L"\\v1\\0").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    check(!switch_to_picked(st, &why) && why == "the saves are in use" && st.current == 2 &&
              story_saves_in(game).size() == 1 && story_saves_in(f1).size() == 2 &&
              !has_text(index_text(st), "switching"),
          "the current one's save in use: no switch, everything as it was");
    if (in_use != INVALID_HANDLE_VALUE)
        CloseHandle(in_use);
    check(switch_to_picked(st, &why) && st.current == 1 && story_saves_in(game).size() == 2 &&
              story_saves_in(f2b).size() == 1,
          "nothing in use: the switch");

    // A folder that can't be renamed now (a file of it open): it keeps its
    // name, and gets the new one at the next start.
    put_file(f2b + L"\\progress.ini", "[progress]\r\nstory=3.50\r\n");
    const std::wstring f2c = home + L"\\2 - Prologue 3%";
    in_use = CreateFileW((f2b + L"\\progress.ini").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0,
                         nullptr);
    check(in_use != INVALID_HANDLE_VALUE, "(Playthrough 2's progress.ini opened, not shared for deleting)");
    check(load_store(st) && st.ready, "a start with it open: the playthroughs as ever");
    std::printf("    with a file of it open, Playthrough 2's folder: \"%s\"\n", utf8(st.find(2)->folder).c_str());
    check(st.find(2)->folder == L"2 - Prologue 0%" && is_folder(f2b) && !is_folder(f2c),
          "its folder keeps its name meanwhile (\"2 - Prologue 0%\")");
    check(st.find(2)->story > 3.49 && st.find(2)->saves.size() == 1, "its saves and % read as ever");
    if (in_use != INVALID_HANDLE_VALUE)
        CloseHandle(in_use);
    check(load_store(st) && st.find(2)->folder == L"2 - Prologue 3%" && is_folder(f2c) && !is_folder(f2b),
          "the next start: \"2 - Prologue 3%\"");

    // A copy of a folder beside it ("... - Copy"): the one named as it
    // should be is still the playthrough's; the copy is left alone.
    const std::wstring copy = f1 + L" - Copy";
    make_folders(copy);
    put_file(copy + L"\\progress.ini", read_small(f1 + L"\\progress.ini", 1000));
    check(load_store(st) && st.find(1)->folder == L"1 - A Quiet Beginning 12%" && !st.find(1)->clash &&
              detail_for(*st.find(1)) == L"A Quiet Beginning  \u00b7  12% story  \u00b7  " + when_text(now - 600),
          "a copy of Playthrough 1's folder beside it: still \"1 - A Quiet Beginning 12%\"");
    check(pick_playthrough(st, 2) && switch_to_picked(st, &why) && st.current == 2 && story_saves_in(f1).size() == 2 &&
              story_saves_in(copy).empty() && story_saves_in(game).size() == 1,
          "the switch to 2: Playthrough 1's saves into its folder, not the copy");
    check(pick_playthrough(st, 1) && switch_to_picked(st, &why) && st.current == 1 && story_saves_in(game).size() == 2 &&
              story_saves_in(f1).empty() && is_file(copy + L"\\progress.ini"),
          "and back: the copy as it was");
    // ... renamed by hand, so neither is named as it should be: which is
    // which can't be told: no switch, nothing renamed, the row says so.
    const std::wstring by_hand = home + L"\\1 - Renamed by hand";
    MoveFileExW(f1.c_str(), by_hand.c_str(), 0);
    check(load_store(st) && st.find(1)->clash == 2 && st.find(1)->folder.empty() &&
              detail_for(*st.find(1)) == L"Two folders in playthroughs have its number",
          "the copy and one renamed by hand: can't be told apart; its row says two folders have its number");
    check(line_for(*st.find(1)) == L"Playthrough 1  \u00b7  A Quiet Beginning",
          "under Start game: its saves (in the game's save folder) as ever, no % known");
    check(pick_playthrough(st, 2) && !switch_to_picked(st, &why) && why == "two folders in playthroughs have the same number" &&
              st.current == 1 && story_saves_in(game).size() == 2 && story_saves_in(f2c).size() == 1 &&
              is_folder(by_hand) && is_folder(copy) && !has_text(index_text(st), "switching"),
          "the switch away from it: not done, nothing moved or renamed");
    remove_tree(copy);
    check(load_store(st) && !st.find(1)->clash && st.find(1)->folder == L"1 - A Quiet Beginning 12%" && is_folder(f1) &&
              !is_folder(by_hand),
          "the copy gone: the one left is its folder again, named as it should be");
    check(switch_to_picked(st, &why) && st.current == 2 && story_saves_in(f1).size() == 2, "the switch to 2 again");
    check(pick_playthrough(st, 1) && switch_to_picked(st, &why) && st.current == 1, "and back to 1");

    // Start Menu 1.3.0's folders ("1", "2") and playthroughs.ini: found by
    // their numbers, named at the next start.
    MoveFileExW(f1.c_str(), (home + L"\\1").c_str(), 0);
    MoveFileExW(f2c.c_str(), (home + L"\\2").c_str(), 0);
    put_file(home + L"\\playthroughs.ini", "[state]\r\ncurrent=1\r\npicked=1\r\nnext=3\r\n\r\n[1]\r\nname=Playthrough 1\r\n"
                                           "created=1\r\n\r\n[2]\r\nname=B\r\ncreated=2\r\n");
    check(load_store(st) && st.list.size() == 2 && st.find(1)->folder == L"1 - A Quiet Beginning 12%" &&
              st.find(2)->folder == L"2 - Prologue 3%" && is_folder(f1) && is_folder(f2c) &&
              !is_folder(home + L"\\1") && !is_folder(home + L"\\2") && has_text(index_text(st), "folders=named"),
          "1.3.0's folders 1 and 2: named \"1 - A Quiet Beginning 12%\" and \"2 - Prologue 3%\"");
    check(st.find(2)->name == L"B" && st.find(2)->saves.size() == 1 && st.find(2)->story > 3.49, "their names, saves and %");

    // playthroughs.ini lost: made again from the folders, by their numbers.
    DeleteFileW((home + L"\\playthroughs.ini").c_str());
    check(load_store(st) && st.list.size() == 2 && st.current == 1 && st.picked == 1 && st.next == 3 &&
              st.find(2) && st.find(2)->saves.size() == 1 && st.find(1)->folder == L"1 - A Quiet Beginning 12%" &&
              st.find(2)->folder == L"2 - Prologue 3%",
          "playthroughs.ini lost: made again (1 current: its folder is the one without saves; 2 with its save)");

    // A playthroughs.ini that names no current one: left alone, no Saves row.
    put_file(home + L"\\playthroughs.ini", "[state]\r\ncurrent=7\r\n\r\n[1]\r\nname=A\r\n");
    check(!load_store(st) && !st.ready && read_small(home + L"\\playthroughs.ini", 1000).find("current=7") != std::string::npos,
          "playthroughs.ini naming no current playthrough: no Saves row, the file left as it is");

    // No saves folder (VODKA hasn't run with this data folder): no Saves row,
    // nothing made.
    SetEnvironmentVariableW(L"LARP_DATA_DIR", (root + L"\\empty").c_str());
    check(!load_store(st) && !is_folder(root + L"\\empty"), "no saves folder: no Saves row, nothing made");

    // VODKA's data folder.
    SetEnvironmentVariableW(L"LARP_DATA_DIR", L"X:\\somewhere\\data");
    check(larp_data_folder() == L"X:\\somewhere\\data", "LARP_DATA_DIR first");
    const std::wstring local = env_var(L"LOCALAPPDATA");
    SetEnvironmentVariableW(L"LARP_DATA_DIR", nullptr);
    SetEnvironmentVariableW(L"LOCALAPPDATA", (root + L"\\local").c_str());
    if (!is_folder(folder_of(module_path(nullptr)) + L"\\data"))
        check(larp_data_folder() == root + L"\\local\\larp\\data",
              "else (no data folder beside the program) LOCALAPPDATA\\larp\\data");
    SetEnvironmentVariableW(L"LOCALAPPDATA", local.c_str());
    make_folders(root + L"\\checkout\\target\\release\\data");
    put_file(root + L"\\checkout\\.larp-root", "");
    check(in_checkout(root + L"\\checkout\\target\\release\\data") && !in_checkout(root + L"\\local"),
          "a data folder inside a VODKA checkout (.larp-root above it) is told apart");

    // Texts.
    check(percent_text(12.49, false) == L"12%" && percent_text(99.6, false) == L"99%" &&
              percent_text(100, false) == L"100%" && percent_text(0.99, false) == L"0%" &&
              percent_text(12.49, true) == L"12.5%" && percent_text(9.3142, true) == L"9.3%" &&
              percent_text(100, true) == L"100%" && percent_text(0.004, true) == L"0%",
          "the % as text: whole and rounded down (12%, 99%, 100%, 0%); for the log 12.5%, 9.3%, 100%, 0%");
    check(mission_of(L"(Autosave) A Quiet Beginning") == L"A Quiet Beginning" && mission_of(L"Prologue") == L"Prologue",
          "the mission from a save's title");
    check(when_text(0).empty() && when_text(unix_now()).compare(0, 6, L"today ") == 0, "when: today HH:MM");
    Save a, b, c, d;
    a.title = L"(Autosave) A Quiet Beginning";
    b.title = L"(Autosave)  Why?  Me: A/B <\"x\"> | * ...  ";
    d.title = std::wstring(80, L'x');
    std::printf("    folder names: \"%s\", \"%s\", \"%s\"\n", utf8(folder_name(1, &a, 12.49)).c_str(),
                utf8(folder_name(4, &b, 7.5)).c_str(), utf8(folder_name(2, nullptr, 0.99)).c_str());
    check(folder_name(1, &a, 12.49) == L"1 - A Quiet Beginning 12%" && folder_name(3, &a, 99.99) == L"3 - A Quiet Beginning 99%" &&
              folder_name(12, &a, 100) == L"12 - A Quiet Beginning 100%" && folder_name(1, &a, -1) == L"1 - A Quiet Beginning",
          "folder names: \"1 - A Quiet Beginning 12%\" (rounded down: 99.99 is 99%), no % before one is known");
    check(folder_name(2, nullptr, 0.99) == L"2 - New story", "no saves: \"2 - New story\", whatever its %");
    check(folder_name(4, &b, 7.5) == L"4 - Why Me AB x 7%",
          "what Windows doesn't allow in a name left out, spaces run together, no dots at the end");
    check(folder_name(5, &c, -1) == L"5" && folder_name(5, &c, 12.3) == L"5 - 12%", "a save without a title: its number");
    check(folder_name(6, &d, -1) == L"6 - " + std::wstring(60, L'x'), "a long mission: 60 letters kept");
    check(folder_number(L"12 - Prologue 0%") == 12 && folder_number(L"12") == 12 &&
              folder_number(L"1 - A Quiet Beginning 12% - Copy") == 1,
          "a folder's number: \"12 - Prologue 0%\" and \"12\" are 12's; a copy has its number too");
    check(!folder_number(L"012") && !folder_number(L"12x") && !folder_number(L"12 -x") && !folder_number(L"") &&
              !folder_number(L"Playthrough 1") && !folder_number(L"1234567890") && !folder_number(L"0"),
          "not a playthrough's: 012, 12x, \"12 -x\", Playthrough 1, ten digits, 0");
    SetEnvironmentVariableW(L"LARP_DATA_DIR", (root + L"\\none").c_str());
    remove_tree(root);
    g_store = Store{};
}

// The middle of a Saves page row's name, in the menu window.
POINT saves_point(int row)
{
    int first = g_ui.sp.top;
    const PageLayout pl = page_layout(g_ui.art, g_ui.art.base.h, saves_rows(), g_ui.sp.selected, &first);
    return POINT{pl.left + int(60 * pl.s), pl.top[size_t(row)] + pl.row_h / 2};
}

void post_char(HWND w, const wchar_t* text)
{
    for (; *text; ++text)
        PostMessageW(w, WM_CHAR, *text, 1);
}

template <typename F>
bool wait_for(F f, int ms)
{
    for (int t = 0; t < ms; t += 20) {
        if (f())
            return true;
        Sleep(20);
    }
    return f();
}

// start_menu_test pt-flow <folder> new|pick: the menu over the stand-in game
// with made-up saves.
//   new:  Saves, a name typed, New playthrough, then Start game before the
//         start screen is up: the switch waits for it; the game finds no
//         story saves (a new story).
//   wait: the same with VODKA's shader progress up until 9 s: Esc takes
//         Start game back before anything is switched; Start game again:
//         switched once the start screen is up, A once the progress has gone.
//   pick: Playthrough 2 current, the mouse picks Playthrough 1 on the page,
//         Start game with the start screen up: the switch at once; the game
//         finds Playthrough 1's saves.
void test_pt_flow(const std::wstring& folder, const std::wstring& which, POINT at)
{
    g_folder = folder;
    g_any_front = true;
    reset_holds();
    std::wstring game;
    uint64_t now = 0;
    const std::wstring root = fake_data(L"start_menu_pt_flow", &game, &now);
    const bool wait = which == L"wait", fresh = which == L"new" || wait;
    if (wait) {
        g_fake.card_from = 300;
        g_fake.card_until = 9000;
    }
    if (!fresh) {   // Playthrough 2 current (played: the Prologue), 1 picked
        Store st;
        std::string why;
        check(load_store(st) && new_playthrough(st) == 2 && switch_to_picked(st, &why) && st.current == 2,
              "(made: Playthrough 2 current)");
        fake_container(game, kAuto, 1, now - 30, L"(Autosave) Prologue", "the prologue");
        check(pick_playthrough(st, 1), "(Playthrough 1 picked before the game started)");
    }
    g_fake.saves_dir = game;
    g_fake.start_at = fresh ? 6000 : 1500;
    HANDLE game_thread = CreateThread(nullptr, 0, &fake_game_thread, &at, 0, nullptr);
    HANDLE menu = CreateThread(nullptr, 0, &run_thread, nullptr, 0, nullptr);
    const HWND w = wait_for_menu(8000);
    check(w != nullptr, "the menu comes up over the game's window");
    if (!w)
        return;
    for (int i = 0; i < 100 && !g_fake.resized; ++i)
        Sleep(10);
    Sleep(400);
    check(g_ui.rows.n == 4 && g_ui.rows.kind[0] == kRowStart && g_ui.rows.kind[1] == kRowSaves &&
              g_ui.rows.kind[2] == kRowSettings && g_ui.rows.kind[3] == kRowQuit,
          "the rows: Start game, Saves, Settings, Quit");
    const std::wstring home = g_store.home;
    if (fresh) {
        check(g_line == L"Playthrough 1  \u00b7  A Quiet Beginning", "under Start game: Playthrough 1, A Quiet Beginning");
        post_key(w, VK_DOWN);
        Sleep(120);
        check(g_ui.selected == 1, "Down: Saves");
        post_key(w, VK_RETURN);
        check(wait_for([] { return g_ui.mode == Mode::Saves; }, 1000) && g_ui.sp.selected == 0,
              "Enter: the Saves page, Playthrough 1 lit");
        post_key(w, VK_F2);
        check(wait_for([] { return g_ui.sp.editing == 0; }, 1000) && g_ui.sp.edit == L"Playthrough 1",
              "F2: its name, to type over");
        for (int i = 0; i < 13; ++i)
            post_key(w, VK_BACK);
        post_char(w, L"Lucia\u2019s run \u00e4");
        Sleep(200);
        check(g_ui.sp.edit == L"Lucia\u2019s run \u00e4", "Backspace and letters: a name typed");
        post_key(w, VK_RETURN);
        check(wait_for([] { return g_ui.sp.editing < 0; }, 1000) && g_store.find(1)->name == L"Lucia\u2019s run \u00e4" &&
                  has_text(index_text(g_store), "name=Lucia\xE2\x80\x99s run \xC3\xA4"),
              "Enter: the name kept, in playthroughs.ini too");
        check(g_ui.mode == Mode::Saves, "still on the page");
        // Ctrl+A (its character, 1, as Windows makes it from the keys).
        post_key(w, VK_F2);
        check(wait_for([] { return g_ui.sp.editing == 0; }, 1000) && !g_ui.sp.all, "F2 again: nothing selected");
        post_char(w, L"\x01");
        check(wait_for([] { return g_ui.sp.all; }, 1000) && g_ui.sp.edit == L"Lucia\u2019s run \u00e4",
              "Ctrl+A: the whole name selected");
        post_key(w, VK_RIGHT);
        check(wait_for([] { return !g_ui.sp.all; }, 1000) && g_ui.sp.edit == L"Lucia\u2019s run \u00e4",
              "Right: let go, the name as it was");
        post_char(w, L"\x01");
        post_char(w, L"Run");
        Sleep(200);
        check(!g_ui.sp.all && g_ui.sp.edit == L"Run", "Ctrl+A, then letters: they take the name's place");
        post_char(w, L"\x01");
        post_key(w, VK_BACK);
        Sleep(200);
        check(!g_ui.sp.all && g_ui.sp.edit.empty(), "Ctrl+A, then Backspace: the name gone");
        post_char(w, L"\x01");
        Sleep(100);
        check(!g_ui.sp.all, "Ctrl+A with nothing typed: nothing to select");
        post_char(w, L"Run 2");
        post_char(w, L"\x01");
        post_key(w, VK_DELETE);
        Sleep(200);
        check(!g_ui.sp.all && g_ui.sp.edit.empty(), "Ctrl+A, then Delete: the name gone");
        post_key(w, VK_ESCAPE);
        check(wait_for([] { return g_ui.sp.editing < 0; }, 1000) && !g_ui.sp.all &&
                  g_store.find(1)->name == L"Lucia\u2019s run \u00e4",
              "Esc: the name as it was");
        post_key(w, VK_DOWN);
        Sleep(120);
        check(g_ui.sp.selected == 1, "Down: New playthrough");
        post_key(w, VK_RETURN);
        check(wait_for([] { return g_ui.mode == Mode::Menu; }, 1000) && g_ui.selected == 0 && g_store.picked == 2 &&
                  g_store.current == 1,
              "Enter: back to the menu, Start game lit; Playthrough 2 new and picked");
        check(g_line == L"Playthrough 2  \u00b7  New story", "under Start game: Playthrough 2, New story");
        check(g_fake.phase == 0, "(the stand-in game's start screen isn't up yet)");
        post_key(w, VK_RETURN);
        check(wait_for([] { return g_ui.mode == Mode::Starting; }, 1000) && g_ui.switch_wait,
              "Start game before the start screen: it waits for it");
        Sleep(300);
        check(story_saves_in(game).size() == 2, "nothing moved yet");
        if (wait) {
            post_key(w, VK_ESCAPE);
            check(wait_for([] { return g_ui.mode == Mode::Menu; }, 1000) && !g_ui.switch_wait && g_ui.selected == 0,
                  "Esc: the menu again, Start game lit");
            check(g_line == L"Playthrough 2  \u00b7  New story" && g_store.picked == 2 && g_store.current == 1,
                  "Playthrough 2 still picked, nothing switched");
            check(g_fake.phase == 0, "(the stand-in game's start screen isn't up yet)");
            post_key(w, VK_RETURN);
            check(wait_for([] { return g_ui.mode == Mode::Starting; }, 1000) && g_ui.switch_wait,
                  "Start game again: it waits for the start screen");
            check(wait_for([] { return g_start.load() == kAsked; }, 8000) && g_store.current == 2 &&
                      story_saves_in(game).empty(),
                  "the start screen is up: Playthrough 2 is current, its saves in place");
            while (GetTickCount64() - g_fake.born < 8900)
                Sleep(10);
            check(g_fake.phase == 1 && g_start.load() == kAsked, "the progress is still up: nothing pressed");
        }
    } else {
        check(g_line == L"Playthrough 1  \u00b7  A Quiet Beginning",
              "under Start game: the picked one, Playthrough 1, A Quiet Beginning");
        check(wait_for([] { return g_seen_start.load(); }, 5000), "(the start screen is up)");
        post_mouse(w, WM_MOUSEMOVE, row_point(1));
        Sleep(120);
        check(g_ui.selected == 1, "the pointer on Saves: Saves");
        post_mouse(w, WM_LBUTTONDOWN, row_point(1));
        post_mouse(w, WM_LBUTTONUP, row_point(1));
        check(wait_for([] { return g_ui.mode == Mode::Saves; }, 1000) && g_ui.sp.selected == 0,
              "a click: the Saves page, Playthrough 1 (picked) lit");
        post_mouse(w, WM_MOUSEMOVE, saves_point(1));
        Sleep(120);
        check(g_ui.sp.selected == 1, "the pointer on Playthrough 2: lit");
        post_mouse(w, WM_MOUSEMOVE, saves_point(2));
        Sleep(120);
        check(g_ui.sp.selected == 2, "on New playthrough: lit");
        post_key(w, VK_ESCAPE);
        check(wait_for([] { return g_ui.mode == Mode::Menu; }, 1000) && g_ui.selected == 1, "Esc: the menu, Saves lit");
        post_key(w, VK_RETURN);
        check(wait_for([] { return g_ui.mode == Mode::Saves; }, 1000), "Enter: the page again");
        post_mouse(w, WM_MOUSEMOVE, saves_point(0));
        post_mouse(w, WM_LBUTTONDOWN, saves_point(0));
        post_mouse(w, WM_LBUTTONUP, saves_point(0));
        check(wait_for([] { return g_ui.mode == Mode::Menu; }, 1000) && g_ui.selected == 0 && g_store.picked == 1 &&
                  g_store.current == 2,
              "a click on Playthrough 1: picked, the menu with Start game lit");
        post_key(w, VK_RETURN);
    }
    const uint64_t until = GetTickCount64() + 20000;
    while (GetTickCount64() < until && (IsWindow(w) || g_fake.phase != 2))
        Sleep(50);
    check(g_fake.phase == 2, "the stand-in game got Enter on its start screen and is loading");
    check(!wait || g_fake.loaded_at >= 9700, wait ? "after the progress has gone" : "(no progress to wait for)");
    std::printf("    the game's story saves when its start screen came: %zu; when Enter reached it: %zu\n",
                g_fake.saves_at_start.size(), g_fake.saves_at_load.size());
    if (fresh) {
        check(g_fake.saves_at_start.size() == 2, "when the start screen came: still Playthrough 1's saves");
        check(g_fake.saves_at_load.empty(), "when Enter reached the game: no story saves (a new story)");
        check(g_store.current == 2 && story_saves_in(home + L"\\1 - A Quiet Beginning").size() == 2,
              "Playthrough 1's saves in its folder, \"1 - A Quiet Beginning\"");
        check(is_folder(home + L"\\2 - New story"), "Playthrough 2's folder: \"2 - New story\"");
    } else {
        check(g_fake.saves_at_start.size() == 1, "when the start screen came: Playthrough 2's autosave");
        check(g_fake.saves_at_load.size() == 2 && title_in(game + L"\\" + kAuto) == L"(Autosave) A Quiet Beginning",
              "when Enter reached the game: Playthrough 1's saves");
        check(g_store.current == 1 && story_saves_in(home + L"\\2 - Prologue").size() == 1 &&
                  is_folder(home + L"\\1 - A Quiet Beginning"),
              "Playthrough 2's autosave in its folder, named for it now: \"2 - Prologue\"");
    }
    check(!has_text(index_text(g_store), "switching"), "playthroughs.ini: no switch under way");
    check(!IsWindow(w), "the menu has stepped aside");
    check(!g_holding.load(), "the game's input is let go");
    if (g_fake.wnd)
        PostMessageW(g_fake.wnd, WM_CLOSE, 0, 0);
    check(WaitForSingleObject(menu, 8000) == WAIT_OBJECT_0, "the menu's thread has ended");
    check(WaitForSingleObject(game_thread, 3000) == WAIT_OBJECT_0, "the stand-in game's thread has ended");
    CloseHandle(menu);
    CloseHandle(game_thread);
    SetEnvironmentVariableW(L"LARP_DATA_DIR", (root + L"\\none").c_str());
    remove_tree(root);
}

// start_menu_test pt-render <folder> <out>: pictures of the line under Start
// game and of the Saves page.
void test_pt_render(const std::wstring& folder, const std::wstring& out)
{
    g_folder = folder;
    Art a;
    check(art_init(a) && a.picture, "the picture loads");
    const int sizes[][2] = {{2560, 1440}, {1920, 1080}, {3440, 1440}};
    const std::wstring line = L"Playthrough 1  \u00b7  A Quiet Beginning  \u00b7  12%";
    for (const auto& s : sizes) {
        check(art_size(a, s[0], s[1]), "the picture covers the window");
        const std::wstring size = std::to_wstring(s[0]) + L"x" + std::to_wstring(s[1]);
        g_port = L"VODKA CONTINUED 1.1.3";
        // Start game, Saves, Settings, Mods, Quit; and without Manage Mods.
        const Rows five = rows_with(true, true), four = rows_with(false, true);
        const struct {
            const wchar_t* name;
            View v;
            const wchar_t* line;
            bool warn;
        } views[] = {
            {L"start", {Mode::Menu, 0, 0, five}, line.c_str(), false},
            {L"saves", {Mode::Menu, 1, 0, five}, line.c_str(), false},
            {L"settings", {Mode::Menu, 2, 0, five}, line.c_str(), false},
            {L"mods", {Mode::Menu, 3, 0, five}, line.c_str(), false},
            {L"quit", {Mode::Menu, 4, 0, five}, line.c_str(), false},
            {L"loading", {Mode::Starting, 0, 3, five}, line.c_str(), false},
            {L"new", {Mode::Menu, 0, 0, five}, L"Playthrough 2  \u00b7  New story", false},
            {L"four", {Mode::Menu, 0, 0, four}, line.c_str(), false},
            {L"warn", {Mode::Menu, 0, 0, five},
             L"Couldn't switch to Playthrough 2: the saves are in use. Start game tries again.", true},
        };
        for (const auto& v : views) {
            g_line = v.line;
            g_line_warn = v.warn;
            draw_menu(a, v.v);
            const std::wstring file = out + L"\\menu-" + size + L"-" + v.name + L".bmp";
            check(write_bmp(file, a.back.bits, a.back.w, a.back.h), utf8(file_name(file)).c_str());
            const Layout l = layout_for(a, s[1], v.v.rows);
            for (int i = 0; i + 1 < v.v.rows.n; ++i)
                check(row_rect(l, i).bottom <= row_rect(l, i + 1).top, "the rows (and the line) don't overlap");
        }
        g_line.clear();
        g_line_warn = false;
        SavesView sv;
        sv.names = {L"Playthrough 1", L"Playthrough 2"};
        sv.details = {L"A Quiet Beginning  \u00b7  12% story  \u00b7  today 14:05",
                      L"No saves yet: a new story"};
        sv.current = 0;
        const struct {
            const wchar_t* name;
            int selected, current, editing;
        } pages[] = {
            {L"page", 0, 0, -1},
            {L"page-2", 1, 0, -1},
            {L"page-new", 2, 0, -1},
            {L"page-back", 3, 0, -1},
            {L"page-rename", 0, 0, 0},
        };
        for (const auto& pg : pages) {
            SavesView v = sv;
            v.selected = pg.selected;
            v.current = pg.current;
            v.editing = pg.editing;
            v.edit = L"Lucia\u2019s ru";
            draw_saves(a, v);
            const std::wstring file = out + L"\\saves-" + size + L"-" + pg.name + L".bmp";
            check(write_bmp(file, a.back.bits, a.back.w, a.back.h), utf8(file_name(file)).c_str());
        }
        // Ctrl+A while renaming: the name on a coral box, no caret.
        {
            int first = 0;
            const PageLayout pl = page_layout(a, s[1], 4, 0, &first);
            const int cy = pl.top[0] + pl.row_h / 2;
            SavesView v = sv;
            v.selected = 0;
            v.editing = 0;
            v.edit = L"Lucia\u2019s ru";
            v.caret = true;
            HGDIOBJ was = SelectObject(a.back.dc, a.list_font);
            const int caret_x = pl.left + text_width(a.back.dc, a.list_font, v.edit) + int(std::lround(5 * pl.s)) + 1;
            SelectObject(a.back.dc, was);
            auto at = [&](int x, int y) {
                const uint8_t* p = a.back.bits + (size_t(y) * a.back.w + x) * 4;
                return std::array<int, 3>{p[2], p[1], p[0]};
            };
            draw_saves(a, v);
            const auto plain = at(pl.left - 2, cy), caret_on = at(caret_x, cy);
            v.all = true;
            draw_saves(a, v);
            const auto picked = at(pl.left - 2, cy), caret_off = at(caret_x, cy);
            const std::wstring file = out + L"\\saves-" + size + L"-page-rename-all.bmp";
            check(write_bmp(file, a.back.bits, a.back.w, a.back.h), utf8(file_name(file)).c_str());
            std::printf("    %s: before the name %d,%d,%d, selected %d,%d,%d; the caret %d,%d,%d, selected %d,%d,%d\n",
                        utf8(size).c_str(), plain[0], plain[1], plain[2], picked[0], picked[1], picked[2], caret_on[0],
                        caret_on[1], caret_on[2], caret_off[0], caret_off[1], caret_off[2]);
            check(picked[0] > plain[0] + 40 && picked[1] > plain[1] + 15, "Ctrl+A: a coral box behind the name");
            check(std::min({caret_on[0], caret_on[1], caret_on[2]}) > 230 && std::min({caret_off[0], caret_off[1], caret_off[2]}) < 200,
                  "the caret: shown while typing, not while the name is selected");
        }
        // Many: the list scrolls.
        SavesView many;
        for (int i = 1; i <= 9; ++i) {
            many.names.push_back(L"Playthrough " + std::to_wstring(i));
            many.details.push_back(L"Somewhere  \u00b7  " + std::to_wstring(i * 9) + L"% story  \u00b7  " +
                                   std::to_wstring(i + 3) + L" Dec");
        }
        many.current = 6;
        many.selected = 7;
        many.top = 0;
        int first = many.top;
        const PageLayout pl = page_layout(a, s[1], 11, many.selected, &first);
        many.top = first;
        std::printf("    %s: page rows %d..%d of 11 shown (first %d)\n", utf8(size).c_str(), pl.first, pl.last, first);
        check(pl.first <= 7 && pl.last >= 7, "the lit row is shown");
        for (int i = pl.first; i < pl.last; ++i)
            check(pl.top[size_t(i)] + pl.h[size_t(i)] <= pl.top[size_t(i + 1)], "the page's rows don't overlap");
        draw_saves(a, many);
        const std::wstring file = out + L"\\saves-" + size + L"-many.bmp";
        check(write_bmp(file, a.back.bits, a.back.w, a.back.h), utf8(file_name(file)).c_str());
    }
    art_free(a);
}

int CALLBACK font_visit(const LOGFONTW* lf, const TEXTMETRICW*, DWORD, LPARAM)
{
    if (std::wcsstr(lf->lfFaceName, L"Bahnschrift") || std::wcsstr(lf->lfFaceName, L"Segoe UI"))
        std::printf("    %s (weight %ld)\n", utf8(lf->lfFaceName).c_str(), lf->lfWeight);
    return 1;
}

}   // namespace

int wmain(int argc, wchar_t** argv)
{
    g_module = GetModuleHandleW(nullptr);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const std::wstring cmd = argc > 1 ? argv[1] : L"";
    // Never the real saves: VODKA's data folder is a made-up one unless the
    // test is given one.
    if (env_var(L"LARP_DATA_DIR").empty()) {
        wchar_t temp[MAX_PATH] = {};
        GetTempPathW(MAX_PATH, temp);
        SetEnvironmentVariableW(L"LARP_DATA_DIR", (std::wstring(temp) + L"start_menu_test_no_data").c_str());
    }
    // For the look's previews: no key hints; another logo height.
    if (env_var(L"STARTMENU_HINTS") == L"none")
        g_hints = Hints::None;
    if (!env_var(L"STARTMENU_LOGO_SHARE").empty())
        g_logo_share = std::clamp(_wtof(env_var(L"STARTMENU_LOGO_SHARE").c_str()), 0.05, 0.5);
    if (cmd == L"render" && argc > 3) {
        test_render(argv[2], argv[3]);
    } else if (cmd == L"classify" && argc > 3) {
        test_classify(argc, argv);
    } else if (cmd == L"imports") {
        test_imports();
    } else if (cmd == L"cards") {
        test_cards();
    } else if (cmd == L"wait") {
        test_wait();
    } else if (cmd == L"card" && argc > 3) {
        test_card(argc, argv);
    } else if (cmd == L"cardlook" && argc > 4) {
        test_card_look(argv[2], argv[3], argv[4], argc > 5 && std::wcscmp(argv[5], L"loading") == 0);
    } else if (cmd == L"look" && argc > 6) {
        test_look(argv[2], argv[3], argv[4], _wtof(argv[5]), argv[6]);
    } else if (cmd == L"highlight" && argc > 3) {
        test_highlight(argv[2], argv[3]);
    } else if (cmd == L"version") {
        test_version(argc, argv);
    } else if (cmd == L"vignette" && argc > 3) {
        test_vignette(argv[2], argv[3]);
    } else if (cmd == L"stage" && argc > 3) {
        test_stage(argv[2], argv[3]);
        return 0;
    } else if (cmd == L"flow" && argc > 3) {
        // On the desktop, cloaked: an off-screen window's picture isn't drawn anew.
        POINT at{100, 100};
        g_test_cloak = true;
        if (argc > 5) {
            at = POINT{_wtoi(argv[4]), _wtoi(argv[5])};
            g_test_cloak = argc > 6 && std::wcscmp(argv[6], L"cloak") == 0;
        }
        test_flow(argv[2], argv[3], at);
    } else if (cmd == L"pt-store") {
        test_pt_store();
    } else if (cmd == L"pt-flow" && argc > 3) {
        POINT at{100, 100};
        g_test_cloak = true;
        test_pt_flow(argv[2], argv[3], at);
    } else if (cmd == L"pt-fake" && argc > 2) {   // made-up saves for a dry run (stage): %TEMP%\<leaf>\data
        std::wstring game;
        uint64_t now = 0;
        std::printf("made-up saves in %s\n", utf8(fake_data(argv[2], &game, &now)).c_str());
        return 0;
    } else if (cmd == L"pt-render" && argc > 3) {
        test_pt_render(argv[2], argv[3]);
    } else if (cmd == L"mmdraw" && argc > 3) {
        test_mm_draw(argv[2], argv[3]);
    } else if (cmd == L"fonts") {
        HDC dc = GetDC(nullptr);
        LOGFONTW lf{};
        lf.lfCharSet = DEFAULT_CHARSET;
        EnumFontFamiliesExW(dc, &lf, &font_visit, 0, 0);
        ReleaseDC(nullptr, dc);
    } else {
        std::printf("start_menu_test render <folder> <out> | classify <black|navy|start|other> <pictures> | imports | "
                    "cards | wait | card <yes|no> <pictures> | cardlook <folder> <picture> <out.bmp> [loading] | "
                    "flow <folder> start|quit|click|pad|card|wait|wait-blink|wait-back|wait-quit|wait-stuck|"
                    "wait-other|wait-dark|wait-lost|wait-fails|wait-late|wait-none|wait-race|mods|mods-old|mods-late|mods-real [x y [cloak]] | "
                    "version [vodka.exe] | mmdraw <folder> <out> | pt-store | pt-flow <folder> new|pick|wait | "
                    "pt-render <folder> <out> | "
                    "fonts\n");
        return 2;
    }
    std::printf("%s\n", g_failed ? "FAILED" : "all passed");
    return g_failed ? 1 : 0;
}

#endif
