#include "../gun-variation-patch/station_registry.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
unsigned gun_hud_page;
unsigned char *gun_radar_label_test_game;
static void *owners[20]; static const float *expected_positions; static int expected_selected,calls;
void **gun_ship_owners(void) { return owners; }
void station_spread_radar(const struct station_registry *r,int slot,int selected,float *x,float *y,const float *positions) {
    int i;
    if(slot!=3 || selected!=expected_selected || positions!=expected_positions || !x || !y) exit(1);
    for(i=0;i<10;i++) if(r->owners[i]!=owners[gun_hud_page*10+i]) exit(1);
    calls++;
}
void gun_radar_label_override(int,float *,float *,const void *);
int main(void) {
    static unsigned char game[0x200],player[0xb400],hud[0x400]; float x=0,y=0; int i;
    gun_radar_label_test_game=game; *(void **)(game+0x1c8)=player;
    for(i=0;i<20;i++) owners[i]=(void *)(uintptr_t)(i+1);
    expected_positions=(float *)(hud+0x28c);
    gun_hud_page=0; *(int *)(player+0xb328)=3; expected_selected=3;
    gun_radar_label_override(3,&x,&y,hud);
    gun_hud_page=1; *(int *)(player+0xb328)=13; expected_selected=3;
    gun_radar_label_override(3,&x,&y,hud);
    *(int *)(player+0xb328)=3; expected_selected=-1;
    gun_radar_label_override(3,&x,&y,hud);
    gun_radar_label_override(10,&x,&y,hud);
    if(calls!=3) return 1;
    puts("Radar labels use visible-page owners and selection"); return 0;
}
