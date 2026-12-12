#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine_lifecycle.h"

/* Replace the four game routines with thiscall-compatible stubs, so the
 * adapter's actual call targets and object addresses can be checked without
 * starting the game or invoking unverified engine initialization. */
static void install(uintptr_t address,unsigned char marker) {
    unsigned char stub[]={0xc6,0x01,0x00,0xc3}; /* mov byte [ecx],marker; ret */
    stub[2]=marker; memcpy((void *)address,stub,sizeof stub);
}
static void check(int ok,const char *what) {
    if (!ok) { fprintf(stderr,"FAIL: %s (error %lu)\n",what,(unsigned long)GetLastError()); exit(1); }
}
int main(void) {
    static struct extended_gun_storage storage;
    struct gun_lifecycle ops=gun_engine_lifecycle();
    unsigned i;
    check(VirtualAlloc((void *)0x401000,0x2000,MEM_COMMIT,PAGE_EXECUTE_READWRITE)!=0,"map stubs");
    install(0x401c21,0x31); install(0x4028b0,0x32);
    install(0x401f6e,0x41); install(0x401bd6,0x42);
    check(gun_storage_init(&storage,&ops),"initialize");
    for(i=0;i<10;i++) {
        check(storage.stations[i].bytes[0]==0x31,"station constructor");
        check(storage.weapons[i].bytes[0]==0x41,"weapon constructor");
    }
    gun_storage_destroy(&storage);
    for(i=0;i<10;i++) {
        check(storage.stations[i].bytes[0]==0x32,"station destructor");
        check(storage.weapons[i].bytes[0]==0x42,"weapon destructor");
    }
    puts("engine lifecycle adapter stub checks passed");
    return 0;
}
