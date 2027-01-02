Manage Mods 3.10.1 - every installed mod in the pause menu, and Quit
====================================================================

What it does
------------
Adds a "Mods" row to the game's pause menu, below Settings (it was called
Manage Mods there until 3.9.0). The page it opens has:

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
  - under the list, whether what you changed needs the game restarted (see
    "When a change counts").

The page looks like the game's own Settings: its purple backdrop with the
palm trees, and its highlight.

It also adds "Quit" right below it, which saves the game and closes it, or
closes it without saving (see Quit below).

A mod whose settings you want at hand, such as one for your keys, can have a
line of its own in the pause menu, above Mods (see "A mod's own line").

The pause menu's rows are words only then, as the start menu's: the icons beside
them are gone, those of the game's own rows too.

Start Menu (1.2.0 and later) opens the same page from its own menu, before
the game loads, in the start menu's look (see "From the start menu").

Enter, a click on a mod or a click on its Settings tab shows its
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
  - mods that run on their own, beside the game, and say so with a
    modsettings.ini in the mods folder (see "Adding a mod to the page"). Only
    their settings are here: they have no switch;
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
plugin and its phone's script. A mod can name its other files itself (parts=,
see "Adding a mod to the page"). When one of a mod's files is off and the mod
is on, or the other way round, the page says which one it is: turn the mod's
switch and back again, and all of its files go along.
A mod turned off still runs until the game restarts, and one turned on
starts when the game restarts; the page says so. A mod that is only a VISE
script is the exception: it starts or stops once saved, when the game goes
on. A mod turned off that puts one of its files back while it still runs has
it turned off again. (ViceLiving does that once the game has loaded, and may
say on the screen that its phone apps were set up just now: it is off from
the next start all the same.) If a mod needs another one (ViceLiving before
1.16 needs Phone Kit; a mod can say it itself with needs=), the page warns
when that one is off.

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
Open the pause menu, go down to Mods and select it.

On the list:
  Up and Down            move
  Enter or Shift         the mod's settings
  Space or X             turn the mod on or off
  Left / Right           turn it off / on
  F                      its GitHub page, in your browser
  Backspace or R         leave: to the pause menu (asks first, if anything
                         was changed)
  Esc                    closes the page and the pause menu: the game goes on

In a mod's settings (its Settings tab):
  Up and Down            move (past the last setting: Ok and Cancel)
  Enter or Shift         on a key: change it (then press the new key). On a
                         choice: the next one. On "Restore default keys" or
                         "Undo changes": do it. On Ok or Cancel: press it
  Left and Right         change a choice or a number
  Space or X             give a modsettings.ini key its default (no key, for
                         one whose default= is empty)
  Delete                 take a key away, for a mod whose modsettings.ini
                         says how its file has no key (keys=all, keys=codes)
  PgUp / PgDn            to the settings under the heading before or after
  (or Tab / Q)
  Backspace or R         back to its info; with changes, the highlight goes
                         to Ok (keep them) and Cancel (drop them) first

These are VODKA's menu keys from its bindings.ini (its lines A, B, X, Y, LB, RB,
Menu and the D-pad), so the page follows them if you change them there. While a mod
runs that has the game's keys in VODKA's place and says so (menu_keys=, see
"Adding a mod to the page"), they are the keys that mod has for the menus. The
hints at the bottom name the keys. The page and Quit are for the keyboard and
the mouse: a controller does nothing in them (up to 3.7.2 it did).

The mouse: the highlight follows the pointer; a click on a mod or on its
Settings tab shows its settings, on the Info tab its info again, on a
switch turns the mod on or off, on the GitHub page opens it, on a button
presses it; a click on a setting picks it and changes it as Enter does. With a
mod's settings shown, a click on the mod list goes back to it (the changes
kept) and does what it does there. The right button is Back. The wheel
moves the list a row a notch (the mods, or a mod's settings; three rows in a
very long one), and a list that doesn't all fit has a scrollbar at its right:
drag it, or click the rail to jump there.

