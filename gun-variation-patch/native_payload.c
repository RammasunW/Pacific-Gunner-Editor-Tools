#include "native_tail.h"
#include "entity_ids.h"
#include "station_registry.h"
#include "projectile_owners.h"
#include <stdint.h>

/* Native-facing functions. These are not hooks by themselves. */
static struct movement_registry registry;
static unsigned invalid_options;
static struct entity_ids identity_registry;
unsigned identity_errors;
static char requirements[MOVEMENT_MAX_EVENTS][ENTITY_ID_NAME_MAX + 1];
unsigned guard_accepts, guard_skips, guard_last_ordinal, guard_last_id_state;
static unsigned overflow_requirements;
static char attachment_ids[MOVEMENT_MAX_EVENTS][ENTITY_ID_NAME_MAX + 1];
static struct station_registry stations;
static unsigned pending_station_yaw;
static void *gun_ship_objects[ENTITY_IDS_MAX];
static float gun_ship_turn[ENTITY_IDS_MAX];
static struct projectile_owners projectile_registry;
unsigned player_projectiles_tagged, self_collisions_ignored, projectile_tag_errors;
unsigned attachment_errors, attachment_success;
static unsigned overflow_attachment;
static unsigned char gun_overrides[MOVEMENT_MAX_EVENTS];
static unsigned gun_override_overflow;
unsigned gun_override_errors;

void native_reset(void) {
    size_t i;
    volatile unsigned char *bytes = (volatile unsigned char *)requirements;
    movement_reset(&registry);
    invalid_options = 0;
    identity_errors = 0;
    entity_ids_reset(&identity_registry);
    for (i = 0; i < sizeof(requirements); ++i) bytes[i] = 0;
    guard_accepts = guard_skips = guard_last_ordinal = guard_last_id_state = 0;
    overflow_requirements = 0;
    bytes = (volatile unsigned char *)attachment_ids;
    for (i = 0; i < sizeof(attachment_ids); ++i) bytes[i] = 0;
    stations_reset(&stations);
    projectile_owners_reset(&projectile_registry);
    player_projectiles_tagged = self_collisions_ignored = projectile_tag_errors = 0;
    pending_station_yaw = 0;
    for (i = 0; i < ENTITY_IDS_MAX; ++i) { gun_ship_objects[i] = 0; gun_ship_turn[i] = 0; }
    attachment_errors = attachment_success = 0;
    overflow_attachment = 0;
    for (i = 0; i < MOVEMENT_MAX_EVENTS; ++i) gun_overrides[i] = 0;
    gun_override_errors = gun_override_overflow = 0;
}

static int event_ordinal(uintptr_t event, uintptr_t begin, size_t *ordinal) {
    uintptr_t difference;
    if ((!begin && event) || event < begin) return -1;
    difference = event - begin;
    if (difference % 0xd4 != 0 || difference / 0xd4 >= MOVEMENT_MAX_EVENTS) return -1;
    *ordinal = (size_t)(difference / 0xd4);
    return 0;
}

static int read_spawn_id(char *cursor, uintptr_t begin, uintptr_t end) {
    char *p = cursor, *start = 0, *finish = 0;
    char name[ENTITY_ID_NAME_MAX + 1];
    size_t ordinal, length, i;
    while (*p && *p != '\r' && *p != '\n' && *p != ';') {
        char *token;
        while (*p == ' ' || *p == '\t') ++p;
        if (!*p || *p == '\r' || *p == '\n' || *p == ';') break;
        token = p;
        while (*p && *p != '\r' && *p != '\n' && *p != ';' && *p != ' ' && *p != '\t') ++p;
        if (p - token >= 3 && token[0] == 'i' && token[1] == 'd' && token[2] == '=') {
            if (start) return -1;
            start = token; finish = p;
        }
    }
    if (!start) return 0;
    length = (size_t)(finish - start - 3);
    if (!length || length > ENTITY_ID_NAME_MAX || event_ordinal(end, begin, &ordinal)) return -1;
    for (i = 0; i < length; ++i) name[i] = start[i + 3];
    name[length] = 0;
    if (entity_ids_declare(&identity_registry, ordinal, name)) return -1;
    for (p = start; p < finish; ++p) *p = ' ';
    return 1;
}

