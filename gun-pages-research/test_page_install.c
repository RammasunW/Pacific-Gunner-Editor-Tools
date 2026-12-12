#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned char gun_page_test_memory[0x1000],gun_getter_test_memory[0x1000];
int install_hud_page_probe(void),install_getter_probe(void);
void hud_activity_getter(void) {} void hud_ammo_getter(void) {} void hud_selected_compare(void) {}
void route_weapon_eax(void) {} void route_station_ecx(void) {}
static void check(int ok) { if(!ok) { fputs("Page installer check failed\n",stderr); exit(1); } }
static void verify(unsigned char *mem,const unsigned char *original,uint32_t base,
                   const uint32_t *sites,const unsigned *length,void (**routes)(void),unsigned count) {
    unsigned char mask[0x1000]={0}; unsigned i,j;
    for(i=0;i<count;i++) {
        unsigned pos=sites[i]-base; int32_t rel;
        check(mem[pos]==0xe8); memcpy(&rel,mem+pos+1,4);
        check((uintptr_t)(sites[i]+5+rel)==(uintptr_t)routes[i]);
        if(length[i]==6) check(mem[pos+5]==0x90);
        for(j=0;j<length[i];j++) mask[pos+j]=1;
    }
    for(i=0;i<0x1000;i++) if(!mask[i]) check(original[i]==mem[i]);
}
int main(int argc,char **argv) {
    const uint32_t ps[]={0x47b01f,0x47b03a,0x47b257}, gs[]={0x4b6ac0,0x4b6ba5};
    const unsigned pl[]={5,5,6},gl[]={6,6};
    void (*pr[])(void)={hud_activity_getter,hud_ammo_getter,hud_selected_compare};
    void (*gr[])(void)={route_weapon_eax,route_station_ecx};
    unsigned char p[0x1000],g[0x1000]; FILE *f;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0x7b000,SEEK_SET) && fread(p,1,sizeof p,f)==sizeof p);
    check(!fseek(f,0xb6000,SEEK_SET) && fread(g,1,sizeof g,f)==sizeof g); fclose(f);
    memcpy(gun_page_test_memory,p,sizeof p); gun_page_test_memory[0x257]^=1;
    check(!install_hud_page_probe()); check(gun_page_test_memory[0x01f]==p[0x01f]);
    memcpy(gun_getter_test_memory,g,sizeof g); gun_getter_test_memory[0xba5]^=1;
    check(!install_getter_probe()); check(gun_getter_test_memory[0xac0]==g[0xac0]);
    memcpy(gun_page_test_memory,p,sizeof p); memcpy(gun_getter_test_memory,g,sizeof g);
    check(install_hud_page_probe() && install_getter_probe());
    verify(gun_page_test_memory,p,0x47b000,ps,pl,pr,3);
    verify(gun_getter_test_memory,g,0x4b6000,gs,gl,gr,2);
    puts("Page and getter patch installation checks passed"); return 0;
}
