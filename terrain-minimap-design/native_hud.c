#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifdef PG_WIDE_PRESENTATION
#include "wide_layout.h"
void invalidate_wide_menu_bars(void);
#endif
#ifdef PG_HIGH_SIMULATION_RATE
#include "simulation_trace.h"
BOOL scaled_mission_active(void);
static BOOL show_frame_marker;
static BOOL capture_frame_marker;
static DWORD capture_frame_at;
static BOOL use_window_blit;
static int previous_window_blit_result = -1;
/* Start with the Direct3D HUD to isolate the layered Windows overlays. */
static BOOL use_layered_hud;

void toggle_frame_marker(void) {
    show_frame_marker = !show_frame_marker;
}

void request_frame_capture(void) {
    capture_frame_marker = TRUE;
    capture_frame_at = GetTickCount() + 750;
}

void toggle_layered_hud(void) {
    use_layered_hud = !use_layered_hud;
    FILE *log = fopen("simulation-stall-120.log", "a");
    if (log) {
        fprintf(log, "%lu ms: layered HUD %s\n", (unsigned long)GetTickCount(),
                use_layered_hud ? "enabled" : "disabled");
        fclose(log);
    }
}

#ifdef PG_WIDE_PRESENTATION
enum { marker_center_x = 400 + wide_ui_left, frame_width = wide_width };
#else
enum { marker_center_x = 400, frame_width = 1440 };
#endif
static const RECT marker = {marker_center_x - 12, 8, marker_center_x + 12, 26};

static DWORD draw_frame_marker(void *device, void **vtable, BOOL capture) {
    typedef HRESULT (WINAPI *clear_fn)(void *, DWORD, const RECT *, DWORD, DWORD, float, DWORD);
    static const DWORD colors[] = {0xff00ffff, 0xffffa000};
    static HRESULT last_status;
    DWORD color = capture ? 0xffff00ff : colors[(GetTickCount() / 500) & 1];
    HRESULT status = ((clear_fn)vtable[36])(device, 1, &marker, 1, color, 1.0f, 0);
    if (FAILED(status) && status != last_status) {
        FILE *log = fopen("simulation-stall-120.log", "a");
        if (log) {
            fprintf(log, "%lu ms: frame marker failed: 0x%08lx\n",
                    (unsigned long)GetTickCount(), (unsigned long)status);
            fclose(log);
        }
    }
    last_status = status;
    return color;
}
#endif

/* The engine's window getter at 0x408680 returns this handle. */
static HWND const volatile *const engine_window = (HWND const volatile *)0x690aac;

#ifdef PG_HIGH_SIMULATION_RATE
struct back_buffer_description { DWORD format, type, usage, pool, size, multisample, width, height; };
struct back_buffer_lock { int pitch; void *bits; };
typedef HRESULT (WINAPI *get_buffer_fn)(void *, UINT, DWORD, void **);
typedef HRESULT (WINAPI *get_desc_fn)(void *, struct back_buffer_description *);
typedef HRESULT (WINAPI *lock_fn)(void *, struct back_buffer_lock *, const RECT *, DWORD);
typedef HRESULT (WINAPI *unlock_fn)(void *);
typedef ULONG (WINAPI *release_fn)(void *);

void toggle_window_blit(void) {
    use_window_blit = !use_window_blit;
    previous_window_blit_result = -1;
    FILE *log = fopen("simulation-stall-120.log", "a");
    if (log) {
        fprintf(log, "%lu ms: direct window copy %s\n", (unsigned long)GetTickCount(),
                use_window_blit ? "enabled" : "disabled");
        fclose(log);
    }
}

static void log_window_blit_result(BOOL painted) {
    if (painted == previous_window_blit_result) return;
    previous_window_blit_result = painted;
    FILE *log = fopen("simulation-stall-120.log", "a");
    if (log) {
        fprintf(log, "%lu ms: direct window copy %s\n", (unsigned long)GetTickCount(),
                painted ? "succeeded" : "failed, using Direct3D Present");
        fclose(log);
    }
}

