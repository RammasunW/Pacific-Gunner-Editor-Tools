#include "storage_session.h"
void allocator_routes_bind(struct extended_gun_storage *);
int gun_storage_session_begin(struct gun_storage_session *s,void *game,void *player,const struct gun_lifecycle *ops) {
    unsigned i;
    if(!s || !game || !player || !ops) return 0;
    if(s->game || s->player || s->records.constructed) return 0;
    if(!gun_storage_init(&s->records,ops)) return 0;
    /* The engine's player startup assigns each embedded weapon its logical
     * index and clears its ammo/active state after construction. The ten
     * separately constructed records need that same initialization. */
    for(i=0;i<GUN_LEGACY_COUNT;i++) {
        unsigned char *weapon=s->records.weapons[i].bytes;
        unsigned char *station=s->records.stations[i].bytes;
        *(int *)(weapon+0x1178)=(int)i+GUN_LEGACY_COUNT;
        *(int *)(weapon+0x1170)=0; weapon[0x1174]=0; station[0x84]=0;
    }
    s->game=game; s->player=player;
    allocator_routes_bind(&s->records);
    return 1;
}
void gun_storage_session_end(struct gun_storage_session *s) {
    if(!s || !s->game || !s->player) return;
    allocator_routes_bind(0);
    gun_storage_destroy(&s->records);
    s->game=0; s->player=0;
}
