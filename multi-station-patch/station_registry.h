#ifndef STATION_REGISTRY_H
#define STATION_REGISTRY_H
#include <stddef.h>
#define STATION_MAX 10
struct station_registry { void *owners[STATION_MAX]; };
void stations_reset(struct station_registry *r);
int stations_attach(struct station_registry *r, void *owner, int primary, int extra);
int stations_contains(const struct station_registry *r, const void *owner, int slot);
void stations_forget(struct station_registry *r, const void *owner);
#endif
