// A stand-in for Manage Mods' start-menu page (ManageMods.asi's exports, API
// 1), for start_menu_test's "mods" flows only: it draws a green box over the
// menu's picture and a white square where the pointer was, keeps count of
// what it is told, and closes on what the tests press:
//   O, or the controller's B: closed (as Ok or Back);
//   Q, or the controller's Y: Save & Restart.
// Built by build.cmd as test\standin\ManageMods.asi.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <xinput.h>

#include <cstdint>

namespace {

struct Page {
    int32_t flags = 0;
    void* window = nullptr;
    int32_t state = 0;
};

}   // namespace

extern "C" {

// What the stand-in was told, read by the tests (GetProcAddress "g_standin").
struct StandInLog {
    int32_t api_version;   // what ManageModsStartApi answers; a test may change it
    int32_t opened, closed, draws, draw_w, draw_h;
    int32_t last_flags;
    void* last_window;
    int32_t key_downs, key_ups, last_key, last_mods, last_repeat, enter_downs, enter_ups;
    int32_t moves, last_x, last_y;
    int32_t button_downs, button_ups, last_button;
    int32_t wheel_notches, wheel_x, wheel_y;
    int32_t pad_calls, pad_held_calls, last_pad_buttons, last_lx, last_ly;
    int32_t buttons;   // what ManageModsStartButtons answers; 0: as without it (before 3.9.0)
    int32_t aways;     // told that the menu's window lost the keyboard (3.9.0)
};

__declspec(dllexport) StandInLog g_standin = {1};

__declspec(dllexport) int32_t ManageModsStartApi()
{
    return g_standin.api_version;
}

__declspec(dllexport) int32_t ManageModsStartButtons()
{
    return g_standin.buttons;
}

__declspec(dllexport) void* ManageModsStartOpen(int32_t flags, void* menu_window)
{
    ++g_standin.opened;
    g_standin.last_flags = flags;
    g_standin.last_window = menu_window;
    return new Page{flags, menu_window, 0};
}

__declspec(dllexport) int32_t ManageModsStartInput(void* page, int32_t kind, int32_t a, int32_t b, int32_t c)
{
    Page* p = static_cast<Page*>(page);
    StandInLog& s = g_standin;
    switch (kind) {
    case 1:   // key down
        ++s.key_downs;
        s.last_key = a;
        s.last_mods = b;
        s.last_repeat = c;
        if (a == VK_RETURN)
            ++s.enter_downs;
        if (a == 'O')
            p->state = 1;
        if (a == 'Q')
            p->state = 2;
        return 1;
    case 2:   // key up
        ++s.key_ups;
        if (a == VK_RETURN)
            ++s.enter_ups;
        return 0;
    case 3:   // the pointer moved
        ++s.moves;
        s.last_x = a;
        s.last_y = b;
        return 1;
    case 4:   // a button down
        ++s.button_downs;
        s.last_button = c;
        s.last_x = a;
        s.last_y = b;
        return 1;
    case 5:   // a button up
        ++s.button_ups;
        s.last_button = c;
        return 1;
    case 6:   // the wheel
        s.wheel_notches += a;
        s.wheel_x = b;
        s.wheel_y = c;
        return 1;
    case 7:   // the controllers
        ++s.pad_calls;
        if (a)
            ++s.pad_held_calls;
        s.last_pad_buttons = a;
        s.last_lx = b;
        s.last_ly = c;
        if (a & XINPUT_GAMEPAD_B)
            p->state = 1;
        if (a & XINPUT_GAMEPAD_Y)
            p->state = 2;
        return 0;
    case 8:   // the menu's window lost the keyboard
        ++s.aways;
        return 0;
    default:
        return 0;
    }
}

__declspec(dllexport) int32_t ManageModsStartDraw(void* page, uint8_t* bgra, int32_t w, int32_t h, int32_t stride)
{
    (void)page;
    ++g_standin.draws;
    g_standin.draw_w = w;
    g_standin.draw_h = h;
    for (int32_t y = h / 4; y < h * 3 / 4; ++y) {
        uint8_t* p = bgra + static_cast<size_t>(y) * stride + static_cast<size_t>(w / 4) * 4;
        for (int32_t x = w / 4; x < w * 3 / 4; ++x, p += 4) {
            p[0] = 60;
            p[1] = 160;
            p[2] = 20;
        }
    }
    for (int32_t y = g_standin.last_y - 4; y <= g_standin.last_y + 4; ++y)
        for (int32_t x = g_standin.last_x - 4; x <= g_standin.last_x + 4; ++x)
            if (x >= 0 && y >= 0 && x < w && y < h) {
                uint8_t* p = bgra + static_cast<size_t>(y) * stride + static_cast<size_t>(x) * 4;
                p[0] = p[1] = p[2] = 255;
            }
    return 0;
}

__declspec(dllexport) int32_t ManageModsStartState(void* page)
{
    return static_cast<Page*>(page)->state;
}

__declspec(dllexport) void ManageModsStartClose(void* page)
{
    ++g_standin.closed;
    delete static_cast<Page*>(page);
}

}   // extern "C"
