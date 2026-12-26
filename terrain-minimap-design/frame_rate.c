#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "simulation_trace.h"

enum { RENDER_HZ = 120 };

static struct {
    LONGLONG frequency, next_draw, window_start;
    unsigned ticks, window_tick, last_present_tick, frames, frames_between_ticks;
    BOOL drawing, wrote_log;
} frame;

BOOL scaled_mission_active(void);
static LONGLONG clock_ticks(void);
static void report_frame_rates(LONGLONG now);
void sample_high_rate_present(BOOL success);

#ifdef PG_D3D9_WRAPPER_TEST
static BOOL fps_visible;
static unsigned fps_value, fps_frames;
static LONGLONG fps_start;

void toggle_fps_readout(void) {
    fps_visible = !fps_visible;
    fps_start = 0;
    fps_value = 0;
    fps_frames = 0;
}

int fps_readout(void) {
    return fps_visible ? (int)fps_value : -1;
}

static void sample_fps_readout(void) {
    if (!fps_visible) return;
    if (!scaled_mission_active()) {
        fps_start = 0;
        return;
    }
    LONGLONG now = clock_ticks();
    if (!fps_start) {
        fps_start = now;
        fps_frames = 0;
        return;
    }
    ++fps_frames;
    LONGLONG elapsed = now - fps_start;
    if (elapsed < frame.frequency / 2) return;
    fps_value = (unsigned)((fps_frames * frame.frequency + elapsed / 2) / elapsed);
    fps_start = now;
    fps_frames = 0;
}
#endif

#ifdef PG_HIGH_SIMULATION_RATE
enum { SIMULATION_HZ = 120, MAX_CATCH_UP_TICKS = 4 };
static LONGLONG simulation_period, next_simulation_tick;
static double script_seconds;
static unsigned script_steps;
static LONGLONG update_time, draw_time;
static LONGLONG draw_sections[DRAW_SECTION_COUNT];
static unsigned draw_calls;
static unsigned present_attempts, present_errors;
static unsigned window_copies;
static HRESULT last_present_error;
static unsigned g4_count, g4_torpedo_count, g4_damaged;
static volatile LONG phase_stamp;
static const DWORD tick_mask = 0x0fffffff;
#ifdef PG_UPDATE_PROFILE
#include "update_profile.h"
#ifdef PG_AUDIO60
extern void audio_report(FILE *,double);
extern void audio_idle(void);
extern void audio_battle_state(BOOL loaded);
#ifdef PG_NO_AUDIO_COMMITS
extern void cpu_window(FILE *);
#ifdef PG_STEREO_AUDIO
static const char frame_log[] = "simulation-stereo.log";
#elif defined(PG_DISTANCE_AUDIO)
static const char frame_log[] = "simulation-distance-audio.log";
#else
static const char frame_log[] = "simulation-no-commits.log";
#endif
#elif defined(PG_AUDIO30)
static const char frame_log[] = "simulation-audio30.log";
#else
static const char frame_log[] = "simulation-audio-unload.log";
#endif
#else
static const char frame_log[] = "simulation-update-detail.log";
#endif
#else
static const char frame_log[] = "simulation-rate-120.log";
#define PROFILE_BEGIN()
#define PROFILE_END(field)
#endif
static unsigned render_hz = RENDER_HZ;
unsigned torpedo_radar_palette;
const float simulation_motion_scale = 0.5f;
/* Two half steps retain the same fraction of the prior steering input. */
const double half_step_air_turn_decay = 0.9746794344808963; /* sqrt(0.95) */
const double half_step_air_idle_turn_decay = 0.9486832980505138; /* sqrt(0.9) */

void update_torpedo_radar_palette(void) {
    /* The 60 FPS renderer switched colors every three frames (50 ms). */
    if (frame.frequency)
        torpedo_radar_palette = (unsigned)(20 * clock_ticks() / frame.frequency) & 1u;
}

static BOOL simulation_tick_due(LONGLONG now) {
    if (!simulation_period) {
        LARGE_INTEGER frequency;
        if (!QueryPerformanceFrequency(&frequency)) return TRUE;
        simulation_period = (frequency.QuadPart + SIMULATION_HZ / 2) / SIMULATION_HZ;
    }
    if (now < next_simulation_tick) return FALSE;
    /* The original timer may supply surplus updates. Retain only a short
       catch-up window after a stall, and reject updates ahead of real time. */
    LONGLONG oldest_tick = now - (MAX_CATCH_UP_TICKS - 1) * simulation_period;
    if (!next_simulation_tick) next_simulation_tick = now;
    else if (next_simulation_tick < oldest_tick) next_simulation_tick = oldest_tick;
    next_simulation_tick += simulation_period;
    return TRUE;
}

