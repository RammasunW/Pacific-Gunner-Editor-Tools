#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>

/* The native Escape handler at 0x4080f5 accepts interface states 0 and 9. */
static const volatile DWORD *const interface_state = (const volatile DWORD *)0x65a25c;
/* The battle update at 0x4a1574 runs the simulation only if pause is clear. */
static const volatile BYTE *const battle_paused = (const volatile BYTE *)0x663608;
static const volatile WORD *const game_phase = (const volatile WORD *)0x66360a;
/* Engine window returned by the getter at 0x408680. */
static HWND const volatile *const engine_window = (HWND const volatile *)0x690aac;
static WNDPROC original_window_proc;
static unsigned cursor_hide_calls;

#ifdef PG_D3D9_WRAPPER_TEST
static BOOL cursor_confined;
static RECT confined_area;
static BOOL (WINAPI *physical_screen_point)(HWND, POINT *);

static void release_cursor_confinement(void) {
    if (!cursor_confined) return;
    RECT current;
    if (GetClipCursor(&current) && EqualRect(&current, &confined_area))
        ClipCursor(NULL);
    cursor_confined = FALSE;
}

static void refresh_cursor_confinement(HWND window) {
    RECT client;
    if (!window || window != GetForegroundWindow() || IsIconic(window) ||
        !GetPropA(window, "PG.ScaledPresentation") || !GetClientRect(window, &client) ||
        IsRectEmpty(&client)) {
        release_cursor_confinement();
        return;
    }

    POINT start = {client.left, client.top};
    POINT end = {client.right, client.bottom};
    if (!ClientToScreen(window, &start) || !ClientToScreen(window, &end) ||
        (physical_screen_point && (!physical_screen_point(window, &start) ||
                                   !physical_screen_point(window, &end)))) {
        release_cursor_confinement();
        return;
    }
    RECT area = {start.x, start.y, end.x, end.y};
    RECT current;
    if (GetClipCursor(&current) && EqualRect(&current, &area)) return;
    if (ClipCursor(&area)) {
        confined_area = area;
        cursor_confined = TRUE;
    }
}
#endif

BOOL suppress_background_input_error(void) {
    HWND window = *engine_window;
    return window && GetForegroundWindow() != GetAncestor(window, GA_ROOT);
}

#ifdef PG_HIGH_SIMULATION_RATE
void toggle_frame_marker(void);
void toggle_layered_hud(void);
void toggle_render_cap(void);
void request_frame_capture(void);
void toggle_window_blit(void);
#endif

BOOL scaled_mission_active(void) {
    return *game_phase == 4 && !*battle_paused;
}

BOOL scaled_battle_loaded(void) {
    return *game_phase == 4;
}

BOOL scaled_battle_hud_visible(void) {
    /* The Options screen covers the full scene, including the HUD. */
    return scaled_battle_loaded() && *interface_state != 4;
}

static BOOL cursor_hidden(HWND window) {
    return window && scaled_mission_active() && GetAncestor(window, GA_ROOT) == GetForegroundWindow();
}

static void restore_cursor_count(void) {
    while (cursor_hide_calls) {
        ShowCursor(TRUE);
        cursor_hide_calls--;
    }
}

void __attribute__((thiscall)) draw_scaled_cursor(void *mouse, void *renderer) {
    typedef void (__attribute__((thiscall)) *draw_cursor_fn)(void *, void *);
    draw_cursor_fn draw = (draw_cursor_fn)(uintptr_t)0x449660;
    DWORD *sprite = (DWORD *)((unsigned char *)mouse + 0x10);
    DWORD original_sprite = *sprite;

    /* The original routine still updates pointer coordinates with no sprite. */
    if (scaled_mission_active()) *sprite = 0;
    draw(mouse, renderer);
    *sprite = original_sprite;
}

