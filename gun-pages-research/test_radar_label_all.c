#include "../gun-variation-patch/station_registry.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
unsigned gun_hud_page; unsigned char *gun_radar_label_test_game;
static void *owners[20]; static int calls;
int radar_all_is_installed(void) { return 1; }
float gun_radar_positions[60];
void **gun_ship_owners(void) { return owners; }
void station_spread_radar(const struct station_registry *r,int slot,int selected,float *x,float *y,const float *positions) {
    int i;
    if(slot!=17 || selected!=11 || positions!=gun_radar_positions || !x || !y) exit(1);
    for(i=0;i<20;i++) if(r->owners[i]!=owners[i]) exit(1);
    calls++;
}
void gun_radar_label_override(int,float *,float *,const void *);
int main(void) {
    static unsigned char game[0x200],player[0xb400],hud[0x400]; float x=0,y=0; int i;
    gun_radar_label_test_game=game; *(void **)(game+0x1c8)=player; *(int *)(player+0xb328)=11;
    for(i=0;i<20;i++) owners[i]=(void *)(uintptr_t)(i+1);
    gun_hud_page=0; gun_radar_label_override(17,&x,&y,hud);
    gun_hud_page=1; gun_radar_label_override(17,&x,&y,hud);
    if(calls!=2) return 1;
    puts("Radar labels include owners from both pages"); return 0;
}
