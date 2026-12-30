// ---------------------------------------- the start menu's door (3.4.0) ----
// Start Menu (a VODKA mod: its own menu over the game's start screen) opens
// the page from its Manage Mods row before the game has loaded, through the
// functions below (API 1). All are called on its one thread, only while its
// menu is up. VISE has loaded this plugin by then: the page finds the mods
// as it does in the game, and logs to VISE's log.

namespace {

// The pages Start Menu holds (one at a time, as it opens them).
std::vector<StartMenuPage*> g_start_pages;
// What the page turned on or off and the settings files it backed up, when
// VISE didn't load this plugin (shared with the game's page when it did).
std::shared_ptr<std::vector<std::wstring>> g_start_turned = std::make_shared<std::vector<std::wstring>>();
std::shared_ptr<std::vector<std::wstring>> g_start_backed_up = std::make_shared<std::vector<std::wstring>>();

StartMenuPage* start_page_of(void* handle)
{
    const auto it = std::find(g_start_pages.begin(), g_start_pages.end(), static_cast<StartMenuPage*>(handle));
    return it == g_start_pages.end() ? nullptr : *it;
}

// Opens a web page in the browser for Start Menu's window, on a thread of its
// own. False: not a web page.
bool open_link_for(const std::string& url, HWND owner)
{
    if (url.compare(0, 8, "https://") != 0)
        return false;
    const std::wstring wide = from_utf8(url);
    std::thread([wide, owner] {
        const HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        const HWND parent_window = owner && IsWindow(owner) ? owner : nullptr;
        const auto result = reinterpret_cast<INT_PTR>(
            ShellExecuteW(parent_window, L"open", wide.c_str(), nullptr, nullptr, SW_SHOWNORMAL));
        if (result <= 32)
            write_log(VISE_LOG_WARN, "the browser couldn't open " + utf8(wide) + " (" + std::to_string(result) + ")");
        if (SUCCEEDED(co))
            CoUninitialize();
    }).detach();
    return true;
}

// Save & Restart from the start menu: the restart helper waits for the game
// to end, then starts it the way it was started. Start Menu closes the game
// itself (no WM_CLOSE here) once the page says 2.
bool start_restart(const std::wstring& root, const std::wstring& self, std::string* error)
{
    const auto fail = [error](const std::string& why) {
        if (error)
            *error = why;
        return false;
    };
    if (self.empty())
        return fail("this plugin's file wasn't found");
    wchar_t system[MAX_PATH] = {};
    const UINT n = GetSystemDirectoryW(system, MAX_PATH);
    if (n == 0 || n >= MAX_PATH)
        return fail("Windows' folder wasn't found");
    const std::wstring log = root.empty() ? std::wstring{} : root + L"\\" + kOwnFolder + L"\\restart.log";
    const HelperLine start = game_start(log);
    std::string why;
    if (!start_restart_helper(std::wstring(system) + L"\\rundll32.exe", L"\"" + self + L"\",RestartGame ",
                              GetCurrentProcess(), start, &why))
        return fail("the restart helper couldn't start: " + why);
    restart_log(log, "restart: Save & Restart pressed in the start menu; Start Menu closes the game, and it starts "
                     "again once it has ended: " +
                         utf8(start.command));
    write_log(VISE_LOG_INFO, "Save & Restart from the start menu: Start Menu closes the game, and it starts again once "
                             "it has ended (" +
                                 (log.empty() ? std::string("no log") : "log: " + utf8(log)) + ")");
    return true;
}

StartMenuPage* open_start_page(int32_t flags, HWND owner)
{
    Plugin* p = g_plugin;
    const std::wstring self = p && !p->self.empty() ? p->self : plugin_path();
    const std::wstring root = p ? p->root : mods_root();
    const std::wstring runner = p && !p->runner.empty() ? p->runner : self.empty() ? std::wstring{} : parent(parent(self));
    Env env;
    env.layouts = keyboard_layouts();
    env.read = [](const std::wstring& path) { return read_file(path); };
    env.write = [](const std::wstring& path, const std::string& bytes, std::string* error) {
        return write_file(path, bytes, error);
    };
    env.log = [](const std::string& text) { write_log(VISE_LOG_INFO, text); };
    env.list = [](const std::wstring& folder) { return list_folder(folder); };
    const auto files = std::make_shared<const std::vector<std::wstring>>(loaded_files());
    env.loaded = [files](const std::wstring& path) { return is_loaded(*files, path); };
    env.version = [](const std::wstring& path) { return file_version(path); };
    env.size = [](const std::wstring& path) { return file_size(path); };
    env.head = [](const std::wstring& path, DWORD n) { return read_head(path, n); };
    env.tail = [](const std::wstring& path, DWORD n) { return read_tail(path, n); };
    env.move = [](const std::wstring& from, const std::wstring& to, std::string* error) {
        return move_path(from, to, error);
    };
    env.open_link = [owner](const std::string& url) { return open_link_for(url, owner); };
    env.restart = [root, self](std::string* error) { return start_restart(root, self, error); };
    if (!root.empty())
        env.backups = root + L"\\" + kOwnFolder + L"\\backups";
    env.backed_up = p ? p->backed_up : g_start_backed_up;
    env.turned = p ? p->turned : g_start_turned;
    if (p)
        env.off = p->off;   // 3.5.3: the script tick looks after them once the game has loaded
    // No scripts run before the game has loaded: Street Scene's settings are
    // saved to its file only, and its race script reads them as it starts.
    env.emit = [](const std::string&, const std::string&) {};
    env.street_rep = [] { return std::pair<std::string, std::string>{}; };
    env.vise_keys = vise_own_keys_in(runner, parent(self));   // 3.5.2: VISE's own keys (F4 opens its menu too)
    take_controls(env, runner, root, *files);
    Places at;
    at.user_mods = root;
    at.homes = settings_homes();
    const std::wstring exe_dir = parent(module_path(nullptr));
    if (!exe_dir.empty())
        at.runner_mods = exe_dir + L"\\mods";
    else if (!runner.empty())
        at.runner_mods = runner + L"\\mods";
    at.plugins = parent(self);
    at.self = leaf(self);
    if (p) {
        std::lock_guard<std::mutex> lock(p->mutex);
        at.turned = *p->turned;
    } else {
        at.turned = *g_start_turned;
    }
    if (!runner.empty()) {
        at.scripts = runner + L"\\scripts";
        at.vise_own = vise_own_plugins(read_file(runner + L"\\vise-bundle.json"));
        at.vise_log = read_head(runner + L"\\vise.log", 512 * 1024);
    } else {
        at.vise_own = vise_own_plugins(std::nullopt);
    }
    const double started = seconds();
    std::vector<ModRow> mods = find_mods(at, env);
    std::string names;
    for (const ModRow& m : mods)
        names += (names.empty() ? "" : ", ") + m.name + (m.version.empty() ? "" : " " + m.version) +
                 (!m.on ? " (off)" : m.running ? "" : " (not running)");
    char took[32];
    std::snprintf(took, sizeof took, "%.0f ms", (seconds() - started) * 1000.0);
    const std::size_t count = mods.size();
    auto s = std::make_unique<StartMenuPage>();
    const std::string keys_by = env.keys_by;
    start_page_open(*s, std::move(mods), root, std::move(env), (flags & 1) != 0, (flags & 2) == 0);
    s->page.mouse_swapped = GetSystemMetrics(SM_SWAPBUTTON) != 0;
    s->page.opened_at = seconds();   // (a double click on the menu's row is one: 3.10.0)
    write_log(VISE_LOG_INFO, "page opened from the start menu: " + std::to_string(count) + " mod(s) found in " + took +
                                 (names.empty() ? std::string{} : " (" + names + ")") +
                                 (keys_by.empty() ? std::string{} : "; the menus' keys are " + keys_by + "'s") +
                                 ((flags & 2) != 0 ? std::string(", no key hints") : std::string{}));
    g_start_pages.push_back(s.get());
    return s.release();
}

} // namespace

