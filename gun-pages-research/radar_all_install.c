#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
extern void radar_position_getter(void),radar_activity_getter(void),radar_ammo_getter(void);
extern void route_hud_station_edi(void),route_hud_station_ecx(void),route_station_edi(void),route_station_ecx(void);
extern void radar_vector_edx(void),radar_vector_ecx(void),radar_vector_x(void),radar_vector_z(void);
extern void radar_digit_width_hook(void);
struct site { uint32_t at; unsigned char before[7]; unsigned char len,route; };
static const struct site vectors[]={
    {0x47a857,{0x8d,0x94,0x10,0x8c,0x02,0,0},7,0},
    {0x47aa09,{0x8d,0x8c,0x10,0x8c,0x02,0,0},7,1},
    {0x47aa2d,{0x8d,0x8c,0x10,0x8c,0x02,0,0},7,1},
    {0x47aa59,{0x8d,0x8c,0x0a,0x8c,0x02,0,0},7,1},
    {0x47bad0,{0xd9,0x84,0x10,0x8c,0x02,0,0},7,2},
    {0x47bb0c,{0xd9,0x84,0x0a,0x94,0x02,0,0},7,3}
};
struct loop { uint32_t at; unsigned char bytes[4]; };
static const struct loop loops[]={
    {0x47a828,{0x83,0x7d,0xec,0x0a}},
    {0x47a9d0,{0x83,0x7d,0xec,0x0a}},
    {0x47baa0,{0x83,0x7d,0x94,0x0a}}
};
static const uint32_t calls[]={0x47a83d,0x47bab5,0x47bb4a,0x47bb69,0x47bb77};
static const uint32_t original_targets[]={0x4030a8,0x402ac2,0x402086};
static int installed;
int radar_all_is_installed(void) { return installed; }
static unsigned char *site_memory(uint32_t at) {
#ifdef GUN_RADAR_ALL_INSTALL_TEST
    extern unsigned char gun_radar_all_test_memory[0x2000]; return gun_radar_all_test_memory+(at-0x47a000u);
#else
    return (unsigned char *)(uintptr_t)at;
#endif
}
static int has_call(uint32_t at,void (*target)(void),int nop) {
    unsigned char *p=site_memory(at); int32_t rel;
    if(p[0]!=0xe8 || (nop && p[5]!=0x90)) return 0;
    memcpy(&rel,p+1,4); return (uint32_t)(at+5+rel)==(uint32_t)(uintptr_t)target;
}
int validate_radar_all(void) {
    static const unsigned char width_push[]={0x68,0xbe,0x30,0x99,0x3c};
    void (*old[])(void)={radar_position_getter,radar_activity_getter,radar_ammo_getter,route_hud_station_edi,route_hud_station_ecx}; size_t i;
    if(memcmp(site_memory(0x47bc22),width_push,sizeof width_push)) return 0;
    for(i=0;i<sizeof vectors/sizeof vectors[0];i++) if(memcmp(site_memory(vectors[i].at),vectors[i].before,vectors[i].len)) return 0;
    for(i=0;i<sizeof loops/sizeof loops[0];i++) if(memcmp(site_memory(loops[i].at),loops[i].bytes,4)) return 0;
    for(i=0;i<5;i++) if(!has_call(calls[i],old[i],i>=3)) return 0;
    return 1;
}
static void write_call(uint32_t at,uintptr_t dest,unsigned len) {
    unsigned char *p=site_memory(at); int32_t rel=(int32_t)(dest-at-5);
    p[0]=0xe8; memcpy(p+1,&rel,4); if(len>5) memset(p+5,0x90,len-5);
}
int install_radar_all(void) {
    void (*routes[])(void)={radar_vector_edx,radar_vector_ecx,radar_vector_x,radar_vector_z}; size_t i;
#ifndef GUN_RADAR_ALL_INSTALL_TEST
    DWORD old;
#endif
    if(!validate_radar_all()) return 0;
#ifndef GUN_RADAR_ALL_INSTALL_TEST
    if(!VirtualProtect((void *)0x47a000,0x2000,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
    for(i=0;i<sizeof vectors/sizeof vectors[0];i++) write_call(vectors[i].at,(uintptr_t)routes[vectors[i].route],vectors[i].len);
    for(i=0;i<sizeof loops/sizeof loops[0];i++) site_memory(loops[i].at)[3]=20;
    for(i=0;i<3;i++) write_call(calls[i],original_targets[i],5);
    write_call(calls[3],(uintptr_t)route_station_edi,6);
    write_call(calls[4],(uintptr_t)route_station_ecx,6);
    write_call(0x47bc22,(uintptr_t)radar_digit_width_hook,5);
    installed=1;
#ifndef GUN_RADAR_ALL_INSTALL_TEST
    FlushInstructionCache(GetCurrentProcess(),(void *)0x47a000,0x2000);
    VirtualProtect((void *)0x47a000,0x2000,old,&old);
#endif
    return 1;
}
