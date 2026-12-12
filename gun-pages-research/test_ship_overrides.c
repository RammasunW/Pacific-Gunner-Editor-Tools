#include "extended_storage.h"
#include "../gun-variation-patch/station_registry.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct extended_gun_storage *allocator_routes_storage(void) { return 0; }
void ship_station_init_yaw(void *,int,float),ship_station_health(void *,int,float);
void ship_station_apply_yaw(void *,int,float),ship_station_transform(void *,int,const float *);
static void check(int ok) { if(!ok) { fputs("Ship station override differs from original\n",stderr); exit(1); } }
int main(void) {
    static unsigned char a[0x2d400],b[0x2d400];
    float m[16]={1,0,0,0,0,1,0,0,0,0,1,0,10,20,30,1}; int i;
    for(i=0;i<10;i++) {
        float *left=(float *)(a+0x2c8e0+i*0x11c),*right=(float *)(a+0x2c8e4+i*0x11c);
        *(float *)(a+0x2c888+i*0x11c)=10; *left=20; *right=30;
        *(float *)(a+0x2c890+i*0x11c)=2; *(float *)(a+0x2c894+i*0x11c)=3; *(float *)(a+0x2c898+i*0x11c)=4;
    }
    memcpy(b,a,sizeof a);
    for(i=0;i<10;i++) {
        station_init_yaw(a,i,2); ship_station_init_yaw(b,i,2);
        station_apply_yaw(a,i,3); ship_station_apply_yaw(b,i,3);
        station_sync_health(a,i,123); ship_station_health(b,i,123);
        station_sync_transform(a,i,m); ship_station_transform(b,i,m);
    }
    check(!memcmp(a,b,sizeof a));
    puts("Ship helper overrides match original operations for ten slots"); return 0;
}
