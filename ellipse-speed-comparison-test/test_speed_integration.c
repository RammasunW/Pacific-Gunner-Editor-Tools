#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void test_parse_hook(char *,uintptr_t,uintptr_t,uintptr_t);
void test_bind_hook(void *,uintptr_t,uintptr_t,uintptr_t);
void test_vector_hook(void *,float *,uintptr_t);
void test_finish_hook(void *,uintptr_t,uintptr_t,uintptr_t);
static void check(int ok,const char *s){if(!ok){fprintf(stderr,"FAIL %s (%lu)\n",s,(unsigned long)GetLastError());exit(1);}}
static uintptr_t sym(char **argv,int n){return (uintptr_t)strtoul(argv[n],0,16);}
int main(int argc,char **argv){
    uintptr_t base=0x1000; unsigned a; FILE *f; unsigned char *p,*ship,*ship2,*ship3,*manager,*plane,*shot,*game,*player;
    char turn[]=" id=boat move=ellipse center_x=0 center_z=0 radius_x=1200 radius_z=800 direction=positive speed=2\n";
    char gun[]=" speed=8 gun_type=40_mm move=ellipse center_x=0 center_z=0 radius_x=1200 radius_z=800 direction=positive\n";
    char invalid[]=" speed=-1 move=ellipse center_x=0 center_z=0 radius_x=1200 radius_z=800 direction=positive\n";
    float v[3];
    void (*reset)(void);const char *(*record)(char *,uintptr_t,uintptr_t);
    int (*guard)(void *,void *,void *);
    if(argc!=11)return 2;
    reset=(void *)sym(argv,1); record=(void *)0x6aef87;guard=(void *)sym(argv,8);
    check(VirtualAlloc((void *)0x4ab000,0x1000,MEM_COMMIT,PAGE_EXECUTE_READWRITE)!=0,"resume map");
    check(VirtualAlloc((void *)0x403000,0x1000,MEM_COMMIT,PAGE_EXECUTE_READWRITE)!=0,"name comparison map");
    check(VirtualAlloc((void *)0x690000,0x10000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)!=0,"game globals map");
    for(a=0x6a0000;a<0x7a0000;a+=0x10000)check(VirtualAlloc((void *)a,0x10000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)!=0,"payload map");
    f=fopen("game/PacificGunner-ellipse-speed-test.exe","rb");check(f!=0,"executable open");check(!fseek(f,0x275000,SEEK_SET),"section seek");
    check(fread((void *)0x6ae000,1,0xe6000,f)==0xe6000,"section load");fclose(f);
    /* Stand in for the original append, registration, attachment and guard. */
    {uintptr_t stubs[]={0x6ae1da,0x6ae28d,0x6ae2b3,0x6ae2d9,0x6ae0ca};unsigned i;
     for(i=0;i<5;++i){p=(void *)stubs[i];p[0]=0xc2;p[1]=4;p[2]=0;}}
    p=(void *)0x6afb40;p[0]=0xb8;p[1]=1;p[2]=p[3]=p[4]=0;p[5]=0xc3;
    p=(void *)0x4ab4e5;p[0]=0xc3;
    p=(void *)0x4036cf;p[0]=0x31;p[1]=0xc0;p[2]=0xc2;p[3]=4;p[4]=0;
    ship=calloc(1,0x500);ship2=calloc(1,0x500);ship3=calloc(1,0x500);manager=calloc(1,0x500);
    plane=calloc(1,0x500);shot=calloc(1,0x500);game=calloc(1,0x500);player=calloc(1,0xb400);
    check(ship && ship2 && ship3 && manager && plane && shot && game && player,"objects");
    *(uint16_t *)(ship+0x280)=6;*(uint16_t *)(ship2+0x280)=14;*(uint16_t *)(ship3+0x280)=6;
    reset();((void (*)(void))0x6aec87)();
    test_parse_hook(turn,base,base,sym(argv,2));
    check(!strstr(turn,"speed=") && strstr(turn,"id=boat") && *record(turn,base,base)=='\n',"speed parser composes with real ID and movement parser");
    test_parse_hook(gun,base,base+0xd4,sym(argv,2));
    ((void (*)(char *,uintptr_t,uintptr_t))0x6aedb4)(gun,base,base+0xd4);
    check(!strstr(gun,"speed=") && ((int (*)(uintptr_t,uintptr_t))0x6aef54)(base+0xd4,base)==3 && *record(gun,base,base+0xd4)=='\n',"gun parser composes with real weapon and movement parsers");
    test_parse_hook(invalid,base,base+2*0xd4,sym(argv,2));*(uintptr_t *)(manager+0x0c)=base;
    check(!guard(manager,(void *)(base+2*0xd4),0) && guard(manager,(void *)base,0),"invalid spawn rejected and valid spawn allowed");
    test_bind_hook(ship,base,base,sym(argv,3));v[0]=1;v[1]=3;v[2]=-2;test_vector_hook(ship,v,sym(argv,6));
    check(v[0]==2 && v[1]==3 && v[2]==-4,"ordinary friend: actual bind and movement hooks");
    test_bind_hook(ship2,base+0xd4,base,sym(argv,4));v[0]=1;v[1]=3;v[2]=-2;test_vector_hook(ship2,v,sym(argv,6));
    check(v[0]==8 && v[1]==3 && v[2]==-16,"ordinary enemy: actual bind and movement hooks");
    test_bind_hook(ship3,base+0xd4,base,sym(argv,5));v[0]=1;v[1]=3;v[2]=-2;test_vector_hook(ship3,v,sym(argv,6));
    check(v[0]==8 && v[1]==3 && v[2]==-16,"gun entity: actual bind and movement hooks");
    test_finish_hook(ship,base+0xd4,base,sym(argv,7));v[0]=1;v[1]=3;v[2]=-2;test_vector_hook(ship,v,sym(argv,6));
    check(v[0]==8 && v[1]==3 && v[2]==-16,"attached gun applies an explicit speed to ship");
    *(uint32_t *)plane=0x6117c8;*(uint16_t *)(plane+0x280)=12;*(uint16_t *)(shot+0x280)=4;
    *(uintptr_t *)0x699bc4=(uintptr_t)game;*(uintptr_t *)(game+0x1c8)=(uintptr_t)player;*(int *)(player+0xb328)=2;
    test_finish_hook(plane,base+0xd4,base,sym(argv,7));
    ((void (*)(void *,void *))sym(argv,9))(shot,game);*(int *)(player+0xb328)=0;
    check(((int (*)(void *,void *))sym(argv,10))(plane,shot),"aircraft gun attachment and self-shot protection preserved");
    reset();v[0]=1;v[1]=3;v[2]=-2;test_vector_hook(ship,v,sym(argv,6));check(v[0]==1 && v[1]==3 && v[2]==-2,"reset restores default");
    puts("Real parser and injected ship speed hooks passed integration checks.");return 0;
}
