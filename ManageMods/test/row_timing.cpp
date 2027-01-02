// A stand-in VISE for ManageMods.asi (Mod Settings 1.0.1 on): when the pause menu row is
// added, and (2.0.1) that an Accept VISE gives the row while the game runs
// goes on to the game; (3.2.0) the Quit row below it (Save & Quit until
// 3.7.0), end to end with a stand-in game: its natives, a saves folder, the
// overlay and a window for the close; (3.5.3) that a mod turned off in the
// start menu stays off when it puts its files back; (3.7.0) that Quit without
// saving ignores the run's autosaves, with saves as VODKA keeps them; (3.7.1)
// that both rows stay in the pause menu itself with VISE 0.9.8, and are there
// with the versions before it; (3.9.0) what the game's window says while the
// page or Quit's popup is up, and their keys with a mod in VODKA's place; (3.10.0) a mod's own line in the pause menu, the
// page it opens, and the rows' pictures as VISE is asked for them. The plugin looks at VODKA's saves as it starts, so every part has a data folder
// of this test's: never the player's own. Usage: row_timing.exe <ManageMods.asi> [1 or 2]
// (one half of it, so that both can run at the same time: 1 to 7l and 8; 7m
// on).
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <vise.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <string>
#include <tuple>
#include <vector>

#define MM_VERSION "3.10.1"      // the version under test: its name at VISE, and in the log

namespace {

struct Fake {
    std::vector<std::string> log;
    // Which VISE: from 0.9.8 on, a row without the flag goes to the VISE
    // Plugins page; before it, a row with any flag is refused.
    bool vise098 = true;
    bool quit_icon = true;      // from 0.9.7 on: the game's own picture for Quit (index 6 of the stock ones)
    int others = 0;             // rows of other plugins in the pause menu: VISE has room for four of all
    std::string taken;          // the name of one of them: VISE has each name once
    int attempts = 0;           // register_pause_entry calls
    int added = 0;              // ... that VISE took
    int removed = 0;            // unregister_pause_entry of a row that was there
    vise_status_t refuse = VISE_OK;
    vise_handle_t entry{};
    std::string label;
    vise_tick_fn tick = nullptr;
    void* tick_user = nullptr;
    vise_pause_select_fn on_select = nullptr;
    void* select_user = nullptr;
    bool frames = false;        // GET_FRAME_COUNT answers (else: unavailable)
    uint32_t frame = 1000;
    int pages = 0;              // set_pause_page_active(..., 1) calls
    // Events (2.1.0): subscriptions, what was sent, unsubscriptions.
    struct Sub {
        std::string name;
        vise_event_fn fn;
        void* user;
    };
    std::vector<Sub> subs;
    struct Sent {
        std::string name, payload;
        uint32_t flags;
    };
    std::vector<Sent> sent;
    int unsubscribed = 0;
    // The rows VISE took, in order (3.2.0: Mods, then Quit; 3.10.0: a mod's own line first).
    // label, entry and on_select above are the first one's.
    struct Row {
        std::string label;
        vise_handle_t entry{};
        vise_pause_select_fn on_select = nullptr;
        vise_pause_command_fn on_command = nullptr;
        void* user = nullptr;
        bool itself = true;     // in the pause menu itself (else on the VISE Plugins page)
        uint32_t icon_kind = 0, icon_index = 0;
        bool there = true;      // not taken out again
    };
    std::vector<Row> rows;
    int unpages = 0;            // set_pause_page_active(..., 0) calls
    int returns = 0;            // return_to_pause_entry calls
    uint32_t paged = 0, returned = 0;   // the entry of the last set_pause_page_active(..., 1), of the last return_to_pause_entry
    vise_hud_fn hud = nullptr;
    void* hud_user = nullptr;
    vise_key_fn key = nullptr;
    void* key_user = nullptr;
    // Quit's natives: the player, what the game is up to, the save.
    bool game = false;          // they answer (else: unavailable)
    int32_t wanted = 0;
    int32_t fighting = 0;
    bool mission = false;
    uint64_t save_answer = 1;   // MISC::_REQUEST_SCRIPT_SAVE's
    int save_asked = 0;
    uint64_t writes = 7;        // VISE's count of story saves
    std::vector<std::string> texts;   // drawn on the overlay since cleared
    int closes = 0;             // WM_CLOSE to the stand-in game's window
} g;

int failed = 0;

void check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (ok)
        return;
    ++failed;
    for (std::size_t i = g.log.size() > 6 ? g.log.size() - 6 : 0; i < g.log.size(); ++i)
        std::printf("    the log's end: %s\n", g.log[i].c_str());
}

bool logged(const char* text)
{
    for (const auto& line : g.log)
        if (line.find(text) != std::string::npos)
            return true;
    return false;
}

int count_logged(const char* text)
{
    int n = 0;
    for (const auto& line : g.log)
        n += line.find(text) != std::string::npos ? 1 : 0;
    return n;
}

void VISE_CALL f_log(void*, vise_log_level_t level, vise_str_view_t m)
{
    g.log.emplace_back(std::string(level >= VISE_LOG_WARN ? "W " : "I ") + std::string(m.data, m.len));
}
vise_status_t VISE_CALL f_register_tick(void*, vise_tick_fn fn, void* user, vise_handle_t* out)
{
    g.tick = fn;
    g.tick_user = user;
    *out = {101, 1};
    return VISE_OK;
}
vise_status_t VISE_CALL f_unregister_tick(void*, vise_handle_t)
{
    g.tick = nullptr;
    return VISE_OK;
}
vise_status_t VISE_CALL f_query_capability(void*, vise_str_view_t name, int32_t* present)
{
    *present = std::string(name.data, name.len) == "pause_menu" ? 1 : 0;
    return VISE_OK;
}
vise_status_t VISE_CALL f_invoke_native(void*, uint64_t hash, vise_native_ctx_v1* call)
{
    if (g.frames && hash == 0x030EFF3E882056A7ull) {   // MISC::GET_FRAME_COUNT
        call->returns[0] = g.frame;
        call->return_count = 1;
        return VISE_OK;
    }
    if (!g.game)
        return VISE_ERR_UNAVAILABLE;
    const auto one = [call](uint64_t v) {
        call->returns[0] = v;
        call->return_count = 1;
        return VISE_OK;
    };
    switch (hash) {
    case 0x6471F11FF69D8A77ull:   // PLAYER::PLAYER_PED_ID ->h
        call->returns[0] = 0x1234;
        call->returns[1] = 0x5678;
        call->return_count = 2;
        return VISE_OK;
    case 0xF6740262543ACD06ull:   // PLAYER::GET_PLAYER_WANTED_LEVEL h->i32
        return call->arg_count == 2 && call->args[0] == 0x1234 && call->args[1] == 0x5678
                   ? one(static_cast<uint64_t>(static_cast<int64_t>(g.wanted)))
                   : VISE_ERR_INVALID_ARG;
    case 0x72FB8748ABF848D7ull:   // PED::COUNT_PEDS_IN_COMBAT_WITH_TARGET h,u32->i32
        return call->arg_count == 3 ? one(static_cast<uint64_t>(static_cast<int64_t>(g.fighting))) : VISE_ERR_INVALID_ARG;
    case 0x98670C68D163C034ull:   // PLAYER::IS_PLAYER_DEAD i32->b
    case 0x7736AFC7CCE82124ull:   // PED::IS_PED_DEAD_OR_DYING h,b->b
    case 0x9C3A7C8B37E7C516ull:   // PLAYER::IS_PLAYER_BEING_ARRESTED h,b->b
    case 0x5729033625EDA6F2ull:   // ANIMSCENE::_IS_CUTSCENE_PLAYING ->b
    case 0xF5B05E48C919637Eull:   // MISC::_IS_SAVE_IN_PROGRESS ->b
        return one(0);
    case 0x5649534553544F02ull:   // VISE::_IS_MISSION_ACTIVE ->b
        return one(g.mission ? 1 : 0);
    case 0x5649534553544F04ull:   // VISE::_STORY_SAVE_WRITE_COUNT ->u64
        return one(g.writes);
    case 0x6C660BB25792A0F9ull: {   // ENTITY::GET_ENTITY_COORDS h,b->v3: x and y in the first slot, z in the second
        if (call->arg_count != 3 || call->args[0] != 0x1234 || call->args[1] != 0x5678)
            return VISE_ERR_INVALID_ARG;
        const float x = 1.5f, y = -2.0f, z = 30.3f;
        uint32_t bx, by, bz;
        std::memcpy(&bx, &x, 4);
        std::memcpy(&by, &y, 4);
        std::memcpy(&bz, &z, 4);
        call->returns[0] = static_cast<uint64_t>(bx) | (static_cast<uint64_t>(by) << 32);
        call->returns[1] = bz;
        call->return_count = 2;
        return VISE_OK;
    }
    case 0x3D4E6E6637D30DF7ull:   // CLOCK::GET_CLOCK_HOURS ->i32
        return one(14);
    case 0x47DC2440B1E9DDCEull:   // CLOCK::GET_CLOCK_MINUTES ->i32
        return one(5);
    case 0xC558FB942845F764ull:   // MISC::_REQUEST_SCRIPT_SAVE ->b
        ++g.save_asked;
        return one(g.save_answer);
    default: return VISE_ERR_UNAVAILABLE;
    }
}
vise_status_t VISE_CALL f_register_hud(void*, vise_hud_fn fn, void* user, vise_handle_t* out)
{
    g.hud = fn;
    g.hud_user = user;
    *out = {102, 1};
    return VISE_OK;
}
vise_status_t VISE_CALL f_unregister_hud(void*, vise_handle_t) { return VISE_OK; }
vise_status_t VISE_CALL f_register_key(void*, vise_key_fn fn, void* user, vise_handle_t* out)
{
    g.key = fn;
    g.key_user = user;
    *out = {103, 1};
    return VISE_OK;
}
vise_status_t VISE_CALL f_unregister_key(void*, vise_handle_t) { return VISE_OK; }
vise_status_t VISE_CALL f_register_pause_entry(void*, const vise_pause_entry_desc_v1* desc, vise_handle_t* out)
{
    *out = {};
    ++g.attempts;
    // VISE's own check, first of all: 0.9.8 knows one flag, those before it none.
    if ((desc->flags & ~(g.vise098 ? 1u : 0u)) != 0u)
        return VISE_ERR_INVALID_ARG;
    if (g.refuse != VISE_OK)
        return g.refuse;
    if (desc->icon_kind == VISE_PAUSE_ICON_STOCK && desc->icon_index > (g.quit_icon ? 6u : 5u))
        return VISE_ERR_INVALID_ARG;
    if (!g.taken.empty() && g.taken == std::string(desc->label.data, desc->label.len))
        return VISE_ERR_ALREADY_REGISTERED;
    if (g.others + std::count_if(g.rows.begin(), g.rows.end(), [](const Fake::Row& r) { return r.there; }) >= 4)
        return VISE_ERR_OUT_OF_MEMORY;
    ++g.added;
    *out = {200u + static_cast<uint32_t>(g.added), 7};
    g.rows.push_back({std::string(desc->label.data, desc->label.len), *out, desc->on_select, desc->on_command, desc->user,
                      !g.vise098 || desc->flags == 1u, desc->icon_kind, desc->icon_index});
    if (g.added == 1) {
        g.label.assign(desc->label.data, desc->label.len);
        g.on_select = desc->on_select;
        g.select_user = desc->user;
        g.entry = *out;
    }
    return VISE_OK;
}
vise_status_t VISE_CALL f_unregister_pause_entry(void*, vise_handle_t handle)
{
    for (auto& r : g.rows) {
        if (handle.id == r.entry.id && handle.generation == r.entry.generation && handle.id != 0) {
            g.removed += r.there ? 1 : 0;
            r.there = false;
        }
    }
    return VISE_OK;
}
vise_status_t VISE_CALL f_set_pause_page_active(void*, vise_handle_t entry, int32_t active)
{
    g.paged = active ? entry.id : g.paged;
    g.pages += active ? 1 : 0;
    g.unpages += active ? 0 : 1;
    return VISE_OK;
}
vise_status_t VISE_CALL f_return_to_pause_entry(void*, vise_handle_t entry)
{
    g.returned = entry.id;
    ++g.returns;
    return VISE_OK;
}

// The overlay: what is written is kept; words are 0.4 their size wide a letter
// (a little more than the game's font).
void VISE_CALL d_rect(void*, float, float, float, float, float, float, float, float, float) {}
void VISE_CALL d_outline(void*, float, float, float, float, float, float, float, float, float, float) {}
void VISE_CALL d_line(void*, float, float, float, float, float, float, float, float, float) {}
void VISE_CALL d_text(void*, float, float, vise_str_view_t s, float, float, float, float, float, int32_t)
{
    g.texts.emplace_back(s.data, s.len);
}
void VISE_CALL d_measure(void*, vise_str_view_t s, float scale, float* w, float* h)
{
    *w = static_cast<float>(s.len) * 8.0f * scale;
    *h = 16.0f * scale;
}
void VISE_CALL d_text_px(void*, float, float, vise_str_view_t s, float, int32_t, float, float, float, float, int32_t)
{
    g.texts.emplace_back(s.data, s.len);
}
void VISE_CALL d_measure_px(void*, vise_str_view_t s, float size, int32_t, float* w, float* h)
{
    *w = static_cast<float>(s.len) * size * 0.4f;
    *h = size;
}

vise_draw_api_v1 make_draw()
{
    vise_draw_api_v1 d{};
    d.size = sizeof d;
    d.viewport_width = 1920.0f;
    d.viewport_height = 1080.0f;
    d.draw_rect = &d_rect;
    d.draw_rect_outline = &d_outline;
    d.draw_line = &d_line;
    d.draw_text = &d_text;
    d.measure_text = &d_measure;
    d.draw_text_px = &d_text_px;
    d.measure_text_px = &d_measure_px;
    return d;
}

// Whether `text` was drawn: in one piece, or wrapped over lines (drawn one
// after another, the lines joined by a space).
bool drew(const char* text)
{
    std::string all;
    for (const auto& s : g.texts)
        all += (all.empty() ? "" : " ") + s;
    return all.find(text) != std::string::npos;
}

