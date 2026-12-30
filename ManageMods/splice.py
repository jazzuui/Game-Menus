"""Builds manage_mods.cpp from mod_settings.cpp (2.1.0) and the fragments in frag."""
import io
import os
import re
import sys

here = os.path.dirname(os.path.abspath(__file__))
src = io.open(os.path.join(here, 'mod_settings.cpp'), encoding='utf-8', newline='').read()
nl = '\r\n' if '\r\n' in src else '\n'
lines = src.split(nl)


def frag(name):
    t = io.open(os.path.join(here, 'frag', name + '.cpp'), encoding='utf-8').read()
    t = t.replace('\r\n', '\n')
    if t.endswith('\n'):
        t = t[:-1]
    return t


def seg(a, b):
    """Original lines a..b (1-based, inclusive)."""
    return '\n'.join(lines[a - 1:b])


def edit(text, old, new, count=1):
    n = text.count(old)
    if n != count:
        sys.exit('edit: expected %d of %r, found %d' % (count, old[:80], n))
    return text.replace(old, new)


# ------------------------------------------------------------- J: plugin ----
J = seg(3585, 4582)
J = edit(J, '"[ModSettings] "', '"[ManageMods] "')
J = edit(J, '''    std::shared_ptr<std::vector<std::wstring>> backed_up = std::make_shared<std::vector<std::wstring>>();
    UiBridge bridge;''', '''    std::shared_ptr<std::vector<std::wstring>> backed_up = std::make_shared<std::vector<std::wstring>>();
    // The mods the page turned on or off this run (Env::turned), over every opening.
    std::shared_ptr<std::vector<std::wstring>> turned = std::make_shared<std::vector<std::wstring>>();
    UiBridge bridge;''')
J = edit(J, '''    Pad pad;
    uint32_t canvas = 0;''', '''    Pad pad;
    std::vector<Pending> pending;       // what the page changed and didn't save when it last closed (Menu)
    PageLayout layout;                  // where the page's parts were drawn last: the mouse finds them there
    bool mouse_left = false;            // the mouse's buttons last frame
    bool mouse_right = false;
    bool mouse_seen = false;            // where the cursor was last frame, in the overlay's pixels
    double mouse_x = 0.0, mouse_y = 0.0;
    int wheel_rest = 0;                 // the wheel turned less than a notch so far (a fine wheel, a touchpad)
    bool wheel_tried = false;           // the wheel's hook was tried, this time the page is up
    int wheel_seen = 0;                 // notches the wheel turned while the page was up (for the log)
    uint32_t canvas = 0;''')
J = edit(J, '''void start_close(Plugin& p)
{
    p.open = false;
    p.closing = true;
    p.let_go_at = 0.0;
    p.events.clear();
    write_log(VISE_LOG_INFO, "page closed");
}''', '''void start_close(Plugin& p)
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
}''')
J = edit(J, '''    const bool was_open = p.open;
    p.open = false;''', '''    const bool was_open = p.open;
    if (was_open)
        p.pending = pending_of(p.page);
    p.open = false;''')
J = edit(J, '''                   {XINPUT_GAMEPAD_X, kExtra},''', '''                   {XINPUT_GAMEPAD_X, kExtra},
                   {XINPUT_GAMEPAD_Y, kAlt},''')
J = edit(J, '''        bool held = (buttons & (XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_START)) != 0;
        for (const auto& k : p->keys)
            held = held || ((k.second == kBack || k.second == kClose) && key_down(k.first));''', '''        // (A closes it too now: Ok on the way out; a click, the mouse's buttons.)
        bool held = (buttons & (XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_X | XINPUT_GAMEPAD_Y |
                                XINPUT_GAMEPAD_START)) != 0;
        for (const auto& k : p->keys)
            held = held || key_down(k.first);
        held = held || key_down(VK_LBUTTON) || key_down(VK_RBUTTON);''')
J = edit(J, '''    take_pad(*p, buttons, now);
    // What the page says''', '''    take_pad(*p, buttons, now);
    take_mouse(*p, draw, now);
    // What the page says''')
J = edit(J, '''    draw_page(overlay_painter(*p, draw), draw->viewport_width, draw->viewport_height, p->page, now);''',
         '''    p->layout = draw_page(overlay_painter(*p, draw), draw->viewport_width, draw->viewport_height, p->page, now);''')
