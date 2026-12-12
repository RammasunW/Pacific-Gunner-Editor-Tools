#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned char gun_core_test_memory[0x31000];
int install_core_station_probe(void);
void route_station_edi(void) {} void route_station_ecx(void) {} void route_station_edx(void) {} void route_station_eax(void) {}
void route_weapon_edx(void) {} void route_weapon_eax(void) {}
static void check(int ok) { if(!ok) { fputs("Core station routing install failed\n",stderr); exit(1); } }
int main(int argc,char **argv) {
    static const uint32_t sites[]={0x47ad23,0x47ad31,0x47ad5b,0x47b341,0x47ca74,0x47ca9a,0x47cabd,0x4a54b9,0x4a54ca,0x4a54de,0x4a54fe};
    void (*routes[])(void)={route_station_edi,route_station_ecx,route_station_edx,route_station_ecx,
                            route_station_eax,route_station_eax,route_station_eax,route_weapon_edx,route_station_eax,route_station_edx,route_weapon_eax};
    static unsigned char original[0x31000],mask[0x31000]; FILE *f; unsigned i,j;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0x7a000,SEEK_SET) && fread(original,1,sizeof original,f)==sizeof original); fclose(f);
    memcpy(gun_core_test_memory,original,sizeof original); gun_core_test_memory[sites[10]-0x47a000]^=1;
    check(!install_core_station_probe()); check(gun_core_test_memory[sites[0]-0x47a000]==original[sites[0]-0x47a000]);
    memcpy(gun_core_test_memory,original,sizeof original); check(install_core_station_probe());
    for(i=0;i<11;i++) {
        unsigned pos=sites[i]-0x47a000; int32_t rel;
        check(gun_core_test_memory[pos]==0xe8 && gun_core_test_memory[pos+5]==0x90);
        memcpy(&rel,gun_core_test_memory+pos+1,4); check((uintptr_t)(sites[i]+5+rel)==(uintptr_t)routes[i]);
        for(j=0;j<6;j++) mask[pos+j]=1;
    }
    for(i=0;i<sizeof original;i++) if(!mask[i]) check(original[i]==gun_core_test_memory[i]);
    puts("Current-gun HUD and removal routes validated against baseline"); return 0;
}
