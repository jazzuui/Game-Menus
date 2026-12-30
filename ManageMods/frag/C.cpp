// --------------------------------------------------------- the page ----

enum Tone { kPlain = 0, kGood, kWarn };

// kAlt: the Y button. kClose: the Menu button (Start; Esc under VODKA). The
// game closes its pause menu on it even while the page is up, so the page
// closes at once too. kClear (Delete): the setting's key goes. kPartUp and
// kPartDown (PgUp, PgDn): the settings under the heading before and after (3.9.0).
enum Act { kUp = 0, kDown, kLeft, kRight, kAccept, kBack, kExtra, kAlt, kClose, kClear, kPartUp, kPartDown };

// When a mod takes a changed setting: at once, when the game starts again,
// when the game goes on from the pause menu (a script: Street Scene), or its
// notes don't say.
enum class Takes { kUnknown = 0, kAtOnce, kAtStart, kOnResume };

// Keys a settings file keeps as numbers (3.8.0): a key's code, 66 is B. `ctrl`,
// `shift` and `alt` are what each of these adds to it when it is held with the
// key (with 256, Ctrl+B is 322); 0: the mod takes no key held with it.
struct KeyCodes {
    bool on = false;
    uint32_t ctrl = 0, shift = 0, alt = 0;
    bool told = false;             // modsettings.ini says so; else the page takes the file's numbers for them (3.9.0)
    explicit operator bool() const { return on; }
};

// How a key setting of a mod that isn't made for this page is written: by a
// name its notes give keys (PageUp, HOME ...), F1 to F<n>, number pad keys as
// NumPad5 or Num5, a letter as itself, a hex code (0x4A), keys held together
// (Ctrl+Shift+A), or as a number and nothing else (KeyCodes).
struct KeyStyle {
    KeyCodes codes;
    bool all = false;              // any key, the mouse's buttons and its wheel too, by its one word (kAnyKeys; 3.9.0)
    bool hex = false;
    bool combos = false;
    bool chars = false;
    int f_max = 0;
    std::wstring numpad;
    std::vector<std::wstring> words;   // the words of its notes, as written
};

// A row of a mod's settings on the page. kInfo: a line to read (`text` at
// the right, if any; `about` below); kAction: does something on A (`id`
// says what, `hint` names it in the button hints).
struct Row {
    enum Kind { kHeading, kKey, kChoice, kNumber, kText, kDefaults, kUndo, kInfo, kAction };
    Kind kind = kText;
    std::string label;             // as the page shows it
    std::string about;             // what it does: its notes, or modsettings.ini's about
    std::string hint;              // kAction: what A does ("Call")
    std::vector<std::wstring> notes;
    std::wstring section;          // its [section] in the file, as written ("" before any)
    std::wstring id;               // its name in the file
    std::wstring text;             // its value now, as the file has it
    bool declared = false;         // a key modsettings.ini lists: it has a default, set_lines writes it
    // A key:
    uint32_t vk = 0;               // 0: none, or a key the page has no name for (then `text` is shown)
    uint32_t held = 0;             // Ctrl, Shift and Alt held with it (VISE_KEY_MOD_*)
    std::wstring default_text;     // as the file would have it
    uint32_t default_vk = 0;
    uint32_t default_held = 0;
    std::string default_cap;       // as the page names it
    bool default_known = true;     // false: its default= names no key the page can read (3.8.0): left alone
    std::vector<std::pair<uint32_t, uint32_t>> refuse;   // keys it can't take, each with what is held with it
    bool needed = false;           // it can't be without a key, says modsettings.ini (keys_needed=; 3.8.0)
    bool alone = false;            // modsettings.ini's alone=1: where the key works the game gets no keys
    KeyStyle style;
    // One of `choices`:
    std::vector<std::wstring> choices;
    // A number:
    bool has_min = false, has_max = false;
    double min = 0.0, max = 0.0, step = 1.0;
    int decimals = 0;
    // When its mod takes a change of it, and its value in the file as saved and
    // as the game started with it: two values once the page saved another one
    // while the game runs (3.7.2).
    Takes takes = Takes::kUnknown;
    std::wstring saved;
    std::wstring started;
};