J = edit(J, '''// The overlay thread, every frame: the page's keys and buttons, then the page.''', '''// The mouse's left and right buttons as the user has them (swapped or not;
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
    const std::wstring log = p.root.empty() ? std::wstring{} : p.root + L"\\\\" + kOwnFolder + L"\\\\restart.log";
    const HelperLine start = game_start(log);
    std::string why;
    if (!start_restart_helper(std::wstring(system) + L"\\\\rundll32.exe", L"\\"" + p.self + L"\\",RestartGame ",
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

// The overlay thread, every frame: the page's keys and buttons, then the page.''')
J = edit(J, '''    std::lock_guard<std::mutex> lock(p->mutex);
    if (!p->open && !p->closing)
        return;''', '''    std::lock_guard<std::mutex> lock(p->mutex);
    wheel_hook_while(*p, p->open && !p->closing);
    if (!p->open && !p->closing)
        return;''')
J = edit(J, '''    p->row_pending = false;   // a tick a moment past shutdown adds no row''', '''    p->row_pending = false;   // a tick a moment past shutdown adds no row
    {
        // The wheel's hook goes (the overlay thread would remove it, if it
        // drew again).
        std::lock_guard<std::mutex> lock(p->mutex);
        if (g_wheel_hook) {
            g_wheel_counts.store(false, std::memory_order_relaxed);
            UnhookWindowsHookEx(g_wheel_hook);
            g_wheel_hook = nullptr;
        }
    }''')
J = edit(J, '''    env.version = [](const std::wstring& path) { return file_version(path); };
    if (!p->root.empty())
        env.backups = p->root + L"\\\\ModSettings\\\\backups";
    env.backed_up = p->backed_up;''', '''    env.version = [](const std::wstring& path) { return file_version(path); };
    env.size = [](const std::wstring& path) { return file_size(path); };
    env.head = [](const std::wstring& path, DWORD n) { return read_head(path, n); };
    env.tail = [](const std::wstring& path, DWORD n) { return read_tail(path, n); };
    env.move = [](const std::wstring& from, const std::wstring& to, std::string* error) {
        return move_path(from, to, error);
    };
    env.open_link = [](const std::string& url) { return open_link(url); };
    env.restart = [p](std::string* error) { return restart_game(*p, error); };
    if (!p->root.empty())
        env.backups = p->root + L"\\\\" + kOwnFolder + L"\\\\backups";
    env.backed_up = p->backed_up;
    env.turned = p->turned;''')
J = edit(J, '''    at.self = leaf(p->self);''', '''    at.self = leaf(p->self);
    {
        std::lock_guard<std::mutex> lock(p->mutex);
        at.turned = *p->turned;
    }''')
J = edit(J, '''                 (m.running ? "" : " (not running)")''', '''                 (!m.on ? " (off)" : m.running ? "" : " (not running)")''')
J = edit(J, '''        p->page.back_key = back_key_name(p->keys);
        p->env = std::move(env);''', '''        p->page.back_key = back_key_name(p->keys);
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
        std::tie(p->mouse_left, p->mouse_right) = mouse_buttons();   // held now: a click once let go''')
J = edit(J, '''    const std::size_t count = mods.size();
    {''', '''    const std::size_t count = mods.size();
    int kept = 0;
    {''')
J = edit(J, '''    write_log(VISE_LOG_INFO, "page opened: " + std::to_string(count) + " mod(s) found in " + took +
                                 (names.empty() ? std::string{} : " (" + names + ")"));''', '''    write_log(VISE_LOG_INFO, "page opened: " + std::to_string(count) + " mod(s) found in " + took +
                                 (names.empty() ? std::string{} : " (" + names + ")") +
                                 (kept ? "; the changes of " + std::to_string(kept) + " not saved before are back"
                                       : std::string{}));''')
J = J.replace('Mod Settings', 'Manage Mods')
J = edit(J, '''    static constexpr char name[] = "ModSettings";
    static constexpr char author[] = "ModSettings";''', '''    static constexpr char name[] = "ManageMods";
    static constexpr char author[] = "ManageMods";''')

