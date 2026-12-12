#include "storage_session.h"
#include <stdio.h>
#include <stdlib.h>
static struct extended_gun_storage *bound;
static int constructed,destroyed,fail_after=-1;
void allocator_routes_bind(struct extended_gun_storage *s) { bound=s; }
static int init(void *p,void *c) { (void)p;(void)c; if(constructed==fail_after) return 0; constructed++; return 1; }
static void done(void *p,void *c) { (void)p;(void)c; destroyed++; }
static void check(int ok) { if(!ok) { fputs("Storage session failed\n",stderr); exit(1); } }
int main(void) {
    static struct gun_storage_session s; struct gun_lifecycle ops={init,done,init,done,0};
    void *game=(void *)0x1000,*player=(void *)0x2000;
    fail_after=3; check(!gun_storage_session_begin(&s,game,player,&ops));
    check(!bound && constructed==destroyed && !s.records.constructed);
    fail_after=-1; constructed=destroyed=0;
    check(gun_storage_session_begin(&s,game,player,&ops)); check(bound==&s.records && constructed==20);
    { int i; for(i=0;i<10;i++) check(*(int *)(s.records.weapons[i].bytes+0x1178)==i+10); }
    check(!gun_storage_session_begin(&s,game,player,&ops));
    gun_storage_session_end(&s); check(!bound && destroyed==20);
    gun_storage_session_end(&s); check(destroyed==20);
    check(gun_storage_session_begin(&s,game,player,&ops));
    gun_storage_session_end(&s); check(constructed==40 && destroyed==40);
    puts("Storage session binding, rollback and repeat-level checks passed"); return 0;
}
