#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned char gun_owner_test_memory[0x2000];
int install_ship_owner_probe(void);
static void check(int ok) { if(!ok) { fputs("Ship owner relocation failed\n",stderr); exit(1); } }
int main(int argc,char **argv) {
    static const unsigned offsets[]={0xd12,0x156f,0x1633,0x1691,0x16f1,0x1728,0x1794,0x1803,0x185a,0x190d};
    unsigned char original[0x2000],mask[0x2000]={0}; uint32_t replacement,actual; unsigned i,j; FILE *f;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0x275000,SEEK_SET) && fread(original,1,sizeof original,f)==sizeof original); fclose(f);
    memcpy(gun_owner_test_memory,original,sizeof original); gun_owner_test_memory[offsets[8]]^=1;
    check(!install_ship_owner_probe()); check(!memcmp(gun_owner_test_memory+offsets[0],original+offsets[0],4));
    memcpy(gun_owner_test_memory,original,sizeof original); check(install_ship_owner_probe());
    memcpy(&replacement,gun_owner_test_memory+offsets[0],4); check(replacement!=0x6b3e00);
    for(i=0;i<sizeof offsets/sizeof offsets[0];i++) {
        memcpy(&actual,gun_owner_test_memory+offsets[i],4); check(actual==replacement);
        for(j=0;j<4;j++) mask[offsets[i]+j]=1;
    }
    for(i=0;i<sizeof original;i++) if(!mask[i]) check(original[i]==gun_owner_test_memory[i]);
    puts("Ship owner registry relocation validated against baseline"); return 0;
}