A mod's own line
----------------
A mod can ask for a line of its own in the pause menu (pause_menu=, see "Adding
a mod to the page"). While that mod runs, the line stands above Mods, and picking
it opens that mod's settings by themselves:
  - its headings are tabs along the top, as in the game's own Settings. The keys
    beside them go from tab to tab (PgUp and PgDn do too), and so does a click;
  - the list has the settings of one tab, and beside it stands what the one
    highlighted does, and its default;
  - changes are saved by themselves, a moment after the last one. There is no Ok
    and no question at the end. "Restore default keys" and "Undo changes" want a
    second press instead;
  - Back goes straight to the pause menu, onto that line. Esc closes the pause
    menu too.
The same settings are on Mods' page as well, with Ok and Cancel as ever. There is
room for one such line: when two mods ask, the first by name has it. And VISE has
room for four rows of all mods together: when it gets tight, the line goes before
Mods and Quit do.

Saving
------
Nothing is saved while Mods' page is up. Leaving it with changes asks:
  Ok              saves them and goes back to the pause menu
  Save & Restart  saves them and restarts the game now (anything the game
                  hasn't saved itself is lost)
  Cancel          drops them all and goes back to the pause menu
Backspace on the question goes back to the page. The question says
whether the changes need the game restarted (see "When a change counts").

Saving a settings change writes only that setting's value in the mod's
settings file: the notes, spaces and order of the file stay as they were. When
something else wrote the file while the page was open, its changes stay too.
Esc closes the pause menu without the question: the changes aren't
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
darkened, and takes no keys and no mouse until they close. (With a VISE
older than 0.9 the page is hidden meanwhile.) Quit's popup steps aside for
them.

When a change counts
--------------------
The page asks for a game restart only when a change needs one, and says which
mods it is for when the other changes don't. It goes by this:
  - a plugin or a VODKA mod turned on or off: after a restart. Not when you
    put it back to how the running game has it;
  - a mod that is only a VISE script turned on or off: once you're back in
    the game. VISE starts and stops scripts while the game runs;
  - a setting: as the notes in the mod's settings file say. "Read again
    whenever it changes", "no restart needed" or "a change counts as soon as
    the file is saved": once you're back in the game. "Restart the game after
    changing this" or "read at game start": after a restart, unless you put
    the setting back to what the game started with. A setting's own notes
    come first, then its [section]'s, then the ones at the top of the file;
  - a key from a modsettings.ini: as its live= says;
  - Street Scene's settings: once you're back in the game. Achievements':
    after a restart (it reads its file only as it starts);
  - the settings of a mod that runs on its own: the next time that one starts.
When a mod's notes don't say, the page says that a restart may be required.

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
    the new key. A file that names its keys by their number codes
    (key_open=66 is B) is read and written that way;
  - one of a few values the notes name (on/off, low, medium or high,
    0 = this, 1 = that ...): Left and Right go through them;
  - 0 or 1: on or off;
  - a number, within the range the notes give ("0 to 100", "up to 2048"):
    Left and Right step it, in bigger steps when held;
  - anything else (a folder, a list of codes, button names) is shown, not
    changed: change it in the file;
  - a line whose notes start with "Not a setting" isn't shown: the mod keeps
    it for itself.
The notes of the highlighted setting are shown under the settings, and a
[section] of the file is a heading. A mod with no settings file says so.

Keys
----
While the page waits for a key ("Press a key"), it takes the next key you
press on the keyboard; Backspace cancels. It refuses these,
and says why:
  - F5 to F10 (VODKA's own keys), Insert and F4 (VISE's menu), Scroll Lock
    (ViceHook's reload), and Å and ´ on a Nordic keyboard (VODKA's aim
    sensitivity); also a key VISE's menu or ViceHook's reload is set to
    instead (in vise-menu-settings.json or ViceHook.ini), Home say;
  - keys a settings file has no name for: Enter, Tab, Shift and so on (the
    arrows and Space have names: Left, Right, Up, Down and Space);
  - keys the mod says it can't use.
A key that another of the mod's keys has is swapped with it; where the mod
lets one key do several things, it does both, and the page says so. A key the
game uses under VODKA (H for the headlights, say) is taken, and the page says
the game sees it too: VODKA reads the keyboard for the game, and no plugin can
keep a key from it. (Not for a key the mod marks alone=1, such as FramedVI's
window keys: where that key works, the mod holds the keys and the game gets
none.) The page also says when another mod turned on has the same key.

A mod whose keys are the game's own controls takes any key: Tab, Enter, Shift
or Ctrl by itself, F5 to F10, Å and ´, the mouse's buttons and the wheel too.
Press it, click it or turn the wheel. Esc keeps the key there was; to pick Esc
itself, hold it a moment. (Without that mod running, Backspace keeps the key
there was, and Esc closes the page as ever.) The page says when VODKA or VISE
uses a key as well.

A key is written the way the mod's notes name keys: PageUp, Home, F11,
NumPad5, a letter, or a code like 0x4A when the notes only allow codes. When
the notes allow keys held together (Ctrl+Shift+A), hold Ctrl, Shift or Alt
with the key: the page says so while it waits for one.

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
  ; its page (url= and github= work too)
  link=github.com/owner/repo
  ; its settings file, beside this one (or a full path)
  file=FramedVI.ini
  ; 1: the mod takes a changed key at once, 0: as the game starts
  live=1
  ; optional: its other files (plugins, scripts), so that they are one mod
  ; with one switch. (A file that two mods name stays a mod of its own.)
  parts=Helper.asi, guide.luau
  ; optional: the mod it needs
  needs=ViceUnbound
  ; only for a mod that runs on its own, beside the game: the file that starts
  ; it (a full path). It has no switch then, and its version is that file's
  ; when there is no version= above
  program=D:\Somewhere\Its launcher.exe
  ; only when its settings file names keys by number codes (66 is B). Where
  ; keys held together are one number there, also what Ctrl, Shift and Alt add
  ; to it (322 is Ctrl+B then): keys=codes, Ctrl 256, Shift 512, Alt 1024
  keys=codes
  ; optional: what none of its keys can be, and the ones (by id) that can't be
  ; left without a key
  keys_refused=Delete, Ctrl+Z
  keys_needed=open_key
  ; optional, 1: one key may do several of its things at once, so the page
  ; doesn't swap a key that another one has
  keys_shared=1
  ; in place of keys=codes, for a mod whose keys are the game's own controls:
  ; any key can be picked, each has one word (see below), "none" is no key
  ;   keys=all
  ; for a mod that has the game's keys in VODKA's place: its settings (by id)
  ; that work the menus, by the buttons bindings.ini names. The page and Quit
  ; answer those keys while the mod runs. And the switch (1, on, yes or true)
  ; that makes Esc go back
  menu_keys=A confirm confirm_2, B back, X option, Y extra, LB tab_before, RB tab_after, Menu pause
  esc_back=esc_goes_back
  ; optional: a line of its own in the pause menu, which opens its settings by
  ; themselves (see "A mod's own line"): what the line says, 24 characters at
  ; most, not Mods or Quit. Its settings file's [sections] are the tabs
  pause_menu=Keybinds

  ; one section per key, in the page's order
  [key]
  ; the key's name in the settings file
  id=gallery_key
  ; as the page shows it
  name=Wallpaper window
  about=Where the key works and what it does.
  ; empty: no key by default. With keys=codes a name (Shift, Tab too) or a
  ; code of two digits or more (09 is Tab, 48 the key 0); 0 is no key
  default=P
  ; optional: keys it can't use (each for itself: Ctrl+F1 isn't F1)
  refuse=F1, F2
  ; optional, 1: where the key works, the game gets no keys
  alone=1

Notes stand on lines of their own, as here: nothing may follow a value. The
keys come first on the page; one whose line in the settings file is under a
[section] stands in that section, and one without a line after it. A setting
named key_... or ..._key is taken for a key: give no other setting such a name.

The page writes these keys as id=key lines in the settings file: a key's
line is changed where it is; a key with no line yet gets one at the end. A
key is written as a letter, a digit, Num0-Num9, F1-F24, Delete, Home, End,
PageUp, PageDown, or the character the key types without Shift (Ö, Ä, +,
-). The mod reads the file the same way: modsettings.hpp in the source is
the code both sides use. The folder is matched to the mod by name (letters
and digits, any case), or by the name in modsettings.ini.

With keys=all the words are: Mouse1 (left) to Mouse5, WheelUp, WheelDown, A to
Z, 0 to 9, Num0 to Num9, F1 to F24, NumMul, NumAdd, NumSub, NumDecimal, NumDiv,
Backspace, Tab, Enter, Pause, CapsLock, Esc, Space, PageUp, PageDown, End, Home,
Left, Up, Right, Down, Insert, Delete, Shift, Ctrl, Alt (LShift, RShift, LCtrl,
RCtrl, LAlt and RAlt are read as well), and by where they are on an American
keyboard: Semicolon, Equals, Comma, Minus, Period, Slash, Grave, LBracket,
Backslash, RBracket, Quote; Less is the key left of Z on others.

A mod that has the game's keys can see when this page is up: the game's window
then has the window property ModPageOpen (GetPropW). 1: the page or Quit's popup
is up, and has the mouse. 2: the page waits for a new key: give the game nothing
at all, or its pause menu closes on the pause key. No property: neither is up.

From the start menu
-------------------
Start Menu's "Mods" row (called Manage Mods before Start Menu 1.8.0) opens this
page in the start menu, before the game has loaded: the same list, info and
settings, drawn over Start Menu's sunset with its plum highlight. Plum
boxes with a coral line along their tops sit behind the list, the info
panel and the notes below them; the title stands on its own. The key hints
are small boxed keys at the bottom right, as on Start Menu's own pages.
Leaving it after changing something asks the same question: Ok saves the
changes and goes back to the start menu, Save & Restart saves them and
starts the game again at once, and Cancel drops them. What needs no restart
takes effect when the game has loaded. Start Menu finds the page among the
game's modules: Manage Mods has to be in plugins\, where VISE loads it
before the start menu shows.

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
                                    6 wheel (7, a controller, does nothing
                                    since 3.8.0), 8 the menu's window lost
                                    the keyboard (3.9.0); not 0: draw again
  int32_t ManageModsStartButtons()  since 3.9.0: how many mouse buttons kind
                                    4 takes: 5 (without it: left and right)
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

Quit
----
"Quit" is the row right below Mods (named Save & Quit until 3.7.0).
It closes the game: after saving it where you are, or without saving.

Select it and a popup asks first: Save & Quit, Quit without saving or
Cancel. Left and Right choose, Enter presses, Backspace goes back;
the mouse works too.
  - Save & Quit closes the pause menu (it presses VODKA's Menu key, Esc, for
    you), asks the game for a save, waits until the new save is on disk and
    then closes the game. A note at the top of the screen says "Saving the
    game" meanwhile. It takes a few seconds. With no key for Menu that it could
    press (a mod has it on the mouse, say), a note asks you to close the pause
    menu.
  - Quit without saving closes the game right away. The autosaves the game
    made since you started it are ignored: next time you go on from the save
    there was before them, or from one you have saved yourself since. The
    popup says which one that is.

When the game can't save, the popup says so instead, with why and what to
do:
  - the police are after you: "Lose the police and move to a peaceful area
    to be able to save";
  - you are in a fight: "Move to a peaceful area to be able to save";
  - a mission is on: "Finish or leave the mission to be able to save";
  - a cutscene is playing, the player is dead or being arrested, or the
    game is saving already.
Ok goes back to the pause menu. Quit anyway, beside it, closes the game
right away and keeps the last autosave: next time you go on from that one.
Once the game has autosaved, Quit without saving is there too.

It looks once more as the pause menu closes. If the game can't save then,
doesn't take the save, or the save doesn't reach the disk within 20 seconds
of play, a note says why and the game stays open. Pick Quit again to try
again or to quit without saving: its popup then says that the last try
didn't save, and why. Once the game has autosaved, Quit anyway is there too.

The save is the game's own autosave, the one it makes as you play, in the
game's saves folder: the game loads it as usual next time. Your own saves
are not touched.

The ignored autosaves aren't deleted at once. The last 5 are kept in
<data>\7952987A\ManageMods\ignored autosaves, each in a folder named by when
it was saved and its mission. <data> is VODKA's data folder:
%LOCALAPPDATA%\larp\data, or the data folder beside vodka.exe when there is
one. To go on from one of them after all, close the game, then:
  1. open <data>\7952987A\saves\0009000000000001 and the folder in it;
  2. move the folder there whose name starts with SARC0015 somewhere else;
  3. copy the SARC0015 folder of the one you want in its place.
Good to know:
  - Only the autosave goes back, and Start Menu's story % with it. What other
    mods keep in files of their own doesn't.
  - If the save from before can't be put back as you quit (the disk is full,
    say), the popup says so and the next start tries again, before the game
    reads its saves. An autosave the game still makes as it closes is ignored
    then too. If that fails as well, the save from before is kept in
    <data>\7952987A\ManageMods\not put back: put it back by hand, in the same
    way as an ignored one.
  - When it can't be told which autosave was there before (the saves couldn't
    be read as the game started), none is ignored: the popup then says that
    you go back to the last autosave.

