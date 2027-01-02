# Game Menus

Two mods for GTA VI (Xbox build 1.0.2.1, played on PC through Vodka Continued) that change the game's menus:

- **[Start Menu](#start-menu)** puts a menu in place of the game's start screen: Start game, Saves, Settings, Mods and Quit, under the game's logo. Its Saves page keeps playthroughs, each a story of its own with its own saves and story %.
- **[Manage Mods](#manage-mods)** adds **Mods** to the pause menu, a page that lists every installed mod, turns mods on or off and changes their settings. It also adds **Quit**, which saves the game and closes it, or closes it without saving.

Each one works without the other. With both, Start Menu's Mods row opens Manage Mods' page before the game loads.

> [!WARNING]
> They have been tested with one set of mods, with the keyboard and the mouse. A controller does nothing in these menus. They may not work with other mods, other versions of the port or VISE, or other keyboards. If something goes wrong, take them out again: [Start Menu](#removing-start-menu), [Manage Mods](#removing-manage-mods).

![Start Menu: Start game, Saves, Settings, Mods and Quit under the game's logo, on a darkened sunset](docs/start-menu.jpg)

**Download: [Start Menu 1.8.0](https://github.com/jazzuui/Game-Menus/releases/tag/start-menu-v1.8.0) · [Manage Mods 3.10.1](https://github.com/jazzuui/Game-Menus/releases/tag/manage-mods-v3.10.1)**

**Fluxer server:** [midnightswan.dev/fluxer](https://midnightswan.dev/fluxer), for questions, ideas and news.

## What you need

- A legal copy of the game's files: GTA VI for Xbox, build 1.0.2.1.
- Vodka Continued, which plays the game on PC. These versions were tested with 1.1.5. From 1.1.4 on it has two renderers: choose Legacy. The mods haven't been tried with the Native one.
- For Manage Mods, and for Start Menu's story %: VISE in the port's folder (`vise_core.dll` and a `plugins` folder beside `vodka-continued.exe`). Tested with VISE 1.2.6. Start Menu itself doesn't need VISE.

The versions before these (up to Start Menu 1.4.0 and Manage Mods 3.5.3) were tested with VODKA 0.8.1 and VISE 0.9.1.

**No game files are shared in any of my mods.**

> [!IMPORTANT]
> Below, `<port>` is the folder with `vodka-continued.exe`. With the Americas Launcher that is
>
> ```
> %LOCALAPPDATA%\vodka-continued
> ```
>
> (paste it into File Explorer's address bar). Mods go into the `mods` folder there, VISE's plugins into the `plugins` folder.

## Start Menu

From the moment the game's window appears, Start Menu covers the game's start screen (the navy screen with ACCOUNT PICKER and PLAYER at the bottom right) with a menu at the left, on a darkened sunset picture, under the game's logo.

| Row | What it does |
| --- | --- |
| **Start game** | Starts the game. Once the game's start screen is up and the port's shaders are ready, Start Menu presses A for it, shows "Loading" meanwhile and steps aside when the game's loading screen comes. The line under it names the playthrough it goes on with, its newest save's mission and its story %: "Playthrough 1 · A Quiet Beginning · 12%". |
| **Saves** | The playthroughs: see [Saves](#saves-playthroughs). |
| **Settings** | Nothing yet: a place for the Startup menu's settings later. The game's own settings can't be here, at least for now: the game has its Settings page only in the pause menu, once the game world has loaded, and there's no way yet for a mod to open it from the start screen. |
| **Mods** | Opens Manage Mods' page in the menu, to turn mods on or off and change their settings before the game loads. Only with Manage Mods 3.4.0 or later installed; without it the row isn't there. |
| **Quit** | Closes the game without starting it, as closing its window does. |

- The port and its version show small at the top right ("VODKA CONTINUED 1.1.3"), read anew at every start.
- While the port prepares the game's shaders, it shows its progress at the top middle of the game's picture ("Loading shaders from the cache", "N of M pipelines ready" and a bar), where the menu would cover it. The menu shows that card in the same place until the port takes it away. Start game waits for it, so the game doesn't stutter through its first minutes; Esc goes back to the menu meanwhile.
- If the game's start screen doesn't come (within 10 minutes of Start game, or the game shows something else for a minute before it), the menu steps aside and the game is as it is without the mod.

### Keys

| Keyboard | Mouse | What it does |
| --- | --- | --- |
| Up and Down, or W and S | point | move |
| Enter, Space or Shift | click | pick |
| Esc | click Back | back, from the Saves page and from Start game while it waits |
| F2 | | rename the playthrough highlighted on the Saves page |
| Alt+F4 | | quit |

While you rename a playthrough, type its name (up to 32 characters). Enter keeps it and Esc cancels. Ctrl+A selects the whole name, so what you type next replaces it and Backspace or Delete clears it; the arrows, Home and End let it go. An empty name isn't taken: the old one stays.

### Saves: playthroughs

![The Saves page: Playthrough 1 (current), Playthrough 2 with no saves yet, New playthrough and Back](docs/start-menu-saves.jpg)

Each playthrough is a story of its own, with its own story saves (the autosave and your manual saves). The Saves page lists them with their names, their newest save's mission, their story % and when that save was made. The one Start game goes on with says "current".

- Pick one, and Start game goes on with it: the game sees only its saves, and the game's own Load and Save work as ever.
- **New playthrough** starts the story from the beginning.
- Game settings, achievements and mods are shared by all playthroughs.
- At the first start, the saves you have become Playthrough 1.
- The switch happens at Start game: once the start screen is up, and before the game reads its saves, the current playthrough's story saves move to its folder and the picked one's move in. A switch cut short is finished or undone at the next start. If the saves are in use, the line under Start game says so ("Couldn't switch to Playthrough 2: the saves are in use. Start game tries again.").
- The story % comes from **Start Menu Progress**, a small VISE plugin in the same download. Without it the playthroughs work, with no %.

Where they are: the game's saves are in the port's data folder, `7952987A\saves` in it. That is `<port>\data` when the Americas Launcher starts Vodka Continued, and `%LOCALAPPDATA%\larp\data` for VODKA (or the folder `LARP_DATA_DIR` names). The current playthrough's story saves are where the game keeps them. Every other one's wait in its own folder in `saves\playthroughs`, where the port never looks, and `saves\playthroughs\playthroughs.ini` names the playthroughs and says which is current. Each folder is named after its playthrough: its number, its newest save's mission and its story %, as in `1 - A Quiet Beginning 12%`. Start Menu names them at every start, and Start Menu Progress renames the current one's while the game plays, when its mission or % changes.

> [!CAUTION]
> Switching playthroughs moves the game's save files. Keep a copy of your saves folder before you first switch.

### Installing Start Menu

1. Close the game.
2. Download `StartMenu-1.8.0.zip` from [its release](https://github.com/jazzuui/Game-Menus/releases/tag/start-menu-v1.8.0) and open it.
3. Copy everything in the zip's `mods` folder into `<port>\mods`: `StartMenu.dll`, and the `StartMenu` and `StartMenuProgress` folders.
4. For the story %, copy `StartMenuProgress.asi` from the zip's `plugins` folder into `<port>\plugins` (it needs VISE).
5. Start the game.

### Start Menu's files

- `<port>\mods\StartMenu.dll`: the mod. The port loads it before the game starts.
- `<port>\mods\StartMenu\`:
  - `background.jpg`: the picture behind the menu, darkened and edged with a vignette by the mod (`background.jpeg`, `.png` or `.bmp` work too; with none, a plain dark background);
  - `logo.png`: the game's logo above the rows, with its own transparency (without it, no logo);
  - `modsettings.ini`: how Manage Mods shows Start Menu;
  - `StartMenu.log`: what happened, written at every start.
- `<port>\plugins\StartMenuProgress.asi`: Start Menu Progress.
- `<port>\mods\StartMenuProgress\modsettings.ini`: how Manage Mods names it.
- `saves\playthroughs\` in the port's data folder: the playthroughs.

### Removing Start Menu

Delete `<port>\mods\StartMenu.dll` (and the `StartMenu` folder beside it, if you like), and Start Menu Progress: `<port>\plugins\StartMenuProgress.asi` and `<port>\mods\StartMenuProgress`. The game's own start screen is back at the next start.

The current playthrough's story saves stay where the game keeps them, and the game loads them as usual. The others stay in `saves\playthroughs`, untouched. To go on with one of those without Start Menu, pick it and use Start game once before you remove it.

### How Start Menu works

- It is a DLL in the port's mods folder, which the port loads before the game starts. It doesn't use VISE, and the port's program isn't changed on disk.
- The menu is a window of its own, laid exactly over the game window's picture: a tool window, which the port never takes for the game's, with no taskbar button.
- The port takes any window of its process in front as the game's, so the menu's keys would reach the game. While the menu is up, three of the program's imports point at the mod, in memory only: `GetForegroundWindow` answers another program's window (the port sees the game as after Alt-Tab), `GetAsyncKeyState` no key or mouse button down, and `XInputGetState` Xbox controllers at rest. They are put back when the menu has gone.
- The start screen is recognised in the game window's picture: black while the game starts, then navy with white prompts at the bottom right, then the loading screen's artwork once A is pressed. Start game presses A only while that screen is up: for 250 ms the port sees the menu in front and Enter down. Again after 4 s if the screen stays, 6 times at most.
- The port's shader progress card is found in the same pictures and copied into the menu every 0.25 s while it is there. Start game goes on once it has been gone for a second, or when it hasn't moved for 3 minutes.
- The port's name and version are its program's own, where its file names them (Vodka Continued's does). For VODKA as the Americas Launcher builds it, they come from its source folder: the repository's name in `.git\config` and the version in `apps\larp\Cargo.toml`.
- Manage Mods' page: the menu finds `ManageMods.asi`'s exports among the game's modules (see [From the start menu](#from-the-start-menu)). The page draws itself on the menu's picture and hears the menu's keys and mouse while it is open.

Limits: a PlayStation controller (the port reads it over HID), and every controller when `SDL3.dll` is beside the port's program, still reach the game while the menu is up. Mods that read keys themselves (VISE's) still see them.

### Start Menu Progress

Start Menu's helper, a VISE plugin. While the game plays, the game's scripts hand the engine the completion % of each part of the game, and the overall %. Start Menu Progress hears both and writes the story's % to the current playthrough's `progress.ini`, which the Saves page shows:

```ini
; saves\playthroughs\<its folder>\progress.ini
[progress]
story=12.49
overall=9.31
time=<when, Unix seconds>
```

Each time the game sets the % (every 30 s or so), it also looks at the newest story save and renames the current playthrough's folder when the mission or % has changed. It has no settings. It works only with the game's build 1.0.2.1: VISE checks the game's code before it hooks it, and if that doesn't match, the plugin does nothing and Start Menu shows no %. Without Start Menu's playthroughs folder, it writes nothing.

## Manage Mods

![Mods in the pause menu: the mods on the left, the highlighted mod's info on the right](docs/manage-mods-pause-menu.jpg)

*The pictures of Manage Mods are drawn by its test program, with the test's own mods.*

Manage Mods adds a **Mods** row to the game's pause menu, below Settings (it was called Manage Mods there up to 3.9.0). The page it opens looks like the game's own Settings, with its purple backdrop, the palm trees and its highlight. It has:

- on the left, every installed mod: the ones turned on first, then the ones turned off, each group A to Z, with a pink line between them. Each mod has its version beside its name and a switch at the right end of its bar to turn it on or off. A mod turned on or off stays where it is while the page is up, and goes to its group the next time the page opens. A dot marks a mod with changes not saved yet;
- on the right, about the mod highlighted: two tabs under its name, **Info** and **Settings**. Info: what it does, its version, who made it, what kind of mod it is, whether it runs, its settings file, the mods it needs, and its GitHub page. Settings: its settings, with Ok and Cancel (greyed out for a mod without settings);
- under the list, whether what you changed needs the game restarted: see [When a change counts](#when-a-change-counts).

It also adds **[Quit](#quit)** right below it. And a mod whose settings you want at hand can have [a line of its own](#a-mods-own-line) in the pause menu, as Keybinds of [RefinedVI](https://github.com/jazzuui/RefinedVI), a separate mod for your own keys. With Manage Mods the pause menu's rows are words only, as the start menu's: the icons beside them are gone, those of the game's own rows too.

The page looks for the mods each time it opens:

- the port's mods: the `.dll` and `.asi` files in its mods folder;
- VISE's plugins: `<port>\plugins\*.asi` (not VISE's own; ViceLiving's helper, `ViceLivingLink.asi`, is part of ViceLiving);
- VISE's scripts: `<port>\scripts\*.luau` (a script named after another, like `street_scene_settings`, is part of that one);
- mods that run on their own, beside the game, and say so with a `modsettings.ini` in the mods folder (see [Adding a mod to the page](#adding-a-mod-to-the-page)). Only their settings are here: they have no switch;
- the ones turned off.

A mod the game didn't load says "Not running"; for a plugin VISE refused, the page says why, from VISE's log. Manage Mods itself isn't listed.

The version beside a mod's name is, in this order: the `version=` of its `modsettings.ini`; the version in its file (Windows' file version); the version of a release its file is known to match; a script's `VERSION = "x"`; a version written right after the mod's name in its file; or the version its own log names (for a mod that updates itself). A mod with none of these shows no version. The GitHub page is the `link=` of its `modsettings.ini`, or the page Manage Mods knows for that mod.

### Using the page

Open the pause menu, go down to Mods and select it.

On the list:

| Key | What it does |
| --- | --- |
| Up and Down | move |
| Enter or Shift | the mod's settings |
| Space or X | turn the mod on or off |
| Left and Right | turn it off and on |
| F | its GitHub page, in your browser |
| Backspace or R | leave, to the pause menu (it asks first if anything was changed) |
| Esc | close the page and the pause menu: the game goes on |

In a mod's settings (its Settings tab):

| Key | What it does |
| --- | --- |
| Up and Down | move (past the last setting: Ok and Cancel) |
| Enter or Shift | on a key: change it, then press the new key. On a choice: the next one. On Restore default keys or Undo changes: do it. On Ok or Cancel: press it |
| Left and Right | change a choice or a number |
| Space or X | give a key its default (no key, for one whose default is empty) |
| Delete | take a key away, for a mod whose `modsettings.ini` says how its file has no key |
| PgUp and PgDn, or Tab and Q | to the settings under the heading before or after |
| Backspace or R | back to the mod's info; with changes, the highlight goes to Ok (keep them) and Cancel (drop them) first |

These are the port's menu keys from its `bindings.ini` (A, B, X, Y, LB, RB, Menu and the D-pad), so the page follows them if you change them there. While RefinedVI runs, they are the keys you gave the menus there. The hints at the bottom name the keys.

**The mouse:** the highlight follows the pointer. A click on a mod or on its Settings tab shows its settings, on the Info tab its info again, on a switch turns the mod on or off, on the GitHub page opens it, on a button presses it, and on a setting picks it and changes it as Enter does. With a mod's settings shown, a click on the mod list goes back to it (the changes kept). The right button is Back. The wheel moves a list a row a notch (three rows in a very long one), and a list that doesn't all fit has a scrollbar at its right: drag it, or click the rail to jump there.

### A mod's own line

A mod can ask for a line of its own in the pause menu. While that mod runs, the line stands above Mods, and picking it opens that mod's settings by themselves. RefinedVI has one: **Keybinds**.

- The headings of its settings are tabs along the top, as in the game's own Settings. The keys beside them go from tab to tab, and so does a click.
- The list has the settings of one tab, and beside it stands what the one highlighted does, and its default.
- Changes are saved by themselves, a moment after the last one. There is no Ok and no question at the end.
- Back goes straight to the pause menu, onto that line.

The same settings are on Mods' page as well, with Ok and Cancel. There is room for one such line: when two mods ask, the first by name has it.

### Turning a mod off and on

Turning a mod off puts its files where the loaders don't look, and turning it on puts them back:

- one of the port's mods: `X.dll` is renamed `X.dll.disabled` (`X.dll.off` counts as off too);
- a VISE plugin or script: it moves into a `.disabled` folder beside it (`plugins\.disabled\`, `scripts\.disabled\`);
- a mod's phone apps (Phone Kit apps whose `app.json` names the mod's folder, in `mods` or `plugins`, like ViceLiving's `living-*` apps) move into `scripts\phone_kit\apps\.disabled\` with it.

All of a mod's files go together: ViceLiving's are its plugin, its helper plugin and its phone's script. A mod can name its other files itself (`parts=`). When one of a mod's files is off and the mod is on, or the other way round, the page says which one it is.

A mod turned off still runs until the game restarts, and one turned on starts when the game restarts; the page says so. A mod that is only a VISE script is the exception: it starts or stops once saved, when the game goes on. If a mod needs another one, the page warns when that one is off.

A mod turned off that puts one of its files back while it still runs has it turned off again. ViceLiving does that once the game has loaded, and may say on the screen that its phone apps were set up just now: it is off from the next start all the same.

### Saving

Nothing is saved while Mods' page is up. Leaving it with changes asks:

| Button | What it does |
| --- | --- |
| **Ok** | saves them and goes back to the pause menu. |
| **Save & Restart** | saves them and restarts the game now (anything the game hasn't saved itself is lost). |
| **Cancel** | drops them all and goes back to the pause menu. |

Backspace on the question goes back to the page.

- Saving a setting writes only that setting's value in the mod's settings file: the notes, spaces and order of the file stay as they were. When something else wrote the file while the page was open, its changes stay too.
- Esc closes the pause menu without the question. The changes aren't saved then, but the page keeps them and has them back the next time it opens in the same game. They are gone once the game ends.
- Before the page first changes a settings file while the game runs, it keeps a copy of it in `<port>\mods\ManageMods\backups\`. **Undo changes**, at the end of a mod's settings, puts the file's settings back as they were before.
- Save & Restart starts the game the way it was started: when the Americas Launcher started it, through the launcher's own command (its output still goes to the launcher's log). A small helper (Windows' `rundll32` running the plugin) waits for the game to end, up to a minute, then starts it. `restart.log` in `<port>\mods\ManageMods` says how it went.

### When a change counts

The page asks for a game restart only when a change needs one, and says which mods it is for when the other changes don't:

- a plugin or one of the port's mods turned on or off: after a restart. Not when you put it back to how the running game has it;
- a mod that is only a VISE script turned on or off: once you're back in the game;
- a setting: as the notes in the mod's settings file say. "Read again whenever it changes", "no restart needed" or "a change counts as soon as the file is saved": once you're back in the game. "Restart the game after changing this" or "read at game start": after a restart. A setting's own notes come first, then its `[section]`'s, then the ones at the top of the file;
- a key from a `modsettings.ini`: as its `live=` says;
- the settings of a mod that runs on its own: the next time that one starts.

When a mod's notes don't say, the page says that a restart may be required.

### A mod's settings

A mod's settings are the ones in its settings file, found by the mod's name: `<name>.ini` beside it, or `<name>.ini`, `config.ini` or `settings.ini` in a folder named after it beside it, in the mods folder, in the port's data folder or in the `larp` folder. The notes above each setting in the file tell the page what the setting is:

- a key (its name ends in `_key` or starts with `key_`): pick it, then press the new key. A file that names its keys by their number codes (`key_open=66` is B) is read and written that way;
- one of a few values the notes name (on/off, low, medium or high, 0 = this, 1 = that...): Left and Right go through them;
- 0 or 1: on or off;
- a number within the range the notes give ("0 to 100", "up to 2048"): Left and Right step it, in bigger steps when held;
- anything else (a folder, a list of codes, button names) is shown, not changed: change it in the file;
- a line whose notes start with "Not a setting" isn't shown: the mod keeps it for itself.

The notes of the highlighted setting are shown under the settings, and a `[section]` of the file is a heading. A mod with no settings file says so.

### Keys

While the page waits for a key ("Press a key"), it takes the next key you press on the keyboard; Backspace cancels. It refuses these, and says why:

- F5 to F10 (the port's own keys), Insert and F4 (VISE's menu), Scroll Lock (ViceHook's reload), and Å and ´ on a Nordic keyboard (the port's aim sensitivity); also a key VISE's menu or ViceHook's reload is set to instead (in `vise-menu-settings.json` or `ViceHook.ini`), Home say;
- keys a settings file has no name for: Enter, Tab, Shift and so on (the arrows and Space have names: Left, Right, Up, Down and Space);
- keys the mod says it can't use.

A key that another of the mod's keys has is swapped with it; where the mod lets one key do several things, it does both, and the page says so. A key the game uses (H for the headlights, say) is taken, and the page says the game sees it too: the port reads the keyboard for the game, and no plugin can keep a key from it. (Not for a key the mod marks `alone=1`, such as FramedVI's window keys: where that key works, the mod holds the keys and the game gets none.) The page also says when another mod turned on has the same key.

A mod whose keys are the game's own controls, as RefinedVI's, takes any key: Tab, Enter, Shift or Ctrl by itself, the mouse's buttons and the wheel too. Press it, click it or turn the wheel. Esc keeps the key there was; to pick Esc itself, hold it a moment. The page says when the port or VISE uses a key as well.

A key is written the way the mod's notes name keys: PageUp, Home, F11, NumPad5, a letter, or a code like 0x4A when the notes only allow codes. When the notes allow keys held together (Ctrl+Shift+A), hold Ctrl, Shift or Alt with the key.

### Adding a mod to the page

Every mod is on the page, and a mod with a settings file found as above has its settings there. A mod can say more with a `modsettings.ini` in its folder in the port's mods folder, saved as UTF-8. Notes stand on lines of their own, as here: nothing may follow a value.

```ini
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
; optional: its other files (plugins, scripts), so that they are one mod with one switch
parts=Helper.asi, guide.luau
; optional: the mod it needs
needs=ViceUnbound
; only for a mod that runs on its own, beside the game: the file that starts it
program=D:\Somewhere\Its launcher.exe
; optional: what none of its keys can be, and the ones (by id) that can't be left without a key
keys_refused=Delete, Ctrl+Z
keys_needed=open_key
; optional, 1: one key may do several of its things at once
keys_shared=1

; one section per key, in the page's order
[key]
; the key's name in the settings file
id=gallery_key
; as the page shows it
name=Wallpaper window
about=Where the key works and what it does.
; empty: no key by default
default=P
; optional: keys it can't use
refuse=F1, F2
; optional, 1: where the key works, the game gets no keys
alone=1
```

The page writes these keys as `id=key` lines in the settings file: a key's line is changed where it is, and a key with no line yet gets one at the end. A key is written as a letter, a digit, Num0-Num9, F1-F24, Delete, Home, End, PageUp, PageDown, or the character the key types without Shift (Ö, Ä, +, -). The mod reads the file the same way: [`modsettings.hpp`](ManageMods/include/modsettings.hpp) is the code both sides use. The folder is matched to the mod by name (letters and digits, any case), or by the name in `modsettings.ini`.

More words for `[mod]`:

| Line | What it says |
| --- | --- |
| `keys=codes` | The settings file names keys by number codes (66 is B). Where keys held together are one number there, also what Ctrl, Shift and Alt add to it: `keys=codes, Ctrl 256, Shift 512, Alt 1024`. |
| `keys=all` | The mod's keys are the game's own controls: any key can be picked, each has one word, and `none` is no key. The [guide](ManageMods/README.txt) lists the words. |
| `menu_keys=A confirm, B back, X option, Y extra, LB tab_before, RB tab_after, Menu pause` | The mod has the game's keys in the port's place: its settings (by id) that work the menus, by the buttons `bindings.ini` names. The page and Quit answer those keys while the mod runs. |
| `esc_back=esc_goes_back` | The mod's switch that makes Esc go back. |
| `pause_menu=Keybinds` | [A line of its own](#a-mods-own-line) in the pause menu: what the line says, 24 characters at most, not Mods or Quit. The `[sections]` of its settings file are the tabs. |

A mod that has the game's keys can see when this page is up: the game's window then has the window property `ModPageOpen` (`GetPropW`). 1: the page or Quit's popup is up, and has the mouse. 2: the page waits for a new key: give the game nothing at all, or its pause menu closes on the pause key. No property: neither is up.

### Street Scene

Street Scene's settings are on the page too: its rep and next tier, Race Spots, Rivals, Drivers Accept, Cops, Rubber Banding and Sounds, and how to race. They used to be in its phone app, which its `street_scene_settings.luau` script adds; with that script put aside (renamed, so VISE doesn't run it), the app is gone from the phone. The page keeps the settings where the app kept them, `<port>\scripts\.data\street_scene_settings.json`, and sends them to Street Scene's race script once saved. To have the phone app back, rename the script to `street_scene_settings.luau` again: the page then leaves Street Scene's settings to the app.

Call for a Race is a tile on the phone's home: Manage Mods adds it while Street Scene's race script runs. Tapping it calls the racers; the race script says when it can't (during a mission, on foot, with the police after you).

### The port's settings and VISE's menu

VISE's menu (Insert) and the port's own settings (F10) stay as they are. While the port's settings are open over the page, the page stays up around them, darkened, and takes no keys and no mouse until they close. Quit's popup steps aside for them.

### Quit

<img src="docs/quit.png" width="560" alt="Quit's popup: Save &amp; Quit, Quit without saving and Cancel">

The row right below Mods closes the game: after saving it where you are, or without saving. (It was called Save & Quit up to 3.6.0.)

Select it and a popup asks first: Save & Quit, Quit without saving or Cancel. Left and Right choose, Enter presses, Backspace goes back; the mouse works too.

- **Save & Quit** closes the pause menu (it presses the pause key for you), asks the game for a save, waits until the new save is on disk and then closes the game. A note at the top of the screen says "Saving the game" meanwhile. It takes a few seconds.
- **Quit without saving** closes the game right away. The autosaves the game made since you started it are ignored: next time you go on from the save there was before them, or from one you have saved yourself since. The popup says which one that is.

When the game can't save, the popup says so instead, with why and what to do:

- the police are after you: "Lose the police and move to a peaceful area to be able to save";
- you are in a fight: "Move to a peaceful area to be able to save";
- a mission is on: "Finish or leave the mission to be able to save";
- a cutscene is playing, the player is dead or being arrested, or the game is saving already.

Ok goes back to the pause menu. **Quit anyway**, beside it, closes the game right away and keeps the last autosave: next time you go on from that one. Once the game has autosaved, Quit without saving is there too.

It looks once more as the pause menu closes. If the game can't save then, doesn't take the save, or the save doesn't reach the disk within 20 seconds of play, a note says why and the game stays open. Pick Quit again to try again or to quit without saving.

The save is the game's own autosave, the one it makes as you play, in the game's saves folder: the game loads it as usual next time. Your own saves are not touched.

The ignored autosaves aren't deleted at once. The last 5 are kept in `7952987A\ManageMods\ignored autosaves` in the port's data folder, each in a folder named by when it was saved and its mission. The [guide](ManageMods/README.txt) says how to go on from one of them after all.

If the pause menu doesn't close by itself (the game's window wasn't in front, or there is no key for it that could be pressed), you are asked to close it, and the save starts once it is closed.

The idea of a quit row in the pause menu comes from [NativeQuit](https://github.com/0xAuro/NativeQuit) by 0xAuro. No code was taken from it, and NativeQuit quits without saving.

### From the start menu

![Mods in Start Menu: plum boxes over the sunset, the keys boxed at the bottom right](docs/manage-mods-start-menu.jpg)

Start Menu's **Mods** row (Manage Mods up to Start Menu 1.7.0) opens this page in the start menu, before the game has loaded: the same list, info and settings, drawn over Start Menu's sunset with its plum highlight.

Leaving it after changing something asks the same question: Ok saves the changes and goes back to the start menu, Save & Restart saves them and starts the game again at once, and Cancel drops them. What needs no restart takes effect when the game has loaded. Start Menu finds the page among the game's modules: Manage Mods has to be in `<port>\plugins`, where VISE loads it before the start menu shows.

For mod makers, what `ManageMods.asi` exports for it (C functions, API 1):

```c
int32_t ManageModsStartApi();   // answers 1
void*   ManageModsStartOpen(int32_t flags, void* menu_window);
        // flags 0: the start menu's look over the picture handed to Draw; 1: the game's look
        // over its own backdrop; 2 added: no key hints (3.5.0). Null if it couldn't open.
int32_t ManageModsStartInput(void* page, int32_t kind, int32_t a, int32_t b, int32_t c);
        // kind 1 key down, 2 key up, 3 mouse move, 4 button down, 5 button up, 6 wheel
        // (7, a controller, does nothing since 3.8.0), 8 the menu's window lost the
        // keyboard (3.9.0). Not 0: draw again.
int32_t ManageModsStartButtons();
        // since 3.9.0: how many mouse buttons kind 4 takes: 5 (without it: left and right).
int32_t ManageModsStartDraw(void* page, uint8_t* bgra, int32_t w, int32_t h, int32_t stride);
        // draws the page into a BGRA picture, top down. 0: drawn.
int32_t ManageModsStartState(void* page);
        // 0 open, 1 closed, 2 Save & Restart (saved: the caller closes the game).
void    ManageModsStartClose(void* page);
        // lets it go; changes not saved are dropped, as Cancel drops them.
```

The source (`ManageMods/manage_mods.cpp`, near "the page opened from the start menu") says what each input's a, b and c are.

### Installing Manage Mods

1. Close the game.
2. Download `ManageMods-3.10.1.zip` from [its release](https://github.com/jazzuui/Game-Menus/releases/tag/manage-mods-v3.10.1) and open it.
3. Copy `ManageMods.asi` from the zip's `plugins` folder into `<port>\plugins`.
4. Start the game. The rows join the pause menu once the game has loaded.

It needs VISE 0.9.1 or later. The rows without icons need the game's build 1.0.2.1; with another one they keep their icons.

### Manage Mods' files

- `<port>\plugins\ManageMods.asi`: the plugin (VISE loads it).
- `<port>\mods\ManageMods\`, made when it is first needed:
  - `backups\`: the settings files as they were before the page first changed them (the latest game run's): what Undo changes puts back;
  - `restart.log`: what the last Save & Restarts did.
- `7952987A\ManageMods\` in the port's data folder: a copy of the autosave there was when the game started, and the last 5 ignored ones (see [Quit](#quit)).

VISE's log, `<port>\vise.log`, has Manage Mods' lines, starting `[ManageMods]`: when the rows join the pause menu, when the page opens (with the mods it found) and closes, what was saved or dropped on the way out, each file moved, and what the page said. Lines starting `[ManageMods] Quit` or `[ManageMods] Save & Quit` say what it read of the game (wanted level, fights and so on), what was pressed, the save and the close.

### Removing Manage Mods

Delete `<port>\plugins\ManageMods.asi` (and, if you like, `<port>\mods\ManageMods` and the `7952987A\ManageMods` folder in the port's data folder, which has the ignored autosaves). The rows, Mods, Quit and a mod's own line, go with it, and so does Start Menu's Mods row. The mods keep the settings changed on the page: they are in the mods' own settings files. A mod turned off stays off: turn it on first, or rename `X.dll.disabled` back to `X.dll` (or move the file out of the `.disabled` folder).

## Building from source

You need Visual Studio 2022 (or its Build Tools) with C++ for Start Menu and Manage Mods. Manage Mods' source also needs Python 3.

**Start Menu:** `StartMenu\build.cmd` builds `StartMenu.dll`; `start_menu_test.exe`, a console test of the parts that need no game, which also draws the menu into pictures; a stand-in Manage Mods for its tests (`test\standin\ManageMods.asi`); and Start Menu Progress, `progress\StartMenuProgress.asi`, with its test `progress\progress_tests.exe`. Builds are reproducible (`/Brepro`): the same sources give the same files.

- `start_menu_test.exe` alone lists its tests. `start_menu_test.exe render StartMenu <folder>` draws the menu at several sizes into that folder, over the picture in `StartMenu\StartMenu`.
- `progress\progress_tests.exe progress\StartMenuProgress.asi` tests the helper.
- `playthrough_files.h` holds the code both share: the story saves and the playthroughs' folders.
- `progress\include` holds VISE's `vise.h`, under VISE's license (`VISE-LICENSE.txt`).

**Manage Mods:** `ManageMods\manage_mods.cpp` is put together by `splice.py` from the fragments in `ManageMods\frag`, the base `mod_settings.cpp` and the edit scripts `edits_*.py`. Edit the fragments, then run `python splice.py` in `ManageMods`, then `build.cmd`, which builds `ManageMods.asi` and `manage_mods_test.exe`.

- `manage_mods_test.exe <folder> [ManageMods.asi] [background.jpg]` runs the tests and draws the page into pictures in that folder, which must already exist. Given Start Menu's `background.jpg`, it draws the start menu's pictures over it.
- `manage_mods_test.exe --real <port> [folder] [background.jpg]` prints what the page would show of the mods installed there (and draws it), changing nothing. Set `LARP_MODS_DIR` to `<port>\mods` first, for the right names and versions.
- `test\build_row_test.cmd` builds `row_timing.exe`, a stand-in VISE that checks when the rows are added, a mod's own line, Street Scene's events, Quit with a stand-in game and made-up saves, and a mod turned off in the start menu: give it `ManageMods.asi`. `test\build_wheel_test.cmd` builds a test of the mouse wheel hook.
- Builds aren't bit-identical: MSVC writes the build time into the file, and names the source's anonymous namespace after the folder it was built in. `python pe_same.py <a.asi> <b.asi>` compares two builds with those masked.
- `include` holds VISE's headers (`vise.h` and `vise\game_ui.hpp`, under VISE's license in `VISE-LICENSE.txt`) and `modsettings.hpp`, the header a mod uses to put its keys on the page.

## Changes

### Start Menu

**1.8.0**
- The row that opens Manage Mods' page is called Mods, as in the pause menu.

**1.7.0**
- The mouse's wheel and side buttons reach Manage Mods' page, where they can be a mod's keys (Manage Mods 3.9.0 or later).
- The Saves row is there from a port's very first start.

**1.6.0**
- The top right names the port that is running, with its version ("VODKA CONTINUED 1.1.3").
- For the keyboard and the mouse only: a controller does nothing in the menu any more.

**1.5.0**
- Start game waits until the port's shader progress has gone, so the game starts with its shaders ready. Esc goes back to the menu meanwhile.

**1.4.0** (with Start Menu Progress 1.1.0)
- The playthroughs' folders are named after them: number, mission and story %, as `1 - A Quiet Beginning 12%`. Start Menu Progress renames the current one's while the game plays.
- The game's logo above the rows; the logo and the rows centred together at the left.
- A Settings row, which does nothing yet.
- VODKA's version at the top right.
- Smaller type; on the Saves page a bigger heading, and the mission before the %.
- The key hints small, each key in a box, at the bottom right.
- Ctrl+A selects the whole name while you rename a playthrough.
- Manage Mods names the helper "Start Menu Progress" (its `modsettings.ini`).

**1.3.0** (with Start Menu Progress 1.0.0)
- Saves: playthroughs, each a story of its own with its own saves and story %, picked before the game loads.
- A line under Start game names the current playthrough.

**1.2.0**
- A Manage Mods row, which opens Manage Mods' page in the menu (Manage Mods 3.4.0 or later).
- VODKA's version at the bottom right.

**1.1.0**
- VODKA's shader progress shows at the top middle of the menu while the shaders are prepared.

**1.0.0**
- Start game and Quit at the left of the game's start screen, on the darkened sunset, with the keyboard, the mouse or an Xbox controller.

### Manage Mods

**3.10.1**
- The palm trees behind the page are drawn cleanly: the scraps around them and the leaf that was cut off are gone. Everything else is as in 3.10.0.

**3.10.0**
- The pause menu's row and its page are called Mods. The mod itself, its files and its log are still Manage Mods.
- The pause menu's rows are words only, as the start menu's: no icons beside them any more, the game's own rows too.
- A mod's own line: one mod that runs can have a line of its own in the pause menu, above Mods, which opens its settings by themselves: headings as tabs, changes saved by themselves, Back straight to the pause menu. RefinedVI's is Keybinds.
- Quit's popup and the question on the way out of Mods are much smaller, and say in one line what the highlighted button does.
- Tab and Q (the game's keys for the tab before and after) go from heading to heading in a mod's settings, as PgUp and PgDn do.

**3.9.0**
- A mod whose keys are the game's own controls can have them all here: any key of the keyboard can be picked, the mouse's buttons and its wheel too. Esc keeps the key there was, held it is the key.
- Delete takes a key away, where a mod's settings file has a word for that.
- PgUp and PgDn go from heading to heading in a mod's settings, and the wheel goes three rows a notch in a very long list.
- A mod that has the game's keys in the port's place can say which of its keys work the menus: the page and Quit answer them.

**3.8.0**
- A mod that runs on its own, beside the game, can have a page here for its settings. It has no switch, and a change counts the next time it starts.
- A mod of several files can name them (`parts=`): one row, one switch. It can also name the mod it needs (`needs=`).
- Keys written as number codes in a settings file (66 for B) are shown by their names, and written as numbers again; also keys held together that are one number there.
- A key from a `modsettings.ini` stands in its own `[section]` when the settings file has it in one, and a mod can keep lines of its settings file off the page.
- Choices after a colon ("How the day goes: 1 = ..., 2 = ...") are all there: the first one was missing.
- No controller any more: the page and Quit are for the keyboard and the mouse.

**3.7.2**
- The page asks for a game restart only when a change needs one, under the list and when you leave. Before, it always did.
- A mod switched back to how the running game has it, or a setting put back to what the game started with, needs no restart either.

**3.7.1**
- VISE 0.9.8 moves the pause menu rows of mods to a page of its own, VISE Plugins. Manage Mods' rows stay in the pause menu itself.

**3.7.0**
- Quit without saving ignores the autosaves the game made since you started it: next time you go on from the save there was before them. The popup says which one that is. The last 5 ignored ones are kept.
- Quit anyway, where the game can't save, keeps the last autosave. Quit without saving is beside it once the game has autosaved.
- The pause menu's row is named Quit. It was Save & Quit.

**3.6.0**
- Quit without saving: Save & Quit's popup always has it. Until then it was there only when the game couldn't save, or after a try that didn't save.

**3.5.3**
- ViceLiving is one row: its helper plugin, `ViceLivingLink.asi`, had a row of its own. One switch turns all of ViceLiving's files on or off.
- ViceLiving 1.16 and later has a phone of its own, so the page no longer says it needs Phone Kit.
- The versions of ViceLiving 1.17, ViceUnbound 1.0.1 and VarIable Weather 0.2.3. The release a mod's file is known to match now counts before what the mod's script says (the script of ViceLiving 1.17 says 1.16).
- ViceLiving turned off in the start menu, and the game started without a restart, put its phone's two files back as the game loaded, and would have been half on the next time. Those are turned off again now.
- A file that is there twice, the same one turned on and turned off, no longer keeps its mod from being turned off.

**3.5.2**
- F4 can't be a mod's key any more: VISE opens its menu with F4 as well as Insert (unless Kerosene is installed). The page also refuses the key VISE's menu or ViceHook's reload is set to in their settings, and says why.

**3.5.1**
- FramedVI, Phone Wallpaper's new name: the page knows it by its new file, `FramedVI.asi`, with its GitHub page, for when its folder has no `modsettings.ini`.

**3.5.0**
- The page in the start menu stands out from the sunset behind it: plum boxes with a coral line along their tops behind the list, the info panel and the notes, and the title on its own.
- Its key hints look like Start Menu's own pages: small grey keys, each in a box, at the bottom right.
- No counts any more, in either menu: the "1 / 13" under the mod list and the "1 / 10" beside Ok under a mod's settings are gone (the scrollbars show where you are).
- `ManageModsStartOpen`'s flag 2 opens the page without key hints.

**3.4.0**
- Start Menu's Manage Mods row opens the page in the start menu, before the game loads, in the start menu's look. `ManageMods.asi` exports the functions Start Menu calls.
- The console test draws the start menu's pictures too.

**3.3.0**
- The page looks like the game's own Settings: its purple backdrop with the palm trees at the bottom right, and its highlight.
- Info and Settings tabs under the mod's name, as the game's Settings tabs look. The Settings tab is greyed out for a mod without settings.
- A mod turned on or off stays where it is while the page is up, and goes to its group the next time the page opens.
- The hints name the buttons of what you use: the controller's or the keyboard's.
- Street Scene's Call for a Race is a tile on the phone's home.
- VODKA's settings (F10) opened over the page leave the page up around them, darkened.
- Its folder is `ManageMods` in the mods folder the launcher hands the game.
- Achievements' settings are found where Achievements reads them, in VODKA's data folder.

**3.2.1**
- A mod's phone apps are found by its folder in `plugins` too, so apps of a mod that VISE 0.9.1 moved there still turn off and on with it.

**3.2.0**
- Save & Quit, a new pause menu row right below Manage Mods. While the game can't save, a popup says so and what to do.
- Quit anyway, where the game can't save, quits without saving and says the game will not be saved.

**3.1.2**
- A key whose `default=` is empty has no key by default: X (Default) on it takes its key away.

**3.1.1**
- While VODKA's own settings (F10) are open, the page steps aside, and comes back as it was when they close.
- Space can be a mod's key. While the page waits for a key, Space is the key, not On/Off.

**3.1.0**
- The mouse wheel moves the lists, and both have a scrollbar when they don't all fit.
- The arrows can be a mod's keys.
- A mod that updated itself shows the release it downloaded.

**3.0.0**
- Each mod's version beside its name, and on the right what the mod is and its GitHub page.
- A switch on each mod turns it on or off; the mods turned on are listed first.
- Nothing is saved until you leave: Ok, Save & Restart or Cancel.
- The mouse works on the page; Y (F) opens a mod's page.

## License

The code of Start Menu and Manage Mods is under the MIT license: see [LICENSE](LICENSE).

VISE's headers, in the `include` folders, are under VISE's own license (`VISE-LICENSE.txt`). The MIT license doesn't cover the pictures of Start Menu and Manage Mods: the game's logo (`StartMenu/StartMenu/logo.png`), the sunset picture (`StartMenu/StartMenu/background.jpg`) and the palm trees Manage Mods draws (`ManageMods/frag/P.cpp`, traced from the game's Settings page).
