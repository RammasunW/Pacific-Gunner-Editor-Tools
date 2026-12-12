#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0501
#include <windows.h>
#include <stdio.h>

enum graphics_call { COPY, STATE, TEXTURE, TEXTURE_STATE, DRAW, DRAW_UP, CALL_COUNT };
static struct call_stats {
    unsigned calls, failures;
    LONGLONG elapsed;
    HRESULT reported_failure;
} stats[CALL_COUNT];
static const char *const names[] = {
    "CopyRects", "SetRenderState", "SetTexture", "SetTextureStageState", "Draw", "DrawUP"
};
static LONGLONG window_start, frequency;
static unsigned frames;
static DWORD screen;
static const volatile DWORD *const interface_state = (const volatile DWORD *)0x65a25c;

static LONGLONG timestamp(void) {
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return counter.QuadPart;
}

static HRESULT record_call(enum graphics_call call, LONGLONG start, HRESULT status) {
    struct call_stats *counter = &stats[call];
    ++counter->calls;
    counter->elapsed += timestamp() - start;
    if (FAILED(status)) {
        ++counter->failures;
        if (status != counter->reported_failure) {
            FILE *log = fopen("d3d9-wrapper-api.log", "a");
            if (log) {
                fprintf(log, "UI state %lu: %s failed with 0x%08lx\n",
                        (unsigned long)*interface_state, names[call], (unsigned long)status);
                fclose(log);
            }
            counter->reported_failure = status;
        }
    }
    return status;
}

