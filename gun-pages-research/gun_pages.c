#include "gun_pages.h"

void gun_pages_reset(struct gun_pages *p) {
    int i;
    if (!p) return;
    for (i=0;i<GUN_PAGE_CAPACITY;i++) { p->entries[i].owner=0; p->entries[i].occupied=0; }
    p->page=0; p->selected=-1;
}

int gun_pages_allocate(struct gun_pages *p, void *owner) {
    int i;
    if (!p || !owner) return -1;
    for (i=0;i<GUN_PAGE_CAPACITY;i++) if (!p->entries[i].occupied) {
        p->entries[i].owner=owner; p->entries[i].occupied=1;
        return i;
    }
    return -1;
}

int gun_pages_release(struct gun_pages *p, int id) {
    if (!p || id<0 || id>=GUN_PAGE_CAPACITY || !p->entries[id].occupied) return 0;
    p->entries[id].owner=0; p->entries[id].occupied=0;
    if (p->selected==id) p->selected=-1;
    return 1;
}

int gun_pages_set_page(struct gun_pages *p, int page) {
    if (!p || page<0 || page>=GUN_PAGE_COUNT) return 0;
    p->page=page;
    return 1;
}

int gun_pages_visible_id(const struct gun_pages *p, int slot) {
    int id;
    if (!p || p->page<0 || p->page>=GUN_PAGE_COUNT || slot<0 || slot>=GUN_PAGE_SIZE) return -1;
    id=p->page*GUN_PAGE_SIZE+slot;
    return p->entries[id].occupied ? id : -1;
}

int gun_pages_select_visible(struct gun_pages *p, int slot) {
    int id=gun_pages_visible_id(p,slot);
    if (id<0) return -1;
    p->selected=id;
    return id;
}
