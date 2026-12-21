} // namespace

namespace {

// The keys that work the page: the keys VODKA gives the menus' buttons
// (bindings.ini: A, B, X, Y, Menu and the D-pad), so the page answers what
// the game's menus answer, then the arrows, Enter, Space, Esc and Backspace
// where VODKA gives them nothing. A Menu key (Esc under VODKA) closes the
// page: the game closes its pause menu on that button even while the page is
// up.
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
                                              {VK_ESCAPE, kBack}, {VK_BACK, kBack}};
    for (const auto& k : plain)
        add(k.first, k.second);
    return keys;
}

// The keyboard's Back key, as the page names it: Esc, unless Esc closes the
// page (VODKA's Menu key); then Backspace.
std::string back_key_name(const std::vector<std::pair<uint32_t, Act>>& keys)
{
    for (const auto& k : keys) {
        if (k.first == VK_ESCAPE)
            return k.second == kBack ? "Esc" : "Backspace";
    }
    return "Esc";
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

// Left and right Shift, Ctrl and Alt as one key each (as bindings.ini names them).
uint32_t plain_vk(uint32_t vk)
{
    switch (vk) {
    case VK_LSHIFT: case VK_RSHIFT: return VK_SHIFT;
    case VK_LCONTROL: case VK_RCONTROL: return VK_CONTROL;
    case VK_LMENU: case VK_RMENU: return VK_MENU;
    default: return vk;
    }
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
