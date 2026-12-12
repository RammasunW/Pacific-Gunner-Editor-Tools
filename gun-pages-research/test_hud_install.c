#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned char gun_hud_test_memory[0x1000];
unsigned char *gun_routes_test_game;
int install_hud_probe(void);
extern void route_hud_station_edi(void),route_hud_station_ecx(void);
static void check(int ok,const char *message) { if(!ok){fprintf(stderr,"FAIL: %s\n",message);exit(1);} }
int main(int argc,char **argv) {
    static const uint32_t sites[]={0x47b136,0x47b144};
    void (*const routes[])(void)={route_hud_station_edi,route_hud_station_ecx};
    unsigned char original[0x1000],mask[0x1000]={0}; FILE *f; unsigned i,j;
    check(argc==2,"baseline argument"); f=fopen(argv[1],"rb"); check(f!=0,"open baseline");
    check(!fseek(f,0x7b000,SEEK_SET) && fread(original,1,sizeof original,f)==sizeof original,"read baseline"); fclose(f);
    memcpy(gun_hud_test_memory,original,sizeof original);
    gun_hud_test_memory[sites[1]-0x47b000]^=1;
    check(!install_hud_probe(),"reject altered instruction");
    check(gun_hud_test_memory[sites[0]-0x47b000]!=0xe8,"no partial mutation");
    memcpy(gun_hud_test_memory,original,sizeof original);
    check(install_hud_probe(),"install expected sites");
    for(i=0;i<2;i++) {
        unsigned pos=sites[i]-0x47b000; int32_t rel;
        check(gun_hud_test_memory[pos]==0xe8 && gun_hud_test_memory[pos+5]==0x90,"call and nop");
        memcpy(&rel,gun_hud_test_memory+pos+1,4);
        check((uintptr_t)(sites[i]+5+rel)==(uintptr_t)routes[i],"route target");
        for(j=0;j<6;j++) mask[pos+j]=1;
    }
    for(i=0;i<sizeof original;i++) if(!mask[i]) check(original[i]==gun_hud_test_memory[i],"unrelated bytes preserved");
    check(gun_hud_test_memory[0x47b00f-0x47b000]==10,"ten HUD sprites retained");
    puts("HUD patch installation checks passed (isolated harness)");return 0;
}
