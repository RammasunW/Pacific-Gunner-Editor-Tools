#include "native_tail.h"
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void native_reset(void);
const char *native_record(char *, uintptr_t, uintptr_t);
int native_bind(void *, uintptr_t, uintptr_t);
void native_ellipse_step(void *);

static void check_angle(double degrees, int direction) {
    char text[256];
    union { double align; unsigned char b[0x300]; } object;
    double r = degrees * 3.14159265358979323846 / 180.0;
    double x = 50 + 1200*cos(r), z = -40 + 1200*sin(r);
    double t = direction * .25;
    double dx = 50 + 1200*cos(t)*cos(r) - 700*sin(t)*sin(r) - x;
    double dz = -40 + 1200*cos(t)*sin(r) + 700*sin(t)*cos(r) - z;
    double expected = atan2(-dx, -dz), actual, error;
    memset(&object, 0, sizeof(object));
    snprintf(text, sizeof(text), " move=ellipse center_x=50 center_z=-40 radius_x=1200 radius_z=700 direction=%s rotation=%.0f\n", direction > 0 ? "positive" : "negative", degrees);
    native_reset();
    assert(*native_record(text, 0x1000, 0x1000) == '\n');
    assert(native_bind(object.b, 0x1000, 0x1000) == 0);
    *(float *)(object.b+0xf4) = (float)x;
    *(float *)(object.b+0xfc) = (float)z;
    native_ellipse_step(object.b);
    actual = *(float *)(object.b+0x278);
    error = atan2(sin(actual-expected), cos(actual-expected));
    assert(fabs(error) < 0.00001);
}

int main(void) {
    const char *end;
    struct movement_setting setting;
    const char *old = " move=ellipse center_x=0 center_z=0 radius_x=900 radius_z=400 direction=positive\n";
    const char *duplicate = " move=ellipse center_x=0 center_z=0 radius_x=900 radius_z=400 direction=positive rotation=5 rotation=7\n";
    char combined[] = " id=rot_ship requires_alive=anchor move=ellipse center_x=0 center_z=0 radius_x=900 radius_z=400 direction=positive rotation=45\n";
    unsigned char object[0x300] = {0};
    assert(parse_native_tail(old, &end, &setting) == 1 && setting.rotation == 0);
    assert(parse_native_tail(duplicate, &end, &setting) == -1);
    native_reset();
    assert(*native_record(combined, 0x1000, 0x1000) == '\n');
    assert(native_bind(object, 0x1000, 0x1000) == 0);
    check_angle(0, 1); check_angle(0, -1);
    check_angle(45, 1); check_angle(45, -1);
    check_angle(90, 1); check_angle(-45, -1);
    puts("Rotated ellipse parser and steering tests passed.");
    return 0;
}