static int bad_requirement(uintptr_t begin, uintptr_t end) {
    size_t ordinal;
    if (!event_ordinal(end, begin, &ordinal)) {
        requirements[ordinal][0] = '!';
        requirements[ordinal][1] = 0;
    } else overflow_requirements = 1;
    return -1;
}

static int read_spawn_requirement(char *cursor, uintptr_t begin, uintptr_t end) {
    char *p = cursor, *start = 0, *finish = 0;
    const char prefix[] = "requires_alive=";
    size_t ordinal, length, i;
    while (*p && *p != '\r' && *p != '\n' && *p != ';') {
        char *token;
        while (*p == ' ' || *p == '\t') ++p;
        if (!*p || *p == '\r' || *p == '\n' || *p == ';') break;
        token = p;
        while (*p && *p != '\r' && *p != '\n' && *p != ';' && *p != ' ' && *p != '\t') ++p;
        for (i = 0; prefix[i] && token + i < p && token[i] == prefix[i]; ++i) { }
        if (!prefix[i]) {
            if (start) return bad_requirement(begin, end);
            start = token; finish = p;
        }
    }
    if (!start) return 0;
    length = (size_t)(finish - start - 15);
    if (!length || length > ENTITY_ID_NAME_MAX || event_ordinal(end, begin, &ordinal)) return bad_requirement(begin, end);
    for (i = 0; i < length; ++i) {
        char c = start[i + 15];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' ||
              (i && c >= '0' && c <= '9'))) return bad_requirement(begin, end);
    }
    for (i = 0; i < length; ++i) requirements[ordinal][i] = start[i + 15];
    requirements[ordinal][length] = 0;
    for (p = start; p < finish; ++p) *p = ' ';
    return 1;
}

static int read_attachment(char *cursor, uintptr_t begin, uintptr_t end) {
    char *p = cursor, *start = 0, *finish = 0;
    const char prefix[] = "attach_to=";
    size_t ordinal, length, i;
    while (*p && *p != '\r' && *p != '\n' && *p != ';') {
        char *token;
        while (*p == ' ' || *p == '\t') ++p;
        if (!*p || *p == '\r' || *p == '\n' || *p == ';') break;
        token = p;
        while (*p && *p != '\r' && *p != '\n' && *p != ';' && *p != ' ' && *p != '\t') ++p;
        for (i = 0; prefix[i] && token + i < p && token[i] == prefix[i]; ++i) { }
        if (!prefix[i]) {
            if (start) {
                if (!event_ordinal(end, begin, &ordinal)) attachment_ids[ordinal][0] = '!';
                return -1;
            }
            start = token; finish = p;
        }
    }
    if (!start) return 0;
    if (event_ordinal(end, begin, &ordinal)) { overflow_attachment = 1; return -1; }
    length = (size_t)(finish - start - 10);
    if (!length || length > ENTITY_ID_NAME_MAX) { attachment_ids[ordinal][0] = '!'; return -1; }
    for (i = 0; i < length; ++i) {
        char c = start[i + 10];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' ||
              (i && c >= '0' && c <= '9'))) { attachment_ids[ordinal][0] = '!'; return -1; }
        attachment_ids[ordinal][i] = c;
    }
    attachment_ids[ordinal][length] = 0;
    for (p = start; p < finish; ++p) *p = ' ';
    return 1;
}

