/* Included by audio60.c for the no-commit distance experiment only.
   All spatial data and secondary buffers are protected by the audio lock. */
#include <math.h>
#include <stdlib.h>
static float ear[3];
static int ear_valid;
static LONGLONG next_mix;
static struct {
#ifdef PG_STEREO_AUDIO
    unsigned converted,fallback,orientations,pan_writes,pan_errors,left,right;
    LONG min_pan,max_pan;
#endif
    unsigned listener,source,missing,checks,writes,failures;
    LONG largest_cut;
    LONGLONG mix_time;
} mix;
typedef HRESULT (WINAPI *SetLevel)(void *,LONG);
BRIDGE(distance_volume,8);

#ifdef PG_STEREO_AUDIO
static double listener_right[3];
static int right_valid;
static void set_facing(const float *front,const float *up) {
    /* DirectSound coordinates: +Z forward, +Y up, +X right. Keep the
       previous horizontal direction if looking straight up or down. */
    double x=up[1]*front[2]-up[2]*front[1];
    double y=up[2]*front[0]-up[0]*front[2];
    double z=up[0]*front[1]-up[1]*front[0];
    double length=sqrt(x*x+y*y+z*z);
    if(!isfinite(length) || length<0.0001) return;
    listener_right[0]=x/length;
    listener_right[1]=y/length;
    listener_right[2]=z/length;
    right_valid=1;
    ++mix.orientations;
}
static void __attribute__((thiscall)) stereo_orientation(void *player,const float *front,const float *up) {
    typedef void (__attribute__((thiscall)) *Fn)(void *,const float *,const float *);
    EnterCriticalSection(&lock);
    set_facing(front,up);
    LeaveCriticalSection(&lock);
    ((Fn)(uintptr_t)0x40393b)(player,front,up);
}
static LONG stereo_pan(const Voice *v) {
    if(!right_valid || !ear_valid || !v->positioned) return 0;
    double x=v->xyz[0]-ear[0],y=v->xyz[1]-ear[1],z=v->xyz[2]-ear[2];
    double length=sqrt(x*x+y*y+z*z);
    if(!isfinite(length) || length<0.001) return 0;
    double side=(x*listener_right[0]+y*listener_right[1]+z*listener_right[2])/length;
    /* DirectSound reduces only the opposite ear. Limit the cut to 12 dB
       and soften the response near center and directly overhead. */
    return (LONG)(1200.0*side*fabs(side));
}
static void update_pan(Entry *e,Voice *v) {
    if(!(e->flags&0x40)) return;
    LONG target=stereo_pan(v);
    if(target<0) ++mix.left;
    if(target>0) ++mix.right;
    if(target<mix.min_pan) mix.min_pan=target;
    if(target>mix.max_pan) mix.max_pan=target;
    if(target==v->pan || (target && labs(target-v->pan)<25)) return;
    if(SUCCEEDED(METHOD(e->id,16,SetLevel)(e->id,target))) {
        v->pan=target;
        ++mix.pan_writes;
    } else ++mix.pan_errors;
}
#endif

/* DirectSound levels are hundredths of a decibel. Keep full volume up to
   the source's minimum distance and halve amplitude per distance doubling. */
static LONG distance_level(const Voice *v,DWORD flags,LONG base) {
    if(!ear_valid || !v->positioned || base<=-10000 || base>0) return base;
    double x=v->xyz[0]-ear[0],y=v->xyz[1]-ear[1],z=v->xyz[2]-ear[2];
    double r=sqrt(x*x+y*y+z*z);
    if(!isfinite(r) || !(v->near_range>0) || r<=v->near_range) return base;
    if(v->far_range>v->near_range && r>=v->far_range) {
        if(flags & 0x20000) return -10000;
        r=v->far_range;
    }
    LONG level=base-(LONG)(2000.0*log10(r/v->near_range)+0.5);
    return level < -10000 ? -10000 : level;
}

static void __attribute__((thiscall)) distance_listener(void *player,const float *xyz) {
    typedef void (__attribute__((thiscall)) *Fn)(void *,const float *);
    EnterCriticalSection(&lock);
    memcpy(ear,xyz,sizeof ear);
    ear_valid=1;
    ++mix.listener;
    LeaveCriticalSection(&lock);
    ((Fn)(uintptr_t)0x40242d)(player,xyz);
}

