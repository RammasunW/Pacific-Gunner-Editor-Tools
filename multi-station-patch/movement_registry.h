#ifndef MOVEMENT_REGISTRY_H
#define MOVEMENT_REGISTRY_H

#include <stddef.h>
#include "event_options.h"

/* Prototype only: callers must wire reset, spawn and removal to the game. */
#define MOVEMENT_MAX_EVENTS 4096
#define MOVEMENT_MAX_OBJECTS 1024

struct movement_setting {
    enum movement_kind kind;
    double turn_rate;
    double center_x, center_z, radius_x, radius_z;
    double rotation;
    int direction;
};

struct movement_binding {
    const void *object;
    struct movement_setting setting;
};

struct movement_registry {
    struct movement_setting events[MOVEMENT_MAX_EVENTS];
    struct movement_binding objects[MOVEMENT_MAX_OBJECTS];
};

void movement_reset(struct movement_registry *registry);
int movement_set_event(struct movement_registry *registry, size_t ordinal,
                       const struct movement_setting *setting);
int movement_bind(struct movement_registry *registry, size_t ordinal, const void *object);
void movement_unbind(struct movement_registry *registry, const void *object);
struct movement_setting movement_for_object(const struct movement_registry *registry,
                                             const void *object);

#endif