static BOOL paint_window_frame(void *device, void **vtable) {
    HWND window = *engine_window;
    RECT client;
    if (!window || IsIconic(window) || !GetClientRect(window, &client) ||
        client.right <= 0 || client.bottom <= 0)
        return FALSE;
    void *buffer = NULL;
    if (FAILED(((get_buffer_fn)vtable[16])(device, 0, 0, &buffer)) || !buffer) return FALSE;
    void **methods = *(void ***)buffer;
    struct back_buffer_description description;
    struct back_buffer_lock locked;
    BOOL painted = FALSE;
    if (SUCCEEDED(((get_desc_fn)methods[8])(buffer, &description)) &&
        (description.format == 21 || description.format == 22) &&
        SUCCEEDED(((lock_fn)methods[9])(buffer, &locked, NULL, 0x10))) {
        HDC dc = GetDC(window);
        if (dc && locked.pitch > 0 && locked.pitch % 4 == 0 &&
            (DWORD)(locked.pitch / 4) >= description.width) {
            BITMAPINFO image = {0};
            image.bmiHeader.biSize = sizeof image.bmiHeader;
            image.bmiHeader.biWidth = locked.pitch / 4;
            image.bmiHeader.biHeight = -(LONG)description.height;
            image.bmiHeader.biPlanes = 1;
            image.bmiHeader.biBitCount = 32;
            image.bmiHeader.biCompression = BI_RGB;
            int lines = StretchDIBits(dc, 0, 0, client.right, client.bottom,
                                     0, 0, description.width, description.height, locked.bits,
                                     &image, DIB_RGB_COLORS, SRCCOPY);
            painted = lines > 0;
        }
        if (dc) ReleaseDC(window, dc);
        ((unlock_fn)methods[10])(buffer);
    }
    ((release_fn)methods[2])(buffer);
    return painted;
}

static void log_frame_capture(void *device, void **vtable, DWORD marker_color, HRESULT presented, BOOL blitted) {
    typedef HRESULT (WINAPI *get_target_fn)(void *, void **);
    struct back_buffer_lock locked;
    struct back_buffer_description description = {0};
    void *buffer = NULL, *target = NULL;
    DWORD pixel = 0;
    HRESULT status = ((get_buffer_fn)vtable[16])(device, 0, 0, &buffer);
    HRESULT target_status = ((get_target_fn)vtable[32])(device, &target);
    BOOL same_target = buffer && target == buffer;
    if (SUCCEEDED(status) && buffer) {
        void **methods = *(void ***)buffer;
        status = ((get_desc_fn)methods[8])(buffer, &description);
        if (SUCCEEDED(status)) {
            const RECT sample = {marker_center_x - 1, 16, marker_center_x, 17};
            status = ((lock_fn)methods[9])(buffer, &locked, &sample, 0x10);
            if (SUCCEEDED(status)) {
                /* The windowed device uses X8R8G8B8, but log other formats too. */
                if (description.format == 21 || description.format == 22)
                    memcpy(&pixel, locked.bits, 4);
                else if (description.format >= 23 && description.format <= 25)
                    memcpy(&pixel, locked.bits, 2);
                ((unlock_fn)methods[10])(buffer);
            }
        }
        ((release_fn)methods[2])(buffer);
    }
    if (target) ((release_fn)(*(void ***)target)[2])(target);

    COLORREF desktop = CLR_INVALID;
    HWND window = *engine_window;
    HWND foreground = GetForegroundWindow(), covering_window = NULL;
    RECT client;
    if (window && GetClientRect(window, &client)) {
        POINT position = {MulDiv(marker_center_x - 1, client.right, frame_width),
                          MulDiv(16, client.bottom, 1080)};
        if (ClientToScreen(window, &position)) {
            covering_window = WindowFromPoint(position);
            HDC screen = GetDC(NULL);
            if (screen) {
                desktop = GetPixel(screen, position.x, position.y);
                ReleaseDC(NULL, screen);
            }
        }
    }
    if (desktop != CLR_INVALID)
        desktop = (GetRValue(desktop) << 16) | (GetGValue(desktop) << 8) | GetBValue(desktop);

    FILE *log = fopen("simulation-stall-120.log", "a");
    if (log) {
        fprintf(log, "%lu ms: frame capture expected=%08lx backbuffer=%08lx format=%lu read=%08lx "
                     "desktop=%08lx delivery=%s status=%08lx render-target-match=%d target-query=%08lx "
                     "game=%p foreground=%p pixel-window=%p\n",
                (unsigned long)GetTickCount(), (unsigned long)marker_color, (unsigned long)pixel,
                (unsigned long)description.format, (unsigned long)status, (unsigned long)desktop,
                blitted ? "direct-copy" : "Present",
                (unsigned long)presented, same_target, (unsigned long)target_status,
                (void *)window, (void *)foreground, (void *)covering_window);
        fclose(log);
    }
}
#endif

struct hud_label {
    HWND window;
    RECT bounds;
    char text[16];
    DWORD color;
    BOOL visible, drawn;
};