// The start menu's API's version: 1.
extern "C" __declspec(dllexport) int32_t ManageModsStartApi()
{
    return 1;
}

// How many mouse buttons ManageModsStartInput takes (3.9.0): the wheel's and
// the two at the side too, for a mod that takes any key. Builds before 3.9.0
// don't have this, and take every button but the left one for the right one.
extern "C" __declspec(dllexport) int32_t ManageModsStartButtons()
{
    return 5;
}

// Opens the page. flags: 1 = draw the game's Settings look over its own
// backdrop; 0 = the start menu's look over the picture handed to Draw.
// 2 (3.5.0, with either): no key hints at the foot. Builds before 3.5.0 take
// only flag 1 and draw the hints.
// menu_window: Start Menu's window, owning what the page opens (a GitHub
// page in the browser). Null: it couldn't open.
extern "C" __declspec(dllexport) void* ManageModsStartOpen(int32_t flags, void* menu_window)
{
    try {
        return open_start_page(flags, static_cast<HWND>(menu_window));
    } catch (...) {
        write_log(VISE_LOG_WARN, "the page couldn't open from the start menu");
        return nullptr;
    }
}

// An input from Start Menu's window (a StartInput: keys, the mouse).
// Not 0: the picture changed (draw it again).
extern "C" __declspec(dllexport) int32_t ManageModsStartInput(void* page, int32_t kind, int32_t a, int32_t b, int32_t c)
{
    StartMenuPage* s = start_page_of(page);
    if (!s)
        return 0;
    try {
        return start_input(*s, kind, a, b, c, seconds());
    } catch (...) {
        write_log(VISE_LOG_WARN, "the start menu's page couldn't take an input");
        return 0;
    }
}

// Draws the page over Start Menu's picture: BGRA, top down, `stride` bytes a
// row. 0: drawn.
extern "C" __declspec(dllexport) int32_t ManageModsStartDraw(void* page, uint8_t* bgra, int32_t w, int32_t h, int32_t stride)
{
    StartMenuPage* s = start_page_of(page);
    if (!s)
        return -1;
    try {
        return start_draw(*s, bgra, w, h, stride, seconds()) ? 0 : -1;
    } catch (...) {
        write_log(VISE_LOG_WARN, "the start menu's page couldn't be drawn");
        return -1;
    }
}

// 0: open; 1: closed (back to the menu); 2: Save & Restart (saved; the
// restart helper waits for the game to end: Start Menu closes the game).
extern "C" __declspec(dllexport) int32_t ManageModsStartState(void* page)
{
    StartMenuPage* s = start_page_of(page);
    return s ? start_state(*s) : 1;
}

// Lets the page go (changes not saved yet are dropped, as Cancel drops them).
extern "C" __declspec(dllexport) void ManageModsStartClose(void* page)
{
    StartMenuPage* s = start_page_of(page);
    if (!s)
        return;
    g_start_pages.erase(std::remove(g_start_pages.begin(), g_start_pages.end(), s), g_start_pages.end());
    try {
        const int state = start_state(*s);
        start_drop(*s);
        write_log(VISE_LOG_INFO, std::string("page closed from the start menu") +
                                     (state == 2 ? ": the game restarts" : state == 1 ? "" : " (as Cancel)"));
    } catch (...) {
    }
    delete s;
}
