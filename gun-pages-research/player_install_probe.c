#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>

/* Selected-gun aim, health, ammunition and camera record accesses. The
 * diagnostic leaves every original loop and the ten-gun limit unchanged. */
struct player_site { uint32_t address; unsigned char original[6]; unsigned char route; };
#include "player_sites.generated.h"
extern void route_station_eax(void),route_station_ecx(void),route_station_edx(void),route_station_edi(void);
extern void route_weapon_eax(void),route_weapon_ecx(void),route_weapon_edx(void),route_weapon_esi(void);

static unsigned char *site_memory(uint32_t address) {
#ifdef GUN_PLAYER_INSTALL_TEST
    extern unsigned char gun_player_test_memory[0x3000];
    return gun_player_test_memory+(address-0x4b2000u);
#else
    return (unsigned char *)(uintptr_t)address;
#endif
}

int install_player_probe(void) {
    void (*const routes[])(void)={route_station_eax,route_station_ecx,route_station_edx,route_station_edi,
                                  route_weapon_eax,route_weapon_ecx,route_weapon_edx,route_weapon_esi};
    size_t i;
#ifndef GUN_PLAYER_INSTALL_TEST
    DWORD old;
#endif
    for(i=0;i<sizeof player_sites/sizeof player_sites[0];i++) {
        const struct player_site *s=&player_sites[i];
        if(s->route>=8 || memcmp(site_memory(s->address),s->original,6)) return 0;
    }
#ifndef GUN_PLAYER_INSTALL_TEST
    if(!VirtualProtect((void *)0x4b2000,0x3000,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
    for(i=0;i<sizeof player_sites/sizeof player_sites[0];i++) {
        const struct player_site *s=&player_sites[i];
        unsigned char *p=site_memory(s->address);
        int32_t displacement=(int32_t)((uintptr_t)routes[s->route]-s->address-5);
        p[0]=0xe8; memcpy(p+1,&displacement,4); p[5]=0x90;
    }
#ifndef GUN_PLAYER_INSTALL_TEST
    FlushInstructionCache(GetCurrentProcess(),(void *)0x4b2000,0x3000);
    VirtualProtect((void *)0x4b2000,0x3000,old,&old);
#endif
    return 1;
}
