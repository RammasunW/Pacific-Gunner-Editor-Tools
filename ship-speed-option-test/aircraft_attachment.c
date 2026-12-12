#include <stdint.h>
#include <stddef.h>

#define MAX_STATIONS 10
#define MAX_ENTITIES 300
#define MAX_EVENTS 4096
#define MAX_IDS 256
#define ID_ALIVE 2

typedef struct { char name[64]; uint32_t ordinal; void *object; uint32_t state; } id_entry;
typedef struct { id_entry entries[MAX_IDS]; uint32_t count; } id_registry;
typedef struct { void *projectile; void *owner; } shot_owner;

static void *aircraft_stations[MAX_STATIONS];
static shot_owner shots[MAX_ENTITIES];

static int same(const char *a, const char *b) {
    unsigned n;
    for (n=0; n<64; ++n) { if (a[n] != b[n]) return 0; if (!a[n]) return 1; }
    return 0;
}
static int aircraft(const void *p) {
    const unsigned char *b=(const unsigned char *)p;
    typedef int (__attribute__((thiscall)) *compare_fn)(void *, const char *);
    return b && *(const uint32_t *)b==0x6117c8 && *(const uint16_t *)(b+0x280)==12 &&
        ((compare_fn)0x4036cf)((void *)(b+0x370),(const char *)0x611f7c)==0;
}

/* Apply the existing 25% rocking strength to every ship except the game's
   explicitly named landing craft, without a size or movement-mode test. */
void ship_adjust_rock(void *owner, float *pitch, float *roll) {
    unsigned char *b=(unsigned char *)owner;
    const char *lcs;
    typedef int (__attribute__((thiscall)) *compare_fn)(void *, const char *);
    uint16_t type;
    if (!b || !pitch || !roll) return;
    type=*(uint16_t *)(b+0x280);
    if (type==6) lcs=(const char *)0x61202c;       /* a_lcs */
    else if (type==14) lcs=(const char *)0x611824; /* j_lcs */
    else return;
    if (((compare_fn)0x4036cf)(b+4,lcs)==0) return;
    *pitch *= 0.25f;
    *roll *= 0.25f;
}
void plane_attach_reset(void) {
    unsigned i;
    for (i=0;i<MAX_STATIONS;++i) aircraft_stations[i]=0;
    for (i=0;i<MAX_ENTITIES;++i) { shots[i].projectile=0; shots[i].owner=0; }
}

/* First resolve live, named friendly aircraft; otherwise preserve ship logic. */
void *plane_attach_target(uintptr_t event, uintptr_t begin) {
    id_registry *ids=(id_registry *)0x733e60;
    const char *ids_by_event=(const char *)0x6b3e40;
    const char *id;
    uintptr_t diff;
    uint32_t ordinal, i;
    typedef void *(*target_fn)(uintptr_t, uintptr_t);
    if (event>=begin && (diff=event-begin)%0xd4==0 && (ordinal=diff/0xd4)<MAX_EVENTS) {
        id=ids_by_event+ordinal*64;
        if (*id && ids->count<=MAX_IDS) for (i=0;i<ids->count;++i) {
            id_entry *entry=&ids->entries[i];
            if (same(id,entry->name) && entry->state==ID_ALIVE && aircraft(entry->object))
                return entry->object;
        }
    }
    return ((target_fn)0x6af488)(event,begin);
}

/* Called instead of the ship-only finish routine for a friendly plane. */
int plane_attach_finish(void *owner, int slot) {
    if (!aircraft(owner)) return 0;
    if (slot>=0 && slot<MAX_STATIONS) aircraft_stations[slot]=owner;
    return 1;
}

void plane_attach_transform(void *owner, void *game) {
    int i;
    typedef void (*sync_fn)(void *,int,const float *);
    if (!owner || !game) return;
    for (i=0;i<MAX_STATIONS;++i) if (aircraft_stations[i]==owner) {
        unsigned char *g=(unsigned char *)game + i*0x11c;
        *(float *)(g+0x2c890)=0.0f;
        *(float *)(g+0x2c894)=2.0f;
        *(float *)(g+0x2c898)=0.0f;
        ((sync_fn)0x6b0361)(game,i,(const float *)((const unsigned char *)owner+0xc4));
    }
}

