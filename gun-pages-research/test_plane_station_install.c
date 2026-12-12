#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned char gun_plane_station_test_memory[0x1000];
int install_plane_station_probe(void);
void plane_station_transform(void) {} void route_station_ebx_to_eax(void) {}
static void check(int ok) { if(!ok) { fputs("Plane station installer failed\n",stderr); exit(1); } }
int main(int argc,char **argv) {
    unsigned char orig[0x1000],mask[0x1000]={0}; int32_t rel; unsigned i; FILE *f;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0x353000,SEEK_SET) && fread(orig,1,sizeof orig,f)==sizeof orig); fclose(f);
    memcpy(gun_plane_station_test_memory,orig,sizeof orig); gun_plane_station_test_memory[0x6ea]^=1;
    check(!install_plane_station_probe()); check(gun_plane_station_test_memory[0x41e]==orig[0x41e]);
    memcpy(gun_plane_station_test_memory,orig,sizeof orig); check(install_plane_station_probe());
    check(gun_plane_station_test_memory[0x41e]==0xe9 && gun_plane_station_test_memory[0x6ea]==0xe8 && gun_plane_station_test_memory[0x6ef]==0x90);
    memcpy(&rel,gun_plane_station_test_memory+0x41f,4); check((uintptr_t)(0x78c41eu+5+rel)==(uintptr_t)plane_station_transform);
    memcpy(&rel,gun_plane_station_test_memory+0x6eb,4); check((uintptr_t)(0x78c6eau+5+rel)==(uintptr_t)route_station_ebx_to_eax);
    for(i=0;i<5;i++) mask[0x41e + i]=1;
    for(i=0;i<6;i++) mask[0x6ea+i]=1;
    for(i=0;i<sizeof orig;i++) if(!mask[i]) check(orig[i]==gun_plane_station_test_memory[i]);
    puts("Plane station patch table validated against baseline"); return 0;
}
