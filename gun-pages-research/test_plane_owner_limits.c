#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int prepare_plane_owner_limits(unsigned char *,size_t);
static void check(int ok) { if(!ok) { fputs("Plane owner limit plan failed\n",stderr); exit(1); } }
int main(int argc,char **argv) {
    static const unsigned offsets[]={0x2c3,0x408,0x508,0x558,0x602,0x6fd};
    static const unsigned char values[]={0x50,0x13,0x13,0x13,0x13,0x14};
    unsigned char original[0x1000],data[0x1000],mask[0x1000]={0}; unsigned i; FILE *f;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0x353000,SEEK_SET) && fread(original,1,sizeof original,f)==sizeof original); fclose(f);
    memcpy(data,original,sizeof data); data[offsets[5]]^=1;
    check(!prepare_plane_owner_limits(data,sizeof data)); check(data[offsets[0]]==original[offsets[0]]);
    memcpy(data,original,sizeof data); check(prepare_plane_owner_limits(data,sizeof data));
    for(i=0;i<sizeof offsets/sizeof offsets[0];i++) { check(data[offsets[i]]==values[i]); mask[offsets[i]]=1; }
    for(i=0;i<sizeof original;i++) if(!mask[i]) check(data[i]==original[i]);
    puts("Plane 20-owner bounds plan validated against baseline"); return 0;
}
