#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>

/* Page stays at zero in this probe. The getters still pop their own argument;
 * the last hook reproduces the comparison flags used by the following JNE. */
struct page_site { uint32_t address; unsigned char original[6]; unsigned len; };
static const struct page_site sites[] = {
    {0x47b01f,{0xe8,0xed,0x76,0xf8,0xff,0},5},
    {0x47b03a,{0xe8,0x50,0x8a,0xf8,0xff,0},5},
    {0x47b257,{0x8b,0x4d,0xb0,0x3b,0x4d,0xcc},6}
};
extern void hud_activity_getter(void),hud_ammo_getter(void),hud_selected_compare(void);

static unsigned char *site_memory(uint32_t address) {
#ifdef GUN_PAGE_INSTALL_TEST
    extern unsigned char gun_page_test_memory[0x1000];
    return gun_page_test_memory+(address-0x47b000u);
#else
    return (unsigned char *)(uintptr_t)address;
#endif
}

int install_hud_page_probe(void) {
    void (*const routes[])(void)={hud_activity_getter,hud_ammo_getter,hud_selected_compare};
    size_t i;
#ifndef GUN_PAGE_INSTALL_TEST
    DWORD old;
#endif
    for(i=0;i<sizeof sites/sizeof sites[0];i++)
        if(memcmp(site_memory(sites[i].address),sites[i].original,sites[i].len)) return 0;
#ifndef GUN_PAGE_INSTALL_TEST
    if(!VirtualProtect((void *)0x47b000,0x1000,PAGE_EXECUTE_READWRITE,&old)) return 0;
#endif
    for(i=0;i<sizeof sites/sizeof sites[0];i++) {
        unsigned char *p=site_memory(sites[i].address);
        int32_t displacement=(int32_t)((uintptr_t)routes[i]-sites[i].address-5);
        p[0]=0xe8; memcpy(p+1,&displacement,4);
        if(sites[i].len==6) p[5]=0x90;
    }
#ifndef GUN_PAGE_INSTALL_TEST
    FlushInstructionCache(GetCurrentProcess(),(void *)0x47b000,0x1000);
    VirtualProtect((void *)0x47b000,0x1000,old,&old);
#endif
    return 1;
}
