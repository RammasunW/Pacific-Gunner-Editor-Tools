#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned char gun_aux_test_memory[0x1000];
int install_aux_station_probe(void);
void route_weapon_eax(void) {} void route_weapon_ecx(void) {} void route_station_ecx(void) {}
static void check(int ok) { if(!ok) { fputs("Auxiliary station routing failed\n",stderr); exit(1); } }
int main(int argc,char **argv) {
    static const unsigned offsets[]={0x9a0,0x9ed,0xc68,0xc81,0xc9d};
    void (*routes[])(void)={route_weapon_eax,route_weapon_ecx,route_weapon_ecx,route_station_ecx,route_station_ecx};
    unsigned char original[0x1000],mask[0x1000]={0}; FILE *f; unsigned i,j;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0xb6000,SEEK_SET) && fread(original,1,sizeof original,f)==sizeof original); fclose(f);
    memcpy(gun_aux_test_memory,original,sizeof original); gun_aux_test_memory[offsets[4]]^=1;
    check(!install_aux_station_probe()); check(gun_aux_test_memory[offsets[0]]==original[offsets[0]]);
    memcpy(gun_aux_test_memory,original,sizeof original); check(install_aux_station_probe());
    for(i=0;i<5;i++) {
        int32_t rel; unsigned pos=offsets[i]; check(gun_aux_test_memory[pos]==0xe8 && gun_aux_test_memory[pos+5]==0x90);
        memcpy(&rel,gun_aux_test_memory+pos+1,4); check((uintptr_t)(0x4b6000+pos+5+rel)==(uintptr_t)routes[i]);
        for(j=0;j<6;j++) mask[pos+j]=1;
    }
    for(i=0;i<sizeof original;i++) if(!mask[i]) check(original[i]==gun_aux_test_memory[i]);
    puts("Auxiliary station routes validated against baseline"); return 0;
}
