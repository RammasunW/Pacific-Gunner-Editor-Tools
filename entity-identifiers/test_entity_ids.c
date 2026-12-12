#include "entity_ids.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static struct entity_ids ids;

int main(void) {
    int cruiser_a, cruiser_b;
    size_t i;
    char name[64];
    entity_ids_reset(&ids);
    assert(entity_ids_query(&ids, "east") == ENTITY_ID_UNKNOWN);
    assert(entity_ids_declare(&ids, 4, "east") == 0);
    assert(entity_ids_declare(&ids, 9, "west") == 0);
    assert(entity_ids_declare(&ids, 10, "east") == -2);
    assert(entity_ids_declare(&ids, 4, "other") == -2);
    assert(entity_ids_declare(&ids, 11, "bad-name") == -1);
    assert(entity_ids_declare(&ids, 11, "9invalid") == -1);
    assert(entity_ids_query(&ids, "east") == ENTITY_ID_NOT_SPAWNED);
    assert(entity_ids_bind(&ids, 4, &cruiser_a) == 0);
    assert(entity_ids_bind(&ids, 9, &cruiser_a) == -2);
    assert(entity_ids_bind(&ids, 9, &cruiser_b) == 0);
    assert(entity_ids_destroy(&ids, &cruiser_a) == 0);
    assert(entity_ids_query(&ids, "east") == ENTITY_ID_DESTROYED);
    assert(entity_ids_query(&ids, "west") == ENTITY_ID_ALIVE);
    assert(entity_ids_remove(&ids, &cruiser_a) == 0);
    assert(entity_ids_query(&ids, "east") == ENTITY_ID_DESTROYED);
    assert(entity_ids_remove(&ids, &cruiser_b) == 0);
    assert(entity_ids_query(&ids, "west") == ENTITY_ID_REMOVED);
    assert(entity_ids_declare(&ids, 10, "replacement") == 0);
    assert(entity_ids_bind(&ids, 10, &cruiser_a) == 0);
    assert(entity_ids_query(&ids, "east") == ENTITY_ID_DESTROYED);
    assert(entity_ids_query(&ids, "replacement") == ENTITY_ID_ALIVE);
    entity_ids_reset(&ids);
    assert(entity_ids_query(&ids, "east") == ENTITY_ID_UNKNOWN);
    for (i = 0; i < ENTITY_IDS_MAX; ++i) {
        snprintf(name, sizeof(name), "item_%lu", (unsigned long)i);
        assert(entity_ids_declare(&ids, i, name) == 0);
    }
    assert(entity_ids_declare(&ids, ENTITY_IDS_MAX, "overflow") == -3);
    puts("Entity identifier lifecycle tests passed.");
    return 0;
}
