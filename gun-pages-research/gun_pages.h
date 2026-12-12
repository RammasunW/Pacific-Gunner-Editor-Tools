#ifndef GUN_PAGES_H
#define GUN_PAGES_H

/* Logical station IDs are stable while a station is alive.  This module
 * deliberately does not copy engine objects or patch game memory. */
#define GUN_PAGE_SIZE 10
#define GUN_PAGE_COUNT 2
#define GUN_PAGE_CAPACITY (GUN_PAGE_SIZE * GUN_PAGE_COUNT)

struct gun_page_entry { void *owner; unsigned char occupied; };
struct gun_pages {
    struct gun_page_entry entries[GUN_PAGE_CAPACITY];
    int page;
    int selected;
};

void gun_pages_reset(struct gun_pages *pages);
int gun_pages_allocate(struct gun_pages *pages, void *owner);
int gun_pages_release(struct gun_pages *pages, int id);
int gun_pages_set_page(struct gun_pages *pages, int page);
int gun_pages_select_visible(struct gun_pages *pages, int slot);
int gun_pages_visible_id(const struct gun_pages *pages, int slot);

#endif
