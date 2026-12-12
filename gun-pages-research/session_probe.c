#include "storage_session.h"
#include "engine_lifecycle.h"
#include <stdint.h>
#include <stdio.h>
#ifdef GUN_TWENTY_EXPERIMENT
void gun_twenty_enable_when_ready(void);
#endif

/* Diagnostic only: lifecycle is real, but all game limits remain ten. */
static struct gun_storage_session session;
static int cleanup_pending;
static void log_line(const char *s) {
#ifdef GUN_SESSION_RUNTIME_TEST
    (void)s;
#else
    FILE *f=fopen("gun-session-probe.log","a");
    if(f) { fprintf(f,"%s\n",s); fclose(f); }
#endif
}
void gun_session_before_spawn(void *player) {
#ifdef GUN_SESSION_RUNTIME_TEST
    extern unsigned char *gun_session_test_game;
    unsigned char *game=gun_session_test_game;
#else
    unsigned char *game=*(unsigned char **)(uintptr_t)0x699bc4;
#endif
    struct gun_lifecycle ops;
    /* Some level exits clear events without invoking player clear. Once the
     * next spawn starts, the prior level's cleanup is over; end that session
     * before any new record is allocated, even if addresses were reused. */
    if(session.game && cleanup_pending) {
        gun_storage_session_end(&session); cleanup_pending=0;
        log_line("Unbound and destroyed prior-level records before the next gun spawn.");
    }
    if(session.game) {
        if(session.game!=game || session.player!=player) log_line("ERROR: game/player changed without a session reset");
        return;
    }
    if(!game || !player || *(void **)(game+0x1c8)!=player) {
        log_line("ERROR: unexpected game or player before gun allocation"); return;
    }
    ops=gun_engine_lifecycle();
    if(gun_storage_session_begin(&session,game,player,&ops)) {
        log_line("Constructed and bound 10 extra station and weapon records.");
#ifdef GUN_TWENTY_EXPERIMENT
        gun_twenty_enable_when_ready();
#endif
    }
    else log_line("ERROR: extra-record construction or binding failed");
}
void gun_session_before_player_update(void *player) {
    /* The 20-slot player-update loop can execute before the first gun event.
     * Construct only when no session exists; pending old sessions are reset
     * at the next spawn or after the native player-clear routine. */
    if(!session.game) {
        log_line("Player update requested records before the first gun spawn.");
        gun_session_before_spawn(player);
    }
}
void gun_session_before_events_clear(void) {
    if(session.game) { cleanup_pending=1; log_line("Event cleanup started; extra station and weapon records remain bound."); }
}
void gun_session_after_events_clear(void) {
    unsigned i;
    if(!session.game || !cleanup_pending) return;
    /* Keep objects constructed for any subsequent native clear, but stop old
     * level guns appearing active while waiting for the next session. These
     * are the same active, health and ammo fields cleared by 0x4a5490. */
    for(i=0;i<session.records.constructed;i++) {
        unsigned char *station=session.records.stations[i].bytes;
        unsigned char *weapon=session.records.weapons[i].bytes;
        station[0x84]=0; *(float *)(station+0x80)=0;
        weapon[0x1174]=0; *(int *)(weapon+0x1170)=0;
    }
    log_line("Extra gun activity, health and ammo cleared after event cleanup.");
}
void gun_session_after_player_clear(void) {
    if(!session.game) return;
    gun_storage_session_end(&session);
    cleanup_pending=0;
    log_line("Unbound and destroyed extra station and weapon records after player gun cleanup.");
}
