#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned char gun_install_test_memory[0x3000];
unsigned char *gun_routes_test_game;
int install_ammo_probe(void);
extern void route_station_ecx(void),route_weapon_esi(void),route_weapon_edx(void),route_weapon_ecx(void),route_weapon_eax(void);
static void check(int ok,const char *message) { if(!ok){fprintf(stderr,"FAIL: %s\n",message);exit(1);} }
int main(int argc,char **argv) {
    static const uint32_t sites[]={0x4b67df,0x4b6800,0x4b6830,0x4b6843,0x4b685c,0x4b6884,0x4b689d};
    void (*const routes[])(void)={route_station_ecx,route_weapon_esi,route_weapon_edx,route_weapon_ecx,route_weapon_eax,route_weapon_eax,route_weapon_edx};
    unsigned char original[0x3000], mask[0x3000]={0}; FILE *f; unsigned i,j;
    check(argc==2,"baseline argument"); f=fopen(argv[1],"rb"); check(f!=0,"open baseline");
    check(!fseek(f,0xb6000,SEEK_SET) && fread(original,1,sizeof original,f)==sizeof original,"read baseline"); fclose(f);
    memcpy(gun_install_test_memory,original,sizeof original);
    gun_install_test_memory[sites[2]-0x4b6000]^=1;
    check(!install_ammo_probe(),"reject altered instruction");
    for(i=0;i<7;i++) check(gun_install_test_memory[sites[i]-0x4b6000]!=0xe8,"no partial mutation");
    memcpy(gun_install_test_memory,original,sizeof original);
    check(install_ammo_probe(),"install expected sites");
    for(i=0;i<7;i++) {
        unsigned pos=sites[i]-0x4b6000; int32_t rel;
        check(gun_install_test_memory[pos]==0xe8 && gun_install_test_memory[pos+5]==0x90,"call and nop");
        memcpy(&rel,gun_install_test_memory+pos+1,4);
        check((uintptr_t)(sites[i]+5+rel)==(uintptr_t)routes[i],"route target");
        for(j=0;j<6;j++) mask[pos+j]=1;
    }
    for(i=0;i<sizeof original;i++) if(!mask[i]) check(original[i]==gun_install_test_memory[i],"unrelated bytes preserved");
    check(gun_install_test_memory[0x4b67d0-0x4b6000]==10,"original slot limit retained");
    puts("ammo patch installation checks passed (isolated harness)"); return 0;
}
