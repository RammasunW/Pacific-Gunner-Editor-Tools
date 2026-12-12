#include "extended_station_ops.h"
struct extended_gun_storage *allocator_routes_storage(void);
static struct extended_gun_storage *records(void) {
    static struct extended_gun_storage fallback;
    struct extended_gun_storage *bound=allocator_routes_storage();
    return bound ? bound : &fallback;
}
/* Match the original injected ship helpers' cdecl signatures. */
void ship_station_init_yaw(void *game,int slot,float yaw) { (void)gun_station_init_yaw(records(),game,slot,yaw); }
void ship_station_health(void *game,int slot,float health) { (void)gun_station_set_health(records(),game,slot,health); }
void ship_station_apply_yaw(void *game,int slot,float yaw) { (void)gun_station_apply_yaw(records(),game,slot,yaw); }
void ship_station_transform(void *game,int slot,const float *matrix) { (void)gun_station_sync_transform(records(),game,slot,matrix); }