/* Record weapon overrides only for gun spawn events. */
void native_record_gun_override(char *cursor, uintptr_t begin, uintptr_t end) {
    static const char *names[] = {"30_cal", "50_cal", "20_mm", "40_mm", "3_inch", "155_mm", "8_inch"};
    const char prefix[] = "gun_type=";
    char *p = cursor;
    size_t ordinal = 0, i;
    int valid_ordinal = !event_ordinal(end, begin, &ordinal), found = 0;
    while (*p && *p != '\r' && *p != '\n' && *p != ';') {
        char *start, *finish;
        int value = 0;
        while (*p == ' ' || *p == '\t') ++p;
        if (!*p || *p == '\r' || *p == '\n' || *p == ';') break;
        start = p;
        while (*p && *p != '\r' && *p != '\n' && *p != ';' && *p != ' ' && *p != '\t') ++p;
        finish = p;
        for (i = 0; prefix[i] && start + i < finish && start[i] == prefix[i]; ++i) { }
        if (prefix[i]) continue;
        for (i = 0; i < sizeof(names)/sizeof(names[0]); ++i) {
            size_t j = 0;
            while (start + 9 + j < finish && names[i][j] && start[9+j] == names[i][j]) ++j;
            if (start + 9 + j == finish && !names[i][j]) { value = (int)i + 1; break; }
        }
        if (found || !value || !valid_ordinal) {
            ++gun_override_errors;
            if (valid_ordinal) gun_overrides[ordinal] = 255;
            else gun_override_overflow = 1;
        } else gun_overrides[ordinal] = (unsigned char)value;
        found = 1;
        while (start < finish) *start++ = ' ';
    }
}
int native_gun_override(uintptr_t event, uintptr_t begin) {
    size_t ordinal;
    unsigned value;
    if (event_ordinal(event, begin, &ordinal)) return -1;
    value = gun_overrides[ordinal];
    return value && value != 255 ? (int)value - 1 : -1;
}

const char *native_record(char *cursor, uintptr_t begin, uintptr_t end) {
    const char *after;
    struct movement_setting setting;
    size_t ordinal;
    int status;
    if (read_attachment(cursor, begin, end) < 0 || read_spawn_requirement(cursor, begin, end) < 0 || read_spawn_id(cursor, begin, end) < 0) {
        ++identity_errors;
        return cursor;
    }
    status = parse_native_tail(cursor, &after, &setting);
    if (status == 0) return cursor;
    if (status < 0 || event_ordinal(end, begin, &ordinal) ||
        movement_set_event(&registry, ordinal, &setting)) {
        ++invalid_options;
        return cursor;
    }
    return after;
}

/* 0 is an ordinary spawn, -1 is an invalid attachment, otherwise the parent. */
void *native_attachment_target(uintptr_t event, uintptr_t begin) {
    size_t ordinal, i;
    const char *id;
    if (event_ordinal(event, begin, &ordinal)) return overflow_attachment ? (void *)-1 : 0;
    id = attachment_ids[ordinal];
    if (!id[0]) return 0;
    for (i = 0; i < identity_registry.count; ++i) {
        struct entity_id_entry *entry = &identity_registry.entries[i];
        size_t j = 0;
        while (entry->name[j] && entry->name[j] == id[j]) ++j;
        if (entry->name[j] || id[j]) continue;
        if (entry->state == ENTITY_ID_ALIVE && entry->object) {
            int primary, known = 0;
            size_t k;
            for (k = 0; k < ENTITY_IDS_MAX; ++k)
                if (gun_ship_objects[k] == entry->object) { known = 1; break; }
            if (!known) break;
            primary = *(int *)((unsigned char *)entry->object + 0x3830);
            if (primary >= 0 && primary < STATION_MAX)
                return (void *)entry->object;
        }
        break;
    }
    ++attachment_errors;
    return (void *)-1;
}

/* Called from the game's frame hook, with its existing global game object. */
void native_stations_tick(void *game) {
    unsigned char *g = (unsigned char *)game;
    int i, selected;
    void *player;
    if (!g) return;
    player = *(void **)(g + 0x1c8);
    if (!player) return;
    selected = *(int *)((unsigned char *)player + 0xb328);
    for (i = 0; i < STATION_MAX; ++i) {
        void *owner = stations.owners[i];
        size_t j;
        int alive = 0;
        if (!owner) continue;
        for (j = 0; j < identity_registry.count; ++j) {
            const struct entity_id_entry *entry = &identity_registry.entries[j];
            if (entry->object == owner && entry->state == ENTITY_ID_ALIVE) { alive = 1; break; }
        }
        if (!alive) {
            /* Reuse the game's own player-weapon removal routine. */
            __asm__ volatile("pushl %1; movl %0, %%ecx; movl $0x4a5490, %%eax; call *%%eax"
                             : : "r" (g), "r" (i) : "eax", "ecx", "edx", "memory", "cc");
            stations.owners[i] = 0;
            pending_station_yaw &= ~(1u << i);
        } else {
            station_sync_health(g, i, *(float *)((unsigned char *)owner + 0x2c4));
            if (pending_station_yaw & (1u << i)) {
                const unsigned char *spawn = *(const unsigned char **)((unsigned char *)owner + 0xa0);
                if (spawn) {
                    float angle = *(const float *)(spawn + 0x10);
                    size_t k;
                    for (k = 0; k < ENTITY_IDS_MAX; ++k)
                        if (gun_ship_objects[k] == owner) { angle += gun_ship_turn[k]; break; }
                    station_init_yaw(g, i, angle);
                    pending_station_yaw &= ~(1u << i);
                }
            }
            if (i == selected) *(int *)((unsigned char *)owner + 0x3830) = i;
        }
    }
}

