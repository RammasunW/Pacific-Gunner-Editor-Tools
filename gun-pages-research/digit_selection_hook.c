#include "digit_selection.h"
#include <stdint.h>
extern unsigned gun_hud_page;
struct extended_gun_storage *allocator_routes_storage(void);
#ifdef GUN_PAGE_CONTROL_PROBE
int gun_direct_selection(struct extended_gun_storage *,void *,const unsigned char digits[10]);
#endif

/* The empty fallback enables the original embedded slots before the extra
 * storage is constructed; slots 10–19 stay unavailable until it is bound. */
int gun_digit_hook_lookup(void *player) {
    static struct extended_gun_storage fallback;
    struct extended_gun_storage *s=allocator_routes_storage();
    const unsigned char *digits=(const unsigned char *)(uintptr_t)0x69b084;
#ifdef GUN_PAGE_CONTROL_PROBE
    return gun_direct_selection(s?s:&fallback,player,digits);
#else
    return gun_digit_selection(s?s:&fallback,player,gun_hud_page,digits);
#endif
}
