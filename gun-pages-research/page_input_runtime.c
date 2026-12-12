#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include "page_input.h"
#include "digit_selection.h"
extern unsigned gun_hud_page;
struct extended_gun_storage *allocator_routes_storage(void);
static struct gun_page_input input;
static const volatile BYTE *const battle_paused = (const volatile BYTE *)0x663608;
static const volatile WORD *const game_phase = (const volatile WORD *)0x66360a;

static BOOL gun_controls_active(void) {
    HWND foreground = GetForegroundWindow();
    DWORD owner_pid = 0;
    if (*game_phase != 4 || *battle_paused || !foreground) return FALSE;
    GetWindowThreadProcessId(foreground, &owner_pid);
    return owner_pid == GetCurrentProcessId();
}

void gun_page_input_tick(void) {
    if (!allocator_routes_storage()) gun_hud_page = 0;
    if (!gun_controls_active()) input.active = FALSE;
}

int gun_direct_selection(struct extended_gun_storage *storage, void *player,
                         const unsigned char digits[10]) {
    static const char upper_bank_keys[] = "QWERTYUIOP";
    enum { MIDDLE_BUTTON = 1u << 10 };
    if (!gun_controls_active()) {
        input.active = FALSE;
        return -1;
    }

    unsigned held = (GetAsyncKeyState(VK_MBUTTON) & 0x8000) ? MIDDLE_BUTTON : 0;
    for (unsigned i = 0; i < 10; ++i)
        if (GetAsyncKeyState(upper_bank_keys[i]) & 0x8000) held |= 1u << i;
    unsigned pressed = gun_page_input_update(&input, held, TRUE);
    if ((pressed & MIDDLE_BUTTON) && allocator_routes_storage()) gun_hud_page ^= 1;

    unsigned char letters[10];
    for (unsigned i = 0; i < 10; ++i) letters[i] = (pressed & (1u << i)) ? 2 : 0;
    int gun = gun_digit_selection(storage, player, 1, letters);
    if (gun < 0) gun = gun_digit_selection(storage, player, 0, digits);
    if (gun >= 0) gun_hud_page = (unsigned)gun / 10;
    return gun;
}
