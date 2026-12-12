#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
struct site { uint32_t address; unsigned char expected[7]; unsigned len; };
static const struct site sites[]={
    {0x6b02b0,{0x55,0x89,0xe5,0x53,0x52},5},
    {0x6b02fa,{0x55,0x89,0xe5,0x8b,0x55,0x08},6},
    {0x6b031e,{0x55,0x89,0xe5,0x50,0x8b,0x55,0x08},7},
    {0x6b0361,{0x55,0x89,0xe5,0x56,0x53},5}
};
extern void ship_station_init_yaw(void),ship_station_health(void),ship_station_apply_yaw(void),ship_station_transform(void);
static unsigned char *site_memory(uint32_t at) {
#ifdef GUN_SHIP_INSTALL_TEST
    extern unsigned char gun_ship_test_memory[0x1000]; return gun_ship_test_memory+(at-0x6b0000u);
#else
    return (unsigned char *)(uintptr_t)at;
#endif
}
int install_ship_station_probe(void) {
    void (*routes[])(void)={ship_station_init_yaw,ship_station_health,ship_station_apply_yaw,ship_station_transform};
    size_t i;
#ifndef GUN_SHIP_INSTALL_TEST
    DWORD old;
#endif
    for(i=0;i<sizeof sites/sizeof sites[0];i++)
        if(memcmp(site_memory(sites[i].address),sites[i].expected,sites[i].len)) return 0;
#ifndef GUN_SHIP_INSTALL_TEST
    if(!VirtualProtect((void *)0x6b0000,0x1000,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
    for(i=0;i<sizeof sites/sizeof sites[0];i++) {
        unsigned char *p=site_memory(sites[i].address);
        int32_t rel=(int32_t)((uintptr_t)routes[i]-sites[i].address-5);
        p[0]=0xe9; memcpy(p+1,&rel,4); if(sites[i].len>5) memset(p+5,0x90,sites[i].len-5);
    }
#ifndef GUN_SHIP_INSTALL_TEST
    FlushInstructionCache(GetCurrentProcess(),(void *)0x6b0000,0x1000);
    VirtualProtect((void *)0x6b0000,0x1000,old,&old);
#endif
    return 1;
}
