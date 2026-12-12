#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void check(int ok,const char *s) { if (!ok) { fprintf(stderr,"FAIL %s (%lu)\n",s,(unsigned long)GetLastError()); exit(1); } }
int main(int argc,char **argv) {
    void (*reset)(void)=(void *)0x6aec87;
    const char *(*record)(char *,uintptr_t,uintptr_t)=(void *)0x6aef87;
    int (*bind)(void *,uintptr_t,uintptr_t)=(void *)0x6af9c2;
    void *(*target)(uintptr_t,uintptr_t);
    unsigned char *plane,*p;
    char plane_event[]=" id=plane_one\n", gun_event[]=" attach_to=plane_one gun_type=3_inch\n";
    FILE *f;
    if(argc!=2) return 2;
    target=(void *)strtoul(argv[1],0,16);
    check(VirtualAlloc((void *)0x403000,0x1000,MEM_COMMIT,PAGE_EXECUTE_READWRITE)!=0,"compare map");
    { unsigned a; for (a=0x6a0000;a<0x790000;a+=0x10000) {
        if (!VirtualAlloc((void *)a,0x10000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)) {
            MEMORY_BASIC_INFORMATION mi; VirtualQuery((void *)a,&mi,sizeof mi);
            fprintf(stderr,"address=%x state=%lx\n",a,(unsigned long)mi.State); return 1;
        }
    } }
    f=fopen("game/PacificGunner-aircraft-impact-test.exe","rb");check(f!=0,"executable open");
    check(!fseek(f,0x275000,SEEK_SET),"seek section");check(fread((void *)0x6ae000,1,0xdf000,f)==0xdf000,"load section");fclose(f);
    p=(void *)0x4036cf;p[0]=0x31;p[1]=0xc0;p[2]=0xc2;p[3]=4;p[4]=0;
    plane=calloc(1,0x3900);check(plane!=0,"plane");*(uint32_t *)plane=0x6117c8;*(uint16_t *)(plane+0x280)=12;
    reset(); record(plane_event,0x1000,0x1000); record(gun_event,0x1000,0x1000+0xd4);
    check(strstr(plane_event,"id=")==0 && strstr(gun_event,"attach_to=")==0,"options parsed");
    check(target(0x1000+0xd4,0x1000)==(void *)-1,"unspawned aircraft is rejected");
    check(bind(plane,0x1000,0x1000)==0,"aircraft ID bound to spawn event");
    check(target(0x1000+0xd4,0x1000)==plane,"command resolves bound aircraft");
    puts("Real command parser, aircraft ID binding and attachment resolution passed.");
    return 0;
}