// What a mod is to the game: VODKA loads it, VISE loads it, VISE runs it. Or
// it runs on its own, beside the game, and only its settings are here (3.8.0:
// modsettings.ini's program=, for an editor that runs in a copy of the game, say).
enum ModKind { kVodkaMod = 0, kVisePlugin, kViseScript, kOwnProgram };

// A file (or a folder) of a mod: where it is with the mod turned on and with
// it turned off.
struct ModFile {
    std::wstring on_path;
    std::wstring off_path;
    bool on = true;                // where it is now
    bool folder = false;           // a folder: a Phone Kit app of the mod
};

struct ModRow {
    std::string name;
    std::string version;
    std::string about;
    std::string state;             // "Running", "Not running: ...", "A VISE script", "Off"
    std::string why;               // why VISE didn't load it, as its log says
    bool running = true;
    int kind = kVodkaMod;          // its own file's (ModKind)
    std::wstring key;              // its name to match by (match_name)
    std::vector<ModFile> files;    // its files, its own first; none: only its modsettings.ini was found
    std::wstring program;          // kOwnProgram: the file that starts it (`running`: that file is there)
    bool on = true;                // turned on, as found (its own file in place)
    bool want_on = true;           // turned on once saved: its switch
    int group = 0;                 // its group in the list, as sorted when the page opened (sort_mods)
    bool turned = false;           // turned on or off by the page while the game runs: the game has it as it started
    bool mend = false;             // its switch was turned and back: once saved, its files that aren't on or off as
                                   // its own one is go along (3.8.0)
    std::string link;              // its GitHub page: "github.com/owner/repo"
    std::string needs;             // the mod it needs, by name
    std::wstring folder;           // its folder in the mods folder, when that has a modsettings.ini
    std::wstring file;             // its settings file ("": none)
    bool street = false;           // Street Scene's: `file` is its script storage (JSON), and a change goes to its race script too
    Takes takes = Takes::kUnknown; // when it takes a change its notes say nothing of, if the page knows (3.7.2)
    Takes keys_take = Takes::kUnknown;   // when it takes a changed key of its modsettings.ini (live=; not there: not known)
    bool watched = false;          // a script (nothing else): VISE starts and stops it while the game runs (3.7.2)
    std::vector<KeyInfo> declared; // modsettings.ini's keys
    KeyCodes codes;                // its settings file keeps keys as numbers, says modsettings.ini (keys=codes ...)
    std::vector<std::wstring> keys_refused;   // what none of its keys can be, by name (keys_refused=; 3.8.0)
    std::vector<std::wstring> keys_needed;    // its settings that can't be without a key (keys_needed=; 3.8.0)
    bool keys_shared = false;      // one key may do several of its things (keys_shared=1; 3.8.0)
    bool keys_all = false;         // its keys are the game's own controls: any key will do (keys=all; 3.9.0)
    std::optional<std::string> disk;   // its settings file as found (none: there is none yet)
    std::optional<std::string> draft;  // its settings file as changed here, not saved yet
    std::vector<std::string> edits;    // what was changed here, for the log ("move_left_key=H")
    std::vector<Row> rows;         // its settings (headings between), Restore default keys, Undo changes
    std::string note;              // where else its settings are
    std::string problem;           // why it has no settings here
};

// What the page shows: the list with the highlighted mod's info, the list
// with that mod's settings in the info panel (its Settings tab; "the window"
// in the code), or the question asked on the way out.
enum Mode { kList = 0, kWindow, kLeave };

// The info panel's tabs under a mod's name: its info, its settings.
enum PanelTab { kNoTab = 0, kTabInfo, kTabSettings };

// The buttons of that question, left to right.
enum LeaveButton { kLeaveOk = 0, kLeaveRestart, kLeaveCancel };