If the pause menu doesn't close by itself (the game's window wasn't in
front, or VODKA has no key for Menu), the popup asks you to close it (Esc),
and the save starts once it is closed. Backspace cancels until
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
  <data>\7952987A\ManageMods\     a copy of the autosave there was when the
                                  game started, the last 5 ignored ones and
                                  any that couldn't be put back (see Quit);
                                  <data> is VODKA's data folder
  this folder\src\                its source: manage_mods.cpp and build.cmd
  this folder\src\test\           a stand-in VISE that checks when the rows
                                  are added, Street Scene's events, Quit
                                  with a stand-in game and made-up saves,
                                  and a mod turned off in the start menu:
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

Changes in 3.10.1
-----------------
  - The palm trees behind the page are drawn cleanly: the scraps around them and
    the leaf that was cut off are gone. Everything else is as in 3.10.0.

Changes in 3.10.0
-----------------
  - The pause menu's row and its page are called Mods. The mod itself, its files
    and its log are still Manage Mods.
  - The pause menu's rows are words only, as the start menu's: no icons beside
    them any more, the game's own rows too.
  - A mod's own line (pause_menu=): one mod that runs can have a line of its own in
    the pause menu, above Mods, which opens its settings by themselves: headings
    as tabs, changes saved by themselves, Back straight to the pause menu.
  - Quit's popup and the question on the way out of Mods are much smaller, and say
    in one line what the highlighted button does.
  - With a mod that has the game's keys (menu_keys=), Mods names the same key for
    Back as the pause menu's own hint.
  - The game's keys for the tab before and after (LB and RB in bindings.ini: Tab
    and Q) go from heading to heading in a mod's settings, as PgUp and PgDn do. A
    mod with the game's keys can name its own for that (LB and RB in menu_keys=).

