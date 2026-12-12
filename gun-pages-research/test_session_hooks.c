#include <stdio.h>
static void *seen;
static int reset_seen;
static int clear_order;
void gun_session_before_spawn(void *p) { seen=p; }
void gun_session_before_player_update(void *p) { seen=p; }
void gun_session_before_events_clear(void) { reset_seen++; }
void gun_session_after_events_clear(void) { reset_seen+=100; }
void gun_session_after_player_clear(void) { clear_order=clear_order*10+2; }
int __attribute__((thiscall)) test_allocator_target(void *p,int value) { return (p==(void *)0x1234 ? 100 : -1000)+value; }
void test_reset_target(void) { reset_seen+=10; }
int __attribute__((thiscall)) test_player_clear_target(void *p) { clear_order=clear_order*10+1; return p==(void *)0x1234 ? 91 : -1; }
extern int __attribute__((thiscall)) gun_session_spawn_hook(void *,int);
extern void gun_session_reset_hook(void);
extern int __attribute__((thiscall)) gun_session_player_clear_hook(void *);
extern int __attribute__((thiscall)) gun_session_player_update_hook(void *);
int main(void) {
    int value=gun_session_spawn_hook((void *)0x1234,17);
    gun_session_reset_hook();
    if(value!=117 || seen!=(void *)0x1234 || reset_seen!=111 || gun_session_player_clear_hook((void *)0x1234)!=91 || clear_order!=12 || gun_session_player_update_hook((void *)0x4321)!=42 || seen!=(void *)0x4321) { fputs("Session hook handoff failed\n",stderr); return 1; }
    puts("Session hooks preserved receiver, arguments and reset chain"); return 0;
}