void toggle_render_cap(void) {
    render_hz = render_hz == RENDER_HZ ? 60 : RENDER_HZ;
    FILE *log = fopen("simulation-stall-120.log", "a");
    if (log) {
        fprintf(log, "%lu ms: rendering cap switched to %u FPS\n",
                (unsigned long)GetTickCount(), render_hz);
        fclose(log);
    }
}

int64_t begin_draw_section(void) {
    return frame.drawing ? clock_ticks() : 0;
}

void trace_mission_present(HRESULT status) {
    if (!frame.drawing) return;
    ++present_attempts;
    if (FAILED(status)) {
        ++present_errors;
        last_present_error = status;
    }
    sample_high_rate_present(SUCCEEDED(status));
}

void trace_mission_window_copy(void) {
    if (!frame.drawing) return;
    ++window_copies;
    sample_high_rate_present(TRUE);
}

void end_draw_section(enum draw_section section, int64_t start) {
    if (start) draw_sections[section] += clock_ticks() - start;
}

void set_simulation_phase(enum simulation_phase phase) {
    DWORD stamp = (GetTickCount() & tick_mask) | ((DWORD)phase << 28);
    InterlockedExchange(&phase_stamp, (LONG)stamp);
}

void report_simulation_stall(void) {
    static DWORD last_report;
    static const char *const phases[] = {
        "idle", "game update", "mission scripts", "entity update", "collision checks", "drawing", "presentation"
    };
    DWORD stamp = (DWORD)InterlockedCompareExchange(&phase_stamp, 0, 0);
    DWORD now = GetTickCount();
    DWORD elapsed = (now - stamp) & tick_mask;
    unsigned phase = stamp >> 28;
    if (!phase || phase >= sizeof phases / sizeof phases[0] ||
        elapsed < 500 || stamp == last_report) return;
    FILE *log = fopen("simulation-stall-120.log", "a");
    if (!log) return;
    fprintf(log, "%lu ms: %s still running after %lu ms\n",
            (unsigned long)now, phases[phase], (unsigned long)elapsed);
    fclose(log);
    last_report = stamp;
}

static void sample_g4s(void) {
    typedef int (__attribute__((thiscall)) *compare_name_fn)(const void *, const char *);
    compare_name_fn compare_name = (compare_name_fn)(uintptr_t)0x4036cf;
    const unsigned char *manager = *(const unsigned char *const *)0x69a058;
    g4_count = 0;
    g4_torpedo_count = 0;
    g4_damaged = 0;
    if (!manager || *(const unsigned *)(manager + 0x1004) != 1024) return;
    const unsigned char *const *slots = (const unsigned char *const *)(manager + 4);
    for (unsigned i = 0; i < 1024; ++i) {
        const unsigned char *entity = slots[i];
        if (!entity || *(const unsigned short *)(entity + 0x280) != 13) continue;
        if (compare_name(entity + 0x360, "air_g4") == 0) ++g4_count;
        else if (compare_name(entity + 0x360, "air_g4_torpedo") == 0) ++g4_torpedo_count;
        else continue;
        if (*(const float *)(entity + 0x2c4) < 150.0f ||
            *(const unsigned short *)(entity + 0x282) != 1) ++g4_damaged;
    }
}

void __attribute__((thiscall)) trace_simulation_entities(void *manager) {
    typedef void (__attribute__((thiscall)) *entity_update_fn)(void *);
    set_simulation_phase(SIM_ENTITIES);
    PROFILE_BEGIN();
    ((entity_update_fn)(uintptr_t)0x78c084)(manager);
    PROFILE_END(manager);
    set_simulation_phase(SIM_UPDATE);
}

void __attribute__((thiscall)) update_fast_simulation_player(void *player) {
    typedef void (__attribute__((thiscall)) *player_update_fn)(void *);
    player_update_fn update = (*(player_update_fn **)player)[2];
    unsigned char *bytes = player;
    /* Keyboard turn, turret slew, and zoom-in are measured per tick.
       Direct mouse sensitivity and angular limits stay in their original units. */
    static const unsigned motion_rates[] = {0xc340, 0xc364, 0xc368, 0xc36c, 0xc370, 0xc388};
    float before[sizeof motion_rates / sizeof motion_rates[0]];
    for (unsigned i = 0; i < sizeof motion_rates / sizeof motion_rates[0]; ++i) {
        float *rate = (float *)(bytes + motion_rates[i]);
        before[i] = *rate;
        *rate *= simulation_motion_scale;
    }
    PROFILE_BEGIN();
    update(player);
    PROFILE_END(player);
    for (unsigned i = 0; i < sizeof motion_rates / sizeof motion_rates[0]; ++i)
        *(float *)(bytes + motion_rates[i]) = before[i];
}

