namespace {

// ----------------------------------------- Quit (3.2.0; Save & Quit) ----
//
// A second row in the pause menu, right below Manage Mods: "Quit" (named
// "Save & Quit" until 3.7.0, as its popup's first button still is). It saves
// the game where the player is, then closes the game. The game's
// functions (natives) run on VISE's script tick only, and the game ticks no
// script while the pause menu is up, so:
//  - While the game runs, the tick reads a few times a second whether the
//    game could save now (SaveCheck): the player is there, alive, not being
//    arrested, the police aren't after them, nobody is fighting them, no
//    mission is on, no cutscene plays and no save is under way. The reading
//    from just before the pause menu opened is the one the row goes by.
//    (Whether the player has control isn't asked: in the game
//    PLAYER::IS_PLAYER_CONTROL_ON read "no control" all through free roam,
//    and the game made its own autosave then.)
//  - Picked when the game can't save, the row's popup says so and why, and
//    what to do ("Move to a peaceful area to be able to save"), with Ok.
//  - Picked when it can, the popup asks first: Save & Quit, Quit without
//    saving or Cancel. Save & Quit closes the pause menu: VODKA's Menu key
//    (Esc) is pressed for the game. That needs the game's window in front
//    (keys go to the window in front); when it isn't, or the pause menu
//    stays, the popup asks for the pause menu to be closed, and B still
//    cancels. Once the game runs again the tick reads once more and asks the
//    game for its own free-roam save (MISC::_REQUEST_SCRIPT_SAVE, what its
//    autosave asks for).
//  - The game closes once the save is on disk: a new version folder in the
//    autosave's container (SARC0015~...) in VODKA's saves folder, its files
//    the same size for a second. It closes the way its window's close button
//    closes it (VODKA ends it in order). Where no saves folder is found,
//    VISE's count of the story saves the game sent to storage going up is
//    taken for it, with a moment more.
//  - The game didn't take the save, can't save after all, or nothing reached
//    the disk within 20 seconds of play: a note says so for a while at the top
//    of the screen, and the game goes on.
//  - Quit without saving: between Save & Quit and Cancel, always (3.6.0;
//    before, only after a try that didn't save). The autosaves the game made
//    in this run are ignored (3.7.0): the next start goes on from the save
//    from before them; the popup says which ("this run's autosaves", below).
//    Then it tells the game's window to close at once, from the pause menu:
//    VODKA ends the game, and nothing is saved (seen in the game: a
//    close from the pause menu wrote no save). The popup stays up while the
//    game ends; still there 10 seconds on, it says the game didn't close,
//    with Ok.
//  - Quit anyway: where the game can't save, beside Ok. It closes the game
//    the same way and keeps the last autosave; when there are autosaves of
//    this run to ignore, Quit without saving is there too. After a try that
//    didn't save, it takes Cancel's place then (B still goes back).

constexpr char kQuitLabel[] = "Quit";
constexpr char kQuitLabelBefore[] = "Save & Quit";   // up to 3.6.0, and where another plugin has a row "Quit"
// What becomes of the autosaves, in the popup while the game closes:
constexpr char kClosingKept[] = "The last autosave is kept.";
constexpr char kClosingIgnored[] = "This run's autosaves are ignored.";
constexpr char kClosingNextStart[] = "This run's autosaves couldn't be ignored yet. The next start tries again.";
constexpr char kClosingNotIgnored[] = "This run's autosaves couldn't be ignored: the last one is kept.";
constexpr double kQuitSaveWait = 20.0;      // seconds of play for the save to reach the disk
constexpr double kQuitSteady = 1.0;         // the new save's files keep their size this long
constexpr double kQuitNoteTime = 9.0;       // a "couldn't save" note stays this long
constexpr double kQuitAskClose = 1.5;       // then the popup asks for the pause menu to be closed
constexpr double kQuitByHand = 60.0;        // the note that asks for it, where no key can be pressed for it, stays that long (3.9.0)
constexpr double kQuitCloseWait = 10.0;     // quitting without saving: the game is gone by then, or the popup says it isn't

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
        return Refusal{"The game hasn't been running long enough yet.", "Play a moment, then try again."};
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
    kQuitAsk,         // the popup, in the pause menu: Save & Quit, Quit without saving or Cancel
    kQuitRefused,     // the popup, in the pause menu: the game can't save now, Ok
    kQuitLeaving,     // closed: the pause menu gets its buttons once the keys are let go
    kQuitResuming,    // Save & Quit: the pause menu closes (its Menu key was pressed for the game)
    kQuitSaving,      // the game runs: the save was asked for, and is awaited on disk
    kQuitClosing,     // saved: the game closes
    kQuitFailed,      // not saved: a note says why a while; the game goes on
    kQuitQuitting,    // Quit without saving, Quit anyway: the game's window was told to close (no save)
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
    kQuitGoQuit,      // Quit anyway pressed: the game closes without saving, its last autosave stays
    kQuitGoUnsaved,   // Quit without saving pressed: the same, but this run's autosaves are ignored (3.7.0)
};

