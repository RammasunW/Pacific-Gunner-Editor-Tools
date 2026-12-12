#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
void ship_speed_reset(void);
void ship_speed_record(char *,uintptr_t,uintptr_t);
int ship_speed_allowed(uintptr_t,uintptr_t);
void ship_speed_bind(void *,uintptr_t,uintptr_t);
void ship_speed_forget(void *);
void ship_speed_prune(void *);
void ship_speed_scale(void *,float *);
extern unsigned ship_speed_parse_errors;
typedef union { double align; unsigned char b[0x500]; } memory;
static void scale_check(void *owner,float factor){float d[3]={2,7,-4};ship_speed_scale(owner,d);assert(d[0]==2*factor && d[1]==7 && d[2]==-4*factor);}
int main(void){
    memory first,second,other,plane,manager;
    uintptr_t base=0x1000;
    char a[]=" id=slow speed=0.5 move=turn turn_rate=2\n";
    char b[]=" move=ellipse speed=12 center_x=0 radius_x=100\n";
    char zero[]=" speed=0\n", omitted[]=" move=turn turn_rate=1\n";
    char duplicate[]=" speed=2 speed=3\n", negative[]=" speed=-1\n";
    char big[]=" speed=101\n",nan[]=" speed=nan\n", malformed[]=" speed=1xyz\n";
    memset(&first,0,sizeof first);memset(&second,0,sizeof second);memset(&other,0,sizeof other);memset(&plane,0,sizeof plane);memset(&manager,0,sizeof manager);
    *(uint16_t *)(first.b+0x280)=6;*(uint16_t *)(second.b+0x280)=14;*(uint16_t *)(other.b+0x280)=6;*(uint16_t *)(plane.b+0x280)=12;
    ship_speed_reset();ship_speed_record(a,base,base);ship_speed_record(b,base,base+0xd4);
    ship_speed_record(zero,base,base+2*0xd4);ship_speed_record(omitted,base,base+3*0xd4);
    assert(!strstr(a,"speed=") && strstr(a,"id=slow") && strstr(a,"move=turn"));
    assert(!strstr(b,"speed=") && strstr(b,"move=ellipse"));
    assert(ship_speed_allowed(base,base) && ship_speed_allowed(base+0xd4,base));
    ship_speed_bind(first.b,base,base);ship_speed_bind(second.b,base+0xd4,base);ship_speed_bind(other.b,base+2*0xd4,base);
    scale_check(first.b,0.5f);scale_check(second.b,12.0f);scale_check(other.b,0.0f);scale_check(plane.b,1.0f);
    ship_speed_bind(plane.b,base,base);scale_check(plane.b,1.0f);
    ship_speed_bind(first.b,base+3*0xd4,base);scale_check(first.b,0.5f); /* omitted attachment does not reset */
    ship_speed_record(duplicate,base,base+4*0xd4);ship_speed_record(negative,base,base+5*0xd4);
    ship_speed_record(big,base,base+6*0xd4);ship_speed_record(nan,base,base+7*0xd4);ship_speed_record(malformed,base,base+8*0xd4);
    assert(ship_speed_parse_errors==5 && !ship_speed_allowed(base+4*0xd4,base) && !ship_speed_allowed(base+5*0xd4,base));
    assert(!ship_speed_allowed(base+6*0xd4,base) && !ship_speed_allowed(base+7*0xd4,base) && !ship_speed_allowed(base+8*0xd4,base));
    ship_speed_forget(first.b);scale_check(first.b,1.0f);
    *(uint32_t *)(manager.b+0x4b4)=1;*(void **)(manager.b+4)=second.b;ship_speed_prune(manager.b);
    scale_check(second.b,12.0f);scale_check(other.b,1.0f);
    ship_speed_reset();scale_check(second.b,1.0f);
    puts("Ship speed parsing, defaults, bounds, lifetime and horizontal scaling passed.");return 0;
}