# ------------------------------------------------------------- T: tests ----
# VODKA's own settings (F10) take the keys, the mouse and the pad while they
# are open: the page takes none of them then (3.1.0), and isn't drawn, so
# VODKA's settings show (3.1.1).
J = edit(J, '''    int wheel_seen = 0;                 // notches the wheel turned while the page was up (for the log)
''', '''    int wheel_seen = 0;                 // notches the wheel turned while the page was up (for the log)
    bool vodka_open = false;            // VODKA's settings (F10) were open last frame: the page took no input
''')
J = edit(J, '''// Opens a web page in the browser, on a thread of its own (the shell may''', '''// VODKA's own settings (F10) take the keys, the mouse and the pad while they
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
            write_log(VISE_LOG_INFO, "VODKA's settings (F10) are open: the page steps aside (not drawn, no keys, mouse or "
                                     "pad) until they close");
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

// Opens a web page in the browser, on a thread of its own (the shell may''')
J = edit(J, '''    take_keys(*p, now);
    // A key let go while its message went astray counts again too.
    p->wait_up.erase(std::remove_if(p->wait_up.begin(), p->wait_up.end(), [](uint32_t vk) { return !key_down(vk); }),
                     p->wait_up.end());
    take_pad(*p, buttons, now);
    take_mouse(*p, draw, now);
''', '''    const bool f10_open = vodka_settings_take(*p, buttons, now);
    if (!f10_open) {
        take_keys(*p, now);
        // A key let go while its message went astray counts again too.
        p->wait_up.erase(std::remove_if(p->wait_up.begin(), p->wait_up.end(), [](uint32_t vk) { return !key_down(vk); }),
                         p->wait_up.end());
        take_pad(*p, buttons, now);
        take_mouse(*p, draw, now);
    }
''')
J = edit(J, '''    if (p->page.close) {
        start_close(*p);
        return;
    }
    if (draw->size < offsetof(vise_draw_api_v1, measure_text) + sizeof(void*) || !draw->draw_rect ||
''', '''    if (p->page.close) {
        start_close(*p);
        return;
    }
    if (f10_open)
        return;   // VODKA's settings (F10) show while they are open: the page steps aside
    if (draw->size < offsetof(vise_draw_api_v1, measure_text) + sizeof(void*) || !draw->draw_rect ||
''')

# ---------------------------------------------- Save & Quit (3.2.0) in J ----
J = edit(J, '''    uint32_t canvas = 0;                // the backdrop
    bool canvas_tried = false;
''', '''    uint32_t canvas = 0;                // the backdrop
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
''')
J = edit(J, '''// The overlay thread, every frame: the page's keys and buttons, then the page.
''', frag('R') + '''

// The overlay thread, every frame: the page's keys and buttons, then the page.
''')
J = edit(J, '''    wheel_hook_while(*p, p->open && !p->closing);
    if (!p->open && !p->closing)
        return;
''', '''    wheel_hook_while(*p, p->open && !p->closing);
    if (quit_hud(*p, draw))
        return;   // Save & Quit's popup or note is up (the page can't be: one pause row at a time)
    if (!p->open && !p->closing)
        return;
''')
J = edit(J, '''void VISE_CALL on_key(void* user, uint32_t vk, int32_t down, uint32_t modifiers)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p || !p->consuming.load())
        return;
    std::lock_guard<std::mutex> lock(p->mutex);
    if (!p->open || p->events.size() >= 64)
        return;
''', '''void VISE_CALL on_key(void* user, uint32_t vk, int32_t down, uint32_t modifiers)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p || (!p->consuming.load() && !p->quit_consuming.load()))
        return;
    std::lock_guard<std::mutex> lock(p->mutex);
    if ((!p->open && !p->quit_consuming.load()) || p->events.size() >= 64)
        return;
''')
J = edit(J, '''// The script tick: at its first run the row (once the game has loaded), then
''', frag('S') + '''

// The script tick: at its first run the row (once the game has loaded), then
''')
J = edit(J, '''void VISE_CALL on_tick(void* user, double)
''', '''void VISE_CALL on_tick(void* user, double dt)
''')
J = edit(J, '''            write_log(VISE_LOG_WARN, std::string("VISE refused the pause menu row (") + status_name(status) +
                                         "); Manage Mods is not in the pause menu");
    }
    if (g_plugin != p)
        return;   // a tick a moment past shutdown calls no native
''', '''            write_log(VISE_LOG_WARN, std::string("VISE refused the pause menu row (") + status_name(status) +
                                         "); Manage Mods is not in the pause menu");
        // Save & Quit, right below it (3.2.0).
        const vise_status_t quit = add_quit_row(*p);
        if (quit == VISE_OK)
            write_log(VISE_LOG_INFO, std::string("\\"") + kQuitLabel + "\\" is in the pause menu now, below \\"" +
                                         kRowLabel + "\\"");
        else
            write_log(VISE_LOG_WARN, std::string("VISE refused the Save & Quit row (") + status_name(quit) +
                                         "); Save & Quit is not in the pause menu");
    }
    if (g_plugin != p)
        return;   // a tick a moment past shutdown calls no native
''')
J = edit(J, '''    p->tick_have_frame = true;
''', '''    p->tick_have_frame = true;
    quit_tick(*p, frame, dt);
''')
J = edit(J, '''    if (p->have_entry)
        (void)host->unregister_pause_entry(host->ctx, p->entry);
''', '''    if (p->have_entry)
        (void)host->unregister_pause_entry(host->ctx, p->entry);
    if (p->have_quit_entry)
        (void)host->unregister_pause_entry(host->ctx, p->quit_entry);
''')
J = edit(J, '''    if (!p->have_key && !p->have_hud && !p->have_entry && !p->have_tick && !p->have_hello && !p->have_rep)
''', '''    if (!p->have_key && !p->have_hud && !p->have_entry && !p->have_quit_entry && !p->have_tick && !p->have_hello &&
        !p->have_rep)
''')
J = edit(J, '''(p->have_tick ? "joins the pause menu, below Settings, once the game has loaded"''',
            '''(p->have_tick ? "joins the pause menu, below Settings, with \\"" + std::string(kQuitLabel) +
                                                   "\\" below it, once the game has loaded"''')
