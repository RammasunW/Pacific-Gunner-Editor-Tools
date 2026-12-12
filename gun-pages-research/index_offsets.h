#ifndef GUN_INDEX_OFFSETS_H
#define GUN_INDEX_OFFSETS_H
#include "extended_storage.h"
#include <stdint.h>

/* Compute the 32-bit indexed offset used with the original instruction's
 * base+field displacement.  This is arithmetic only: callers still must
 * verify that each original instruction actually references these arrays. */
int gun_station_index_offset(struct extended_gun_storage *storage, void *game,
                             int id, uint32_t *offset);
int gun_weapon_index_offset(struct extended_gun_storage *storage, void *player,
                            int id, uint32_t *offset);
#endif
