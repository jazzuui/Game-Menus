// ------------------------------------------- from the start menu (3.4.0) ----
// The page opened from the start menu before the game has loaded (Start
// Menu's Manage Mods row). Start Menu hands over the keys and the mouse as its
// window takes them, and a picture to draw the page into, over its sunset.
// Keys as in the game, but Menu (Esc) is Back: it asks first, as Back does.
// The way out goes back to that menu.

// What Start Menu hands over (ManageModsStartInput's kinds).
enum StartInput {
    kStartKeyDown = 1,   // a: the key (a virtual key), b: Shift 1, Ctrl 2, Alt 4, c: 1 a repeat
    kStartKeyUp,         // a: the key
    kStartMove,          // the mouse moved: a, b where to, in the picture's pixels
    kStartButtonDown,    // a mouse button: a, b where; c: 0 the left, 1 the right, 2 the wheel's, 3 and 4 the side ones (3.9.0)
    kStartButtonUp,
    kStartWheel,         // a: notches turned (away from the user: more than 0), b, c where
    kStartPad,           // a controller, which Start Menu up to 1.5.1 hands over: not taken since 3.8.0
    kStartAway           // the window hasn't the keyboard any more: another one came in front (3.9.0)
};

struct StartMenuPage {
    Page page;
    Env env;
    std::vector<std::pair<uint32_t, Act>> keys;
    PageLayout layout;              // where the page's parts were drawn last: the mouse finds them there
    bool own_backdrop = false;      // the game's look over its own backdrop (Open's flag 1); else the start menu's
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
    s.page.keeps_keys = true;   // (Start Menu's window has the keys, not the game's)
    s.keys = start_keys(menus_controls(env));
    name_keys(s.page, s.keys);
    s.env = std::move(env);
    s.own_backdrop = own_backdrop;
}

// What the mouse changes on the page: when it differs, the picture does.
auto start_mouse_marks(const Page& p)
{
    return std::make_tuple(p.mod, p.mode, p.row, p.on_buttons, p.button, p.mod_top, p.row_top, p.bar_hover,
                           p.tab_hover, p.drag, p.status, p.close);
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
    if (page.close || kind == kStartPad)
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
        const auto key = std::find_if(s.keys.begin(), s.keys.end(), [&](const auto& k) { return k.first == vk; });
        if (page.capture) {
            // Back (Esc, Backspace) cancels; any other key is the new one (wait_key).
            wait_key(page, static_cast<uint32_t>(a), static_cast<uint32_t>(b), true, repeat,
                     key != s.keys.end() ? static_cast<int>(key->second) : -1, s.env, now);
            // The key that ended the wait does nothing more until it is let go (PgDn held would run on).
            if (!page.capture)
                s.down.erase(std::remove(s.down.begin(), s.down.end(), vk), s.down.end());
            acted = true;
            break;
        }
        if (held_with(vk, static_cast<uint32_t>(b)) & (VISE_KEY_MOD_CTRL | VISE_KEY_MOD_ALT))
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
        if (page.capture) {
            wait_key(page, static_cast<uint32_t>(a), 0, false, false, -1, s.env, now);
            acted = true;
        }
        break;
    }
    case kStartMove: {
        const double x = a, y = b;
        const bool moved = std::fabs(x - s.mouse_x) >= 1.0 || std::fabs(y - s.mouse_y) >= 1.0;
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
        s.mouse_x = a;
        s.mouse_y = b;
        s.mouse_seen = true;
        if (c > 1)
            wait_mouse(page, c == 2 ? VK_MBUTTON : c == 3 ? VK_XBUTTON1 : VK_XBUTTON2, s.env, now);
        else
            page_click(page, s.layout, a, b, c != 0, s.env, now);
        acted = true;
        break;
    }
    case kStartButtonUp:
        if (c == 0)
            page.drag = kNoBar;   // let go of a scrollbar
        break;
    case kStartWheel:
        if (a != 0 && page.capture) {
            wait_mouse(page, a > 0 ? kWheelUp : kWheelDown, s.env, now);
            acted = true;
        } else if (a != 0 && wheel_moves(page, now)) {
            page_wheel(page, s.layout, a, true, b, c);
        }
        break;
    case kStartAway:
        s.down.clear();   // (let go elsewhere)
        if (waits_for_any(page)) {
            page_act(page, kBack, s.env, now);
            acted = true;
        }
        break;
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
