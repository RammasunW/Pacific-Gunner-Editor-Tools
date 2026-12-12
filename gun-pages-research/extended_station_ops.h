#ifndef EXTENDED_STATION_OPS_H
#define EXTENDED_STATION_OPS_H
#include "extended_storage.h"

/* Return zero when the requested logical station is unavailable. */
int gun_station_set_health(struct extended_gun_storage *,void *,int,float);
int gun_station_init_yaw(struct extended_gun_storage *,void *,int,float);
int gun_station_apply_yaw(struct extended_gun_storage *,void *,int,float);
int gun_station_sync_transform(struct extended_gun_storage *,void *,int,const float *);
int gun_station_set_plane_offset(struct extended_gun_storage *,void *,int);
#endif