void print_drawn(const char* what)
{
    std::printf("    drawn (%s):", what);
    for (const auto& s : g.texts)
        std::printf(" [%s]", s.c_str());
    std::printf("\n");
}

// The stand-in game's window: the close comes to it.
LRESULT CALLBACK game_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_CLOSE) {
        ++g.closes;
        return 0;   // stays: the test closes it
    }
    return DefWindowProcW(w, msg, wp, lp);
}

void pump()
{
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        DispatchMessageW(&msg);
}
vise_status_t VISE_CALL f_subscribe_event(void*, vise_str_view_t name, vise_event_fn fn, void* user,
                                          vise_handle_t* out)
{
    g.subs.push_back({std::string(name.data, name.len), fn, user});
    *out = {300u + static_cast<uint32_t>(g.subs.size()), 1};
    return VISE_OK;
}
vise_status_t VISE_CALL f_unsubscribe_event(void*, vise_handle_t)
{
    ++g.unsubscribed;
    return VISE_OK;
}
vise_status_t VISE_CALL f_emit_event(void*, vise_str_view_t name, vise_str_view_t payload, uint32_t flags)
{
    g.sent.push_back({std::string(name.data, name.len),
                      payload.data ? std::string(payload.data, payload.len) : std::string(), flags});
    return VISE_OK;
}

// Gives the plugin's subscription of `name` the event (as VISE's script thread does).
bool deliver(const char* name, const std::string& payload)
{
    for (const auto& s : g.subs) {
        if (s.name == name) {
            s.fn(s.user, {name, std::strlen(name)}, {payload.data(), payload.size()});
            return true;
        }
    }
    return false;
}

bool write(const std::wstring& path, const std::string& bytes)
{
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return false;
    DWORD wrote = 0;
    const bool ok = WriteFile(f, bytes.data(), static_cast<DWORD>(bytes.size()), &wrote, nullptr) && wrote == bytes.size();
    CloseHandle(f);
    return ok;
}

// ---- saves as VODKA keeps them (3.7.0)

bool make_all(const std::wstring& folder)
{
    if (GetFileAttributesW(folder.c_str()) != INVALID_FILE_ATTRIBUTES)
        return true;
    const auto slash = folder.find_last_of(L'\\');
    return slash != std::wstring::npos && make_all(folder.substr(0, slash)) && CreateDirectoryW(folder.c_str(), nullptr);
}

// What is in a folder, sorted.
std::vector<std::wstring> names(const std::wstring& folder)
{
    std::vector<std::wstring> out;
    WIN32_FIND_DATAW f{};
    const HANDLE h = FindFirstFileW((folder + L"\\*").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE)
        return out;
    do {
        const std::wstring name = f.cFileName;
        if (name != L"." && name != L"..")
            out.push_back(name);
    } while (FindNextFileW(h, &f));
    FindClose(h);
    std::sort(out.begin(), out.end());
    return out;
}

// Deletes a folder of this test's own (%TEMP%\row_timing_...) with what is in it.
void clear(const std::wstring& folder)
{
    if (folder.find(L"\\row_timing_") == std::wstring::npos)
        return;
    for (const std::wstring& name : names(folder)) {
        const std::wstring path = folder + L"\\" + name;
        if (GetFileAttributesW(path.c_str()) & FILE_ATTRIBUTE_DIRECTORY)
            clear(path);
        else
            DeleteFileW(path.c_str());
    }
    RemoveDirectoryW(folder.c_str());
}

std::string read(const std::wstring& path)
{
    std::string out;
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, 7, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return out;
    char some[4096];
    DWORD got = 0;
    while (ReadFile(f, some, sizeof some, &got, nullptr) && got)
        out.append(some, got);
    CloseHandle(f);
    return out;
}

unsigned long long unix_of(const FILETIME& f)
{
    return (((static_cast<unsigned long long>(f.dwHighDateTime) << 32) | f.dwLowDateTime) - 116444736000000000ull) / 10000000ull;
}

unsigned long long unix_now()
{
    FILETIME f{};
    GetSystemTimeAsFileTime(&f);
    return unix_of(f);
}

// When this process (the stand-in game) was started.
unsigned long long started()
{
    FILETIME made{}, a{}, b{}, c{};
    GetProcessTimes(GetCurrentProcess(), &made, &a, &b, &c);
    return unix_of(made);
}

// A save: the data, the header (when it was made, its title), the scene, how
// many, and the manifest with their names.
void put_save(const std::wstring& container, unsigned version, unsigned long long when, const std::wstring& title, char fill)
{
    const std::wstring v = container + L"\\v" + std::to_wstring(version);
    make_all(v);
    std::string header(296, '\0'), manifest;
    std::memcpy(&header[0x10], &when, 8);
    for (std::size_t i = 0; i < title.size(); ++i) {
        header[0x24 + i * 2] = static_cast<char>(title[i] & 0xFF);
        header[0x25 + i * 2] = static_cast<char>(title[i] >> 8);
    }
    const std::string name = container.find(L"SARC0015") != std::wstring::npos ? "SARC0015" : "SARC0000";
    for (const std::string& s : {name, name, std::string("Save Game Data"), std::string("Save Game Header"),
                                 std::string("VISE Street Scene")}) {
        const uint32_t n = static_cast<uint32_t>(s.size());
        manifest.append(reinterpret_cast<const char*>(&n), 4);
        manifest += s;
    }
    write(v + L"\\0", std::string(2000 + version, fill));
    write(v + L"\\1", header);
    write(v + L"\\2", "{}");
    write(v + L"\\blobs", std::string("\3\0\0\0", 4));
    write(v + L"\\manifest", manifest);
}

int g_ctx = 0;

vise_host_api_v1 make_host(bool with_tick)
{
    vise_host_api_v1 h{};
    h.size = sizeof h;
    h.abi_major = VISE_ABI_MAJOR;
    h.abi_minor = VISE_ABI_MINOR;
    h.ctx = &g_ctx;
    h.log = &f_log;
    h.register_tick = with_tick ? &f_register_tick : nullptr;
    h.unregister_tick = &f_unregister_tick;
    h.query_capability = &f_query_capability;
    h.invoke_native = &f_invoke_native;
    h.register_hud = &f_register_hud;
    h.unregister_hud = &f_unregister_hud;
    h.register_key = &f_register_key;
    h.unregister_key = &f_unregister_key;
    h.register_pause_entry = &f_register_pause_entry;
    h.unregister_pause_entry = &f_unregister_pause_entry;
    h.set_pause_page_active = &f_set_pause_page_active;
    h.return_to_pause_entry = &f_return_to_pause_entry;
    return h;
}

using InitFn = vise_status_t(VISE_CALL*)(const vise_host_api_v1*, vise_plugin_info_v1*);
using ShutdownFn = void(VISE_CALL*)(const vise_host_api_v1*);

} // namespace

// The keys and mouse buttons of whoever uses the PC meanwhile are none of the
// plugin's business here: its GetAsyncKeyState answers "up", always (a key held
// at the wrong moment made a part fail). HELD_KEY=<virtual key> answers "down"
// for that one, to see such a failure; g_held is one the test itself holds.
int g_held = 0;
SHORT WINAPI no_real_key(int vk)
{
    if (g_held && vk == g_held)
        return static_cast<SHORT>(0x8000);
    static const int held = [] {
        wchar_t text[16] = {};
        return GetEnvironmentVariableW(L"HELD_KEY", text, 16) ? static_cast<int>(std::wcstol(text, nullptr, 0)) : 0;
    }();
    return held && vk == held ? static_cast<SHORT>(0x8000) : static_cast<SHORT>(0);
}

// True: `plugin` (loaded) asks no_real_key from now on.
bool no_real_keys(HMODULE plugin)
{
    auto* base = reinterpret_cast<uint8_t*>(plugin);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress)
        return false;
    for (auto* d = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); d->Name; ++d) {
        const auto* names = reinterpret_cast<const IMAGE_THUNK_DATA64*>(base + d->OriginalFirstThunk);
        auto* slots = reinterpret_cast<IMAGE_THUNK_DATA64*>(base + d->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++slots) {
            if (names->u1.Ordinal & IMAGE_ORDINAL_FLAG64)
                continue;
            const auto* by_name = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData);
            if (std::strcmp(reinterpret_cast<const char*>(by_name->Name), "GetAsyncKeyState") != 0)
                continue;
            DWORD was = 0;
            if (!VirtualProtect(slots, sizeof(*slots), PAGE_READWRITE, &was))
                return false;
            slots->u1.Function = reinterpret_cast<ULONGLONG>(&no_real_key);
            VirtualProtect(slots, sizeof(*slots), was, &was);
            return true;
        }
    }
    return false;
}

