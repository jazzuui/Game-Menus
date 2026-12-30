// ----------------------------------------- Quit (3.2.0; Save & Quit) ----
// (How it goes: the Quit part before the plugin's own code.)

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
        write_log(VISE_LOG_WARN, std::string("Quit: VISE refused ") + name + " (" +
                                     (status == VISE_OK ? std::string("no value back") : status_name(status)) +
                                     "); Quit goes without it (logged once)");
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
// Ctrl, Alt and the Windows key have to be let go first (a mod can have one of
// them for the menus' A, which pressed Save & Quit): with them Esc is Windows'
// own. Held on, nothing is pressed, and the popup asks for it (3.9.0).
void tap_key(uint32_t vk)
{
    std::thread([vk] {
        const auto held = [] {
            return key_down(VK_CONTROL) || key_down(VK_MENU) || key_down(VK_LWIN) || key_down(VK_RWIN);
        };
        for (int i = 0; i < 100 && held(); ++i)
            Sleep(20);
        if (held() || !game_in_front()) {
            write_log(VISE_LOG_WARN, std::string("Save & Quit: the pause menu's key wasn't pressed: ") +
                                         (held() ? "Ctrl, Alt or the Windows key is held" : "another window is in front"));
            return;
        }
        INPUT in[1]{};
        in[0].type = INPUT_KEYBOARD;
        in[0].ki.wVk = static_cast<WORD>(vk);
        in[0].ki.wScan = static_cast<WORD>(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC));
        in[0].ki.dwFlags = is_extended(vk) ? KEYEVENTF_EXTENDEDKEY : 0;   // Home, not Num 7 (3.9.0)
        if (SendInput(1, in, sizeof(INPUT)) != 1)
            write_log(VISE_LOG_WARN, "Save & Quit: Windows didn't take the key for the pause menu (error " +
                                         std::to_string(GetLastError()) + ")");
        Sleep(120);
        in[0].ki.dwFlags |= KEYEVENTF_KEYUP;
        SendInput(1, in, sizeof(INPUT));
    }).detach();
}

