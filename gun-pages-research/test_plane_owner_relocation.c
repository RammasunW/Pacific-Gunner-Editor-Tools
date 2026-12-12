#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned char gun_plane_owner_test_memory[0x1000];
int install_plane_owner_probe(void);
void **gun_plane_owners(void);
static void check(int ok) { if(!ok) { fputs("Plane owner relocation failed\n",stderr); exit(1); } }
int main(int argc,char **argv) {
    static const unsigned offsets[]={0x2b6,0x40e,0x446,0x50e,0x55e,0x608,0x69d,0x6d7};
    unsigned char orig[0x1000],mask[0x1000]={0}; uint32_t replacement; unsigned i,j; FILE *f;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0x353000,SEEK_SET) && fread(orig,1,sizeof orig,f)==sizeof orig); fclose(f);
    memcpy(gun_plane_owner_test_memory,orig,sizeof orig); gun_plane_owner_test_memory[offsets[6]]^=1;
    check(!install_plane_owner_probe()); check(!memcmp(gun_plane_owner_test_memory+offsets[0],orig+offsets[0],4));
    memcpy(gun_plane_owner_test_memory,orig,sizeof orig); check(install_plane_owner_probe());
    for(i=0;i<sizeof offsets/sizeof offsets[0];i++) {
        memcpy(&replacement,gun_plane_owner_test_memory+offsets[i],4);
        check(replacement==(uint32_t)(uintptr_t)gun_plane_owners());
        for(j=0;j<4;j++) mask[offsets[i]+j]=1;
    }
    for(i=0;i<sizeof orig;i++) if(!mask[i]) check(orig[i]==gun_plane_owner_test_memory[i]);
    puts("Plane owner registry relocation validated against baseline"); return 0;
}
