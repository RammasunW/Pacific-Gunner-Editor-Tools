#include "hud_mapping.h"

int gun_hud_logical_index(const struct gun_pages *pages, int visible_slot) {
    if (!pages || pages->page<0 || pages->page>=GUN_PAGE_COUNT ||
        visible_slot<0 || visible_slot>=GUN_PAGE_SIZE) return -1;
    return pages->page*GUN_PAGE_SIZE+visible_slot;
}

int gun_hud_display_selected(const struct gun_pages *pages, int visible_slot) {
    int id=gun_hud_logical_index(pages,visible_slot);
    return id>=0 && pages->entries[id].occupied && pages->selected==id;
}

int gun_hud_select_key(struct gun_pages *pages, char digit) {
    int slot;
    if (digit>='1' && digit<='9') slot=digit-'1';
    else if (digit=='0') slot=9;
    else return -1;
    return gun_pages_select_visible(pages,slot);
}
