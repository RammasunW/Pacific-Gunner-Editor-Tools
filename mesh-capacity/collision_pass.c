#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#ifdef PG_HIGH_SIMULATION_RATE
#include <math.h>
#include "../terrain-minimap-design/simulation_trace.h"
#endif

enum { entity_capacity_offset = 0x1004, entity_capacity = 1024 };
typedef void (__attribute__((thiscall)) *collision_fn)(void *, void *);
typedef void (__attribute__((thiscall)) *pass_fn)(void *);

static int collision_enabled(const unsigned char *entity) {
    return entity && *(const uint16_t *)(entity + 0x284) == 1;
}

static int participates_in_pairs(const unsigned char *entity) {
    return collision_enabled(entity) && (*(const uint16_t *)(entity + 0x286) & 1);
}

static int starts_pair(const unsigned char *entity) {
    return participates_in_pairs(entity) && *(const uint16_t *)(entity + 0x282) == 1;
}

int use_original_collision_pass(void) {
    char mode[2];
    return GetEnvironmentVariableA("PG_COLLISION_BASELINE", mode, sizeof mode) == 1 && mode[0] == '1';
}

#ifdef PG_HIGH_SIMULATION_RATE
int collision_pair_outside_range(const unsigned char *a, const unsigned char *b) {
    float a_radius = *(const float *)(a + 0x28c);
    float b_radius = *(const float *)(b + 0x28c);
    if (!(a_radius >= 0 && b_radius >= 0)) return 0;

    /* Use the same world-matrix translations as the native distance test.
       The margin leaves rounding-sensitive cases to that test. */
    const float *p = (const float *)(a + 0x304);
    const float *q = (const float *)(b + 0x304);
    float limit = (a_radius + b_radius) * 1.00001f + 0.01f;
    float x = p[0] - q[0], y = p[1] - q[1], z = p[2] - q[2];
    if (!isfinite(limit) || !isfinite(x) || !isfinite(y) || !isfinite(z)) return 0;
    return fabsf(x) > limit || fabsf(y) > limit || fabsf(z) > limit;
}
#endif

/* Keep this call indirect across the game/DLL boundary. The compiler used
 * for this build can eliminate the inner call when it inlines a raw address. */
static unsigned __attribute__((noinline,noclone))
scan_collisions(unsigned char **slots, unsigned count, collision_fn collide) {
    unsigned i, j, calls = 0;
    for (i = 0; i < count; ++i) {
        unsigned char *a = slots[i];
        /* The native handler immediately rejects inactive outer entities
         * and pairs without bit 0 of the collision mask set on both sides. */
        if (!starts_pair(a)) continue;
        for (j = i + 1; j < count; ++j) {
            unsigned char *b = slots[j];
            if (!participates_in_pairs(b)) continue;
            collide(a, b);
            ++calls;
            /* Hit handlers may alter or remove entities. Preserve slot order
             * and read the live slot again after each possible hit. */
            a = slots[i];
            if (!starts_pair(a)) break;
        }
    }
    return calls;
}

void __attribute__((thiscall)) timed_collision_pass(void *manager) {
    static LARGE_INTEGER frequency;
    static LONGLONG elapsed, worst;
    static unsigned passes, calls;
    static int baseline = -1;
    LARGE_INTEGER start, end;
    unsigned count = *(const unsigned *)((unsigned char *)manager + entity_capacity_offset);
    if (baseline < 0) {
        baseline = use_original_collision_pass();
        QueryPerformanceFrequency(&frequency);
    }
    if (count != entity_capacity) {
        ((pass_fn)0x401401)(manager);
        return;
    }
#ifdef PG_UPDATE_PROFILE
    unsigned prior_calls = calls;
#endif
    QueryPerformanceCounter(&start);
#ifdef PG_HIGH_SIMULATION_RATE
    set_simulation_phase(SIM_COLLISION);
#endif
    if (baseline) ((pass_fn)0x401401)(manager);
    else calls += scan_collisions((unsigned char **)((unsigned char *)manager + 4), count, (collision_fn)0x403229);
#ifdef PG_HIGH_SIMULATION_RATE
    set_simulation_phase(SIM_UPDATE);
#endif
    QueryPerformanceCounter(&end);
    LONGLONG duration = end.QuadPart - start.QuadPart;
#ifdef PG_UPDATE_PROFILE
    extern void profile_pairs(LONGLONG,unsigned);
    profile_pairs(duration,calls-prior_calls);
#endif
    elapsed += duration;
    if (duration > worst) worst = duration;
#ifdef PG_HIGH_SIMULATION_RATE
    const unsigned report_interval = 240;
    const char *log_name = "simulation-collision-performance.log";
#else
    const unsigned report_interval = 30;
    const char *log_name = "collision-performance.log";
#endif
    if (++passes >= report_interval && frequency.QuadPart > 0) {
        FILE *log = fopen(log_name, "a");
        if (log) {
            double scale = 1000.0 / frequency.QuadPart;
            fprintf(log, "%s: %u passes, mean %.3f ms, worst %.3f ms",
                    baseline ? "Original" : "Optimized", passes, elapsed * scale / passes, worst * scale);
            if (!baseline) fprintf(log, ", %.1f native pair checks/pass", (double)calls / passes);
            fputc('\n', log);
            fclose(log);
        }
        passes = calls = 0;
        elapsed = worst = 0;
    }
}
