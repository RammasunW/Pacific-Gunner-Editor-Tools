#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifdef PG_HIGH_SIMULATION_RATE
#include "simulation_trace.h"
#endif
#ifdef PG_WIDE_PRESENTATION
#include "wide_layout.h"
#endif

BOOL scaled_battle_loaded(void);
BOOL scaled_mission_active(void);

#ifdef PG_WIDE_PRESENTATION
static HWND const volatile *const engine_window = (HWND const volatile *)0x690aac;
static BOOL wide_menu_bars_dirty = TRUE;

void invalidate_wide_menu_bars(void) {
    wide_menu_bars_dirty = TRUE;
}

void map_wide_menu_mouse(void *mouse) {
    HWND window = *engine_window;
    POINT position;
    RECT client;
    if (scaled_mission_active() || !window || !GetClientRect(window, &client) ||
        !GetCursorPos(&position) || !ScreenToClient(window, &position)) return;
    RECT ui = wide_client_ui(client);
    if (ui.right <= ui.left || ui.bottom <= ui.top) return;
    *(float *)((unsigned char *)mouse + 0x14) = (float)(position.x - ui.left) / (ui.right - ui.left);
    *(float *)((unsigned char *)mouse + 0x18) = (float)(position.y - ui.top) / (ui.bottom - ui.top);
}
#endif

struct image_description {
    DWORD format, type, usage, pool, size, multisample, width, height;
};
struct locked_image { int pitch; void *pixels; };
struct menu_image { void *surface; unsigned width, height; DWORD format; };
static struct menu_image menu_images[8];
static unsigned next_menu_image;
static void *menu_device;

static void **methods(void *object) {
    return *(void ***)object;
}

#ifdef PG_WIDE_PRESENTATION
typedef HRESULT (WINAPI *set_transform_fn)(void *, DWORD, const float *);
typedef HRESULT (WINAPI *get_transform_fn)(void *, DWORD, float *);
static struct {
    void *device;
    float original[16], widened[16];
    BOOL applied;
} wide_projection;

static BOOL projection_is_wide(void *device, const float matrix[16]) {
    return wide_projection.device == device && wide_projection.applied &&
           !memcmp(matrix, wide_projection.widened, sizeof wide_projection.widened);
}

HRESULT WINAPI set_wide_projection(void *device, DWORD kind, const float *matrix) {
    set_transform_fn apply = (set_transform_fn)methods(device)[37];
    if (!matrix || !scaled_battle_loaded() || matrix[11] == 0.0f || matrix[15] != 0.0f ||
        projection_is_wide(device, matrix))
        return apply(device, kind, matrix);
    wide_projection.device = device;
    memcpy(wide_projection.original, matrix, sizeof wide_projection.original);
    memcpy(wide_projection.widened, matrix, sizeof wide_projection.widened);
    /* Keep vertical scale and depth. The extra pixels are entirely horizontal. */
    for (unsigned i = 0; i < 16; i += 4)
        wide_projection.widened[i] *= (float)wide_ui_width / wide_width;
    HRESULT status = apply(device, kind, wide_projection.widened);
    wide_projection.applied = SUCCEEDED(status);
    return status;
}

