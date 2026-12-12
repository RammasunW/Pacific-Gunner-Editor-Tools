#include "../gun-variation-patch/station_registry.h"
#include <stdint.h>
extern unsigned gun_hud_page;
void **gun_ship_owners(void);
#ifdef GUN_RADAR_ALL_20
#if STATION_MAX != 20
#error GUN_RADAR_ALL_20 requires a 20-position radar registry
#endif
extern float gun_radar_positions[20*3];
int radar_all_is_installed(void);
#endif

/* Positions in the HUD buffer are always the ten visible radar positions.
 * Build a matching view of ship owners instead of indexing beyond that
 * buffer when the second page is shown. */
void gun_radar_label_override(int slot,float *x,float *y,const void *hud) {
    struct station_registry page;
#ifdef GUN_RADAR_LABEL_TEST
    extern unsigned char *gun_radar_label_test_game;
    unsigned char *game=gun_radar_label_test_game;
#else
    unsigned char *game=*(unsigned char **)(uintptr_t)0x699bc4;
#endif
    unsigned char *player=game ? *(unsigned char **)(game+0x1c8) : 0;
    void **owners=gun_ship_owners(); int i,selected;
    if(!hud || !x || !y) return;
#ifdef GUN_RADAR_ALL_20
    if(!radar_all_is_installed() || slot<0 || slot>=20) return;
    for(i=0;i<20;i++) page.owners[i]=owners[i];
    selected=player ? *(int *)(player+0xb328) : -1;
    station_spread_radar(&page,slot,selected,x,y,gun_radar_positions);
#ifdef PG_D3D9_WRAPPER_TEST
    /* Spread labels can extend past the radar's logical viewport. */
    if (*x > .9975f) *x = .9975f;
    if (*y < .0125f) *y = .0125f;
#endif
#else
    if(gun_hud_page>1 || slot<0 || slot>=10) return;
    for(i=0;i<10;i++) page.owners[i]=owners[(int)gun_hud_page*10+i];
    selected=player ? *(int *)(player+0xb328) : -1;
    selected-=(int)gun_hud_page*10;
    if(selected<0 || selected>=10) selected=-1;
    station_spread_radar(&page,slot,selected,x,y,(const float *)((const unsigned char *)hud+0x28c));
#endif
}
