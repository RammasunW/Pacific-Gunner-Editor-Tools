#include "extended_station_ops.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int init(void *p,void *c) { (void)c; (void)p; return 1; }
static void done(void *p,void *c) { (void)p; (void)c; }
static void check(int ok) { if(!ok) { fputs("Extended station operation failed\n",stderr); exit(1); } }
int main(void) {
    static struct extended_gun_storage storage;
    static unsigned char game[0x2d3a0],snapshot[sizeof game];
    struct gun_lifecycle lifecycle={init,done,init,done,0};
    float m[16]={1,0,0,0,0,1,0,0,0,0,1,0,10,20,30,1}; int id;
    check(gun_storage_init(&storage,&lifecycle));
    for(id=0;id<20;id++) {
        unsigned char *p=gun_storage_station(&storage,game,id);
        float *aim=(float *)(p+0x10),*left=(float *)(p+0x68),*right=(float *)(p+0x6c);
        *aim=10; *left=20; *right=30;
        check(gun_station_init_yaw(&storage,game,id,2));
        check(*aim==8 && *left==28 && *right==38);
        check(gun_station_apply_yaw(&storage,game,id,3));
        check(*aim==5 && *left==25 && *right==35);
        check(gun_station_set_health(&storage,game,id,123)); check(*(float *)(p+0x80)==123);
        check(gun_station_set_plane_offset(&storage,game,id));
        check(gun_station_sync_transform(&storage,game,id,m));
        check(((float *)p)[0]==10 && ((float *)p)[1]==22 && ((float *)p)[2]==30);
        check(!memcmp(p+0x28,m,sizeof m));
    }
    memcpy(snapshot,game,sizeof game);
    check(!gun_station_set_health(&storage,game,20,55));
    check(!gun_station_sync_transform(&storage,game,-1,m));
    check(!gun_station_sync_transform(&storage,game,10,0));
    check(!memcmp(snapshot,game,sizeof game));
    gun_storage_destroy(&storage);
    check(!gun_station_set_health(&storage,game,10,55));
    puts("Ship and plane station operations passed for all 20 slots"); return 0;
}
