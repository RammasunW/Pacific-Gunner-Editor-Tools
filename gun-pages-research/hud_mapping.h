#ifndef GUN_HUD_MAPPING_H
#define GUN_HUD_MAPPING_H
#include "gun_pages.h"

/* Positions shown in the ten existing HUD controls stay 0..9. The returned
 * logical index identifies the station represented by the displayed control. */
int gun_hud_logical_index(const struct gun_pages *pages, int visible_slot);
int gun_hud_display_selected(const struct gun_pages *pages, int visible_slot);
int gun_hud_select_key(struct gun_pages *pages, char digit);

#endif