/* Returns one when the group handled all its yaw updates; zero keeps legacy behavior. */
int native_station_turn(void *owner, void *game, float delta) {
    size_t i;
    int slot, found = 0;
    for (i = 0; i < ENTITY_IDS_MAX; ++i)
        if (gun_ship_objects[i] == owner) { gun_ship_turn[i] += delta; break; }
    for (slot = 0; slot < STATION_MAX; ++slot) if (stations.owners[slot] == owner && owner) {
        found = 1;
        if (!(pending_station_yaw & (1u << slot))) station_apply_yaw(game, slot, delta);
    }
    return found;
}

/* Invoked just after the game's per-ship movement has built its world matrix. */
void native_station_transforms(void *owner, void *game) {
    int slot;
    if (!owner || !game) return;
    for (slot = 0; slot < STATION_MAX; ++slot)
        if (stations.owners[slot] == owner)
            station_sync_transform(game, slot, (const float *)((const unsigned char *)owner + 0xc4));
}

/* Run as part of the game's station-switch operation, before camera setup. */
void native_stations_select(int slot) {
    size_t i;
    void *owner;
    if (slot < 0 || slot >= STATION_MAX) return;
    owner = stations.owners[slot];
    if (!owner) return;
    for (i = 0; i < identity_registry.count; ++i) {
        const struct entity_id_entry *entry = &identity_registry.entries[i];
        if (entry->object == owner && entry->state == ENTITY_ID_ALIVE) {
            *(int *)((unsigned char *)owner + 0x3830) = slot;
            return;
        }
    }
}

void native_radar_label(int slot, float *x, float *y, const void *hud) {
    unsigned char *game = *(unsigned char **)0x699bc4;
    void *player = game ? *(void **)(game + 0x1c8) : 0;
    int selected = player ? *(int *)((unsigned char *)player + 0xb328) : -1;
    if (!hud) return;
    station_spread_radar(&stations, slot, selected, x, y,
                         (const float *)((const unsigned char *)hud + 0x28c));
}

int native_attachment_finish(void *parent, int slot, uintptr_t event, uintptr_t begin) {
    size_t ordinal;
    if (event_ordinal(event, begin, &ordinal) || !attachment_ids[ordinal][0]) return 0;
    if (!parent || stations_attach(&stations, parent, *(int *)((unsigned char *)parent + 0x3830), slot))
        ++attachment_errors;
    else { pending_station_yaw |= 1u << slot; ++attachment_success; }
    return 1;
}

void native_forget(void *object) {
    size_t i;
    int has_stations = 0;
    projectile_owners_forget(&projectile_registry, object);
    for (i = 0; i < STATION_MAX; ++i)
        if (stations.owners[i] == object) has_stations = 1;
    for (i = 0; i < ENTITY_IDS_MAX; ++i)
        if (gun_ship_objects[i] == object) { gun_ship_objects[i] = 0; gun_ship_turn[i] = 0; }
    movement_unbind(&registry, object);
    entity_ids_remove(&identity_registry, object);
    if (has_stations) {
        void *game = ((void *(*)(void))0x4085c0)();
        native_stations_tick(game);
    }
}

