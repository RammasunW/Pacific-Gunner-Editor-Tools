#include "event_options.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static struct event_options parse(const char *line) {
    struct event_options result;
    char error[128];
    if (parse_event_options(line, &result, error, sizeof(error))) {
        fprintf(stderr, "Unexpected rejection: %s: %s\n", line, error);
        assert(0);
    }
    return result;
}

static void invalid(const char *line) {
    struct event_options result;
    char error[128];
    assert(parse_event_options(line, &result, error, sizeof(error)) == -1);
    assert(error[0]);
}

int main(void) {
    struct event_options o;
    char long_line[4100];
    o = parse("event_add_entity: 0.0 enemy j_cruiser L12_Lst_02\r\nevent_end_level:");
    assert(o.event == EVENT_ENTITY && o.movement == MOVEMENT_ORIGINAL);
    o = parse("event_add_entity_gun: 0.0 friend a_cruiser L12_Cruiser_01 Cru_50 1 move=turn turn_rate=-2.5\r\n");
    assert(o.event == EVENT_ENTITY_GUN && o.movement == MOVEMENT_TURN && o.turn_rate_degrees_per_second == -2.5);
    assert(!strcmp(o.faction, "friend") && !strcmp(o.entity_name, "a_cruiser"));
    assert(!strcmp(o.placement_name, "L12_Cruiser_01") && !strcmp(o.gun_name, "Cru_50"));
    o = parse(" event_add_entity: 0 friend a_cruiser pos turn_rate=2 move=turn ; comment");
    assert(o.event == EVENT_ENTITY && o.movement == MOVEMENT_TURN && o.turn_rate_degrees_per_second == 2);
    o = parse(";event_add_entity: 0 friend a_cruiser pos move=turn");
    assert(o.event == EVENT_OTHER);
    o = parse("event_add_entity3: 0.25 enemy zero FrPa01a f0 1");
    assert(o.event == EVENT_OTHER);
    invalid("event_add_entity: 0 friend a_cruiser pos move=turn");
    invalid("event_add_entity: 0 friend a_cruiser pos turn_rate=3");
    invalid("event_add_entity: 0 friend a_cruiser pos move=turn turn_rate=nan");
    invalid("event_add_entity: 0 friend a_cruiser pos move=turn turn_rate=3foo");
    invalid("event_add_entity: 0 friend a_cruiser pos move=turn turn_rate=2 turn_rate=3");
    invalid("event_add_entity: 0 friend a_cruiser pos move=ellipse");
    memset(long_line, 'x', sizeof(long_line)-1); long_line[sizeof(long_line)-1] = 0;
    invalid(long_line);
    puts("Event option tests passed.");
    return 0;
}
