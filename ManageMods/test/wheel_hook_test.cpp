// wheel_hook_test.exe: checks the way ManageMods.asi counts the mouse's
// wheel (3.1.0): a WH_GETMESSAGE hook set by one thread (the overlay's) on
// another thread of the same process (the game window's), hMod NULL.
//  - wheel messages the window takes are counted once each, with their sign
//    (a loop that peeks without removing as well counts nothing twice);
//  - the window still gets every one of them (the hook changes nothing);
//  - removed from a thread other than the one that set it (shutdown), it
//    counts no more;
//  - and what happens when the thread that set it ends (it goes with it).
#include <windows.h>

#include <atomic>
#include <cstdio>
#include <thread>

namespace {

std::atomic<int> g_wheel{0};
std::atomic<bool> g_wheel_counts{false};

// As in ManageMods.asi.
LRESULT CALLBACK wheel_hook(int code, WPARAM removed, LPARAM data)
{
    if (code == HC_ACTION && removed == PM_REMOVE && data && g_wheel_counts.load(std::memory_order_relaxed)) {
        const MSG* m = reinterpret_cast<const MSG*>(data);
        if (m->message == WM_MOUSEWHEEL)
            g_wheel.fetch_add(GET_WHEEL_DELTA_WPARAM(m->wParam), std::memory_order_relaxed);
    }
    return CallNextHookEx(nullptr, code, removed, data);
}

int failures = 0;

void check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++failures;
}

std::atomic<int> g_window_saw{0};   // wheel messages the window's procedure got

LRESULT CALLBACK window_proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    if (m == WM_MOUSEWHEEL)
        g_window_saw.fetch_add(1);
    return DefWindowProcW(w, m, wp, lp);
}

bool wait_for(int saw, int ms)
{
    for (int i = 0; i < ms / 10; ++i) {
        if (g_window_saw.load() >= saw)
            return true;
        Sleep(10);
    }
    return g_window_saw.load() >= saw;
}

void post_wheel(HWND w, int delta)
{
    PostMessageW(w, WM_MOUSEWHEEL, MAKEWPARAM(0, static_cast<WORD>(static_cast<short>(delta))), MAKELPARAM(50, 50));
}

} // namespace

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    HWND window = nullptr;
    DWORD window_thread = 0;
    HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    std::thread ui([&] {
        WNDCLASSW wc{};
        wc.lpfnWndProc = &window_proc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"WheelHookTest";
        RegisterClassW(&wc);
        window = CreateWindowExW(0, wc.lpszClassName, L"wheel hook test", WS_OVERLAPPEDWINDOW, 0, 0, 200, 200,
                                 nullptr, nullptr, wc.hInstance, nullptr);
        window_thread = GetCurrentThreadId();
        SetEvent(ready);
        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            MSG peek;
            PeekMessageW(&peek, nullptr, 0, 0, PM_NOREMOVE);   // a peek that leaves the message there
        }
    });
    WaitForSingleObject(ready, 5000);
    check(window != nullptr && window_thread != 0, "a window on a thread of its own (the game's)");

    // The overlay thread sets the hook and stays (as the game's render thread does).
    HHOOK hook = nullptr;
    DWORD set_error = 0;
    HANDLE hooked = CreateEventW(nullptr, TRUE, FALSE, nullptr), done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    std::thread overlay([&] {
        hook = SetWindowsHookExW(WH_GETMESSAGE, &wheel_hook, nullptr, window_thread);
        set_error = GetLastError();
        g_wheel_counts.store(hook != nullptr);
        SetEvent(hooked);
        WaitForSingleObject(done, INFINITE);
    });
    WaitForSingleObject(hooked, 5000);
    if (!hook)
        std::printf("     SetWindowsHookExW failed: %lu\n", set_error);
    check(hook != nullptr, "the overlay thread sets the hook on the window's thread (hMod NULL)");

    post_wheel(window, 120);
    post_wheel(window, -240);
    post_wheel(window, 60);
    post_wheel(window, -120);
    const bool all = wait_for(4, 3000);
    Sleep(50);
    std::printf("     counted %d (window saw %d)\n", g_wheel.load(), g_window_saw.load());
    check(all && g_window_saw.load() == 4, "the window gets every wheel message (the hook changes none)");
    check(g_wheel.load() == -180, "each counted once, with its sign: 120 - 240 + 60 - 120 = -180");

    // Removed from another thread (the plugin's shutdown).
    g_wheel_counts.store(false);
    const BOOL removed = UnhookWindowsHookEx(hook);
    check(removed != FALSE, "removed from a thread other than the one that set it");
    post_wheel(window, 120);
    wait_for(5, 3000);
    Sleep(50);
    check(g_wheel.load() == -180, "and it counts no more");
    SetEvent(done);
    overlay.join();

    // Set by a thread that then ends: it goes with that thread.
    g_wheel.store(0);
    std::thread brief([&] {
        HHOOK h = SetWindowsHookExW(WH_GETMESSAGE, &wheel_hook, nullptr, window_thread);
        g_wheel_counts.store(h != nullptr);
    });
    brief.join();
    Sleep(50);
    post_wheel(window, 120);
    wait_for(6, 3000);
    Sleep(50);
    std::printf("     a hook whose thread ended counted %d\n", g_wheel.load());
    check(g_wheel.load() == 0, "a hook whose thread ended counts nothing (the overlay thread must outlive it)");

    PostMessageW(window, WM_CLOSE, 0, 0);
    PostThreadMessageW(window_thread, WM_QUIT, 0, 0);
    ui.join();
    std::printf("%s (%d failed)\n", failures ? "FAILED" : "all passed", failures);
    return failures ? 1 : 0;
}