unsigned char __attribute__((thiscall)) begin_wide_scene(void *renderer) {
    typedef unsigned char (__attribute__((thiscall)) *begin_scene_fn)(void *);
    begin_scene_fn begin = (begin_scene_fn)(uintptr_t)0x40df50;
    unsigned char result = begin(renderer);
    if (!result) return result;

    void *device = *(void **)((unsigned char *)renderer + 0xa8);
    if (!device) return result;
#ifdef PG_D3D9_WRAPPER_TEST
    extern void install_d3d9_profile(void *);
    install_d3d9_profile(device);
#endif
    void **vtable = methods(device);
    float projection[16];
    if (FAILED(((get_transform_fn)vtable[38])(device, 3, projection))) return result;
    if (scaled_battle_loaded()) {
        /* A camera matrix created before the DLL loaded can still be in use. */
        if (!projection_is_wide(device, projection)) set_wide_projection(device, 3, projection);
        static BOOL reported;
        if (!reported) {
            float active[16];
            if (SUCCEEDED(((get_transform_fn)vtable[38])(device, 3, active))) {
                FILE *log = fopen("terrain-minimap.log", "a");
                if (log) {
                    fprintf(log, "Wide battlefield projection: X %.6f, Y %.6f, WZ %.6f, WW %.6f, widened %d\n",
                            active[0], active[5], active[11], active[15], projection_is_wide(device, active));
                    fclose(log);
                    reported = TRUE;
                }
            }
        }
    } else if (projection_is_wide(device, projection)) {
        ((set_transform_fn)vtable[37])(device, 3, wide_projection.original);
        wide_projection.applied = FALSE;
    }
    return result;
}
#endif

static void release_surface(void *surface) {
    typedef ULONG (WINAPI *release_fn)(void *);
    if (surface) ((release_fn)methods(surface)[2])(surface);
}

void release_native_menu_images(void) {
    for (unsigned i = 0; i < sizeof menu_images / sizeof menu_images[0]; ++i) {
        release_surface(menu_images[i].surface);
        menu_images[i].surface = NULL;
    }
    menu_device = NULL;
    next_menu_image = 0;
}

static void *menu_image(void *device, unsigned width, unsigned height, DWORD format) {
    typedef HRESULT (WINAPI *create_surface_fn)(void *, unsigned, unsigned, DWORD, void **);
    if (menu_device != device) {
        release_native_menu_images();
        menu_device = device;
    }
    for (unsigned i = 0; i < sizeof menu_images / sizeof menu_images[0]; ++i) {
        struct menu_image *image = &menu_images[i];
        if (image->surface && image->width == width && image->height == height && image->format == format)
            return image->surface;
    }
    struct menu_image *image = &menu_images[next_menu_image++ % (sizeof menu_images / sizeof menu_images[0])];
    release_surface(image->surface);
    *image = (struct menu_image){NULL, width, height, format};
    if (FAILED(((create_surface_fn)methods(device)[27])(device, width, height, format, &image->surface)))
        return NULL;
    return image->surface;
}

static BOOL enlarge_menu_image(void *target, unsigned width, unsigned height, void *source, RECT rect,
                               unsigned pixel_size) {
    typedef HRESULT (WINAPI *lock_fn)(void *, struct locked_image *, const RECT *, DWORD);
    typedef HRESULT (WINAPI *unlock_fn)(void *);
    struct locked_image input, output;
    unsigned source_width = rect.right - rect.left, source_height = rect.bottom - rect.top;
    unsigned x_offsets[1440];
    if (FAILED(((lock_fn)methods(source)[9])(source, &input, &rect, 0x10))) return FALSE;
    if (FAILED(((lock_fn)methods(target)[9])(target, &output, NULL, 0))) {
        ((unlock_fn)methods(source)[10])(source);
        return FALSE;
    }
    for (unsigned x = 0; x < width; ++x) x_offsets[x] = x * source_width / width;
    for (unsigned y = 0; y < height; ++y) {
        unsigned char *row = (unsigned char *)input.pixels + (y * source_height / height) * input.pitch;
        unsigned char *destination = (unsigned char *)output.pixels + y * output.pitch;
        if (pixel_size == 4) {
            for (unsigned x = 0; x < width; ++x)
                ((DWORD *)destination)[x] = ((const DWORD *)row)[x_offsets[x]];
        } else {
            for (unsigned x = 0; x < width; ++x)
                ((WORD *)destination)[x] = ((const WORD *)row)[x_offsets[x]];
        }
    }
    ((unlock_fn)methods(target)[10])(target);
    ((unlock_fn)methods(source)[10])(source);
    return TRUE;
}

