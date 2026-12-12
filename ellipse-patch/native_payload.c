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
    return movement_for_object(&registry, object).kind != MOVEMENT_ORIGINAL;
}

int native_is_ellipse(void *object) {
    return movement_for_object(&registry, object).kind == MOVEMENT_ELLIPSE;
}

/* x87 avoids importing a second C runtime into the game. */
static double direction_angle(double y, double x) {
    double result;
    __asm__ volatile ("fldl %1; fldl %2; fpatan; fstpl %0"
                      : "=m" (result) : "m" (y), "m" (x) : "st");
    return result;
}

static void sincos_pair(double angle, double *sine, double *cosine) {
    double s, c;
    __asm__ volatile ("fldl %2; fsincos; fstpl %0; fstpl %1"
                      : "=m" (c), "=m" (s) : "m" (angle) : "st");
    *sine = s;
    *cosine = c;
}

/* The matrix wrapper at component+0xac has a 4-byte prefix. Its translation
 * row starts at component+0xe0, i.e. object+0xf4 (X), +0xf8 (Y), +0xfc (Z). */
void native_ellipse_step(void *object) {
    struct movement_setting s = movement_for_object(&registry, object);
    unsigned char *bytes = (unsigned char *)object;
    double x, z, t, sine, cosine, dx, dz, target;
    if (!object || s.kind != MOVEMENT_ELLIPSE) return;
    x = *(float *)(bytes + 0xf4);
    z = *(float *)(bytes + 0xfc);
    t = direction_angle((z - s.center_z) / s.radius_z,
                        (x - s.center_x) / s.radius_x);
    t += s.direction * 0.25;
    sincos_pair(t, &sine, &cosine);
    dx = s.center_x + s.radius_x * cosine - x;
    dz = s.center_z + s.radius_z * sine - z;
    if (dx * dx + dz * dz < 0.0001) return;
    target = direction_angle(-dx, -dz);
    *(float *)(bytes + 0x278) = (float)target;
    if (!bytes[0x274]) *(int *)(bytes + 0x27c) = 80;
    if (*(int *)(bytes + 0x27c) < 20) *(int *)(bytes + 0x27c) = 20;
    bytes[0x274] = 1;
}

double native_turn_rate(void *object) {
    return movement_for_object(&registry, object).turn_rate;
}

unsigned native_errors(void) { return invalid_options; }
