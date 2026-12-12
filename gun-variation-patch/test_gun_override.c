#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
void native_reset(void);
void native_record_gun_override(char *,uintptr_t,uintptr_t);
int native_gun_override(uintptr_t,uintptr_t);
const char *native_record(char *,uintptr_t,uintptr_t);
extern unsigned gun_override_errors;
int main(void) {
 uintptr_t b=0x1000; char a[]=" id=escort move=turn turn_rate=2 gun_type=3_inch\n";
 char normal[]=" attach_to=escort\n"; char bad[]=" gun_type=bogus\n";
 char dup[]=" gun_type=20_mm gun_type=3_inch\n"; char first[]=" gun_type=30_cal\n";
 native_reset(); native_record_gun_override(a,b,b); assert(native_gun_override(b,b)==4);
 assert(native_record(a,b,b)!=a); native_record_gun_override(normal,b,b+0xd4); assert(native_gun_override(b+0xd4,b)==-1);
 native_record_gun_override(bad,b,b+2*0xd4); assert(gun_override_errors==1 && native_gun_override(b+2*0xd4,b)==-1);
 native_record_gun_override(dup,b,b+3*0xd4); assert(gun_override_errors==2 && native_gun_override(b+3*0xd4,b)==-1);
 native_record_gun_override(first,b,b+4*0xd4); assert(native_gun_override(b+4*0xd4,b)==0);
 native_reset(); assert(native_gun_override(b,b)==-1); puts("Gun override parsing and existing movement options passed."); return 0;
}
