#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct world_site { uint32_t at; unsigned char bytes[6]; unsigned char route; };
#include "world_sites.generated.h"
unsigned char gun_world_test_memory[0x58000];
int install_world_station_probe(void);
void route_station_eax(void) {} void route_station_ecx(void) {} void route_station_edx(void) {} void route_station_edi(void) {}
static void check(int ok) { if(!ok) { fputs("World station routing failed\n",stderr); exit(1); } }
int main(int argc,char **argv) {
    void (*routes[])(void)={route_station_eax,route_station_ecx,route_station_edx,route_station_edi};
    static unsigned char original[0x58000],mask[0x58000]; FILE *f; size_t i,j;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0x57000,SEEK_SET) && fread(original,1,sizeof original,f)==sizeof original); fclose(f);
    memcpy(gun_world_test_memory,original,sizeof original); gun_world_test_memory[world_sites[30].at-0x457000]^=1;
    check(!install_world_station_probe()); check(gun_world_test_memory[world_sites[0].at-0x457000]==original[world_sites[0].at-0x457000]);
    memcpy(gun_world_test_memory,original,sizeof original); check(install_world_station_probe());
    for(i=0;i<sizeof world_sites/sizeof world_sites[0];i++) {
        const struct world_site *s=&world_sites[i]; unsigned pos=s->at-0x457000; int32_t rel;
        check(gun_world_test_memory[pos]==0xe8 && gun_world_test_memory[pos+5]==0x90);
        memcpy(&rel,gun_world_test_memory+pos+1,4); check((uintptr_t)(s->at+5+rel)==(uintptr_t)routes[s->route]);
        for(j=0;j<6;j++) mask[pos+j]=1;
    }
    for(i=0;i<sizeof original;i++) if(!mask[i]) check(original[i]==gun_world_test_memory[i]);
    puts("Game-object station routes validated against baseline"); return 0;
}
