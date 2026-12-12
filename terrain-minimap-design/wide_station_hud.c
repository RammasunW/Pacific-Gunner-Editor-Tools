#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../gun-pages-research/extended_storage.h"
#include "wide_layout.h"

enum { strip_height = 135, strip_top = wide_height - strip_height };
enum { idle_badge, red_badge, yellow_badge, green_badge };
struct station_display { BYTE badge, ammo, health; };
struct surface_description { DWORD format, type, usage, pool, size, samples, width, height; };
struct surface_lock { int pitch; void *pixels; };
typedef HRESULT (WINAPI *create_surface_fn)(void *, UINT, UINT, DWORD, void **);
typedef HRESULT (WINAPI *get_target_fn)(void *, void **);
typedef HRESULT (WINAPI *get_description_fn)(void *, struct surface_description *);
typedef HRESULT (WINAPI *lock_surface_fn)(void *, struct surface_lock *, const RECT *, DWORD);
typedef HRESULT (WINAPI *unlock_surface_fn)(void *);
typedef HRESULT (WINAPI *copy_surface_fn)(void *, void *, const RECT *, UINT, void *, const POINT *);
typedef ULONG (WINAPI *release_fn)(void *);
typedef void *(__cdecl *get_game_fn)(void);
typedef int (__attribute__((thiscall)) *get_station_value_fn)(void *, int);
typedef unsigned char (__attribute__((thiscall)) *station_active_fn)(void *, int);
typedef int (__attribute__((thiscall)) *get_selection_fn)(void *);

static HBITMAP artwork, badges[3][10], meters[10];
static HDC strip_dc, asset_dc;
static void *strip_pixels, *surface, *surface_device;
static struct station_display displayed[GUN_EXTENDED_COUNT];
static HFONT fps_font;
static int displayed_fps = -1;
static BOOL assets_ready, assets_attempted, upload_needed = TRUE;
BOOL wide_station_hud_active, wide_station_icon_drawing;
struct extended_gun_storage *allocator_routes_storage(void);
int fps_readout(void);

static void **methods(void *object) {
    return *(void ***)object;
}

static HBITMAP load_bitmap(const char *name, int width, int height) {
    char path[MAX_PATH];
    snprintf(path, sizeof path, "Resource\\ui\\%s", name);
    HBITMAP image = LoadImageA(NULL, path, IMAGE_BITMAP, 0, 0,
                               LR_LOADFROMFILE | LR_CREATEDIBSECTION);
    BITMAP dimensions;
    if (image && GetObjectA(image, sizeof dimensions, &dimensions) == sizeof dimensions &&
        dimensions.bmWidth == width && dimensions.bmHeight == height) return image;
    if (image) DeleteObject(image);
    return NULL;
}

static BOOL load_assets(void) {
    if (assets_attempted) return assets_ready;
    assets_attempted = TRUE;
    artwork = load_bitmap("ui_console2.bmp", wide_width, strip_height);
    if (!artwork) return FALSE;
    const char colors[] = "ryg";
    for (unsigned i = 0; i < 10; ++i) {
        char name[32];
        snprintf(name, sizeof name, "ui_meter_%02u.bmp", i + 1);
        if (!(meters[i] = load_bitmap(name, 7, 36))) return FALSE;
        for (unsigned color = 0; color < 3; ++color) {
            snprintf(name, sizeof name, "ui_gunnumber_%c%u.bmp", colors[color], (i + 1) % 10);
            if (!(badges[color][i] = load_bitmap(name, 40, 39))) return FALSE;
        }
    }
    BITMAPINFO info = {0};
    info.bmiHeader.biSize = sizeof info.bmiHeader;
    info.bmiHeader.biWidth = wide_width;
    info.bmiHeader.biHeight = -strip_height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    strip_dc = CreateCompatibleDC(NULL);
    asset_dc = CreateCompatibleDC(NULL);
    if (!strip_dc || !asset_dc) return FALSE;
    HBITMAP strip = CreateDIBSection(strip_dc, &info, DIB_RGB_COLORS, &strip_pixels, NULL, 0);
    if (!strip) return FALSE;
    SelectObject(strip_dc, strip);
    SetStretchBltMode(strip_dc, HALFTONE);
    SetBrushOrgEx(strip_dc, 0, 0, NULL);
    return assets_ready = TRUE;
}

static void paint_bitmap(HBITMAP image, int x, int y, int width, int height, int source_width, int source_height) {
    HGDIOBJ previous = SelectObject(asset_dc, image);
    StretchBlt(strip_dc, x, y, width, height, asset_dc, 0, 0, source_width, source_height, SRCCOPY);
    SelectObject(asset_dc, previous);
}

