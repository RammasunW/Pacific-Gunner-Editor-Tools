#include "gun_pages.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    struct gun_pages p; int owners[20],i;
    gun_pages_reset(&p);
    assert(p.page==0 && p.selected==-1);
    for (i=0;i<20;i++) assert(gun_pages_allocate(&p,&owners[i])==i);
    assert(gun_pages_allocate(&p,&owners[0])==-1);
    assert(gun_pages_select_visible(&p,0)==0);
    assert(gun_pages_set_page(&p,1));
    assert(p.selected==0); /* Browsing a page does not switch guns. */
    assert(gun_pages_select_visible(&p,1)==11);
    assert(gun_pages_release(&p,11));
    assert(p.selected==-1 && gun_pages_visible_id(&p,1)==-1);
    assert(gun_pages_allocate(&p,&owners[0])==11); /* multiple guns per owner */
    assert(p.entries[0].owner==&owners[0] && p.entries[11].owner==&owners[0]);
    assert(!gun_pages_set_page(&p,2) && p.page==1);
    assert(gun_pages_select_visible(&p,10)==-1);
    puts("gun page registry checks passed");
    return 0;
}
