#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
/* Gameplay station accesses for moving, aiming and tracking entities. This
 * diagnostic does not change loop bounds or enable extra positions. */
struct world_site { uint32_t at; unsigned char bytes[6]; unsigned char route; };
#include "world_sites.generated.h"
extern void route_station_eax(void),route_station_ecx(void),route_station_edx(void),route_station_edi(void);
static unsigned char *site_memory(uint32_t at) {
#ifdef GUN_WORLD_INSTALL_TEST
    extern unsigned char gun_world_test_memory[0x58000]; return gun_world_test_memory+(at-0x457000u);
#else
    return (unsigned char *)(uintptr_t)at;
#endif
}
int install_world_station_probe(void) {
    void (*routes[])(void)={route_station_eax,route_station_ecx,route_station_edx,route_station_edi};
    size_t i;
    for(i=0;i<sizeof world_sites/sizeof world_sites[0];i++)
        if(world_sites[i].route>=4 || memcmp(site_memory(world_sites[i].at),world_sites[i].bytes,6)) return 0;
    for(i=0;i<sizeof world_sites/sizeof world_sites[0];i++) {
        unsigned char *p=site_memory(world_sites[i].at); int32_t rel;
#ifndef GUN_WORLD_INSTALL_TEST
        DWORD old;
        if(!VirtualProtect(p,6,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
        rel=(int32_t)((uintptr_t)routes[world_sites[i].route]-world_sites[i].at-5);
        p[0]=0xe8; memcpy(p+1,&rel,4); p[5]=0x90;
#ifndef GUN_WORLD_INSTALL_TEST
        FlushInstructionCache(GetCurrentProcess(),p,6); VirtualProtect(p,6,old,&old);
#endif
    }
    return 1;
}
