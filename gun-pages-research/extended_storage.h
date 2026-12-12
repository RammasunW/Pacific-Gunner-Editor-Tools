#ifndef GUN_EXTENDED_STORAGE_H
#define GUN_EXTENDED_STORAGE_H

#include <stddef.h>
#include <stdint.h>

#define GUN_LEGACY_COUNT 10
#define GUN_EXTENDED_COUNT 20
#define GUN_STATION_SIZE 0x11c
#define GUN_WEAPON_SIZE 0x117c

/* These callbacks must construct/destroy the actual engine objects.  They are
 * injected by a future integration layer; no engine addresses are assumed. */
struct gun_lifecycle {
    int (*station_init)(void *object, void *context);
    void (*station_destroy)(void *object, void *context);
    int (*weapon_init)(void *object, void *context);
    void (*weapon_destroy)(void *object, void *context);
    void *context;
};

/* Original 32-bit records are four-byte aligned.  Their sizes are multiples
 * of four but not eight, so eight-byte union alignment would insert padding
 * and break the original indexed addressing. */
union station_slot { uint32_t alignment; unsigned char bytes[GUN_STATION_SIZE]; };
union weapon_slot { uint32_t alignment; unsigned char bytes[GUN_WEAPON_SIZE]; };
struct extended_gun_storage {
    union station_slot stations[GUN_LEGACY_COUNT];
    union weapon_slot weapons[GUN_LEGACY_COUNT];
    unsigned constructed;
    struct gun_lifecycle lifecycle;
};

/* Zero-initialize storage once before its first use. */
int gun_storage_init(struct extended_gun_storage *storage, const struct gun_lifecycle *ops);
void gun_storage_destroy(struct extended_gun_storage *storage);
void *gun_storage_station(struct extended_gun_storage *storage, void *game, int id);
void *gun_storage_weapon(struct extended_gun_storage *storage, void *player, int id);

#endif
