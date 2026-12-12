#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int prepare_ship_owner_limits(unsigned char *,size_t);
static void check(int ok) { if(!ok) { fputs("Ship owner limit plan failed\n",stderr); exit(1); } }
int main(int argc,char **argv) {
    static const unsigned offsets[]={0x534,0x616,0x6c3,0x70d,0x722,0x86a,0x907,0x120a,0x122e,0x1237,0x127b,0x12ab};
    static const unsigned char values[]={0x13,0x14,0x14,0x14,0x13,0x50,0x13,0x14,0x13,0x13,0x13,0x14};
    unsigned char original[0x2000],data[0x2000],mask[0x2000]={0}; unsigned i; FILE *f;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0x276000,SEEK_SET) && fread(original,1,sizeof original,f)==sizeof original); fclose(f);
    memcpy(data,original,sizeof data); data[offsets[11]]^=1;
    check(!prepare_ship_owner_limits(data,sizeof data)); check(data[offsets[0]]==original[offsets[0]]);
    memcpy(data,original,sizeof data); check(prepare_ship_owner_limits(data,sizeof data));
    for(i=0;i<sizeof offsets/sizeof offsets[0];i++) { check(data[offsets[i]]==values[i]); mask[offsets[i]]=1; }
    for(i=0;i<sizeof original;i++) if(!mask[i]) check(data[i]==original[i]);
    puts("Ship 20-owner bounds plan validated against baseline"); return 0;
}
