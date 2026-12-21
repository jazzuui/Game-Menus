namespace {

// ------------------------------------------------- Save & Quit (3.2.0) ----
//
// A second row in the pause menu, right below Manage Mods: "Save & Quit". It
// saves the game where the player is, then closes the game. The game's
// functions (natives) run on VISE's script tick only, and the game ticks no
// script while the pause menu is up, so:
//  - While the game runs, the tick reads a few times a second whether the
//    game could save now (SaveCheck): the player is there, alive, not being
//    arrested, the police aren't after them, nobody is fighting them, no
//    mission is on, no cutscene plays and no save is under way. The reading
//    from just before the pause menu opened is the one the row goes by.
//    (Whether the player has control isn't asked: in game, 2026-12-20,
//    PLAYER::IS_PLAYER_CONTROL_ON read "no control" all through free roam,
//    and the game made its own autosave then.)
//  - Picked when the game can't save, the row's popup says so and why, and
//    what to do ("Move to a peaceful area to be able to save"), with Ok.
//  - Picked when it can, the popup asks first: Save & Quit or Cancel. Save &
//    Quit closes the pause menu: VODKA's Menu key (Esc) is pressed for the
//    game. That needs the game's window in front (keys go to the window in
//    front); when it isn't, or the pause menu stays, the popup asks for the
//    pause menu to be closed, and B still cancels. Once the game runs again
//    the tick reads once more and asks the game for its own free-roam save
//    (MISC::_REQUEST_SCRIPT_SAVE, what its autosave asks for).
//  - The game closes once the save is on disk: a new version folder in the
//    autosave's container (SARC0015~...) in VODKA's saves folder, its files
//    the same size for a second. It closes the way its window's close button
//    closes it (VODKA ends it in order). Where no saves folder is found,
//    VISE's count of the story saves the game sent to storage going up is
//    taken for it, with a moment more.
//  - The game didn't take the save, can't save after all, or nothing reached
//    the disk within 20 seconds of play: a note says so for a while at the top
//    of the screen, and the game goes on.
//  - Quit anyway: where the game can't save, the popup offers it beside Ok,
//    saying "The game will not be saved."; after a try that didn't save, the
//    next pick offers it beside Save & Quit and Cancel. It tells the game's
//    window to close at once, from the pause menu: VODKA ends the game, and
//    nothing is saved (seen in game, 2026-12-20: a close from the pause menu
//    wrote no save). The popup stays up while the game ends; still there 10
//    seconds on, it says the game didn't close, with Ok.

constexpr char kQuitLabel[] = "Save & Quit";
constexpr double kQuitSaveWait = 20.0;      // seconds of play for the save to reach the disk
constexpr double kQuitSteady = 1.0;         // the new save's files keep their size this long
constexpr double kQuitNoteTime = 9.0;       // a "couldn't save" note stays this long
constexpr double kQuitAskClose = 1.5;       // then the popup asks for the pause menu to be closed
constexpr double kQuitCloseWait = 10.0;     // Quit anyway: the game is gone by then, or the popup says it isn't

// What the tick read about the player, while the game ran.
struct SaveCheck {
    bool have = false;          // read (false: not yet, or VISE gave no natives)
    bool player = false;        // the player's ped is there
    int wanted = 0;             // the police's stars
    int fighting = 0;           // people in combat with the player
    bool dead = false;          // dead or dying
    bool arrested = false;      // being arrested
    bool mission = false;       // a mission is on (VISE's mission flag; false where VISE can't tell)
    bool cutscene = false;      // a cutscene plays
    bool saving = false;        // the game is saving already
};

// Why the game can't save now, and what to do about it.
struct Refusal {
    std::string why;            // "You are in a fight."
    std::string what;           // "Move to a peaceful area to be able to save."
};

// Nothing: the game can save now.
std::optional<Refusal> save_refusal(const SaveCheck& c)
{
    if (!c.have)
        return Refusal{"Save & Quit hasn't seen the game play yet.", "Play a moment, then try again."};
    if (!c.player)
        return Refusal{"The player isn't in the world yet.", "Wait until you can play, then try again."};
    if (c.dead)
        return Refusal{"The player is dead or dying.", "Wait until you're back on your feet to be able to save."};
    if (c.arrested)
        return Refusal{"The player is being arrested.", "Wait until you're free again to be able to save."};
    if (c.wanted > 0)
        return Refusal{"The police are after you (" + std::to_string(c.wanted) + (c.wanted == 1 ? " star)." : " stars)."),
                       "Lose the police and move to a peaceful area to be able to save."};
    if (c.fighting > 0)
        return Refusal{"You are in a fight.", "Move to a peaceful area to be able to save."};
    if (c.mission)
        return Refusal{"A mission is on.", "Finish or leave the mission to be able to save."};
    if (c.cutscene)
        return Refusal{"A cutscene is playing.", "Wait for it to end to be able to save."};
    if (c.saving)
        return Refusal{"The game is saving already.", "Try again in a moment."};
    return std::nullopt;
}

// A reading, for the log.
std::string check_words(const SaveCheck& c)
{
    if (!c.have)
        return "not read";
    if (!c.player)
        return "no player";
    return "wanted " + std::to_string(c.wanted) + ", fighting " + std::to_string(c.fighting) +
           (c.dead ? ", dead" : "") + (c.arrested ? ", being arrested" : "") + (c.mission ? ", mission on" : "") +
           (c.cutscene ? ", cutscene" : "") + (c.saving ? ", saving" : "");
}

enum QuitStage {
    kQuitOff = 0,     // nothing up
    kQuitAsk,         // the popup, in the pause menu: Save & Quit or Cancel
    kQuitRefused,     // the popup, in the pause menu: the game can't save now, Ok
    kQuitLeaving,     // closed: the pause menu gets its buttons once the keys are let go
    kQuitResuming,    // Save & Quit: the pause menu closes (its Menu key was pressed for the game)
    kQuitSaving,      // the game runs: the save was asked for, and is awaited on disk
    kQuitClosing,     // saved: the game closes
    kQuitFailed,      // not saved: a note says why a while; the game goes on
    kQuitQuitting,    // Quit anyway: the game's window was told to close (no save)
};

const char* stage_name(QuitStage stage)
{
    switch (stage) {
    case kQuitOff: return "off";
    case kQuitAsk: return "asking";
    case kQuitRefused: return "can't save";
    case kQuitLeaving: return "leaving";
    case kQuitResuming: return "closing the pause menu";
    case kQuitSaving: return "saving";
    case kQuitClosing: return "closing the game";
    case kQuitFailed: return "couldn't save";
    case kQuitQuitting: return "quitting without saving";
    }
    return "?";
}

// What a button or key does to the popup.
enum QuitDo {
    kQuitStay = 0,    // nothing more (a button highlighted, nothing)
    kQuitGoSave,      // Save & Quit pressed
    kQuitGoBack,      // back to the pause menu (Ok, Cancel, B; Menu too: the game closes its pause menu on it)
    kQuitGoQuit,      // Quit anyway pressed: the game closes without saving
};

struct QuitPopup {
    QuitStage stage = kQuitOff;
    int button = 0;                         // the highlighted one of quit_buttons()
    Refusal refusal;                        // kQuitRefused, kQuitFailed
    std::string back_key = "Backspace";     // the keyboard's B, as the hints name it
    bool pad = false;                       // a pad is what is used now: the hints name its buttons
    std::string menu_key = "Esc";           // VODKA's Menu key, as the words name it (empty: none)
    double since = 0.0;                     // when the stage began (seconds())
    double until = 0.0;                     // kQuitFailed: when the note goes
    bool page = false;                      // the pause menu's commands come to the row (its page is active)
    bool menu_gone = false;                 // the game ran on: its pause menu is closed
    bool tried = false;                     // a try didn't save: the question offers Quit anyway too
    std::string tried_why;                  // why that try didn't save
    bool close_failed = false;              // kQuitQuitting: the game didn't close (in time, or at all)
};

// The popup's buttons, left to right.
enum QuitButton {
    kButtonSave = 0,      // Save & Quit
    kButtonCancel,        // back to the pause menu, nothing saved
    kButtonOk,            // back to the pause menu
    kButtonQuitAnyway,    // closes the game without saving
};

std::vector<QuitButton> quit_buttons(const QuitPopup& q)
{
    switch (q.stage) {
    case kQuitAsk:
        if (q.tried)
            return {kButtonSave, kButtonQuitAnyway, kButtonCancel};
        return {kButtonSave, kButtonCancel};
    case kQuitRefused: return {kButtonOk, kButtonQuitAnyway};
    case kQuitQuitting:
        if (q.close_failed)
            return {kButtonOk};
        return {};
    default: return {};
    }
}

const char* quit_button_label(QuitButton b)
{
    switch (b) {
    case kButtonSave: return "Save & Quit";
    case kButtonCancel: return "Cancel";
    case kButtonOk: return "Ok";
    case kButtonQuitAnyway: return "Quit anyway";
    }
    return "?";
}

// The words under the buttons, for the highlighted one.
const char* quit_button_words(QuitButton b)
{
    switch (b) {
    case kButtonSave: return "Closes the pause menu, saves the game, then closes it.";
    case kButtonCancel: return "Goes back to the pause menu. Nothing is saved.";
    case kButtonOk: return "Goes back to the pause menu.";
    case kButtonQuitAnyway: return "Closes the game now. The game will not be saved.";
    }
    return "";
}

QuitDo quit_act(QuitPopup& q, Act act)
{
    switch (q.stage) {
    case kQuitAsk:
    case kQuitRefused:
    case kQuitQuitting: {
        // Closing the game (Quit anyway): nothing to press until it says it didn't close.
        const std::vector<QuitButton> buttons = quit_buttons(q);
        if (buttons.empty())
            return kQuitStay;
        const int n = static_cast<int>(buttons.size());
        q.button = std::clamp(q.button, 0, n - 1);
        switch (act) {
        case kLeft:
        case kUp: q.button = (q.button + n - 1) % n; return kQuitStay;
        case kRight:
        case kDown: q.button = (q.button + 1) % n; return kQuitStay;
        case kAccept:
            switch (buttons[static_cast<std::size_t>(q.button)]) {
            case kButtonSave: return kQuitGoSave;
            case kButtonQuitAnyway: return kQuitGoQuit;
            default: return kQuitGoBack;
            }
        case kBack:
        case kClose: return kQuitGoBack;
        default: return kQuitStay;
        }
    }
    case kQuitResuming:
        // Menu closes the pause menu, as asked (the press may be the user's own).
        return act == kBack ? kQuitGoBack : kQuitStay;
    default: return kQuitStay;
    }
}

// Where the popup's parts went: the mouse finds what it points at by them.
struct QuitLayout {
    double scale = 1.0;
    Box window;                                     // the popup, or the note at the top
    std::vector<Box> buttons;                       // the popup's buttons
    std::vector<std::pair<Box, int>> hint_boxes;    // each hint, and the Act it stands for (-1: none)
};

// The popup over the pause menu (dimmed), in the look of the page's question
// on the way out; or, while the game runs, a note at the top of the screen.
QuitLayout draw_quit(const Painter& paint, float W, float H, const QuitPopup& q, double now)
{
    QuitLayout L;
    const double s = std::min(W / 1920.0, H / 1080.0);
    const double ox = (W - 1920.0 * s) / 2.0, oy = (H - 1080.0 * s) / 2.0;
    L.scale = s;
    const auto X = [&](double v) { return ox + v * s; };
    const auto Y = [&](double v) { return oy + v * s; };
    const auto px = [&](double v) { return static_cast<float>(v * s); };
    const auto box = [&](double x, double y, double w, double h) { return Box{X(x), Y(y), w * s, h * s}; };
    const auto width_of = [&](const std::string& t, double size, int32_t weight) {
        float w = 0.0f, h = 0.0f;
        paint.measure(t, px(size), weight, w, h);
        return static_cast<double>(w) / s;
    };
    const auto words = [&](double x, double cap_top, const std::string& t, double size, int32_t weight, Rgba c) {
        paint.text(X(x), Y(cap_top - 0.285 * size), t, px(size), weight, c);
    };
    const auto lines_of = [&](double x, double cap_top, const std::string& t, double size, int32_t weight,
                              double width, int max_lines, double pitch, Rgba c) {
        const auto lines = wrap(paint, t, px(size), weight, width * s, max_lines);
        for (std::size_t i = 0; i < lines.size(); ++i)
            words(x, cap_top + pitch * static_cast<double>(i), lines[i], size, weight, c);
        return cap_top + pitch * static_cast<double>(lines.size());
    };
    const auto rule = [&](double x, double y, double solid, double fade) {
        paint.fill(box(x, y, solid, 2), kPink, 0.0f);
        const int steps = 32;
        for (int i = 0; i < steps; ++i) {
            const double a = 1.0 - (i + 0.5) / steps;
            paint.fill({X(x + solid + fade * i / steps), Y(y), fade / steps * s + 0.5, 2 * s},
                       alpha(kPink, static_cast<float>(a)), 0.0f);
        }
    };
    const auto button = [&](double x, double y, double w, double h, const std::string& label, bool lit) {
        const Box b = box(x, y, w, h);
        if (lit)
            paint.fill(b, kText, static_cast<float>(6 * s));
        else
            paint.outline(b, alpha(kText, 0.7f), static_cast<float>(6 * s), static_cast<float>(std::max(1.0, 1.5 * s)));
        const double lw = width_of(label, 30, VISE_TEXT_WEIGHT_SEMIBOLD);
        words(x + (w - lw) / 2, y + (h - 0.526 * 30) / 2, label, 30, VISE_TEXT_WEIGHT_SEMIBOLD, lit ? kInk : kText);
        return b;
    };
    const Box screen{0.0, 0.0, W, H};

    if (q.stage == kQuitAsk || q.stage == kQuitRefused || q.stage == kQuitResuming || q.stage == kQuitQuitting) {
        paint.fill(screen, {0.0f, 0.0f, 0.0f, 0.55f}, 0.0f);
        const double qx0 = 510, qx1 = 1410, qy0 = 290, qy1 = 790;
        L.window = box(qx0, qy0, qx1 - qx0, qy1 - qy0);
        paint.fill(L.window, kSheet, static_cast<float>(10 * s));
        paint.outline(L.window, alpha(kPink, 0.5f), static_cast<float>(10 * s), static_cast<float>(std::max(1.0, 2 * s)));
        const double ix0 = 550, iw = qx1 - 40 - ix0;
        const bool refused = q.stage == kQuitRefused;
        const bool quitting = q.stage == kQuitQuitting;
        words(ix0, 338,
              refused               ? "CAN'T SAVE RIGHT NOW"
              : quitting            ? "QUIT WITHOUT SAVING"
              : q.stage == kQuitAsk ? "SAVE AND QUIT?"
                                    : "SAVE AND QUIT",
              40, VISE_TEXT_WEIGHT_BOLD, kText);
        rule(ix0, 374, 235.5, 400);
        double y = 412;
        if (refused) {
            y = lines_of(ix0, y, "The game is unable to save right now. " + q.refusal.why, 28, VISE_TEXT_WEIGHT_REGULAR,
                         iw, 3, 38, kText);
            lines_of(ix0, y + 6, q.refusal.what, 28, VISE_TEXT_WEIGHT_SEMIBOLD, iw, 2, 38, kPink);
        } else if (q.stage == kQuitAsk) {
            y = lines_of(ix0, y, "The game saves where you are now, then closes.", 28, VISE_TEXT_WEIGHT_REGULAR, iw, 2,
                         38, kText);
            if (q.tried)
                lines_of(ix0, y + 6, "The last try didn't save. " + q.tried_why, 28, VISE_TEXT_WEIGHT_SEMIBOLD, iw, 2, 38,
                         kPink);
            else
                lines_of(ix0, y + 6, "It closes once the save is on disk. That takes a few seconds.", 28,
                         VISE_TEXT_WEIGHT_REGULAR, iw, 2, 38, alpha(kText, 0.7f));
        } else if (quitting) {
            y = lines_of(ix0, y, q.close_failed ? "The game didn't close." : "Closing the game\xE2\x80\xA6", 28,
                         VISE_TEXT_WEIGHT_REGULAR, iw, 2, 38, kText);
            lines_of(ix0, y + 6,
                     q.close_failed ? "Close it yourself: Alt+F4, or its window's close button."
                                    : "The game will not be saved.",
                     28, VISE_TEXT_WEIGHT_SEMIBOLD, iw, 2, 38, kPink);
        } else {
            const bool late = now - q.since >= kQuitAskClose;
            y = lines_of(ix0, y, late ? "The pause menu is still open." : "Closing the pause menu\xE2\x80\xA6", 28,
                         VISE_TEXT_WEIGHT_REGULAR, iw, 2, 38, kText);
            if (late)
                lines_of(ix0, y + 6,
                         q.pad || q.menu_key.empty()
                             ? "Close the pause menu (Menu) to save and quit."
                             : "Close the pause menu (" + q.menu_key + ") to save and quit.",
                         28, VISE_TEXT_WEIGHT_SEMIBOLD, iw, 2, 38, kPink);
        }
        const double bw = 250, bh = 58, gap = 25, by = 600;
        const std::vector<QuitButton> buttons = quit_buttons(q);
        const int lit_at = buttons.empty() ? -1 : std::clamp(q.button, 0, static_cast<int>(buttons.size()) - 1);
        for (std::size_t j = 0; j < buttons.size(); ++j)
            L.buttons.push_back(button(ix0 + 10 + static_cast<double>(j) * (bw + gap), by, bw, bh,
                                       quit_button_label(buttons[j]), static_cast<int>(j) == lit_at));
        if (lit_at >= 0) {
            // What the highlighted button does; Quit anyway's in pink: the game will not be saved.
            const QuitButton b = buttons[static_cast<std::size_t>(lit_at)];
            const bool warn = b == kButtonQuitAnyway;
            lines_of(ix0, 690, quit_button_words(b), 26, warn ? VISE_TEXT_WEIGHT_SEMIBOLD : VISE_TEXT_WEIGHT_REGULAR, iw,
                     1, 34, warn ? kPink : alpha(kText, 0.75f));
        }
        // The button hints, at the foot of the popup, right to left.
        struct Hint {
            std::string keys, what;
            int act;
        };
        const std::string back = q.pad ? std::string("B") : q.back_key;
        const std::string accept = q.pad ? "A" : "Enter";
        std::vector<Hint> hints;
        if (buttons.size() > 1)
            hints = {{"Left / Right", "Choose", -1}, {accept, "Press", kAccept}, {back, "Back", kBack}};
        else if (buttons.size() == 1)
            hints = {{accept, "Ok", kAccept}, {back, "Back", kBack}};
        else if (!quitting)
            hints = {{back, "Cancel", kBack}};
        const double hint_cap = 748, button_size = 23, word_size = 25;
        double right = qx1 - 30;
        for (auto it = hints.rbegin(); it != hints.rend(); ++it) {
            const double ww = width_of(it->what, word_size, VISE_TEXT_WEIGHT_REGULAR);
            words(right - ww, hint_cap, it->what, word_size, VISE_TEXT_WEIGHT_REGULAR, kText);
            const double kw = width_of(it->keys, button_size, VISE_TEXT_WEIGHT_SEMIBOLD);
            const double cap_w = kw + 16, cap_x = right - ww - 10 - cap_w;
            paint.outline(box(cap_x, hint_cap - 10, cap_w, 34), alpha(kText, 0.75f), static_cast<float>(5 * s),
                          static_cast<float>(std::max(1.0, 1.5 * s)));
            words(cap_x + 8, hint_cap, it->keys, button_size, VISE_TEXT_WEIGHT_SEMIBOLD, kText);
            L.hint_boxes.insert(L.hint_boxes.begin(), {box(cap_x - 6, hint_cap - 16, right - cap_x + 12, 46), it->act});
            right = cap_x - 28;
        }
        return L;
    }

    if (q.stage == kQuitSaving || q.stage == kQuitClosing || q.stage == kQuitFailed) {
        // A note at the top of the screen: the game runs under it.
        const double nx0 = 560, nx1 = 1360, ny0 = 56, ix0 = 600, iw = nx1 - 40 - ix0;
        const bool failed = q.stage == kQuitFailed;
        const std::string body = failed ? "The game is unable to save right now. " + q.refusal.why
                                        : q.stage == kQuitSaving ? "The game closes once the save is on disk."
                                                                 : "Closing the game\xE2\x80\xA6";
        const auto body_lines = wrap(paint, body, px(26), VISE_TEXT_WEIGHT_REGULAR, iw * s, 3);
        const auto what_lines = failed ? wrap(paint, q.refusal.what, px(26), VISE_TEXT_WEIGHT_SEMIBOLD, iw * s, 2)
                                       : std::vector<std::string>{};
        // "The game stays open." on a line of its own, then how to quit
        // without saving (so "Save & Quit" isn't split by the wrap).
        std::vector<std::string> tail_lines;
        if (failed) {
            tail_lines = wrap(paint, "The game stays open.", px(26), VISE_TEXT_WEIGHT_REGULAR, iw * s, 1);
            for (const std::string& line : wrap(paint, "To quit without saving, pick Save & Quit again.", px(26),
                                                VISE_TEXT_WEIGHT_REGULAR, iw * s, 2))
                tail_lines.push_back(line);
        }
        double h = 40 + 34 + 26 + 34.0 * static_cast<double>(body_lines.size());
        if (failed)
            h += 34.0 * static_cast<double>(what_lines.size()) + 6 + 34.0 * static_cast<double>(tail_lines.size());
        if (q.stage == kQuitSaving)
            h += 30;
        h += 26;
        L.window = box(nx0, ny0, nx1 - nx0, h);
        paint.fill(L.window, kSheet, static_cast<float>(10 * s));
        paint.outline(L.window, alpha(kPink, 0.5f), static_cast<float>(10 * s), static_cast<float>(std::max(1.0, 2 * s)));
        words(ix0, ny0 + 40, failed ? "COULDN'T SAVE" : q.stage == kQuitSaving ? "SAVING THE GAME" : "SAVED", 34,
              VISE_TEXT_WEIGHT_BOLD, kText);
        double y = ny0 + 40 + 34 + 26;
        for (const std::string& line : body_lines) {
            words(ix0, y, line, 26, VISE_TEXT_WEIGHT_REGULAR, alpha(kText, failed ? 1.0f : 0.8f));
            y += 34;
        }
        if (failed) {
            y += 6;
            for (const std::string& line : what_lines) {
                words(ix0, y, line, 26, VISE_TEXT_WEIGHT_SEMIBOLD, kPink);
                y += 34;
            }
            for (const std::string& line : tail_lines) {
                words(ix0, y, line, 26, VISE_TEXT_WEIGHT_REGULAR, alpha(kText, 0.7f));
                y += 34;
            }
        }
        if (q.stage == kQuitSaving) {
            // A pink stretch going along a rail while it waits.
            const double rx = ix0, rw = iw, ry = y + 4;
            paint.fill(box(rx, ry, rw, 4), alpha(kText, 0.15f), static_cast<float>(2 * s));
            const double run = std::fmod(std::max(0.0, now - q.since), 1.6) / 1.6;
            const double seg = rw * 0.28, at = -seg + (rw + seg) * run;
            const double a = std::max(0.0, at), b = std::min(rw, at + seg);
            if (b > a)
                paint.fill(box(rx + a, ry, b - a, 4), kPink, static_cast<float>(2 * s));
        }
    }
    return L;
}

// The mouse over the popup: the highlight goes to the button under it.
void quit_hover(QuitPopup& q, const QuitLayout& L, double x, double y)
{
    const std::size_t n = std::min(L.buttons.size(), quit_buttons(q).size());
    for (std::size_t j = 0; j < n; ++j) {
        if (hit(L.buttons[j], x, y))
            q.button = static_cast<int>(j);
    }
}

// A click on the popup: the right button is B; the left one presses the
// button or hint it points at.
QuitDo quit_click(QuitPopup& q, const QuitLayout& L, double x, double y, bool right_button)
{
    if (right_button)
        return quit_act(q, kBack);
    for (const auto& [b, act] : L.hint_boxes) {
        if (act >= 0 && hit(b, x, y))
            return quit_act(q, static_cast<Act>(act));
    }
    const std::size_t n = std::min(L.buttons.size(), quit_buttons(q).size());
    for (std::size_t j = 0; j < n; ++j) {
        if (hit(L.buttons[j], x, y)) {
            q.button = static_cast<int>(j);
            return quit_act(q, kAccept);
        }
    }
    return kQuitStay;
}

// VODKA's key for the pad's Menu button (bindings.ini's Menu: Esc). Without
// a bindings.ini read, VODKA's own default, Esc; 0: it has none.
uint32_t vodka_menu_key(const std::vector<Control>& controls)
{
    if (controls.empty())
        return VK_ESCAPE;
    for (const Control& c : controls) {
        if (c.name == L"menu" && c.vk)
            return c.vk;
    }
    return 0;
}

// ------------------------------------------------- the saves on disk ----

// The autosave's container in VODKA's saves folders (SARC0015~<hash>, under
// <data>\<title>\saves\<user>\<id>), with the highest version folder vN it
// holds and the bytes of that folder's files. The game writes each save into
// a new version folder and drops the old one.
struct AutosaveBox {
    std::wstring path;                  // the container
    unsigned long version = 0;          // its highest vN (0: none)
    unsigned long long bytes = 0;       // that folder's files, all together
};

// The folders in `folder` (names only), and its files' bytes together.
std::vector<std::wstring> subfolders(const std::wstring& folder, unsigned long long* bytes = nullptr)
{
    std::vector<std::wstring> out;
    WIN32_FIND_DATAW f{};
    HANDLE h = FindFirstFileExW((folder + L"\\*").c_str(), FindExInfoBasic, &f, FindExSearchNameMatch, nullptr, 0);
    if (h == INVALID_HANDLE_VALUE)
        return out;
    do {
        const std::wstring name = f.cFileName;
        if (name == L"." || name == L"..")
            continue;
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!(f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
                out.push_back(name);
        } else if (bytes) {
            *bytes += (static_cast<unsigned long long>(f.nFileSizeHigh) << 32) | f.nFileSizeLow;
        }
    } while (FindNextFileW(h, &f));
    FindClose(h);
    return out;
}

// VODKA's saves folders: <data>\<title>\saves, the data folder being
// LARP_DATA_DIR, else %LOCALAPPDATA%\larp\data.
std::vector<std::wstring> saves_folders()
{
    std::wstring data = env_var(L"LARP_DATA_DIR");
    if (data.empty()) {
        const auto local = env_var(L"LOCALAPPDATA");
        if (local.empty())
            return {};
        data = local + L"\\larp\\data";
    }
    while (!data.empty() && (data.back() == L'\\' || data.back() == L'/'))
        data.pop_back();
    std::vector<std::wstring> out;
    for (const std::wstring& title : subfolders(data)) {
        const std::wstring saves = data + L"\\" + title + L"\\saves";
        const DWORD a = GetFileAttributesW(saves.c_str());
        if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY))
            out.push_back(saves);
    }
    return out;
}