// The lists' scrollbars: the mods', the window's settings'.
enum Scroller { kNoBar = 0, kModBar, kRowBar };

struct Page {
    std::vector<ModRow> mods;
    std::vector<HKL> layouts;      // the keyboard's, for naming keys
    std::wstring root;             // the mods folder
    int mod = 0;                   // the mod highlighted
    int mode = kList;              // a Mode
    int row = 0;                   // the window: its setting highlighted
    bool on_buttons = false;       // the window: the highlight is on its Ok and Cancel
    int button = 0;                // the window: 0 Ok, 1 Cancel; the question: a LeaveButton
    ModRow before;                 // the window's mod as it was when the window opened (Cancel)
    bool capture = false;          // waiting for a key for `row`
    double esc_at = -1.0;          // Esc is held while it waits, since when; less than 0: it isn't (3.9.0)
    uint32_t held_alone = 0;       // Shift, Ctrl or Alt pressed while it waits: the new key once let go (3.9.0)
    bool wait_front = false;       // the game's window was in front while it waits (3.9.0)
    double click_at = -10.0, wheel_at = -10.0;   // the mouse last clicked on the page, and turned its wheel there (3.9.0)
    bool wheel_spent = false;      // the wheel's turn was picked as a key: the rest of it moves nothing (3.9.0)
    // While the page waits for a key the game gets none (3.9.0): in the start
    // menu, and in the pause menu when the mod that has the game's keys sees to
    // it (ModPageOpen). Else the game closes its pause menu on Menu (Esc) then too.
    bool keeps_keys = false;
    bool mouse_swapped = false;    // Windows has the mouse's buttons changed over; a mod sees them as they are
    int repeats = 0;               // left or right held this many steps: bigger steps for a number
    std::string status;            // the last thing done, or what to do now
    Tone tone = kPlain;
    bool close = false;            // the page asks to be closed
    bool restart = false;          // closed by Save & Restart: the game is restarting
    std::string back_key = "Esc";  // the keyboard's Back key, as the page names it (Backspace when Esc is Menu)
    std::string alt_key;           // the keyboard's key for Y, as the page names it ("F"); empty: none
    std::string accept_key = "Enter", extra_key = "Space";   // those for A and X (3.9.0); empty: none
    int mod_top = 0;               // the first row shown, when a list scrolls
    int row_top = 0;
    // The window's row the list was last moved for. Keys move the highlight
    // and the list follows (a heading right above it shows with it); the
    // mouse moves the list and picks a row in sight, the list staying put.
    int row_fit = -1;
    int drag = kNoBar;             // the scrollbar the mouse holds (a Scroller)
    double drag_grab = 0.0;        // where on its thumb it was taken, from the thumb's top (the overlay's pixels)
    int bar_hover = kNoBar;        // the scrollbar the mouse is over
    int tab_hover = kNoTab;        // the info panel's tab under the mouse (a PanelTab): the one not shown brightens
    // Opened from the start menu (3.4.0: Start Menu's Manage Mods row),
    // before the game has loaded: the way out goes back to that menu.
    bool start = false;
    // The key hints at the foot. 3.5.0: Start Menu can ask for none (Open's
    // flag 2); the game's page always has them.
    bool hints = true;
    // A mod's settings by themselves (3.10.0), opened by that mod's own line in
    // the pause menu (own_line): no list of mods beside them, their headings as
    // tabs. What is changed there is saved by itself (save_itself): no Ok, no
    // question on the way out.
    bool alone = false;
    std::string title;             // the page's title then: that line's words, in capitals
    std::string tab_keys[2];       // the keyboard's keys for the tab before and after, as the page names them
    std::string first_back;        // its key for Back that the game's own menus name (R)
    int part_hover = -1;           // the tab under the mouse (less than 0: none)
    std::optional<std::string> edited;   // the settings as changed and not saved yet, when last looked at
    double edited_at = 0.0;        // when they last changed
    double save_next = 0.0;        // a save failed: when it is tried again (0: none did)
    double opened_at = -1.0e9;     // when it opened (3.10.0): the second click of a double click isn't for it
    int sure_row = -1;             // the setting that waits for a second press (sure)
    double sure_at = 0.0;          // when it was pressed first
};