static void __attribute__((thiscall)) distance_source(unsigned char *sound,unsigned index,
        const float *xyz,const float *velocity,float minimum,float maximum) {
    typedef void (__attribute__((thiscall)) *Fn)(void *,unsigned,const float *,const float *,float,float);
    EnterCriticalSection(&lock);
    void **copies=*(void ***)(sound+4);
    Entry *e=copies && index<*(unsigned *)(sound+0x18) && copies[index] ?
             find_buffer(copies[index]) : NULL;
    if(e && (e->flags & 0x10)) {
        Voice *v=&voices[e-buffers];
        memcpy(v->xyz,xyz,sizeof v->xyz);
        v->near_range=minimum;
        v->far_range=maximum;
        v->positioned=1;
        ++mix.source;
    } else ++mix.missing;
    LeaveCriticalSection(&lock);
    ((Fn)(uintptr_t)0x402eff)(sound,index,xyz,velocity,minimum,maximum);
}

/* Both initial Play and later SFX adjustments pass through here. Save
   the game's unattenuated level so repeated passes never compound gain. */
HRESULT HANDLER distance_volume(unsigned site,void *buffer,LONG base) {
    (void)site;
    EnterCriticalSection(&lock);
    Entry *e=find_buffer(buffer);
    Voice *v=e && (e->flags & 0x10) ? &voices[e-buffers] : NULL;
    LONG adjusted=v ? distance_level(v,e->flags,base) : base;
    HRESULT hr=METHOD(buffer,15,SetLevel)(buffer,adjusted);
    if(v && SUCCEEDED(hr)) {
        v->base=base;
        v->applied=adjusted;
        v->has_base=1;
    } else if(v) ++mix.failures;
    LeaveCriticalSection(&lock);
    return hr;
}

static void refresh_distance(void) {
    typedef HRESULT (WINAPI *GetLevel)(void *,LONG *);
    LONGLONG start=stamp();
    if(start<next_mix) return;
    LONGLONG period=(frequency+15)/30;
    next_mix=(!next_mix || start-next_mix>=period ? start : next_mix)+period;
    EnterCriticalSection(&lock);
    if(ear_valid) for(unsigned i=0;i<4096;++i) {
        Entry *e=&buffers[i];
        Voice *v=&voices[i];
        if(!e->id || !v->positioned || !(e->flags&0x80)) continue;
        if(!v->has_base) {
            LONG level;
            if(FAILED(METHOD(e->id,6,GetLevel)(e->id,&level))) { ++mix.failures; continue; }
            v->base=v->applied=level;
            v->has_base=1;
        }
        ++mix.checks;
#ifdef PG_STEREO_AUDIO
        update_pan(e,v);
#endif
        LONG level=distance_level(v,e->flags,v->base);
        if(v->base-level>mix.largest_cut) mix.largest_cut=v->base-level;
        if(level==v->applied || (level!=v->base && level!=-10000 && labs(level-v->applied)<20)) continue;
        if(SUCCEEDED(METHOD(e->id,15,SetLevel)(e->id,level))) {
            v->applied=level;
            ++mix.writes;
        } else ++mix.failures;
    }
    mix.mix_time+=stamp()-start;
    LeaveCriticalSection(&lock);
}

static void distance_report(FILE *log) {
    EnterCriticalSection(&lock);
    fprintf(log,"\n  distance: listener=%u sources=%u unmatched=%u checks=%u writes=%u errors=%u max_cut_db=%.2f mix_ms_total=%.3f",
            mix.listener,mix.source,mix.missing,mix.checks,mix.writes,mix.failures,
            mix.largest_cut/100.0,mix.mix_time*1000.0/frequency);
#ifdef PG_STEREO_AUDIO
    fprintf(log,"\n  stereo: converted=%u fallback=%u orientation=%u left=%u right=%u range=%ld..%ld writes=%u errors=%u",
            mix.converted,mix.fallback,mix.orientations,mix.left,mix.right,
            mix.min_pan,mix.max_pan,mix.pan_writes,mix.pan_errors);
#endif
    memset(&mix,0,sizeof mix);
    LeaveCriticalSection(&lock);
}
