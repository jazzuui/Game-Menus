# Manage Mods 3.8.0: edits run by splice.py after edits_372.py, in R (the
# settings files' reader), J (the plugin) and T (its tests).
#
# R: keys written as numbers (66 is B, 322 is Ctrl+B where Ctrl adds 256), and
#    the choices of notes like "How the day goes: 1 = ..., 2 = ...".
# J, T: no controller any more, the page and Quit are for the keyboard and the
#    mouse. (3.7.2 is the last with it.)


def cut(text, start, end):
    """`text` without what goes from `start` (once in it) up to the next `end`."""
    if text.count(start) != 1:
        sys.exit('cut: expected 1 of %r, found %d' % (start[:80], text.count(start)))
    a = text.index(start)
    b = text.find(end, a + len(start))
    if b < 0:
        sys.exit('cut: no %r after %r' % (end[:80], start[:80]))
    return text[:a] + text[b:]


# ------------------------------------------------------------------- R ----
R = edit(R, '''            if (eq != std::wstring::npos && eq > 0 && eq + 1 < piece.size()) {
                word = trim(piece.substr(0, eq));
''', '''            if (eq != std::wstring::npos && eq > 0 && eq + 1 < piece.size()) {
                word = trim(piece.substr(0, eq));
                // ("How the day goes: 1 = ..." names 1; 3.8.0.)
                if (const auto colon = word.rfind(L':'); colon != std::wstring::npos)
                    word = trim(word.substr(colon + 1));
''')
R = edit(R, '''        for (const std::wstring& piece : pieces(note, L",;()")) {
            const std::wstring p = lower(piece);
            if (!starts_with(p, v))
                continue;
''', '''        for (std::wstring piece : pieces(note, L",;()")) {
            // ("How the day goes: 1 = ..." says what 1 is; 3.8.0.)
            const auto eq = piece.find(L'=');
            const auto colon = eq == std::wstring::npos ? eq : piece.rfind(L':', eq);
            if (colon != std::wstring::npos)
                piece = trim(piece.substr(colon + 1));
            const std::wstring p = lower(piece);
            if (!starts_with(p, v))
                continue;
''')
R = edit(R, '''// A key and the keys held with it, as the page names them: Ctrl+Shift+A.
''', '''// What Ctrl, Shift and Alt add to a key's number (3.8.0), each with its
// VISE_KEY_MOD_*.
std::vector<std::pair<uint32_t, uint32_t>> added_by(const KeyCodes& codes)
{
    return {{codes.ctrl, VISE_KEY_MOD_CTRL}, {codes.shift, VISE_KEY_MOD_SHIFT}, {codes.alt, VISE_KEY_MOD_ALT}};
}

// The key a settings file keeps as a number (3.8.0), and what is held with it:
// 66 is B, and 322 is Ctrl+B where Ctrl adds 256. False: it is no key.
bool read_code(const std::wstring& text, const KeyCodes& codes, uint32_t& vk, uint32_t& held)
{
    vk = 0;
    held = 0;
    const std::wstring t = trim(text);
    if (t.empty() || t.size() > 9 || t.find_first_not_of(L"0123456789") != std::wstring::npos)
        return false;
    uint32_t code = static_cast<uint32_t>(_wtoi(t.c_str())), with = 0;
    for (const auto& [adds, mod] : added_by(codes)) {
        if (code & adds) {
            code -= adds;
            with |= mod;
        }
    }
    if (code == 0 || code >= 255)
        return false;
    vk = code;
    held = with;
    return true;
}

// The key of such a number with nothing held; 0: it is none.
uint32_t key_by_code(const std::wstring& text)
{
    uint32_t vk = 0, held = 0;
    return read_code(text, KeyCodes{}, vk, held) ? vk : 0;
}

// What of `held` (VISE_KEY_MOD_*) can go with a key there.
uint32_t held_by_code(uint32_t held, const KeyCodes& codes)
{
    uint32_t out = 0;
    for (const auto& [adds, mod] : added_by(codes))
        out |= adds ? held & mod : 0u;
    return out;
}

// The number of a key with what is held with it; 0: no key.
std::wstring code_text(uint32_t vk, uint32_t held, const KeyCodes& codes)
{
    uint32_t code = vk;
    for (const auto& [adds, mod] : added_by(codes))
        code += vk && (held & mod) ? adds : 0u;
    return std::to_wstring(code);
}

// A key and the keys held with it, as the page names them: Ctrl+Shift+A.
''')
R = edit(R, '''// number, or text the page can't change. `keys`: the file's settings, lower
// case.
Row row_of(const Entry& e, const std::vector<std::wstring>& keys, const std::vector<HKL>& layouts)
''', '''// number, or text the page can't change. `keys`: the file's settings, lower
// case. `codes`: whether the file keeps its keys as numbers, and how.
Row row_of(const Entry& e, const std::vector<std::wstring>& keys, const std::vector<HKL>& layouts,
           const KeyCodes& codes = {})
''')
R = edit(R, '''        r.style = key_style(e.block.empty() ? para : e.block, v);
        read_key(v, layouts, r.vk, r.held);
        return r;
''', '''        r.style = key_style(e.block.empty() ? para : e.block, v);
        r.style.codes = codes;
        if (codes) {
            r.style.combos = false;   // what can be held with a key: as `codes` says
            read_code(v, codes, r.vk, r.held);
        } else {
            read_key(v, layouts, r.vk, r.held);
        }
        return r;
''')

