#include "extended_storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void *owners[20];
static struct extended_gun_storage storage;
void **gun_plane_owners(void) { return owners; }
struct extended_gun_storage *allocator_routes_storage(void) { return &storage; }
void plane_station_transform(void *,void *);
static int init(void *p,void *c) { (void)p; (void)c; return 1; }
static void done(void *p,void *c) { (void)p; (void)c; }
static void check(int ok) { if(!ok) { fputs("Plane station transform failed\n",stderr); exit(1); } }
int main(void) {
    static unsigned char game[0x2d400],plane[0x200];
    float m[16]={1,0,0,0,0,1,0,0,0,0,1,0,10,20,30,1};
    struct gun_lifecycle ops={init,done,init,done,0}; unsigned char *p; int i;
    check(gun_storage_init(&storage,&ops));
    memcpy(plane+0xc4,m,sizeof m); owners[3]=plane; owners[9]=plane; owners[19]=plane;
    plane_station_transform(plane,game);
    for(i=0;i<10;i++) {
        p=game+0x2c878+i*0x11c;
        if(i==3 || i==9) {
            check(((float *)p)[0]==10 && ((float *)p)[1]==22 && ((float *)p)[2]==30);
            check(((float *)(p+0x18))[1]==2 && !memcmp(p+0x28,m,sizeof m));
        } else check(((float *)p)[0]==0 && ((float *)p)[1]==0);
    }
    p=gun_storage_station(&storage,game,19);
    check(((float *)p)[0]==10 && ((float *)p)[1]==22 && ((float *)p)[2]==30);
    check(((float *)(p+0x18))[1]==2 && !memcmp(p+0x28,m,sizeof m));
    gun_storage_destroy(&storage);
    puts("Aircraft station transform checks passed"); return 0;
}