bool game_in_front()
{
    HWND front = GetForegroundWindow();
    DWORD pid = 0;
    if (front)
        GetWindowThreadProcessId(front, &pid);
    return front && pid == GetCurrentProcessId();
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
        write_log(VISE_LOG_WARN, std::string("Quit: giving the pause menu its buttons back: ") + status_name(status));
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
        if (!e.down || e.repeat || (held_with(vk, e.held) & (VISE_KEY_MOD_CTRL | VISE_KEY_MOD_ALT)))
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

// The overlay thread, every frame (under mutex): Quit's popup or its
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
                logs.push_back({VISE_LOG_INFO, std::string("Quit: the game closed its pause menu (its Menu "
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

    // Quitting without saving: the game should be gone by now. Still here, the
    // popup says it didn't close, with Ok.
    if (q.stage == kQuitQuitting && !q.close_failed && now - q.since >= kQuitCloseWait) {
        {
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            if (p.quit.stage == kQuitQuitting && !p.quit.close_failed) {
                p.quit.close_failed = true;
                p.quit.button = 0;
            }
            q = p.quit;
        }
        write_log(VISE_LOG_WARN, "Quit: the game didn't close within " +
                                     std::to_string(static_cast<int>(kQuitCloseWait)) +
                                     " s of its window's close; the popup says so");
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
    // Before the note that asks for the pause menu to be closed too (by_hand).
    if (q.stage == kQuitLeaving || (q.stage == kQuitResuming && q.by_hand && q.page)) {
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
                if (p.quit.stage == q.stage && p.quit.page) {
                    if (q.stage == kQuitLeaving)
                        p.quit.stage = kQuitOff;
                    p.quit.since = now;
                    p.quit.page = false;
                    back = true;
                }
            }
            if (back)
                let_go_quit_page(p, true);
            if (q.stage == kQuitLeaving)
                return false;
        }
        if (q.stage == kQuitLeaving)
            return true;
    }

    const bool popup =
        q.stage == kQuitAsk || q.stage == kQuitRefused || q.stage == kQuitResuming || q.stage == kQuitQuitting;
    const bool f10_open = popup && vodka_settings_take(p, buttons, now);
    if (popup && !f10_open) {
        int pick = -1;
        const std::vector<Act> acts = quit_input(p, draw, buttons, now, pick);
        QuitDo todo = kQuitStay;
        std::string quit_as;   // quitting without saving: the button, and why the game couldn't save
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
                    logs.push_back({VISE_LOG_INFO, std::string("Quit: back to the pause menu (from ") +
                                                       stage_name(Q.stage) + ")"});
                    Q.stage = kQuitLeaving;
                    Q.since = now;
                    p.quit_let_go_at = 0.0;
                }
                if (todo == kQuitGoQuit || todo == kQuitGoUnsaved) {
                    quit_as = std::string(todo == kQuitGoQuit ? "Quit anyway" : "Quit without saving") + " pressed" +
                              (Q.stage == kQuitRefused ? " (it can't save: " + Q.refusal.why + ")"
                               : Q.tried               ? " (the last try didn't save: " + Q.tried_why + ")"
                                                       : std::string{});
                    if (todo == kQuitGoQuit && Q.ignore)
                        Q.closing = kClosingKept;
                    Q.stage = kQuitQuitting;
                    Q.since = now;
                    Q.button = 0;
                    Q.close_failed = false;
                }
            }
            q = Q;
        }
        if (todo == kQuitGoQuit || todo == kQuitGoUnsaved) {
            // Quit without saving, Quit anyway: the game's window is told to
            // close now, from the pause menu (VODKA ends the game; no save is
            // made). The popup keeps the pause menu's commands while it goes.
            p.quit_closed = true;
            const HWND window = game_window();
            RunStart start;
            {
                std::lock_guard<std::mutex> lock(p.quit_mutex);
                start = p.run_start;
            }
            if (todo == kQuitGoQuit) {
                drop_quit_note(start);   // the last autosave counts
            } else {
                // This run's autosaves first (the game stands still behind the
                // pause menu): the next start goes on from before them. Also
                // when the game has to be closed by hand.
                std::string how;
                const Ignored done = ignore_this_run(start, process_started(), how);
                logs.push_back({done == kIgnoredNow || !start.why.empty() ? VISE_LOG_INFO : VISE_LOG_WARN,
                                "Quit without saving: " + how});
                std::lock_guard<std::mutex> lock(p.quit_mutex);
                if (p.quit.ignore)
                    p.quit.closing = done == kIgnoredNow ? kClosingIgnored
                                     : done == kIgnoredNextStart ? kClosingNextStart
                                                                 : kClosingNotIgnored;
                q = p.quit;
            }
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
                            "Quit: " + quit_as + ": " +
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
            p.quit_let_go_at = 0.0;
            {
                std::lock_guard<std::mutex> lock(p.quit_mutex);
                if (p.quit.stage == kQuitAsk) {
                    p.quit.stage = kQuitResuming;
                    p.quit.by_hand = !vk;
                    p.quit.since = now;
                    p.quit_before = before;
                    p.quit_have_saves = !folders.empty();
                    // The save about to be made is the player's own: nothing of
                    // a Quit without saving before it (the game didn't close)
                    // is done to it at the next start.
                    drop_quit_note(p.run_start);
                }
                q = p.quit;
            }
            std::string where;
            for (const AutosaveBox& b : before)
                where += (where.empty() ? "" : ", ") + utf8(leaf(b.path)) + " at v" + std::to_string(b.version);
            if (vk && front) {
                p.menu_vk = vk;
                p.menu_quiet_until = now + 2.6;   // (tap_key waits 2 s at most)
                tap_key(vk);
            }
            logs.push_back({VISE_LOG_INFO,
                            std::string("Save & Quit pressed: ") +
                                (vk && front ? "the pause menu closes (" + key_cap(vk, p.quit_layouts) +
                                                   ", VODKA's Menu key, pressed for the game)"
                                             : !vk ? std::string("no key for Menu that could be pressed: the pause menu "
                                                                 "has its commands back, and a note asks to close it")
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
    p.quit_layout = draw_quit(overlay_painter(p, draw), draw->viewport_width, draw->viewport_height, q, now);
    return true;
}
