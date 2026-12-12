#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned char gun_twenty_test_player[0x3000],gun_twenty_test_engine[0x1000],gun_twenty_test_ship[0x2000],gun_twenty_test_plane[0x1000];
unsigned char gun_twenty_test_defeat[4];
void gun_twenty_arm(void),gun_twenty_enable_when_ready(void),gun_twenty_test_reset(void);
#ifdef GUN_RADAR_ALL_20
static int radar_installs;
int validate_radar_all(void) { return 1; }
int install_radar_all(void) { radar_installs++; return 1; }
#endif
static void check(int ok) { if(!ok) { fputs("20-slot activation failed\n",stderr); exit(1); } }
static void read_at(FILE *f,long at,void *p,size_t n) { check(!fseek(f,at,SEEK_SET) && fread(p,1,n,f)==n); }
int main(int argc,char **argv) {
    FILE *f; unsigned char original;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    read_at(f,0xb3000,gun_twenty_test_player,sizeof gun_twenty_test_player);
    read_at(f,0xb6000,gun_twenty_test_engine,sizeof gun_twenty_test_engine);
    read_at(f,0x276000,gun_twenty_test_ship,sizeof gun_twenty_test_ship);
    read_at(f,0x353000,gun_twenty_test_plane,sizeof gun_twenty_test_plane);
    read_at(f,0xa3eb3,gun_twenty_test_defeat,sizeof gun_twenty_test_defeat); fclose(f);
    original=gun_twenty_test_plane[0x6fd]; gun_twenty_test_plane[0x6fd]^=1;
    gun_twenty_arm(); gun_twenty_enable_when_ready();
    check(gun_twenty_test_engine[0xd4b]==10 && gun_twenty_test_player[0x265]==10);
    check(gun_twenty_test_defeat[3]==10);
    gun_twenty_test_plane[0x6fd]=original; gun_twenty_test_reset();
    gun_twenty_arm(); gun_twenty_enable_when_ready();
    check(gun_twenty_test_engine[0xd4b]==20 && gun_twenty_test_engine[0x7d0]==20);
    check(gun_twenty_test_player[0x265]==20 && gun_twenty_test_player[0x304]==19);
    check(gun_twenty_test_ship[0x616]==20 && gun_twenty_test_plane[0x6fd]==20);
    check(gun_twenty_test_defeat[3]==20);
#ifdef GUN_RADAR_ALL_20
    check(radar_installs==1);
#endif
    gun_twenty_enable_when_ready(); check(gun_twenty_test_engine[0xd4b]==20);
    puts("20-slot activation stages and validates all five regions"); return 0;
}