Changes in 3.9.0
----------------
  - A mod whose keys are the game's own controls can have them all here
    (keys=all): any key of the keyboard can be picked, the mouse's buttons and
    its wheel too. Esc keeps the key there was, held it is the key.
  - Delete takes a key away, where a mod's settings file has a word for that.
  - PgUp and PgDn go from heading to heading in a mod's settings, and the wheel
    goes three rows a notch in a very long list.
  - A mod that has the game's keys in VODKA's place can say which of its keys
    work the menus (menu_keys=): the page and Quit answer them, and tell the mod
    when they are up, so that the pause menu behind them stays as it is.

Changes in 3.8.0
----------------
  - A mod that runs on its own, beside the game, can have a page here for its
    settings, which can lie in its own folder. It has no switch, and a change
    counts the next time it starts.
  - A mod of several files can name them (parts=): one row, one switch. It can
    also name the mod it needs (needs=).
  - Keys written as number codes in a settings file (66 for B) are shown by
    their names, and written as numbers again; also keys held together that
    are one number there (322 for Ctrl+B).
  - A key from a modsettings.ini stands in its own [section] when the settings
    file has it in one, and a mod can keep lines of its settings file off the
    page.
  - Choices after a colon ("How the day goes: 1 = ..., 2 = ...") are all there:
    the first one was missing.
  - No controller any more: the page and Quit are for the keyboard and the
    mouse.