J = edit(J, '''(p->have_tick ? "" : "; no script tick (the page can't see the game go on)"));''',
            '''(p->have_tick ? "" : "; no script tick (the page can't see the game go on, and Save & Quit "
                                                       "isn't added: it saves on the tick)"));''')


T = seg(4583, 5418)
start = T.index("// The page's mods as found on this computer (read only), printed.")
end = T.index("} // namespace\n\nint wmain(int argc, wchar_t** argv)\n{\n")
T = T[:start] + '''// The page's mods as found on this computer (read only), printed.
void print_real(const std::wstring& runner, const std::wstring& pictures)
{
    Env env;
    env.layouts = keyboard_layouts();
    if (const auto bindings = read_file(runner + L"\\\\bindings.ini"))
        env.controls = read_controls(*bindings);
    env.read = [](const std::wstring& path) { return read_file(path); };
    env.write = [](const std::wstring&, const std::string&, std::string* error) {
        if (error)
            *error = "read only";
        return false;
    };
    env.log = [](const std::string&) {};
    env.list = [](const std::wstring& folder) { return list_folder(folder); };
    const std::string log = read_head(runner + L"\\\\vise.log", 512 * 1024);
    env.loaded = [log](const std::wstring& path) {
        // VISE's log names the plugins it loaded ("loaded plugin 'X.asi'", and
        // since 0.9.1 "loaded plain ASI 'X.asi'" for an .asi without
        // vise_plugin_init, as ViceLiving); VODKA's mods in place are taken as loaded.
        const std::string low = lower_ascii(log);
        if (lower(parent(path)).find(L"\\\\plugins") != std::wstring::npos) {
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
    at.runner_mods = runner + L"\\\\mods";
    at.plugins = runner + L"\\\\plugins";
    at.scripts = runner + L"\\\\scripts";
    at.self = L"ManageMods.asi";
    at.vise_own = vise_own_plugins(read_file(runner + L"\\\\vise-bundle.json"));
    at.vise_log = log;
    const auto mods = find_mods(at, env);
    for (const ModRow& m : mods) {
        std::printf("\\n== %s %s | %s | %s | %s | %s | file %s | takes %d | why %s\\n", m.name.c_str(),
                    m.version.empty() ? "(no version)" : m.version.c_str(), m.on ? "on" : "off", kind_words(m.kind),
                    m.state.c_str(), m.link.empty() ? "(no page)" : m.link.c_str(), utf8(m.file).c_str(),
                    static_cast<int>(m.takes), m.why.c_str());
        for (const ModFile& f : m.files)
            std::printf("   %s %s\\n", f.on ? "in place" : "parked  ", utf8(f.on ? f.on_path : f.off_path).c_str());
        if (!m.needs.empty())
            std::printf("   needs: %s\\n", m.needs.c_str());
        if (!m.problem.empty())
            std::printf("   problem: %s\\n", m.problem.c_str());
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
            std::printf("   %-8s %-24s = %-18s %s\\n            %s\\n", kind_name(r.kind), r.label.c_str(),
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
        const bool saved = factory && save_png(factory.Get(), pictures + L"\\\\" + name + L".png", canvas.rgba, 1920, 1080);
        std::printf("%s %s.png\\n", saved ? "painted" : "couldn't paint", utf8(name).c_str());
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
}

''' + T[end:]
T = edit(T, '''    case Row::kUndo: return "undo";
    default: return "?";''', '''    case Row::kUndo: return "undo";
    case Row::kInfo: return "info";
    case Row::kAction: return "action";
    default: return "?";''')