#define PROFILE_CALL(name, group, signature, arguments) \
    static HRESULT (WINAPI *original_##name) signature; \
    static HRESULT WINAPI profile_##name signature { \
        LONGLONG start = timestamp(); \
        return record_call(group, start, original_##name arguments); \
    }

static HRESULT (WINAPI *original_copy)(void *, void *, const RECT *, UINT, void *, const POINT *);

static void log_surface(FILE *log, const char *label, void *surface) {
    struct { DWORD format, type, usage, pool, size, samples, width, height; } desc;
    typedef HRESULT (WINAPI *description_fn)(void *, void *);
    if (surface && SUCCEEDED(((description_fn)(*(void ***)surface)[8])(surface, &desc)))
        fprintf(log, " %s=%lux%lu format=%lu usage=%lu pool=%lu", label,
                (unsigned long)desc.width, (unsigned long)desc.height, (unsigned long)desc.format,
                (unsigned long)desc.usage, (unsigned long)desc.pool);
}

static HRESULT WINAPI profile_copy(void *device, void *source, const RECT *rect, UINT count,
                                   void *target, const POINT *point) {
    LONGLONG start = timestamp();
    /* The campaign map caches only the logical 800x600 corner of the widescreen back buffer. */
    const RECT campaign_area = {0, 0, 800, 600};
    if (__builtin_return_address(0) == (void *)0x42596d && !rect && !count &&
        point && point->x == 0 && point->y == 0) {
        rect = &campaign_area;
        count = 1;
    }
    HRESULT status = original_copy(device, source, rect, count, target, point);
    if (FAILED(status) && status != stats[COPY].reported_failure) {
        FILE *log = fopen("d3d9-wrapper-api.log", "a");
        if (log) {
            fprintf(log, "CopyRects at %p, %u rectangles", __builtin_return_address(0), count);
            log_surface(log, "source", source);
            log_surface(log, "destination", target);
            if (rect) fprintf(log, " rectangle=(%ld,%ld)-(%ld,%ld)", rect->left, rect->top, rect->right, rect->bottom);
            if (point) fprintf(log, " destination origin=(%ld,%ld)", point->x, point->y);
            fputc('\n', log);
            fclose(log);
        }
    }
    return record_call(COPY, start, status);
}
PROFILE_CALL(state, STATE, (void *device, DWORD state, DWORD value), (device, state, value))
PROFILE_CALL(texture, TEXTURE, (void *device, DWORD stage, void *texture), (device, stage, texture))
PROFILE_CALL(texture_state, TEXTURE_STATE,
    (void *device, DWORD stage, DWORD state, DWORD value), (device, stage, state, value))
PROFILE_CALL(draw, DRAW, (void *device, DWORD type, UINT first, UINT count),
    (device, type, first, count))
PROFILE_CALL(draw_indexed, DRAW, (void *device, DWORD type, UINT first, UINT vertices, UINT index, UINT count),
    (device, type, first, vertices, index, count))
PROFILE_CALL(draw_up, DRAW_UP, (void *device, DWORD type, UINT count, const void *vertices, UINT stride),
    (device, type, count, vertices, stride))
PROFILE_CALL(draw_indexed_up, DRAW_UP,
    (void *device, DWORD type, UINT first, UINT vertices, UINT count,
     const void *indices, DWORD format, const void *data, UINT stride),
    (device, type, first, vertices, count, indices, format, data, stride))

void profile_d3d9_frame(void) {
    if (!frequency) return;
    ++frames;
    LONGLONG now = timestamp();
    DWORD current_screen = *interface_state;
    if (now - window_start < 2 * frequency && current_screen == screen) return;
    FILE *log = fopen("d3d9-wrapper-api.log", "a");
    if (log) {
        fprintf(log, "UI state %lu, %u frames", (unsigned long)screen, frames);
        for (unsigned i = 0; i < CALL_COUNT; ++i) {
            if (stats[i].calls)
                fprintf(log, " | %s %.1f calls/frame, %.2f ms/frame, %u failures", names[i],
                        (double)stats[i].calls / frames,
                        1000.0 * stats[i].elapsed / frequency / frames, stats[i].failures);
        }
        fputc('\n', log);
        fclose(log);
    }
    for (unsigned i = 0; i < CALL_COUNT; ++i) {
        stats[i].calls = stats[i].failures = 0;
        stats[i].elapsed = 0;
    }
    screen = current_screen;
    window_start = now;
    frames = 0;
}

void install_d3d9_profile(void *device) {
    static BOOL installed;
    if (installed || !device) return;
    void **vtable = *(void ***)device;
    DWORD protection;
    if (!VirtualProtect(vtable + 28, (73 - 28 + 1) * sizeof *vtable,
                        PAGE_READWRITE, &protection)) return;

    char backend[MAX_PATH] = "unknown";
    HMODULE module;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, vtable[28], &module))
        GetModuleFileNameA(module, backend, sizeof backend);
    struct { UINT adapter; DWORD type; HWND focus; DWORD flags; } creation;
    typedef HRESULT (WINAPI *get_creation_fn)(void *, void *);
    HRESULT status = ((get_creation_fn)vtable[9])(device, &creation);
    FILE *log = fopen("d3d9-wrapper-api.log", "w");
    if (log) {
        fprintf(log, "Direct3D 8 interface: %s\n", backend);
        if (SUCCEEDED(status))
            fprintf(log, "Adapter %u, device type %lu, behavior flags 0x%08lx\n",
                    creation.adapter, (unsigned long)creation.type, (unsigned long)creation.flags);
        fclose(log);
    }

#define REPLACE(slot, name) original_##name = vtable[slot]; vtable[slot] = profile_##name
    REPLACE(28, copy);
    REPLACE(50, state);
    REPLACE(61, texture);
    REPLACE(63, texture_state);
    REPLACE(70, draw);
    REPLACE(71, draw_indexed);
    REPLACE(72, draw_up);
    REPLACE(73, draw_indexed_up);
#undef REPLACE
    VirtualProtect(vtable + 28, (73 - 28 + 1) * sizeof *vtable, protection, &protection);
    LARGE_INTEGER qpc_frequency;
    if (QueryPerformanceFrequency(&qpc_frequency)) frequency = qpc_frequency.QuadPart;
    screen = *interface_state;
    window_start = timestamp();
    installed = TRUE;
}