Changes in 3.7.2
----------------
  - The page asks for a game restart only when a change needs one, under the
    list and when you leave. Before, it always did, also for settings a mod
    takes while the game runs (ModMee's, FramedVI's keys and lock screen) and
    for mods that are only a script. See "When a change counts".
  - A mod switched back to how the running game has it, or a setting put back
    to what the game started with, needs no restart either.

Changes in 3.7.1
----------------
  - VISE 0.9.8 moves the pause menu rows of mods to a page of its own, VISE
    Plugins. Manage Mods and Quit stay in the pause menu itself.

Changes in 3.7.0
----------------
  - Quit without saving ignores the autosaves the game made since you
    started it: next time you go on from the save there was before them. The
    popup says which one that is. The last 5 ignored ones are kept (see
    Quit).
  - Quit anyway, where the game can't save, keeps the last autosave. Quit
    without saving is beside it once the game has autosaved.
  - The pause menu's row is named Quit. It was Save & Quit.
  - The saves are found in a data folder beside vodka.exe too.

Changes in 3.6.0
----------------
  - Quit without saving: Save & Quit's popup always has it, between Save &
    Quit and Cancel. It closes the game right away, and says first that the
    game will not be saved. Until now the popup offered to quit without
    saving only when the game couldn't save, or after a try that didn't
    save.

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
(the launcher's build) and VISE 0.9.1 and 0.9.7; the start menu page with
Start Menu 1.2.0 and 1.3.0. With VISE 0.9.8 only the two pause menu rows were
tested, outside the game. 3.8.0 to 3.10.0: under Vodka Continued 1.1.3 with VISE
1.2.2; 3.10.1: under 1.1.5 with VISE 1.2.6. The rows without icons need this
version of the game and a VISE that lets plugins into the game's code (0.9.0
on); otherwise they keep their icons, and VISE's log says why.

On VISE 0.9.0, picking a plugin's pause menu row opens the game's own
Settings page instead: VISE never calls the plugin (fixed in VISE 0.9.1).
There the Mods and Quit rows show but don't open their pages.

Logs
----
VISE's log, <VODKA>\target\release\vise.log: lines starting [ManageMods].
They say when the row joins the pause menu, when the page opens (with the
mods it found) and closes, what was saved or dropped on the way out, each
file moved, and what the page said. Lines starting [ManageMods] Quit or
[ManageMods] Save & Quit say what it read of the game (wanted level, fights
and so on, as it changes), what was pressed, the save, the autosaves ignored,
and the close.

Removing it
-----------
Delete <VODKA>\target\release\plugins\ManageMods.asi (and, if you like,
this folder and <data>\7952987A\ManageMods, which has the ignored
autosaves). The rows, Mods, Quit and a mod's own line, go with it. The mods
keep the settings changed on the page: they are in the mods' own settings files.
A mod turned off stays off: turn it on first, or rename X.dll.disabled back
to X.dll (or move the file out of the .disabled folder).
