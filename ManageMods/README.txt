Manage Mods 3.5.3 - every installed mod in the pause menu, and Save & Quit
==========================================================================

What it does
------------
Adds a "Manage Mods" row to the game's pause menu, below Settings. The page
it opens has:

  - on the left, every mod that is installed: the ones turned on first, then
    the ones turned off, each group A to Z, with a pink line between them.
    Each mod has its version beside its name and a switch at the right end
    of its bar to turn it on or off. A mod turned on or off stays where it
    is while the page is up, and goes to its group the next time the page
    opens. A dot marks a mod with changes not saved yet;
  - on the right, about the mod highlighted: two tabs under its name, Info
    and Settings, the one shown white. Info: what it does, its version, who
    made it, what kind of mod it is, whether it runs, its settings file, the
    mods it needs, and its GitHub page. Settings: its settings, with Ok and
    Cancel (greyed out for a mod without settings);
  - under the list, the reminder that a game restart is required for
    enabled, disabled or edited mods to take effect.

The page looks like the game's own Settings: its purple backdrop with the
palm trees, and its highlight.

It also adds "Save & Quit" right below it, which saves the game and closes
it (see Save & Quit below).

Start Menu (1.2.0 and later) opens the same page from its own menu, before
the game loads, in the start menu's look (see "From the start menu").

A (Enter), a click on a mod or a click on its Settings tab shows its
settings in the panel, with Ok and Cancel buttons under them; a click on
the Info tab shows its info again (the changes kept, as Ok). Leaving the
page after changing something asks what to do with the changes: Ok, Save &
Restart or Cancel (see "Saving").

The page looks for the mods each time it opens:
  - VODKA's mods: the .dll and .asi files in the mods folder
    (%LOCALAPPDATA%\larp\mods, or LARP_MODS_DIR) and in the mods folder
    beside vodka.exe;
  - VISE's plugins: <VODKA>\target\release\plugins\*.asi (not VISE's own;
    ViceLiving's helper, ViceLivingLink.asi, is part of ViceLiving);
  - VISE's scripts: <VODKA>\target\release\scripts\*.luau (a script named
    after another, like street_scene_settings, is part of that one);
  - the ones turned off, as below.
A mod the game didn't load says "Not running"; for a plugin VISE refused,
the page says why, from VISE's log. Manage Mods itself isn't listed.

Turning a mod off and on
------------------------
Turning a mod off puts its files where the loaders don't look, and turning it
on puts them back:
  - a VODKA mod: X.dll is renamed X.dll.disabled (X.dll.off counts as off
    too);
  - a VISE plugin or script: it moves into a .disabled folder beside it
    (plugins\.disabled\, scripts\.disabled\);
  - a mod's phone apps (Phone Kit apps whose app.json names the mod's
    folder, in mods\ or plugins\, like ViceLiving's living-* apps) move
    into scripts\phone_kit\apps\.disabled\ with it.
All of a mod's files go together: ViceLiving's are its plugin, its helper
plugin and its phone's script.
A mod turned off still runs until the game restarts, and one turned on
starts when the game restarts; the page says so. VISE's scripts are the
exception: a script turned on starts once saved, when the game goes on. A
mod turned off that puts one of its files back while it still runs has it
turned off again. (ViceLiving does that once the game has loaded, and may say
on the screen that its phone apps were set up just now: it is off from the
next start all the same.) If a mod needs another one (ViceLiving before 1.16
needs Phone Kit), the page warns when that one is off.

