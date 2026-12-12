#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned char gun_ship_test_memory[0x1000];
int install_ship_station_probe(void);
void ship_station_init_yaw(void) {} void ship_station_health(void) {} void ship_station_apply_yaw(void) {} void ship_station_transform(void) {}
static void check(int ok) { if(!ok) { fputs("Ship station installer failed\n",stderr); exit(1); } }
int main(int argc,char **argv) {
    static const uint32_t addresses[]={0x6b02b0,0x6b02fa,0x6b031e,0x6b0361};
    static const unsigned lengths[]={5,6,7,5};
    void (*routes[])(void)={ship_station_init_yaw,ship_station_health,ship_station_apply_yaw,ship_station_transform};
    unsigned char orig[0x1000],mask[0x1000]={0}; unsigned i,j; FILE *f;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0x277000,SEEK_SET) && fread(orig,1,sizeof orig,f)==sizeof orig); fclose(f);
    memcpy(gun_ship_test_memory,orig,sizeof orig); gun_ship_test_memory[0x31e]^=1;
    check(!install_ship_station_probe()); check(gun_ship_test_memory[0x2b0]==orig[0x2b0]);
    memcpy(gun_ship_test_memory,orig,sizeof orig); check(install_ship_station_probe());
    for(i=0;i<4;i++) {
        unsigned pos=addresses[i]-0x6b0000u; int32_t rel;
        check(gun_ship_test_memory[pos]==0xe9); memcpy(&rel,gun_ship_test_memory+pos+1,4);
        check((uintptr_t)(addresses[i]+5+rel)==(uintptr_t)routes[i]);
        for(j=0;j<lengths[i];j++) { mask[pos+j]=1; if(j>=5) check(gun_ship_test_memory[pos+j]==0x90); }
    }
    for(i=0;i<sizeof orig;i++) if(!mask[i]) check(orig[i]==gun_ship_test_memory[i]);
    puts("Ship helper patch table validated against baseline"); return 0;
}
