# Manage Mods 3.3.0: the plugin's (J) and the tests' (T) edits, run by
# splice.py after the ones before them. Every edit must match exactly once.
# (J, T, edit come from splice.py.)

# ------------------------------------------------------------ the plugin ----
# A mod's settings in VODKA's data folder or the larp folder (Places::homes):
# the page's and the scan's places.
J = edit(J, '''    Places at;
    at.user_mods = p->root;
''', '''    Places at;
    at.user_mods = p->root;
    at.homes = settings_homes();
''')
T = edit(T, '''    Places at;
    at.user_mods = mods_root();
''', '''    Places at;
    at.user_mods = mods_root();
    at.homes = settings_homes();
''')

J = edit(J, '''    std::pair<std::string, std::string> street_rep;   // under street_mutex: the Rep and Next rows' text
};''', '''    std::pair<std::string, std::string> street_rep;   // under street_mutex: the Rep and Next rows' text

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
};''')

# The painter: VISE 0.9's gradient, and the palms in a canvas of their own.
J = edit(J, '''        return br.draw_canvas(br.ctx, p.canvas, static_cast<float>(b.x), static_cast<float>(b.y),
                              static_cast<float>(b.w), static_cast<float>(b.h), 1.0f, 1.0f, 1.0f, 1.0f) != 0;
    };
    return paint;
}''', '''        return br.draw_canvas(br.ctx, p.canvas, static_cast<float>(b.x), static_cast<float>(b.y),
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
}''')

# What is used now: the pad, or the keyboard and the mouse.
J = edit(J, '''// VODKA's own settings (F10) take the keys, the mouse and the pad while they''', '''// What is used now (3.3.0): a pad's button pressed makes it the pad; the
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

// VODKA's own settings (F10) take the keys, the mouse and the pad while they''')
J = edit(J, '''            write_log(VISE_LOG_INFO, "VODKA's settings (F10) are open: the page steps aside (not drawn, no keys, mouse or "
                                     "pad) until they close");''', '''            write_log(VISE_LOG_INFO, "VODKA's settings (F10) are open: the page takes no keys, mouse or pad until they "
                                     "close");''')

# game_in_front is wanted by track_device, before Save & Quit's part: it moves up.
J = edit(J, '''bool game_in_front()
{
    HWND front = GetForegroundWindow();
    DWORD pid = 0;
    if (front)
        GetWindowThreadProcessId(front, &pid);
    return front && pid == GetCurrentProcessId();
}

''', '')
J = edit(J, '''// The mouse's left and right buttons as the user has them (swapped or not;''', '''// Whether the window in front is the game's.
bool game_in_front()
{
    HWND front = GetForegroundWindow();
    DWORD pid = 0;
    if (front)
        GetWindowThreadProcessId(front, &pid);
    return front && pid == GetCurrentProcessId();
}

// The mouse's left and right buttons as the user has them (swapped or not;''')

# VODKA's settings' size, and the page drawn around them.
J = edit(J, '''// Opens a web page in the browser, on a thread of its own (the shell may''', '''// VODKA's settings' size (F10, Settings menu size: menu_scale, 75 to 115%):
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
                data = local + L"\\\\larp\\\\data";
        }
        while (!data.empty() && (data.back() == L'\\\\' || data.back() == L'/'))
            data.pop_back();
        for (const std::wstring& title : data.empty() ? std::vector<std::wstring>{} : subfolders(data)) {
            if (const auto text = read_file(data + L"\\\\" + title + L"\\\\settings.ini")) {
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

// Opens a web page in the browser, on a thread of its own (the shell may''')

# on_hud: what is used now; the page around VODKA's settings.
J = edit(J, '''    const bool f10_open = vodka_settings_take(*p, buttons, now);
    if (!f10_open) {
        take_keys(*p, now);''', '''    track_device(*p, buttons);
    const bool f10_open = vodka_settings_take(*p, buttons, now);
    if (!f10_open) {
        take_keys(*p, now);''')
