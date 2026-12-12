#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>

/* event_add_ammo reaches 0x4b67b0. The original ten-slot limit stays in
 * place in this diagnostic: only equivalent routing for slots 0..9 is
 * exercised. The ESI, ECX, EAX and EDX multiply sites all need routing. */
struct ammo_site { uint32_t address; unsigned char original[6]; unsigned char route; };
static const struct ammo_site sites[]={
    {0x4b67df,{0x69,0xc9,0x1c,0x01,0x00,0x00},0},
    {0x4b6800,{0x69,0xf6,0x7c,0x11,0x00,0x00},1},
    {0x4b6830,{0x69,0xd2,0x7c,0x11,0x00,0x00},2},
    {0x4b6843,{0x69,0xc9,0x7c,0x11,0x00,0x00},3},
    {0x4b685c,{0x69,0xc0,0x7c,0x11,0x00,0x00},4},
    {0x4b6884,{0x69,0xc0,0x7c,0x11,0x00,0x00},4},
    {0x4b689d,{0x69,0xd2,0x7c,0x11,0x00,0x00},2}
};
extern void route_station_ecx(void),route_weapon_esi(void),route_weapon_edx(void),route_weapon_ecx(void),route_weapon_eax(void);

static unsigned char *site_memory(uint32_t address) {
#ifdef GUN_INSTALL_TEST
    extern unsigned char gun_install_test_memory[0x3000];
    return gun_install_test_memory+(address-0x4b6000u);
#else
    return (unsigned char *)(uintptr_t)address;
#endif
}

int install_ammo_probe(void) {
    static const unsigned char limit[]={0x83,0x7d,0x08,0x0a};
    void (*const routes[])(void)={route_station_ecx,route_weapon_esi,route_weapon_edx,route_weapon_ecx,route_weapon_eax};
    size_t i;
#ifndef GUN_INSTALL_TEST
    DWORD old;
#endif
    if(memcmp(site_memory(0x4b67cd),limit,sizeof limit)) return 0;
    for(i=0;i<sizeof sites/sizeof sites[0];i++)
        if(sites[i].route>=5 || memcmp(site_memory(sites[i].address),sites[i].original,6)) return 0;
#ifndef GUN_INSTALL_TEST
    if(!VirtualProtect((void *)0x4b6000,0x3000,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
    for(i=0;i<sizeof sites/sizeof sites[0];i++) {
        unsigned char *p=site_memory(sites[i].address);
        int32_t displacement=(int32_t)((uintptr_t)routes[sites[i].route]-sites[i].address-5);
        p[0]=0xe8; memcpy(p+1,&displacement,4); p[5]=0x90;
    }
#ifndef GUN_INSTALL_TEST
    FlushInstructionCache(GetCurrentProcess(),(void *)0x4b6000,0x3000);
    VirtualProtect((void *)0x4b6000,0x3000,old,&old);
#endif
    return 1;
}
