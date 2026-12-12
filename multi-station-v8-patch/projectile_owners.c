#include "projectile_owners.h"
void projectile_owners_reset(struct projectile_owners *registry) {
    if (registry) registry->count=0;
}
void projectile_owners_forget(struct projectile_owners *registry, const void *projectile) {
    size_t i; if (!registry || !projectile) return;
    for (i=0;i<registry->count;++i) if (registry->records[i].projectile==projectile) {
        --registry->count; registry->records[i]=registry->records[registry->count]; return;
    }
}
int projectile_owners_record(struct projectile_owners *registry, const void *projectile, const void *owner, size_t identity_index) {
    size_t i;
    if (!registry || !projectile || !owner) return -1;
    projectile_owners_forget(registry, projectile);
    if (registry->count >= PROJECTILE_OWNER_CAPACITY) return -1;
    i=registry->count++;
    registry->records[i].projectile=projectile; registry->records[i].owner=owner;
    registry->records[i].identity_index=identity_index; return 0;
}
const struct projectile_owner *projectile_owners_find(const struct projectile_owners *registry, const void *projectile) {
    size_t i; if (!registry || !projectile) return 0;
    for (i=0;i<registry->count;++i)
        if (registry->records[i].projectile==projectile) return &registry->records[i];
    return 0;
}
void projectile_owners_prune(struct projectile_owners *registry, void *const *entities, size_t count) {
    size_t i,j; if (!registry || (!entities && count)) return;
    for (i=0;i<registry->count;) {
        for (j=0;j<count && entities[j]!=registry->records[i].projectile;++j) { }
        if (j==count) { --registry->count; registry->records[i]=registry->records[registry->count]; }
        else ++i;
    }
}
