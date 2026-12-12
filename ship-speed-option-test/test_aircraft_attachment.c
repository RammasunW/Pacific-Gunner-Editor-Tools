#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { char name[64]; uint32_t ordinal; void *object; uint32_t state; } id_entry;
typedef struct { id_entry entries[256]; uint32_t count; } id_registry;
static void check(int ok,const char *s) { if (!ok) { fprintf(stderr,"FAIL %s (Windows error %lu)\n",s,(unsigned long)GetLastError()); exit(1); } }
int main(int argc,char **argv) {
    unsigned char *plane,*plane2,*ship,*shot,*shot2,*other,*game,*player,*manager,*p;
    id_registry *ids=(id_registry *)0x733e60;
    void *(*target)(uintptr_t,uintptr_t); int (*finish)(void *,int),(*ignore)(void *,void *);
    void (*track)(void *,void *),(*frame)(void *,void *),(*reset)(void);
    void (*transform)(void *,void *);
    void (*damage)(void *,void *,double);
    void (__attribute__((thiscall)) *finish_hook)(void *,int);
    uintptr_t sound;
    FILE *f;
    if(argc!=11) return 2;
    target=(void *)strtoul(argv[1],0,16); finish=(void *)strtoul(argv[2],0,16);
    track=(void *)strtoul(argv[3],0,16); ignore=(void *)strtoul(argv[4],0,16);
    frame=(void *)strtoul(argv[5],0,16); reset=(void *)strtoul(argv[6],0,16);
    transform=(void *)strtoul(argv[7],0,16);finish_hook=(void *)strtoul(argv[8],0,16);
    damage=(void *)strtoul(argv[9],0,16);sound=strtoul(argv[10],0,16);
    check(VirtualAlloc((void *)0x403000,0x1000,MEM_COMMIT,PAGE_EXECUTE_READWRITE)!=0,"game compare map");
    check(VirtualAlloc((void *)0x401000,0x2000,MEM_COMMIT,PAGE_EXECUTE_READWRITE)!=0,"audio helper map");
    check(VirtualAlloc((void *)0x4a5000,0x1000,MEM_COMMIT,PAGE_EXECUTE_READWRITE)!=0,"game remove map");
    check(VirtualAlloc((void *)0x690000,0x10000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)!=0,"game global map");
    check(VirtualAlloc((void *)0x6a0000,0x20000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)!=0,"existing payload map");
    check(VirtualAlloc((void *)0x730000,0x10000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)!=0,"identity map");
    check(VirtualAlloc((void *)0x780000,0x10000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)!=0,"new payload map");
    f=fopen("aircraft_attachment.bin","rb"); check(f!=0,"payload open"); check(fread((void *)0x78c000,1,0x4000,f)>0,"payload read"); fclose(f);
    /* String compare succeeds; the previous ship resolver returns a sentinel. */
    p=(void *)0x4036cf; p[0]=0x31;p[1]=0xc0;p[2]=0xc2;p[3]=4;p[4]=0;
    p=(void *)0x6af488; p[0]=0xb8;*(uint32_t *)(p+1)=0x12345678;p[5]=0xc3;
    p=(void *)0x4a5490; p[0]=0xff;p[1]=0x05;*(uint32_t *)(p+2)=0x78f000;p[6]=0xc2;p[7]=4;p[8]=0;
    p=(void *)0x6b0361; p[0]=0xff;p[1]=0x05;*(uint32_t *)(p+2)=0x78f004;p[6]=0xc3;
    { const unsigned char stub[]={0x8b,0x44,0x24,0x04,0xa3,0x0c,0xf0,0x78,0x00,0xff,0x05,0x08,0xf0,0x78,0x00,0xc2,0x04,0}; memcpy((void *)0x4a5540,stub,sizeof stub); }
    plane=calloc(1,0x3900); plane2=calloc(1,0x3900); ship=calloc(1,0x3900);
    shot=calloc(1,0x400);shot2=calloc(1,0x400);other=calloc(1,0x400);
    game=calloc(1,0x2d400);player=calloc(1,0xb400);manager=calloc(1,0x500);
    check(plane && plane2 && ship && shot && shot2 && other && game && player && manager,"allocations");
    { const unsigned char ctor[]={0x8b,0x44,0x24,0x04,0xa3,0x20,0xf0,0x78,0x00,0xc7,0x01,0x78,0x56,0x34,0x12,0xc2,0x08,0};
      const unsigned char audio[]={0x89,0x0d,0x14,0xf0,0x78,0x00,0x8b,0x44,0x24,0x04,0xa3,0x18,0xf0,0x78,0x00,0xff,0x05,0x1c,0xf0,0x78,0x00,0xc2,0x18,0};
      memcpy((void *)0x402c25,ctor,sizeof ctor);memcpy((void *)0x401ed8,audio,sizeof audio); }
    ((void (*)(void *))sound)(game);
    check(*(uint32_t *)0x78f01c==1 && *(uint32_t *)0x78f014==(uintptr_t)game && *(uint32_t *)0x78f018==0x12345678 && !strcmp(*(char **)0x78f020,"audio\\f_rico02.wav"),"impact sound uses correct path and game audio convention");
    p=(void *)sound; p[0]=0xff;p[1]=0x05;*(uint32_t *)(p+2)=0x78f010;p[6]=0xc3;
    *(uint32_t *)plane=*(uint32_t *)plane2=0x6117c8;
    *(uint16_t *)(plane+0x280)=*(uint16_t *)(plane2+0x280)=12;
    *(uint16_t *)(plane+0x282)=*(uint16_t *)(plane2+0x282)=1;
    strcpy(ids->entries[0].name,"plane_one"); ids->entries[0].object=plane; ids->entries[0].state=2;
    strcpy(ids->entries[1].name,"plane_two"); ids->entries[1].object=plane2; ids->entries[1].state=2;
    strcpy(ids->entries[2].name,"ship_one"); ids->entries[2].object=ship; ids->entries[2].state=2; ids->count=3;
    strcpy((char *)0x6b3e40+64,"plane_one"); strcpy((char *)0x6b3e40+128,"plane_two");
    strcpy((char *)0x6b3e40+192,"ship_one"); strcpy((char *)0x6b3e40+256,"missing");
    check(target(0x1000+0xd4,0x1000)==plane,"resolve first aircraft ID");
    check(target(0x1000+2*0xd4,0x1000)==plane2,"resolve second aircraft ID");
    check(target(0x1000+3*0xd4,0x1000)==(void *)0x12345678,"ships use original resolver");
    check(target(0x1000+4*0xd4,0x1000)==(void *)0x12345678,"unknown IDs use original resolver");
    ids->entries[0].state=3;check(target(0x1000+0xd4,0x1000)==(void *)0x12345678,"destroyed aircraft not resolved");ids->entries[0].state=2;
    check(finish(plane,0)==1 && finish(plane,2)==1 && finish(plane2,1)==1,"register multiple stations");
    finish_hook(plane2,4);
    check(finish(ship,3)==0,"ship finish uses original path");
    *(uint32_t *)(game+0x1c8)=(uintptr_t)player;
    *(uint32_t *)0x699bc4=(uintptr_t)game;
    *(float *)(plane+0x2c4)=70.0f;*(float *)(shot+0x2c8)=6.0f;
    *(int *)(player+0xb328)=0;damage(plane,shot,80.0);
    check(*(uint32_t *)0x78f008==1 && *(uint32_t *)0x78f010==1 && *(float *)0x78f00c==6.0f,"selected aircraft hit triggers camera and impact sound");
    damage(plane,shot,70.0);check(*(uint32_t *)0x78f008==1 && *(uint32_t *)0x78f010==1,"no feedback without health loss");
    *(int *)(player+0xb328)=1;damage(plane,shot,80.0);check(*(uint32_t *)0x78f008==1 && *(uint32_t *)0x78f010==1,"no feedback for unselected aircraft");
    *(uint16_t *)(shot+0x280)=*(uint16_t *)(shot2+0x280)=*(uint16_t *)(other+0x280)=4;
    *(int *)(player+0xb328)=0;track(shot,game);*(int *)(player+0xb328)=1;track(shot2,game);
    check(ignore(plane,shot) && ignore(shot,plane),"own shot protected in both orders");
    check(ignore(plane2,shot2) && !ignore(plane,shot2) && ignore(plane2,shot),"own shots and selected plane protection");
    track(shot2,game); *(int *)(player+0xb328)=4; track(shot2,game); check(ignore(plane2,shot2),"finish hook uses actual owner and slot");
    *(int *)(player+0xb328)=3;track(other,game);check(!ignore(plane,other),"other station friendly fire");
    *(int *)(player+0xb328)=0;check(ignore(plane,other) && ignore(other,plane),"selected plane ignores incoming player projectile in both orders");
    *(uint16_t *)(other+0x280)=17;check(!ignore(plane,other),"selected plane can be hit by enemy ammunition");
    *(uint16_t *)(other+0x280)=4;*(int *)(player+0xb328)=1;check(!ignore(plane,other),"unselected plane retains friendly fire");
    transform(plane,game);check(*(uint32_t *)0x78f004==2 && *(float *)(game+0x2c894)==2.0f && *(float *)(game+0x2c894+2*0x11c)==2.0f,"all aircraft stations follow owner");
    *(uint32_t *)(manager+4)=(uintptr_t)plane;*(uint32_t *)(manager+8)=(uintptr_t)plane2;
    *(uint32_t *)(manager+12)=(uintptr_t)shot;*(uint32_t *)(manager+16)=(uintptr_t)shot2;*(uint32_t *)(manager+0x4b4)=4;
    *(float *)(plane+0x2c4)=75;*(float *)(plane2+0x2c4)=42;frame(manager,game);
    check(*(float *)(game+0x2c8f8)==75 && *(float *)(game+0x2c8f8+2*0x11c)==75 && *(float *)(game+0x2c8f8+0x11c)==42,"station health for multiple owners");
    *(uint32_t *)(manager+4)=0;frame(manager,game);check(*(uint32_t *)0x78f000==2,"all stations removed for missing owner");
    reset();check(!ignore(plane2,shot2),"reset clears shot ownership");
    puts("Aircraft attachment resolution, ownership, health, and cleanup checks passed.");
    return 0;
}