enum { HUD_AMMO, HUD_ARMOR, HUD_SCORE, HUD_PAGE, HUD_LABEL_COUNT };
static struct hud_label labels[HUD_LABEL_COUNT];
enum { GUN_BUTTONS = 10, BUTTON_RED = 1, BUTTON_GREEN = 2 };
static struct {
    HWND window;
    RECT bounds;
    HBITMAP bitmaps[GUN_BUTTONS][2];
    unsigned char frame[GUN_BUTTONS], displayed[GUN_BUTTONS];
    BOOL visible, failed;
} buttons;
BOOL native_hud_frame_hook_installed;

extern unsigned gun_hud_page;
BOOL scaled_battle_loaded(void);
BOOL scaled_battle_hud_visible(void);
void refresh_scaled_cursor(void);
#ifdef PG_NATIVE_SCENE
void report_native_viewport(void *renderer, BOOL playing);
BOOL present_logical_menu(void *renderer);
void release_native_menu_images(void);
#endif

static BOOL hud_bounds(RECT logical, RECT *bounds) {
#ifdef PG_HIGH_SIMULATION_RATE
    if (!use_layered_hud) return FALSE;
#endif
    HWND window = *engine_window;
    RECT client;
    POINT origin = {0, 0};

    if (!native_hud_frame_hook_installed || !window || !scaled_battle_hud_visible() ||
        GetForegroundWindow() != GetAncestor(window, GA_ROOT) ||
        GetPropA(window, "PG.ScaledPresentation") == NULL ||
        !GetClientRect(window, &client) || !ClientToScreen(window, &origin) ||
        client.right < 800 || client.bottom < 600) return FALSE;

#ifdef PG_WIDE_PRESENTATION
    client = wide_client_ui(client);
#endif
    bounds->left = origin.x + client.left + MulDiv(client.right - client.left, logical.left, 800);
    bounds->right = origin.x + client.left + MulDiv(client.right - client.left, logical.right, 800);
    bounds->top = origin.y + MulDiv(client.bottom, logical.top, 600);
    bounds->bottom = origin.y + MulDiv(client.bottom, logical.bottom, 600);
    return TRUE;
}

static HWND create_hud_window(void) {
    return CreateWindowExA(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
                           "STATIC", "", WS_POPUP, 0, 0, 0, 0,
                           *engine_window, NULL, GetModuleHandleA(NULL), NULL);
}

static BOOL paint_label(HWND window, RECT bounds, const char *text, DWORD color, int font_height) {
    int width = bounds.right - bounds.left;
    int height = bounds.bottom - bounds.top;
    BITMAPINFO bitmap = {0};
    DWORD *pixels = NULL;
    HDC dc = CreateCompatibleDC(NULL);
    BOOL painted = FALSE;
    if (!dc) return FALSE;

    bitmap.bmiHeader.biSize = sizeof bitmap.bmiHeader;
    bitmap.bmiHeader.biWidth = width;
    bitmap.bmiHeader.biHeight = -height;
    bitmap.bmiHeader.biPlanes = 1;
    bitmap.bmiHeader.biBitCount = 32;
    bitmap.bmiHeader.biCompression = BI_RGB;
    HBITMAP dib = CreateDIBSection(dc, &bitmap, DIB_RGB_COLORS, (void **)&pixels, NULL, 0);
    HFONT font = CreateFontA(-font_height, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                            ANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN, "Consolas");

    if (dib && font) {
        HGDIOBJ previous_bitmap = SelectObject(dc, dib);
        HGDIOBJ previous_font = SelectObject(dc, font);
        RECT area = {0, 0, width, height};
        POINT origin = {0, 0}, destination = {bounds.left, bounds.top};
        SIZE size = {width, height};
        BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
        size_t count = (size_t)width * height;

        memset(pixels, 0, count * sizeof *pixels);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        DrawTextA(dc, text, -1, &area, DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX);
        GdiFlush();
        for (size_t i = 0; i < count; i++) {
            DWORD alpha = pixels[i] & 0xff;
            DWORD red = ((color >> 16) & 0xff) * alpha / 255;
            DWORD green = ((color >> 8) & 0xff) * alpha / 255;
            DWORD blue = (color & 0xff) * alpha / 255;
            pixels[i] = (alpha << 24) | (red << 16) | (green << 8) | blue;
        }
        painted = UpdateLayeredWindow(window, NULL, &destination, &size, dc, &origin, 0, &blend, ULW_ALPHA);
        SelectObject(dc, previous_font);
        SelectObject(dc, previous_bitmap);
    }
    if (font) DeleteObject(font);
    if (dib) DeleteObject(dib);
    DeleteDC(dc);
    return painted;
}

static void hide_label(struct hud_label *label) {
    if (label->visible) ShowWindow(label->window, SW_HIDE);
    label->visible = FALSE;
}

