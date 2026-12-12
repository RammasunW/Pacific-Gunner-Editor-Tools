#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
/* Selected-gun HUD and removal reads use logical indices, not visible slots.
 * Diagnostic keeps the original ten-position limit. */
struct core_site { uint32_t address; unsigned char bytes[6]; unsigned char route; };
static const struct core_site sites[]={
    {0x47ad23,{0x69,0xff,0x1c,0x01,0x00,0x00},0},
    {0x47ad31,{0x69,0xc9,0x1c,0x01,0x00,0x00},1},
    {0x47ad5b,{0x69,0xd2,0x1c,0x01,0x00,0x00},2},
    {0x47b341,{0x69,0xc9,0x1c,0x01,0x00,0x00},1},
    {0x47ca74,{0x69,0xc0,0x1c,0x01,0x00,0x00},4},
    {0x47ca9a,{0x69,0xc0,0x1c,0x01,0x00,0x00},4},
    {0x47cabd,{0x69,0xc0,0x1c,0x01,0x00,0x00},4},
    {0x4a54b9,{0x69,0xd2,0x7c,0x11,0x00,0x00},3},
    {0x4a54ca,{0x69,0xc0,0x1c,0x01,0x00,0x00},4},
    {0x4a54de,{0x69,0xd2,0x1c,0x01,0x00,0x00},2},
    {0x4a54fe,{0x69,0xc0,0x7c,0x11,0x00,0x00},5}
};
extern void route_station_edi(void),route_station_ecx(void),route_station_edx(void),route_station_eax(void);
extern void route_weapon_edx(void),route_weapon_eax(void);
static unsigned char *site_memory(uint32_t at) {
#ifdef GUN_CORE_INSTALL_TEST
    extern unsigned char gun_core_test_memory[0x31000];
    return gun_core_test_memory+(at-0x47a000u);
#else
    return (unsigned char *)(uintptr_t)at;
#endif
}
int install_core_station_probe(void) {
    void (*routes[])(void)={route_station_edi,route_station_ecx,route_station_edx,
                            route_weapon_edx,route_station_eax,route_weapon_eax};
    size_t i;
    for(i=0;i<sizeof sites/sizeof sites[0];i++)
        if(sites[i].route>=6 || memcmp(site_memory(sites[i].address),sites[i].bytes,6)) return 0;
    for(i=0;i<sizeof sites/sizeof sites[0];i++) {
        unsigned char *p=site_memory(sites[i].address); int32_t rel;
#ifndef GUN_CORE_INSTALL_TEST
        DWORD old;
        if(!VirtualProtect(p,6,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
        rel=(int32_t)((uintptr_t)routes[sites[i].route]-sites[i].address-5);
        p[0]=0xe8; memcpy(p+1,&rel,4); p[5]=0x90;
#ifndef GUN_CORE_INSTALL_TEST
        FlushInstructionCache(GetCurrentProcess(),p,6); VirtualProtect(p,6,old,&old);
#endif
    }
    return 1;
}
