#include "entity_ids.h"

static int same_name(const char *a, const char *b) {
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

static int name_valid(const char *name) {
    size_t i;
    if (!name || !((*name >= 'A' && *name <= 'Z') ||
                   (*name >= 'a' && *name <= 'z') || *name == '_')) return 0;
    for (i = 0; name[i]; ++i) {
        char c = name[i];
        if (i >= ENTITY_ID_NAME_MAX || !((c >= 'A' && c <= 'Z') ||
            (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return 0;
    }
    return i > 0;
}

void entity_ids_reset(struct entity_ids *ids) {
    size_t i;
    volatile unsigned char *bytes = (volatile unsigned char *)ids;
    if (!ids) return;
    for (i = 0; i < sizeof(*ids); ++i) bytes[i] = 0;
}

int entity_ids_declare(struct entity_ids *ids, size_t event_ordinal, const char *name) {
    size_t i;
    struct entity_id_entry *entry;
    if (!ids || !name_valid(name)) return -1;
    for (i = 0; i < ids->count; ++i)
        if (same_name(ids->entries[i].name, name) || ids->entries[i].event_ordinal == event_ordinal)
            return -2;
    if (ids->count == ENTITY_IDS_MAX) return -3;
    entry = &ids->entries[ids->count++];
    for (i = 0; name[i]; ++i) entry->name[i] = name[i];
    entry->name[i] = 0;
    entry->event_ordinal = event_ordinal;
    entry->object = NULL;
    entry->state = ENTITY_ID_NOT_SPAWNED;
    return 0;
}

int entity_ids_bind(struct entity_ids *ids, size_t event_ordinal, const void *object) {
    size_t i;
    struct entity_id_entry *entry = NULL;
    if (!ids || !object) return -1;
    for (i = 0; i < ids->count; ++i) {
        if (ids->entries[i].object == object) return -2;
        if (ids->entries[i].event_ordinal == event_ordinal) entry = &ids->entries[i];
    }
    if (!entry || entry->state != ENTITY_ID_NOT_SPAWNED) return -1;
    entry->object = object;
    entry->state = ENTITY_ID_ALIVE;
    return 0;
}

int entity_ids_destroy(struct entity_ids *ids, const void *object) {
    size_t i;
    if (!ids || !object) return -1;
    for (i = 0; i < ids->count; ++i) {
        struct entity_id_entry *entry = &ids->entries[i];
        if (entry->object == object && entry->state == ENTITY_ID_ALIVE) {
            entry->state = ENTITY_ID_DESTROYED;
            return 0;
        }
    }
    return -1;
}

int entity_ids_remove(struct entity_ids *ids, const void *object) {
    size_t i;
    if (!ids || !object) return -1;
    for (i = 0; i < ids->count; ++i) {
        struct entity_id_entry *entry = &ids->entries[i];
        if (entry->object == object) {
            if (entry->state == ENTITY_ID_ALIVE) entry->state = ENTITY_ID_REMOVED;
            entry->object = NULL;
            return 0;
        }
    }
    return -1;
}

enum entity_id_state entity_ids_query(const struct entity_ids *ids, const char *name) {
    size_t i;
    if (!ids || !name) return ENTITY_ID_UNKNOWN;
    for (i = 0; i < ids->count; ++i)
        if (same_name(ids->entries[i].name, name)) return ids->entries[i].state;
    return ENTITY_ID_UNKNOWN;
}
