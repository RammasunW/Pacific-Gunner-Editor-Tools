#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>

/* Route the original activity and ammo getters to the same storage mapping
 * used by the allocator. The caller remains responsible for translating HUD
 * positions into logical station IDs. This probe does not change the limit. */
struct getter_site { uint32_t address; unsigned char original[6]; };
static const struct getter_site sites[] = {
    {0x4b6ac0, {0x69,0xc0,0x7c,0x11,0x00,0x00}},
    {0x4b6ba5, {0x69,0xc9,0x1c,0x01,0x00,0x00}}
};
extern void route_weapon_eax(void), route_station_ecx(void);

static unsigned char *site_memory(uint32_t address) {
#ifdef GUN_GETTER_INSTALL_TEST
    extern unsigned char gun_getter_test_memory[0x1000];
    return gun_getter_test_memory+(address-0x4b6000u);
#else
    return (unsigned char *)(uintptr_t)address;
#endif
}

int install_getter_probe(void) {
    void (*const routes[])(void) = {route_weapon_eax, route_station_ecx};
#ifndef GUN_GETTER_INSTALL_TEST
    DWORD old;
#endif
    size_t i;
    for (i=0;i<sizeof sites/sizeof sites[0];i++)
        if (memcmp(site_memory(sites[i].address),sites[i].original,6)) return 0;
#ifndef GUN_GETTER_INSTALL_TEST
    if (!VirtualProtect((void *)0x4b6000,0x1000,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
    for (i=0;i<sizeof sites/sizeof sites[0];i++) {
        unsigned char *p=site_memory(sites[i].address);
        int32_t displacement=(int32_t)((uintptr_t)routes[i]-sites[i].address-5);
        p[0]=0xe8; memcpy(p+1,&displacement,4); p[5]=0x90;
    }
#ifndef GUN_GETTER_INSTALL_TEST
    FlushInstructionCache(GetCurrentProcess(),(void *)0x4b6000,0x1000);
    VirtualProtect((void *)0x4b6000,0x1000,old,&old);
#endif
    return 1;
}
