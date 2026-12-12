#include "index_offsets.h"

static struct extended_gun_storage *bound_storage;

void allocator_probe_bind(struct extended_gun_storage *storage) {
    bound_storage=storage;
}

/* This is used only by a standalone harness. It must not be installed in the
 * game until the allocator's other accesses and its 10-slot limit are routed. */
uint32_t allocator_probe_station_offset(void *game, int id) {
    uint32_t result;
    if (!gun_station_index_offset(bound_storage,game,id,&result)) return 0xffffffffu;
    return result;
}
