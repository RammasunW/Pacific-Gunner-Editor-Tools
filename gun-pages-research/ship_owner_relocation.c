#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>

/* Re-home the existing ship registry in twenty-slot storage while keeping
 * every native ten-slot limit unchanged. Only operand addresses are patched;
 * no code path may use slots 10–19 until all dependent loops are adapted. */
static void *ship_owners[20];
void **gun_ship_owners(void) { return ship_owners; }
static const uint32_t fields[]={0x6aed12,0x6af56f,0x6af633,0x6af691,0x6af6f1,
                                0x6af728,0x6af794,0x6af803,0x6af85a,0x6af90d};
static unsigned char *site_memory(uint32_t at) {
#ifdef GUN_OWNER_INSTALL_TEST
    extern unsigned char gun_owner_test_memory[0x2000]; return gun_owner_test_memory+(at-0x6ae000u);
#else
    return (unsigned char *)(uintptr_t)at;
#endif
}
int install_ship_owner_probe(void) {
    static const unsigned char original[]={0x00,0x3e,0x6b,0x00};
    uint32_t replacement=(uint32_t)(uintptr_t)ship_owners; size_t i;
#ifndef GUN_OWNER_INSTALL_TEST
    DWORD old;
#endif
    for(i=0;i<sizeof fields/sizeof fields[0];i++) if(memcmp(site_memory(fields[i]),original,4)) return 0;
#ifndef GUN_OWNER_INSTALL_TEST
    if(!VirtualProtect((void *)0x6ae000,0x2000,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
    for(i=0;i<sizeof fields/sizeof fields[0];i++) memcpy(site_memory(fields[i]),&replacement,4);
#ifndef GUN_OWNER_INSTALL_TEST
    FlushInstructionCache(GetCurrentProcess(),(void *)0x6ae000,0x2000);
    VirtualProtect((void *)0x6ae000,0x2000,old,&old);
#endif
    return 1;
}
