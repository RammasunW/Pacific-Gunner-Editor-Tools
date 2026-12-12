#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
/* Re-home the aircraft ownership table without raising its native limits. */
static void *plane_owners[20];
static const uint32_t fields[]={0x78c2b6,0x78c40e,0x78c446,0x78c50e,
                                0x78c55e,0x78c608,0x78c69d,0x78c6d7};
void **gun_plane_owners(void) { return plane_owners; }
static unsigned char *site_memory(uint32_t at) {
#ifdef GUN_PLANE_OWNER_INSTALL_TEST
    extern unsigned char gun_plane_owner_test_memory[0x1000]; return gun_plane_owner_test_memory+(at-0x78c000u);
#else
    return (unsigned char *)(uintptr_t)at;
#endif
}
int install_plane_owner_probe(void) {
    static const unsigned char original[]={0x60,0xd6,0x78,0x00};
    uint32_t replacement=(uint32_t)(uintptr_t)plane_owners; size_t i;
#ifndef GUN_PLANE_OWNER_INSTALL_TEST
    DWORD old;
#endif
    for(i=0;i<sizeof fields/sizeof fields[0];i++) if(memcmp(site_memory(fields[i]),original,4)) return 0;
#ifndef GUN_PLANE_OWNER_INSTALL_TEST
    if(!VirtualProtect((void *)0x78c000,0x1000,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
    for(i=0;i<sizeof fields/sizeof fields[0];i++) memcpy(site_memory(fields[i]),&replacement,4);
#ifndef GUN_PLANE_OWNER_INSTALL_TEST
    FlushInstructionCache(GetCurrentProcess(),(void *)0x78c000,0x1000);
    VirtualProtect((void *)0x78c000,0x1000,old,&old);
#endif
    return 1;
}