int wmain(int argc, wchar_t** argv)
{
    if (argc < 2) {
        std::printf("usage: row_timing.exe <ManageMods.asi> [1 or 2: one half of it]\n");
        return 2;
    }
    const bool half1 = argc < 3 || argv[2][0] == L'1', half2 = argc < 3 || argv[2][0] == L'2';
    // VODKA's data folder for every part: an empty one of this test's (the
    // plugin reads the saves as it starts, and copies the autosave).
    wchar_t temp_folder[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, temp_folder);
    const std::wstring no_saves = std::wstring(temp_folder) + L"row_timing_none" + std::to_wstring(GetCurrentProcessId());
    clear(no_saves);
    make_all(no_saves);
    if (!SetEnvironmentVariableW(L"LARP_DATA_DIR", no_saves.c_str())) {
        std::printf("FAIL the test's own data folder: nothing is run\n");
        return 1;
    }
    HMODULE m = LoadLibraryW(argv[1]);
    check(m != nullptr, "plugin loads");
    if (!m)
        return 1;
    check(no_real_keys(m), "the PC's own keys and mouse buttons don't count in this test");
    const auto init = reinterpret_cast<InitFn>(GetProcAddress(m, "vise_plugin_init"));
    const auto shutdown = reinterpret_cast<ShutdownFn>(GetProcAddress(m, "vise_plugin_shutdown"));
    check(init && shutdown, "plugin exports init and shutdown");
    if (!init || !shutdown)
        return 1;

    // 1. With a script tick: no row at load; the first tick adds it, once.
    if (half1) {
        g = Fake{};
        const auto host = make_host(true);
        vise_plugin_info_v1 info{};
        check(init(&host, &info) == VISE_OK, "1: init");
        check(std::string(info.version.data, info.version.len) == MM_VERSION, "1: version " MM_VERSION);
        check(g.attempts == 0, "1: no row while VISE loads the plugin");
        check(logged("joins the pause menu, below Settings, with \"Quit\" below it, once the game has loaded"),
              "1: the log says it waits, and Quit with it");
        check(!logged("Quit without saving"), "1: nothing left to do from the last Quit without saving");
        check(g.tick != nullptr, "1: a script tick is registered");
        if (g.tick)
            g.tick(g.tick_user, 0.016);
        check(g.added == 2 && g.rows.size() == 2 && g.rows[0].label == "Mods" && g.rows[1].label == "Quit",
              "1: the first tick adds the row \"Mods\", then \"Quit\" below it");
        check(g.rows.size() == 2 && g.rows[0].icon_kind == VISE_PAUSE_ICON_DEFAULT &&
                  g.rows[1].icon_kind == VISE_PAUSE_ICON_STOCK && g.rows[1].icon_index == 6,
              "1: Quit with the game's own picture for it, where the rows keep theirs");
        check(!logged("the pause menu's rows keep their icons"), "1: that is seen to a frame later");
        check(g.rows.size() == 2 && g.rows[0].itself && g.rows[1].itself,
              "1: VISE 0.9.8: both are in the pause menu itself, not on its VISE Plugins page");
        check(logged("\"Mods\" is in the pause menu now"), "1: the log says it is there");
        check(logged("\"Quit\" is in the pause menu now, below \"Mods\""), "1: ... and Quit below it");
        check(count_logged("W [ManageMods] this run's autosaves stay on Quit without saving: the game's saves folder wasn't found") == 1,
              "1: no saves folder: the log says that no autosave can be ignored");
        for (int i = 0; i < 5 && g.tick; ++i)
            g.tick(g.tick_user, 0.016);
        check(g.attempts == 2, "1: later ticks add nothing");
        check(count_logged("the pause menu's rows keep their icons: this VISE has no hooks for plugins") == 1,
              "1: no icons where VISE lets plugins into the game's code: this one doesn't, and the log says so, once");
        shutdown(&host);
        check(g.removed == 2, "1: shutdown removes both rows");
    }
    // 1b. VISE 0.9.7 and older refuse a row with a flag: it's given again without. Older ones have no picture for Quit
    //     either: it gets the usual one.
    if (half1) {
        g = Fake{};
        g.vise098 = false;
        g.quit_icon = false;
        const auto host = make_host(true);
        vise_plugin_info_v1 info{};
        check(init(&host, &info) == VISE_OK, "1b: init (VISE before 0.9.8)");
        for (int i = 0; i < 5 && g.tick; ++i)
            g.tick(g.tick_user, 0.016);
        check(g.added == 2 && g.rows.size() == 2 && g.rows[0].label == "Mods" && g.rows[1].label == "Quit" &&
                  g.rows[1].icon_kind == VISE_PAUSE_ICON_DEFAULT,
              "1b: both rows are there: \"Mods\", then \"Quit\", with the usual picture");
        check(g.attempts == 6, "1b: each asked for with the flag and without, Quit's picture too, and later ticks add nothing");
        check(!logged("refused") && logged("\"Mods\" is in the pause menu now") &&
                  logged("\"Quit\" is in the pause menu now, below \"Mods\""),
              "1b: the log says that they are there, and nothing of a refusal");
        shutdown(&host);
        check(g.removed == 2, "1b: shutdown removes both rows");
    }
    // 2. Without a script tick: the row is added at load, as in 1.0.0.
    if (half1) {
        g = Fake{};
        const auto host = make_host(false);
        vise_plugin_info_v1 info{};
        check(init(&host, &info) == VISE_OK, "2: init");
        check(g.added == 1 && g.label == "Mods", "2: no tick: the row is added at load, not Quit");
        check(g.rows.size() == 1 && g.rows[0].itself, "2: ... in the pause menu itself");
        check(logged("is in the pause menu, below Settings"), "2: the log says it is there");
        check(logged("Quit isn't added"), "2: ... and that Quit isn't (it saves on the tick)");
        shutdown(&host);
        check(g.removed == 1, "2: shutdown removes the row");
    }
    // 2b. The same with VISE before 0.9.8.
    if (half1) {
        g = Fake{};
        g.vise098 = false;
        const auto host = make_host(false);
        vise_plugin_info_v1 info{};
        check(init(&host, &info) == VISE_OK && g.added == 1 && g.attempts == 2 && g.label == "Mods",
              "2b: no tick, VISE before 0.9.8: the row is added at load");
        shutdown(&host);
        check(g.removed == 1, "2b: shutdown removes the row");
    }
    // 3. Shut down before the first tick, then a tick a moment later: no row.
    if (half1) {
        g = Fake{};
        const auto host = make_host(true);
        vise_plugin_info_v1 info{};
        check(init(&host, &info) == VISE_OK, "3: init");
        const vise_tick_fn tick = g.tick;
        void* const user = g.tick_user;
        shutdown(&host);
        check(g.attempts == 0 && g.removed == 0, "3: shutdown before a tick: nothing to remove");
        if (tick)
            tick(user, 0.016);
        check(g.attempts == 0 && !logged("refused"), "3: a tick past shutdown adds no row");
    }
    // 4. VISE refuses the row at the first tick: one warning, no retries.
    if (half1) {
        g = Fake{};
        g.refuse = VISE_ERR_OUT_OF_MEMORY;
        const auto host = make_host(true);
        vise_plugin_info_v1 info{};
        check(init(&host, &info) == VISE_OK, "4: init");
        for (int i = 0; i < 4 && g.tick; ++i)
            g.tick(g.tick_user, 0.016);
        check(g.attempts == 2, "4: one attempt a row");
        check(count_logged("VISE refused the pause menu row (") == 1 && count_logged("VISE refused the Quit row (") == 1,
              "4: one warning a row");
        shutdown(&host);
        check(g.removed == 0, "4: no row to remove");
        // Refused with and without the flag: that's all, and the log says so.
        g = Fake{};
        g.refuse = VISE_ERR_INVALID_ARG;
        const auto host2 = make_host(true);
        check(init(&host2, &info) == VISE_OK, "4: init again");
        for (int i = 0; i < 4 && g.tick; ++i)
            g.tick(g.tick_user, 0.016);
        check(g.attempts == 6 && g.added == 0 && count_logged("VISE refused the pause menu row (") == 1 &&
                  count_logged("VISE refused the Quit row (") == 1,
              "4: refused either way: two attempts a row (Quit: two more without its picture), one warning a row, no more");
        shutdown(&host2);
    }
    // 5. VISE gives the row an Accept while the game runs (it kept the row's
    //    focus after the pause menu closed, and the phone's A came): it goes
    //    on to the game. In the pause menu (the frame count still) the row
    //    opens the page. The page reads an empty mods folder.
    if (half1) {
        wchar_t temp[MAX_PATH] = {};
        GetTempPathW(MAX_PATH, temp);
        const std::wstring mods = std::wstring(temp) + L"row_timing_mods" + std::to_wstring(GetCurrentProcessId());
        CreateDirectoryW(mods.c_str(), nullptr);
        SetEnvironmentVariableW(L"LARP_MODS_DIR", mods.c_str());
        g = Fake{};
        g.frames = true;
        const auto host = make_host(true);
        vise_plugin_info_v1 info{};
        check(init(&host, &info) == VISE_OK, "5: init");
        for (int i = 0; i < 3 && g.tick; ++i) {
            ++g.frame;
            g.tick(g.tick_user, 0.016);
        }
        check(g.added == 2 && g.on_select != nullptr && g.label == "Mods", "5: the row is there (and Quit)");
        if (g.on_select) {
            check(g.on_select(g.select_user, g.entry) == 0, "5: an Accept while the frame count moves goes on to the game");
            check(g.on_select(g.select_user, g.entry) == 0 && g.pages == 0, "5: ... again, and the page stays closed");
            check(count_logged("went on to the game") == 1, "5: the log says so, once");
            g.tick(g.tick_user, 0.016);   // the pause menu: the frame count stands still
            Sleep(400);
            check(g.on_select(g.select_user, g.entry) == 1 && g.pages == 1,
                  "5: once it stood still 0.4 s (the pause menu), the row opens the page");
            check(logged("page opened: 0 mod(s)"), "5: the page opened on the empty mods folder");
        }
        shutdown(&host);
        SetEnvironmentVariableW(L"LARP_MODS_DIR", nullptr);
        RemoveDirectoryW(mods.c_str());
    }
    // 6. Street Scene (2.1.0): the plugin, in a runner's plugins folder,
    //    answers the race script's street_race:hello with its settings from
    //    its storage file (queued: VISE_EVENT_EMIT_DEFERRED), and leaves them
    //    to the phone app while its script is there. A copy of the plugin is
    //    loaded from there (the runner is its folder's folder).
    if (half1) {
        wchar_t temp[MAX_PATH] = {};
        GetTempPathW(MAX_PATH, temp);
        const std::wstring runner = std::wstring(temp) + L"row_timing_runner";
        const std::wstring mods = runner + L"\\mods";
        for (const std::wstring& f : {runner, mods, runner + L"\\plugins", runner + L"\\scripts",
                                      runner + L"\\scripts\\.data"})
            CreateDirectoryW(f.c_str(), nullptr);
        const std::wstring copy = runner + L"\\plugins\\ManageMods.asi";
        const std::wstring json = runner + L"\\scripts\\.data\\street_scene_settings.json";
        const std::wstring app = runner + L"\\scripts\\street_scene_settings.luau";
        CopyFileW(argv[1], copy.c_str(), FALSE);
        write(runner + L"\\scripts\\street_scene.luau", "-- race");
        write(json, "{\"set_accept\":3,\"set_cops\":2,\"set_rivals\":2,\"set_rubber\":false,\"set_sound\":4,\"set_spots\":3}");
        DeleteFileW(app.c_str());
        SetEnvironmentVariableW(L"LARP_MODS_DIR", mods.c_str());
        HMODULE m2 = LoadLibraryW(copy.c_str());
        if (m2)
            no_real_keys(m2);
        check(m2 != nullptr && m2 != m, "6: the plugin's copy in a runner's plugins folder loads");
        const auto init2 = m2 ? reinterpret_cast<InitFn>(GetProcAddress(m2, "vise_plugin_init")) : nullptr;
        const auto shutdown2 = m2 ? reinterpret_cast<ShutdownFn>(GetProcAddress(m2, "vise_plugin_shutdown")) : nullptr;
        if (init2 && shutdown2) {
            g = Fake{};
            g.frames = true;
            auto host = make_host(true);
            host.subscribe_event = &f_subscribe_event;
            host.unsubscribe_event = &f_unsubscribe_event;
            host.emit_event = &f_emit_event;
            vise_plugin_info_v1 info{};
            check(init2(&host, &info) == VISE_OK, "6: init");
            bool hello = false, rep = false;
            for (const auto& s : g.subs) {
                hello = hello || s.name == "street_race:hello";
                rep = rep || s.name == "street_race:rep";
            }
            check(g.subs.size() == 2 && hello && rep, "6: it listens for street_race:hello and street_race:rep");
            check(g.sent.empty(), "6: it sends nothing until asked");
            deliver("street_race:hello", "");
            check(g.sent.size() == 1 && g.sent[0].name == "street_race:settings" &&
                      g.sent[0].payload == "{\"spots\":3,\"rivals\":2,\"accept\":3,\"cops\":2,\"rubber\":false,\"sound\":4}" &&
                      g.sent[0].flags == VISE_EVENT_EMIT_DEFERRED,
                  "6: street_race:hello: the settings from its storage file, queued for the scripts");
            check(logged("Street Scene's race script asked for its settings: sent {\"spots\":3,\"rivals\":2"), "6: the log says so");
            deliver("street_race:rep", "{\"rep\":120,\"tier\":\"Rookie\",\"boss\":false,\"next_name\":\"Street\",\"next_at\":200}");
            DeleteFileW(json.c_str());
            deliver("street_race:hello", "");
            check(g.sent.size() == 2 &&
                      g.sent[1].payload == "{\"spots\":3,\"rivals\":3,\"accept\":2,\"cops\":3,\"rubber\":true,\"sound\":3}" &&
                      logged("(its defaults: no settings file yet)"),
                  "6: no storage file: its phone app's defaults");
            write(app, "-- app");
            deliver("street_race:hello", "");
            check(g.sent.size() == 2 && logged("its phone app (street_scene_settings.luau) sends them"),
                  "6: its phone app's script there: the app sends them, the plugin sends nothing");
            DeleteFileW(app.c_str());
            // The page, in the pause menu (the frame count still): Street Scene's settings there.
            for (int i = 0; i < 2 && g.tick; ++i)
                g.tick(g.tick_user, 0.016);
            Sleep(400);
            check(g.on_select && g.on_select(g.select_user, g.entry) == 1 &&
                      logged("Street Scene (not running): 6 settings"),
                  "6: the page lists Street Scene with its 6 settings");
            shutdown2(&host);
            check(g.unsubscribed == 2, "6: shutdown lets go of both events");
            deliver("street_race:hello", "");
            check(g.sent.size() == 2, "6: an event a moment past shutdown sends nothing");
        }
        SetEnvironmentVariableW(L"LARP_MODS_DIR", nullptr);
        DeleteFileW((runner + L"\\scripts\\street_scene.luau").c_str());
        DeleteFileW(json.c_str());
        for (const std::wstring& f : {runner + L"\\scripts\\.data", runner + L"\\scripts", mods})
            RemoveDirectoryW(f.c_str());
        // The copy stays loaded (pinned) until this test ends; its file goes with the folder on the next run.
    }
    // 7. Quit (3.2.0), end to end with a stand-in game: what it reads
    //    while the game runs, the question and the "can't save" popup in the
    //    pause menu (the frame count still), the save once the pause menu has
    //    closed, the new save in a stand-in saves folder, then the close to
    //    the game's window (a window of this test's, out of sight).
    {
        wchar_t temp[MAX_PATH] = {};
        GetTempPathW(MAX_PATH, temp);
        const std::wstring data = std::wstring(temp) + L"row_timing_data" + std::to_wstring(GetCurrentProcessId());
        const std::wstring box = data + L"\\7952987A\\saves\\0009000000000001\\00000000-0000-0000-0000-00007952987a\\SARC0015~f3ad35e1a05a7da0";
        for (const std::wstring& f : {data, data + L"\\7952987A", data + L"\\7952987A\\saves",
                                      data + L"\\7952987A\\saves\\0009000000000001",
                                      data + L"\\7952987A\\saves\\0009000000000001\\00000000-0000-0000-0000-00007952987a", box,
                                      box + L"\\v5"})
            CreateDirectoryW(f.c_str(), nullptr);
        write(box + L"\\v5\\data", std::string(64, 'a'));
        SetEnvironmentVariableW(L"LARP_DATA_DIR", data.c_str());
        const std::wstring mods = std::wstring(temp) + L"row_timing_mods" + std::to_wstring(GetCurrentProcessId());
        CreateDirectoryW(mods.c_str(), nullptr);
        SetEnvironmentVariableW(L"LARP_MODS_DIR", mods.c_str());
        WNDCLASSW wc{};
        wc.lpfnWndProc = &game_proc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"RowTimingGame";
        RegisterClassW(&wc);
        HWND game = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"RowTimingGame", L"stand-in game", WS_POPUP,
                                    -20000, -20000, 64, 64, nullptr, nullptr, wc.hInstance, nullptr);
        ShowWindow(game, SW_SHOWNOACTIVATE);
        check(game != nullptr, "7: the stand-in game's window");
        const auto draw = make_draw();
        const auto hud = [&] {
            g.texts.clear();
            if (g.hud)
                g.hud(g.hud_user, &draw);
            pump();
        };
        const auto run = [&](int ticks, double dt) {   // the game runs
            for (int i = 0; i < ticks && g.tick; ++i) {
                ++g.frame;
                g.tick(g.tick_user, dt);
                pump();
            }
        };
        const auto press = [&](uint32_t vk) {
            if (g.key) {
                g.key(g.key_user, vk, 1, 0);
                g.key(g.key_user, vk, 0, 0);
            }
        };
        const auto quit_row = [&]() -> const Fake::Row* { return g.rows.size() == 2 ? &g.rows[1] : nullptr; };
        const auto start = [&](const auto& set) {
            g = Fake{};
            g.frames = true;
            g.game = true;
            set();
            return make_host(true);
        };

        // a. All calm: it asks first; Save & Quit; the pause menu is closed by
        //    hand (this test is not in front: no key goes to it); the save;
        //    the save on disk; the close.
        if (half1) {
            auto host = start([] {});
            vise_plugin_info_v1 info{};
            check(init(&host, &info) == VISE_OK, "7a: init");
            run(12, 0.016);
            check(logged("Quit reads: wanted 0, fighting 0 (the player at 1.5, -2.0, 30.3; the game's clock 14:05)"),
                  "7a: what it reads while the game runs, logged, with where the player is");
            Sleep(400);   // the pause menu: no ticks
            const Fake::Row* row = quit_row();
            check(row && row->on_select(row->user, row->entry) == 1 && g.pages == 1,
                  "7a: in the pause menu, Quit opens its popup");
            check(logged("Quit picked: wanted 0, fighting 0; asks first; this run's autosaves can't be ignored: the autosave "
                         "there was as the game started can't be read"),
                  "7a: the log says it asks first (and that this stand-in autosave, without a manifest, can't be read)");
            check(row && row->on_command && row->on_command(row->user, row->entry, nullptr) == 1,
                  "7a: the pause menu's commands go to the popup");
            vise_pause_command_v1 cmd{};
            cmd.size = sizeof cmd;
            cmd.kind = VISE_PAUSE_CMD_UNKNOWN;
            cmd.event_rva = 0x6318180;
            check(row && row->on_command(row->user, row->entry, &cmd) == 1, "7a: ... any of them");
            hud();
            check(drew("QUIT THE GAME? Save & Quit Quit without saving Cancel Saves where you are, then closes the game.") &&
                      !drew("Enter") && !drew("Backspace"),
                  "7a: the question: Save & Quit (highlighted), Quit without saving and Cancel; no keys");
            press(VK_RETURN);
            hud();
            check(logged("Save & Quit pressed: the game's window isn't in front"), "7a: Enter: pressed (no key to the game: not in front)");
            check(row && row->on_command(row->user, row->entry, &cmd) == 1,
                  "7a: Save & Quit pressed: the pause menu's commands still go to the popup (the Menu key isn't one)");
            check(logged("SARC0015~f3ad35e1a05a7da0 at v5"), "7a: the autosave as it was: v5");
            check(drew("Closing the pause menu"), "7a: the popup says the pause menu closes");
            Sleep(1600);
            hud();
            check(drew("Close the pause menu (Esc) to save and quit."),
                  "7a: still open 1.5 s on: it asks for it to be closed (by its key: the keyboard is used)");
            if (failed)
                print_drawn("7a, still open");
            check(g.save_asked == 0, "7a: no save while the pause menu is up");
            run(1, 0.016);
            check(g.save_asked == 0, "7a: a tick, the game's frames not yet gone by: no save yet");
            run(4, 0.016);
            check(g.save_asked == 1 && logged("the game took the save (the pause menu closed ") &&
                      logged(" s after the press; wanted 0, fighting 0; VISE's count of story saves: 7; "
                             "the player at 1.5, -2.0, 30.3; the game's clock 14:05)"),
                  "7a: the pause menu closed: the save, asked once; how long the pause menu took, logged");
            hud();
            check(g.unpages == 1, "7a: the pause menu's commands go back to it");
            check(row && row->on_command(row->user, row->entry, nullptr) == 0, "7a: ... none to the popup any more");
            check(drew("SAVING THE GAME"), "7a: the saving note");
            run(10, 0.05);
            Sleep(300);
            run(2, 0.05);
            check(g.closes == 0 && !logged("saved ("), "7a: nothing new on disk: it waits");
            // The game writes the save: a new version, its files coming in.
            CreateDirectoryW((box + L"\\v6").c_str(), nullptr);
            write(box + L"\\v6\\data", std::string(100, 'b'));
            Sleep(300);
            run(2, 0.05);
            check(logged("the save is coming in: SARC0015~f3ad35e1a05a7da0\\v6 (100 bytes so far)"), "7a: the new save seen");
            write(box + L"\\v6\\header", std::string(28, 'h'));
            for (int i = 0; i < 12 && !logged("saved ("); ++i) {
                Sleep(300);
                run(1, 0.05);
            }
            check(logged("saved (SARC0015~f3ad35e1a05a7da0\\v6, 128 bytes); the game closes"), "7a: its size the same a second: saved");
            hud();
            check(drew("SAVED") && drew("Closing the game"), "7a: the note says it closes");
            Sleep(700);
            run(1, 0.05);
            hud();
            check(g.closes == 1, "7a: the close went to the game's window, once");
            check(logged("the game closes now (its window's close)"), "7a: the log says so");
            shutdown(&host);
            check(g.removed == 2, "7a: shutdown removes both rows");
        }
        DeleteFileW((box + L"\\v5\\data").c_str());   // as the game drops the old version
        RemoveDirectoryW((box + L"\\v5").c_str());

        // b. The police after the player: it says why, with Ok; B goes back
        //    to the pause menu once let go; nothing is saved.
        if (half1) {
            auto host = start([] { g.wanted = 2; });
            vise_plugin_info_v1 info{};
            check(init(&host, &info) == VISE_OK, "7b: init");
            run(12, 0.016);
            Sleep(400);
            const Fake::Row* row = quit_row();
            check(row && row->on_select(row->user, row->entry) == 1 && g.pages == 1, "7b: the popup opens");
            check(logged("the game can't save now: The police are after you (2 stars)."), "7b: the log says why");
            hud();
            check(drew("CAN'T SAVE RIGHT NOW") && drew("The police are after you (2 stars).") &&
                      drew("Lose the police and move to a peaceful area to be able to save.") && drew("Ok"),
                  "7b: can't save right now, why, what to do, Ok");
            if (failed)
                print_drawn("7b");
            press(VK_BACK);
            hud();
            check(logged("back to the pause menu (from can't save)"), "7b: Backspace (B): back");
            hud();   // the keys seen let go
            check(g.returns == 0, "7b: ... not at once (the same press mustn't reach the pause menu)");
            Sleep(200);
            hud();
            check(g.returns == 1 && row && row->on_command(row->user, row->entry, nullptr) == 0,
                  "7b: once let go, the pause menu has its commands back");
            hud();
            check(g.texts.empty(), "7b: nothing drawn any more");
            run(10, 0.016);
            check(g.save_asked == 0, "7b: nothing was saved");
            shutdown(&host);
        }

        // c. The game closes its pause menu behind the question (Menu): the
        //    popup goes with it, and nothing is saved.
        if (half1) {
            auto host = start([] {});
            vise_plugin_info_v1 info{};
            check(init(&host, &info) == VISE_OK, "7c: init");
            run(12, 0.016);
            Sleep(400);
            const Fake::Row* row = quit_row();
            check(row && row->on_select(row->user, row->entry) == 1, "7c: the question");
            hud();
            run(5, 0.016);
            hud();
            check(g.unpages == 1 && logged("the game closed its pause menu (its Menu button) while asking: the popup closed"),
                  "7c: the game went on: the popup closed with the pause menu");
            check(g.texts.empty() && g.save_asked == 0, "7c: nothing drawn, nothing saved");
            shutdown(&host);
        }

        // d. A fight starts as the pause menu closes: the second look says no.
        if (half1) {
            auto host = start([] {});
            vise_plugin_info_v1 info{};
            check(init(&host, &info) == VISE_OK, "7d: init");
            run(12, 0.016);
            Sleep(400);
            const Fake::Row* row = quit_row();
            check(row && row->on_select(row->user, row->entry) == 1, "7d: the question");
            hud();
            press(VK_RETURN);
            hud();
            g.fighting = 2;
            run(5, 0.016);
            check(g.save_asked == 0 && logged("not saved, the game goes on: it can't save now (wanted 0, fighting 2)"),
                  "7d: no save: a fight");
            hud();
            check(drew("COULDN'T SAVE") && drew("You are in a fight.") && drew("Move to a peaceful area to be able to save.") &&
                      drew("The game stays open."),
                  "7d: the note says why, what to do, and that the game stays open");
            if (failed)
                print_drawn("7d");
            check(g.closes == 0, "7d: the game stays open");
            shutdown(&host);
        }

        // e. The game doesn't take the save.
        if (half1) {
            auto host = start([] { g.save_answer = 0; });
            vise_plugin_info_v1 info{};
            check(init(&host, &info) == VISE_OK, "7e: init");
            run(12, 0.016);
            Sleep(400);
            const Fake::Row* row = quit_row();
            check(row && row->on_select(row->user, row->entry) == 1, "7e: the question");
            hud();
            press(VK_RETURN);
            hud();
            run(5, 0.016);
            check(g.save_asked == 1 && logged("MISC::_REQUEST_SCRIPT_SAVE said no"), "7e: asked once, the game said no");
            hud();
            check(drew("The game didn't take the save.") && g.closes == 0, "7e: the note says so; the game stays open");
            if (failed)
                print_drawn("7e");
            shutdown(&host);
        }

        // f. Nothing reaches the disk within 20 seconds of play.
        if (half1) {
            auto host = start([] {});
            vise_plugin_info_v1 info{};
            check(init(&host, &info) == VISE_OK, "7f: init");
            run(12, 0.016);
            Sleep(400);
            const Fake::Row* row = quit_row();
            check(row && row->on_select(row->user, row->entry) == 1, "7f: the question");
            hud();
            press(VK_RETURN);
            hud();
            run(5, 0.016);
            check(g.save_asked == 1, "7f: the save asked for");
            run(70, 0.25);
            check(!logged("nothing on disk after"), "7f: 17 s of play: still waiting");
            run(20, 0.25);
            check(logged("nothing on disk after 20 s of play"), "7f: 20 s of play: not saved");
            hud();
            check(drew("The save didn't reach the disk in time.") && g.closes == 0, "7f: the note; the game stays open");
            if (failed)
                print_drawn("7f");
            shutdown(&host);
        }

        // g. Cancel, then the pause menu's commands are its own again.
        if (half1) {
            auto host = start([] {});
            vise_plugin_info_v1 info{};
            check(init(&host, &info) == VISE_OK, "7g: init");
            run(12, 0.016);
            Sleep(400);
            const Fake::Row* row = quit_row();
            check(row && row->on_select(row->user, row->entry) == 1, "7g: the question");
            hud();
            press(VK_RIGHT);
            hud();
            press(VK_RIGHT);
            hud();
            check(logged("Quit picked") && !logged("back to the pause menu") &&
                      drew("Goes back to the pause menu."),
                  "7g: Right, Right: Cancel highlighted");
            press(VK_RETURN);
            hud();
            check(logged("back to the pause menu (from asking)"), "7g: Enter on Cancel: back");
            hud();
            Sleep(200);
            hud();
            check(g.returns == 1 && g.save_asked == 0 && g.closes == 0,
                  "7g: the pause menu has its commands back; nothing saved, nothing closed");
            shutdown(&host);
        }
        // h. Can't save (the police): Quit anyway closes the game at once,
        //    from the pause menu, and nothing is saved.
        if (half1) {
            auto host = start([] { g.wanted = 2; });
            vise_plugin_info_v1 info{};
            check(init(&host, &info) == VISE_OK, "7h: init");
            run(12, 0.016);
            Sleep(400);
            const Fake::Row* row = quit_row();
            check(row && row->on_select(row->user, row->entry) == 1 && g.pages == 1, "7h: the popup opens");
            check(logged("the game can't save now: The police are after you (2 stars).; Ok or Quit anyway"),
                  "7h: the log says why, and what it offers");
            hud();
            check(drew("CAN'T SAVE RIGHT NOW") && drew("Ok") && drew("Quit anyway") && drew("Goes back to the pause menu."),
                  "7h: Ok and Quit anyway, Ok highlighted");
            press(VK_RIGHT);
            hud();
            check(drew("Closes the game now. The game will not be saved."),
                  "7h: Right: Quit anyway, and the game will not be saved");
            if (failed)
                print_drawn("7h");
            check(g.closes == 0, "7h: no close yet");
            press(VK_RETURN);
            hud();
            check(g.closes == 1, "7h: Enter: the close went to the game's window at once (the pause menu still up)");
            check(logged("Quit anyway pressed (it can't save: The police are after you (2 stars).): the game closes "
                         "without saving (its window's close)"),
                  "7h: the log says so, and why");
            check(logged("(its window's close); the autosave now: SARC0015~f3ad35e1a05a7da0 at v6"),
                  "7h: ... with the autosave as it was (none follows)");
            check(drew("QUIT WITHOUT SAVING") && drew("Closing the game") && drew("The game will not be saved."),
                  "7h: the popup says the game closes, without a save");
            check(row && row->on_command(row->user, row->entry, nullptr) == 1,
                  "7h: the pause menu's commands stay the popup's while the game closes");
            press(VK_BACK);
            hud();
            check(!logged("back to the pause menu"), "7h: B does nothing while the game closes");
            check(g.save_asked == 0 && g.closes == 1, "7h: no save asked for; one close");
            shutdown(&host);
        }

        // i. Quit anyway, but the game doesn't close: 10 seconds on, the
        //    popup says so, with Ok back to the pause menu. A Save & Quit
        //    after that still closes the game once saved.
        if (half1) {
            auto host = start([] { g.fighting = 1; });
            vise_plugin_info_v1 info{};
            check(init(&host, &info) == VISE_OK, "7i: init");
            run(12, 0.016);
            Sleep(400);
            const Fake::Row* row = quit_row();
            check(row && row->on_select(row->user, row->entry) == 1, "7i: can't save: a fight");
            hud();
            press(VK_LEFT);   // round from Ok to Quit anyway
            hud();
            press(VK_RETURN);
            hud();
            check(g.closes == 1, "7i: Quit anyway: the close went to the game's window");
            Sleep(10300);
            hud();
            check(logged("the game didn't close within 10 s of its window's close"), "7i: still here 10 s on: logged");
            hud();
            check(drew("The game didn't close.") && drew("Close it yourself: Alt+F4, or its window's close button.") &&
                      drew("Ok") && drew("Goes back to the pause menu."),
                  "7i: the popup says the game didn't close, with Ok");
            if (failed)
                print_drawn("7i");
            press(VK_RETURN);
            hud();
            check(logged("back to the pause menu (from quitting without saving)"), "7i: Ok: back to the pause menu");
            hud();
            Sleep(200);
            hud();
            check(g.returns == 1, "7i: the pause menu has its commands back");
            // The fight is over; the game runs a while, then Save & Quit.
            g.fighting = 0;
            run(12, 0.016);
            Sleep(400);
            check(row && row->on_select(row->user, row->entry) == 1, "7i: Save & Quit again: the question");
            hud();
            check(drew("QUIT THE GAME?") && !drew("The last try didn't save."), "7i: ... and no try failed");
            press(VK_RETURN);
            hud();
            run(5, 0.016);
            check(g.save_asked == 1, "7i: the save asked for");
            CreateDirectoryW((box + L"\\v7").c_str(), nullptr);
            write(box + L"\\v7\\data", std::string(90, 'c'));
            for (int i = 0; i < 16 && !logged("saved (SARC0015~f3ad35e1a05a7da0\\v7"); ++i) {
                Sleep(300);
                run(1, 0.05);
            }
            check(logged("saved (SARC0015~f3ad35e1a05a7da0\\v7, 90 bytes); the game closes"), "7i: saved");
            Sleep(700);
            run(1, 0.05);
            hud();
            check(g.closes == 2, "7i: the close went to the game's window again, after the save");
            shutdown(&host);
        }

        // j. A try didn't save (the game said no): the note says how to quit
        //    without saving; the next pick says that the last try didn't save,
        //    and Quit without saving closes the game.
        if (half1) {
            auto host = start([] { g.save_answer = 0; });
            vise_plugin_info_v1 info{};
            check(init(&host, &info) == VISE_OK, "7j: init");
            run(12, 0.016);
            Sleep(400);
            const Fake::Row* row = quit_row();
            check(row && row->on_select(row->user, row->entry) == 1, "7j: the question");
            hud();
            check(!drew("The last try didn't save."), "7j: nothing about a last try before one");
            press(VK_RETURN);
            hud();
            run(5, 0.016);
            hud();
            check(drew("COULDN'T SAVE") && drew("The game stays open. To quit without saving, pick Quit again."),
                  "7j: the note says how to quit without saving");
            if (failed)
                print_drawn("7j note");
            Sleep(400);   // the pause menu again
            check(row && row->on_select(row->user, row->entry) == 1, "7j: picked again");
            check(logged("asks first (the last try didn't save)"), "7j: the log says the last try didn't save");
            hud();
            check(drew("QUIT THE GAME?") && drew("The last try didn't save. The game didn't take the save.") &&
                      drew("Save & Quit Quit without saving Cancel"),
                  "7j: the question says the last try didn't save; Save & Quit, Quit without saving, Cancel");
            if (failed)
                print_drawn("7j");
            press(VK_RIGHT);
            hud();
            check(drew("Closes the game now: anything since your last save is lost."), "7j: Right: Quit without saving");
            press(VK_RETURN);
            hud();
            check(g.closes == 1 && logged("Quit without saving pressed (the last try didn't save: The game didn't take the save.)"),
                  "7j: Enter: the game closes without saving");
            check(g.save_asked == 1, "7j: no second save asked for");
            shutdown(&host);
        }

        // k. One star: Down and Up go between Ok and Quit anyway; Esc goes
        //    back, and nothing closes.
        if (half1) {
            auto host = start([] { g.wanted = 1; });
            vise_plugin_info_v1 info{};
            check(init(&host, &info) == VISE_OK, "7k: init");
            run(12, 0.016);
            Sleep(400);
            const Fake::Row* row = quit_row();
            check(row && row->on_select(row->user, row->entry) == 1, "7k: can't save: one star");
            hud();
            check(drew("The police are after you (1 star).") && drew("Quit anyway"), "7k: one star, Quit anyway");
            press(VK_DOWN);
            hud();
            press(VK_UP);
            hud();
            check(g.closes == 0 && drew("Goes back to the pause menu."), "7k: Down, Up: back on Ok, nothing closed");
            press(VK_ESCAPE);
            hud();
            check(logged("back to the pause menu (from can't save)") && g.closes == 0, "7k: Esc (Menu) goes back");
            shutdown(&host);
        }

        // l. All calm (3.6.0): Quit without saving closes the game at once,
        //    from the pause menu, and nothing is saved.
        if (half1) {
            auto host = start([] {});
            vise_plugin_info_v1 info{};
            check(init(&host, &info) == VISE_OK, "7l: init");
            run(12, 0.016);
            Sleep(400);
            const Fake::Row* row = quit_row();
            check(row && row->on_select(row->user, row->entry) == 1 && g.pages == 1, "7l: the question");
            hud();
            press(VK_RIGHT);
            hud();
            check(drew("Closes the game now: anything since your last save is lost.") && g.closes == 0,
                  "7l: Right: Quit without saving, and what is lost; no close yet");
            if (failed)
                print_drawn("7l");
            press(VK_RETURN);
            hud();
            check(g.closes == 1, "7l: Enter: the close went to the game's window at once (the pause menu still up)");
            check(logged("Quit: Quit without saving pressed: the game closes without saving (its window's close); "
                         "the autosave now: SARC0015~f3ad35e1a05a7da0 at v7"),
                  "7l: the log says so, with the autosave as it was (none follows)");
            check(drew("QUIT WITHOUT SAVING") && drew("Closing the game") && drew("The game will not be saved."),
                  "7l: the popup says the game closes, without a save");
            check(row && row->on_command(row->user, row->entry, nullptr) == 1,
                  "7l: the pause menu's commands stay the popup's while the game closes");
            press(VK_RETURN);
            hud();
            run(8, 0.016);   // the game's last frames, if it has some
            hud();
            check(g.save_asked == 0 && g.closes == 1, "7l: no save asked for, the game's last frames gone by too; one close");
            shutdown(&host);
        }

        // From here (3.7.0) the saves are as VODKA keeps them, with Start
        // Menu's playthrough: Quit without saving ignores the run's autosaves.
        const std::wstring data2 = std::wstring(temp) + L"row_timing_saves" + std::to_wstring(GetCurrentProcessId()), title2 = data2 + L"\\7952987A";
        const std::wstring saves2 = title2 + L"\\saves\\0009000000000001\\00000000-0000-0000-0000-00007952987a";
        const std::wstring autosave = saves2 + L"\\SARC0015~f3ad35e1a05a7da0", by_hand = saves2 + L"\\SARC0000~f3a9b4e1a0576c96";
        const std::wstring ours = title2 + L"\\ManageMods", aside = ours + L"\\ignored autosaves", note = ours + L"\\quit.ini";
        const std::wstring lists = title2 + L"\\saves\\playthroughs";
        const std::wstring progress = lists + L"\\1 - A Quiet Beginning 12%\\progress.ini";
        SetEnvironmentVariableW(L"LARP_DATA_DIR", data2.c_str());
        const auto fresh_saves = [&] {
            clear(data2);
            put_save(by_hand, 8, started() - 172800, L"A Quiet Beginning", 'm');
            put_save(autosave, 12, started() - 600, L"(Autosave) A Quiet Beginning", 'a');
            make_all(lists + L"\\1 - A Quiet Beginning 12%");
            write(lists + L"\\playthroughs.ini", "[state]\r\ncurrent=1\r\npicked=1\r\nnext=2\r\nfolders=named\r\n");
            write(progress, "percent=12\r\n");
        };
        // The game's next autosave: a new version, the last one dropped.
        const auto game_autosaves = [&](unsigned version, char fill) {
            put_save(autosave, version, unix_now(), L"(Autosave) Side Door", fill);
            for (const std::wstring& v : names(autosave)) {
                if (v != L"v" + std::to_wstring(version))
                    clear(autosave + L"\\" + v);
            }
        };
        // The autosave is this one, as the game made it, and nothing beside it.
        const auto autosave_is = [&](unsigned version, char fill) {
            const std::wstring v = L"v" + std::to_wstring(version);
            return names(autosave) == std::vector<std::wstring>{v} && names(autosave + L"\\" + v).size() == 5 &&
                   read(autosave + L"\\" + v + L"\\0") == std::string(2000 + version, fill);
        };
        // The one from before the run (v12) is the save again, as VODKA makes
        // one: a new version, above the run's last one (VODKA drops that one).
        const auto back_as = [&](unsigned version) {
            const std::wstring v = L"v" + std::to_wstring(version), below = L"v" + std::to_wstring(version - 1);
            return names(autosave) == std::vector<std::wstring>{below, v} && names(autosave + L"\\" + v).size() == 5 &&
                   read(autosave + L"\\" + v + L"\\0") == std::string(2012, 'a');
        };
        const auto pick = [&] {   // the pause menu, and its Quit row
            Sleep(400);
            const Fake::Row* row = quit_row();
            const bool opens = row && row->on_select(row->user, row->entry) == 1;
            hud();
            return opens;
        };
        const auto go = [&](uint32_t vk) {
            press(vk);
            hud();
        };
        // Out of the popup, back in the pause menu: once every key and mouse
        // button is up (the real ones: whoever sits at the PC may use them).
        const auto back_with = [&](uint32_t vk) {
            const int before = g.returns;
            go(vk);
            for (int i = 0; i < 100 && g.returns == before; ++i) {
                Sleep(50);
                hud();
            }
            return g.returns == before + 1;
        };
        vise_plugin_info_v1 info2{};
        const std::string kept = "a copy of the autosave from before this run is kept: SARC0015~f3ad35e1a05a7da0 v12 (";

        // m. From the start to the close, and the next start.
        if (half2) {
            fresh_saves();
            auto host = start([] {});
            check(init(&host, &info2) == VISE_OK && !logged("Quit without saving, last time"), "7m: init");
            check(names(ours).empty(), "7m: nothing of the saves is touched before the game has loaded");
            run(12, 0.016);
            check(count_logged(kept.c_str()) == 1 &&
                      read(ours + L"\\autosave at start\\SARC0015~f3ad35e1a05a7da0\\v12\\0") == std::string(2012, 'a') &&
                      autosave_is(12, 'a'),
                  "7m: once the game has loaded: a copy of the autosave there is, once");
            check(pick() && logged("asks first; no autosave in this run yet; without this run's the newest save is "
                                   "SARC0015~f3ad35e1a05a7da0 v12 ("),
                  "7m: picked before the first autosave: the log says so");
            go(VK_RIGHT);
            check(drew("Closes the game now: back to your save from "), "7m: ... Quit without saving says which save you go back to");
            check(back_with(VK_BACK), "7m: back to the pause menu");
            run(12, 0.016);
            game_autosaves(13, 'b');
            write(progress, "percent=51\r\n");
            check(pick() && logged("asks first; this run's last autosave SARC0015~f3ad35e1a05a7da0 v13 ("),
                  "7m: the game has autosaved; picked again");
            check(drew("Save & Quit Quit without saving Cancel"), "7m: the same three buttons");
            if (failed)
                print_drawn("7m");
            go(VK_RIGHT);
            check(drew("Ignores this run's autosaves: back to your save from ") && g.closes == 0 && autosave_is(13, 'b'),
                  "7m: Right: Quit without saving says that this run's autosaves are ignored; nothing done yet");
            go(VK_RETURN);
            check(g.closes == 1 && back_as(14), "7m: Enter: the game closes, the autosave from before the run is the save again");
            const std::vector<std::wstring> ignored = names(aside);
            check(ignored.size() == 1 && ignored[0].size() == 29 && ignored[0].substr(19) == L" Side Door" &&
                      read(aside + L"\\" + (ignored.empty() ? L"" : ignored[0]) +
                           L"\\SARC0015~f3ad35e1a05a7da0\\v13\\0") == std::string(2013, 'b'),
                  "7m: ... a copy of the run's own is kept");
            check(logged("I [ManageMods] Quit without saving: this run's autosaves are ignored: the last one, "
                         "SARC0015~f3ad35e1a05a7da0 v13 (") &&
                      logged("Quit: Quit without saving pressed: the game closes without saving (its window's close); the "
                             "autosave now: SARC0015~f3ad35e1a05a7da0 at v14"),
                  "7m: ... the log says so");
            check(drew("QUIT WITHOUT SAVING") && drew("Closing the game") && drew("This run's autosaves are ignored."),
                  "7m: ... the popup too");
            check(read(progress) == "percent=12\r\n" && read(by_hand + L"\\v8\\0") == std::string(2008, 'm'),
                  "7m: ... Start Menu's % goes back too, the save made by hand stays");
            check(g.save_asked == 0, "7m: no save asked for");
            shutdown(&host);
            game_autosaves(15, 'c');   // one more, as the game closed
            put_save(autosave, 15, unix_now() + 1, L"(Autosave) Side Door", 'c');
            auto next = start([] {});
            check(init(&next, &info2) == VISE_OK &&
                      logged("I [ManageMods] v" MM_VERSION ": Quit without saving, last time: the game made one more autosave while it "
                             "closed; that run's autosaves are ignored") &&
                      back_as(16) && names(aside).size() == 2 && read(note).empty(),
                  "7m: the next start: one the game still made as it closed is ignored too, before the game reads its saves");
            run(12, 0.016);
            check(logged("a copy of the autosave from before this run is kept: SARC0015~f3ad35e1a05a7da0 v16 (") &&
                      names(ours + L"\\autosave at start\\SARC0015~f3ad35e1a05a7da0") == std::vector<std::wstring>{L"v16"} &&
                      read(ours + L"\\autosave at start\\SARC0015~f3ad35e1a05a7da0\\v16\\0") == std::string(2012, 'a'),
                  "7m: ... and that run starts from the same autosave");
            shutdown(&next);
            auto third = start([] {});
            check(init(&third, &info2) == VISE_OK && !logged("last time") && back_as(16),
                  "7m: the start after that: nothing more to do");
            shutdown(&third);
        }

        // n. The police after the player: Quit anyway keeps the last
        //    autosave, Quit without saving beside it ignores the run's.
        if (half2) {
            fresh_saves();
            auto host = start([] { g.wanted = 2; });
            check(init(&host, &info2) == VISE_OK, "7n: init");
            run(12, 0.016);
            game_autosaves(13, 'b');
            check(pick() && logged("The police are after you (2 stars).; Ok, Quit anyway or Quit without saving; this run's last "
                                   "autosave SARC0015~f3ad35e1a05a7da0 v13 ("),
                  "7n: can't save, the game has autosaved: the log says what the popup offers");
            check(drew("CAN'T SAVE RIGHT NOW") && drew("Ok Quit anyway Quit without saving") && drew("Goes back to the pause menu."),
                  "7n: Ok, Quit anyway, Quit without saving");
            go(VK_RIGHT);
            check(drew("Closes the game now and keeps the last autosave ("), "7n: Right: Quit anyway keeps the last autosave");
            go(VK_RIGHT);
            check(drew("Ignores this run's autosaves: back to your save from "),
                  "7n: Right: Quit without saving ignores them, and says which save you go back to");
            if (failed)
                print_drawn("7n");
            go(VK_LEFT);
            check(g.closes == 0, "7n: no close yet");
            go(VK_RETURN);
            check(g.closes == 1 && autosave_is(13, 'b') && names(aside).empty() && read(note).empty() &&
                      drew("The last autosave is kept."),
                  "7n: Enter on Quit anyway: the game closes, the last autosave stays");
            check(logged("Quit: Quit anyway pressed (it can't save: The police are after you (2 stars).): the game closes without "
                         "saving (its window's close); the autosave now: SARC0015~f3ad35e1a05a7da0 at v13") &&
                      !logged("autosaves are ignored"),
                  "7n: ... the log says so");
            shutdown(&host);
            fresh_saves();
            auto other = start([] { g.wanted = 2; });
            check(init(&other, &info2) == VISE_OK, "7n: init again");
            run(12, 0.016);
            game_autosaves(13, 'b');
            check(pick(), "7n: picked");
            go(VK_LEFT);   // round from Ok to Quit without saving
            go(VK_RETURN);
            check(g.closes == 1 && back_as(14) && names(aside).size() == 1 && drew("This run's autosaves are ignored.") &&
                      logged("Quit: Quit without saving pressed (it can't save: The police are after you (2 stars).): the game "
                             "closes without saving"),
                  "7n: Left, Enter: Quit without saving: the run's autosaves are ignored there too");
            shutdown(&other);
        }

        // o. Quit without saving, but the game doesn't close; the player goes
        //    back and picks Save & Quit: that save is their own, and the next
        //    start leaves it alone.
        if (half2) {
            fresh_saves();
            auto host = start([] {});
            check(init(&host, &info2) == VISE_OK, "7o: init");
            run(12, 0.016);
            game_autosaves(13, 'b');
            check(pick(), "7o: the question");
            go(VK_RIGHT);
            go(VK_RETURN);
            check(g.closes == 1 && back_as(14) && !read(note).empty(), "7o: Quit without saving: noted for the next start");
            Sleep(10300);
            hud();
            hud();
            check(drew("The game didn't close.") && drew("Ok"), "7o: the game didn't close: the popup says so");
            check(back_with(VK_RETURN), "7o: Ok: back to the pause menu");
            run(12, 0.016);
            check(pick(), "7o: back in the game, picked again");
            go(VK_RIGHT);
            check(drew("Closes the game now: back to your save from "), "7o: ... no autosave since");
            go(VK_RETURN);
            check(g.closes == 2 && back_as(14) && names(aside).size() == 1 && !read(note).empty() &&
                      logged("I [ManageMods] Quit without saving: the game made no autosave in this run"),
                  "7o: Quit without saving again: nothing more to ignore");
            Sleep(10300);
            hud();
            hud();
            check(drew("The game didn't close.") && back_with(VK_RETURN), "7o: it didn't close then either");
            run(12, 0.016);
            check(pick(), "7o: picked once more");
            go(VK_RETURN);
            check(read(note).empty(), "7o: Save & Quit pressed: the note is gone: the next save is the player's own");
            run(5, 0.016);
            check(g.save_asked == 1, "7o: Save & Quit: the save asked for");
            game_autosaves(15, 's');
            for (int i = 0; i < 16 && !logged("saved ("); ++i) {
                Sleep(300);
                run(1, 0.05);
            }
            check(logged("Save & Quit: saved (SARC0015~f3ad35e1a05a7da0\\v15, ") && read(note).empty(), "7o: saved, no note");
            Sleep(700);
            run(1, 0.05);
            check(g.closes == 3, "7o: the close went to the game's window");
            shutdown(&host);
            auto next = start([] {});
            check(init(&next, &info2) == VISE_OK && !logged("last time") && autosave_is(15, 's'),
                  "7o: the next start leaves that save alone");
            shutdown(&next);
        }

        // p. An autosave made before the first look: it can't be told what
        //    was there before, so nothing is ignored, and the popup says so.
        if (half2) {
            fresh_saves();
            auto host = start([] {});
            check(init(&host, &info2) == VISE_OK, "7p: init");
            game_autosaves(13, 'b');
            run(12, 0.016);
            check(logged("W [ManageMods] this run's autosaves stay on Quit without saving: the game had made an autosave before it "
                         "could be looked at"),
                  "7p: an autosave made before the first look: logged");
            check(pick(), "7p: Quit's question");
            go(VK_RIGHT);
            check(drew("Closes the game now: back to the last autosave ("), "7p: Quit without saving says you go back to the last autosave");
            go(VK_RETURN);
            check(g.closes == 1 && autosave_is(13, 'b') && names(aside).empty() && drew("The game will not be saved.") &&
                      logged("I [ManageMods] Quit without saving: this run's autosaves stay: the game had made an autosave before"),
                  "7p: Enter: the game closes, the autosave stays");
            shutdown(&host);
        }

        // q. Something has a file of the run's autosave open: the one from
        //    before comes back all the same. When that one can't be put back
        //    (damaged, here), the game closes all the same; the next start
        //    tries it again, and then keeps it in a folder of its own.
        if (half2) {
            fresh_saves();
            auto host = start([] {});
            check(init(&host, &info2) == VISE_OK, "7q: init");
            run(12, 0.016);
            game_autosaves(13, 'b');
            const HANDLE open = CreateFileW((autosave + L"\\v13\\0").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                                            0, nullptr);
            check(pick(), "7q: the question");
            go(VK_RIGHT);
            go(VK_RETURN);
            check(g.closes == 1 && back_as(14) && names(aside).size() == 1 && drew("This run's autosaves are ignored."),
                  "7q: the run's autosave is held open: the one from before is the save again all the same");
            CloseHandle(open);
            shutdown(&host);
            fresh_saves();
            auto other = start([] {});
            check(init(&other, &info2) == VISE_OK, "7q: init again");
            run(12, 0.016);
            game_autosaves(13, 'b');
            write(ours + L"\\autosave at start\\SARC0015~f3ad35e1a05a7da0\\v12\\0", std::string(2012, 'q'));
            check(pick(), "7q: the question again");
            go(VK_RIGHT);
            go(VK_RETURN);
            check(g.closes == 1 && autosave_is(13, 'b') && names(aside).empty() &&
                      drew("This run's autosaves couldn't be ignored yet. The next start") &&
                      logged("W [ManageMods] Quit without saving: this run's autosaves couldn't be ignored now, tried again when the "
                             "game starts next: it isn't as it was when the game started"),
                  "7q: the one from before can't be put back: the autosave stays for now, the game closes, the popup and the log "
                  "say so");
            shutdown(&other);
            const std::wstring waits = ours + L"\\not put back";
            auto next = start([] {});
            check(init(&next, &info2) == VISE_OK &&
                      logged("W [ManageMods] v" MM_VERSION ": Quit without saving, last time: that run's autosaves couldn't be ignored: it isn't "
                             "as it was when the game started; the autosave from before that run is kept in ") &&
                      autosave_is(13, 'b') && read(note).empty() && names(waits).size() == 1 &&
                      read(waits + L"\\" + names(waits)[0] + L"\\SARC0015~f3ad35e1a05a7da0\\v12\\0") == std::string(2012, 'q'),
                  "7q: nor at the next start: it is kept in a folder of its own, and the log says where");
            run(12, 0.016);
            check(logged("the game had made an autosave before it could be looked at") &&   // (v13 is of this process)
                      names(ours) == std::vector<std::wstring>{L"autosave at start", L"ignored autosaves", L"not put back"} &&
                      names(waits).size() == 1,
                  "7q: ... and that run's own look at the saves leaves it there");
            shutdown(&next);
        }

        // r. A new story: no save before the run. And a save made by hand in it.
        if (half2) {
            fresh_saves();
            clear(autosave);
            clear(by_hand);
            auto host = start([] {});
            check(init(&host, &info2) == VISE_OK, "7r: init");
            run(12, 0.016);
            check(logged("no autosave from before this run (the story starts)"), "7r: no save yet: the story starts");
            game_autosaves(1, 'b');
            check(pick(), "7r: Quit's question");
            go(VK_RIGHT);
            check(drew("Ignores this run's autosaves: no older save, so the story starts over."),
                  "7r: Quit without saving says that the story starts over");
            if (failed)
                print_drawn("7r");
            check(back_with(VK_BACK), "7r: back to the pause menu");
            put_save(by_hand, 1, unix_now(), L"Side Door", 'n');
            run(12, 0.016);
            game_autosaves(2, 'c');
            check(pick(), "7r: Quit's question again");
            go(VK_RIGHT);
            check(drew("Ignores this run's autosaves: back to the save you made "), "7r: saved by hand since: you go back to that one");
            if (failed)
                print_drawn("7r, saved by hand");
            go(VK_RETURN);
            check(g.closes == 1 && names(saves2) == std::vector<std::wstring>{L"SARC0000~f3a9b4e1a0576c96",
                                                                             L"SARC0015~f3ad35e1a05a7da0.gone"} &&
                      read(by_hand + L"\\v1\\0") == std::string(2001, 'n') && names(aside).size() == 1,
                  "7r: Quit without saving: the save by hand is the only one there, the autosave taken away as VODKA deletes one");
            shutdown(&host);
        }

        // s. A try didn't save, and the game has autosaved: Quit anyway and
        //    Quit without saving beside Save & Quit.
        if (half2) {
            fresh_saves();
            auto host = start([] { g.save_answer = 0; });
            check(init(&host, &info2) == VISE_OK, "7s: init");
            run(12, 0.016);
            check(pick(), "7s: the question");
            go(VK_RETURN);
            run(5, 0.016);
            hud();
            check(drew("COULDN'T SAVE"), "7s: the game didn't take the save");
            game_autosaves(13, 'b');
            check(pick() && drew("The last try didn't save. The game didn't take the save.") &&
                      drew("Save & Quit Quit anyway Quit without saving"),
                  "7s: picked again: the last try didn't save; Save & Quit, Quit anyway, Quit without saving");
            if (failed)
                print_drawn("7s");
            go(VK_RIGHT);
            go(VK_RIGHT);
            check(drew("Ignores this run's autosaves: back to your save from "), "7s: Right, Right: Quit without saving ignores them");
            go(VK_LEFT);
            check(drew("Closes the game now and keeps the last autosave ("), "7s: Left: Quit anyway keeps the last autosave");
            go(VK_RETURN);
            check(g.closes == 1 && autosave_is(13, 'b') && names(aside).empty() &&
                      logged("Quit: Quit anyway pressed (the last try didn't save: The game didn't take the save.)"),
                  "7s: Enter: the game closes, the last autosave stays");
            shutdown(&host);
        }
        clear(data2);

        // t. A mod in VODKA's place (its modsettings.ini's menu_keys=; 3.9.0):
        //    the page and Quit answer its keys, and the game's window says
        //    what is up (ModPageOpen: 1, and 2 while the page waits for a key
        //    and until that one is let go).
        if (half2) {
            const std::wstring own = mods + L"\\OwnControls", dll = mods + L"\\OwnControls.dll";
            CreateDirectoryW(own.c_str(), nullptr);
            write(own + L"\\modsettings.ini",
                  "[mod]\r\nname=Own Controls\r\nfile=OwnControls.ini\r\nkeys=all\r\nkeys_shared=1\r\n"
                  "menu_keys=A yes, B no, Menu stop stop_2\r\nesc_back=esc_leaves\r\n"
                  "[key]\r\nid=walk\r\nname=Walk\r\ndefault=W\r\n[key]\r\nid=yes\r\nname=Yes\r\ndefault=Shift\r\n"
                  "[key]\r\nid=no\r\nname=No\r\ndefault=R\r\n[key]\r\nid=stop\r\nname=Stop\r\ndefault=Esc\r\n"
                  "[key]\r\nid=stop_2\r\nname=Stop (second key)\r\ndefault=P\r\n");
            write(own + L"\\OwnControls.ini", "walk=W\r\nyes=G\r\nno=R\r\nstop=Esc\r\nstop_2=P\r\nesc_leaves=0\r\n");
            wchar_t system[MAX_PATH] = {};
            GetSystemDirectoryW(system, MAX_PATH);
            CopyFileW((std::wstring(system) + L"\\version.dll").c_str(), dll.c_str(), FALSE);
            HMODULE its = LoadLibraryW(dll.c_str());   // (some library: a mod of that name runs)
            check(its != nullptr, "7t: a mod of VODKA's runs that has the game's keys");
            const auto says = [&] { return static_cast<int>(reinterpret_cast<INT_PTR>(GetPropW(game, L"ModPageOpen"))); };
            const auto send = [&](uint32_t vk, bool down, bool repeat = false, uint32_t with = 0) {
                if (g.key)
                    g.key(g.key_user, vk, down ? 1 : 0, (repeat ? VISE_KEY_MOD_REPEAT : 0) | with);
            };
            auto host = start([] {});
            check(init(&host, &info2) == VISE_OK, "7t: init");
            run(12, 0.016);
            hud();
            check(says() == 0, "7t: while the game runs its window says nothing");
            Sleep(400);
            check(g.on_select && g.on_select(g.select_user, g.entry) == 1 && logged("; the menus' keys are Own Controls's"),
                  "7t: the page opens, with that mod's keys");
            hud();
            check(says() == 1 && drew("Own Controls") && drew("G") && drew("R"), "7t: the window says that it is up; the hints name G and R");
            if (failed)
                print_drawn("7t, the list");
            press('G');
            hud();
            check(logged("settings shown: Own Controls"), "7t: G is Enter there");
            press('G');
            hud();
            hud();
            check(says() == 2 && logged("page says: Press a key or a mouse button for Walk, or turn the wheel. Esc cancels; hold it to pick Esc."),
                  "7t: G on a key: it waits for one, and the window says so");
            g_held = 'P';
            send('P', true);
            hud();
            hud();
            check(says() == 2 && logged("page says: Walk is now P. Stop (second key) uses it too.") && g.unpages == 0 && g.returns == 0,
                  "7t: P, its Menu key, is the new key; the game gets nothing until it is let go");
            g_held = 0;
            send('P', false);
            hud();
            check(says() == 1, "7t: let go: the page is up, as before");
            press('G');
            hud();
            hud();
            send(VK_ESCAPE, true);
            hud();
            const int while_esc = says();
            send(VK_ESCAPE, false);
            hud();
            hud();
            check(while_esc == 2 && says() == 1 && logged("page says: Walk stays P.") && g.returns == 0 && drew("Own Controls"),
                  "7t: a short press of Esc: the old key, and the page stays");
            press('G');
            hud();
            send(VK_ESCAPE, true);
            hud();
            Sleep(650);
            send(VK_ESCAPE, true, true);
            g_held = VK_ESCAPE;
            hud();
            hud();
            const bool picked = logged("page says: Walk is now Esc. Stop uses it too.") && says() == 2;
            send(VK_ESCAPE, true, true);
            hud();
            g_held = 0;
            send(VK_ESCAPE, false);
            hud();
            check(picked && says() == 1 && !logged("page closed"), "7t: Esc held is the new key, and closes nothing");
            // PgDn, held on after it was picked, doesn't run through the settings; Shift is a key once it is let go.
            press('G');
            hud();
            g_held = VK_NEXT;
            send(VK_NEXT, true);
            hud();
            for (int i = 0; i < 5; ++i) {
                send(VK_NEXT, true, true);
                hud();
            }
            g_held = 0;
            send(VK_NEXT, false);
            hud();
            const bool page_down = logged("page says: Walk is now PgDn.");
            press('G');
            hud();
            send(VK_SHIFT, true, false, VISE_KEY_MOD_SHIFT);
            hud();
            const bool held_back = !logged("page says: Walk is now Shift.");
            send(VK_SHIFT, false);
            hud();
            check(page_down && held_back && logged("page says: Walk is now Shift."),
                  "7t: PgDn is the new key and moves nothing while it is held on; Shift is one once it is let go");
            press(VK_DELETE);
            hud();
            check(logged("page says: Walk has no key now."), "7t: Delete takes it away");
            send(VK_ESCAPE, true);   // Menu: the page closes with the pause menu
            hud();
            check(logged("page closed") && says() == 1, "7t: Esc otherwise closes the page");
            send(VK_ESCAPE, false);
            hud();
            Sleep(200);
            hud();
            hud();
            check(says() == 0 && g.returns == 1, "7t: gone, and the window says nothing any more");
            // Quit's popup: its keys and the window.
            Sleep(400);
            check(g.rows.size() == 2 && g.rows[1].on_select(g.rows[1].user, g.rows[1].entry) == 1, "7t: Quit's popup");
            hud();
            check(says() == 1 && drew("QUIT THE GAME?") && !drew("R") && !drew("Choose"), "7t: the window says so too; it names no keys");
            press('R');
            hud();
            hud();
            Sleep(200);
            hud();
            hud();
            check(says() == 0 && g.returns == 2, "7t: R: back to the pause menu, nothing said any more");
            // Shut down with the page up.
            Sleep(400);
            check(g.on_select(g.select_user, g.entry) == 1, "7t: the page once more");
            hud();
            const int up = says();
            shutdown(&host);
            const int shut = says();
            hud();   // (a frame of VISE's that was on its way)
            check(up == 1 && shut == 0 && says() == 0, "7t: shut down with it up: the window says nothing, nor after one more frame");

            // Its Esc goes back and is its only key for Menu, and Ctrl is Enter; then no such mod: VODKA's own keys.
            write(own + L"\\OwnControls.ini", "walk=W\r\nyes=Ctrl\r\nno=R\r\nstop=Esc\r\nstop_2=none\r\nesc_leaves=1\r\n");
            auto host2 = start([] {});
            check(init(&host2, &info2) == VISE_OK, "7t: init again");
            run(12, 0.016);
            Sleep(400);
            g.rows[1].on_select(g.rows[1].user, g.rows[1].entry);
            hud();
            check(drew("Quit without saving") && !drew("R") && !drew("Esc") && !drew("Backspace"),
                  "7t: esc_leaves=1: Quit's popup is up and names no keys (the pause menu's own hints do); Esc ...");
            press(VK_ESCAPE);
            hud();
            hud();
            Sleep(200);
            hud();
            check(g.returns == 1, "7t: ... goes back too");
            // Save & Quit then: nothing could be pressed for Menu, so the pause menu gets its commands back and a note asks
            // for it to be closed.
            const auto by_ctrl = [&] {
                send(VK_CONTROL, true, false, VISE_KEY_MOD_CTRL);
                send(VK_CONTROL, false);
                hud();
            };
            const auto let_go = [&] {
                hud();
                Sleep(200);
                hud();
                hud();
            };
            check(pick() && says() == 1 && drew("QUIT THE GAME?"), "7t: Quit once more");
            by_ctrl();
            check(logged("Save & Quit pressed: no key for Menu that could be pressed: the pause menu has its commands back, and a "
                         "note asks to close it") &&
                      drew("SAVE AND QUIT") && drew("Close the pause menu: the game is saved then, and closes."),
                  "7t: Ctrl is Enter there; no key for Menu: a note asks for the pause menu to be closed");
            let_go();
            const Fake::Row* row = quit_row();
            check(g.returns == 2 && says() == 0 && drew("Close the pause menu: the game is saved then, and closes.") && row &&
                      row->on_command(row->user, row->entry, nullptr) == 0 && g.save_asked == 0,
                  "7t: the pause menu has its commands again, the window says nothing, the note stays");
            if (failed)
                print_drawn("7t, the note");
            check(pick() && says() == 1 && drew("QUIT THE GAME?") && !drew("SAVE AND QUIT"), "7t: Quit picked again: the question anew");
            by_ctrl();
            let_go();
            check(g.on_select(g.select_user, g.entry) == 1, "7t: Mods opened instead");
            hud();
            hud();
            check(logged("Save & Quit: the pause menu wasn't closed: nothing is saved, the game stays open") && drew("Own Controls") &&
                      !drew("SAVE AND QUIT"),
                  "7t: ... the note goes, the page is there");
            run(8, 0.016);
            hud();
            hud();
            check(g.save_asked == 0, "7t: ... and nothing is saved once the game goes on");
            check(pick(), "7t: the question a last time");
            by_ctrl();
            let_go();
            run(8, 0.016);   // the player closed the pause menu
            hud();
            check(g.save_asked == 1 && logged("Save & Quit: the game took the save (the pause menu closed ") && drew("SAVING THE GAME"),
                  "7t: the pause menu closed by hand: the save");
            shutdown(&host2);
            FreeLibrary(its);
            auto host3 = start([] {});
            check(init(&host3, &info2) == VISE_OK, "7t: init, without that mod running");
            run(12, 0.016);
            Sleep(400);
            g.on_select(g.select_user, g.entry);
            hud();
            check(!logged("the menus' keys are") && drew("Enter") && says() == 1, "7t: a mod that doesn't run: the usual keys; the window says the same");
            press('G');
            hud();
            check(!logged("settings shown"), "7t: G does nothing there");
            press(VK_RETURN);
            hud();
            press(VK_RETURN);
            hud();
            check(logged("page says: Press a key or a mouse button for Walk, or turn the wheel. Esc cancels.") ||
                      logged("page says: Press a key or a mouse button for Walk, or turn the wheel. Backspace cancels."),
                  "7t: the game gets the keys then: nothing of holding Esc");
            shutdown(&host3);
            check(says() == 0, "7t: and nothing said at the end");
            DeleteFileW(dll.c_str());
            for (const wchar_t* f : {L"\\modsettings.ini", L"\\OwnControls.ini"})
                DeleteFileW((own + f).c_str());
            RemoveDirectoryW(own.c_str());
        }

        // u. A mod's own line in the pause menu (its modsettings.ini's pause_menu=; 3.10.0): its row above this plugin's two,
        //    the page it opens (that mod's settings by themselves, saved as they change), and where closing goes back to.
        if (half2) {
            const std::wstring own = mods + L"\\YourKeys", dll = own + L".dll", ini = own + L"\\YourKeys.ini";
            CreateDirectoryW(own.c_str(), nullptr);
            const auto a_key = [](const char* id, const char* name, const char* usual) {
                return std::string("[key]\r\nid=") + id + "\r\nname=" + name + "\r\ndefault=" + usual + "\r\n";
            };
            const std::string says_it = "[mod]\r\nname=Your Keys\r\nfile=YourKeys.ini\r\nkeys=all\r\nkeys_shared=1\r\n"
                                        "menu_keys=A yes, B no, LB before, RB after, Menu stop\r\npause_menu=Own Controls\r\n" +
                                        a_key("walk", "Walk", "W") + a_key("run", "Run", "Shift") + a_key("yes", "Yes", "Enter") +
                                        a_key("no", "No", "R") + a_key("before", "Tab before", "Q") + a_key("after", "Tab after", "E") +
                                        a_key("stop", "Stop", "Esc");
            const std::string keys_were = "[On foot]\r\nwalk=W\r\nrun=Shift\r\n\r\n[Menus]\r\nyes=Enter\r\nno=R\r\nbefore=Q\r\n"
                                          "after=E\r\nstop=Esc\r\n";
            write(ini, keys_were);
            wchar_t system[MAX_PATH] = {};
            GetSystemDirectoryW(system, MAX_PATH);
            CopyFileW((std::wstring(system) + L"\\version.dll").c_str(), dll.c_str(), FALSE);
            HMODULE its = LoadLibraryW(dll.c_str());   // (some library: a mod of that name runs)
            check(its != nullptr, "7u: a mod runs that asks for a line of its own");
            const auto row = [&](const char* label) -> const Fake::Row* {
                for (const auto& r : g.rows) {
                    if (r.there && r.label == label)
                        return &r;
                }
                return nullptr;
            };
            const auto rows_there = [&] {
                std::string s;
                for (const auto& r : g.rows)
                    s += r.there ? (s.empty() ? "" : " | ") + r.label : std::string();
                return s;
            };
            const auto says = [&] { return static_cast<int>(reinterpret_cast<INT_PTR>(GetPropW(game, L"ModPageOpen"))); };
            const auto send = [&](uint32_t vk, bool down, bool repeat = false) {
                if (g.key)
                    g.key(g.key_user, vk, down ? 1 : 0, repeat ? VISE_KEY_MOD_REPEAT : 0);
            };
            const auto open = [&](const char* label, DWORD then = 520) {   // the pause menu, a pick of that row, and a moment
                Sleep(400);
                const Fake::Row* r = row(label);
                const bool taken = r && r->on_select(r->user, r->entry) == 1 && g.paged == r->entry.id;
                hud();
                Sleep(then);
                return taken;
            };
            const auto let_go = [&] {
                hud();
                hud();
                Sleep(200);
                hud();
                hud();
            };
            const auto value = [&](const char* id) {   // of a setting, in the file
                const std::string text = read(ini), start_of = std::string("\n") + id + "=";
                const auto at = text.find(start_of);
                return at == std::string::npos ? std::string("?")
                                               : text.substr(at + start_of.size(), text.find('\r', at) - at - start_of.size());
            };
            const auto pick_key = [&](uint32_t vk) {   // Enter on the key highlighted, then that key
                press(VK_RETURN);
                hud();
                press(vk);
                hud();
            };

            auto host = start([] {});
            check(init(&host, &info2) == VISE_OK, "7u: init");
            write(own + L"\\modsettings.ini", says_it);   // (the mod writes it itself, at its first start: after this plugin's)
            run(12, 0.016);
            check(rows_there() == "Own Controls | Mods | Quit" && g.rows[0].itself && g.rows[1].itself && g.rows[2].itself,
                  "7u: the pause menu: that mod's line, then Mods, then Quit, all in the menu itself");
            check(logged("\"Own Controls\" is in the pause menu now, above \"Mods\": it opens the settings of Your Keys"),
                  "7u: the log says so");
            check(open("Own Controls", 0) && logged("page opened from \"Own Controls\", Your Keys's own: found in ") && says() == 1,
                  "7u: the line opens the page; the game's window says that it is up");
            press(VK_RETURN);   // (Enter twice on the line: once too often)
            hud();
            hud();
            check(says() == 1 && !logged("page says: "), "7u: a double Enter on the line only opens it");
            Sleep(520);
            check(drew("OWN CONTROLS") && drew("ON FOOT") && drew("MENUS") && drew("Walk") && drew("Run") && !drew("Tab before") &&
                      !drew("INSTALLED MODS") && !drew("Cancel"),
                  "7u: ... with that mod's settings by themselves: its headings as tabs, the first one's keys, no list, no Ok");
            if (failed)
                print_drawn("7u, the page");
            check(row("Own Controls")->on_command(row("Own Controls")->user, row("Own Controls")->entry, nullptr) == 1,
                  "7u: the pause menu's commands go to it");
            // A key picked is in the file a moment later, not at once.
            press(VK_RETURN);
            hud();
            hud();
            const int waits = says();
            press('G');
            hud();
            const std::string at_once = value("walk");
            Sleep(450);
            hud();
            check(waits == 2 && at_once == "W" && value("walk") == "G" && logged("page says: Walk is now G.") &&
                      count_logged("Your Keys: walk=G saved in '") == 1,
                  "7u: a key picked is saved by itself, 0.4 s later");
            check(value("run") == "Shift" && value("no") == "R" && read(ini).find("[Menus]") != std::string::npos,
                  "7u: ... and nothing else in the file is touched");
            // The tabs' own keys; Back's key changed on this page counts once it is saved, and not while it is still held.
            press('E');
            hud();
            const bool menus = drew("Tab before") && !drew("Run");
            press('Q');
            hud();
            check(menus && drew("Run") && !drew("Tab before"), "7u: E and Q, its keys for that, go from tab to tab");
            press('E');
            press(VK_DOWN);
            hud();
            press(VK_RETURN);
            hud();
            g_held = 'T';
            send('T', true);
            hud();
            Sleep(450);
            hud();
            const std::string back_now = value("no");
            for (int i = 0; i < 3; ++i) {
                send('T', true, true);
                hud();
            }
            const bool still_up = !logged("page closed") && says() != 0;
            g_held = 0;
            send('T', false);
            hud();
            press('R');
            hud();
            check(back_now == "T" && still_up && says() == 1 && !logged("page closed"),
                  "7u: Back is T now: held on after it was picked it closes nothing, and R doesn't any more");
            press('T');
            let_go();
            check(says() == 0 && g.returns == 1 && g.returned == row("Own Controls")->entry.id && logged("page closed"),
                  "7u: T closes the page, back on that line");
            // What was changed a moment before is saved as the page closes, by its key or by the game.
            check(open("Own Controls"), "7u: opened again");
            pick_key('H');
            const std::string before_close = value("walk");
            press('T');
            hud();
            check(before_close == "G" && value("walk") == "H", "7u: closed right after a change: saved then");
            let_go();
            check(open("Own Controls"), "7u: and again");
            pick_key('J');
            const std::string before_menu = value("walk");
            run(12, 0.016);   // the game goes on: its pause menu closed behind the page
            hud();
            hud();
            check(before_menu == "H" && value("walk") == "J" && says() == 0, "7u: the pause menu closed behind it right after a change: saved too");
            // The other two rows are as ever, and what Mods keeps unsaved stays kept while the line's page is used.
            check(open("Mods") && drew("INSTALLED MODS") && drew("Your Keys"), "7u: Mods opens the list, that mod in it");
            press(VK_RETURN);
            hud();
            press(VK_DOWN);
            pick_key('K');
            check(logged("page says: Run is now K."), "7u: ... with its settings there as well");
            press(VK_ESCAPE);   // Menu: closes without asking
            let_go();
            check(value("run") == "Shift" && logged("1 mod(s) with changes not saved, kept for the next time it opens"),
                  "7u: a change made there isn't saved by itself: it is kept");
            check(open("Own Controls"), "7u: the line's page after that");
            pick_key('L');
            press('T');
            let_go();
            check(value("walk") == "L" && value("run") == "Shift", "7u: ... saves its own change only");
            // The setting that waits on Mods, changed on the line's page too: the newer change counts, and is no change any more.
            check(open("Own Controls"), "7u: that setting on the line's page as well");
            press(VK_DOWN);
            pick_key('U');
            press('T');
            let_go();
            check(value("run") == "U" && open("Mods") && drew("Your Keys") && !drew("1 mod has changes from before, not saved yet."),
                  "7u: ... the newer one counts: Mods has nothing left to save");
            press(VK_RETURN);
            hud();
            press(VK_DOWN);
            press(VK_DOWN);
            pick_key('N');
            press(VK_ESCAPE);
            let_go();
            check(value("yes") == "Enter" && value("run") == "U", "7u: another change made on Mods is kept again");
            check(open("Mods") && drew("Your Keys") && drew("1 mod has changes from before, not saved yet."),
                  "7u: Mods once more: the change kept there is there still");
            press('T');   // Back: what is not saved is asked about
            hud();
            const bool asked = drew("LEAVE MODS?") && drew("Your Keys");
            press(VK_RETURN);   // Ok
            let_go();
            check(asked && value("yes") == "N" && value("run") == "U" && value("walk") == "L",
                  "7u: the change kept there is asked about, and saved beside the others");
            if (failed)
                print_drawn("7u, the question");
            check(g.returned == row("Mods")->entry.id, "7u: ... and back on Mods");
            check(open("Quit") && drew("QUIT THE GAME?"), "7u: Quit's question");
            press('T');
            let_go();
            check(says() == 0 && g.returned == row("Quit")->entry.id, "7u: T there too: back on Quit");
            // The file can't be written as the page closes: the change is there again the next time, and saved then.
            check(open("Own Controls"), "7u: the line's page once more");
            const std::string stays = read(ini);
            HANDLE held = CreateFileW(ini.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
            pick_key('V');
            press('T');
            let_go();
            const bool failed_then = held != INVALID_HANDLE_VALUE && read(ini) == stays && says() == 0;
            CloseHandle(held);
            const bool again = open("Own Controls", 0) && drew("V");
            Sleep(450);
            hud();
            hud();
            Sleep(450);
            hud();
            check(failed_then && again && value("walk") == "V" && value("run") == "U", "7u: what couldn't be saved as it closed is saved when it opens again");
            press('T');
            let_go();
            check(says() == 0 && open("Mods") && !drew("1 mod has changes from before, not saved yet."), "7u: ... and nothing waits on Mods");
            press('T');
            let_go();
            // Its files gone while the game runs: the usual page, that mod highlighted.
            DeleteFileW((own + L"\\modsettings.ini").c_str());
            DeleteFileW(ini.c_str());
            check(open("Own Controls") && drew("INSTALLED MODS") && drew("YourKeys") && logged("page opened: "),
                  "7u: its settings gone: the line opens the list, where that mod says why");
            if (failed)
                print_drawn("7u, the settings gone");
            const int rows_before = g.removed;
            shutdown(&host);
            check(g.removed == rows_before + 3 && rows_there().empty() && says() == 0, "7u: shut down with it up: all three rows go");
            write(own + L"\\modsettings.ini", says_it);
            write(ini, keys_were);

            // Not enough room (VISE has four rows for all plugins): the mod's line goes before Mods and Quit do.
            for (const auto& [others, want, said] :
                 {std::tuple<int, const char*, const char*>{1, "Own Controls | Mods | Quit", "\"Quit\" is in the pause menu now"},
                  {2, "Mods | Quit", "no room for all rows in the pause menu: \"Own Controls\" is out again, the settings of Your Keys are on"},
                  {3, "Mods", "VISE refused the Quit row (out_of_memory)"},
                  {4, "", "VISE refused the pause menu row \"Own Controls\" of Your Keys (out_of_memory)"}}) {
                const int n = others;
                auto crowded = start([n] { g.others = n; });
                check(init(&crowded, &info2) == VISE_OK, "7u: init beside other mods' rows");
                run(12, 0.016);
                const std::string what = "7u: " + std::to_string(others) + " other row(s): " + (*want ? want : "none of ours");
                check(rows_there() == want && logged(said), what.c_str());
                const int there = static_cast<int>(std::count_if(g.rows.begin(), g.rows.end(), [](const Fake::Row& r) { return r.there; }));
                const int gone_before = g.removed;
                shutdown(&crowded);
                check(g.removed == gone_before + there, "7u: ... and only those that are there are taken out at the end");
            }

            // Another plugin has a row of that name already (VISE takes a name once): the rows' names from before.
            for (const auto& [name, want, said] :
                 {std::tuple<const char*, const char*, const char*>{
                      "Mods", "Own Controls | Manage Mods | Quit",
                      "\"Manage Mods\" is in the pause menu now (another plugin has a row \"Mods\")"},
                  {"Quit", "Own Controls | Mods | Save & Quit",
                   "\"Save & Quit\" is in the pause menu now, below \"Mods\" (another plugin has a row \"Quit\")"},
                  {"Own Controls", "Mods | Quit",
                   "VISE refused the pause menu row \"Own Controls\" of Your Keys (already_registered)"}}) {
                const std::string other = name;
                auto beside = start([&other] {
                    g.others = 1;
                    g.taken = other;
                });
                check(init(&beside, &info2) == VISE_OK, "7u: init beside another plugin's row");
                run(12, 0.016);
                const bool rows_right = rows_there() == want && logged(said) && !logged("no room for all rows");
                const Fake::Row* r = nullptr;
                for (const char* mine : {"Manage Mods", "Mods"})
                    r = r ? r : row(mine);
                const bool opens = r && open(r->label.c_str()) && drew("INSTALLED MODS");
                check(rows_right && opens, ("7u: beside another plugin's row \"" + other + "\": " + want).c_str());
                shutdown(&beside);
                check(rows_there().empty(), "7u: ... and all are taken out at the end");
            }

            // That mod doesn't run: no line.
            FreeLibrary(its);
            auto alone = start([] {});
            check(init(&alone, &info2) == VISE_OK, "7u: init, without that mod running");
            run(12, 0.016);
            check(rows_there() == "Mods | Quit" && !logged("Own Controls"), "7u: no line then");
            shutdown(&alone);
            DeleteFileW(dll.c_str());
            clear(own);
            clear(mods + L"\\ManageMods");   // the page's copies for Undo
        }
        DestroyWindow(game);
        SetEnvironmentVariableW(L"LARP_DATA_DIR", no_saves.c_str());
        SetEnvironmentVariableW(L"LARP_MODS_DIR", nullptr);
        DeleteFileW((box + L"\\v6\\data").c_str());
        DeleteFileW((box + L"\\v6\\header").c_str());
        DeleteFileW((box + L"\\v7\\data").c_str());
        for (const std::wstring& f : {box + L"\\v7", box + L"\\v6", box,
                                      data + L"\\7952987A\\saves\\0009000000000001\\00000000-0000-0000-0000-00007952987a",
                                      data + L"\\7952987A\\saves\\0009000000000001", data + L"\\7952987A\\saves",
                                      data + L"\\7952987A", data, mods})
            RemoveDirectoryW(f.c_str());
    }
    // 8. ViceLiving turned off in the start menu (3.5.3), end to end: the
    //    start menu's page (ManageModsStartOpen) turns it off, its three files
    //    go; the game goes on without a restart, ViceLiving puts its phone's
    //    two files back once the game has loaded, and the script tick turns
    //    them off again.
    if (half1) {
        wchar_t temp[MAX_PATH] = {};
        GetTempPathW(MAX_PATH, temp);
        const std::wstring runner = std::wstring(temp) + L"row_timing_living";
        const std::wstring mods = runner + L"\\mods", plugins = runner + L"\\plugins", scripts = runner + L"\\scripts";
        for (const std::wstring& f : {runner, mods, plugins, scripts})
            CreateDirectoryW(f.c_str(), nullptr);
        const std::wstring own = plugins + L"\\ViceLiving.asi", link = plugins + L"\\ViceLivingLink.asi";
        const std::wstring phone = scripts + L"\\vice_living_phone.luau";
        const std::wstring own_off = plugins + L"\\.disabled\\ViceLiving.asi";
        const std::wstring link_off = plugins + L"\\.disabled\\ViceLivingLink.asi";
        const std::wstring phone_off = scripts + L"\\.disabled\\vice_living_phone.luau";
        for (const std::wstring* f : {&own_off, &link_off, &phone_off})
            DeleteFileW(f->c_str());
        const auto there = [](const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; };
        const std::wstring copy = plugins + L"\\ManageMods.asi";
        CopyFileW(argv[1], copy.c_str(), FALSE);
        write(own, std::string(2729472, 'x'));
        write(link, std::string(210432, 'l'));
        write(phone, "local VERSION = \"1.16\"\n");
        SetEnvironmentVariableW(L"LARP_MODS_DIR", mods.c_str());
        HMODULE m3 = LoadLibraryW(copy.c_str());
        if (m3)
            no_real_keys(m3);
        check(m3 != nullptr && m3 != m, "8: the plugin's copy in a runner's plugins folder loads");
        const auto init3 = m3 ? reinterpret_cast<InitFn>(GetProcAddress(m3, "vise_plugin_init")) : nullptr;
        const auto shutdown3 = m3 ? reinterpret_cast<ShutdownFn>(GetProcAddress(m3, "vise_plugin_shutdown")) : nullptr;
        const auto open = m3 ? reinterpret_cast<void* (*)(int32_t, void*)>(GetProcAddress(m3, "ManageModsStartOpen")) : nullptr;
        const auto input = m3 ? reinterpret_cast<int32_t (*)(void*, int32_t, int32_t, int32_t, int32_t)>(
                                    GetProcAddress(m3, "ManageModsStartInput"))
                              : nullptr;
        const auto state = m3 ? reinterpret_cast<int32_t (*)(void*)>(GetProcAddress(m3, "ManageModsStartState")) : nullptr;
        const auto close = m3 ? reinterpret_cast<void (*)(void*)>(GetProcAddress(m3, "ManageModsStartClose")) : nullptr;
        if (init3 && shutdown3 && open && input && state && close) {
            g = Fake{};
            g.frames = true;
            const auto host = make_host(true);
            vise_plugin_info_v1 info{};
            check(init3(&host, &info) == VISE_OK, "8: init");
            void* page = open(0, nullptr);
            check(page && logged("page opened from the start menu: 1 mod(s) found") && logged("(ViceLiving 1.17"),
                  "8: the start menu's page lists one mod, ViceLiving 1.17");
            const auto press = [&](int32_t vk) {
                input(page, 1, vk, 0, 0);
                input(page, 2, vk, 0, 0);
            };
            press(VK_LEFT);     // off
            press(VK_ESCAPE);   // out: it asks
            press(VK_RETURN);   // Ok
            check(state(page) == 1 && !there(own) && !there(link) && !there(phone) && there(own_off) && there(link_off) &&
                      there(phone_off),
                  "8: turned off there: its three files are gone from where the game loads them");
            close(page);
            // Start game: ViceLiving was loaded already. The game loads, the
            // scripts run.
            g.tick(g.tick_user, 0.016);
            CopyFileW(link_off.c_str(), link.c_str(), FALSE);
            CopyFileW(phone_off.c_str(), phone.c_str(), FALSE);
            check(there(link) && there(phone), "8: ViceLiving puts its phone's two files back");
            for (int i = 0; i < 24 && (there(link) || there(phone)); ++i) {
                Sleep(100);
                ++g.frame;
                g.tick(g.tick_user, 0.1);
            }
            check(!there(own) && !there(link) && !there(phone) && there(own_off) && there(link_off) && there(phone_off) &&
                      count_logged("was back after the mod was turned off: turned off again") == 2,
                  "8: ... and the script tick turns them off again, in the log too");
            shutdown3(&host);
        } else {
            check(false, "8: the plugin's functions");
        }
        SetEnvironmentVariableW(L"LARP_MODS_DIR", nullptr);
        for (const std::wstring* f : {&own, &link, &phone, &own_off, &link_off, &phone_off})
            DeleteFileW(f->c_str());
        for (const std::wstring& f : {plugins + L"\\.disabled", scripts + L"\\.disabled", scripts, mods})
            RemoveDirectoryW(f.c_str());
        // The copy stays loaded (pinned) until this test ends, as in 6.
    }
    clear(no_saves);
    for (const auto& line : g.log)
        std::printf("    log: %s\n", line.c_str());
    std::printf(failed ? "FAILED (%d failed)\n" : "all passed (%d failed)\n", failed);
    return failed ? 1 : 0;
}