T = edit(T, '''        {
            Page p;
            p.mods = {m};
            p.in_rows = true;
            p.row = row_index(m, L"stock");
            check(info_words(p, p.mods[0]) ==
                      "Stock hair (hex): the person's hair. The page can't type text: change it in editor.ini.",
                  "a text row: what it is, and where to change it");
        }''', '''        check(row_words(m, *row_named(m, L"stock")) ==
                  "Stock hair (hex): the person's hair. The page can't type text: change it in editor.ini.",
              "a text row: what it is, and where to change it");''')
T = edit(T, '''B = R, Backspace\\r\\nX = Space, X\\r\\nMenu = Esc\\r\\n"''', '''B = R, Backspace\\r\\nX = Space, X\\r\\nY = F\\r\\nMenu = Esc\\r\\n"''')
T = edit(T, '''        check(back_key_name(keys) == "Backspace", "Esc is VODKA's Menu key: the page names Backspace for Back");''',
         '''        check(back_key_name(keys) == "Backspace", "Esc is VODKA's Menu key: the page names Backspace for Back");
        check(act_of('F') == kAlt && alt_key_name(keys, layouts) == "F" && alt_key_name(menu_keys({}), layouts).empty(),
              "VODKA's Y key (F) opens a mod's GitHub page");''')
T = edit(T, '''int wmain(int argc, wchar_t** argv)
{
    if (argc >= 3 && std::wstring(argv[1]) == L"--real") {''', '''int wmain(int argc, wchar_t** argv)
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
    if (argc >= 3 && std::wstring(argv[1]) == L"--real") {''')
T = edit(T, '''        print_real(argv[2]);''', '''        print_real(argv[2], argc >= 4 ? argv[3] : L"");''')
T = edit(T, '''    const std::vector<HKL> layouts = keyboard_layouts();
    std::vector<HKL> finnish, us;''', '''    const std::wstring pictures = argc >= 2 ? argv[1] : L"";   // the pictures' folder (none: no pictures)
    const std::wstring asi = argc >= 3 ? argv[2] : L"";   // ManageMods.asi, for the helper's test under rundll32
    const std::vector<HKL> layouts = keyboard_layouts();
    std::vector<HKL> finnish, us;''')

# The pictures' outlines rounded as the game's are (the switches are pills).
T = edit(T, '''    void outline(const Box& b, Rgba c, float rounding, float t)
    {
        (void)rounding;
        const Box bands[4] = {{b.x - t / 2, b.y - t / 2, b.w + t, t},
                              {b.x - t / 2, b.y + b.h - t / 2, b.w + t, t},
                              {b.x - t / 2, b.y + t / 2, t, b.h - t},
                              {b.x + b.w - t / 2, b.y + t / 2, t, b.h - t}};
        for (const Box& band : bands)
            fill(band, c, 0.0f);
    }''', '''    void outline(const Box& b, Rgba c, float rounding, float t)
    {
        // Between the box grown by half the line and the box shrunk by it.
        const Box outer{b.x - t / 2, b.y - t / 2, b.w + t, b.h + t};
        const Box inner{b.x + t / 2, b.y + t / 2, b.w - t, b.h - t};
        const double ri = std::max(0.0, std::min<double>({rounding - t / 2.0, inner.w / 2.0, inner.h / 2.0}));
        each(outer, rounding + t / 2, [&](int x, int y) {
            const double px = x + 0.5, py = y + 0.5;
            if (inner.w > 0 && inner.h > 0 && px > inner.x && px < inner.x + inner.w && py > inner.y &&
                py < inner.y + inner.h) {
                const double cx = std::clamp(px, inner.x + ri, inner.x + inner.w - ri);
                const double cy = std::clamp(py, inner.y + ri, inner.y + inner.h - ri);
                if ((px - cx) * (px - cx) + (py - cy) * (py - cy) <= ri * ri)
                    return;
            }
            blend(x, y, c.r, c.g, c.b, c.a);
        });
    }''')

