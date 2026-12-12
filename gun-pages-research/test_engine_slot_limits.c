#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int prepare_engine_slot_limits(unsigned char *,size_t);
static void check(int ok) { if(!ok) { fputs("Engine slot limit plan failed\n",stderr); exit(1); } }
int main(int argc,char **argv) {
    static const unsigned offsets[]={0x7d0,0xd4b};
    unsigned char original[0x1000],data[0x1000],mask[0x1000]={0}; unsigned i; FILE *f;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0xb6000,SEEK_SET) && fread(original,1,sizeof original,f)==sizeof original); fclose(f);
    memcpy(data,original,sizeof data); data[offsets[1]]^=1;
    check(!prepare_engine_slot_limits(data,sizeof data)); check(data[offsets[0]]==original[offsets[0]]);
    memcpy(data,original,sizeof data); check(prepare_engine_slot_limits(data,sizeof data));
    for(i=0;i<2;i++) { check(data[offsets[i]]==20); mask[offsets[i]]=1; }
    for(i=0;i<sizeof original;i++) if(!mask[i]) check(data[i]==original[i]);
    puts("Engine 20-slot limit plan validated against baseline"); return 0;
}
