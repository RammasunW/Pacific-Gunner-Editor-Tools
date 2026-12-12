#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct allocator_site { uint32_t address; unsigned char original[6]; unsigned char route; };
#include "allocator_sites.generated.h"
int install_allocator_probe(void);
extern void route_station_ecx(void),route_station_edx(void),route_weapon_eax(void),route_weapon_edx(void);
unsigned char gun_install_test_memory[0x3000];
static void check(int ok,const char *message) {
    if(!ok){fprintf(stderr,"FAIL: %s (Windows error %lu)\n",message,(unsigned long)GetLastError());exit(1);}
}
int main(int argc,char **argv) {
    unsigned char original[0x3000],*mapped=gun_install_test_memory;
    unsigned char changed[0x3000]={0};
    void (*const routes[])(void)={route_station_ecx,route_station_edx,route_weapon_eax,route_weapon_edx};
    FILE *f; size_t i,j;
    check(argc==2,"provide baseline exe");
    f=fopen(argv[1],"rb"); check(f!=0,"open baseline");
    check(!fseek(f,0xb6000,SEEK_SET) && fread(original,1,sizeof original,f)==sizeof original,"read baseline bytes");
    fclose(f); memcpy(mapped,original,sizeof original);
    /* One mismatch must reject the entire batch before changing anything. */
    mapped[allocator_sites[0].address-0x4b6000] ^= 1;
    check(!install_allocator_probe(),"reject mismatch");
    for(i=0;i<sizeof allocator_sites/sizeof allocator_sites[0];i++)
        check(mapped[allocator_sites[i].address-0x4b6000]!=0xe8,"rejection was atomic");
    memcpy(mapped,original,sizeof original);
    check(install_allocator_probe(),"install valid candidate sites");
    for(i=0;i<sizeof allocator_sites/sizeof allocator_sites[0];i++) {
        const struct allocator_site *s=&allocator_sites[i];
        unsigned offset=s->address-0x4b6000; int32_t rel;
        check(mapped[offset]==0xe8 && mapped[offset+5]==0x90,"call and nop");
        memcpy(&rel,mapped+offset+1,4);
        check((uintptr_t)(s->address+5+rel)==(uintptr_t)routes[s->route],"correct trampoline target");
        for(j=0;j<6;j++) changed[offset+j]=1;
    }
    for(i=0;i<sizeof original;i++) if(!changed[i]) check(mapped[i]==original[i],"unrelated bytes preserved");
    check(mapped[0x4b6d4b-0x4b6000]==10,"ten-position limit retained");
    puts("allocator patch installation checks passed (isolated harness)");
    return 0;
}