static BOOL draw_label(unsigned index, const char *text, DWORD color) {
    static const RECT regions[HUD_LABEL_COUNT] = {
        {685, 571, 723, 597}, /* ammo, centered at 704, 584 */
        {737, 571, 775, 597}, /* armor, centered at 756, 584 */
        {15, 526, 129, 552},  /* score, centered at 72, 539 */
        {20, 557, 140, 595},  /* page, centered at 80, 576 */
    };
    struct hud_label *label = &labels[index];
    const RECT *region = &regions[index];
    RECT bounds;
    if (!hud_bounds(*region, &bounds)) return FALSE;

    if (!label->window) {
        label->window = create_hud_window();
        if (!label->window) return FALSE;
    }
    if (!EqualRect(&bounds, &label->bounds) || label->color != color || strcmp(label->text, text)) {
        int font_height = MulDiv(bounds.bottom - bounds.top, index == HUD_PAGE ? 23 : 17,
                                region->bottom - region->top);
        /* Keep unusually long counts centered and inside the display. */
        int fit_height = MulDiv(bounds.right - bounds.left, 5, (int)strlen(text) * 3);
        if (font_height > fit_height) font_height = fit_height;
        if (!paint_label(label->window, bounds, text, color, font_height)) {
            hide_label(label);
            return FALSE;
        }
        label->bounds = bounds;
        label->color = color;
        memcpy(label->text, text, strlen(text) + 1);
    }
    if (!label->visible) ShowWindow(label->window, SW_SHOWNOACTIVATE);
    label->visible = label->drawn = TRUE;
    return TRUE;
}

BOOL draw_native_page_caption(void) {
    return draw_label(HUD_PAGE, gun_hud_page ? "PAGE 2/2" : "PAGE 1/2", 0x00ff00);
}

BOOL draw_native_hud_number(unsigned index, const char *text, const float *bgr) {
    DWORD color = 0x00ff00;
    const char *end = memchr(text, 0, sizeof labels[0].text);
    if (!end || end == text) return FALSE;
    if (index != HUD_SCORE) {
        color = ((DWORD)(bgr[2] * 255.0f) << 16) |
                ((DWORD)(bgr[1] * 255.0f) << 8) |
                (DWORD)(bgr[0] * 255.0f);
    }
    return draw_label(index, text, color);
}

static const RECT button_row = {165, 510, 637, 549};

BOOL draw_native_gun_button(unsigned slot, unsigned variant) {
    RECT bounds;
    if (slot >= GUN_BUTTONS || (variant != 0 && variant != 2) ||
        buttons.failed || !hud_bounds(button_row, &bounds)) return FALSE;

    unsigned color = variant == 2 ? BUTTON_GREEN : BUTTON_RED;
    HBITMAP *bitmap = &buttons.bitmaps[slot][color - 1];
    if (!*bitmap) {
        char path[MAX_PATH];
        snprintf(path, sizeof path, "Resource\\ui\\ui_gunnumber_%c%u.bmp",
                 color == BUTTON_GREEN ? 'g' : 'r', (slot + 1) % 10);
        *bitmap = LoadImageA(NULL, path, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE | LR_CREATEDIBSECTION);
        if (!*bitmap) return FALSE;
    }
    if (!buttons.window) buttons.window = create_hud_window();
    if (!buttons.window) return FALSE;
    buttons.frame[slot] = color;
    return TRUE;
}

static BOOL paint_button_row(RECT bounds) {
    int width = bounds.right - bounds.left, height = bounds.bottom - bounds.top;
    HDC dc = CreateCompatibleDC(NULL), source = CreateCompatibleDC(NULL);
    BITMAPINFO info = {0};
    DWORD *pixels = NULL;
    BOOL painted = FALSE;
    info.bmiHeader.biSize = sizeof info.bmiHeader;
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    HBITMAP dib = dc ? CreateDIBSection(dc, &info, DIB_RGB_COLORS, (void **)&pixels, NULL, 0) : NULL;

    if (dib && source) {
        HGDIOBJ previous = SelectObject(dc, dib);
        int left[GUN_BUTTONS], right[GUN_BUTTONS];
        memset(pixels, 0, (size_t)width * height * sizeof *pixels);
        SetStretchBltMode(dc, HALFTONE);
        SetBrushOrgEx(dc, 0, 0, NULL);
        for (unsigned i = 0; i < GUN_BUTTONS; ++i) {
            left[i] = MulDiv(width, 48 * i, 472);
            right[i] = MulDiv(width, 48 * i + 40, 472);
            if (buttons.frame[i]) {
                HGDIOBJ old = SelectObject(source, buttons.bitmaps[i][buttons.frame[i] - 1]);
                StretchBlt(dc, left[i], 0, right[i] - left[i], height, source, 0, 0, 40, 39, SRCCOPY);
                SelectObject(source, old);
            }
        }
        GdiFlush();
        for (unsigned i = 0; i < GUN_BUTTONS; ++i) {
            if (!buttons.frame[i]) continue;
            for (int y = 0; y < height; ++y)
                for (int x = left[i]; x < right[i]; ++x) pixels[y * width + x] |= 0xff000000;
        }
        POINT origin = {0, 0}, destination = {bounds.left, bounds.top};
        SIZE size = {width, height};
        BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
        painted = UpdateLayeredWindow(buttons.window, NULL, &destination, &size, dc, &origin, 0, &blend, ULW_ALPHA);
        SelectObject(dc, previous);
    }
    if (dib) DeleteObject(dib);
    if (source) DeleteDC(source);
    if (dc) DeleteDC(dc);
    return painted;
}