Versions and pages
------------------
The version beside a mod's name is, in this order: the version= of its
modsettings.ini; the version in its file (Windows' file version); the
version of a release its file is known to match; a script's VERSION = "x"; a
version written right after the mod's name in its file; or the version its
own log names (for a mod that updates itself, the release it last downloaded
into its place, or the one its last update check found). A mod with none of
these shows no version. The GitHub page is the link= of its modsettings.ini,
or the page Manage Mods knows for that mod.
Y (F on the keyboard) or a click on the page opens it in your browser.

Using the page
--------------
Open the pause menu, go down to Manage Mods and select it.

On the list:
  Up and Down            move
  Enter or Shift (A)     the mod's settings
  Space or X (X)         turn the mod on or off
  Left / Right           turn it off / on
  F (Y)                  its GitHub page, in your browser
  Backspace or R (B)     leave: to the pause menu (asks first, if anything
                         was changed)
  Esc (Menu)             closes the page and the pause menu: the game goes on

In a mod's settings (its Settings tab):
  Up and Down            move (past the last setting: Ok and Cancel)
  Enter or Shift (A)     on a key: change it (then press the new key). On a
                         choice: the next one. On "Restore default keys" or
                         "Undo changes": do it. On Ok or Cancel: press it
  Left and Right         change a choice or a number
  Space or X (X)         give a modsettings.ini key its default (no key, for
                         one whose default= is empty)
  Backspace or R (B)     back to its info; with changes, the highlight goes
                         to Ok (keep them) and Cancel (drop them) first

These are VODKA's menu keys from its bindings.ini (A, B, X, Y, Menu and the
D-pad), so the page follows them if you change them there. A pad works too:
the D-pad or the left stick, A, B, X, Y and Menu (Start).

The hints at the bottom name the buttons of what you use: the pad's (A, B,
X, Y) while you use a pad, the keyboard's (Enter, Space, Backspace) while
you use the keyboard and the mouse. A button on the pad switches them to the
pad's; a key, a click or the mouse moving switches them to the keyboard's.
With the keyboard and the mouse the GitHub page is a click on its link, so
its button is named only on the pad (F still opens it).

