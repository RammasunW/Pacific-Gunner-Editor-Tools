#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
/* Radar keeps ten visible labels; only their data lookups follow the page. */
struct radar_site { uint32_t at; unsigned char bytes[6]; unsigned char len,route; };
static const struct radar_site sites[]={
    {0x47a83d,{0xe8,0x66,0x88,0xf8,0xff},5,0},
    {0x47bab5,{0xe8,0x08,0x70,0xf8,0xff},5,1},
    {0x47bb4a,{0xe8,0x37,0x65,0xf8,0xff},5,2},
    {0x47bb69,{0x69,0xff,0x1c,0x01,0,0},6,3},
    {0x47bb77,{0x69,0xc9,0x1c,0x01,0,0},6,4},
    {0x4b6b1c,{0x69,0xc9,0x1c,0x01,0,0},6,5},
    {0x4b6c00,{0x69,0xc0,0x7c,0x11,0,0},6,6}
};
extern void radar_position_getter(void),radar_activity_getter(void),radar_ammo_getter(void);
extern void route_hud_station_edi(void),route_hud_station_ecx(void),route_station_ecx(void),route_weapon_eax(void);
static unsigned char *site_memory(uint32_t at) {
#ifdef GUN_RADAR_INSTALL_TEST
    extern unsigned char gun_radar_ui_memory[0x2000],gun_radar_getter_memory[0x1000];
    return at<0x480000 ? gun_radar_ui_memory+(at-0x47a000u) : gun_radar_getter_memory+(at-0x4b6000u);
#else
    return (unsigned char *)(uintptr_t)at;
#endif
}
int install_radar_probe(void) {
    void (*routes[])(void)={radar_position_getter,radar_activity_getter,radar_ammo_getter,
                            route_hud_station_edi,route_hud_station_ecx,route_station_ecx,route_weapon_eax};
    size_t i;
    for(i=0;i<sizeof sites/sizeof sites[0];i++)
        if(sites[i].route>=7 || memcmp(site_memory(sites[i].at),sites[i].bytes,sites[i].len)) return 0;
    for(i=0;i<sizeof sites/sizeof sites[0];i++) {
        unsigned char *p=site_memory(sites[i].at); int32_t rel;
#ifndef GUN_RADAR_INSTALL_TEST
        DWORD old;
        if(!VirtualProtect(p,sites[i].len,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
        rel=(int32_t)((uintptr_t)routes[sites[i].route]-sites[i].at-5);
        p[0]=0xe8; memcpy(p+1,&rel,4); if(sites[i].len==6) p[5]=0x90;
#ifndef GUN_RADAR_INSTALL_TEST
        FlushInstructionCache(GetCurrentProcess(),p,sites[i].len); VirtualProtect(p,sites[i].len,old,&old);
#endif
    }
    return 1;
}
