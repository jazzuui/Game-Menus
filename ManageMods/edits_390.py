# Manage Mods 3.9.0: edits run by splice.py after edits_380.py, in R (the
# settings files' reader) and J (the plugin).
#
# R: the keys of a mod whose keys are the game's own controls: any key of the
#    keyboard, the mouse's buttons and its wheel, by one word each (keys=all).
# J: these keys while the page waits for one; the menus' keys of a mod in
#    VODKA's place; the window property that tells it the page is up.

# ------------------------------------------------------------------- R ----
R = edit(R, '''// A key and the keys held with it, as the page names them: Ctrl+Shift+A.
''', '''// ------------------------------------------------ any key (3.9.0) ----
//
// A mod whose keys are the game's own controls takes every key of the keyboard,
// the mouse's buttons and its wheel: its modsettings.ini says keys=all. Its
// settings file has one word for each (these, letters, digits, Num0 to Num9, F1
// to F24), or "none". Windows has no key code for the wheel: two numbers that
// are no key's stand for its two ways.
constexpr uint32_t kWheelUp = 0x101, kWheelDown = 0x102;
constexpr wchar_t kNoKeyWord[] = L"none";

struct AnyKey {
    uint32_t vk;
    const wchar_t* word;    // as the file has it
    const char* cap;        // as the page names it; nullptr: as any other mod's
};

constexpr AnyKey kAnyKeys[] = {
    {VK_LBUTTON, L"Mouse1", "Left Mouse"},
    {VK_RBUTTON, L"Mouse2", "Right Mouse"},
    {VK_MBUTTON, L"Mouse3", "Middle Mouse"},
    {VK_XBUTTON1, L"Mouse4", "Mouse 4"},
    {VK_XBUTTON2, L"Mouse5", "Mouse 5"},
    {kWheelUp, L"WheelUp", "Wheel Up"},
    {kWheelDown, L"WheelDown", "Wheel Down"},
    {VK_BACK, L"Backspace", nullptr},
    {VK_TAB, L"Tab", nullptr},
    {VK_RETURN, L"Enter", nullptr},
    {VK_PAUSE, L"Pause", nullptr},
    {VK_CAPITAL, L"CapsLock", nullptr},
    {VK_ESCAPE, L"Esc", nullptr},
    {VK_SPACE, L"Space", nullptr},
    {VK_PRIOR, L"PageUp", nullptr},
    {VK_NEXT, L"PageDown", nullptr},
    {VK_END, L"End", nullptr},
    {VK_HOME, L"Home", nullptr},
    {VK_LEFT, L"Left", nullptr},
    {VK_UP, L"Up", nullptr},
    {VK_RIGHT, L"Right", nullptr},
    {VK_DOWN, L"Down", nullptr},
    {VK_INSERT, L"Insert", nullptr},
    {VK_DELETE, L"Delete", nullptr},
    {VK_MULTIPLY, L"NumMul", nullptr},
    {VK_ADD, L"NumAdd", nullptr},
    {VK_SUBTRACT, L"NumSub", nullptr},
    {VK_DECIMAL, L"NumDecimal", nullptr},
    {VK_DIVIDE, L"NumDiv", nullptr},
    {VK_SHIFT, L"Shift", nullptr},
    {VK_CONTROL, L"Ctrl", nullptr},
    {VK_MENU, L"Alt", nullptr},
    {VK_LSHIFT, L"LShift", "Left Shift"},
    {VK_RSHIFT, L"RShift", "Right Shift"},
    {VK_LCONTROL, L"LCtrl", "Left Ctrl"},
    {VK_RCONTROL, L"RCtrl", "Right Ctrl"},
    {VK_LMENU, L"LAlt", "Left Alt"},
    {VK_RMENU, L"RAlt", "Right Alt"},
    // Named by where they are on an American keyboard; the page names them by
    // the character they type on the one in use.
    {VK_OEM_1, L"Semicolon", nullptr},
    {VK_OEM_PLUS, L"Equals", nullptr},
    {VK_OEM_COMMA, L"Comma", nullptr},
    {VK_OEM_MINUS, L"Minus", nullptr},
    {VK_OEM_PERIOD, L"Period", nullptr},
    {VK_OEM_2, L"Slash", nullptr},
    {VK_OEM_3, L"Grave", nullptr},
    {VK_OEM_4, L"LBracket", nullptr},
    {VK_OEM_5, L"Backslash", nullptr},
    {VK_OEM_6, L"RBracket", nullptr},
    {VK_OEM_7, L"Quote", nullptr},
    {VK_OEM_102, L"Less", nullptr},   // left of Z where a keyboard has one more key: < > |
};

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

// Whether the keyboard sends a key with its mark for the keys of the second kind
// (the arrows and those above them, not the number pad's).
bool is_extended(uint32_t vk)
{
    return (vk >= VK_PRIOR && vk <= VK_DOWN) || vk == VK_INSERT || vk == VK_DELETE || vk == VK_DIVIDE ||
           vk == VK_RCONTROL || vk == VK_RMENU || vk == VK_LWIN || vk == VK_RWIN || vk == VK_APPS;
}

// Whether two such keys are one: Shift is its left and its right one (a digit
// and its number pad key are two).
bool same_any_key(uint32_t a, uint32_t b)
{
    return a != 0 && (a == b || (plain_vk(a) == plain_vk(b) && (a == plain_vk(a) || b == plain_vk(b))));
}

// What modsettings.ini's keys= says: any key will do.
bool any_keys(const std::wstring& value)
{
    const std::vector<std::wstring> words = words_of(value);
    return !words.empty() && same_word(words[0], L"all");
}

// The word such a file has for the key `vk`; empty: it has none.
std::wstring any_key_word(uint32_t vk)
{
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9'))
        return std::wstring(1, static_cast<wchar_t>(vk));
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9)
        return L"Num" + std::to_wstring(vk - VK_NUMPAD0);
    if (vk >= VK_F1 && vk <= VK_F24)
        return L"F" + std::to_wstring(vk - VK_F1 + 1);
    for (const AnyKey& k : kAnyKeys) {
        if (k.vk == vk)
            return k.word;
    }
    return {};
}

// The key a word there means, capitals or not, with spaces or without ("Caps
// Lock"), or by another name players use; 0: none, or no word for a key.
uint32_t any_key(const std::wstring& text)
{
    std::wstring w;
    for (wchar_t c : lower(trim(text))) {
        if (c != L' ' && c != L'_')
            w += c;
    }
    if (starts_with(w, L"numpad"))
        w = L"num" + w.substr(6);
    for (uint32_t vk = '0'; vk <= VK_F24; ++vk) {   // letters, digits, the number pad's, F1 to F24
        const bool named = (vk >= 'A' && vk <= 'Z') || vk <= '9' || (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) || vk >= VK_F1;
        if (named && w == lower(any_key_word(vk)))
            return vk;
    }
    for (const AnyKey& k : kAnyKeys) {
        if (w == lower(k.word))
            return k.vk;
    }
    static const struct {
        const wchar_t* word;
        uint32_t vk;
    } others[] = {{L"leftshift", VK_LSHIFT},   {L"rightshift", VK_RSHIFT}, {L"leftctrl", VK_LCONTROL},
                  {L"rightctrl", VK_RCONTROL}, {L"control", VK_CONTROL},   {L"leftalt", VK_LMENU},
                  {L"rightalt", VK_RMENU},     {L"lmb", VK_LBUTTON},       {L"leftmouse", VK_LBUTTON},
                  {L"rmb", VK_RBUTTON},        {L"rightmouse", VK_RBUTTON}, {L"mmb", VK_MBUTTON},
                  {L"middlemouse", VK_MBUTTON}, {L"mb4", VK_XBUTTON1},     {L"mb5", VK_XBUTTON2},
                  {L"return", VK_RETURN},      {L"escape", VK_ESCAPE},     {L"bksp", VK_BACK},
                  {L"back", VK_BACK},          {L"spacebar", VK_SPACE},    {L"caps", VK_CAPITAL},
                  {L"pgup", VK_PRIOR},         {L"pgdn", VK_NEXT},         {L"ins", VK_INSERT},
                  {L"del", VK_DELETE},         {L"dot", VK_OEM_PERIOD},    {L"<", VK_OEM_102}};
    for (const auto& k : others) {
        if (w == k.word)
            return k.vk;
    }
    return 0;
}

// Whether such a file says that a setting has no key.
bool says_no_key(const std::wstring& text)
{
    const std::wstring w = lower(trim(text));
    return w.empty() || w == kNoKeyWord || w == L"unbound" || w == L"off";
}

// How the page names such a key: Left Mouse, Caps Lock, Ä (and Comma, Period and
// Minus by their names: alone in a key's cap one hardly sees them).
std::string any_key_cap(uint32_t vk, const std::vector<HKL>& layouts)
{
    for (const AnyKey& k : kAnyKeys) {
        if (k.vk == vk && k.cap)
            return k.cap;
    }
    const std::string cap = key_cap(vk, layouts);
    return cap == "," ? "Comma" : cap == "." ? "Period" : cap == "-" ? "Minus" : cap;
}

// A key and the keys held with it, as the page names them: Ctrl+Shift+A.
''')
R = edit(R, '''// case. `codes`: whether the file keeps its keys as numbers, and how.
Row row_of(const Entry& e, const std::vector<std::wstring>& keys, const std::vector<HKL>& layouts,
           const KeyCodes& codes = {})
''', '''// case. `codes`: whether the file keeps its keys as numbers, and how; `all`:
// its keys can be any (3.9.0).
Row row_of(const Entry& e, const std::vector<std::wstring>& keys, const std::vector<HKL>& layouts,
           const KeyCodes& codes = {}, bool all = false)
''')
R = edit(R, '''        r.style.codes = codes;
        if (codes) {
            r.style.combos = false;   // what can be held with a key: as `codes` says
            read_code(v, codes, r.vk, r.held);
''', '''        r.style.codes = codes;
        r.style.all = all;
        if (all) {
            r.style.combos = false;
            r.vk = any_key(v);
        } else if (codes) {
            r.style.combos = false;   // what can be held with a key: as `codes` says
            read_code(v, codes, r.vk, r.held);
''')

