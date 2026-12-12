#include <stdint.h>
#include <stddef.h>

#define SPEED_EVENTS 4096
#define SPEED_OBJECTS 300

typedef struct { void *object; float factor; } speed_binding;
static float speed_events[SPEED_EVENTS];
/* 0 = omitted, 1 = valid, 2 = invalid. */
static unsigned char speed_state[SPEED_EVENTS];
static speed_binding speed_objects[SPEED_OBJECTS];
static unsigned speed_overflow;
unsigned ship_speed_parse_errors, ship_speed_binding_errors;

static int ordinal_for(uintptr_t event, uintptr_t begin, unsigned *ordinal) {
    uintptr_t d;
    if ((!begin && event) || event<begin) return 0;
    d=event-begin;
    if (d%0xd4 || d/0xd4>=SPEED_EVENTS) return 0;
    *ordinal=(unsigned)(d/0xd4); return 1;
}
void ship_speed_reset(void) {
    unsigned i;
    for(i=0;i<SPEED_EVENTS;++i){speed_events[i]=0;speed_state[i]=0;}
    for(i=0;i<SPEED_OBJECTS;++i){speed_objects[i].object=0;speed_objects[i].factor=0;}
    ship_speed_parse_errors=ship_speed_binding_errors=speed_overflow=0;
}

/* Token is a nonnegative decimal multiplier in [0,100]. Strip only our own
   token, leaving the existing movement/id/attachment parser in charge. */
void ship_speed_record(char *cursor, uintptr_t begin, uintptr_t end) {
    unsigned ordinal, found=0, bad=0;
    int valid=ordinal_for(end,begin,&ordinal);
    char *p=cursor;
    float value=0;
    if(!p)return;
    while(*p && *p!='\r' && *p!='\n' && *p!=';') {
        char *start,*q,*finish;
        unsigned digits=0; float n=0, scale=0.1f;
        while(*p==' ' || *p=='\t')++p;
        if(!*p || *p=='\r' || *p=='\n' || *p==';')break;
        start=p; while(*p && *p!='\r' && *p!='\n' && *p!=';' && *p!=' ' && *p!='\t')++p;
        finish=p;
        if(finish-start<6 || start[0]!='s' || start[1]!='p' || start[2]!='e' || start[3]!='e' || start[4]!='d' || start[5]!='=')continue;
        if(found++)bad=1;
        q=start+6; if(q<finish && *q=='+')++q;
        while(q<finish && *q>='0' && *q<='9') {n=n*10.0f+(*q++-'0');++digits; if(n>100.0f)bad=1;}
        if(q<finish && *q=='.') {++q; while(q<finish && *q>='0' && *q<='9'){n+=(*q++-'0')*scale;scale*=0.1f;++digits;}}
        if(!digits || q!=finish || n>100.0f)bad=1;
        value=n;
        while(start<finish)*start++=' ';
    }
    if(!found)return;
    if(!valid){++ship_speed_parse_errors;speed_overflow=1;return;}
    if(bad){speed_state[ordinal]=2;++ship_speed_parse_errors;return;}
    speed_events[ordinal]=value;speed_state[ordinal]=1;
}
int ship_speed_allowed(uintptr_t event, uintptr_t begin) {
    unsigned ordinal;
    if(!ordinal_for(event,begin,&ordinal))return !speed_overflow;
    return speed_state[ordinal]!=2;
}
void ship_speed_forget(void *object) {
    unsigned i;
    if(!object)return;
    for(i=0;i<SPEED_OBJECTS;++i)if(speed_objects[i].object==object)speed_objects[i].object=0;
}
void ship_speed_bind(void *object, uintptr_t event, uintptr_t begin) {
    unsigned ordinal,i,empty=SPEED_OBJECTS;
    uint16_t type;
    if(!object || !ordinal_for(event,begin,&ordinal) || speed_state[ordinal]!=1)return;
    type=*(uint16_t *)((unsigned char *)object+0x280);
    if(type!=6 && type!=14)return;
    for(i=0;i<SPEED_OBJECTS;++i){
        if(speed_objects[i].object==object){speed_objects[i].factor=speed_events[ordinal];return;}
        if(!speed_objects[i].object && empty==SPEED_OBJECTS)empty=i;
    }
    if(empty==SPEED_OBJECTS){++ship_speed_binding_errors;return;}
    speed_objects[empty].object=object;speed_objects[empty].factor=speed_events[ordinal];
}
void ship_speed_prune(void *manager) {
    unsigned i,j,count; void **slots; unsigned char *m=(unsigned char *)manager;
    if(!m)return;
    count=*(unsigned *)(m+0x4b4);if(count>SPEED_OBJECTS)return;
    slots=(void **)(m+4);
    for(i=0;i<SPEED_OBJECTS;++i)if(speed_objects[i].object){
        for(j=0;j<count && slots[j]!=speed_objects[i].object;++j){}
        if(j==count)speed_objects[i].object=0;
    }
}
void ship_speed_scale(void *object, float *delta) {
    unsigned i;
    if(!object || !delta)return;
    for(i=0;i<SPEED_OBJECTS;++i)if(speed_objects[i].object==object){
        delta[0]*=speed_objects[i].factor;delta[2]*=speed_objects[i].factor;return;
    }
}

/* Preserve the previous guards, including existing conditional-spawn rules. */
int ship_speed_guard_plain(void *manager, void *event, void *entities) {
    typedef int (*guard_fn)(void *,void *,void *);
    if(!manager || !ship_speed_allowed((uintptr_t)event,*(uintptr_t *)((unsigned char *)manager+0x0c)))return 0;
    return ((guard_fn)0x6afb40)(manager,event,entities);
}
int ship_speed_guard_gun(void *manager, void *event, void *entities) {
    typedef int (*guard_fn)(void *,void *,void *);
    if(!manager || !ship_speed_allowed((uintptr_t)event,*(uintptr_t *)((unsigned char *)manager+0x0c)))return 0;
    return ((guard_fn)0x6afbdd)(manager,event,entities);
}
