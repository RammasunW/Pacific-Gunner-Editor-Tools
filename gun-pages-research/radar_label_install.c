#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
extern void gun_radar_label_override(void);
int install_radar_label_probe(void) {
    static const unsigned char expected[]={0x55,0x83,0xca,0xff,0x89,0xe5};
    unsigned char *p; int32_t rel;
#ifdef GUN_RADAR_LABEL_INSTALL_TEST
    extern unsigned char gun_radar_label_test_memory[6]; p=gun_radar_label_test_memory;
#else
    DWORD old; p=(unsigned char *)(uintptr_t)0x6af75e;
#endif
    if(memcmp(p,expected,sizeof expected)) return 0;
#ifndef GUN_RADAR_LABEL_INSTALL_TEST
    if(!VirtualProtect(p,sizeof expected,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
    rel=(int32_t)((uintptr_t)gun_radar_label_override-0x6af75eu-5);
    p[0]=0xe9; memcpy(p+1,&rel,4); p[5]=0x90;
#ifndef GUN_RADAR_LABEL_INSTALL_TEST
    FlushInstructionCache(GetCurrentProcess(),p,sizeof expected); VirtualProtect(p,sizeof expected,old,&old);
#endif
    return 1;
}
