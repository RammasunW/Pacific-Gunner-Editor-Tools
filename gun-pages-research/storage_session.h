#ifndef GUN_STORAGE_SESSION_H
#define GUN_STORAGE_SESSION_H
#include "extended_storage.h"

/* The caller must end a session at level teardown, even when the engine
 * reuses the same game/player addresses for the next level. */
struct gun_storage_session {
    struct extended_gun_storage records;
    void *game,*player;
};
int gun_storage_session_begin(struct gun_storage_session *,void *game,void *player,const struct gun_lifecycle *);
void gun_storage_session_end(struct gun_storage_session *);
#endif