J = edit(J, '''    if (f10_open)
        return;   // VODKA's settings (F10) show while they are open: the page steps aside
    if (draw->size < offsetof(vise_draw_api_v1, measure_text) + sizeof(void*) || !draw->draw_rect ||
        !draw->draw_rect_outline || !draw->draw_text || !draw->measure_text)
        return;
    p->layout = draw_page(overlay_painter(*p, draw), draw->viewport_width, draw->viewport_height, p->page, now);
}''', '''    if (f10_open && !can_clip(draw))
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
}''')

# A key: the keyboard is what is used now.
J = edit(J, '''void VISE_CALL on_key(void* user, uint32_t vk, int32_t down, uint32_t modifiers)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p || (!p->consuming.load() && !p->quit_consuming.load()))
        return;''', '''void VISE_CALL on_key(void* user, uint32_t vk, int32_t down, uint32_t modifiers)
{
    auto* p = static_cast<Plugin*>(user);
    if (p && down && !(modifiers & VISE_KEY_MOD_REPEAT))
        p->pad_used.store(false, std::memory_order_relaxed);   // a key: the keyboard is what is used now
    if (!p || (!p->consuming.load() && !p->quit_consuming.load()))
        return;''')

# Opening: what picked the row is what is used now.
J = edit(J, '''        // Buttons held now (A, which picked the row) count once let go.
        p->pad.prev = pad_buttons(p->pad, seconds());
        p->pad.held = -1;''', '''        // Buttons held now (A, which picked the row) count once let go.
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
        p->page.pad = p->pad_used.load();''')

# Street Scene's race script runs: its tile goes on the phone.
J = edit(J, '''    if (event == "street_race:hello") {
        send_street(*p);''', '''    if (event == "street_race:hello") {
        if (!p->street_alive.exchange(true))
            write_log(VISE_LOG_INFO, "Street Scene's race script runs: Call for a Race goes on the phone's home");
        send_street(*p);''')

# The tile, on the script tick.
J = edit(J, '''vise_status_t add_row(Plugin& p);

void VISE_CALL on_tick(void* user, double dt)''', '''// --------------------------------------------- Call for a Race (3.3.0) ----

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
                              GetFileAttributesW((p.runner + L"\\\\scripts\\\\street_scene.luau").c_str()) !=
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

void VISE_CALL on_tick(void* user, double dt)''')
J = edit(J, '''    if (g_plugin != p)
        return;   // a tick a moment past shutdown calls no native
    vise_native_ctx_v1 call{};''', '''    if (g_plugin != p)
        return;   // a tick a moment past shutdown calls no native
    race_tile(*p);
    vise_native_ctx_v1 call{};''')

# --------------------------------------------------------------- the tests ----
T = edit(T, '''    paint.backdrop = [&canvas, backdrop](const Box& b) {
        if (!backdrop)
            return false;
        static const auto pixels = make_backdrop(128, 72);
        canvas.picture(b, pixels, 128, 72);
        return true;
    };
    return paint;
}''', '''    paint.backdrop = [&canvas, backdrop](const Box& b) {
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
    return paint;
}''')
T = edit(T, '''    // A small picture stretched over the box, read between its pixels.
    void picture(const Box& b, const std::vector<uint8_t>& src, int sw, int sh)
    {''', '''    // A small picture stretched over the box, read between its pixels (with
    // its see-through parts when `see_through`).
    void picture(const Box& b, const std::vector<uint8_t>& src, int sw, int sh, bool see_through = false)
    {''')
