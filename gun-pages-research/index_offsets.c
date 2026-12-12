#include "index_offsets.h"

int gun_station_index_offset(struct extended_gun_storage *storage, void *game,
                             int id, uint32_t *offset) {
    void *record;
    if (!game || !offset || !(record=gun_storage_station(storage,game,id))) return 0;
    *offset=(uint32_t)((uintptr_t)record-(uintptr_t)game-0x2c878u);
    return 1;
}

int gun_weapon_index_offset(struct extended_gun_storage *storage, void *player,
                            int id, uint32_t *offset) {
    void *record;
    if (!player || !offset || !(record=gun_storage_weapon(storage,player,id))) return 0;
    *offset=(uint32_t)((uintptr_t)record-(uintptr_t)player-0x450u);
    return 1;
}
