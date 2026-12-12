#include "hud_mapping.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    struct gun_pages pages; int owners[20],i;
    gun_pages_reset(&pages);
    for(i=0;i<20;i++) assert(gun_pages_allocate(&pages,&owners[i])==i);
    assert(gun_hud_logical_index(&pages,0)==0 && gun_hud_logical_index(&pages,9)==9);
    assert(gun_hud_select_key(&pages,'0')==9);
    assert(gun_hud_display_selected(&pages,9));
    assert(gun_pages_set_page(&pages,1));
    assert(gun_hud_logical_index(&pages,0)==10 && gun_hud_logical_index(&pages,9)==19);
    assert(!gun_hud_display_selected(&pages,9)); /* selected gun is on page 1 */
    assert(gun_hud_select_key(&pages,'0')==19);
    assert(gun_hud_display_selected(&pages,9));
    assert(gun_pages_release(&pages,10));
    assert(gun_hud_select_key(&pages,'1')==-1 && pages.selected==19);
    assert(gun_hud_select_key(&pages,'x')==-1 && pages.selected==19);
    assert(gun_hud_logical_index(&pages,10)==-1);
    puts("HUD page and selection mapping checks passed");
    return 0;
}
