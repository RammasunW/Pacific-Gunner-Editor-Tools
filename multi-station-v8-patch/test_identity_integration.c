#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void native_reset(void);
const char *native_record(char *, uintptr_t, uintptr_t);
int native_bind(void *, uintptr_t, uintptr_t);
int native_active(void *);
void native_id_update(void *);
int native_condition_count(void *, void *);
extern unsigned identity_errors;

typedef union { double alignment; unsigned char bytes[0x500]; } memory;

static void set_ptr(void *at, void *value) { memcpy(at, &value, sizeof(value)); }
static void set_u16(void *at, uint16_t value) { memcpy(at, &value, sizeof(value)); }
static void set_u32(void *at, uint32_t value) { memcpy(at, &value, sizeof(value)); }
static void set_float(void *at, float value) { memcpy(at, &value, sizeof(value)); }

int main(void) {
    memory manager, event, first, second;
    char east[] = " id=east move=turn turn_rate=2\n";
    char west[] = " id=west\n";
    char duplicate[] = " id=east\n";
    char unknown[] = "id:unknown";
    char wait_east[] = "id:east";
    char wait_west[] = "id:west";
    char ship_category[] = "enemy_ship";
    char old_category[] = "enemy";
    memset(&manager,0,sizeof(manager)); memset(&event,0,sizeof(event));
    memset(&first,0,sizeof(first)); memset(&second,0,sizeof(second));
    native_reset();
    assert(*native_record(east,0x1000,0x1000) == '\n');
    assert(native_record(west,0x1000,0x10d4) == west);
    assert(strstr(west,"id=") == NULL);
    assert(native_record(duplicate,0x1000,0x11a8) == duplicate);
    assert(identity_errors == 1);
    set_u32(manager.bytes+0x4b4, 2);
    set_ptr(manager.bytes+4, first.bytes); set_ptr(manager.bytes+8, second.bytes);
    set_u16(first.bytes+0x280,14); set_u16(first.bytes+0x282,1); set_float(first.bytes+0x2c4,500);
    set_u16(second.bytes+0x280,14); set_u16(second.bytes+0x282,1); set_float(second.bytes+0x2c4,500);
    assert(native_bind(first.bytes,0x1000,0x1000)==0 && native_active(first.bytes));
    assert(native_bind(second.bytes,0x10d4,0x1000)==0 && !native_active(second.bytes));
    set_ptr(event.bytes+0x88, ship_category);
    assert(native_condition_count(manager.bytes,event.bytes)==2);
    set_ptr(event.bytes+0x88, wait_east);
    assert(native_condition_count(manager.bytes,event.bytes)==1);
    set_u16(second.bytes+0x282,2); set_float(second.bytes+0x2c4,0);
    native_id_update(manager.bytes);
    assert(native_condition_count(manager.bytes,event.bytes)==1);
    set_ptr(event.bytes+0x88, wait_west);
    assert(native_condition_count(manager.bytes,event.bytes)==0);
    set_ptr(event.bytes+0x88, wait_east);
    set_ptr(manager.bytes+4, NULL); /* removal alone does not mean destroyed */
    native_id_update(manager.bytes);
    assert(native_condition_count(manager.bytes,event.bytes)==1);
    set_ptr(event.bytes+0x88, unknown);
    assert(native_condition_count(manager.bytes,event.bytes)==1);
    set_u32(manager.bytes+0x4c0, 7); set_ptr(event.bytes+0x88, old_category);
    assert(native_condition_count(manager.bytes,event.bytes)==7);
    {
        char id_last[] = " move=turn turn_rate=-2 id=turning_ship\n";
        native_reset();
        assert(*native_record(id_last,0x1000,0x1000)=='\n');
        assert(native_bind(first.bytes,0x1000,0x1000)==0);
        assert(native_active(first.bytes));
    }
    puts("In-game identifier integration logic tests passed.");
    return 0;
}
