#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>

/* Diagnostic only: page remains zero, so the visible bars must continue to
 * represent the original ten records. HUD sprite indexing is untouched. */
struct hud_site { uint32_t address; unsigned char original[6]; unsigned char route; };
static const struct hud_site sites[]={
    {0x47b136,{0x69,0xff,0x1c,0x01,0x00,0x00},0},
    {0x47b144,{0x69,0xc9,0x1c,0x01,0x00,0x00},1}
};
extern void route_hud_station_edi(void),route_hud_station_ecx(void);

static unsigned char *site_memory(uint32_t address) {
#ifdef GUN_HUD_INSTALL_TEST
    extern unsigned char gun_hud_test_memory[0x1000];
    return gun_hud_test_memory+(address-0x47b000u);
#else
    return (unsigned char *)(uintptr_t)address;
#endif
}

int install_hud_probe(void) {
    static const unsigned char limit[]={0x83,0x7d,0xb0,0x0a};
    void (*const routes[])(void)={route_hud_station_edi,route_hud_station_ecx};
    size_t i;
#ifndef GUN_HUD_INSTALL_TEST
    DWORD old;
#endif
    if(memcmp(site_memory(0x47b00c),limit,sizeof limit)) return 0;
    for(i=0;i<sizeof sites/sizeof sites[0];i++)
        if(sites[i].route>=2 || memcmp(site_memory(sites[i].address),sites[i].original,6)) return 0;
#ifndef GUN_HUD_INSTALL_TEST
    if(!VirtualProtect((void *)0x47b000,0x1000,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
    for(i=0;i<sizeof sites/sizeof sites[0];i++) {
        unsigned char *p=site_memory(sites[i].address);
        int32_t displacement=(int32_t)((uintptr_t)routes[sites[i].route]-sites[i].address-5);
        p[0]=0xe8; memcpy(p+1,&displacement,4); p[5]=0x90;
    }
#ifndef GUN_HUD_INSTALL_TEST
    FlushInstructionCache(GetCurrentProcess(),(void *)0x47b000,0x1000);
    VirtualProtect((void *)0x47b000,0x1000,old,&old);
#endif
    return 1;
}