/* Keep the stored velocity available to the next update and to wreck physics. */
void *integrate_fast_displacement(void *result, const float *position, const float *velocity) {
    typedef void *(*add_vectors_fn)(void *, const float *, const float *);
    float displacement[3];
    for (unsigned i = 0; i < 3; ++i) displacement[i] = velocity[i] * simulation_motion_scale;
    return ((add_vectors_fn)(uintptr_t)0x40159b)(result, position, displacement);
}

void __attribute__((thiscall)) record_script_clock(void *event_manager) {
    typedef void (__attribute__((thiscall)) *events_fn)(void *);
    volatile const float *clock = (float *)((unsigned char *)event_manager + 0x2c);
    float before = *clock;
    set_simulation_phase(SIM_SCRIPT);
#ifdef PG_UPDATE_PROFILE
    segment(0,clock_ticks());
#endif
    PROFILE_BEGIN();
    ((events_fn)(uintptr_t)0x47eef0)(event_manager);
    PROFILE_END(script);
    set_simulation_phase(SIM_UPDATE);
    float change = *clock - before;
    /* A replaced or reset clock cannot be compared across the transition. */
    if (change >= 0 && change < 0.1f) {
        script_seconds += change;
        ++script_steps;
    }
}

void scale_fast_simulation_ship_step(void *ship, float *step) {
    typedef void (*ship_speed_fn)(void *, float *);
    ((ship_speed_fn)(uintptr_t)0x78cb81)(ship, step);
    /* This controller's X/Z deltas are distances per update. */
    step[0] *= simulation_motion_scale;
    step[2] *= simulation_motion_scale;
}
#else
static const char frame_log[] = "frame-rate-120.log";
#endif

static LONGLONG clock_ticks(void) {
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return now.QuadPart;
}

void __attribute__((thiscall)) record_simulation_tick(void *game) {
    typedef void (__attribute__((thiscall)) *update_fn)(void *);
#ifdef PG_HIGH_SIMULATION_RATE
    BOOL active = scaled_mission_active();
    LONGLONG start = clock_ticks();
    if (active) {
        if (!simulation_tick_due(start)) return;
        set_simulation_phase(SIM_UPDATE);
    } else {
        next_simulation_tick = 0;
    }
#endif
#ifdef PG_UPDATE_PROFILE
    segment(1,start);
#endif
    ((update_fn)(uintptr_t)0x4a1440)(game);
#ifdef PG_UPDATE_PROFILE
    segment(0,clock_ticks());
#endif
    if (scaled_mission_active()) {
        ++frame.ticks;
#ifdef PG_HIGH_SIMULATION_RATE
        LONGLONG duration = clock_ticks() - start;
        update_time += duration;
#ifdef PG_UPDATE_PROFILE
        if (duration > profile.peak) profile.peak = duration;
#endif
#endif
    }
#ifdef PG_HIGH_SIMULATION_RATE
    if (active || scaled_mission_active()) set_simulation_phase(SIM_IDLE);
#endif
}