static void paint_strip(const struct station_display *stations, int fps) {
    paint_bitmap(artwork, 0, 0, wide_width, strip_height, wide_width, strip_height);
    for (unsigned i = 0; i < GUN_EXTENDED_COUNT; ++i) {
        const struct station_display *station = &stations[i];
        if (station->badge == idle_badge) continue;
        unsigned bank_slot = i % 10;
        int x = 72 * bank_slot + (i < 10 ? 248 : 974);
        paint_bitmap(badges[station->badge - 1][bank_slot], x, 0, 60, 59, 40, 39);
        if (station->ammo)
            paint_bitmap(meters[station->ammo - 1], x + 12, 66, 12, 59, 7, 36);
        if (station->health)
            paint_bitmap(meters[station->health - 1], x + 34, 66, 12, 59, 7, 36);
    }
    if (fps >= 0) {
        if (!fps_font)
            fps_font = CreateFontA(-23, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                   FIXED_PITCH | FF_MODERN, "Consolas");
        if (fps_font) {
            char text[24];
            if (fps) snprintf(text, sizeof text, "%d FPS", fps);
            else strcpy(text, "-- FPS");
            RECT panel = {52, 72, 181, 116};
            HGDIOBJ previous = SelectObject(strip_dc, fps_font);
            SetBkMode(strip_dc, TRANSPARENT);
            SetTextColor(strip_dc, RGB(21, 79, 28));
            DrawTextA(strip_dc, text, -1, &panel, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
            SelectObject(strip_dc, previous);
        }
    }
    GdiFlush();
}

static void read_stations(struct station_display *stations, void *game, void *player) {
    struct extended_gun_storage *storage = allocator_routes_storage();
    int selected = ((get_selection_fn)(uintptr_t)0x4018cf)(game);
    for (int i = 0; i < GUN_EXTENDED_COUNT; ++i) {
        const unsigned char *record = gun_storage_station(storage, game, i);
        if (!record || !((station_active_fn)(uintptr_t)0x402711)(player, i)) continue;
        int ammo = ((get_station_value_fn)(uintptr_t)0x403a8f)(player, i);
        float maximum = *(const float *)(record + 0x7c);
        float health = maximum > 0 ? *(const float *)(record + 0x80) / maximum : 0;
        stations[i].badge = i == selected ? green_badge : i < 10 ? red_badge : yellow_badge;
        if (ammo > 0) stations[i].ammo = ammo >= 90 ? 10 : ammo / 10 + 1;
        if (health > 0) stations[i].health = health >= 0.9f ? 10 : (int)(health * 10) + 1;
    }
}

BOOL draw_wide_station_hud(void *renderer, void *player) {
    wide_station_hud_active = FALSE;
    void *game = ((get_game_fn)(uintptr_t)0x403756)();
    if (!game || !player || !load_assets()) return FALSE;
    void *device = *(void **)((unsigned char *)renderer + 0xa8);
    if (!device) return FALSE;
    void *target = NULL;
    if (FAILED(((get_target_fn)methods(device)[32])(device, &target)) || !target) return FALSE;
    struct surface_description description;
    BOOL copied = FALSE;
    if (FAILED(((get_description_fn)methods(target)[8])(target, &description)) ||
        description.width != wide_width || description.height != wide_height ||
        description.format != 22) goto done;
    if (device != surface_device) {
        if (surface) ((release_fn)methods(surface)[2])(surface);
        surface = NULL;
        surface_device = device;
    }
    if (!surface) {
        if (FAILED(((create_surface_fn)methods(device)[27])(device, wide_width, strip_height,
                                                           description.format, &surface))) goto done;
        upload_needed = TRUE;
    }
    struct station_display stations[GUN_EXTENDED_COUNT] = {{0}};
    read_stations(stations, game, player);
    int fps = fps_readout();
    if (upload_needed || fps != displayed_fps || memcmp(stations, displayed, sizeof stations)) {
        upload_needed = TRUE;
        struct surface_lock locked;
        if (FAILED(((lock_surface_fn)methods(surface)[9])(surface, &locked, NULL, 0))) goto done;
        paint_strip(stations, fps);
        for (unsigned y = 0; y < strip_height; ++y)
            memcpy((char *)locked.pixels + y * locked.pitch,
                   (const DWORD *)strip_pixels + y * wide_width, wide_width * sizeof(DWORD));
        if (FAILED(((unlock_surface_fn)methods(surface)[10])(surface))) goto done;
        memcpy(displayed, stations, sizeof displayed);
        displayed_fps = fps;
        upload_needed = FALSE;
    }
    const POINT origin = {0, strip_top};
    const RECT area = {0, 0, wide_width, strip_height};
    copied = SUCCEEDED(((copy_surface_fn)methods(device)[28])(device, surface, &area, 1, target, &origin));
done:
    ((release_fn)methods(target)[2])(target);
    return wide_station_hud_active = copied;
}

void wide_station_label_position(unsigned label, float *x, float *y) {
    static const POINT centers[] = {{1783, 1054}, {1860, 1054}, {115, 987}};
    *x = (centers[label].x - wide_ui_left) / (float)wide_ui_width;
    *y = centers[label].y / (float)wide_height;
}
