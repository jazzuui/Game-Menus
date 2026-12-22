// A stand-in VISE for ManageMods.asi (Mod Settings 1.0.1 on): when the pause menu row is
// added, and (2.0.1) that an Accept VISE gives the row while the game runs
// goes on to the game; (3.2.0) the Save & Quit row below it, end to end
// with a stand-in game: its natives, a saves folder, the overlay and a
// window for the close; (3.5.3) that a mod turned off in the start menu stays
// off when it puts its files back. Usage: row_timing.exe <ManageMods.asi>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <vise.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

struct Fake {
    std::vector<std::string> log;
    int attempts = 0;           // register_pause_entry calls
    int added = 0;              // ... that VISE took
    int removed = 0;            // unregister_pause_entry of the entry added last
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
    // The rows VISE took, in order (3.2.0: Manage Mods, then Save & Quit).
    // label, entry and on_select above are the first one's.
    struct Row {
        std::string label;
        vise_handle_t entry{};
        vise_pause_select_fn on_select = nullptr;
        vise_pause_command_fn on_command = nullptr;
        void* user = nullptr;
    };
    std::vector<Row> rows;
    int unpages = 0;            // set_pause_page_active(..., 0) calls
    int returns = 0;            // return_to_pause_entry calls
    vise_hud_fn hud = nullptr;
    void* hud_user = nullptr;
    vise_key_fn key = nullptr;
    void* key_user = nullptr;
    // Save & Quit's natives: the player, what the game is up to, the save.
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
    if (!ok)
        ++failed;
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
    if (g.refuse != VISE_OK)
        return g.refuse;
    ++g.added;
    *out = {200u + static_cast<uint32_t>(g.added), 7};
    g.rows.push_back({std::string(desc->label.data, desc->label.len), *out, desc->on_select, desc->on_command, desc->user});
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
    for (const auto& r : g.rows) {
        if (handle.id == r.entry.id && handle.generation == r.entry.generation && handle.id != 0)
            ++g.removed;
    }
    return VISE_OK;
}
vise_status_t VISE_CALL f_set_pause_page_active(void*, vise_handle_t, int32_t active)
{
    g.pages += active ? 1 : 0;
    g.unpages += active ? 0 : 1;
    return VISE_OK;
}
vise_status_t VISE_CALL f_return_to_pause_entry(void*, vise_handle_t)
{
    ++g.returns;
    return VISE_OK;
}

// The overlay: what is written is kept; words are half their size wide a letter.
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
    *w = static_cast<float>(s.len) * size * 0.5f;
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