void run_frame_scheduler(void *game, unsigned updated) {
    typedef void (__attribute__((thiscall)) *draw_fn)(void *);
    draw_fn draw = (draw_fn)(uintptr_t)0x4a1850;
#ifdef PG_AUDIO60
    extern BOOL scaled_battle_loaded(void);
    audio_battle_state(scaled_battle_loaded());
#endif
    if (!scaled_mission_active()) {
#ifdef PG_AUDIO60
        audio_idle();
#endif
        frame.next_draw = 0;
        if (updated) draw(game);
        return;
    }

    if (!frame.frequency) {
        LARGE_INTEGER frequency;
        QueryPerformanceFrequency(&frequency);
        frame.frequency = frequency.QuadPart;
    }
    LONGLONG now = clock_ticks();
#ifdef PG_HIGH_SIMULATION_RATE
    unsigned cap = render_hz;
#else
    unsigned cap = RENDER_HZ;
#endif
    LONGLONG period = (frame.frequency + cap / 2) / cap;
    if (frame.next_draw == 0) {
#ifdef PG_NO_AUDIO_COMMITS
        cpu_window(NULL);
#endif
        frame.next_draw = now;
        frame.window_start = now;
        frame.window_tick = frame.ticks;
        frame.last_present_tick = frame.ticks - 1;
        frame.frames = 0;
        frame.frames_between_ticks = 0;
#ifdef PG_HIGH_SIMULATION_RATE
        script_seconds = 0;
        script_steps = 0;
        update_time = 0;
#ifdef PG_UPDATE_PROFILE
        memset(&profile,0,sizeof profile);
#endif
        draw_time = 0;
        memset(draw_sections, 0, sizeof draw_sections);
        draw_calls = 0;
        present_attempts = present_errors = 0;
        window_copies = 0;
#endif
    }
    if (now < frame.next_draw) return;

    /* Skip missed deadlines without issuing a burst of catch-up draws. */
    frame.next_draw = now >= frame.next_draw + period ? now + period : frame.next_draw + period;
    frame.drawing = TRUE;
#ifdef PG_HIGH_SIMULATION_RATE
    set_simulation_phase(SIM_DRAW);
#endif
    draw(game);
    frame.drawing = FALSE;
    LONGLONG completed = clock_ticks();
#ifdef PG_HIGH_SIMULATION_RATE
    set_simulation_phase(SIM_IDLE);
    draw_time += completed - now;
    ++draw_calls;
#endif
    report_frame_rates(completed);
}

void sample_high_rate_present(BOOL success) {
    if (!frame.drawing) return;
    if (success) {
        ++frame.frames;
#ifdef PG_D3D9_WRAPPER_TEST
        sample_fps_readout();
#endif
        if (frame.last_present_tick == frame.ticks) ++frame.frames_between_ticks;
        frame.last_present_tick = frame.ticks;
    }
}

static void report_frame_rates(LONGLONG now) {
    double seconds = (double)(now - frame.window_start) / frame.frequency;
    if (seconds < 2) return;
    FILE *log = fopen(frame_log, frame.wrote_log ? "a" : "w");
    if (log) {
        fprintf(log, "%.2f s: %.1f FPS presented, %.1f simulation ticks/s, %u/%u frames between ticks",
                seconds, frame.frames / seconds, (frame.ticks - frame.window_tick) / seconds,
                frame.frames_between_ticks, frame.frames);
#ifdef PG_HIGH_SIMULATION_RATE
        fprintf(log, ", %u FPS render cap", render_hz);
        sample_g4s();
        fprintf(log, ", %.3f script seconds across %u steps", script_seconds, script_steps);
        unsigned ticks = frame.ticks - frame.window_tick;
        double ms = 1000.0 / frame.frequency;
        fprintf(log, ", %.2f ms/update, %.2f ms/draw, %u G4 bombers, %u G4 torpedo planes, %u G4 damaged, clock %lu ms",
                ticks ? update_time * ms / ticks : 0,
                draw_calls ? draw_time * ms / draw_calls : 0,
                g4_count, g4_torpedo_count, g4_damaged, (unsigned long)GetTickCount());
        if (draw_calls)
            fprintf(log, ", %.2f ms radar, %.2f ms surface copies, %.2f ms delivery per draw",
                    draw_sections[DRAW_RADAR] * ms / draw_calls,
                    draw_sections[DRAW_SURFACE_COPY] * ms / draw_calls,
                    draw_sections[DRAW_PRESENT] * ms / draw_calls);
        fprintf(log, ", %u Present calls across %u draws, %u errors",
                present_attempts, draw_calls, present_errors);
        if (present_errors)
            fprintf(log, " (last HRESULT 0x%08lx)", (unsigned long)last_present_error);
        if (window_copies) fprintf(log, ", %u direct window copies", window_copies);
#ifdef PG_UPDATE_PROFILE
        report_profile(log,ticks,ms,update_time);
#ifdef PG_AUDIO60
        audio_report(log,seconds);
#ifdef PG_NO_AUDIO_COMMITS
        cpu_window(log);
#endif
#endif
#endif
#endif
        fputc('\n', log);
        fclose(log);
        frame.wrote_log = TRUE;
    }
    frame.window_start = now;
    frame.window_tick = frame.ticks;
    frame.frames = 0;
    frame.frames_between_ticks = 0;
#ifdef PG_UPDATE_PROFILE
    memset(&profile,0,sizeof profile);
#endif
#ifdef PG_HIGH_SIMULATION_RATE
    script_seconds = 0;
    script_steps = 0;
    update_time = 0;
    draw_time = 0;
    memset(draw_sections, 0, sizeof draw_sections);
    draw_calls = 0;
    present_attempts = present_errors = 0;
    window_copies = 0;
#endif
}