// A file of a mod the page turned off while the game runs (3.5.3). The mod
// runs on until the game restarts, and may put the file back (keep_off).
struct OffFile {
    std::string mod;               // the mod's name
    std::wstring own;              // the mod's own file, where it is with the mod on
    std::wstring on_path;          // this file, where it is with the mod on ...
    std::wstring off_path;         // ... and with it off
    int tries = 0;                 // times it was back and couldn't be turned off again
};

// Those files: the page adds them, the script tick looks after them.
struct OffFiles {
    std::mutex mutex;
    std::vector<OffFile> files;
};

// What the page works with: the keyboard's layouts, VODKA's controls, files.
struct Env {
    std::vector<HKL> layouts;
    std::vector<Control> controls;
    // The mod that has the game's keys in VODKA's place while it runs (3.9.0:
    // its modsettings.ini's menu_keys=), and its keys for the menus' buttons.
    // `controls` is empty then: VODKA makes nothing of the keys.
    std::string keys_by;
    std::vector<Control> menus;
    std::function<bool()> alt_gr;  // whether the right Alt is down (AltGr comes as Ctrl, then Alt)
    std::function<std::optional<std::string>(const std::wstring&)> read;
    std::function<bool(const std::wstring&, const std::string&, std::string*)> write;
    std::function<void(const std::string&)> log;
    // A folder's names (true: a folder), whether the game has a file loaded,
    // a file's version (its version resource), its size, its first bytes,
    // its last ones.
    std::function<std::vector<std::pair<std::wstring, bool>>(const std::wstring&)> list;
    std::function<bool(const std::wstring&)> loaded;
    std::function<std::string(const std::wstring&)> version;
    std::function<uint64_t(const std::wstring&)> size;
    std::function<std::string(const std::wstring&, DWORD)> head;
    std::function<std::string(const std::wstring&, DWORD)> tail;
    // Moves a mod's file or folder (turning it on or off); false: `error` says why.
    std::function<bool(const std::wstring&, const std::wstring&, std::string*)> move;
    // Copies of settings files as they were before the page first changed
    // them while the game runs (Undo changes): their folder, and the files
    // copied (lower case).
    std::wstring backups;
    std::shared_ptr<std::vector<std::wstring>> backed_up = std::make_shared<std::vector<std::wstring>>();
    // The mods the page turned on or off while the game runs: their own
    // files, where they are with the mod on (lower case).
    std::shared_ptr<std::vector<std::wstring>> turned = std::make_shared<std::vector<std::wstring>>();
    // The other files of the mods it turned off (3.5.3), for keep_off.
    std::shared_ptr<OffFiles> off = std::make_shared<OffFiles>();
    // VISE's events: one sent to the scripts (name, JSON payload; they get it
    // once the game goes on), and Street Scene's rep and next tier as its race
    // script last sent them (empty: not yet).
    std::function<void(const std::string&, const std::string&)> emit;
    std::function<std::pair<std::string, std::string>()> street_rep;
    // Opens a web page in the browser ("https://github.com/..."); false: it couldn't.
    std::function<bool(const std::string&)> open_link;
    // Starts the game again: it closes, and starts once it has ended. False:
    // `error` says why not (the game goes on).
    std::function<bool(std::string*)> restart;
    // VISE's own keys (vise_own_keys) as its settings were when the page
    // opened: no mod can have them (3.5.2). Empty: none known (the tests).
    std::vector<std::pair<uint32_t, std::string>> vise_keys;
};