int wmain(int argc, wchar_t** argv)
{
    if (argc < 2) {
        std::printf("usage: row_timing.exe <ManageMods.asi>\n");
        return 2;
    }
    HMODULE m = LoadLibraryW(argv[1]);
    check(m != nullptr, "plugin loads");
    if (!m)
        return 1;
    const auto init = reinterpret_cast<InitFn>(GetProcAddress(m, "vise_plugin_init"));
    const auto shutdown = reinterpret_cast<ShutdownFn>(GetProcAddress(m, "vise_plugin_shutdown"));
    check(init && shutdown, "plugin exports init and shutdown");
    if (!init || !shutdown)
        return 1;

    // 1. With a script tick: no row at load; the first tick adds it, once.
    {
        g = Fake{};
        const auto host = make_host(true);
        vise_plugin_info_v1 info{};
        check(init(&host, &info) == VISE_OK, "1: init");
        check(std::string(info.version.data, info.version.len) == "3.5.3", "1: version 3.5.3");
        check(g.attempts == 0, "1: no row while VISE loads the plugin");
        check(logged("joins the pause menu, below Settings, with \"Save & Quit\" below it, once the game has loaded"),
              "1: the log says it waits, and Save & Quit with it");
        check(g.tick != nullptr, "1: a script tick is registered");
        if (g.tick)
            g.tick(g.tick_user, 0.016);
        check(g.added == 2 && g.rows.size() == 2 && g.rows[0].label == "Manage Mods" && g.rows[1].label == "Save & Quit",
              "1: the first tick adds the row \"Manage Mods\", then \"Save & Quit\" below it");
        check(logged("\"Manage Mods\" is in the pause menu now"), "1: the log says it is there");
        check(logged("\"Save & Quit\" is in the pause menu now, below \"Manage Mods\""), "1: ... and Save & Quit below it");
        for (int i = 0; i < 5 && g.tick; ++i)
            g.tick(g.tick_user, 0.016);
        check(g.attempts == 2, "1: later ticks add nothing");
        shutdown(&host);
        check(g.removed == 2, "1: shutdown removes both rows");
    }
    // 2. Without a script tick: the row is added at load, as in 1.0.0.
    {
        g = Fake{};
        const auto host = make_host(false);
        vise_plugin_info_v1 info{};
        check(init(&host, &info) == VISE_OK, "2: init");
        check(g.added == 1 && g.label == "Manage Mods", "2: no tick: the row is added at load, not Save & Quit");
        check(logged("is in the pause menu, below Settings"), "2: the log says it is there");
        check(logged("Save & Quit isn't added"), "2: ... and that Save & Quit isn't (it saves on the tick)");
        shutdown(&host);
        check(g.removed == 1, "2: shutdown removes the row");
    }
    // 3. Shut down before the first tick, then a tick a moment later: no row.
    {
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
    {
        g = Fake{};
        g.refuse = VISE_ERR_OUT_OF_MEMORY;
        const auto host = make_host(true);
        vise_plugin_info_v1 info{};
        check(init(&host, &info) == VISE_OK, "4: init");
        for (int i = 0; i < 4 && g.tick; ++i)
            g.tick(g.tick_user, 0.016);
        check(g.attempts == 2, "4: one attempt a row");
        check(count_logged("VISE refused the pause menu row (") == 1 && count_logged("VISE refused the Save & Quit row (") == 1,
              "4: one warning a row");
        shutdown(&host);
        check(g.removed == 0, "4: no row to remove");
    }
    // 5. VISE gives the row an Accept while the game runs (it kept the row's
    //    focus after the pause menu closed, and the phone's A came): it goes
    //    on to the game. In the pause menu (the frame count still) the row
    //    opens the page. The page reads an empty mods folder.
    {
        wchar_t temp[MAX_PATH] = {};
        GetTempPathW(MAX_PATH, temp);
        const std::wstring mods = std::wstring(temp) + L"row_timing_mods";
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
        check(g.added == 2 && g.on_select != nullptr && g.label == "Manage Mods", "5: the row is there (and Save & Quit)");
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
    {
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
        write(json, "{\"set_accept\":2,\"set_cops\":3,\"set_rivals\":3,\"set_rubber\":false,\"set_sound\":3,\"set_spots\":1}");
        DeleteFileW(app.c_str());
        SetEnvironmentVariableW(L"LARP_MODS_DIR", mods.c_str());
        HMODULE m2 = LoadLibraryW(copy.c_str());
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
                      g.sent[0].payload == "{\"spots\":1,\"rivals\":3,\"accept\":2,\"cops\":3,\"rubber\":false,\"sound\":3}" &&
                      g.sent[0].flags == VISE_EVENT_EMIT_DEFERRED,
                  "6: street_race:hello: the settings from its storage file, queued for the scripts");
            check(logged("Street Scene's race script asked for its settings: sent {\"spots\":1"), "6: the log says so");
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
    // 7. Save & Quit (3.2.0), end to end with a stand-in game: what it reads
    //    while the game runs, the question and the "can't save" popup in the
    //    pause menu (the frame count still), the save once the pause menu has
    //    closed, the new save in a stand-in saves folder, then the close to
    //    the game's window (a window of this test's, out of sight).
    {
        wchar_t temp[MAX_PATH] = {};
        GetTempPathW(MAX_PATH, temp);
        const std::wstring data = std::wstring(temp) + L"row_timing_data";
        const std::wstring box = data + L"\\7952987A\\saves\\0009000000000001\\00000000-0000-0000-0000-00007952987a\\SARC0015~t";
        for (const std::wstring& f : {data, data + L"\\7952987A", data + L"\\7952987A\\saves",
                                      data + L"\\7952987A\\saves\\0009000000000001",
                                      data + L"\\7952987A\\saves\\0009000000000001\\00000000-0000-0000-0000-00007952987a", box,
                                      box + L"\\v5"})
            CreateDirectoryW(f.c_str(), nullptr);
        write(box + L"\\v5\\data", std::string(64, 'a'));
        SetEnvironmentVariableW(L"LARP_DATA_DIR", data.c_str());
        const std::wstring mods = std::wstring(temp) + L"row_timing_mods";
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
        {
            auto host = start([] {});
            vise_plugin_info_v1 info{};
            check(init(&host, &info) == VISE_OK, "7a: init");
            run(12, 0.016);
            check(logged("Save & Quit reads: wanted 0, fighting 0 (the player at 1.5, -2.0, 30.3; the game's clock 14:05)"),
                  "7a: what it reads while the game runs, logged, with where the player is");
            Sleep(400);   // the pause menu: no ticks
            const Fake::Row* row = quit_row();
            check(row && row->on_select(row->user, row->entry) == 1 && g.pages == 1,
                  "7a: in the pause menu, Save & Quit opens its popup");
            check(logged("Save & Quit picked: wanted 0, fighting 0; asks first"), "7a: the log says it asks first");
            check(row && row->on_command && row->on_command(row->user, row->entry, nullptr) == 1,
                  "7a: the pause menu's commands go to the popup");
            vise_pause_command_v1 cmd{};
            cmd.size = sizeof cmd;
            cmd.kind = VISE_PAUSE_CMD_UNKNOWN;
            cmd.event_rva = 0x6318180;
            check(row && row->on_command(row->user, row->entry, &cmd) == 1, "7a: ... any of them");
            hud();
            check(drew("SAVE AND QUIT?") && drew("Save & Quit") && drew("Cancel"), "7a: the question, Save & Quit and Cancel");
            press(VK_RETURN);
            hud();
            check(logged("Save & Quit pressed: the game's window isn't in front"), "7a: Enter: pressed (no key to the game: not in front)");
            check(row && row->on_command(row->user, row->entry, &cmd) == 1,
                  "7a: Save & Quit pressed: the pause menu's commands still go to the popup (the Menu key isn't one)");
            check(logged("SARC0015~t at v5"), "7a: the autosave as it was: v5");
            check(drew("Closing the pause menu"), "7a: the popup says the pause menu closes");
            Sleep(1600);
            hud();
            check(drew("Close the pause menu (Esc) to save and quit."),
                  "7a: still open 1.5 s on: it asks for it to be closed (by its key: the keyboard is used)");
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
            check(logged("the save is coming in: SARC0015~t\\v6 (100 bytes so far)"), "7a: the new save seen");
            write(box + L"\\v6\\header", std::string(28, 'h'));
            for (int i = 0; i < 12 && !logged("saved ("); ++i) {
                Sleep(300);
                run(1, 0.05);
            }
            check(logged("saved (SARC0015~t\\v6, 128 bytes); the game closes"), "7a: its size the same a second: saved");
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
        {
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
        {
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
        {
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
        {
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
        {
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
        {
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
            check(logged("Save & Quit picked") && !logged("back to the pause menu"), "7g: Right: Cancel highlighted");
            press(VK_RETURN);
            hud();
            check(logged("back to the pause menu (from asking)"), "7g: Enter on Cancel: back");
            hud();
            Sleep(200);
            hud();
            check(g.returns == 1 && g.save_asked == 0, "7g: the pause menu has its commands back; nothing saved");
            shutdown(&host);
        }
        // h. Can't save (the police): Quit anyway closes the game at once,
        //    from the pause menu, and nothing is saved.
        {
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
            check(logged("(its window's close); the autosave now: SARC0015~t at v6"),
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
        {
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
            check(logged("the game didn't close within 10 s of Quit anyway"), "7i: still here 10 s on: logged");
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
            check(drew("SAVE AND QUIT?") && !drew("Quit anyway"), "7i: ... with Save & Quit and Cancel (no try failed)");
            press(VK_RETURN);
            hud();
            run(5, 0.016);
            check(g.save_asked == 1, "7i: the save asked for");
            CreateDirectoryW((box + L"\\v7").c_str(), nullptr);
            write(box + L"\\v7\\data", std::string(90, 'c'));
            for (int i = 0; i < 16 && !logged("saved (SARC0015~t\\v7"); ++i) {
                Sleep(300);
                run(1, 0.05);
            }
            check(logged("saved (SARC0015~t\\v7, 90 bytes); the game closes"), "7i: saved");
            Sleep(700);
            run(1, 0.05);
            hud();
            check(g.closes == 2, "7i: the close went to the game's window again, after the save");
            shutdown(&host);
        }

        // j. A try didn't save (the game said no): the note says how to quit
        //    without saving; the next pick offers Quit anyway beside Save &
        //    Quit and Cancel, and it closes the game.
        {
            auto host = start([] { g.save_answer = 0; });
            vise_plugin_info_v1 info{};
            check(init(&host, &info) == VISE_OK, "7j: init");
            run(12, 0.016);
            Sleep(400);
            const Fake::Row* row = quit_row();
            check(row && row->on_select(row->user, row->entry) == 1, "7j: the question");
            hud();
            check(!drew("Quit anyway"), "7j: no Quit anyway before a try");
            press(VK_RETURN);
            hud();
            run(5, 0.016);
            hud();
            check(drew("COULDN'T SAVE") && drew("The game stays open. To quit without saving, pick Save & Quit again."),
                  "7j: the note says how to quit without saving");
            if (failed)
                print_drawn("7j note");
            Sleep(400);   // the pause menu again
            check(row && row->on_select(row->user, row->entry) == 1, "7j: picked again");
            check(logged("asks first; Quit anyway offered too (a try didn't save)"), "7j: the log says Quit anyway is offered");
            hud();
            check(drew("SAVE AND QUIT?") && drew("The last try didn't save. The game didn't take the save.") &&
                      drew("Save & Quit") && drew("Quit anyway") && drew("Cancel"),
                  "7j: the question says the last try didn't save; Save & Quit, Quit anyway, Cancel");
            if (failed)
                print_drawn("7j");
            press(VK_RIGHT);
            hud();
            check(drew("Closes the game now. The game will not be saved."), "7j: Right: Quit anyway");
            press(VK_RETURN);
            hud();
            check(g.closes == 1 && logged("Quit anyway pressed (the last try didn't save: The game didn't take the save.)"),
                  "7j: Enter: the game closes without saving");
            check(g.save_asked == 1, "7j: no second save asked for");
            shutdown(&host);
        }

        // k. One star: Down and Up go between Ok and Quit anyway; Esc goes
        //    back, and nothing closes.
        {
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
        DestroyWindow(game);
        SetEnvironmentVariableW(L"LARP_DATA_DIR", nullptr);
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
    {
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
    for (const auto& line : g.log)
        std::printf("    log: %s\n", line.c_str());
    std::printf(failed ? "FAILED (%d failed)\n" : "all passed (%d failed)\n", failed);
    return failed ? 1 : 0;
}