# ------------------------------------------------------------------- J ----
J = edit(J, '''    bool mouse_left = false;            // the mouse's buttons last frame
    bool mouse_right = false;
''', '''    bool mouse_left = false;            // the mouse's buttons last frame
    bool mouse_right = false;
    bool mouse_more[3] = {};            // the wheel's and the two at the side (3.9.0)
''')
J = edit(J, '''    bool vodka_open = false;            // VODKA's settings (F10) were open last frame: the page took no input
''', '''    bool vodka_open = false;            // VODKA's settings (F10) were open last frame: the page took no input
    // What the game's window says of the page (ModPageOpen; 3.9.0): 0 nothing,
    // 1 it is up, 2 it waits for a key; on which window, and when it last waited.
    int told_open = 0;
    HWND told_window = nullptr;
    double waited_at = 0.0;
    bool over = false;                  // shut down: it says nothing any more
''')
# VODKA's keys, or a mod's in its place.
J = edit(J, '''void start_close(Plugin& p)
''', '''// The keys that work the game: VODKA's, or those of a mod in its place while it
// runs (`files`: loaded_files) (3.9.0).
void take_controls(Env& env, const std::wstring& runner, const std::wstring& root,
                   const std::vector<std::wstring>& files)
{
    env.alt_gr = [] { return key_down(VK_RMENU); };
    const std::wstring mods = leaf(path_key(root));   // (the folder's name: is_loaded has why)
    ModControls own = mod_controls(root, env, [&](const std::wstring& folder) {
        const std::wstring key = match_name(folder);
        return std::any_of(files.begin(), files.end(), [&](const std::wstring& f) {
            const std::wstring where = leaf(parent(f));
            return (where == mods || where == L"mods" || where == L"plugins") && match_name(stem_of(leaf(f))) == key;
        });
    });
    env.keys_by = std::move(own.mod);
    env.menus = std::move(own.controls);
    env.controls = env.keys_by.empty() ? vodka_controls(runner) : std::vector<Control>{};
}

void start_close(Plugin& p)
''')
# The keyboard while the page waits for a key.
J = edit(J, '''        if (!e.down || p.page.close)
            continue;
        const auto key = std::find_if(p.keys.begin(), p.keys.end(), [&](const auto& k) { return k.first == vk; });
        if (p.page.capture) {
            // Back (Backspace) cancels and Menu (Esc) closes; any other key is the new one.
            if (e.repeat)
                continue;
            if (key != p.keys.end() && stops_wait(p.page, vk, key->second))
                page_act(p.page, key->second, p.env, now);
            else
                page_key(p.page, e.vk, e.held, p.env);
            continue;
        }
''', '''        if (p.page.close)
            continue;
        const auto key = std::find_if(p.keys.begin(), p.keys.end(), [&](const auto& k) { return k.first == vk; });
        if (p.page.capture) {
            // Back (Backspace) cancels and Menu (Esc) closes; any other key is the new one (wait_key).
            wait_key(p.page, e.vk, e.held, e.down, e.repeat, key != p.keys.end() ? static_cast<int>(key->second) : -1, p.env,
                     now);
            // The key that ended the wait does nothing more until it is let go (PgDn held would run on).
            if (!p.page.capture && e.down)
                p.wait_up.push_back(vk);
            continue;
        }
        if (!e.down)
            continue;
''')
# Ctrl or Alt can be a menu's key itself (held_with).
J = edit(J, '''        if (e.held & (VISE_KEY_MOD_CTRL | VISE_KEY_MOD_ALT))
            continue;
        if (key == p.keys.end())
''', '''        if (held_with(vk, e.held) & (VISE_KEY_MOD_CTRL | VISE_KEY_MOD_ALT))
            continue;
        if (key == p.keys.end())
''')
# The mouse then.
J = edit(J, '''    p.mouse_left = left;
    p.mouse_right = right;
    // The wheel last (a click this frame went by the list as it was drawn),
    // in whole notches.
''', '''    p.mouse_left = left;
    p.mouse_right = right;
    // Its other buttons while the page waits for a key that can be any (3.9.0).
    constexpr uint32_t more[] = {VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2};
    for (std::size_t i = 0; i < std::size(more); ++i) {
        const bool down = key_down(more[i]);
        if (ours && down && !p.mouse_more[i] && !p.page.close)
            wait_mouse(p.page, more[i], p.env, now);
        p.mouse_more[i] = down;
    }
    // The wheel last (a click this frame went by the list as it was drawn),
    // in whole notches.
''')
J = edit(J, '''            p.wheel_seen += notches < 0 ? -notches : notches;
            page_wheel(p.page, p.layout, notches, have, x, y);
''', '''            p.wheel_seen += notches < 0 ? -notches : notches;
            if (p.page.capture) {
                wait_mouse(p.page, notches > 0 ? kWheelUp : kWheelDown, p.env, now);
            } else if (wheel_moves(p.page, now)) {
                page_wheel(p.page, p.layout, notches, have, x, y);
            }
''')
# The page tells a mod in VODKA's place that it is up.
J = edit(J, '''// The overlay thread, every frame: the page's keys and buttons, then the page.
void VISE_CALL on_hud(void* user, const vise_draw_api_v1* draw)
''', '''// A mod in VODKA's place hands the pause menu the keys and the mouse, also with
// the page over it: the highlight behind it wanders along, and the game closes
// its pause menu on the Menu key though the page is waiting for a new one. So
// the game's window says what is up, for such a mod to read (3.9.0): the window
// property ModPageOpen, 1 while the page or Quit's popup is, 2 while the page
// waits for a key and until the one pressed is let go (the game is to get
// nothing then). Gone when they are.
constexpr wchar_t kPageOpen[] = L"ModPageOpen";

bool any_key_down()
{
    for (uint32_t vk = VK_LBUTTON; vk < 0xFFu; ++vk) {
        if (key_down(vk))
            return true;
    }
    return false;
}

void tell_open(Plugin& p, double now)
{
    if (p.over)
        return;
    int say_it = p.consuming.load() || p.quit_consuming.load() ? 1 : 0;
    if (say_it && p.open && p.page.capture) {
        p.waited_at = now;
        say_it = 2;
    } else if (say_it && p.told_open == 2 && now - p.waited_at < 10.0 && any_key_down()) {
        say_it = 2;   // the new key, or the Esc that kept the old one
    }
    if (say_it == p.told_open)
        return;
    const HWND window = p.told_window && IsWindow(p.told_window) ? p.told_window : game_window();
    if (!say_it) {
        if (window)
            RemovePropW(window, kPageOpen);
        p.told_window = nullptr;
    } else if (window && SetPropW(window, kPageOpen, reinterpret_cast<HANDLE>(static_cast<INT_PTR>(say_it)))) {
        p.told_window = window;
    } else {
        return;   // tried again the next frame
    }
    p.told_open = say_it;
}

// The overlay thread, every frame: the page's keys and buttons, then the page.
void VISE_CALL on_hud(void* user, const vise_draw_api_v1* draw)
''')
J = edit(J, '''    wheel_hook_while(*p, p->open && !p->closing);
    if (quit_hud(*p, draw))
''', '''    wheel_hook_while(*p, p->open && !p->closing);
    tell_open(*p, seconds());
    if (quit_hud(*p, draw))
''')
# Another window in front: no wait for a key that can be any.
# (Before the keys: Alt let go in the frame that finds another window in front is none.)
J = edit(J, '''        take_keys(*p, now);
''', '''        wait_in_front(p->page, game_in_front(), p->env, now);
        take_keys(*p, now);
''')
# The page opens.
J = edit(J, '''    env.layouts = keyboard_layouts();
    env.controls = vodka_controls(p->runner);
''', '''    env.layouts = keyboard_layouts();
''')
J = edit(J, '''    env.vise_keys = vise_own_keys_in(p->runner, parent(p->self));   // 3.5.2: VISE's own keys (F4 opens its menu too)
''', '''    env.vise_keys = vise_own_keys_in(p->runner, parent(p->self));   // 3.5.2: VISE's own keys (F4 opens its menu too)
    take_controls(env, p->runner, p->root, *files);
    const std::string keys_by = env.keys_by;
''')
J = edit(J, '''        p->page.layouts = env.layouts;
        p->keys = menu_keys(env.controls);
        p->page.back_key = back_key_name(p->keys);
        p->page.alt_key = alt_key_name(p->keys, p->page.layouts);
''', '''        p->page.layouts = env.layouts;
        p->page.keeps_keys = !env.keys_by.empty();   // (it reads ModPageOpen: tell_open)
        p->page.mouse_swapped = GetSystemMetrics(SM_SWAPBUTTON) != 0;
        p->keys = menu_keys(menus_controls(env));
        name_keys(p->page, p->keys);
''')
J = edit(J, '''    write_log(VISE_LOG_INFO, "page opened: " + std::to_string(count) + " mod(s) found in " + took +
                                 (names.empty() ? std::string{} : " (" + names + ")") +
''', '''    write_log(VISE_LOG_INFO, "page opened: " + std::to_string(count) + " mod(s) found in " + took +
                                 (names.empty() ? std::string{} : " (" + names + ")") +
                                 (keys_by.empty() ? std::string{} : "; the menus' keys are " + keys_by + "'s") +
''')
# Quit names the keys that work it (S has the rest; edits_330.py needs this line as it was).
J = edit(J, '''        q.back_key = back_key_name(p->keys) == "Esc" ? "Esc" : "Backspace";
''', '''        q.back_key = back_key_name(p->keys, p->quit_layouts);
        q.accept_key = act_key_name(p->keys, kAccept, VK_RETURN, p->quit_layouts, "Left Mouse");
''')
# The note that asks for the pause menu to be closed (by_hand): no popup, and not
# for ever, nor once Manage Mods' page is opened instead.
J = edit(J, '''    const bool popup =
        q.stage == kQuitAsk || q.stage == kQuitRefused || q.stage == kQuitResuming || q.stage == kQuitQuitting;
''', '''    if (q.stage == kQuitResuming && q.by_hand && !q.page && (p.open || now - q.since >= kQuitByHand)) {
        bool dropped = false;   // (not once the tick has seen the pause menu closed: the save is on its way)
        {
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            dropped = p.quit.stage == kQuitResuming && !p.quit.menu_gone;
            if (dropped)
                p.quit.stage = kQuitOff;
        }
        if (dropped) {
            write_log(VISE_LOG_INFO, "Save & Quit: the pause menu wasn't closed: nothing is saved, the game stays open");
            return false;
        }
    }

    const bool popup = q.stage == kQuitAsk || q.stage == kQuitRefused || (q.stage == kQuitResuming && !q.by_hand) ||
                       q.stage == kQuitQuitting;
''')
# Shut down with the page up: the window says nothing any more.
J = edit(J, '''            UnhookWindowsHookEx(g_wheel_hook);
            g_wheel_hook = nullptr;
        }
    }
    if (p->have_entry)
''', '''            UnhookWindowsHookEx(g_wheel_hook);
            g_wheel_hook = nullptr;
        }
        if (p->told_window && IsWindow(p->told_window))
            RemovePropW(p->told_window, kPageOpen);
        p->told_window = nullptr;
        p->over = true;
    }
    if (p->have_entry)
''')
