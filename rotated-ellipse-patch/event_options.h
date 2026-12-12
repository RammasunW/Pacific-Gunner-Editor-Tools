#ifndef EVENT_OPTIONS_H
#define EVENT_OPTIONS_H

#include <stddef.h>

enum event_kind { EVENT_OTHER, EVENT_ENTITY, EVENT_ENTITY_GUN };
enum movement_kind { MOVEMENT_ORIGINAL, MOVEMENT_TURN, MOVEMENT_ELLIPSE };

struct event_options {
    enum event_kind event;
    enum movement_kind movement;
    double turn_rate_degrees_per_second;
    char faction[128];
    char entity_name[128];
    char placement_name[128];
    char gun_name[128];
};

/* Parse one complete line. Returns 0 on success, -1 on invalid input.
 * Does not mutate the input. Error output is optional. */
int parse_event_options(const char *line, struct event_options *result,
                        char *error, size_t error_size);

#endif
