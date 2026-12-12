#include "movement_registry.h"
#include <stdint.h>

/* The target is 32-bit x86 with IEEE-754 binary64 doubles. Avoid pulling in
 * the host C runtime when this code is eventually linked into the game. */
static int finite_double(double value) {
    union { double value; uint64_t bits; } representation;
    representation.value = value;
    return (representation.bits & UINT64_C(0x7ff0000000000000)) !=
           UINT64_C(0x7ff0000000000000);
}

static struct movement_setting original(void) {
    struct movement_setting value = { 0 };
    return value;
}

void movement_reset(struct movement_registry *registry) {
    volatile unsigned char *bytes = (volatile unsigned char *)registry;
    size_t i;
    for (i = 0; i < sizeof(*registry); ++i) bytes[i] = 0;
}

int movement_set_event(struct movement_registry *registry, size_t ordinal,
                       const struct movement_setting *setting) {
    if (!registry || !setting || ordinal >= MOVEMENT_MAX_EVENTS ||
        (setting->kind != MOVEMENT_ORIGINAL && setting->kind != MOVEMENT_TURN &&
         setting->kind != MOVEMENT_ELLIPSE) || !finite_double(setting->turn_rate)) return -1;
    if (setting->kind == MOVEMENT_ELLIPSE &&
        (!finite_double(setting->center_x) || !finite_double(setting->center_z) ||
         !finite_double(setting->radius_x) || !finite_double(setting->radius_z) ||
         !finite_double(setting->rotation) ||
         setting->radius_x < 100.0 || setting->radius_z < 100.0 ||
         (setting->direction != 1 && setting->direction != -1))) return -1;
    registry->events[ordinal] = *setting;
    return 0;
}

void movement_unbind(struct movement_registry *registry, const void *object) {
    size_t i;
    if (!registry || !object) return;
    for (i = 0; i < MOVEMENT_MAX_OBJECTS; ++i) {
        if (registry->objects[i].object == object) {
            registry->objects[i].object = NULL;
            registry->objects[i].setting = original();
        }
    }
}

int movement_bind(struct movement_registry *registry, size_t ordinal, const void *object) {
    size_t i;
    if (!registry || !object) return -1;
    /* Clear even an original movement binding, to handle reused addresses. */
    movement_unbind(registry, object);
    if (ordinal >= MOVEMENT_MAX_EVENTS) return -1;
    if (registry->events[ordinal].kind == MOVEMENT_ORIGINAL) return 0;
    for (i = 0; i < MOVEMENT_MAX_OBJECTS; ++i) {
        if (!registry->objects[i].object) {
            registry->objects[i].object = object;
            registry->objects[i].setting = registry->events[ordinal];
            return 0;
        }
    }
    return -1;
}

struct movement_setting movement_for_object(const struct movement_registry *registry,
                                             const void *object) {
    size_t i;
    if (!registry || !object) return original();
    for (i = 0; i < MOVEMENT_MAX_OBJECTS; ++i)
        if (registry->objects[i].object == object) return registry->objects[i].setting;
    return original();
}
