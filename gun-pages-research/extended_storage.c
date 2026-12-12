#include "extended_storage.h"
#include <string.h>

int gun_storage_init(struct extended_gun_storage *s, const struct gun_lifecycle *ops) {
    unsigned i;
    if (!s || !ops || !ops->station_init || !ops->station_destroy ||
        !ops->weapon_init || !ops->weapon_destroy || s->constructed) return 0;
    /* Native constructors originally receive zero-initialized storage in this
     * integration. Reused records must start with the same bytes after their
     * prior destructors have run, including fields a constructor may omit. */
    memset(s->stations,0,sizeof s->stations);
    memset(s->weapons,0,sizeof s->weapons);
    s->lifecycle=*ops;
    for (i=0;i<GUN_LEGACY_COUNT;i++) {
        if (!ops->station_init(s->stations[i].bytes,ops->context)) goto fail;
        if (!ops->weapon_init(s->weapons[i].bytes,ops->context)) {
            ops->station_destroy(s->stations[i].bytes,ops->context);
            goto fail;
        }
        s->constructed++;
    }
    return 1;
fail:
    gun_storage_destroy(s);
    return 0;
}

void gun_storage_destroy(struct extended_gun_storage *s) {
    if (!s) return;
    while (s->constructed) {
        unsigned i=--s->constructed;
        s->lifecycle.weapon_destroy(s->weapons[i].bytes,s->lifecycle.context);
        s->lifecycle.station_destroy(s->stations[i].bytes,s->lifecycle.context);
    }
}

void *gun_storage_station(struct extended_gun_storage *s, void *game, int id) {
    if (!s || id<0 || id>=GUN_EXTENDED_COUNT) return 0;
    if (id<GUN_LEGACY_COUNT) return game ? (unsigned char *)game+0x2c878+id*GUN_STATION_SIZE : 0;
    id-=GUN_LEGACY_COUNT;
    return (unsigned)id<s->constructed ? s->stations[id].bytes : 0;
}

void *gun_storage_weapon(struct extended_gun_storage *s, void *player, int id) {
    if (!s || id<0 || id>=GUN_EXTENDED_COUNT) return 0;
    if (id<GUN_LEGACY_COUNT) return player ? (unsigned char *)player+0x450+id*GUN_WEAPON_SIZE : 0;
    id-=GUN_LEGACY_COUNT;
    return (unsigned)id<s->constructed ? s->weapons[id].bytes : 0;
}