HRESULT WINAPI copy_native_menu_image(void *device, void *source, const RECT *rect, unsigned count,
                                       void *destination, const POINT *point) {
    typedef HRESULT (WINAPI *copy_fn)(void *, void *, const RECT *, unsigned, void *, const POINT *);
    typedef HRESULT (WINAPI *get_desc_fn)(void *, struct image_description *);
    copy_fn copy = (copy_fn)methods(device)[28];
    if (scaled_battle_loaded() && !scaled_mission_active() && count == 1 && rect && point &&
        rect->right > rect->left && rect->bottom > rect->top) {
        struct image_description description;
        if (SUCCEEDED(((get_desc_fn)methods(source)[8])(source, &description))) {
            POINT scaled = {MulDiv(point->x, 1440, 800), MulDiv(point->y, 1080, 600)};
            int width = MulDiv(point->x + rect->right - rect->left, 1440, 800) - scaled.x;
            int height = MulDiv(point->y + rect->bottom - rect->top, 1080, 600) - scaled.y;
            unsigned pixel_size = 0;
            if (description.format == 21 || description.format == 22) pixel_size = 4;
            if (description.format >= 23 && description.format <= 25) pixel_size = 2;
            if (pixel_size && scaled.x >= 0 && scaled.y >= 0 && width > 0 && height > 0 &&
                scaled.x + width <= 1440 && scaled.y + height <= 1080) {
                void *image = menu_image(device, width, height, description.format);
                if (image && enlarge_menu_image(image, width, height, source, *rect, pixel_size)) {
                    const RECT full_image = {0, 0, width, height};
#ifdef PG_WIDE_PRESENTATION
                    scaled.x += wide_ui_left;
#endif
                    HRESULT result = copy(device, image, &full_image, 1, destination, &scaled);
                    if (SUCCEEDED(result)) return result;
                }
            }
        }
    }
#ifdef PG_HIGH_SIMULATION_RATE
    int64_t start = begin_draw_section();
    HRESULT result = copy(device, source, rect, count, destination, point);
    end_draw_section(DRAW_SURFACE_COPY, start);
    return result;
#else
    return copy(device, source, rect, count, destination, point);
#endif
}

/* Screen-aligned D3D8 vertex format 0x144, as used by the sprite and font. */
struct screen_vertex {
    float x, y, z, rhw;
    DWORD color;
    float u, v;
};

#ifdef PG_D3D9_WRAPPER_TEST
/* Title and radar are drawn in separate passes around the centered console. */
int wide_hud_corner;
enum { radar_right_inset = 20 };

void __attribute__((thiscall)) draw_wide_mission_title(void *font, void *renderer) {
    typedef void (__attribute__((thiscall)) *draw_fn)(void *, void *);
    int previous = wide_hud_corner;
    wide_hud_corner = -1;
    ((draw_fn)(uintptr_t)0x403968)(font, renderer);
    wide_hud_corner = previous;
}
#endif

static void scale_screen_vertex(struct screen_vertex *vertex) {
    vertex->x *= 1440.0f / 800.0f;
    vertex->y *= 1080.0f / 600.0f;
#ifdef PG_WIDE_PRESENTATION
#ifdef PG_D3D9_WRAPPER_TEST
    vertex->x += wide_ui_left * (1 + wide_hud_corner);
    if (wide_hud_corner > 0) vertex->x -= radar_right_inset;
#else
    vertex->x += wide_ui_left;
#endif
#endif
}

void *copy_native_sprite(void *destination, const void *source, size_t size) {
    memcpy(destination, source, size);
    if (scaled_battle_loaded() && size == 4 * sizeof(struct screen_vertex)) {
        struct screen_vertex *vertices = destination;
#ifdef PG_D3D9_WRAPPER_TEST
        extern BOOL wide_station_hud_active, wide_station_icon_drawing;
        if (wide_station_hud_active && wide_station_icon_drawing) {
            for (unsigned i = 0; i < 4; ++i) {
                vertices[i].x = vertices[i].x * 1.5f + 720.0f;
                vertices[i].y = (vertices[i].y - 510.0f) * 1.5f + 945.0f;
            }
            return destination;
        }
#endif
        for (unsigned i = 0; i < 4; ++i) scale_screen_vertex(&vertices[i]);
    }
    return destination;
}

