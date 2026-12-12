#include "movement_registry.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static struct movement_registry registry;
static int objects[MOVEMENT_MAX_OBJECTS + 1];

int main(void) {
    size_t i;
    struct movement_setting clockwise = { MOVEMENT_TURN, 2.0 };
    struct movement_setting counterclockwise = { MOVEMENT_TURN, -3.0 };
    struct movement_setting invalid = { MOVEMENT_TURN, NAN };
    movement_reset(&registry);
    assert(movement_set_event(&registry, 4, &clockwise) == 0);
    assert(movement_set_event(&registry, 5, &counterclockwise) == 0);
    assert(movement_set_event(&registry, MOVEMENT_MAX_EVENTS, &clockwise) == -1);
    assert(movement_set_event(&registry, 6, &invalid) == -1);
    assert(movement_bind(&registry, 4, &objects[0]) == 0);
    assert(movement_bind(&registry, MOVEMENT_MAX_EVENTS, &objects[0]) == -1);
    assert(movement_for_object(&registry, &objects[0]).kind == MOVEMENT_ORIGINAL);
    assert(movement_bind(&registry, 4, &objects[0]) == 0);
    assert(movement_bind(&registry, 5, &objects[1]) == 0);
    assert(movement_bind(&registry, 6, &objects[2]) == 0);
    assert(movement_for_object(&registry, &objects[0]).turn_rate == 2.0);
    assert(movement_for_object(&registry, &objects[1]).turn_rate == -3.0);
    assert(movement_for_object(&registry, &objects[2]).kind == MOVEMENT_ORIGINAL);
    movement_unbind(&registry, &objects[0]);
    assert(movement_for_object(&registry, &objects[0]).kind == MOVEMENT_ORIGINAL);
    assert(movement_bind(&registry, 4, &objects[0]) == 0);
    assert(movement_bind(&registry, 6, &objects[0]) == 0);
    assert(movement_for_object(&registry, &objects[0]).kind == MOVEMENT_ORIGINAL);
    movement_reset(&registry);
    assert(movement_for_object(&registry, &objects[1]).kind == MOVEMENT_ORIGINAL);
    assert(movement_set_event(&registry, 4, &clockwise) == 0);
    for (i = 0; i < MOVEMENT_MAX_OBJECTS; ++i)
        assert(movement_bind(&registry, 4, &objects[i]) == 0);
    assert(movement_bind(&registry, 4, &objects[MOVEMENT_MAX_OBJECTS]) == -1);
    assert(movement_for_object(&registry, &objects[MOVEMENT_MAX_OBJECTS]).kind == MOVEMENT_ORIGINAL);
    puts("Movement registry tests passed.");
    return 0;
}
