#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
/* Remaining per-weapon lookup and clear operations. Native loop bounds stay
 * unchanged in the diagnostic. */
struct aux_site { uint32_t at; unsigned char bytes[6]; unsigned char route; };
static const struct aux_site sites[]={
    {0x4b69a0,{0x69,0xc0,0x7c,0x11,0,0},0},
    {0x4b69ed,{0x69,0xc9,0x7c,0x11,0,0},1},
    {0x4b6c68,{0x69,0xc9,0x7c,0x11,0,0},1},
    {0x4b6c81,{0x69,0xc9,0x1c,0x01,0,0},2},
    {0x4b6c9d,{0x69,0xc9,0x1c,0x01,0,0},2}
};
extern void route_weapon_eax(void),route_weapon_ecx(void),route_station_ecx(void);
static unsigned char *site_memory(uint32_t at) {
#ifdef GUN_AUX_INSTALL_TEST
    extern unsigned char gun_aux_test_memory[0x1000]; return gun_aux_test_memory+(at-0x4b6000u);
#else
    return (unsigned char *)(uintptr_t)at;
#endif
}
int install_aux_station_probe(void) {
    void (*routes[])(void)={route_weapon_eax,route_weapon_ecx,route_station_ecx}; size_t i;
#ifndef GUN_AUX_INSTALL_TEST
    DWORD old;
#endif
    for(i=0;i<sizeof sites/sizeof sites[0];i++)
        if(sites[i].route>=3 || memcmp(site_memory(sites[i].at),sites[i].bytes,6)) return 0;
#ifndef GUN_AUX_INSTALL_TEST
    if(!VirtualProtect((void *)0x4b6000,0x1000,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
    for(i=0;i<sizeof sites/sizeof sites[0];i++) {
        unsigned char *p=site_memory(sites[i].at); int32_t rel=(int32_t)((uintptr_t)routes[sites[i].route]-sites[i].at-5);
        p[0]=0xe8; memcpy(p+1,&rel,4); p[5]=0x90;
    }
#ifndef GUN_AUX_INSTALL_TEST
    FlushInstructionCache(GetCurrentProcess(),(void *)0x4b6000,0x1000);
    VirtualProtect((void *)0x4b6000,0x1000,old,&old);
#endif
    return 1;
}