/* Called after cAmmo initialization and before insertion into the entity pool. */
void native_projectile_record(void *projectile, void *game) {
    unsigned char *g = (unsigned char *)game;
    void *player, *owner;
    int selected;
    size_t i;
    if (!projectile || !g || *(unsigned short *)((unsigned char *)projectile + 0x280) != 4) return;
    player = *(void **)(g + 0x1c8);
    if (!player) return;
    selected = *(int *)((unsigned char *)player + 0xb328);
    if (selected < 0 || selected >= STATION_MAX) return;
    owner = stations.owners[selected];
    if (!owner) return;
    for (i=0;i<identity_registry.count;++i) {
        const struct entity_id_entry *entry = &identity_registry.entries[i];
        if (entry->object == owner && entry->state == ENTITY_ID_ALIVE) {
            if (projectile_owners_record(&projectile_registry, projectile, owner, i)) ++projectile_tag_errors;
            else ++player_projectiles_tagged;
            return;
        }
    }
    ++projectile_tag_errors;
}

static int collision_is_owner(const void *projectile, const void *other) {
    const struct projectile_owner *record = projectile_owners_find(&projectile_registry, projectile);
    const struct entity_id_entry *entry;
    if (!record || record->owner != other || record->identity_index >= identity_registry.count) return 0;
    entry = &identity_registry.entries[record->identity_index];
    return entry->object == other && entry->state == ENTITY_ID_ALIVE;
}

int native_ignore_collision(const void *a, const void *b) {
    if (!a || !b) return 0;
    if ((*(const unsigned short *)((const unsigned char *)a + 0x280) == 4 && collision_is_owner(a,b)) ||
        (*(const unsigned short *)((const unsigned char *)b + 0x280) == 4 && collision_is_owner(b,a))) {
        ++self_collisions_ignored;
        return 1;
    }
    return 0;
}

int native_bind(void *object, uintptr_t event, uintptr_t begin) {
    size_t ordinal;
    if (event_ordinal(event, begin, &ordinal)) {
        movement_unbind(&registry, object);
        return -1;
    }
    /* Most spawns have no ID; binding those is intentionally a no-op. */
    entity_ids_bind(&identity_registry, ordinal, object);
    return movement_bind(&registry, ordinal, object);
}

int native_bind_gun(void *object, uintptr_t event, uintptr_t begin) {
    size_t i;
    int result = native_bind(object, event, begin);
    if (!object) return result;
    for (i = 0; i < ENTITY_IDS_MAX; ++i)
        if (gun_ship_objects[i] == object) return result;
    for (i = 0; i < ENTITY_IDS_MAX; ++i) if (!gun_ship_objects[i]) {
        gun_ship_objects[i] = object;
        return result;
    }
    ++attachment_errors;
    return result;
}

void native_id_update(void *manager) {
    unsigned char *bytes = (unsigned char *)manager;
    size_t i, j, capacity;
    void **slots;
    if (!manager) return;
    capacity = *(unsigned *)(bytes + 0x4b4);
    if (capacity > 300) return;
    slots = (void **)(bytes + 4);
    projectile_owners_prune(&projectile_registry, slots, capacity);
    for (i = 0; i < identity_registry.count; ++i) {
        struct entity_id_entry *entry = &identity_registry.entries[i];
        unsigned char *object = (unsigned char *)entry->object;
        if (!object) continue;
        for (j = 0; j < capacity && slots[j] != object; ++j) { }
        if (j == capacity) {
            entity_ids_remove(&identity_registry, object);
        } else if (entry->state == ENTITY_ID_ALIVE &&
                   *(unsigned short *)(object + 0x282) != 1 &&
                   *(float *)(object + 0x2c4) <= 0.0f) {
            entity_ids_destroy(&identity_registry, object);
        }
    }
}

int native_spawn_allowed(void *event_manager, void *event, void *entity_manager) {
    unsigned char *m = (unsigned char *)event_manager;
    size_t ordinal;
    enum entity_id_state state;
    if (!m || !event) return 0;
    if (event_ordinal((uintptr_t)event, *(uintptr_t *)(m + 0x0c), &ordinal))
        return overflow_requirements ? 0 : 1;
    if (!requirements[ordinal][0]) return 1;
    native_id_update(entity_manager);
    state = entity_ids_query(&identity_registry, requirements[ordinal]);
    guard_last_ordinal = (unsigned)ordinal;
    guard_last_id_state = (unsigned)state;
    if (state == ENTITY_ID_ALIVE) { ++guard_accepts; return 1; }
    ++guard_skips;
    return 0;
}