struct QuitPopup {
    QuitStage stage = kQuitOff;
    int button = 0;                         // the highlighted one of quit_buttons()
    Refusal refusal;                        // kQuitRefused, kQuitFailed
    std::string back_key = "Backspace";     // the keyboard's B, as the words name it
    std::string menu_key = "Esc";           // VODKA's Menu key, as the words name it (empty: none)
    double since = 0.0;                     // when the stage began (seconds())
    double until = 0.0;                     // kQuitFailed: when the note goes
    bool page = false;                      // the pause menu's commands come to the row (its page is active)
    bool menu_gone = false;                 // the game ran on: its pause menu is closed
    // kQuitResuming with no key for Menu that could be pressed for the player (a
    // mod has it on the mouse, or only Esc, which goes back there; 3.9.0): the
    // pause menu has its commands back, and a note at the top asks to close it.
    bool by_hand = false;
    bool tried = false;                     // a try didn't save: the question says so, and why
    std::string tried_why;                  // why that try didn't save
    bool close_failed = false;              // kQuitQuitting: the game didn't close (in time, or at all)
    // What becomes of the saves (3.7.0; say_saves fills these in where it can tell more):
    bool ignore = false;                    // there are autosaves of this run, and they can be ignored
    std::string unsaved_does = "Closes the game now: anything since your last save is lost.";   // Quit without saving
    std::string anyway_does;                // Quit anyway (empty: the game will not be saved)
    std::string closing = "The game will not be saved.";   // while the game closes
};

// The popup's buttons, left to right.
enum QuitButton {
    kButtonSave = 0,      // Save & Quit
    kButtonCancel,        // back to the pause menu, nothing saved
    kButtonOk,            // back to the pause menu
    kButtonQuitAnyway,    // closes the game without saving, where it can't save: the last autosave stays
    kButtonQuitUnsaved,   // closes the game without saving (3.6.0): this run's autosaves are ignored (3.7.0)
};

std::vector<QuitButton> quit_buttons(const QuitPopup& q)
{
    switch (q.stage) {
    case kQuitAsk:
        // It didn't save: Quit anyway is the way out that keeps the last
        // autosave. (Cancel's place: B goes back.)
        if (q.tried && q.ignore)
            return {kButtonSave, kButtonQuitAnyway, kButtonQuitUnsaved};
        return {kButtonSave, kButtonQuitUnsaved, kButtonCancel};
    case kQuitRefused:
        if (q.ignore)
            return {kButtonOk, kButtonQuitAnyway, kButtonQuitUnsaved};
        return {kButtonOk, kButtonQuitAnyway};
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
    case kButtonQuitUnsaved: return "Quit without saving";
    }
    return "?";
}

// The words under the buttons, for the highlighted one.
std::string quit_button_words(const QuitPopup& q, QuitButton b)
{
    switch (b) {
    case kButtonSave: return "Saves where you are, then closes the game.";
    case kButtonCancel: return "Goes back to the pause menu.";
    case kButtonOk: return "Goes back to the pause menu.";
    case kButtonQuitAnyway:
    case kButtonQuitUnsaved: {
        const std::string& does = b == kButtonQuitAnyway ? q.anyway_does : q.unsaved_does;
        return does.empty() ? std::string("Closes the game now. The game will not be saved.") : does;
    }
    }
    return "";
}