void plane_attach_projectile(void *p, void *game) {
    unsigned i, free_index=MAX_ENTITIES;
    unsigned char *g=(unsigned char *)game, *player;
    int selected;
    if (!p) return;
    for (i=0;i<MAX_ENTITIES;++i) {
        if (shots[i].projectile==p) { shots[i].projectile=0; shots[i].owner=0; }
        if (!shots[i].projectile && free_index==MAX_ENTITIES) free_index=i;
    }
    if (!g || *(uint16_t *)((unsigned char *)p+0x280)!=4 || free_index==MAX_ENTITIES) return;
    player=*(unsigned char **)(g+0x1c8);
    if (!player) return;
    selected=*(int *)(player+0xb328);
    if (selected<0 || selected>=MAX_STATIONS || !aircraft_stations[selected]) return;
    shots[free_index].projectile=p;
    shots[free_index].owner=aircraft_stations[selected];
}
int plane_attach_ignore(void *a, void *b) {
    unsigned i;
    unsigned char *game=*(unsigned char **)0x699bc4;
    unsigned char *player=game ? *(unsigned char **)(game+0x1c8) : 0;
    int selected=player ? *(int *)(player+0xb328) : -1;
    if (a && b && selected>=0 && selected<MAX_STATIONS && aircraft_stations[selected]) {
        void *owner=aircraft_stations[selected];
        const unsigned char *projectile=0;
        if (a==owner) projectile=(const unsigned char *)b;
        else if (b==owner) projectile=(const unsigned char *)a;
        if (projectile && *(const uint16_t *)(projectile+0x280)==4) return 1;
    }
    for (i=0;i<MAX_ENTITIES;++i) if (shots[i].projectile &&
       ((shots[i].projectile==a && shots[i].owner==b) ||
        (shots[i].projectile==b && shots[i].owner==a))) return 1;
    return 0;
}

/* Run after the aircraft's ordinary hit handler changes its health. */
void plane_impact_sound(void *game);
void plane_attach_damage(void *owner, void *projectile, double old_health) {
    unsigned char *game=*(unsigned char **)0x699bc4;
    unsigned char *player=game ? *(unsigned char **)(game+0x1c8) : 0;
    int selected=player ? *(int *)(player+0xb328) : -1;
    float damage;
    typedef void (__attribute__((thiscall)) *feedback_fn)(void *,float);
    if (!owner || !projectile || !player || selected<0 || selected>=MAX_STATIONS ||
        aircraft_stations[selected]!=owner ||
        !((double)*(float *)((unsigned char *)owner+0x2c4) < old_health)) return;
    damage=*(float *)((unsigned char *)projectile+0x2c8);
    if (!(damage>0.0f)) return;
    ((feedback_fn)0x4a5540)(game,damage);
    plane_impact_sound(game);
}

void plane_attach_frame(void *manager, void *game) {
    unsigned i,j,capacity;
    void **entities;
    unsigned char *m=(unsigned char *)manager, *g=(unsigned char *)game;
    typedef void (__attribute__((thiscall)) *remove_fn)(void *,int);
    if (!m || !g) return;
    capacity=*(unsigned *)(m+0x4b4);
    if (capacity>MAX_ENTITIES) return;
    entities=(void **)(m+4);
    for (i=0;i<MAX_STATIONS;++i) if (aircraft_stations[i]) {
        unsigned char *owner=(unsigned char *)aircraft_stations[i];
        for (j=0;j<capacity && entities[j]!=owner;++j) { }
        if (j==capacity || (*(uint16_t *)(owner+0x282)!=1 && *(float *)(owner+0x2c4)<=0.0f)) {
            aircraft_stations[i]=0;
            ((remove_fn)0x4a5490)(game,(int)i);
        } else *(float *)(g+0x2c8f8+i*0x11c)=*(float *)(owner+0x2c4);
    }
    for (i=0;i<MAX_ENTITIES;++i) if (shots[i].projectile) {
        for (j=0;j<capacity && entities[j]!=shots[i].projectile;++j) { }
        if (j==capacity) { shots[i].projectile=0; shots[i].owner=0; }
    }
}
