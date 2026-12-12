#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void check(int ok,const char *s){if(!ok){fprintf(stderr,"FAIL %s (%lu)\n",s,(unsigned long)GetLastError());exit(1);}}
void test_hook_invoke(void *,float *,float *,uintptr_t);
int main(int argc,char **argv){
    unsigned char *p,*owner; FILE *f; float pitch,roll;
    void (*adjust)(void *,float *,float *);
    uintptr_t hook;
    if(argc!=3)return 2;
    adjust=(void *)strtoul(argv[1],0,16);
    hook=strtoul(argv[2],0,16);
    check(VirtualAlloc((void *)0x403000,0x1000,MEM_COMMIT,PAGE_EXECUTE_READWRITE)!=0,"compare map");
    check(VirtualAlloc((void *)0x4ab000,0x1000,MEM_COMMIT,PAGE_EXECUTE_READWRITE)!=0,"movement resume map");
    check(VirtualAlloc((void *)0x610000,0x10000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)!=0,"name constants map");
    check(VirtualAlloc((void *)0x780000,0x10000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)!=0,"payload map");
    f=fopen("aircraft_attachment.bin","rb");check(f!=0,"open payload");check(fread((void *)0x78c000,1,0x3000,f)>0,"read payload");fclose(f);
    strcpy((char *)0x61202c,"a_lcs");strcpy((char *)0x611824,"j_lcs");
    /* Test stand-in for the game's name comparison, comparing four chars. */
    p=(void *)0x4036cf; {const unsigned char c[]={0x8b,0x44,0x24,0x04,0x8b,0x00,0x39,0x01,0x0f,0x95,0xc0,0x0f,0xb6,0xc0,0xc2,0x04,0x00};memcpy(p,c,sizeof c);}
    p=(void *)0x4ab118;p[0]=0xdd;p[1]=0xd8;p[2]=0xc3;
    owner=calloc(1,0x400);check(owner!=0,"owner");
    *(uint16_t *)(owner+0x280)=6;strcpy((char *)owner+4,"a_lcs");pitch=8;roll=-4;adjust(owner,&pitch,&roll);
    check(pitch==8 && roll==-4,"friendly LCS unchanged");
    *(uint16_t *)(owner+0x280)=14;strcpy((char *)owner+4,"j_lcs");pitch=8;roll=-4;adjust(owner,&pitch,&roll);
    check(pitch==8 && roll==-4,"enemy LCS unchanged");
    *(uint16_t *)(owner+0x280)=6;strcpy((char *)owner+4,"a_ptboat");pitch=8;roll=-4;adjust(owner,&pitch,&roll);
    check(pitch==2 && roll==-1,"small friendly ship damped");
    *(uint16_t *)(owner+0x280)=14;strcpy((char *)owner+4,"fleet_torpedo_boat");pitch=8;roll=-4;adjust(owner,&pitch,&roll);
    check(pitch==2 && roll==-1,"small enemy ship damped");
    strcpy((char *)owner+4,"fleet_yamato");pitch=8;roll=-4;adjust(owner,&pitch,&roll);
    check(pitch==2 && roll==-1,"large ship damped");
    *(uint16_t *)(owner+0x280)=12;pitch=8;roll=-4;adjust(owner,&pitch,&roll);
    check(pitch==8 && roll==-4,"non-ship unaffected");
    *(uint16_t *)(owner+0x280)=6;strcpy((char *)owner+4,"a_ptboat");pitch=8;roll=-4;test_hook_invoke(owner,&pitch,&roll,hook);
    check(pitch==2 && roll==-1,"movement hook dampens small ship");
    strcpy((char *)owner+4,"a_lcs");pitch=8;roll=-4;test_hook_invoke(owner,&pitch,&roll,hook);
    check(pitch==8 && roll==-4,"movement hook preserves LCS");
    puts("Ship rocking: friendly/enemy LCS unchanged; other ships damped.");return 0;
}
