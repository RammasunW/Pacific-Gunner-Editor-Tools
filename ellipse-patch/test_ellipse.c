#include "native_tail.h"
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void native_reset(void);
const char *native_record(const char *, uintptr_t, uintptr_t);
int native_bind(void *, uintptr_t, uintptr_t);
void native_ellipse_step(void *);
int native_active(void *);

int main(void) {
    const char *tail = " move=ellipse center_x=0 center_z=0 radius_x=1200 radius_z=700 direction=positive\n";
    const char *bad = " move=ellipse center_x=0 center_z=0 radius_x=0 radius_z=700 direction=positive\n";
    const char *end;
    struct movement_setting setting = { 0 };
    union { double alignment; unsigned char bytes[0x300]; } object;
    memset(&object, 0, sizeof(object));
    assert(parse_native_tail(tail, &end, &setting) == 1 && *end == '\n');
    assert(setting.kind == MOVEMENT_ELLIPSE && setting.radius_x == 1200 && setting.direction == 1);
    assert(parse_native_tail(bad, &end, &setting) == -1);
    native_reset();
    assert(*native_record(tail, 0x1000, 0x1000) == '\n');
    assert(native_bind(object.bytes, 0x1000, 0x1000) == 0);
    assert(native_active(object.bytes));
    *(float *)(object.bytes + 0xf0) = -9000; /* preceding matrix element */
    *(float *)(object.bytes + 0xf4) = 1200;
    *(float *)(object.bytes + 0xf8) = 9000; /* height, not Z */
    *(float *)(object.bytes + 0xfc) = 0;
    native_ellipse_step(object.bytes);
    assert(object.bytes[0x274] == 1 && *(int *)(object.bytes + 0x27c) == 80);
    /* At the east end, increasing phase aims primarily toward positive Z. */
    assert(*(float *)(object.bytes + 0x278) > 2.8f);
    assert(*(float *)(object.bytes + 0x278) < 3.2f);
    native_reset();
    assert(!native_active(object.bytes));
    tail = " move=ellipse center_x=0 center_z=0 radius_x=1200 radius_z=700 direction=negative\n";
    assert(*native_record(tail, 0x1000, 0x1000) == '\n');
    assert(native_bind(object.bytes, 0x1000, 0x1000) == 0);
    native_ellipse_step(object.bytes);
    assert(*(float *)(object.bytes + 0x278) > 0.0f);
    assert(*(float *)(object.bytes + 0x278) < 0.4f);
    puts("Ellipse parser and steering tests passed.");
    return 0;
}
