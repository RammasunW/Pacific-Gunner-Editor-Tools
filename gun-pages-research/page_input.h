#ifndef GUN_PAGE_INPUT_H
#define GUN_PAGE_INPUT_H
struct gun_page_input { unsigned held; int active; };
/* Ignore keys already held when gameplay or foreground focus resumes. */
unsigned gun_page_input_update(struct gun_page_input *,unsigned held,int active);
#endif