# ------------------------------------------------------------------- J ----
J = edit(J, '''            // Back (B, Backspace) cancels and Menu (Esc) closes; any other key is the new one.
''', '''            // Back (Backspace) cancels and Menu (Esc) closes; any other key is the new one.
''')
J = edit(J, '''            if (key != p.keys.end() && (key->second == kBack || key->second == kClose))
''', '''            if (key != p.keys.end() && stops_wait(p.page, vk, key->second))
''')
J = cut(J, '''// A pad, through XInput (System32's, by its full path: the game's folder has
''', '''struct KeyEvent {
''')
J = edit(J, '''    Pad pad;
    std::vector<Pending> pending;''', '''    std::vector<Pending> pending;''')
J = cut(J, '''    // 3.3.0: what is used now, the pad or the keyboard and the mouse (the
''', '''    uint32_t palm_canvas = 0;''')
J = cut(J, '''// All pads' buttons together, the left stick folded into the D-pad.
''', '''void start_close(Plugin& p)
''')
J = cut(J, '''// The pads' buttons: presses, and up and down (left and right on a number)
''', '''Painter overlay_painter(Plugin& p, const vise_draw_api_v1* draw)
''')
J = cut(J, '''// What is used now (3.3.0): a pad's button pressed makes it the pad; the
''', '''// VODKA's own settings (F10) take the keys, the mouse and the pad while they
''')
J = edit(J, '''// VODKA's own settings (F10) take the keys, the mouse and the pad while they
''', '''// VODKA's own settings (F10) take the keys and the mouse while they
''')
J = edit(J, '''bool vodka_settings_take(Plugin& p, WORD buttons, double now)
''', '''bool vodka_settings_take(Plugin& p)
''')
J = edit(J, '''            write_log(VISE_LOG_INFO, "VODKA's settings (F10) are open: the page takes no keys, mouse or pad until they "
                                     "close");
''', '''            write_log(VISE_LOG_INFO, "VODKA's settings (F10) are open: the page takes no keys and no mouse until they "
                                     "close");
''')
J = cut(J, '''        p.pad.prev = buttons;
        p.pad.held = (buttons & XINPUT_GAMEPAD_DPAD_UP)      ? kUp
''', '''        return true;
    }
    if (p.vodka_open) {
''')
J = edit(J, '''"VODKA's settings (F10) are closed: the page is back, with the keys, the mouse and the pad");
''', '''"VODKA's settings (F10) are closed: the page is back, with the keys and the mouse");
''')
# The page, every frame.
J = edit(J, '''    const double now = seconds();
    const WORD buttons = pad_buttons(p->pad, now);
    if (p->closing) {
''', '''    const double now = seconds();
    if (p->closing) {
''')
J = edit(J, '''        // (A closes it too now: Ok on the way out; a click, the mouse's buttons.)
        bool held = (buttons & (XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_X | XINPUT_GAMEPAD_Y |
                                XINPUT_GAMEPAD_START)) != 0;
''', '''        // (Enter closes it too: Ok on the way out; a click, the mouse's buttons.)
        bool held = false;
''')
J = edit(J, '''        p->pad.prev = buttons;
        p->events.clear();
        return;
    }
    track_device(*p, buttons);
    const bool f10_open = vodka_settings_take(*p, buttons, now);
''', '''        p->events.clear();
        return;
    }
    const bool f10_open = vodka_settings_take(*p);
''')
J = edit(J, '''        take_pad(*p, buttons, now);
''', '')
J = edit(J, '''    p->page.pad = p->pad_used.load(std::memory_order_relaxed);
''', '')
J = edit(J, '''    // (VISE draws over VODKA: not where they are) and dimmed, as they have
    // the keys, the mouse and the pad.
''', '''    // (VISE draws over VODKA: not where they are) and dimmed, as they have
    // the keys and the mouse.
''')
# The page opens.
J = cut(J, '''        // Buttons held now (A, which picked the row) count once let go.
''', '''        p->open = true;
        p->closing = false;
''')
# A key pressed made the keyboard what is used now.
J = edit(J, '''    if (p && down && !(modifiers & VISE_KEY_MOD_REPEAT))
        p->pad_used.store(false, std::memory_order_relaxed);   // a key: the keyboard is what is used now
''', '')
# Quit's popup.
J = edit(J, '''// The popup's keys, pad and mouse this frame, as the page's actions (the
''', '''// The popup's keys and mouse this frame, as the page's actions (the
''')
J = edit(J, '''std::vector<Act> quit_input(Plugin& p, const vise_draw_api_v1* draw, WORD buttons, double now, int& pick)
''', '''std::vector<Act> quit_input(Plugin& p, const vise_draw_api_v1* draw, double now, int& pick)
''')
J = cut(J, '''    // The pads: presses only (the D-pad's left and right choose).
''', '''    // The mouse, while the game's window is in front: the highlight follows
''')
J = edit(J, '''// note, and the popup's keys, pad and mouse. False: it has nothing up.
''', '''// note, and the popup's keys and mouse. False: it has nothing up.
''')
J = edit(J, '''    const WORD buttons = pad_buttons(p.pad, now);

    // Closed (Ok, Cancel, B)''', '''    // Closed (Ok, Cancel, B)''')