int native_gun_spawn_allowed(void *manager, void *event, void *entity_manager) {
    size_t ordinal;
    unsigned char *m = (unsigned char *)manager;
    if (!manager || !event) return 0;
    if (event_ordinal((uintptr_t)event, *(uintptr_t *)(m + 0x0c), &ordinal)) {
        if (gun_override_overflow) return 0;
    } else if (gun_overrides[ordinal] == 255) return 0;
    return native_spawn_allowed(manager, event, entity_manager);
}

int native_condition_count(void *manager, void *event) {
    unsigned char *m = (unsigned char *)manager, *e = (unsigned char *)event;
    const char *category;
    unsigned i, count = 0, capacity;
    void **slots;
    if (!m || !e) return 1;
    category = *(const char **)(e + 0x88);
    if (!category) return *(int *)(m + 0x4c0);
    if (category[0] == 'i' && category[1] == 'd' && category[2] == ':') {
        return entity_ids_query(&identity_registry, category + 3) == ENTITY_ID_DESTROYED ? 0 : 1;
    }
    {
        const char expected[] = "enemy_ship";
        for (i = 0; expected[i] && category[i] == expected[i]; ++i) { }
        if (category[i] != expected[i]) return *(int *)(m + 0x4c0);
    }
    capacity = *(unsigned *)(m + 0x4b4);
    if (capacity > 300) return 1;
    slots = (void **)(m + 4);
    for (i = 0; i < capacity; ++i) {
        unsigned char *object = (unsigned char *)slots[i];
        if (object && *(unsigned short *)(object + 0x280) == 0x0e &&
            *(unsigned short *)(object + 0x282) == 1) ++count;
    }
    return (int)count;
}

int native_active(void *object) {
    return movement_for_object(&registry, object).kind != MOVEMENT_ORIGINAL;
}

int native_is_ellipse(void *object) {
    return movement_for_object(&registry, object).kind == MOVEMENT_ELLIPSE;
}

/* x87 avoids importing a second C runtime into the game. */
static double direction_angle(double y, double x) {
    double result;
    __asm__ volatile ("fldl %1; fldl %2; fpatan; fstpl %0"
                      : "=m" (result) : "m" (y), "m" (x) : "st");
    return result;
}

static void sincos_pair(double angle, double *sine, double *cosine) {
    double s, c;
    __asm__ volatile ("fldl %2; fsincos; fstpl %0; fstpl %1"
                      : "=m" (c), "=m" (s) : "m" (angle) : "st");
    *sine = s;
    *cosine = c;
}

/* The matrix wrapper at component+0xac has a 4-byte prefix. Its translation
 * row starts at component+0xe0, i.e. object+0xf4 (X), +0xf8 (Y), +0xfc (Z). */
void native_ellipse_step(void *object) {
    struct movement_setting s = movement_for_object(&registry, object);
    unsigned char *bytes = (unsigned char *)object;
    double x, z, local_x, local_z, t, sine, cosine, rs, rc, dx, dz, target;
    if (!object || s.kind != MOVEMENT_ELLIPSE) return;
    x = *(float *)(bytes + 0xf4);
    z = *(float *)(bytes + 0xfc);
    sincos_pair(s.rotation * (3.14159265358979323846 / 180.0), &rs, &rc);
    dx = x - s.center_x;
    dz = z - s.center_z;
    local_x = rc * dx + rs * dz;
    local_z = -rs * dx + rc * dz;
    t = direction_angle(local_z / s.radius_z, local_x / s.radius_x);
    t += s.direction * 0.25;
    sincos_pair(t, &sine, &cosine);
    local_x = s.radius_x * cosine;
    local_z = s.radius_z * sine;
    dx = s.center_x + rc * local_x - rs * local_z - x;
    dz = s.center_z + rs * local_x + rc * local_z - z;
    if (dx * dx + dz * dz < 0.0001) return;
    target = direction_angle(-dx, -dz);
    *(float *)(bytes + 0x278) = (float)target;
    if (!bytes[0x274]) *(int *)(bytes + 0x27c) = 80;
    if (*(int *)(bytes + 0x27c) < 20) *(int *)(bytes + 0x27c) = 20;
    bytes[0x274] = 1;
}

double native_turn_rate(void *object) {
    return movement_for_object(&registry, object).turn_rate;
}

unsigned native_errors(void) { return invalid_options; }