// VISE's own keys that no mod can have (3.5.2), with what each does, as VISE
// 0.9.7 reads its settings (its menu's as 0.9.1 did):
//  - its menu (`menu`: vise-menu.asi is there, turned on) opens with the key
//    vise-menu-settings.json's toggle_vk names, if VISE allows that one
//    (Insert, F4, F5, F8, F9 or Home), else with Insert; with Insert also F4,
//    unless Kerosene.asi is beside it (`kerosene`); with F4 also Insert;
//  - ViceHook (`hook`: ViceHook.dll is beside vodka.exe) reloads its mods
//    with [keys] reload_key in ViceHook.ini, a number as GetPrivateProfileIntW
//    reads it (0x: hex): Insert when it names none, a key ViceHook can't
//    take, or ~; 0 there: no key.
std::vector<std::pair<uint32_t, std::string>> vise_own_keys(const std::optional<std::string>& menu_settings,
                                                            bool kerosene, bool menu,
                                                            const std::optional<std::string>& hook_ini, bool hook)
{
    std::vector<std::pair<uint32_t, std::string>> keys;
    const auto add = [&keys](uint32_t vk, const char* what) {
        if (!vk)
            return;
        for (const auto& k : keys) {
            if (k.first == vk)
                return;
        }
        keys.emplace_back(vk, what);
    };
    if (menu) {
        uint32_t toggle = 0;
        const std::string text = menu_settings ? *menu_settings : std::string{};
        const auto at = text.find("\"toggle_vk\"");
        const auto colon = at == std::string::npos ? std::string::npos : text.find(':', at);
        if (colon != std::string::npos) {
            std::size_t i = colon + 1;
            while (i < text.size() && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n'))
                ++i;
            uint32_t n = 0;
            std::size_t digits = 0;
            for (; i < text.size() && text[i] >= '0' && text[i] <= '9' && digits < 4; ++i, ++digits)
                n = n * 10 + static_cast<uint32_t>(text[i] - '0');
            if (digits && (n == VK_INSERT || n == VK_F4 || n == VK_F5 || n == VK_F8 || n == VK_F9 || n == VK_HOME))
                toggle = n;
        }
        const uint32_t vk = toggle ? toggle : VK_INSERT;
        add(vk, "opens VISE's menu");
        if (vk == VK_INSERT && !kerosene)
            add(VK_F4, "opens VISE's menu");
        if (vk == VK_F4)
            add(VK_INSERT, "opens VISE's menu");
    }
    if (hook) {
        int reload = VK_INSERT;
        if (hook_ini) {
            for (const auto& [key, value] : read_pairs(*hook_ini)) {
                if (key != L"reload_key" || value.empty())
                    continue;
                const bool hex = value.size() > 1 && value[0] == L'0' && (value[1] == L'x' || value[1] == L'X');
                reload = static_cast<int>(std::wcstol(value.c_str(), nullptr, hex ? 16 : 10));
                break;
            }
            // ViceHook's valid_hook_key (no mouse buttons, no pad keys 0xC3 to 0xDA), and not ~.
            const bool valid = reload == 0 || reload == VK_CANCEL ||
                               (reload > VK_XBUTTON2 && reload < 255 && (reload < 0xC3 || reload > 0xDA));
            if (!valid || reload == VK_OEM_3)
                reload = VK_INSERT;
        }
        add(static_cast<uint32_t>(reload), "reloads ViceHook");
    }
    return keys;
}

// vise_own_keys for the game: `runner` is vodka.exe's folder (ViceHook.dll,
// ViceHook.ini), `plugins` VISE's plugins folder (vise-menu.asi, its settings).
std::vector<std::pair<uint32_t, std::string>> vise_own_keys_in(const std::wstring& runner, const std::wstring& plugins)
{
    const bool menu = !plugins.empty() && path_exists(plugins + L"\\vise-menu.asi");
    const bool hook = !runner.empty() && path_exists(runner + L"\\ViceHook.dll");
    return vise_own_keys(menu ? read_file(plugins + L"\\vise-menu-settings.json") : std::nullopt,
                         menu && path_exists(plugins + L"\\Kerosene.asi"), menu,
                         hook ? read_file(runner + L"\\ViceHook.ini") : std::nullopt, hook);
}
