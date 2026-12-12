#include "extended_station_ops.h"
#include <stddef.h>
void **gun_plane_owners(void);
struct extended_gun_storage *allocator_routes_storage(void);

/* Matches the original aircraft transform helper for all registered owners. */
void plane_station_transform(void *owner,void *game) {
    static struct extended_gun_storage fallback;
    struct extended_gun_storage *s=allocator_routes_storage();
    void **owners=gun_plane_owners(); int i;
    if(!owner || !game) return;
    if(!s) s=&fallback;
    for(i=0;i<GUN_EXTENDED_COUNT;i++) if(owners[i]==owner) {
        gun_station_set_plane_offset(s,game,i);
        gun_station_sync_transform(s,game,i,(const float *)((const unsigned char *)owner+0xc4));
    }
}
