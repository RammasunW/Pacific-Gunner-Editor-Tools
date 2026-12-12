#include "storage_session.h"
#include "engine_lifecycle.h"
#include <stdio.h>
#include <stdlib.h>
unsigned char *gun_session_test_game;
static struct extended_gun_storage *bound;
static int constructs,destructs;
void allocator_routes_bind(struct extended_gun_storage *s) { bound=s; }
static int init(void *p,void *c) { (void)p;(void)c; constructs++; return 1; }
static void done(void *p,void *c) { (void)p;(void)c; destructs++; }
struct gun_lifecycle gun_engine_lifecycle(void) { struct gun_lifecycle ops={init,done,init,done,0}; return ops; }
void gun_session_before_spawn(void *),gun_session_before_events_clear(void),gun_session_after_player_clear(void);
void gun_session_before_player_update(void *);
void gun_session_after_events_clear(void);
static void check(int ok) { if(!ok) { fputs("Session transition handling failed\n",stderr); exit(1); } }
int main(void) {
    static unsigned char game[0x200],player[16]; gun_session_test_game=game; *(void **)(game+0x1c8)=player;
    gun_session_before_player_update(player); check(bound && constructs==20 && destructs==0);
    gun_session_before_spawn(player); check(constructs==20 && destructs==0);
    bound->stations[0].bytes[0x84]=1; *(float *)(bound->stations[0].bytes+0x80)=99;
    bound->weapons[0].bytes[0x1174]=1; *(int *)(bound->weapons[0].bytes+0x1170)=100;
    gun_session_before_events_clear(); check(bound && destructs==0);
    gun_session_after_events_clear();
    check(!bound->stations[0].bytes[0x84] && *(float *)(bound->stations[0].bytes+0x80)==0);
    check(!bound->weapons[0].bytes[0x1174] && *(int *)(bound->weapons[0].bytes+0x1170)==0);
    gun_session_before_player_update(player); check(bound && constructs==20 && destructs==0);
    gun_session_before_spawn(player); check(bound && constructs==40 && destructs==20);
    gun_session_before_events_clear(); check(bound && destructs==20);
    gun_session_after_player_clear(); check(!bound && constructs==destructs);
    gun_session_before_spawn(player); check(bound && constructs==60 && destructs==40);
    gun_session_after_player_clear(); check(!bound && constructs==destructs);
    puts("Session transitions handle clear and skipped-clear level changes"); return 0;
}
