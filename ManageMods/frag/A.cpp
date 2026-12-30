// ManageMods.asi: the pause menu's "Manage Mods" page. A VISE native plugin
// for GTA VI (1.0.2.1) running under VODKA. (Mod Settings before 3.0.0.)
//
// Adds a "Manage Mods" row to the game's pause menu, below Settings (a VISE
// pause entry: VISE copies the Settings row for it). The row is added at the
// plugin's first script tick, once the game has loaded, not when VISE loads
// the plugin. While a plugin row is there, VISE (0.7.0 to 0.9.0 at least)
// also copies it into any list shaped like the pause list, and a list the game
// reads while it starts has that shape: the copy doubled the dark pill behind
// the app names on the phone's home screen. The game reads the pause list
// itself each time the pause menu opens, so a row added later is there all the
// same. Without a script tick the row is added at once. VISE 0.9.8 puts the
// rows of plugins on a page of its own, VISE Plugins, unless a row asks to be
// in the pause menu itself: this one and Quit do (3.7.1).
//
// The page (3.0.0), drawn on VISE's overlay over the pause menu:
//  - Every mod installed, on the left: the ones turned on first, then the ones
//    turned off, each group A to Z; its version beside its name, a switch at
//    the end of its bar. X (Space), left or right, or a click on the switch
//    turns it on or off, and it moves to its group.
//  - About the highlighted mod, on the right: what it is, its version, who
//    made it, what it is to VISE or VODKA, its settings, the mod it needs, its
//    GitHub page (Y, or a click, opens it in the browser).
//  - A (Enter), or a click on a mod, opens a window with its settings, read
//    from its own settings file: a key (pick it, press the new one), one of a
//    few values or a number (left and right), on or off. Ok keeps what was
//    changed there, Cancel drops it.
//  - Nothing is saved until the page is left: with changes, B (Backspace)
//    asks first: Ok (save them), Save & Restart (save them and start the game
//    again) or Cancel (drop them). The page says whether what was changed
//    needs the game restarted (3.7.2; before, it always said so): a plugin or
//    one of VODKA's mods turned on or off does, a mod that is only a script
//    doesn't (VISE starts and stops those while the game runs), and a setting
//    does when its mod reads it as the game starts, as the mod's notes say.
//  - The mouse: the highlight follows it, the left button presses what it
//    points at, the right one is B. The wheel moves the list in front a row a
//    notch, and a list that doesn't all fit has a scrollbar at its right to
//    drag (3.1.0). Nothing hands a plugin the wheel, so while the page is up a
//    hook on the game window's thread counts its turns (WH_GETMESSAGE; it
//    changes no message), removed once the page closes.
//  - VODKA's own settings (F10) answer the keys, the pad and, from VODKA 0.8
//    on, the mouse. While they are open VODKA keeps a window of the class
//    VodkaSettingsInput over the game's window (when another window
//    procedure, VISE's, sits on it), and the page takes no keys and no mouse
//    (3.1.0) and isn't drawn: VISE draws over VODKA's own pictures, so the
//    page would hide them (3.1.1). It comes back as it was once they close;
//    what is held as they close counts once let go.
// While the page is up the pause menu's own commands go to the page alone
// (VISE's on_command) and the game stays paused. The Menu button (Start; Esc
// under VODKA) is not one of those commands: the game closes its pause menu on
// it even with the page up, so it closes the page as well, and what was
// changed is kept, not saved, for the next time the page opens. The script
// tick watches the game's frame count while the page is up (it stands still
// in the pause menu) and closes the page if the game goes on behind it anyway.
//
// Turning a mod off moves its files where the game doesn't load them, as
// VODKA's and VISE's own launchers do: a VODKA mod's file gets ".disabled"
// after its name (Achievements.dll.disabled), a VISE plugin or script goes
// into the ".disabled" folder of its folder (plugins\.disabled\X.asi), the
// Phone Kit apps of a mod into Phone Kit's apps\.disabled. Turning it on moves
// them back. A file renamed ".off" counts as turned off too. A mod's helper
// plugin goes with it (3.5.3: ViceLiving's ViceLivingLink.asi). A mod turned
// off runs on until the game restarts: when it puts one of its files back
// meanwhile (ViceLiving does, once the game has loaded, after the start menu's
// page turned it off), the script tick turns that file off again.
//
// Save & Restart: once saved, rundll32 runs this plugin's RestartGameW, which
// waits (a minute at most) for the game to end and starts it again as it was
// started (AmericasLauncher's command, else the game's own command line), and
// the game's window is asked to close (VODKA ends the game then, its pending
// saves written).
//
// A/Enter on other screens. VISE remembers which of its pause rows has the
// focus and lets go of it only when the row loses it: when the game closes its
// pause menu with the row highlighted, the row keeps it, and VISE then gives
// the row each Accept that goes through the game's UI router, the phone's apps
// included (until the pause menu opens again). The script tick reads the frame
// count at every tick, and a pick while it moved within the last 0.3 s (the
// game runs: no pause menu) goes on to the game.
//
// Street Scene. Its settings were on the phone, in the app of its
// street_scene_settings.luau. With that script gone from the scripts folder
// they are on this page, kept where the script kept them (VISE's storage of
// it, scripts\.data\street_scene_settings.json), and they go to the race
// script, street_scene.luau, on its own events: street_race:settings when
// saved and whenever the race script asks (street_race:hello, as it loads),
// street_race:call when the phone's Call for a Race tile is tapped (a tile
// this plugin puts on the phone's home while the race script runs: 3.3.0;
// before, a row of its settings). Its rep is shown as the race script
// last sent it (street_race:rep). With street_scene_settings.luau still there,
// its app has the settings and the page leaves them be.
//
// Mods, looked for each time the page opens: VODKA's (the .dll and .asi files
// in the mods folder, LARP_MODS_DIR or %LOCALAPPDATA%\larp\mods, and in the
// mods folder beside vodka.exe), VISE's plugins (plugins\*.asi, not VISE's
// own) and VISE's scripts (scripts\*.luau), and the ones turned off. Whether
// the game has each loaded, and why VISE refused one (its log). A mod's
// version: its modsettings.ini, its file's version resource, the size of a
// release this page knows, its script's VERSION, or the version written after
// its name in its file or its log. A mod's settings: the keys its
// modsettings.ini lists (a folder of the mods folder named after it:
// modsettings.hpp), and every setting of its settings file, found by its name
// beside it, in a folder of its name, or in the larp folder. The notes above
// a setting say what it is: a key, one of a few values, a number and its
// range, on or off; anything else is shown, not changed. A change is written
// into that one line of the file (the rest of the file stays as it was, its
// spaces and comments too); a copy of the file from before the page first
// changed it is kept (Undo changes) under the mods folder's
// ManageMods\backups.
//
// Quit (3.2.0; named Save & Quit until 3.7.0): a second row, right below
// Manage Mods, that saves the game where the player is, then closes it. While
// the game can't save (the police after the player, a fight, a mission, a
// cutscene, the player dead or being arrested) it says so and why instead,
// with what to do: "Move to a peaceful area to be able to save". Its popup can
// close the game without saving too (3.6.0: always), and the autosaves the
// game made in that run are ignored then (3.7.0). The Quit part, before the
// plugin's own code, says how it goes.
//
// Keys: the ones modsettings.hpp lists (what a settings file can name, the
// arrows too since 3.1.0 and Space since 3.1.1), and for a mod not made for
// the page the names its file's notes use (PageUp, F11, NumPad5, 0x7A,
// Ctrl+Shift+A). Not VODKA's F5-F10 and [ ], VISE's Insert and F4 or
// ViceHook's Scroll Lock (3.5.2: nor the keys VISE's settings give its menu
// and ViceHook's reload), nor a key a settings file has no name for (Enter,
// Tab ...: VODKA's controller keys). A mod whose keys are the game's own
// controls takes any key (its modsettings.ini says keys=all; 3.9.0): these too,
// Esc, the mouse's buttons and its wheel.
// VODKA's key bindings (bindings.ini, beside the plugins folder) say which
// game control a key also is; the page says so when a key is set to one (not
// for a key its modsettings.ini marks alone=1: where it works the mod holds
// the keys and the game gets none), and names another mod with that key. Two
// keys of one mod are never one key: a key another of the mod's keys has is
// swapped with it (unless its modsettings.ini says keys_shared=1: then both
// have it, 3.8.0). A modsettings.ini key whose default= is empty has no key
// by default: Default (X) takes its key away (3.1.2).
//
// Input: the page reads the keyboard through VISE's key callback, and the
// mouse itself (the cursor VODKA shows on menus). A mod that has the game's keys
// in VODKA's place says so in its modsettings.ini (menu_keys=; 3.9.0): the page
// and Quit answer its keys for the menus then, and tell it when they are up (the
// window property ModPageOpen). No controller since 3.8.0:
// the page and Quit are for the keyboard and the mouse (3.7.2 and older read
// pads through XInput). The key that closes the page has to be let go before
// the pause menu takes commands again, so the same press does not go back in
// the pause menu as well.
//
// Build: build.cmd (MSVC, x64), with vise.h and modsettings.hpp.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objbase.h>
#include <psapi.h>
#include <shellapi.h>

#include <vise.h>
#include <vise/game_ui.hpp>
#include <modsettings.hpp>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <tuple>
#include <utility>
#include <vector>

namespace {

using namespace modsettings;

constexpr const char* kVersion = "3.10.0";
// What the menus call it (3.10.0: "Mods" there; the project, its files and the log say Manage Mods).
constexpr char kRowLabel[] = "Mods";
constexpr char kRowLabelBefore[] = "Manage Mods";   // up to 3.9.0, and where another plugin has a row "Mods"
constexpr char kTitle[] = "MODS";
constexpr wchar_t kOwnFolder[] = L"ManageMods";   // under the mods folder: backups, the restart's log
