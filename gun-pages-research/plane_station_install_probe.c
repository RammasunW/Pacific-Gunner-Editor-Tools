#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
extern void plane_station_transform(void),route_station_ebx_to_eax(void);
static unsigned char *site_memory(uint32_t at) {
#ifdef GUN_PLANE_STATION_TEST
    extern unsigned char gun_plane_station_test_memory[0x1000]; return gun_plane_station_test_memory+(at-0x78c000u);
#else
    return (unsigned char *)(uintptr_t)at;
#endif
}
int install_plane_station_probe(void) {
    static const unsigned char transform[]={0x55,0x89,0xe5,0x57,0x56};
    static const unsigned char health[]={0x69,0xc3,0x1c,0x01,0x00,0x00};
    unsigned char *p; int32_t rel;
#ifndef GUN_PLANE_STATION_TEST
    DWORD old;
#endif
    if(memcmp(site_memory(0x78c41e),transform,sizeof transform) ||
       memcmp(site_memory(0x78c6ea),health,sizeof health)) return 0;
#ifndef GUN_PLANE_STATION_TEST
    if(!VirtualProtect((void *)0x78c000,0x1000,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
    p=site_memory(0x78c41e); rel=(int32_t)((uintptr_t)plane_station_transform-0x78c41eu-5);
    p[0]=0xe9; memcpy(p+1,&rel,4);
    p=site_memory(0x78c6ea); rel=(int32_t)((uintptr_t)route_station_ebx_to_eax-0x78c6eau-5);
    p[0]=0xe8; memcpy(p+1,&rel,4); p[5]=0x90;
#ifndef GUN_PLANE_STATION_TEST
    FlushInstructionCache(GetCurrentProcess(),(void *)0x78c000,0x1000);
    VirtualProtect((void *)0x78c000,0x1000,old,&old);
#endif
    return 1;
}
