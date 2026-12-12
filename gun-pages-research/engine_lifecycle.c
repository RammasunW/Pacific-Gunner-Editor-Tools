#include "engine_lifecycle.h"
#include <stdint.h>

typedef void (__attribute__((thiscall)) *engine_method)(void *);

static int station_init(void *object, void *context) {
    (void)context;
    ((engine_method)(uintptr_t)0x401c21)(object);
    return 1;
}
static void station_destroy(void *object, void *context) {
    (void)context;
    ((engine_method)(uintptr_t)0x4028b0)(object);
}
static int weapon_init(void *object, void *context) {
    (void)context;
    ((engine_method)(uintptr_t)0x401f6e)(object);
    return 1;
}
static void weapon_destroy(void *object, void *context) {
    (void)context;
    ((engine_method)(uintptr_t)0x401bd6)(object);
}

struct gun_lifecycle gun_engine_lifecycle(void) {
    struct gun_lifecycle ops = {station_init,station_destroy,weapon_init,weapon_destroy,0};
    return ops;
}
