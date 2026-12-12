#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct allocator_site { uint32_t address; unsigned char original[6]; unsigned char route; };
#include "allocator_sites.generated.h"
extern void route_station_ecx(void),route_station_edx(void),route_weapon_eax(void),route_weapon_edx(void);
extern volatile LONG gun_allocator_station_calls, gun_allocator_weapon_calls, gun_allocator_invalid_calls;
extern volatile LONG gun_allocator_extended_station_calls,gun_allocator_extended_weapon_calls;

static unsigned char *site_memory(uint32_t address) {
#ifdef GUN_INSTALL_TEST
    extern unsigned char gun_install_test_memory[0x3000];
    return gun_install_test_memory+(address-0x4b6000u);
#else
    return (unsigned char *)(uintptr_t)address;
#endif
}

/* This is a diagnostic patch: the original ten-position limit is unchanged.
 * Validate all sites before changing any, then change one protected region. */
int install_allocator_probe(void) {
    static const unsigned char limit[]={0x83,0x7d,0xec,0x0a};
    void (*const routes[])(void)={route_station_ecx,route_station_edx,route_weapon_eax,route_weapon_edx};
    size_t i;
#ifndef GUN_INSTALL_TEST
    DWORD old;
#endif
    if (memcmp(site_memory(0x4b6d48),limit,sizeof limit)) return 0;
    for(i=0;i<sizeof allocator_sites/sizeof allocator_sites[0];i++) {
        const struct allocator_site *s=&allocator_sites[i];
        if(s->route>=4 || memcmp(site_memory(s->address),s->original,6)) return 0;
    }
#ifndef GUN_INSTALL_TEST
    if(!VirtualProtect((void *)0x4b6000,0x3000,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
    for(i=0;i<sizeof allocator_sites/sizeof allocator_sites[0];i++) {
        const struct allocator_site *s=&allocator_sites[i];
        unsigned char *p=site_memory(s->address);
        int32_t displacement=(int32_t)((uintptr_t)routes[s->route]-s->address-5);
        p[0]=0xe8; memcpy(p+1,&displacement,4); p[5]=0x90;
    }
#ifndef GUN_INSTALL_TEST
    FlushInstructionCache(GetCurrentProcess(),(void *)0x4b6000,0x3000);
    VirtualProtect((void *)0x4b6000,0x3000,old,&old);
#endif
    return 1;
}

void report_allocator_probe(void) {
    static LONG previous_s=-1,previous_w=-1,previous_i=-1;
    static DWORD previous_time;
    LONG s=gun_allocator_station_calls,w=gun_allocator_weapon_calls,i=gun_allocator_invalid_calls;
    DWORD now=GetTickCount();
    FILE *f;
    if(!s && !w && !i) return;
    if(s==previous_s && w==previous_w && i==previous_i) return;
    if(previous_time && now-previous_time<1000) return;
    f=fopen("gun-allocator-probe.log","a");
    if(!f) return;
    fprintf(f,"station routes=%ld, weapon routes=%ld, invalid routes=%ld; extra station=%ld, extra weapon=%ld\n",s,w,i,gun_allocator_extended_station_calls,gun_allocator_extended_weapon_calls);
    fclose(f); previous_s=s; previous_w=w; previous_i=i; previous_time=now;
}