T = edit(T, '''            float c[3];
            for (int i = 0; i < 3; ++i) {
                const auto at = [&](int xx, int yy) { return src[(static_cast<std::size_t>(yy) * sw + xx) * 4u + i]; };
                const double top = at(x0, y0) * (1 - fx) + at(x1, y0) * fx;
                const double bottom = at(x0, y1) * (1 - fx) + at(x1, y1) * fx;
                c[i] = static_cast<float>((top * (1 - fy) + bottom * fy) / 255.0);
            }
            blend(x, y, c[0], c[1], c[2], 1.0f);''', '''            float c[4];
            for (int i = 0; i < 4; ++i) {
                const auto at = [&](int xx, int yy) { return src[(static_cast<std::size_t>(yy) * sw + xx) * 4u + i]; };
                const double top = at(x0, y0) * (1 - fx) + at(x1, y0) * fx;
                const double bottom = at(x0, y1) * (1 - fx) + at(x1, y1) * fx;
                c[i] = static_cast<float>((top * (1 - fy) + bottom * fy) / 255.0);
            }
            blend(x, y, c[0], c[1], c[2], see_through ? c[3] : 1.0f);''')

# Save & Quit's popup: what is used now names its buttons too.
J = edit(J, '''        p->pad.prev = pad_buttons(p->pad, now);   // A, which picked the row, counts once let go
        p->pad.held = -1;
        p->mouse_seen = false;
        std::tie(p->mouse_left, p->mouse_right) = mouse_buttons();
        p->quit_layout = QuitLayout{};''', '''        p->pad.prev = pad_buttons(p->pad, now);   // A, which picked the row, counts once let go
        p->pad.held = -1;
        p->mouse_seen = false;
        std::tie(p->mouse_left, p->mouse_right) = mouse_buttons();
        // What picked the row is what is used now (3.3.0).
        if (p->pad.prev & XINPUT_GAMEPAD_A)
            p->pad_used = true;
        else if (!p->wait_up.empty() || p->mouse_left || p->mouse_right)
            p->pad_used = false;
        p->device_buttons = p->pad.prev;
        p->quit_layout = QuitLayout{};''')
J = edit(J, '''        q.back_key = back_key_name(p->keys) == "Esc" ? "Esc" : "Backspace";
        q.menu_key = menu ? key_cap(menu, p->quit_layouts) : std::string{};
        q.since = now;''', '''        q.back_key = back_key_name(p->keys) == "Esc" ? "Esc" : "Backspace";
        q.menu_key = menu ? key_cap(menu, p->quit_layouts) : std::string{};
        q.pad = p->pad_used.load();
        q.since = now;''')
J = edit(J, '''    const bool popup =
        q.stage == kQuitAsk || q.stage == kQuitRefused || q.stage == kQuitResuming || q.stage == kQuitQuitting;
    const bool f10_open = popup && vodka_settings_take(p, buttons, now);''', '''    const bool popup =
        q.stage == kQuitAsk || q.stage == kQuitRefused || q.stage == kQuitResuming || q.stage == kQuitQuitting;
    if (popup)
        track_device(p, buttons);
    const bool f10_open = popup && vodka_settings_take(p, buttons, now);''')
J = edit(J, '''    if (q.stage == kQuitOff)
        return false;
    p.quit_layout = draw_quit(overlay_painter(p, draw), draw->viewport_width, draw->viewport_height, q, now);
    return true;''', '''    if (q.stage == kQuitOff)
        return false;
    q.pad = p.pad_used.load(std::memory_order_relaxed);
    p.quit_layout = draw_quit(overlay_painter(p, draw), draw->viewport_width, draw->viewport_height, q, now);
    return true;''')

# A mod's settings shown and closed go to the log (a game test waits for it
# after a click on the Settings or Info tab).
J = edit(J, """    // What the page says goes to the log too (a refused key, a swap).
    if (p->page.status != p->said) {""", """    // A mod's settings shown (its Settings tab) and closed go to the log too.
    if (p->page.mode != p->mode_said || (p->page.mode == kWindow && p->page.mod != p->mod_said)) {
        if (p->page.mode == kWindow && !p->page.mods.empty())
            write_log(VISE_LOG_INFO, "settings shown: " + p->page.mods[static_cast<std::size_t>(p->page.mod)].name);
        else if (p->mode_said == kWindow)
            write_log(VISE_LOG_INFO, "settings closed: the info again");
        p->mode_said = p->page.mode;
        p->mod_said = p->page.mod;
    }
    // What the page says goes to the log too (a refused key, a swap).
    if (p->page.status != p->said) {""")
