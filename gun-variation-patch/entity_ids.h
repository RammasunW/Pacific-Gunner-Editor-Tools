#ifndef ENTITY_IDS_H
#define ENTITY_IDS_H

#include <stddef.h>

/* Standalone prototype. Names and limits are provisional. */
#define ENTITY_IDS_MAX 256
#define ENTITY_ID_NAME_MAX 63

enum entity_id_state {
    ENTITY_ID_UNKNOWN,
    ENTITY_ID_NOT_SPAWNED,
    ENTITY_ID_ALIVE,
    ENTITY_ID_DESTROYED,
    ENTITY_ID_REMOVED
};

struct entity_id_entry {
    char name[ENTITY_ID_NAME_MAX + 1];
    size_t event_ordinal;
    const void *object;
    enum entity_id_state state;
};

struct entity_ids {
    struct entity_id_entry entries[ENTITY_IDS_MAX];
    size_t count;
};

void entity_ids_reset(struct entity_ids *ids);
/* 0 = success, -1 = invalid name/argument, -2 = duplicate ID or event,
 * -3 = capacity exhausted. Names are case-sensitive ASCII identifiers. */
int entity_ids_declare(struct entity_ids *ids, size_t event_ordinal, const char *name);
/* Bind only the object created by the matching spawn event; no silent reuse. */
int entity_ids_bind(struct entity_ids *ids, size_t event_ordinal, const void *object);
int entity_ids_destroy(struct entity_ids *ids, const void *object);
int entity_ids_remove(struct entity_ids *ids, const void *object);
enum entity_id_state entity_ids_query(const struct entity_ids *ids, const char *name);

#endif
