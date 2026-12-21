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
