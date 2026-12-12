#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "engine_lifecycle.h"

/* Diagnostic only: the extra objects are never registered as playable guns. */
static struct {
    uint32_t before[4];
    struct extended_gun_storage storage;
    uint32_t after[4];
} guarded;
static unsigned char station_snapshot[10*GUN_STATION_SIZE];
static unsigned char weapon_snapshot[10*GUN_WEAPON_SIZE];
static int phase;

static void record(const char *message) {
    FILE *f=fopen("gun-storage-probe.log","a");
    if(f){fprintf(f,"%s\n",message);fclose(f);}
}
static int canaries_intact(void) {
    unsigned i;
    for(i=0;i<4;i++) if(guarded.before[i]!=0x4a82d17b || guarded.after[i]!=0x4a82d17b) return 0;
    return 1;
}

void gun_storage_probe_frame(void *object) {
    unsigned char *game=object,*player;
    struct gun_lifecycle ops;
    unsigned i;
    if(phase || !game || !(player=*(unsigned char **)(game+0x1c8))) return;
    phase=1;
    for(i=0;i<4;i++) guarded.before[i]=guarded.after[i]=0x4a82d17b;
    memcpy(station_snapshot,game+0x2c878,sizeof station_snapshot);
    memcpy(weapon_snapshot,player+0x450,sizeof weapon_snapshot);
    record("Starting real game constructor probe for ten extra station and weapon records.");
    ops=gun_engine_lifecycle();
    if(!gun_storage_init(&guarded.storage,&ops)) { record("Initialization reported failure."); return; }
    record("All ten station and weapon constructors returned.");
    record(canaries_intact()?"Storage boundary canaries intact after construction.":"ERROR: storage boundary canary changed after construction.");
    record(!memcmp(station_snapshot,game+0x2c878,sizeof station_snapshot)?"Original station bytes unchanged after construction.":"WARNING: original station bytes changed after construction.");
    record(!memcmp(weapon_snapshot,player+0x450,sizeof weapon_snapshot)?"Original weapon bytes unchanged after construction.":"WARNING: original weapon bytes changed after construction.");
    gun_storage_destroy(&guarded.storage);
    record("All ten station and weapon destructors returned.");
    record(canaries_intact()?"Storage boundary canaries intact after destruction.":"ERROR: storage boundary canary changed after destruction.");
    record(!memcmp(station_snapshot,game+0x2c878,sizeof station_snapshot)?"Original station bytes unchanged after destruction.":"WARNING: original station bytes changed after destruction.");
    record(!memcmp(weapon_snapshot,player+0x450,sizeof weapon_snapshot)?"Original weapon bytes unchanged after destruction.":"WARNING: original weapon bytes changed after destruction.");
    record("Probe completed; no extra playable guns were registered.");
    phase=2;
}
