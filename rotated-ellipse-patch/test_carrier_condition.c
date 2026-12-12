#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void native_reset(void);
const char *native_record(char *, uintptr_t, uintptr_t);
int native_bind(void *, uintptr_t, uintptr_t);
int native_spawn_allowed(void *, void *, void *);
extern unsigned guard_accepts, guard_skips, identity_errors;

typedef union { double alignment; unsigned char bytes[0x500]; } memory;
static void put_ptr(void *at, void *value) { memcpy(at,&value,sizeof(value)); }
static void put_u16(void *at, uint16_t value) { memcpy(at,&value,sizeof(value)); }
static void put_u32(void *at, uint32_t value) { memcpy(at,&value,sizeof(value)); }
static void put_float(void *at, float value) { memcpy(at,&value,sizeof(value)); }

int main(void) {
    memory entity_manager, event_manager, carrier;
    union { double alignment; unsigned char bytes[0xd4 * 6]; } events;
    char spawn[]=" id=carrier_1\n";
    char plane1[]=" requires_alive=carrier_1\n";
    char plane2[]=" requires_alive=carrier_1\n";
    char unknown[]=" requires_alive=missing\n";
    char bad[]=" requires_alive=9invalid\n";
    char plain[]="\n";
    char overflow[]=" requires_alive=carrier_1\n";
    uintptr_t begin=(uintptr_t)events.bytes;
    memset(&entity_manager,0,sizeof(entity_manager)); memset(&event_manager,0,sizeof(event_manager));
    memset(&carrier,0,sizeof(carrier)); memset(&events,0,sizeof(events));
    native_reset();
    assert(native_record(spawn,begin,begin)==spawn);
    assert(native_record(plane1,begin,begin+0xd4)==plane1);
    assert(native_record(plane2,begin,begin+0x1a8)==plane2);
    assert(native_record(unknown,begin,begin+0x27c)==unknown);
    assert(native_record(bad,begin,begin+0x350)==bad && identity_errors==1);
    assert(native_record(plain,begin,begin+0x424)==plain);
    put_ptr(event_manager.bytes+0x0c,events.bytes);
    put_u32(entity_manager.bytes+0x4b4,1);
    put_ptr(entity_manager.bytes+4,carrier.bytes);
    put_u16(carrier.bytes+0x282,1); put_float(carrier.bytes+0x2c4,500);
    assert(native_bind(carrier.bytes,begin,begin)==0);
    assert(native_spawn_allowed(event_manager.bytes,events.bytes+0xd4,entity_manager.bytes)==1);
    assert(native_spawn_allowed(event_manager.bytes,events.bytes+0x27c,entity_manager.bytes)==0);
    assert(native_spawn_allowed(event_manager.bytes,events.bytes+0x350,entity_manager.bytes)==0);
    put_u16(carrier.bytes+0x282,2); put_float(carrier.bytes+0x2c4,0);
    assert(native_spawn_allowed(event_manager.bytes,events.bytes+0x1a8,entity_manager.bytes)==0);
    assert(native_spawn_allowed(event_manager.bytes,events.bytes+0x424,entity_manager.bytes)==1);
    assert(guard_accepts==1 && guard_skips==3);
    assert(native_spawn_allowed(event_manager.bytes,(void *)(begin+4096*0xd4),entity_manager.bytes)==1);
    assert(native_record(overflow,begin,begin+4096*0xd4)==overflow);
    assert(native_spawn_allowed(event_manager.bytes,(void *)(begin+4096*0xd4),entity_manager.bytes)==0);
    puts("Carrier-dependent plane spawn tests passed.");
    return 0;
}