The mouse: the highlight follows the pointer; a click on a mod or on its
Settings tab shows its settings, on the Info tab its info again, on a
switch turns the mod on or off, on the GitHub page opens it, on a button
presses it; a click on a setting picks it and changes it as A does. With a
mod's settings shown, a click on the mod list goes back to it (the changes
kept) and does what it does there. The right button is Back. The wheel
moves the list a row a notch (the mods, or a mod's settings), and a list
that doesn't all fit has a scrollbar at its right: drag it, or click the
rail to jump there.

Saving
------
Nothing is saved while the page is up. Leaving it with changes asks:
  Ok              saves them and goes back to the pause menu. They take
                  effect the next time the game starts
  Save & Restart  saves them and restarts the game now (anything the game
                  hasn't saved itself is lost)
  Cancel          drops them all and goes back to the pause menu
B (Backspace) on the question goes back to the page.

Saving a settings change writes only that setting's value in the mod's
settings file: the notes, spaces and order of the file stay as they were.
Esc (Menu) closes the pause menu without the question: the changes aren't
saved then, but the page keeps them and has them back the next time it
opens in the same game. They are gone once the game ends.

Before the page first changes a settings file while the game runs, it keeps
a copy of it in this folder's backups\ folder. "Undo changes", at the end of
a mod's settings, puts the file's settings back as they were before (saved
when you leave with Ok).

Save & Restart starts the game the way it was started: when AmericasLauncher
started it, through the launcher's own command (its output still goes to the
launcher's log). The restarted game isn't tied to the launcher's Launch log
input box. A small helper (Windows' rundll32 running this plugin) waits for
the game to end, up to a minute, then starts it; this folder's restart.log
says how it went.

Street Scene's settings are on the page too: its rep and next tier, Race
Spots, Rivals, Drivers Accept, Cops, Rubber Banding and Sounds, and how to
race. They used to be in its app on the phone, which its
street_scene_settings.luau script adds; with that script put aside (renamed,
so VISE doesn't run it), the app is gone from the phone. The page keeps the
settings where the app kept them,
<VODKA>\target\release\scripts\.data\street_scene_settings.json, and sends
them to Street Scene's race script once saved, which takes them when you're
back in the game. To have the phone app back, rename the script to
street_scene_settings.luau again: the page then leaves Street Scene's
settings to the app.

Call for a Race is a tile on the phone's home: Manage Mods adds it while
Street Scene's race script runs (and takes it away when the script is no
longer in the scripts folder). Tapping it calls the racers, as the row on
the page did before 3.3.0; the race script says when it can't (during a
mission, on foot, with the police after you).

VISE's menu (Insert) and VODKA's own settings (F10) stay as they are. While
VODKA's settings are open over the page, the page stays up around them,
darkened, and takes no keys, mouse or pad until they close. (With a VISE
older than 0.9 the page is hidden meanwhile.) Save & Quit's popup steps aside
for them.

A mod's settings
----------------
A mod's settings are the ones in its settings file, found by the mod's name:
<name>.ini beside it, or <name>.ini, config.ini or settings.ini in a folder
named after it beside it, in the mods folder, in VODKA's data folder or in
the larp folder. Achievements keeps its config.ini in the data folder the
launcher hands the game (%LOCALAPPDATA%\larp\data\achievements), and in
%LOCALAPPDATA%\larp\achievements when the game starts without one. The notes
above each setting in that file tell the page what the setting is:
  - a key (its name ends in _key or starts with key_): pick it, then press
    the new key;
  - one of a few values the notes name (on/off, low, medium or high,
    0 = this, 1 = that ...): Left and Right go through them;
  - 0 or 1: on or off;
  - a number, within the range the notes give ("0 to 100", "up to 2048"):
    Left and Right step it, in bigger steps when held;
  - anything else (a folder, a list of codes, button names) is shown, not
    changed: change it in the file.
The notes of the highlighted setting are shown under the settings, and a
[section] of the file is a heading. A mod with no settings file says so.

Keys
----
While the page waits for a key ("Press a key"), it takes the next key you
press on the keyboard; Backspace (or B on a pad) cancels. It refuses these,
and says why:
  - F5 to F10 (VODKA's own keys), Insert and F4 (VISE's menu), Scroll Lock
    (ViceHook's reload), and Å and ´ on a Nordic keyboard (VODKA's aim
    sensitivity); also a key VISE's menu or ViceHook's reload is set to
    instead (in vise-menu-settings.json or ViceHook.ini), Home say;
  - keys a settings file has no name for: Enter, Tab, Shift and so on (the
    arrows and Space have names: Left, Right, Up, Down and Space);
  - keys the mod says it can't use.
A key that another of the mod's keys has is swapped with it. A key the game
uses under VODKA (H for the headlights, say) is taken, and the page says the
game sees it too: VODKA reads the keyboard for the game, and no plugin can
keep a key from it. (Not for a key the mod marks alone=1, such as FramedVI's
window keys: where that key works, the mod holds the keys and the game gets
none.) The page also says when another mod turned on has the same key.

A key is written the way the mod's notes name keys: PageUp, Home, F11,
NumPad5, a letter, or a code like 0x4A when the notes only allow codes. When
the notes allow keys held together (Ctrl+Shift+A), hold Ctrl, Shift or Alt
with the key.

Adding a mod to the page
------------------------
Every mod is on the page, and a mod with a settings file found as above has
its settings there. A mod can say more with a modsettings.ini in its folder
in the mods folder (%LOCALAPPDATA%\larp\mods, or LARP_MODS_DIR), saved as
UTF-8:

  [mod]
  name=FramedVI
  version=2.0.1
  about=What the mod does, in a sentence or two.
  link=github.com/owner/repo  ; its page (url= and github= work too)
  file=FramedVI.ini           ; its settings file, beside this one (or a full path)
  live=1                      ; 1: the mod takes a changed key at once

  [key]                       ; one section per key, in the page's order
  id=gallery_key              ; the key's name in the settings file
  name=Wallpaper window       ; as the page shows it
  about=Where the key works and what it does.
  default=P                   ; empty: no key by default
  refuse=F1, F2               ; keys it can't use (optional)

The page writes these keys as id=key lines in the settings file: a key's
line is changed where it is; a key with no line yet gets one at the end. A
key is written as a letter, a digit, Num0-Num9, F1-F24, Delete, Home, End,
PageUp, PageDown, or the character the key types without Shift (Ö, Ä, +,
-). The mod reads the file the same way: modsettings.hpp in the source is
the code both sides use. The folder is matched to the mod by name (letters
and digits, any case), or by the name in modsettings.ini.

From the start menu
-------------------
Start Menu's "Manage Mods" row (Start Menu 1.2.0 and later) opens this page
in the start menu, before the game has loaded: the same list, info and
settings, drawn over Start Menu's sunset with its plum highlight. Plum
boxes with a coral line along their tops sit behind the list, the info
panel and the notes below them; the title stands on its own. The key hints
are small boxed keys at the bottom right, as on Start Menu's own pages.
Leaving it after changing something asks the same question: Ok saves the
changes and goes back to the start menu (they take effect the next time
the game starts), Save & Restart saves them and starts the game again at
once, so they take effect, and Cancel drops them. Start Menu finds the page
among the game's modules: Manage Mods has to be in plugins\, where VISE
loads it before the start menu shows.

For mod makers, what ManageMods.asi exports for it (C functions, API 1):
  int32_t ManageModsStartApi()      answers 1
  void*   ManageModsStartOpen(int32_t flags, void* menu_window)
                                    opens the page: flags 0 the start
                                    menu's look over the picture handed to
                                    Draw, 1 the game's look over its own
                                    backdrop; 2 added: no key hints (3.5.0);
                                    null if it couldn't open
  int32_t ManageModsStartInput(void* page, int32_t kind, int32_t a,
                               int32_t b, int32_t c)
                                    kind 1 key down, 2 key up, 3 mouse
                                    move, 4 button down, 5 button up,
                                    6 wheel, 7 the pad; not 0: draw again
  int32_t ManageModsStartDraw(void* page, uint8_t* bgra, int32_t w,
                              int32_t h, int32_t stride)
                                    draws the page into a BGRA picture,
                                    top down; 0: drawn
  int32_t ManageModsStartState(void* page)
                                    0 open, 1 closed, 2 Save & Restart
                                    (saved: the caller closes the game)
  void    ManageModsStartClose(void* page)
                                    lets it go; changes not saved are
                                    dropped, as Cancel drops them
The source (manage_mods.cpp, near "the page opened from the start menu")
says what each input's a, b and c are.

Save & Quit
-----------
"Save & Quit" is the row right below Manage Mods. It saves the game where
you are, then closes it.

Select it and a popup asks first: Save & Quit or Cancel. Left and Right
choose, A (Enter) presses, B (Backspace) goes back; the mouse works too.
Save & Quit closes the pause menu (it presses VODKA's Menu key, Esc, for
you), asks the game for a save, waits until the new save is on disk and
then closes the game. A note at the top of the screen says "Saving the game"
meanwhile. It takes a few seconds.

When the game can't save, the popup says so instead, with why and what to
do:
  - the police are after you: "Lose the police and move to a peaceful area
    to be able to save";
  - you are in a fight: "Move to a peaceful area to be able to save";
  - a mission is on: "Finish or leave the mission to be able to save";
  - a cutscene is playing, the player is dead or being arrested, or the
    game is saving already.
Ok goes back to the pause menu. Quit anyway, beside it, closes the game
right away without saving: highlighted, it says "The game will not be
saved." Anything since your last save is lost.

It looks once more as the pause menu closes. If the game can't save then,
doesn't take the save, or the save doesn't reach the disk within 20 seconds
of play, a note says why and the game stays open. Pick Save & Quit again to
try again or to quit without saving: after a try that didn't save, its
popup has Quit anyway between Save & Quit and Cancel.

The save is the game's own autosave, the one it makes as you play, in the
game's saves folder: the game loads it as usual next time. Your own saves
are not touched.

If the pause menu doesn't close by itself (the game's window wasn't in
front, or VODKA has no key for Menu), the popup asks you to close it (Menu,
Esc), and the save starts once it is closed. B (Backspace) cancels until
then.

The idea of a quit row in the pause menu comes from NativeQuit by 0xAuro
(https://github.com/0xAuro/NativeQuit). No code was taken from it, and
NativeQuit quits without saving.

Files
-----
  <VODKA>\target\release\plugins\ManageMods.asi   the plugin (VISE loads it)
  this folder\ManageMods.asi      a spare copy of the plugin: if a launcher
                                  update removes the one in plugins\, copy
                                  this one back there
  this folder\backups\            the settings files as they were before
                                  the page first changed them (the latest
                                  game run's): what Undo changes puts back
  this folder\restart.log         what the last Save & Restarts did
  this folder\src\                its source: manage_mods.cpp and build.cmd
  this folder\src\test\           a stand-in VISE that checks when the rows
                                  are added, Street Scene's events, Save &
                                  Quit with a stand-in game, and a mod
                                  turned off in the start menu:
                                  build_row_test.cmd builds row_timing.exe;
                                  give it ManageMods.asi

build.cmd builds the plugin and a console test that also draws the page into
pictures (Visual Studio 2022 with C++): "manage_mods_test.exe <folder>
[ManageMods.asi] [background.jpg]" runs the tests and puts the pictures in
that folder, and "manage_mods_test.exe --real <VODKA>\target\release
[folder] [background.jpg]" prints what the page would show of the mods
installed (and draws it), changing nothing. background.jpg is Start Menu's
sunset, behind the start menu's pictures.
It needs vise.h and vise\game_ui.hpp (VISE 0.9's sdk\include) and
modsettings.hpp: it looks in the include folder beside it, then in
..\phone_wallpaper\include; for another folder, set
MODSETTINGS_INCLUDE=/I <that folder> first. modsettings.hpp is the same file
as in FramedVI's source.

<VODKA> is the launcher's VODKA folder,
%LOCALAPPDATA%\AmericasLauncher\sources\vodka. "This folder" is the one this
README is in: ManageMods in the mods folder. That is
<VODKA>\target\release\mods\ManageMods when AmericasLauncher starts the game
(it hands the game that mods folder), and %LOCALAPPDATA%\larp\mods\ManageMods
when the game starts without one. VISE loads plugins only from plugins\, so
the spare copy here does nothing until it is copied there.

Changes in 3.5.3
----------------
  - ViceLiving is one row: its helper plugin, ViceLivingLink.asi, had a row
    of its own. One switch turns all of ViceLiving's files on or off.
  - ViceLiving 1.16 and later has a phone of its own, so the page no longer
    says it needs Phone Kit.
  - The versions of ViceLiving 1.17, ViceUnbound 1.0.1 and VarIable Weather
    0.2.3. The release a mod's file is known to match now counts before what
    the mod's script says (the script of ViceLiving 1.17 says 1.16).
  - ViceLiving turned off in the start menu, and the game started without a
    restart, put its phone's two files back as the game loaded, and would
    have been half on the next time. Those are turned off again now.
  - A file that is there twice, the same one turned on and turned off, no
    longer keeps its mod from being turned off.

Changes in 3.5.2
----------------
  - F4 can't be a mod's key any more: VISE opens its menu with F4 as well
    as Insert (unless Kerosene is installed). The page also refuses the key
    VISE's menu or ViceHook's reload is set to in their settings, and says
    why.

Changes in 3.5.1
----------------
  - FramedVI, Phone Wallpaper's new name: the page knows it by its new
    file, FramedVI.asi, with its GitHub page (github.com/jazzuui/FramedVI),
    for when its folder has no modsettings.ini.

Changes in 3.5.0
----------------
  - The page in the start menu stands out from the sunset behind it: plum
    boxes with a coral line along their tops behind the list, the info
    panel and the notes, and the title on its own, without a box.
  - Its key hints look like Start Menu's own pages: small grey keys, each
    in a box, at the bottom right.
  - No counts any more, in either menu: the "1 / 13" under the mod list and
    the "1 / 10" beside Ok under a mod's settings are gone (the scrollbars
    show where you are).
  - ManageModsStartOpen's flag 2 opens the page without key hints.

Changes in 3.4.0
----------------
  - Start Menu 1.2.0's "Manage Mods" row opens this page in the start menu,
    before the game loads, in the start menu's look (see "From the start
    menu"). ManageMods.asi exports the functions Start Menu calls.
  - The console test draws the start menu's pictures too, over Start
    Menu's background.jpg when it is given.

Changes in 3.3.0
----------------
  - The page looks like the game's own Settings: its purple backdrop
    (brighter at the top right) with the palm trees at the bottom right,
    and its highlight, solid at the left and fading out to the right.
  - Info and Settings tabs under the mod's name in the info panel, as the
    game's Settings tabs look: Settings shows the mod's settings in the
    panel (they were in a window over the page), Info its info again. The
    Settings tab is greyed out for a mod without settings.
  - A mod turned on or off stays where it is while the page is up, and goes
    to its group (on, then off) the next time the page opens.
  - The hints name the buttons of what you use: the pad's while you use a
    pad, the keyboard's while you use the keyboard and the mouse. The
    GitHub button (Y) is named only on the pad. Save & Quit's popup too.
  - Street Scene's Call for a Race is a tile on the phone's home, no longer
    a row of its settings.
  - VODKA's settings (F10) opened over the page leave the page up around
    them, darkened (it used to be hidden until they closed).
  - Its folder (this README, the backups and restart.log) is ManageMods in
    the mods folder the launcher hands the game:
    <VODKA>\target\release\mods\ManageMods. It was
    %LOCALAPPDATA%\larp\mods\ManageMods while that was the mods folder.
  - Achievements' settings are found where Achievements reads them: in
    VODKA's data folder (larp\data\achievements). The page used to read
    larp\achievements, which Achievements doesn't use when started from the
    launcher, and found nothing once the mods folder was the one beside
    vodka.exe.

Changes in 3.2.1
----------------
  - A mod's phone apps are found by its folder in plugins\ too. VISE
    0.9.1 moves .asi mods from the mods folder into plugins\ with their
    folders (ViceLiving and its data), and apps that name only the new
    folder now still turn off and on with their mod.

Changes in 3.2.0
----------------
  - Save & Quit: a new pause menu row right below Manage Mods that saves
    the game where you are, then closes it. While the game can't save (the
    police after you, a fight, a mission, a cutscene...) a popup says so
    and what to do, such as "Move to a peaceful area to be able to save".
  - Quit anyway: where the game can't save, the popup also offers to quit
    without saving, and says the game will not be saved.

Changes in 3.1.2
----------------
  - A key whose modsettings.ini default= is empty (Phone Wallpaper 1.6.0's
    zoom keys) has no key by default: X (Default) on it takes its key away,
    as Restore default keys does. It used to say the key had no default.

Changes in 3.1.1
----------------
  - While VODKA's own settings (F10) are open, the page steps aside: they
    show over the pause menu and get the mouse, the keys and the pad. The
    page comes back as it was (a mod's settings window too) when they close.
  - Space can be a mod's key, as Phone Wallpaper 1.6.0's Set as wallpaper
    uses it. While the page waits for a key, Space is the key, not On/Off.

Changes in 3.1.0
----------------
  - The mouse's wheel moves the mod list, and the settings in a mod's window.
  - Both lists have a scrollbar at their right when they don't all fit: drag
    it, or click its rail to jump there.
  - The arrows can be a mod's keys (Left, Right, Up and Down), as Phone
    Wallpaper 1.6.0's window uses them. For a key a mod marks alone=1 the
    page doesn't say the game uses it too.
  - While VODKA's own settings (F10) are open, the page takes no keys, mouse
    or pad (VODKA 0.8's settings answer the mouse too): it says it waits, and
    goes on when they close.
  - A mod that updated itself shows the release it downloaded (vi_radio
    0.3.3), not the one its log last said was up to date.

Changes in 3.0.0
----------------
  - Each mod's version beside its name, and on the right what the mod is and
    its GitHub page instead of its settings.
  - A switch on each mod turns it on or off; mods turned on are listed first,
    then the ones turned off, each A to Z.
  - A mod's settings are in a window of their own, with Ok and Cancel.
  - Nothing is saved until you leave: Ok, Save & Restart or Cancel.
  - The mouse works on the page; Y (F) opens a mod's page.
  - Undo changes and Restore default keys act at one press (nothing is saved
    before you leave anyway).

Needs
-----
VISE 0.9.1 or later (pause menu rows for plugins and its overlay drawing).
VODKA itself is not changed. Tested with GTA VI 1.0.2.1 under VODKA 0.8.1
(the launcher's build) and VISE 0.9.1; the start menu page with Start Menu
1.2.0 and 1.3.0.

On VISE 0.9.0, picking a plugin's pause menu row opens the game's own
Settings page instead: VISE never calls the plugin (fixed in VISE 0.9.1).
There the Manage Mods and Save & Quit rows show but don't open their pages.

Logs
----
VISE's log, <VODKA>\target\release\vise.log: lines starting [ManageMods].
They say when the row joins the pause menu, when the page opens (with the
mods it found) and closes, what was saved or dropped on the way out, each
file moved, and what the page said. Lines starting [ManageMods] Save & Quit
say what it read of the game (wanted level, fights and so on, as it
changes), what was pressed (Quit anyway too), the save, and the close.

Removing it
-----------
Delete <VODKA>\target\release\plugins\ManageMods.asi (and this folder, if
you like). Both rows, Manage Mods and Save & Quit, go with it. The mods keep
the settings changed on the page: they are in the mods' own settings files.
A mod turned off stays off: turn it on first, or rename X.dll.disabled back
to X.dll (or move the file out of the .disabled folder).
