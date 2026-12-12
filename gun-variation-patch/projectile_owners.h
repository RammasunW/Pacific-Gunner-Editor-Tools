#ifndef PROJECTILE_OWNERS_H
#define PROJECTILE_OWNERS_H
#include <stddef.h>
#define PROJECTILE_OWNER_CAPACITY 512
struct projectile_owner { const void *projectile; const void *owner; size_t identity_index; };
struct projectile_owners { struct projectile_owner records[PROJECTILE_OWNER_CAPACITY]; size_t count; };
void projectile_owners_reset(struct projectile_owners *registry);
void projectile_owners_forget(struct projectile_owners *registry, const void *projectile);
int projectile_owners_record(struct projectile_owners *registry, const void *projectile, const void *owner, size_t identity_index);
const struct projectile_owner *projectile_owners_find(const struct projectile_owners *registry, const void *projectile);
void projectile_owners_prune(struct projectile_owners *registry, void *const *entities, size_t count);
#endif