# The rows of a settings file come from what the page has read of it now.
T = edit(T, '        build_rows(m, env);', '        load_settings(m, env);', 3)

# The arrows have names now (modsettings.hpp, for PhoneWallpaper 1.6.0): out
# of the keys a settings file can't name (3.1.0).
T = edit(T, '''              key_text(VK_LEFT, layouts).empty() && key_text(VK_ESCAPE, layouts).empty() &&''',
         '''              key_text(VK_ESCAPE, layouts).empty() &&''')
# Space too (modsettings.hpp, for PhoneWallpaper 1.6.0's Set as wallpaper) (3.1.1).
T = edit(T, '''key_text(VK_RETURN, layouts).empty() && key_text(VK_SPACE, layouts).empty() &&''',
         '''key_text(VK_RETURN, layouts).empty() &&''')

# ------------------------------------------------------- 3.3.0 in J, T ----
exec(io.open(os.path.join(here, 'edits_330.py'), encoding='utf-8').read())

# ------------------------------------------------------------ 3.4.0 in T ----
exec(io.open(os.path.join(here, 'edits_340.py'), encoding='utf-8').read())

# ------------------------------------------------------------ 3.5.0 in T ----
exec(io.open(os.path.join(here, 'edits_350.py'), encoding='utf-8').read())

# ------------------------------------------------------------ 3.5.2 in J ----
exec(io.open(os.path.join(here, 'edits_352.py'), encoding='utf-8').read())

# ------------------------------------------------------------ 3.5.3 in J ----
exec(io.open(os.path.join(here, 'edits_353.py'), encoding='utf-8').read())

# ------------------------------------------------------------ 3.7.0 in J ----
exec(io.open(os.path.join(here, 'edits_370.py'), encoding='utf-8').read())

# ------------------------------------------------------------ 3.7.1 in J ----
exec(io.open(os.path.join(here, 'edits_371.py'), encoding='utf-8').read())

# -------------------------------------------------------- 3.7.2 in R, T ----
R = seg(520, 1896)   # the settings files' reader, the keys, a setting's row
exec(io.open(os.path.join(here, 'edits_372.py'), encoding='utf-8').read())

# ----------------------------------------------------- 3.8.0 in R, J, T ----
exec(io.open(os.path.join(here, 'edits_380.py'), encoding='utf-8').read())

# -------------------------------------------------------- 3.9.0 in R, J ----
exec(io.open(os.path.join(here, 'edits_390.py'), encoding='utf-8').read())

# ----------------------------------------------------------- 3.10.0 in J ----
exec(io.open(os.path.join(here, 'edits_3100.py'), encoding='utf-8').read())

# ------------------------------------------------------------ assembly ----
parts = [
    frag('A'),
    seg(115, 268),
    frag('B'),
    seg(269, 404),
    frag('C'),
    R,
    frag('E'),
    seg(2051, 2051),
    frag('F'),
    seg(2384, 2384),
    frag('G'),
    seg(3021, 3021),
    frag('P'),
    frag('H'),
    seg(3525, 3525),
    frag('I'),
    frag('Q'),
    frag('V'),
    frag('N'),
    'namespace {',
    frag('W'),
    frag('X'),
    '} // namespace',
    seg(3584, 3584),
    J,
    frag('Y'),
    T,
    frag('K'),
]
out = '\n'.join(parts) + '\n'
for old in ['in_rows', 'confirm_until', 'info_words(']:
    if old in out:
        print('still there:', old, [m.start() for m in re.finditer(re.escape(old), out)][:5])
io.open(os.path.join(here, 'manage_mods.cpp'), 'w', encoding='utf-8', newline='\r\n' if nl == '\r\n' else '\n').write(out)
print('manage_mods.cpp:', out.count('\n'), 'lines')
