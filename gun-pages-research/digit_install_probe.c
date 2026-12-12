#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
extern void gun_digit_hook(void);
int install_digit_probe(void) {
    static const unsigned char expected[]={0x33,0xc9,0x8a,0x0d,0x84,0xb0,0x69,0x00};
    unsigned char *p; int32_t displacement;
#ifdef GUN_DIGIT_INSTALL_TEST
    extern unsigned char gun_digit_test_memory[0x1000];
    p=gun_digit_test_memory+0xe59;
#else
    DWORD old; p=(unsigned char *)(uintptr_t)0x4b2e59;
#ifdef GUN_PAGE_CONTROL_PROBE
    static const unsigned char win_key_instruction[]={0x83,0x78,0x04,0x77};
    unsigned char *win_key=(unsigned char *)(uintptr_t)0x4b66f4;
    DWORD key_protection;
    if(memcmp(win_key,win_key_instruction,sizeof win_key_instruction)) return 0;
#endif
#endif
    if(memcmp(p,expected,sizeof expected)) return 0;
#ifndef GUN_DIGIT_INSTALL_TEST
    if(!VirtualProtect(p,sizeof expected,PAGE_EXECUTE_READWRITE,&old)) return 0;
#ifdef GUN_PAGE_CONTROL_PROBE
    if(!VirtualProtect(win_key+3,1,PAGE_EXECUTE_READWRITE,&key_protection)) {
        VirtualProtect(p,sizeof expected,old,&old);
        return 0;
    }
    win_key[3]='z';
    FlushInstructionCache(GetCurrentProcess(),win_key,sizeof win_key_instruction);
    VirtualProtect(win_key+3,1,key_protection,&key_protection);
#endif
#endif
    displacement=(int32_t)((uintptr_t)gun_digit_hook-0x4b2e59u-5);
    p[0]=0xe9; memcpy(p+1,&displacement,4); memset(p+5,0x90,3);
#ifndef GUN_DIGIT_INSTALL_TEST
    FlushInstructionCache(GetCurrentProcess(),p,sizeof expected);
    VirtualProtect(p,sizeof expected,old,&old);
#endif
    return 1;
}
