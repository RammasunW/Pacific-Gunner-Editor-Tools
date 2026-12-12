#include "station_registry.h"
void stations_reset(struct station_registry *r) {
    int i; for (i = 0; i < STATION_MAX; ++i) r->owners[i] = 0;
}
int stations_attach(struct station_registry *r, void *owner, int primary, int extra) {
    if (!r || !owner || primary < 0 || primary >= STATION_MAX || extra < 0 || extra >= STATION_MAX || primary == extra) return -1;
    if ((r->owners[primary] && r->owners[primary] != owner) || r->owners[extra]) return -1;
    r->owners[primary] = owner; r->owners[extra] = owner; return 0;
}
int stations_contains(const struct station_registry *r, const void *owner, int slot) {
    return r && owner && slot >= 0 && slot < STATION_MAX && r->owners[slot] == owner;
}
void stations_forget(struct station_registry *r, const void *owner) {
    int i; if (!r || !owner) return;
    for (i = 0; i < STATION_MAX; ++i) if (r->owners[i] == owner) r->owners[i] = 0;
}