static LRESULT CALLBACK gameplay_window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
#ifdef PG_D3D9_WRAPPER_TEST
    if (wparam == VK_F11 && scaled_battle_loaded()) {
        if (message == WM_KEYDOWN) {
            extern void toggle_fps_readout(void);
            if (!(lparam & (1L << 30))) toggle_fps_readout();
            return 0;
        }
        if (message == WM_KEYUP) return 0;
    }
    BOOL deactivating = (message == WM_ACTIVATEAPP && !wparam) ||
                        (message == WM_ACTIVATE && LOWORD(wparam) == WA_INACTIVE) ||
                        message == WM_DESTROY;
    if (deactivating) release_cursor_confinement();
#endif
    if ((message == WM_ACTIVATEAPP && !wparam) || message == WM_DESTROY) restore_cursor_count();
#ifdef PG_HIGH_SIMULATION_RATE
    if (wparam >= VK_F5 && wparam <= VK_F9 && scaled_mission_active()) {
        if (message == WM_KEYDOWN) {
            if (!(lparam & (1L << 30))) {
                if (wparam == VK_F5) toggle_window_blit();
                else if (wparam == VK_F6) request_frame_capture();
                else if (wparam == VK_F7) toggle_render_cap();
                else if (wparam == VK_F8) toggle_layered_hud();
                else toggle_frame_marker();
            }
            return 0;
        }
        if (message == WM_KEYUP) return 0;
    }
#endif
    if (wparam == VK_F10 && (*interface_state == 0 || *interface_state == 9)) {
        if (message == WM_KEYDOWN || message == WM_SYSKEYDOWN) {
            /* The original procedure toggles pause on WM_CHAR, not WM_KEYDOWN. */
            if (!(lparam & (1L << 30)))
                return CallWindowProcA(original_window_proc, window, WM_CHAR, VK_ESCAPE, lparam);
            return 0;
        }
        if (message == WM_KEYUP || message == WM_SYSKEYUP) return 0;
    }
    if (message == WM_SETCURSOR && LOWORD(lparam) == HTCLIENT && cursor_hidden(window)) {
        SetCursor(NULL);
        return TRUE;
    }

    LRESULT result = CallWindowProcA(original_window_proc, window, message, wparam, lparam);
#ifdef PG_D3D9_WRAPPER_TEST
    if (!deactivating && (message == WM_ACTIVATEAPP || message == WM_ACTIVATE ||
                          message == WM_WINDOWPOSCHANGED))
        refresh_cursor_confinement(window);
#endif
    if (message == WM_MOUSEMOVE && cursor_hidden(window)) SetCursor(NULL);
    return result;
}

BOOL install_scaled_cursor(void) {
    HWND window = *engine_window;
    DWORD owner = 0;
    GetWindowThreadProcessId(window, &owner);
    if (owner != GetCurrentProcessId()) return FALSE;

    original_window_proc = (WNDPROC)GetWindowLongPtrA(window, GWLP_WNDPROC);
    if (!original_window_proc) return FALSE;
#ifdef PG_D3D9_WRAPPER_TEST
    physical_screen_point = (void *)GetProcAddress(GetModuleHandleA("user32.dll"),
                                                   "LogicalToPhysicalPointForPerMonitorDPI");
#endif
    return SetWindowLongPtrA(window, GWLP_WNDPROC, (LONG_PTR)gameplay_window_proc) != 0;
}

void refresh_scaled_cursor(void) {
    HWND window = *engine_window;
#ifdef PG_D3D9_WRAPPER_TEST
    refresh_cursor_confinement(window);
#endif
    POINT position;
    RECT client;
    CURSORINFO cursor = {sizeof cursor, 0, NULL, {0, 0}};
    if (!cursor_hidden(window) || !GetCursorPos(&position) ||
        !ScreenToClient(window, &position) || !GetClientRect(window, &client) ||
        !PtInRect(&client, position)) {
        restore_cursor_count();
        return;
    }

    if (!cursor_hide_calls || (GetCursorInfo(&cursor) && (cursor.flags & CURSOR_SHOWING))) {
        while (cursor_hide_calls < 16) {
            int count = ShowCursor(FALSE);
            cursor_hide_calls++;
            if (count < 0) break;
        }
    }
    SetCursor(NULL);
}
