#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "index_offsets.h"

void allocator_probe_bind(struct extended_gun_storage *storage);
int test_allocator_probe(void *game, int id);
static int init(void *p, void *c) { memset(p,0,c ? GUN_WEAPON_SIZE : GUN_STATION_SIZE); return 1; }
static int station_init(void *p, void *c) { (void)c;return init(p,0); }
static int weapon_init(void *p, void *c) { (void)c;return init(p,(void *)1); }
static void destroy(void *p, void *c) { (void)p;(void)c; }
static void check(int ok,const char *message) {
    if(!ok){fprintf(stderr,"FAIL: %s (%lu)\n",message,(unsigned long)GetLastError());exit(1);}
}
int main(void) {
    static struct extended_gun_storage storage;
    static unsigned char game[0x2d400];
    struct gun_lifecycle ops={station_init,destroy,weapon_init,destroy,0};
    /* Simulate the original instructions after the hook: xor edx,edx;
       mov dl,[eax+ecx+0x2c8fc]; movzx eax,dl; ret. */
    static const unsigned char continuation[]={0x31,0xd2,0x8a,0x94,0x08,0xfc,0xc8,0x02,0x00,0x0f,0xb6,0xc2,0xc3};
    int i;
    check(VirtualAlloc((void *)0x4b6000,0x1000,MEM_COMMIT,PAGE_EXECUTE_READWRITE)!=0,"map continuation");
    memcpy((void *)0x4b6d60,continuation,sizeof continuation);
    check(gun_storage_init(&storage,&ops),"initialize extra storage");
    allocator_probe_bind(&storage);
    for (i=0;i<20;i++) {
        unsigned char *station=gun_storage_station(&storage,game,i);
        station[0x84]=(unsigned char)(i+1);
    }
    for (i=0;i<20;i++) check(test_allocator_probe(game,i)==i+1,"exact allocator probe routes slot");
    gun_storage_destroy(&storage);
    puts("allocator access hook checks passed (isolated harness)");
    return 0;
}