static void present_button_row(void) {
    static const unsigned char empty[GUN_BUTTONS];
    RECT bounds;
    if (buttons.window && !buttons.failed && memcmp(buttons.frame, empty, sizeof empty) &&
        hud_bounds(button_row, &bounds)) {
        if (!EqualRect(&bounds, &buttons.bounds) || memcmp(buttons.frame, buttons.displayed, sizeof empty)) {
            buttons.failed = !paint_button_row(bounds);
            buttons.bounds = bounds;
            memcpy(buttons.displayed, buttons.frame, sizeof empty);
        }
        if (!buttons.failed && !buttons.visible) {
            ShowWindow(buttons.window, SW_SHOWNOACTIVATE);
            buttons.visible = TRUE;
        }
    } else if (buttons.visible) {
        ShowWindow(buttons.window, SW_HIDE);
        buttons.visible = FALSE;
    }
    memset(buttons.frame, 0, sizeof buttons.frame);
}

unsigned char __attribute__((thiscall)) present_scaled_frame(void *renderer) {
#ifdef PG_D3D9_WRAPPER_TEST
    extern void profile_d3d9_frame(void);
    extern BOOL wide_station_hud_active;
    profile_d3d9_frame();
    wide_station_hud_active = FALSE;
#endif
    typedef unsigned char (__attribute__((thiscall)) *present_fn)(void *);
    present_fn present = (present_fn)(uintptr_t)0x40e200;
    refresh_scaled_cursor();
    for (unsigned i = 0; i < HUD_LABEL_COUNT; ++i) {
        if (!labels[i].drawn) hide_label(&labels[i]);
        labels[i].drawn = FALSE;
    }
    present_button_row();
#ifdef PG_NATIVE_SCENE
    BOOL battle_loaded = scaled_battle_loaded();
    report_native_viewport(renderer, battle_loaded);
    if (!battle_loaded) {
        release_native_menu_images();
        return present_logical_menu(renderer) != FALSE;
    }
#ifdef PG_WIDE_PRESENTATION
    invalidate_wide_menu_bars();
#endif
#endif
#ifdef PG_HIGH_SIMULATION_RATE
    if (scaled_mission_active()) {
        typedef HRESULT (WINAPI *device_present_fn)(void *, const RECT *, const RECT *, HWND, const RGNDATA *);
        void *device = *(void **)((unsigned char *)renderer + 0xa8);
        void **vtable = *(void ***)device;
        BOOL capture = capture_frame_marker && (LONG)(GetTickCount() - capture_frame_at) >= 0;
        DWORD marker_color = 0;
        if (show_frame_marker || capture_frame_marker)
            marker_color = draw_frame_marker(device, vtable, capture_frame_marker);
        set_simulation_phase(SIM_PRESENT);
        int64_t start = begin_draw_section();
        BOOL blitted = use_window_blit && paint_window_frame(device, vtable);
        HRESULT status = blitted ? S_OK : ((device_present_fn)vtable[15])(device, NULL, NULL, NULL, NULL);
        end_draw_section(DRAW_PRESENT, start);
        set_simulation_phase(SIM_DRAW);
        if (use_window_blit) log_window_blit_result(blitted);
        if (blitted) trace_mission_window_copy();
        else trace_mission_present(status);
        if (capture) {
            capture_frame_marker = FALSE;
            log_frame_capture(device, vtable, marker_color, status, blitted);
        }
        return SUCCEEDED(status);
    }
#endif
    unsigned char result = present(renderer);
#ifdef PG_HIGH_FRAME_RATE
    extern void sample_high_rate_present(BOOL success);
    sample_high_rate_present(result != 0);
#endif
    return result;
}
