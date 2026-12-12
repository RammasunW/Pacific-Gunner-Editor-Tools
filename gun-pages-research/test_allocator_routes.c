#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "index_offsets.h"

void allocator_routes_bind(struct extended_gun_storage *);
uint32_t test_station_ecx(int),test_station_edx(int),test_weapon_eax(int),test_weapon_edx(int);
uint32_t test_station_edi(int),test_station_eax(int);
uint32_t test_station_ebx_to_eax(int);
uint32_t test_hud_station_ecx(int),test_hud_station_edi(int);
uint32_t test_weapon_ecx(int),test_weapon_esi(int);
extern unsigned gun_hud_page;
unsigned char *gun_routes_test_game;
static int init(void *p,void *c) { (void)p;(void)c;return 1; }
static void done(void *p,void *c) { (void)p;(void)c; }
static void check(int ok,const char *message) { if(!ok){fprintf(stderr,"FAIL %s\n",message);exit(1);} }
int main(void) {
    static struct extended_gun_storage storage;
    static unsigned char game[0x2d400],player[0xb400];
    struct gun_lifecycle ops={init,done,init,done,0};
    int i;
    gun_routes_test_game=game; *(void **)(game+0x1c8)=player;
    allocator_routes_bind(NULL);
    check(test_station_ecx(9)==9*GUN_STATION_SIZE && test_weapon_edx(9)==9*GUN_WEAPON_SIZE,"legacy routes before binding");
    check(gun_storage_init(&storage,&ops),"construct"); allocator_routes_bind(&storage);
    for(i=0;i<20;i++) {
        uint32_t s,w;
        check(gun_station_index_offset(&storage,game,i,&s),"station offset");
        check(gun_weapon_index_offset(&storage,player,i,&w),"weapon offset");
        check(test_station_ecx(i)==s && test_station_edx(i)==s,"station register routes");
        check(test_station_edi(i)==s && test_station_eax(i)==s && test_station_ebx_to_eax(i)==s,"additional station register routes");
        check(test_weapon_eax(i)==w && test_weapon_edx(i)==w,"weapon register routes");
        check(test_weapon_ecx(i)==w && test_weapon_esi(i)==w,"ammo weapon register routes");
    }
    for(i=0;i<10;i++) {
        uint32_t offset;
        gun_hud_page=0;
        check(gun_station_index_offset(&storage,game,i,&offset),"first-page offset");
        check(test_hud_station_ecx(i)==offset && test_hud_station_edi(i)==offset,"HUD first page");
        gun_hud_page=1;
        check(gun_station_index_offset(&storage,game,i+10,&offset),"second-page offset");
        check(test_hud_station_ecx(i)==offset && test_hud_station_edi(i)==offset,"HUD second page");
    }
    gun_hud_page=2;
    check(test_hud_station_ecx(0)==0xffffffffu,"reject invalid page");
    gun_storage_destroy(&storage);
    puts("allocator register routing checks passed (isolated harness)");
    return 0;
}
