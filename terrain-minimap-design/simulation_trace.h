#ifndef PG_SIMULATION_TRACE_H
#define PG_SIMULATION_TRACE_H
#include <stdint.h>

enum simulation_phase {
    SIM_IDLE, SIM_UPDATE, SIM_SCRIPT, SIM_ENTITIES, SIM_COLLISION, SIM_DRAW, SIM_PRESENT
};

enum draw_section { DRAW_RADAR, DRAW_SURFACE_COPY, DRAW_PRESENT, DRAW_SECTION_COUNT };

void set_simulation_phase(enum simulation_phase phase);
void report_simulation_stall(void);
int64_t begin_draw_section(void);
void end_draw_section(enum draw_section section, int64_t start);
void trace_mission_present(long status);
void trace_mission_window_copy(void);

#endif
