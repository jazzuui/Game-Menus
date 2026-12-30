} // namespace

namespace {

// The keys that work the page: the keys VODKA gives the menus' buttons
// (bindings.ini: A, B, X, Y, Menu and the D-pad), so the page answers what
// the game's menus answer, then the arrows, Enter, Space, Esc and Backspace
// where VODKA gives them nothing. A Menu key (Esc under VODKA) closes the
// page: the game closes its pause menu on that button even while the page is
// up. Delete, PgUp and PgDn are the page's own (3.9.0); LB and RB, the menus'
// tabs, do what those two do, with the keys that do nothing else here (3.10.0).
std::vector<std::pair<uint32_t, Act>> menu_keys(const std::vector<Control>& controls)
{
    std::vector<std::pair<uint32_t, Act>> keys;
    const auto add = [&keys](uint32_t vk, Act act) {
        if (std::none_of(keys.begin(), keys.end(), [&](const auto& k) { return k.first == vk; }))
            keys.emplace_back(vk, act);
    };
    static const struct {
        const wchar_t* name;
        Act act;
    } buttons[] = {{L"a", kAccept},          {L"b", kBack},          {L"x", kExtra},
                   {L"y", kAlt},             {L"menu", kClose},      {L"dpadup", kUp},
                   {L"dpaddown", kDown},     {L"dpadleft", kLeft},   {L"dpadright", kRight}};
    for (const Control& c : controls) {
        for (const auto& b : buttons) {
            if (c.name == b.name)
                add(c.vk, b.act);
        }
    }
    const std::pair<uint32_t, Act> plain[] = {{VK_UP, kUp},       {VK_DOWN, kDown},     {VK_LEFT, kLeft},
                                              {VK_RIGHT, kRight}, {VK_RETURN, kAccept}, {VK_SPACE, kExtra},
                                              {VK_ESCAPE, kBack}, {VK_BACK, kBack},     {VK_DELETE, kClear},
                                              {VK_PRIOR, kPartUp}, {VK_NEXT, kPartDown}};
    for (const auto& k : plain)
        add(k.first, k.second);
    for (const Control& c : controls) {
        if (c.name == L"lb" || c.name == L"rb")
            add(c.vk, c.name == L"lb" ? kPartUp : kPartDown);
    }
    return keys;
}

// The keyboard's Back key, as the page names it: Esc, unless Esc closes the
// page (VODKA's Menu key); then Backspace; or else (a mod has VODKA's place;
// 3.9.0) the first key that goes back. The mouse's right button always does.
std::string back_key_name(const std::vector<std::pair<uint32_t, Act>>& keys, const std::vector<HKL>& layouts = {})
{
    for (const uint32_t vk : {static_cast<uint32_t>(VK_ESCAPE), static_cast<uint32_t>(VK_BACK), 0u}) {
        for (const auto& k : keys) {
            if (k.second == kBack && (k.first == vk || !vk))
                return key_cap(k.first, layouts);
        }
    }
    return "Right Mouse";
}

// The keyboard's key for Y (VODKA's), as the page names it ("F"); empty: none.
std::string alt_key_name(const std::vector<std::pair<uint32_t, Act>>& keys, const std::vector<HKL>& layouts)
{
    for (const auto& k : keys) {
        if (k.second == kAlt)
            return key_cap(k.first, layouts);
    }
    return {};
}

// The keyboard's key for `act`, as the page names it: `usual` where that one
// does it (Enter, Space), else the first that does; none: `without` (3.9.0).
std::string act_key_name(const std::vector<std::pair<uint32_t, Act>>& keys, Act act, uint32_t usual,
                         const std::vector<HKL>& layouts, const char* without = "")
{
    std::string first;
    for (const auto& k : keys) {
        if (k.second != act)
            continue;
        if (k.first == usual)
            return key_cap(usual, layouts);
        if (first.empty())
            first = key_cap(k.first, layouts);
    }
    return first.empty() ? without : first;
}

// How the page names the keys that work it.
// The key for the tab before or after: the menus' own, else PgUp or PgDn (3.10.0).
std::string tab_key_name(const std::vector<std::pair<uint32_t, Act>>& keys, Act act, const std::vector<HKL>& layouts)
{
    std::string name;
    for (const auto& k : keys) {
        if (k.second != act)
            continue;
        name = key_cap(k.first, layouts);
        if (k.first != VK_PRIOR && k.first != VK_NEXT)
            break;
    }
    return name;
}

// The first key for Back: the one the game's own menus name where a mod has their keys (3.10.0).
std::string first_back_name(const std::vector<std::pair<uint32_t, Act>>& keys, const std::vector<HKL>& layouts)
{
    const auto back = std::find_if(keys.begin(), keys.end(), [](const auto& k) { return k.second == kBack; });
    return back == keys.end() ? std::string() : key_cap(back->first, layouts);
}

// Back's name in Quit's popup: where a mod has the game's keys (`by_mod`) the pause menu's own, else as on the pages.
std::string quit_back_name(const std::vector<std::pair<uint32_t, Act>>& keys, const std::vector<HKL>& layouts, bool by_mod)
{
    const std::string first = by_mod ? first_back_name(keys, layouts) : std::string();
    return first.empty() ? back_key_name(keys, layouts) : first;
}

void name_keys(Page& page, const std::vector<std::pair<uint32_t, Act>>& keys)
{
    page.tab_keys[0] = tab_key_name(keys, kPartUp, page.layouts);
    page.tab_keys[1] = tab_key_name(keys, kPartDown, page.layouts);
    page.first_back = first_back_name(keys, page.layouts);
    page.back_key = back_key_name(keys, page.layouts);
    page.alt_key = alt_key_name(keys, page.layouts);
    page.accept_key = act_key_name(keys, kAccept, VK_RETURN, page.layouts, "Left Mouse");
    page.extra_key = act_key_name(keys, kExtra, VK_SPACE, page.layouts);
}

// ----------------------------------- a mod in VODKA's place (3.9.0) ----
//
// A mod can have the game's keys itself, VODKA's own keyboard mode off (that
// doesn't change bindings.ini). It says so in its modsettings.ini's [mod], with
// the settings that stand for the buttons the menus know, as bindings.ini names
// those:
//
//   menu_keys=A menu_confirm menu_confirm_2, B menu_back, X option, Menu pause
//   esc_back=esc_goes_back     ; the switch that makes Esc go back (B)
//
// While it runs the page and Quit answer these keys, as the game's menus do.
// With nothing at all for Menu it is Esc (the pause menu always has a key).
struct ModControls {
    std::string mod;                 // the mod's name; empty: none runs that has VODKA's place
    std::vector<Control> controls;   // its keys for the menus' buttons
};

// `runs`: whether the mod of a folder of the mods folder (by its name) runs.
ModControls mod_controls(const std::wstring& root, const Env& env, const std::function<bool(const std::wstring&)>& runs)
{
    ModControls out;
    if (root.empty() || !env.list || !env.read)
        return out;
    for (const auto& [name, is_folder] : env.list(root)) {
        const std::wstring folder = root + L"\\" + name;
        const auto bytes = is_folder ? env.read(folder + L"\\modsettings.ini") : std::nullopt;
        if (!bytes || bytes->find("menu_keys") == std::string::npos)
            continue;
        const Pairs lines = read_pairs(*bytes);
        const std::vector<std::wstring> groups = split_list(lookup(lines, L"menu_keys"));
        if (groups.empty() || !runs(name))
            continue;
        const ModInfo info = read_mod_info(*bytes);
        const FileValues values(info.file.empty()           ? std::nullopt
                                : is_full_path(info.file) ? env.read(info.file)
                                                          : env.read(folder + L"\\" + info.file));
        const auto default_of = [&](const std::wstring& id) {
            for (const KeyInfo& k : info.keys) {
                if (same_word(from_utf8(k.id), id))
                    return k.default_text;
            }
            return std::wstring();
        };
        const auto value_of = [&](const std::wstring& id) { return values.last(id).value_or(default_of(id)); };
        const std::wstring how = lookup(lines, L"keys");
        const KeyCodes codes = key_codes(how);
        bool menu = false;   // something is there for Menu
        const auto add = [&](const std::wstring& button, uint32_t vk) {
            menu = menu || same_word(button, L"menu");
            // (The page and Quit take the keyboard's: a mouse button for a menu is the mod's own to press.)
            if (vk > VK_XBUTTON2 && vk < 0xFFu)
                out.controls.push_back({plain_vk(vk), action_words(button), lower(button)});
        };
        for (const std::wstring& group : groups) {
            const std::vector<std::wstring> words = pieces(group, L" \t");
            for (std::size_t i = 1; i < words.size(); ++i) {
                uint32_t vk = 0, held = 0;
                if (any_keys(how)) {
                    const std::wstring text = value_of(words[i]);
                    // (No word for a key: such a mod goes by its default then.)
                    vk = any_key(any_key(text) || says_no_key(text) ? text : default_of(words[i]));
                }
                else if (codes)
                    read_code(value_of(words[i]), codes, vk, held);
                else
                    read_key(value_of(words[i]), env.layouts, vk, held);
                if (vk && !held)
                    add(words[0], vk);
            }
        }
        const std::wstring back = lookup(lines, L"esc_back"), on = back.empty() ? std::wstring() : lower(trim(value_of(back)));
        if (on == L"1" || on == L"on" || on == L"yes" || on == L"true") {
            out.controls.erase(std::remove_if(out.controls.begin(), out.controls.end(),
                                              [](const Control& c) { return c.vk == VK_ESCAPE; }),
                               out.controls.end());
            add(L"B", VK_ESCAPE);
        } else if (!menu) {
            add(L"Menu", VK_ESCAPE);
        }
        out.mod = info.name.empty() ? utf8(name) : info.name;
        return out;
    }
    return out;
}

// The keys of the menus' buttons: that mod's, else VODKA's.
const std::vector<Control>& menus_controls(const Env& env)
{
    return env.keys_by.empty() ? env.controls : env.menus;
}

// ----------------------- a mod's own line in the pause menu (3.10.0) ----
//
// A mod can have a line of its own in the pause menu, above Manage Mods, that
// opens its settings by themselves (Page::alone). Its modsettings.ini's [mod]
// says what the line is called:
//
//   pause_menu=Keybinds
//
// VISE has room for four lines of all its plugins together, two of them this
// one's: the first mod that asks has one, while it runs.
struct OwnLine {
    std::wstring folder;   // the mod's folder in the mods folder, its name; empty: no mod's
    std::string mod;       // the mod's name
    std::string label;     // what the line says
};

// Whether a line can be called that: up to 24 characters, not as this plugin's own two (or this mod).
bool line_label(const std::wstring& text)
{
    return !text.empty() && text.size() <= 24 && !same_word(text, from_utf8(kRowLabel)) && !same_word(text, L"Quit") &&
           !same_word(text, L"Manage Mods") && std::none_of(text.begin(), text.end(), [](wchar_t c) { return c < L' '; });
}

// The mods that ask for one, by their modsettings.ini, whether they run or not. Not to be looked up before the game has
// loaded: a mod can write that file itself, at its own first start.
std::vector<OwnLine> lines_asked(const std::wstring& root, const Env& env)
{
    std::vector<OwnLine> out;
    if (root.empty() || !env.list || !env.read)
        return out;
    for (const auto& [name, is_folder] : env.list(root)) {
        const auto bytes = is_folder ? env.read(root + L"\\" + name + L"\\modsettings.ini") : std::nullopt;
        if (!bytes || bytes->find("pause_menu") == std::string::npos)
            continue;
        const std::wstring label = trim(lookup(read_pairs(*bytes), L"pause_menu"));
        if (label.empty())
            continue;
        const std::string called = read_mod_info(*bytes).name;
        out.push_back({name, called.empty() ? utf8(name) : called, utf8(label)});
    }
    return out;
}

// The one of them that gets it: the first that runs. `runs` as for mod_controls; `log`: what is said of one that gets none.
OwnLine own_line(const std::vector<OwnLine>& asked, const std::function<bool(const std::wstring&)>& runs,
                 const std::function<void(const std::string&)>& log)
{
    OwnLine out;
    for (const OwnLine& one : asked) {
        if (!runs(one.folder))
            continue;
        if (!line_label(from_utf8(one.label)))
            log(one.mod + " can't have the line \"" + one.label + "\" in the pause menu (24 characters at most, and none "
                          "that is there already)");
        else if (!out.folder.empty())
            log(one.mod + " asks for a line in the pause menu too: there is room for one, and " + out.mod + " has it");
        else
            out = one;
    }
    return out;
}

// ------------------------------------------------------ the restart ----
//
// Save & Restart: a helper, rundll32 running this plugin's RestartGame,
// waits for the game to end (60 s at most), then starts it again the way it
// was started: through cmd with AmericasLauncher's AL_EXE, AL_ARGS and AL_LOG
// when they are set (the launcher's own line), else the game's program with
// its command line; in the game's folder, with the game's environment. The
// helper stays in the launcher's job, so the launcher sees the new game too.

// The line the helper gets: the game's process handle (inherited), the
// program to start, its folder, the log, then its command line.
struct HelperLine {
    uint64_t handle = 0;
    std::wstring app, cwd, log, command;
};

std::wstring helper_line(const HelperLine& h)
{
    return std::to_wstring(h.handle) + L" \"" + h.app + L"\" \"" + h.cwd + L"\" \"" + h.log + L"\" " + h.command;
}

std::optional<HelperLine> read_helper_line(const std::wstring& line)
{
    HelperLine h;
    std::size_t i = 0;
    while (i < line.size() && line[i] == L' ')
        ++i;
    const std::size_t digits = i;
    while (i < line.size() && line[i] >= L'0' && line[i] <= L'9')
        h.handle = h.handle * 10 + static_cast<uint64_t>(line[i++] - L'0');
    if (i == digits)
        return std::nullopt;
    for (std::wstring* part : {&h.app, &h.cwd, &h.log}) {
        while (i < line.size() && line[i] == L' ')
            ++i;
        if (i >= line.size() || line[i] != L'"')
            return std::nullopt;
        const auto end = line.find(L'"', i + 1);
        if (end == std::wstring::npos)
            return std::nullopt;
        *part = line.substr(i + 1, end - i - 1);
        i = end + 1;
    }
    if (i < line.size() && line[i] == L' ')
        ++i;
    h.command = line.substr(i);
    if (h.app.empty() || h.command.empty())
        return std::nullopt;
    return h;
}

// A line in the restart's log (the helper's and the game's both).
void restart_log(const std::wstring& log, const std::string& text)
{
    if (log.empty())
        return;
    CreateDirectoryW(parent(log).c_str(), nullptr);
    HANDLE file = CreateFileW(log.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return;
    SYSTEMTIME t{};
    GetLocalTime(&t);
    char stamp[40];
    std::snprintf(stamp, sizeof stamp, "%04u-%02u-%02u %02u:%02u:%02u  ", t.wYear, t.wMonth, t.wDay, t.wHour,
                  t.wMinute, t.wSecond);
    const std::string line = stamp + text + "\r\n";
    DWORD wrote = 0;
    WriteFile(file, line.data(), static_cast<DWORD>(line.size()), &wrote, nullptr);
    CloseHandle(file);
}

// The helper: waits for the game to end, then starts it. 0: started.
int run_restart_helper(const std::wstring& line, DWORD wait_ms = 60000)
{
    const auto h = read_helper_line(line);
    if (!h)
        return 2;
    HANDLE game = reinterpret_cast<HANDLE>(static_cast<uintptr_t>(h->handle));
    const DWORD waited = WaitForSingleObject(game, wait_ms);
    CloseHandle(game);
    if (waited != WAIT_OBJECT_0) {
        restart_log(h->log, "restart: the game didn't end within " + std::to_string(wait_ms / 1000) +
                                " s; it wasn't started again");
        return 3;
    }
    // VODKA's own relaunch leaves this for the new game to wait on: not ours.
    SetEnvironmentVariableW(L"LARP_RELAUNCHED_FROM", nullptr);
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    std::wstring command = h->command;
    if (!CreateProcessW(h->app.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
                        h->cwd.empty() ? nullptr : h->cwd.c_str(), &si, &pi)) {
        restart_log(h->log, "restart: the game ended, and couldn't be started again (Windows error " +
                                std::to_string(GetLastError()) + "): " + utf8(h->app));
        return 4;
    }
    restart_log(h->log, "restart: the game ended and was started again (process " + std::to_string(pi.dwProcessId) +
                            "): " + utf8(leaf(h->app)));
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 0;
}

// Starts the helper (`program`, with `args` before the line) and hands it
// `process` (the game). False: `error` says why not.
bool start_restart_helper(const std::wstring& program, const std::wstring& args, HANDLE process, HelperLine h,
                          std::string* error)
{
    HANDLE inherited = nullptr;
    if (!DuplicateHandle(GetCurrentProcess(), process, GetCurrentProcess(), &inherited, SYNCHRONIZE, TRUE, 0)) {
        if (error)
            *error = "Windows error " + std::to_string(GetLastError());
        return false;
    }
    h.handle = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(inherited));
    // Only that handle goes to the helper, none of the game's others.
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    std::vector<uint8_t> list_bytes(size);
    auto* list = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(list_bytes.data());
    bool ok = InitializeProcThreadAttributeList(list, 1, 0, &size) &&
              UpdateProcThreadAttribute(list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, &inherited, sizeof inherited,
                                        nullptr, nullptr);
    DWORD failure = ok ? 0 : GetLastError();
    if (ok) {
        STARTUPINFOEXW si{};
        si.StartupInfo.cb = sizeof si;
        si.lpAttributeList = list;
        PROCESS_INFORMATION pi{};
        std::wstring command = L"\"" + program + L"\" " + args + helper_line(h);
        ok = CreateProcessW(program.c_str(), command.data(), nullptr, nullptr, TRUE,
                            EXTENDED_STARTUPINFO_PRESENT | CREATE_NO_WINDOW, nullptr, nullptr, &si.StartupInfo, &pi) !=
             0;
        if (ok) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
        } else {
            failure = GetLastError();
        }
        DeleteProcThreadAttributeList(list);
    }
    CloseHandle(inherited);
    if (!ok && error)
        *error = "Windows error " + std::to_string(failure);
    return ok;
}

