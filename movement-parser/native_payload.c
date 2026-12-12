#include "native_tail.h"
#include <stdint.h>

/* Native-facing functions. These are not hooks by themselves. */
static struct movement_registry registry;
static unsigned invalid_options;

void native_reset(void) {
    movement_reset(&registry);
    invalid_options = 0;
}

static int event_ordinal(uintptr_t event, uintptr_t begin, size_t *ordinal) {
    uintptr_t difference;
    if ((!begin && event) || event < begin) return -1;
    difference = event - begin;
    if (difference % 0xd4 != 0 || difference / 0xd4 >= MOVEMENT_MAX_EVENTS) return -1;
    *ordinal = (size_t)(difference / 0xd4);
    return 0;
}

const char *native_record(const char *cursor, uintptr_t begin, uintptr_t end) {
    const char *after;
    struct movement_setting setting;
    size_t ordinal;
    int status = parse_native_tail(cursor, &after, &setting);
    if (status == 0) return cursor;
    if (status < 0 || event_ordinal(end, begin, &ordinal) ||
        movement_set_event(&registry, ordinal, &setting)) {
        ++invalid_options;
        return cursor;
    }
    return after;
}

void native_forget(void *object) { movement_unbind(&registry, object); }

int native_bind(void *object, uintptr_t event, uintptr_t begin) {
    size_t ordinal;
    if (event_ordinal(event, begin, &ordinal)) {
        movement_unbind(&registry, object);
        return -1;
    }
    return movement_bind(&registry, ordinal, object);
}

int native_active(void *object) {
    return movement_for_object(&registry, object).kind == MOVEMENT_TURN;
}

double native_turn_rate(void *object) {
    return movement_for_object(&registry, object).turn_rate;
}

unsigned native_errors(void) { return invalid_options; }
