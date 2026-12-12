#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "station_registry.h"
void native_reset(void);
const char *native_record(char *, uintptr_t, uintptr_t);
int native_bind(void *, uintptr_t, uintptr_t);
int native_bind_gun(void *, uintptr_t, uintptr_t);
void *native_attachment_target(uintptr_t, uintptr_t);
int native_attachment_finish(void *, int, uintptr_t, uintptr_t);
extern unsigned attachment_errors, attachment_success, identity_errors;
int main(void) {
    union { double align; unsigned char b[0x3900]; } ship;
    uintptr_t begin = 0x1000;
    char base[] = " id=bb_01\n";
    char attach[] = " attach_to=bb_01\n";
    char attach2[] = " attach_to=bb_01\n";
    char unknown[] = " attach_to=missing\n";
    char malformed[] = " attach_to=9bad\n";
    char moving[] = " id=moving move=turn turn_rate=2\n";
    char to_moving[] = " attach_to=moving\n";
    union { double align; unsigned char b[0x3900]; } other;
    struct station_registry registry;
    memset(&ship, 0, sizeof(ship)); memset(&other, 0, sizeof(other));
    *(int *)(ship.b + 0x3830) = 2; *(int *)(other.b + 0x3830) = 4;
    native_reset();
    assert(native_record(base, begin, begin) == base);
    assert(native_record(attach, begin, begin+0xd4) == attach);
    assert(native_record(attach2, begin, begin+2*0xd4) == attach2);
    assert(native_record(unknown, begin, begin+3*0xd4) == unknown);
    assert(native_record(malformed, begin, begin+4*0xd4) == malformed && identity_errors == 1);
    assert(native_record(moving, begin, begin+5*0xd4) != moving);
    assert(native_record(to_moving, begin, begin+6*0xd4) == to_moving);
    assert(native_attachment_target(begin, begin) == 0);
    assert(native_attachment_target(begin+0xd4, begin) == (void *)-1);
    assert(native_bind_gun(ship.b, begin, begin) == 0);
    assert(native_bind_gun(other.b, begin+5*0xd4, begin) == 0);
    assert(native_attachment_target(begin+0xd4, begin) == ship.b);
    assert(native_attachment_finish(ship.b, 3, begin+0xd4, begin) == 1);
    assert(native_attachment_finish(ship.b, 5, begin+2*0xd4, begin) == 1);
    assert(attachment_success == 2 && *(int *)(ship.b+0x3830) == 2);
    assert(native_attachment_target(begin+3*0xd4, begin) == (void *)-1);
    assert(native_attachment_target(begin+4*0xd4, begin) == (void *)-1);
    assert(native_attachment_target(begin+6*0xd4, begin) == (void *)-1);
    stations_reset(&registry);
    assert(!stations_attach(&registry, ship.b, 2, 3));
    assert(!stations_attach(&registry, ship.b, 2, 5));
    assert(stations_contains(&registry, ship.b, 3));
    assert(stations_attach(&registry, other.b, 4, 3) == -1);
    stations_forget(&registry, ship.b);
    assert(!stations_contains(&registry, ship.b, 3));
    puts("Station attachment parsing, lookup and ownership tests passed.");
    return 0;
}
