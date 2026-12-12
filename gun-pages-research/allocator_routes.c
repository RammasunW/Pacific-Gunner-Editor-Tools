#include "index_offsets.h"
#include <stdint.h>
#ifdef GUN_ALLOCATOR_PROBE
#include <windows.h>
volatile LONG gun_allocator_station_calls, gun_allocator_weapon_calls, gun_allocator_invalid_calls;
volatile LONG gun_allocator_extended_station_calls,gun_allocator_extended_weapon_calls;
#endif

/* These routes are not installed in a game build. The binding is set by the
 * test harness; a future integration must set and clear it at valid lifecycle
 * points before patching any call sites. */
static struct extended_gun_storage *bound;
unsigned gun_hud_page;
void allocator_routes_bind(struct extended_gun_storage *storage) { bound=storage; }
struct extended_gun_storage *allocator_routes_storage(void) { return bound; }

static unsigned char *get_game(void) {
#ifdef GUN_ROUTES_TEST
    extern unsigned char *gun_routes_test_game;
    return gun_routes_test_game;
#else
    return *(unsigned char **)(uintptr_t)0x699bc4;
#endif
}

uint32_t allocator_route_station(int id) {
    unsigned char *game=get_game();
    uint32_t offset;
#ifdef GUN_ALLOCATOR_PROBE
    InterlockedIncrement(&gun_allocator_station_calls);
#endif
    /* The existing ten records remain in place and do not depend on the
     * experimental storage having been constructed. */
    if(id>=0 && id<GUN_LEGACY_COUNT) return (uint32_t)id*GUN_STATION_SIZE;
#ifdef GUN_ALLOCATOR_PROBE
    if(id>=GUN_LEGACY_COUNT && id<GUN_EXTENDED_COUNT) InterlockedIncrement(&gun_allocator_extended_station_calls);
#endif
    if(game && gun_station_index_offset(bound,game,id,&offset)) return offset;
#ifdef GUN_ALLOCATOR_PROBE
    InterlockedIncrement(&gun_allocator_invalid_calls);
#endif
    return 0xffffffffu;
}

uint32_t allocator_route_weapon(int id) {
    unsigned char *game=get_game();
    void *player=game ? *(void **)(game+0x1c8) : 0;
    uint32_t offset;
#ifdef GUN_ALLOCATOR_PROBE
    InterlockedIncrement(&gun_allocator_weapon_calls);
#endif
    if(id>=0 && id<GUN_LEGACY_COUNT) return (uint32_t)id*GUN_WEAPON_SIZE;
#ifdef GUN_ALLOCATOR_PROBE
    if(id>=GUN_LEGACY_COUNT && id<GUN_EXTENDED_COUNT) InterlockedIncrement(&gun_allocator_extended_weapon_calls);
#endif
    if(player && gun_weapon_index_offset(bound,player,id,&offset)) return offset;
#ifdef GUN_ALLOCATOR_PROBE
    InterlockedIncrement(&gun_allocator_invalid_calls);
#endif
    return 0xffffffffu;
}

/* HUD sprites are indexed 0..9 on both pages. Only its data reads are
 * translated; the displayed sprites keep their original positions. */
uint32_t allocator_route_hud_station(int visible_slot) {
    if(gun_hud_page>1 || visible_slot<0 || visible_slot>=10) return 0xffffffffu;
    return allocator_route_station(visible_slot+(int)gun_hud_page*10);
}