// How the game was started, to start it again: through cmd with
// AmericasLauncher's AL_* line, else its program and command line.
HelperLine game_start(const std::wstring& log)
{
    HelperLine h;
    h.log = log;
    const std::wstring exe = [] {
        std::wstring path(32768, L'\0');
        const DWORD n = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        path.resize(n < path.size() ? n : 0);
        return path;
    }();
    h.cwd = parent(exe);
    if (!env_var(L"AL_EXE").empty() && !env_var(L"AL_LOG").empty()) {
        std::wstring shell = env_var(L"ComSpec");
        if (shell.empty()) {
            wchar_t system[MAX_PATH] = {};
            const UINT n = GetSystemDirectoryW(system, MAX_PATH);
            shell = std::wstring(system, n < MAX_PATH ? n : 0) + L"\\cmd.exe";
        }
        h.app = shell;
        h.command = L"\"" + shell + L"\" /d /c \"\"%AL_EXE%\" %AL_ARGS% >>\"%AL_LOG%\" 2>&1\"";
    } else {
        h.app = exe;
        h.command = GetCommandLineW();
    }
    return h;
}

} // namespace

// rundll32's entry for the helper: rundll32 "<ManageMods.asi>",RestartGame <line>
extern "C" __declspec(dllexport) void CALLBACK RestartGameW(HWND, HINSTANCE, LPWSTR line, int)
{
    run_restart_helper(line ? std::wstring(line) : std::wstring{});
}

namespace {

// VODKA's own settings (F10). From VODKA 0.8 on they answer the mouse as well
// as the keys and the pad, and while they are open VODKA keeps a window of
// its own, of the class VodkaSettingsInput, in the game's window, with the
// keyboard's focus. (It makes one when another window procedure sits on the
// game's window, as VISE's overlay's does.) None there, with an older VODKA
// too: no settings open as far as the page can tell, and it goes on as before.
constexpr wchar_t kVodkaSettingsClass[] = L"VodkaSettingsInput";

bool vodka_settings_in(HWND game)
{
    return game && IsWindow(game) && FindWindowExW(game, nullptr, kVodkaSettingsClass, nullptr) != nullptr;
}

} // namespace