// "v3011": 3011; 0: not a version folder.
unsigned long version_of(const std::wstring& name)
{
    if (name.size() < 2 || name.size() > 10 || (name[0] != L'v' && name[0] != L'V'))
        return 0;
    unsigned long n = 0;
    for (std::size_t i = 1; i < name.size(); ++i) {
        if (name[i] < L'0' || name[i] > L'9')
            return 0;
        n = n * 10 + static_cast<unsigned long>(name[i] - L'0');
    }
    return n;
}

void find_autosaves(const std::wstring& folder, int depth, std::vector<AutosaveBox>& out)
{
    for (const std::wstring& name : subfolders(folder)) {
        const std::wstring path = folder + L"\\" + name;
        const std::wstring head = upper(name.substr(0, std::min<std::size_t>(name.size(), 9)));
        if (head == L"SARC0015~" || upper(name) == L"SARC0015") {
            AutosaveBox box;
            box.path = path;
            for (const std::wstring& v : subfolders(path)) {
                const unsigned long n = version_of(v);
                if (n > box.version)
                    box.version = n;
            }
            if (box.version) {
                const std::wstring top = path + L"\\v" + std::to_wstring(box.version);
                unsigned long long bytes = 0;
                for (const std::wstring& inner : subfolders(top, &bytes))
                    (void)subfolders(top + L"\\" + inner, &bytes);   // one level more, if it has folders
                box.bytes = bytes;
            }
            out.push_back(box);
        } else if (depth > 0) {
            find_autosaves(path, depth - 1, out);
        }
    }
}

std::vector<AutosaveBox> autosaves(const std::vector<std::wstring>& saves)
{
    std::vector<AutosaveBox> out;
    for (const std::wstring& folder : saves)
        find_autosaves(folder, 4, out);
    return out;
}

// The container with a version newer than before (or one that wasn't
// there before); nullptr: none.
const AutosaveBox* newer_autosave(const std::vector<AutosaveBox>& before, const std::vector<AutosaveBox>& now)
{
    for (const AutosaveBox& b : now) {
        if (!b.version)
            continue;
        const auto was = std::find_if(before.begin(), before.end(),
                                      [&](const AutosaveBox& a) { return lower(a.path) == lower(b.path); });
        if (was == before.end() || b.version > was->version)
            return &b;
    }
    return nullptr;
}

} // namespace
