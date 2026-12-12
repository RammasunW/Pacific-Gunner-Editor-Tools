#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct player_site { uint32_t address; unsigned char original[6]; unsigned char route; };
#ifdef GUN_FIRE_INSTALL_TEST
#include "fire_sites.generated.h"
#define TEST_SITES fire_sites
#define TEST_MEMORY gun_fire_test_memory
#define TEST_INSTALL install_fire_probe
#define TEST_BASE 0x4b4000u
#define TEST_FILE_OFFSET 0xb4000
#else
#include "player_sites.generated.h"
#define TEST_SITES player_sites
#define TEST_MEMORY gun_player_test_memory
#define TEST_INSTALL install_player_probe
#define TEST_BASE 0x4b2000u
#define TEST_FILE_OFFSET 0xb2000
#endif
unsigned char TEST_MEMORY[0x3000];
int TEST_INSTALL(void);
void route_station_eax(void) {} void route_station_ecx(void) {} void route_station_edx(void) {} void route_station_edi(void) {}
void route_weapon_eax(void) {} void route_weapon_ecx(void) {} void route_weapon_edx(void) {} void route_weapon_esi(void) {}
static void check(int ok) { if(!ok) { fputs("Player route installation failed\n",stderr); exit(1); } }
int main(int argc,char **argv) {
    void (*routes[])(void)={route_station_eax,route_station_ecx,route_station_edx,route_station_edi,
                           route_weapon_eax,route_weapon_ecx,route_weapon_edx,route_weapon_esi};
    unsigned char orig[0x3000],mask[0x3000]={0}; FILE *f; size_t i,j;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,TEST_FILE_OFFSET,SEEK_SET) && fread(orig,1,sizeof orig,f)==sizeof orig); fclose(f);
    memcpy(TEST_MEMORY,orig,sizeof orig);
    TEST_MEMORY[TEST_SITES[10].address-TEST_BASE]^=1;
    check(!TEST_INSTALL());
    check(!memcmp(TEST_MEMORY+(TEST_SITES[0].address-TEST_BASE),TEST_SITES[0].original,6));
    memcpy(TEST_MEMORY,orig,sizeof orig); check(TEST_INSTALL());
    for(i=0;i<sizeof TEST_SITES/sizeof TEST_SITES[0];i++) {
        const struct player_site *s=&TEST_SITES[i]; unsigned pos=s->address-TEST_BASE; int32_t rel;
        check(TEST_MEMORY[pos]==0xe8 && TEST_MEMORY[pos+5]==0x90);
        memcpy(&rel,TEST_MEMORY+pos+1,4);
        check((uintptr_t)(s->address+5+rel)==(uintptr_t)routes[s->route]);
        for(j=0;j<6;j++) mask[pos+j]=1;
    }
    for(i=0;i<sizeof orig;i++) if(!mask[i]) check(orig[i]==TEST_MEMORY[i]);
    puts("Player record route installation checks passed"); return 0;
}
