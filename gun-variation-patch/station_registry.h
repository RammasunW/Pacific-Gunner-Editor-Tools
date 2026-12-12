#ifndef STATION_REGISTRY_H
#define STATION_REGISTRY_H
#include <stddef.h>
#ifndef STATION_MAX
#define STATION_MAX 10
#endif
struct station_registry { void *owners[STATION_MAX]; };
void stations_reset(struct station_registry *r);
int stations_attach(struct station_registry *r, void *owner, int primary, int extra);
int stations_contains(const struct station_registry *r, const void *owner, int slot);
void stations_forget(struct station_registry *r, const void *owner);
void station_init_yaw(void *game, int slot, float ship_yaw);
void station_sync_health(void *game, int slot, float health);
void station_apply_yaw(void *game, int slot, float delta);
void station_sync_transform(void *game, int slot, const float *matrix);
void station_spread_radar(const struct station_registry *r, int slot, int selected, float *x, float *y, const float *positions);
#endif
