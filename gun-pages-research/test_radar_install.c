#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned char gun_radar_ui_memory[0x2000],gun_radar_getter_memory[0x1000];
int install_radar_probe(void);
void radar_position_getter(void) {} void radar_activity_getter(void) {} void radar_ammo_getter(void) {}
void route_hud_station_edi(void) {} void route_hud_station_ecx(void) {} void route_station_ecx(void) {} void route_weapon_eax(void) {}
static void check(int ok) { if(!ok) { fputs("Radar route installation failed\n",stderr); exit(1); } }
int main(int argc,char **argv) {
    static const uint32_t addresses[]={0x47a83d,0x47bab5,0x47bb4a,0x47bb69,0x47bb77,0x4b6b1c,0x4b6c00};
    static const unsigned lengths[]={5,5,5,6,6,6,6};
    void (*routes[])(void)={radar_position_getter,radar_activity_getter,radar_ammo_getter,route_hud_station_edi,route_hud_station_ecx,route_station_ecx,route_weapon_eax};
    unsigned char ui[0x2000],getters[0x1000],umask[0x2000]={0},gmask[0x1000]={0}; unsigned i,j; FILE *f;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0x7a000,SEEK_SET) && fread(ui,1,sizeof ui,f)==sizeof ui);
    check(!fseek(f,0xb6000,SEEK_SET) && fread(getters,1,sizeof getters,f)==sizeof getters); fclose(f);
    memcpy(gun_radar_ui_memory,ui,sizeof ui); memcpy(gun_radar_getter_memory,getters,sizeof getters);
    gun_radar_getter_memory[0xc00]^=1; check(!install_radar_probe()); check(gun_radar_ui_memory[0x83d]==ui[0x83d]);
    memcpy(gun_radar_getter_memory,getters,sizeof getters); check(install_radar_probe());
    for(i=0;i<7;i++) {
        int is_ui=addresses[i]<0x480000; unsigned pos=addresses[i]-(is_ui?0x47a000:0x4b6000); int32_t rel;
        unsigned char *mem=is_ui?gun_radar_ui_memory:gun_radar_getter_memory,*mask=is_ui?umask:gmask;
        check(mem[pos]==0xe8); memcpy(&rel,mem+pos+1,4);
        check((uintptr_t)(addresses[i]+5+rel)==(uintptr_t)routes[i]);
        if(lengths[i]==6) check(mem[pos+5]==0x90);
        for(j=0;j<lengths[i];j++) mask[pos+j]=1;
    }
    for(i=0;i<sizeof ui;i++) if(!umask[i]) check(ui[i]==gun_radar_ui_memory[i]);
    for(i=0;i<sizeof getters;i++) if(!gmask[i]) check(getters[i]==gun_radar_getter_memory[i]);
    puts("Radar routing installation validated against baseline"); return 0;
}
