#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int prepare_extended_player_limits(unsigned char *,size_t);
static void check(int ok) { if(!ok) { fputs("Player limits check failed\n",stderr); exit(1); } }
int main(int argc,char **argv) {
    static const unsigned offsets[]={0x04c,0x265,0x304,0x371,0xf7f,0xfbe,0x298a};
    static const unsigned char values[]={20,20,19,19,20,20,20};
    unsigned char data[0x3000],original[0x3000],mask[0x3000]={0}; FILE *f; unsigned i;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0xb3000,SEEK_SET) && fread(data,1,sizeof data,f)==sizeof data); fclose(f);
    memcpy(original,data,sizeof data); data[offsets[6]]^=1;
    check(!prepare_extended_player_limits(data,sizeof data));
    check(data[offsets[0]]==original[offsets[0]]);
    memcpy(data,original,sizeof data); check(prepare_extended_player_limits(data,sizeof data));
    for(i=0;i<sizeof offsets/sizeof offsets[0];i++) { check(data[offsets[i]]==values[i]); mask[offsets[i]]=1; }
    for(i=0;i<sizeof data;i++) if(!mask[i]) check(data[i]==original[i]);
    puts("Player 20-slot limit plan validated against baseline"); return 0;
}
