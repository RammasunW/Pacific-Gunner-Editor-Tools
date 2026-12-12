#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned char gun_radar_all_test_memory[0x2000];
int validate_radar_all(void),install_radar_all(void);
void radar_position_getter(void) {} void radar_activity_getter(void) {} void radar_ammo_getter(void) {}
void route_hud_station_edi(void) {} void route_hud_station_ecx(void) {} void route_station_edi(void) {} void route_station_ecx(void) {}
void radar_vector_edx(void) {} void radar_vector_ecx(void) {} void radar_vector_x(void) {} void radar_vector_z(void) {}
void radar_digit_width_hook(void) {}
static void check(int ok) { if(!ok) { fputs("20-position radar install failed\n",stderr); exit(1); } }
static void put_call(unsigned at,void (*fn)(void),int nop) {
    unsigned char *p=gun_radar_all_test_memory+(at-0x47a000u); int32_t rel=(int32_t)((uintptr_t)fn-at-5);
    p[0]=0xe8; memcpy(p+1,&rel,4); if(nop) p[5]=0x90;
}
int main(int argc,char **argv) {
    static const unsigned vec[]={0x857,0xa09,0xa2d,0xa59,0x1ad0,0x1b0c};
    static const unsigned loops[]={0x828,0x9d0,0x1aa0};
    static const unsigned calls[]={0x83d,0x1ab5,0x1b4a,0x1b69,0x1b77};
    unsigned char before[0x2000],mask[0x2000]={0}; size_t i,j; FILE *f;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0x7a000,SEEK_SET) && fread(gun_radar_all_test_memory,1,sizeof gun_radar_all_test_memory,f)==sizeof gun_radar_all_test_memory); fclose(f);
    put_call(0x47a83d,radar_position_getter,0); put_call(0x47bab5,radar_activity_getter,0); put_call(0x47bb4a,radar_ammo_getter,0);
    put_call(0x47bb69,route_hud_station_edi,1); put_call(0x47bb77,route_hud_station_ecx,1);
    memcpy(before,gun_radar_all_test_memory,sizeof before); check(validate_radar_all());
    gun_radar_all_test_memory[0x1b0c]^=1; check(!install_radar_all()); check(gun_radar_all_test_memory[0x857]==before[0x857]);
    memcpy(gun_radar_all_test_memory,before,sizeof before); check(install_radar_all());
    for(i=0;i<6;i++) { check(gun_radar_all_test_memory[vec[i]]==0xe8); for(j=0;j<7;j++) mask[vec[i]+j]=1; }
    for(i=0;i<3;i++) { check(gun_radar_all_test_memory[loops[i]+3]==20); mask[loops[i]+3]=1; }
    for(i=0;i<5;i++) for(j=0;j<(i<3?5:6);j++) mask[calls[i]+j]=1;
    check(gun_radar_all_test_memory[0x1c22]==0xe8);
    for(j=0;j<5;j++) mask[0x1c22+j]=1;
    for(i=0;i<sizeof before;i++) if(!mask[i]) check(before[i]==gun_radar_all_test_memory[i]);
    puts("20-position radar installer validates existing hooks and patches only intended bytes"); return 0;
}