J = edit(J, '''        bool held = (buttons & (XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_START)) != 0;
''', '''        bool held = false;
''')
J = edit(J, '''        p.pad.prev = buttons;
        p.events.clear();
        if (held) {
''', '''        p.events.clear();
        if (held) {
''')
J = edit(J, '''    if (popup)
        track_device(p, buttons);
''', '')
J = edit(J, '''    const bool f10_open = popup && vodka_settings_take(p, buttons, now);
''', '''    const bool f10_open = popup && vodka_settings_take(p);
''')
J = edit(J, '''        const std::vector<Act> acts = quit_input(p, draw, buttons, now, pick);
''', '''        const std::vector<Act> acts = quit_input(p, draw, now, pick);
''')
J = edit(J, '''    q.pad = p.pad_used.load(std::memory_order_relaxed);
''', '')
J = edit(J, '''        p->pad.prev = pad_buttons(p->pad, now);   // A, which picked the row, counts once let go
        p->pad.held = -1;
''', '')
J = cut(J, '''        // What picked the row is what is used now (3.3.0).
''', '''        p->quit_layout = QuitLayout{};
''')
J = edit(J, '''        q.pad = p->pad_used.load();
''', '')

# ------------------------------------------------------------------- T ----
T = edit(T, '''    Page pad_page = window;
    pad_page.pad = true;
    start_picture(pad_page, 1920, 1080, L"start_real_settings_pad");
''', '')
T = edit(T, '''    // the key hints and without them (Open's flag 2); its settings shown; the
    // question on the way out; the pad's hints; other screen sizes.
''', '''    // the key hints and without them (Open's flag 2); its settings shown; the
    // question on the way out; other screen sizes.
''')
T = edit(T, '''    Page lock_pad = lock;
    lock_pad.pad = true;
    menu_shot(lock_pad, 2560, 1440, true, L"start350_boxes_pad_2560x1440");
''', '')
