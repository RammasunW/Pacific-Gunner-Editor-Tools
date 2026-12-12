#include "extended_storage.h"
#include <assert.h>
#include <stdio.h>

struct counters { int stations, weapons, fail_weapon; };
static int station_init(void *object, void *v) {
    struct counters *c=v; ++c->stations; *(unsigned char *)object=0x43; return 1;
}
static void station_destroy(void *object, void *v) {
    struct counters *c=v; assert(*(unsigned char *)object==0x43); --c->stations;
}
static int weapon_init(void *object, void *v) {
    struct counters *c=v;
    if (c->weapons==c->fail_weapon) return 0;
    ++c->weapons; *(unsigned char *)object=0x57; return 1;
}
static void weapon_destroy(void *object, void *v) {
    struct counters *c=v; assert(*(unsigned char *)object==0x57); --c->weapons;
}

int main(void) {
    struct extended_gun_storage s={0}; struct counters c={0,0,3};
    struct gun_lifecycle ops={station_init,station_destroy,weapon_init,weapon_destroy,&c};
    unsigned char game[0x2d390]={0}, player[0xb328]={0};
    assert(sizeof(union station_slot)==GUN_STATION_SIZE);
    assert(sizeof(union weapon_slot)==GUN_WEAPON_SIZE);
    assert(!gun_storage_init(&s,&ops));
    assert(c.stations==0 && c.weapons==0 && s.constructed==0);
    c.fail_weapon=-1;
    assert(gun_storage_init(&s,&ops));
    assert(!gun_storage_init(&s,&ops));
    assert(c.stations==10 && c.weapons==10);
    assert(gun_storage_station(&s,game,9)==game+0x2c878+9*GUN_STATION_SIZE);
    assert(gun_storage_weapon(&s,player,9)==player+0x450+9*GUN_WEAPON_SIZE);
    assert(gun_storage_station(&s,game,10)==s.stations[0].bytes);
    assert(gun_storage_weapon(&s,player,19)==s.weapons[9].bytes);
    assert(!gun_storage_weapon(&s,player,20) && !gun_storage_station(&s,game,-1));
    gun_storage_destroy(&s); gun_storage_destroy(&s);
    assert(c.stations==0 && c.weapons==0);
    assert(!gun_storage_station(&s,game,10));
    s.stations[4].bytes[0x84]=1; s.weapons[4].bytes[0x1174]=1;
    assert(gun_storage_init(&s,&ops));
    assert(s.stations[4].bytes[0x84]==0 && s.weapons[4].bytes[0x1174]==0);
    gun_storage_destroy(&s);
    puts("extended storage lifecycle checks passed");
    return 0;
}
