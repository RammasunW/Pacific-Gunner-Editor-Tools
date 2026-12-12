#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
extern void gun_session_spawn_hook(void),gun_session_reset_hook(void),gun_session_player_clear_hook(void),gun_session_player_update_hook(void);
static unsigned char *site_memory(uintptr_t at) {
#ifdef GUN_SESSION_INSTALL_TEST
    extern unsigned char gun_session_spawn_memory[5],gun_session_reset_memory[5],gun_session_clear_memory[5],gun_session_update_memory[5];
    return at==0x4a531e ? gun_session_spawn_memory : at==0x4875b0 ? gun_session_reset_memory : at==0x4a4442 ? gun_session_clear_memory : gun_session_update_memory;
#else
    return (unsigned char *)at;
#endif
}
static int patch(uintptr_t at,const unsigned char original[5],unsigned char op,void (*route)(void)) {
    unsigned char *p=site_memory(at); int32_t rel;
#ifndef GUN_SESSION_INSTALL_TEST
    DWORD old;
#endif
    if(memcmp(p,original,5)) return 0;
#ifndef GUN_SESSION_INSTALL_TEST
    if(!VirtualProtect(p,5,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
    rel=(int32_t)((uintptr_t)route-at-5); p[0]=op; memcpy(p+1,&rel,4);
#ifndef GUN_SESSION_INSTALL_TEST
    FlushInstructionCache(GetCurrentProcess(),p,5); VirtualProtect(p,5,old,&old);
#endif
    return 1;
}
int install_session_probe(void) {
    static const unsigned char spawn[]={0xe8,0x07,0xd9,0xf5,0xff};
    static const unsigned char reset[]={0xe9,0x48,0x4b,0x30,0x00};
    static const unsigned char clear[]={0xe8,0x57,0xd3,0xf5,0xff};
    static const unsigned char update[]={0x55,0x8b,0xec,0x6a,0xff};
    /* Verify all four before touching any. */
    if(memcmp(site_memory(0x4a531e),spawn,5) || memcmp(site_memory(0x4875b0),reset,5) || memcmp(site_memory(0x4a4442),clear,5) || memcmp(site_memory(0x4b2550),update,5)) return 0;
    if(!patch(0x4875b0,reset,0xe9,gun_session_reset_hook)) return 0;
    if(!patch(0x4a531e,spawn,0xe8,gun_session_spawn_hook)) return 0;
    if(!patch(0x4a4442,clear,0xe8,gun_session_player_clear_hook)) return 0;
    return patch(0x4b2550,update,0xe9,gun_session_player_update_hook);
}
