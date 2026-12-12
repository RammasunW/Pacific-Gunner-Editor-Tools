#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef void (__attribute__((thiscall)) *hook_fn)(void *, void *);
static void check(int ok, const char *message) {
    if (!ok) { fprintf(stderr, "FAIL: %s (Windows error %lu)\n", message, (unsigned long)GetLastError()); exit(1); }
}
int main(int argc, char **argv) {
    unsigned char *p, *game, *player, *plane, *shot, *other;
    uintptr_t track, collide, after;
    unsigned char *manager;
    FILE *f;
    uint32_t *tags = (uint32_t *)0x78b820, *counter = (uint32_t *)0x78b814;
    if (argc != 4) return 2;
    track = strtoul(argv[1], 0, 16); collide = strtoul(argv[2], 0, 16); after = strtoul(argv[3], 0, 16);
    check(VirtualAlloc((void *)0x690000, 0x10000, MEM_COMMIT|MEM_RESERVE, PAGE_EXECUTE_READWRITE) != 0, "game globals map");
    check(VirtualAlloc((void *)0x6a0000, 0x10000, MEM_COMMIT|MEM_RESERVE, PAGE_EXECUTE_READWRITE) != 0, "original hook stubs map");
    check(VirtualAlloc((void *)0x780000, 0x10000, MEM_COMMIT|MEM_RESERVE, PAGE_EXECUTE_READWRITE) != 0, "payload map");
    f=fopen("plane_gun.bin", "rb"); check(f != 0, "payload open");
    check(fread((void *)0x78b400, 1, 0x400, f) > 0, "payload read"); fclose(f);
    /* Original collision hook increments counter and returns; registration
       continuation simply returns, both using the game's ret-4 convention. */
    p=(unsigned char *)0x6ae000;
    { const unsigned char stub[]={0xff,0x05,0x14,0xb8,0x78,0x00,0xc2,0x04,0x00}; memcpy(p,stub,sizeof stub); }
    p=(unsigned char *)0x6ae25e; p[0]=0xc2; p[1]=4; p[2]=0;
    *(unsigned char *)0x6ae1a7=0xc3;
    game=calloc(1,0x2d400); player=calloc(1,0xb400); plane=calloc(1,0x400); manager=calloc(1,0x500);
    shot=calloc(1,0x400); other=calloc(1,0x400);
    check(game && player && plane && shot && other && manager, "objects allocated");
    *(uint32_t *)0x699bc4=(uintptr_t)game; *(uint32_t *)(game+0x1c8)=(uintptr_t)player;
    *(uint32_t *)0x78b810=(uintptr_t)plane; *(uint16_t *)(shot+0x280)=4;
    ((hook_fn)track)(0,shot); check(tags[0]==(uintptr_t)shot, "station 0 shot tagged");
    ((hook_fn)collide)(plane,shot); check(*counter==0, "own shot ignored");
    ((hook_fn)collide)(shot,plane); check(*counter==0, "own shot ignored in reverse order");
    *(uint32_t *)(player+0xb328)=1;
    ((hook_fn)collide)(plane,shot); check(*counter==0, "shot stays protected after switching");
    *(uint16_t *)(other+0x280)=4; ((hook_fn)track)(0,other);
    ((hook_fn)collide)(plane,other); check(*counter==1, "other station shot passed through original collision");
    ((hook_fn)collide)(other,plane); check(*counter==2, "other station reverse order passed through");
    ((hook_fn)collide)(other,shot); check(*counter==3, "other collisions passed through");
    ((hook_fn)track)(0,shot); check(tags[0]==0, "reused object address loses old tag");
    ((hook_fn)collide)(plane,shot); check(*counter==4, "reused object no longer protected");
    *(uint32_t *)0x69a058=(uintptr_t)manager;
    *(uint32_t *)(manager+4)=(uintptr_t)plane; *(uint32_t *)(manager+0x4b4)=1;
    *(float *)(plane+0x2c4)=73.5f; *(float *)(game+0x2c8f8)=1234.0f;
    ((void (*)(void))after)();
    check(*(float *)(game+0x2c8f8)==73.5f, "station health matches aircraft health");
    *(float *)(plane+0x2c4)=22.0f; ((void (*)(void))after)();
    check(*(float *)(game+0x2c8f8)==22.0f, "station health reflects damage");
    puts("Aircraft shot ownership and station health checks passed.");
    return 0;
}