void *fill_native_glyph(void *destination, const void *position, DWORD color, float u, float v) {
    typedef void *(*font_vertex_fn)(void *, const void *, DWORD, float, float);
    font_vertex_fn original = (font_vertex_fn)(uintptr_t)0x44d0a0;
    void *result = original(destination, position, color, u, v);
    if (scaled_battle_loaded()) scale_screen_vertex(destination);
    return result;
}

BOOL present_logical_menu(void *renderer) {
    static BOOL reported_failure;
    void *device = *(void **)((unsigned char *)renderer + 0xa8);
    if (!device) return FALSE;

    typedef HRESULT (WINAPI *present_fn)(void *, const RECT *, const RECT *, HWND, const RGNDATA *);
    void **vtable = *(void ***)device;
    const RECT source = {0, 0, 800, 600};
#ifdef PG_WIDE_PRESENTATION
    RECT client;
    HWND window = *engine_window;
    if (!window || !GetClientRect(window, &client) || client.right <= 0 || client.bottom <= 0)
        return FALSE;
    RECT destination = wide_client_ui(client);
    static RECT last_client;
    present_fn present = (present_fn)vtable[15];
    if (wide_menu_bars_dirty || !EqualRect(&last_client, &client)) {
        typedef HRESULT (WINAPI *clear_fn)(void *, DWORD, const RECT *, DWORD, DWORD, float, DWORD);
        const RECT black_source = {wide_width - wide_ui_left, 0, wide_width, wide_height};
        const RECT left = {0, 0, destination.left, client.bottom};
        const RECT right = {destination.right, 0, client.right, client.bottom};
        if (SUCCEEDED(((clear_fn)vtable[36])(device, 1, &black_source, 1, 0xff000000, 1, 0)) &&
            SUCCEEDED(present(device, &black_source, &left, NULL, NULL)) &&
            SUCCEEDED(present(device, &black_source, &right, NULL, NULL))) {
            wide_menu_bars_dirty = FALSE;
            last_client = client;
        }
    }
    HRESULT result = present(device, &source, &destination, NULL, NULL);
#else
    HRESULT result = ((present_fn)vtable[15])(device, &source, NULL, NULL, NULL);
#endif
    if (FAILED(result) && !reported_failure) {
        FILE *log = fopen("terrain-minimap.log", "a");
        if (log) {
            fprintf(log, "Logical menu presentation failed: 0x%08lx\n", (unsigned long)result);
            fclose(log);
        }
        reported_failure = TRUE;
    }
    return SUCCEEDED(result);
}

void report_native_viewport(void *renderer, BOOL playing) {
    static BOOL menu_logged, mission_logged;
    BOOL *logged = playing ? &mission_logged : &menu_logged;
    if (*logged) return;

    void *device = *(void **)((unsigned char *)renderer + 0xa8);
    struct viewport { DWORD x, y, width, height; float minimum_depth, maximum_depth; } viewport;
    typedef HRESULT (WINAPI *get_viewport_fn)(void *, struct viewport *);
    if (!device) return;
    void **vtable = *(void ***)device;
    if (FAILED(((get_viewport_fn)vtable[41])(device, &viewport))) return;

    FILE *log = fopen("terrain-minimap.log", "a");
    if (log) {
        fprintf(log, "Native %s viewport: %lu x %lu\n", playing ? "mission" : "menu",
                (unsigned long)viewport.width, (unsigned long)viewport.height);
        fclose(log);
    }
    *logged = TRUE;
}
