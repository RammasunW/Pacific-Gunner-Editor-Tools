#include "index_offsets.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static int init(void *p, void *c) { (void)p;(void)c;return 1; }
static void destroy(void *p, void *c) { (void)p;(void)c; }
int main(void) {
    static struct extended_gun_storage s;
    static unsigned char game[0x2d390],player[0xb328];
    struct gun_lifecycle ops={init,destroy,init,destroy,0};
    uint32_t station,weapon; int i;
    assert(gun_storage_init(&s,&ops));
    for(i=0;i<GUN_EXTENDED_COUNT;i++) {
        uintptr_t sta=(uintptr_t)gun_storage_station(&s,game,i);
        uintptr_t weap=(uintptr_t)gun_storage_weapon(&s,player,i);
        assert(gun_station_index_offset(&s,game,i,&station));
        assert(gun_weapon_index_offset(&s,player,i,&weapon));
        /* Mirror the x86 effective-address addition, including wraparound. */
        assert((uint32_t)((uintptr_t)game+0x2c878u+station)==(uint32_t)sta);
        assert((uint32_t)((uintptr_t)player+0x450u+weapon)==(uint32_t)weap);
        assert((uint32_t)((uintptr_t)game+0x2c8f8u+station)==(uint32_t)(sta+0x80));
        if(i<10) { assert(station==(uint32_t)(i*GUN_STATION_SIZE)); assert(weapon==(uint32_t)(i*GUN_WEAPON_SIZE)); }
    }
    assert(!gun_station_index_offset(&s,game,20,&station));
    assert(!gun_weapon_index_offset(&s,player,-1,&weapon));
    assert(!gun_station_index_offset(&s,0,10,&station));
    gun_storage_destroy(&s);
    assert(!gun_station_index_offset(&s,game,10,&station));
    puts("extended indexed-address checks passed");
    return 0;
}