QuitDo quit_act(QuitPopup& q, Act act)
{
    switch (q.stage) {
    case kQuitAsk:
    case kQuitRefused:
    case kQuitQuitting: {
        // Closing the game (no save): nothing to press until it says it didn't close.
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
            case kButtonQuitUnsaved: return kQuitGoUnsaved;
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
// (`window`: the popup, or the note at the top.)
using QuitLayout = Asked;

// The popup over the pause menu (dimmed), in the look of the page's question
// on the way out; or, while the game runs, a note at the top of the screen.
QuitLayout draw_quit(const Painter& paint, float W, float H, const QuitPopup& q, double now)
{
    const int32_t plain = VISE_TEXT_WEIGHT_REGULAR, strong = VISE_TEXT_WEIGHT_SEMIBOLD;
    const bool by_hand = q.stage == kQuitResuming && q.by_hand;
    if (!by_hand &&
        (q.stage == kQuitAsk || q.stage == kQuitRefused || q.stage == kQuitResuming || q.stage == kQuitQuitting)) {
        const bool quitting = q.stage == kQuitQuitting;
        std::string title = "QUIT THE GAME?";
        std::vector<AskLine> body;
        if (q.stage == kQuitRefused) {
            title = "CAN'T SAVE RIGHT NOW";
            body = {{q.refusal.why, plain, kText}, {q.refusal.what, strong, kPink}};
        } else if (quitting) {
            title = "QUIT WITHOUT SAVING";
            body = {{q.close_failed ? "The game didn't close." : "Closing the game\xE2\x80\xA6", plain, kText},
                    {q.close_failed ? std::string("Close it yourself: Alt+F4, or its window's close button.") : q.closing,
                     strong, kPink}};
        } else if (q.stage == kQuitResuming) {
            title = "SAVE AND QUIT";
            if (now - q.since >= kQuitAskClose)
                body = {{"The pause menu is still open.", plain, kText},
                        {"Close the pause menu (" + q.menu_key + ") to save and quit" +
                             (q.back_key == q.menu_key ? std::string(".") : ", or go back with " + q.back_key + "."),
                         strong, kPink, 3}};
            else
                body = {{"Closing the pause menu\xE2\x80\xA6", plain, kText}};
        } else if (q.tried) {
            body = {{"The last try didn't save. " + q.tried_why, strong, kPink}};
        }
        const std::vector<QuitButton> buttons = quit_buttons(q);
        std::vector<std::string> labels;
        std::vector<AskLine> under;
        for (const QuitButton b : buttons) {
            // What it does; in pink where the game isn't saved.
            const bool warn = b == kButtonQuitAnyway || b == kButtonQuitUnsaved;
            labels.push_back(quit_button_label(b));
            under.push_back({quit_button_words(q, b), warn ? strong : plain, warn ? kPink : alpha(kText, 0.75f), 3});
        }
        return draw_question(paint, W, H, title, body, labels, q.button, under);
    }

    QuitLayout L;
    if (by_hand || q.stage == kQuitSaving || q.stage == kQuitClosing || q.stage == kQuitFailed) {
        // A note at the top of the screen: the game runs under it (or its pause menu, `by_hand`).
        const double s = L.scale = ask_scale(W, H);
        const double wide = 560, pad = 26, in = wide - 2 * pad, size = 21, pitch = 28, title_size = 26;
        const double x0 = std::round((W - wide * s) / 2.0), y0 = std::round(44 * s);
        const auto px = [&](double v) { return static_cast<float>(v * s); };
        const auto words = [&](double x, double cap_top, const std::string& t, double big, int32_t weight, Rgba c) {
            paint.text(x0 + x * s, y0 + (cap_top - 0.285 * big) * s, t, px(big), weight, c);
        };
        const bool failed = q.stage == kQuitFailed, saving = q.stage == kQuitSaving;
        std::vector<AskLine> body;
        if (failed) {
            body = {{q.refusal.why, plain, kText, 3}, {q.refusal.what, strong, kPink},
                    {"The game stays open. To quit without saving, pick Quit again.", plain, alpha(kText, 0.7f)}};
        } else if (by_hand) {
            body = {{"Close the pause menu: the game is saved then, and closes. To stay, pick Quit again and then Cancel.",
                     plain, kText, 3}};
        } else {
            body = {{saving ? "The game closes once the save is on disk." : "Closing the game\xE2\x80\xA6", plain,
                     alpha(kText, 0.8f)}};
        }
        std::vector<std::vector<std::string>> said;
        double y = 57;
        for (const AskLine& l : body) {
            said.push_back(wrap(paint, l.text, px(size), l.weight, in * s, l.most));
            y += pitch * static_cast<double>(said.back().size()) + 3;
        }
        const double rail = y - 3 - 4, high = saving ? rail + 3 + 21 : rail + 13;
        L.window = {x0, y0, wide * s, high * s};
        paint.fill(L.window, kSheet, px(8));
        paint.outline(L.window, alpha(kPink, 0.5f), px(8), static_cast<float>(std::max(1.0, 1.5 * s)));
        words(pad, 24, failed ? "COULDN'T SAVE" : by_hand ? "SAVE AND QUIT" : saving ? "SAVING THE GAME" : "SAVED", title_size,
              VISE_TEXT_WEIGHT_BOLD, kText);
        y = 57;
        for (std::size_t i = 0; i < body.size(); ++i) {
            for (const std::string& line : said[i]) {
                words(pad, y, line, size, body[i].weight, body[i].colour);
                y += pitch;
            }
            y += 3;
        }
        if (saving) {
            // A pink stretch going along a rail while it waits.
            const auto stretch = [&](double x, double w, Rgba c) {
                paint.fill({x0 + (pad + x) * s, y0 + rail * s, w * s, 3 * s}, c, px(1.5));
            };
            stretch(0, in, alpha(kText, 0.15f));
            const double run = std::fmod(std::max(0.0, now - q.since), 1.6) / 1.6;
            const double seg = in * 0.28, at = -seg + (in + seg) * run;
            const double a = std::max(0.0, at), b = std::min(in, at + seg);
            if (b > a)
                stretch(a, b - a, kPink);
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
// button it points at.
QuitDo quit_click(QuitPopup& q, const QuitLayout& L, double x, double y, bool right_button)
{
    if (right_button)
        return quit_act(q, kBack);
    const std::size_t n = std::min(L.buttons.size(), quit_buttons(q).size());
    for (std::size_t j = 0; j < n; ++j) {
        if (hit(L.buttons[j], x, y)) {
            q.button = static_cast<int>(j);
            return quit_act(q, kAccept);
        }
    }
    return kQuitStay;
}

// VODKA's key for the Menu button (bindings.ini's Menu: Esc), or that of a mod
// in its place (3.9.0). Without a bindings.ini read, VODKA's own default, Esc;
// 0: it has none.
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
// LARP_DATA_DIR, else a "data" folder beside vodka.exe (a portable VODKA's;
// not inside VODKA's sources, a .larp-root file at their top), else
// %LOCALAPPDATA%\larp\data (larp-core config.rs).
std::vector<std::wstring> saves_folders()
{
    std::wstring data = env_var(L"LARP_DATA_DIR");
    if (data.empty()) {
        std::wstring exe(32768, L'\0');
        exe.resize(GetModuleFileNameW(nullptr, exe.data(), static_cast<DWORD>(exe.size())));
        const std::wstring beside = parent(exe) + L"\\data";
        const DWORD a = GetFileAttributesW(beside.c_str());
        bool ours = a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
        for (std::wstring up = parent(exe); ours && !up.empty(); up = parent(up))
            ours = !path_exists(up + L"\\.larp-root");
        if (ours)
            data = beside;
    }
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

// "v1211": 1211; 0: not a version folder.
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

// The autosave's container, by its name (SARC0000 to SARC0014 are the saves
// made by hand; <container>.gone is one VODKA has deleted).
bool autosave_name(const std::wstring& name)
{
    return (upper(name.substr(0, 9)) == L"SARC0015~" && name.find(L'.') == std::wstring::npos) ||
           upper(name) == L"SARC0015";
}

void find_autosaves(const std::wstring& folder, int depth, std::vector<AutosaveBox>& out)
{
    for (const std::wstring& name : subfolders(folder)) {
        const std::wstring path = folder + L"\\" + name;
        if (autosave_name(name)) {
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
