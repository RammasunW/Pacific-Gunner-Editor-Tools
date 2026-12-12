#include "extended_station_ops.h"

/* Offsets below are relative to a station, not to the enclosing game object.
 * Copy vectors before writing: a caller is allowed to pass a station matrix. */
static unsigned char *record(struct extended_gun_storage *s,void *game,int id) {
    return (unsigned char *)gun_storage_station(s,game,id);
}
int gun_station_set_health(struct extended_gun_storage *s,void *game,int id,float value) {
    unsigned char *p=record(s,game,id); if(!p) return 0;
    *(float *)(p+0x80)=value; return 1;
}
int gun_station_init_yaw(struct extended_gun_storage *s,void *game,int id,float yaw) {
    unsigned char *p=record(s,game,id); float *aim,*left,*right;
    if(!p) return 0;
    aim=(float *)(p+0x10); left=(float *)(p+0x68); right=(float *)(p+0x6c);
    *aim-=yaw; *left+=*aim; *right+=*aim; return 1;
}
int gun_station_apply_yaw(struct extended_gun_storage *s,void *game,int id,float yaw) {
    unsigned char *p=record(s,game,id); if(!p) return 0;
    *(float *)(p+0x10)-=yaw; *(float *)(p+0x68)-=yaw; *(float *)(p+0x6c)-=yaw; return 1;
}
int gun_station_sync_transform(struct extended_gun_storage *s,void *game,int id,const float *matrix) {
    unsigned char *p=record(s,game,id); float m[16],offset[3],world[3]; unsigned i;
    if(!p || !matrix) return 0;
    for(i=0;i<16;i++) m[i]=matrix[i];
    for(i=0;i<3;i++) offset[i]=((float *)(p+0x18))[i];
    for(i=0;i<3;i++) world[i]=offset[0]*m[i]+offset[1]*m[4+i]+offset[2]*m[8+i]+m[12+i];
    for(i=0;i<3;i++) ((float *)p)[i]=world[i];
    for(i=0;i<16;i++) ((float *)(p+0x28))[i]=m[i];
    return 1;
}
int gun_station_set_plane_offset(struct extended_gun_storage *s,void *game,int id) {
    unsigned char *p=record(s,game,id); float *offset; if(!p) return 0;
    offset=(float *)(p+0x18); offset[0]=0.0f; offset[1]=2.0f; offset[2]=0.0f; return 1;
}
