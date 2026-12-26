#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifdef PG_STEREO_AUDIO
#define AUDIO_LOG_PREFIX "stereo-"
#elif defined(PG_DISTANCE_AUDIO)
#define AUDIO_LOG_PREFIX "distance-audio-"
#elif defined(PG_NO_AUDIO_COMMITS)
#define AUDIO_LOG_PREFIX "no-commits-"
#elif defined(PG_AUDIO30)
enum { COMMIT_HZ = 30 };
#define AUDIO_LOG_PREFIX "audio30-"
#else
enum { COMMIT_HZ = 60 };
#define AUDIO_LOG_PREFIX "audio-unload-"
#endif

/* Only query registered secondary buffers while the game owns them.
   Removal under lock precedes the native Release. No additional refs. */
typedef struct { void *id; DWORD flags; unsigned group,slot; } Entry;
typedef struct {
    char name[MAX_PATH];
    uintptr_t owner_address, object_address;
    unsigned serial, live,playing,looping,lost,failed,spatial;
} Sound;
static Sound sounds[512];
static unsigned sequence, unlinked;
static Entry buffers[4096];
#ifdef PG_DISTANCE_AUDIO
typedef struct {
    float xyz[3],near_range,far_range;
    LONG base,applied;
#ifdef PG_STEREO_AUDIO
    LONG pan;
#endif
    int positioned,has_base;
} Voice;
static Voice voices[4096];
#endif
static unsigned created, duplicated, released, owned, owned3d, peak, nonzero,
                unknown, reused, overflow, failed, unknown_parent;
static CRITICAL_SECTION lock;
static unsigned acquired3d, released3d, remaining3d;
static LONGLONG frequency, deadline, elapsed, longest;
static unsigned committed, skipped, errors;
#ifndef PG_NO_AUDIO_COMMITS
static void *listener;
#endif
static int idle = 1;
static LONGLONG stamp(void) {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}
static Entry *find_buffer(void *p) {
    for(unsigned i=0;i<4096;i++) if(buffers[i].id==p) return buffers+i;
    return NULL;
}
static void forget(Entry *e) {
    if(e->group) {
        sounds[e->group].live &= ~(1u<<e->slot);
        e->group=0;
    }
    if(e->flags & 0x10) --owned3d; /* DSBCAPS_CTRL3D */
    --owned;
#ifdef PG_DISTANCE_AUDIO
    memset(&voices[e-buffers],0,sizeof(Voice));
#endif
    e->id=NULL;
}
static void remember(void *id,DWORD flags) {
    Entry *e=find_buffer(id);
    if(e) { ++reused; forget(e); }
    else e=find_buffer(NULL);
    if(!e) { ++overflow; return; }
    e->id=id;
    e->flags=flags;
    if(flags & 0x10) ++owned3d;
    if(++owned>peak) peak=owned;
}

/* The intercepted instructions are indirect stdcall followed by cmp
   esi,esp. The extra return address doubles as the first cdecl argument.
   Restore the stack and flags for the original compiler's stack check. */
#define BRIDGE(name,n) \
    extern void name##_bridge(void); \
    __asm__(".text\n.globl _" #name "_bridge\n_" #name "_bridge:\n" \
            "call _" #name "\npopl %ecx\naddl $" #n ",%esp\n" \
            "cmpl %esp,%esi\njmp *%ecx\n")
BRIDGE(sound_create,16);
BRIDGE(sound_duplicate,12);
BRIDGE(sound_release,4);
BRIDGE(sound_release3d,4);
BRIDGE(sound_commit,4);
#define HANDLER __attribute__((used,force_align_arg_pointer))
#define METHOD(obj,index,T) ((T)(*(void ***)(obj))[index])
#ifdef PG_DISTANCE_AUDIO
#include "distance_audio.h"
#endif
extern BOOL scaled_battle_loaded(void);
extern void profile_map(char *);
static void link_sound(const char *path,void **copies,unsigned count,unsigned char **owner) {
    EnterCriticalSection(&lock);
    unsigned group=1;
    while(group<512 && sounds[group].live) ++group;
    if(group==512 || !copies || count>32) { ++unlinked; LeaveCriticalSection(&lock); return; }
    Sound *s=&sounds[group];
    memset(s,0,sizeof *s);
    s->owner_address=(uintptr_t)owner;
    s->object_address=(uintptr_t)*owner;
    s->serial=++sequence;
    snprintf(s->name,sizeof s->name,"%s",path ? path : "(unknown)");
    for(unsigned i=0;i<count;++i) {
        Entry *e=copies[i] ? find_buffer(copies[i]) : NULL;
        if(!e || e->group) { ++unlinked; continue; }
        e->group=group;
        e->slot=i;
        s->live|=1u<<i;
        if(e->flags & 0x10) s->spatial=1;
    }
    LeaveCriticalSection(&lock);
}
/* CSoundManager::Create receives the algorithm GUID by value (4 words).
   CSound +4 is its array of secondary buffers, +0x18 the copy count. */
static HRESULT __attribute__((thiscall)) load_wave(void *manager,unsigned char **out,
        const char *path,DWORD flags,DWORD a,DWORD b,DWORD c,DWORD d,unsigned count) {
    typedef HRESULT (__attribute__((thiscall)) *Fn)(void *,unsigned char **,const char *,
            DWORD,DWORD,DWORD,DWORD,DWORD,unsigned);
    HRESULT hr=((Fn)(uintptr_t)0x402d3d)(manager,out,path,flags,a,b,c,d,count);
    if(SUCCEEDED(hr) && out && *out && count==*(unsigned *)(*out+0x18))
        link_sound(path,*(void ***)(*out+4),count,out);
    return hr;
}
static void playback(const char *phase) {
    typedef HRESULT (WINAPI *Status)(void *,DWORD *);
    static int started;
    char map[MAX_PATH];
    profile_map(map);
    FILE *log=fopen(AUDIO_LOG_PREFIX "playback.log",started?"a":"w");
    if(!log) return;
    started=1;
    unsigned playing=0, looping=0, checked=0, failures=0;
    LONGLONG start=stamp();
    EnterCriticalSection(&lock);
    for(unsigned i=1;i<512;++i) {
        Sound *s=&sounds[i];
        s->playing=s->looping=s->lost=s->failed=0;
    }
    for(unsigned i=0;i<4096;++i) {
        Entry *e=&buffers[i];
        if(!e->id || !e->group) continue;
        Sound *s=&sounds[e->group];
        DWORD state=0,bit=1u<<e->slot;
        ++checked;
        if(FAILED(METHOD(e->id,9,Status)(e->id,&state))) {
            ++failures; s->failed|=bit; continue;
        }
        if(state&1) { ++playing; s->playing|=bit; }
        if((state&5)==5) { ++looping; s->looping|=bit; }
        if(state&2) s->lost|=bit;
    }
    fprintf(log,"clock=%lu phase=%s last_map=%s owned=%u checked=%u playing=%u looping=%u errors=%u link_errors=%u poll_ms=%.3f\n",
            (unsigned long)GetTickCount(),phase,map,owned,checked,playing,looping,failures,unlinked,
            (stamp()-start)*1000.0/frequency);
    for(unsigned i=1;i<512;++i) {
        Sound *s=&sounds[i];
        if(s->live) fprintf(log,"  load=%u 3d=%u live=%02x playing=%02x looping=%02x lost=%02x failed=%02x file=%s\n",
            s->serial,s->spatial,s->live,s->playing,s->looping,s->lost,s->failed,s->name);
    }
    LeaveCriticalSection(&lock);
    fclose(log);
}
static HRESULT __attribute__((thiscall)) acquire3d(void *owner,unsigned index,void **out) {
    typedef HRESULT (__attribute__((thiscall)) *Fn)(void *,unsigned,void **);
    HRESULT hr=((Fn)(uintptr_t)0x40128a)(owner,index,out);
    if(hr==S_OK && out && *out) {
        EnterCriticalSection(&lock);
        ++acquired3d;
        LeaveCriticalSection(&lock);
    }
    return hr;
}
ULONG HANDLER sound_release3d(unsigned site,void *obj) {
    typedef ULONG (WINAPI *Fn)(void *);
    (void)site;
    ULONG refs=METHOD(obj,2,Fn)(obj);
    EnterCriticalSection(&lock);
    ++released3d;
    if(refs) ++remaining3d;
    LeaveCriticalSection(&lock);
    return refs;
}
HRESULT HANDLER sound_create(unsigned site,void *device,DWORD *desc,void **out,void *outer) {
    typedef HRESULT (WINAPI *Fn)(void *,DWORD *,void **,void *);
    (void)site;
    DWORD *request=desc;
#ifdef PG_STEREO_AUDIO
    /* CTRL3D and CTRLPAN are mutually exclusive. Keep CTRL3D in our
       logical flags for positioning, duplicate tracking and unloading. */
    DWORD stereo[9];
    if(desc && desc[0]==sizeof stereo && (desc[1]&0x10) && !(desc[1]&1)) {
        memcpy(stereo,desc,sizeof stereo);
        stereo[1]=(desc[1]&~(0x10u|0x20000u))|0x40u|0x80u;
        memset(stereo+5,0,16); /* no 3D algorithm GUID */
        request=stereo;
    }
#endif
    HRESULT hr=METHOD(device,3,Fn)(device,request,out,outer);
#ifdef PG_STEREO_AUDIO
    int fallback=request!=desc && FAILED(hr);
    if(fallback) {
        request=desc;
        hr=METHOD(device,3,Fn)(device,desc,out,outer);
    }
#endif
    EnterCriticalSection(&lock);
    if(SUCCEEDED(hr) && out && *out) {
        DWORD flags=desc[1];
#ifdef PG_STEREO_AUDIO
        if(request!=desc) { flags|=0xc0; ++mix.converted; }
        if(fallback) ++mix.fallback;
#endif
        ++created; remember(*out,flags);
    }
    else ++failed;
    LeaveCriticalSection(&lock);
    return hr;
}
HRESULT HANDLER sound_duplicate(unsigned site,void *device,void *src,void **out) {
    typedef HRESULT (WINAPI *Fn)(void *,void *,void **);
    (void)site;
    HRESULT hr=METHOD(device,5,Fn)(device,src,out);
    EnterCriticalSection(&lock);
    if(SUCCEEDED(hr) && out && *out) {
        Entry *parent=find_buffer(src);
        if(!parent) ++unknown_parent;
        ++duplicated;
        remember(*out,parent ? parent->flags : 0);
    } else ++failed;
    LeaveCriticalSection(&lock);
    return hr;
}
ULONG HANDLER sound_release(unsigned site,void *buffer) {
    typedef ULONG (WINAPI *Fn)(void *);
    (void)site;
    EnterCriticalSection(&lock);
    Entry *e=find_buffer(buffer);
    if(e) { forget(e); ++released; } else ++unknown;
    LeaveCriticalSection(&lock);
    ULONG refs=METHOD(buffer,2,Fn)(buffer);
    if(refs) {
        EnterCriticalSection(&lock);
        ++nonzero;
        LeaveCriticalSection(&lock);
    }
    return refs;
}
/* Use wall time so catch-up ticks do not cause a burst of audio work.
   Maintain phase at steady cadence, dropping missed deadlines on stalls. */
#ifndef PG_NO_AUDIO_COMMITS
static int due(LONGLONG now) {
    LONGLONG period=(frequency+COMMIT_HZ/2)/COMMIT_HZ;
    if(deadline && now<deadline) return 0;
    if(!deadline || now-deadline>=period) deadline=now+period;
    else deadline+=period;
    return 1;
}
#endif
HRESULT HANDLER sound_commit(unsigned site,void *obj) {
#ifdef PG_NO_AUDIO_COMMITS
    (void)site;
    (void)obj;
    idle=0;
#ifdef PG_DISTANCE_AUDIO
    refresh_distance();
#endif
    ++skipped;
    return S_OK;
#else
    typedef HRESULT (WINAPI *Fn)(void *);
    (void)site;
    LONGLONG now=stamp();
    if(listener!=obj) { listener=obj; deadline=0; }
    idle=0;
    if(!due(now)) { ++skipped; return S_OK; }
    HRESULT hr=METHOD(obj,17,Fn)(obj);
    LONGLONG duration=stamp()-now;
    elapsed+=duration;
    if(duration>longest) longest=duration;
    ++committed;
    if(FAILED(hr)) ++errors;
    return hr;
#endif
}
static void counts(FILE *f) {
    EnterCriticalSection(&lock);
    fprintf(f," buffers: created=%u duplicated=%u released=%u owned=%u owned3d=%u peak=%u nonzero_refs=%u unknown_release=%u reused=%u overflow=%u failed=%u unknown_parent=%u",
            created,duplicated,released,owned,owned3d,peak,nonzero,unknown,reused,overflow,failed,unknown_parent);
    fprintf(f," interfaces3d: acquired=%u released=%u outstanding=%ld nonzero_refs=%u",
            acquired3d,released3d,(long)acquired3d-(long)released3d,remaining3d);
    LeaveCriticalSection(&lock);
}
static void reset_window(void) {
    committed=skipped=errors=0;
    elapsed=longest=0;
}
void audio_report(FILE *f,double seconds) {
    double ms=1000.0/frequency;
    fprintf(f,"\n  audio: commits=%u skipped=%u Hz=%.2f mean_ms=%.3f peak_ms=%.3f errors=%u",
            committed,skipped,committed/seconds,committed?elapsed*ms/committed:0,longest*ms,errors);
    counts(f);
#ifdef PG_DISTANCE_AUDIO
    distance_report(f);
#endif
    playback("gameplay");
    reset_window();
}
void audio_idle(void) {
    static unsigned last;
    unsigned changes;
    EnterCriticalSection(&lock);
    changes=created+duplicated+released+unknown+acquired3d+released3d;
    LeaveCriticalSection(&lock);
    static int previous=-1;
    static DWORD sampled,transition;
    int paused=scaled_battle_loaded();
    DWORD now=GetTickCount();
    if(!idle || changes!=last || previous!=paused) transition=now;
    else if(now-sampled<1000 || now-transition>10500) return;
    sampled=now;
    previous=paused;
    playback(paused?"paused":"outside");
    FILE *f=fopen(AUDIO_LOG_PREFIX "transitions.log","a");
    if(f) {
        fprintf(f,"pid=%lu clock=%lu outside gameplay",(unsigned long)GetCurrentProcessId(),(unsigned long)GetTickCount());
        counts(f);
        fputc('\n',f);
        fclose(f);
    }
    idle=1;
    last=changes;
    deadline=0;
    reset_window();
}
/* Native manager unload takes a one-based ID. It runs the CSound
   destructor (including both Release hooks), clears +124 and resets
   the loaded flag at +0f used by the filename lookup and free-slot scan.
   Only dereference live manager slots, never a saved owner address. */
typedef void (__attribute__((thiscall)) *UnloadSound)(void *,unsigned);
static __attribute__((noinline,noclone)) void unload_spatial(unsigned char *manager,UnloadSound unload,FILE *f) {
    uintptr_t bank=manager && manager[4] ? *(volatile uintptr_t *)(manager+8) : 0;
    unsigned removed=0,skipped_groups=0;
    for(unsigned i=1;i<512;++i) {
        Sound *s=&sounds[i];
        if(!s->live || !s->spatial) continue;
        /* These are addresses supplied by the engine. Validate the byte
           offset before reading the current slot from the live bank. */
        uintptr_t delta=s->owner_address-bank-0x124;
        if(!bank || delta>=64*0x128 || delta%0x128) {
            ++skipped_groups;
            if(f) fprintf(f,"  skipped load=%u invalid bank offset=%lx file=%s\n",s->serial,(unsigned long)delta,s->name);
            continue;
        }
        unsigned slot=1+delta/0x128;
        volatile unsigned char *record=(volatile unsigned char *)(bank+delta);
        volatile uintptr_t *current=(volatile uintptr_t *)(bank+delta+0x124);
        if(record[0x0f]!=1 || !s->object_address || *current!=s->object_address) {
            ++skipped_groups;
            if(f) fprintf(f,"  skipped load=%u slot=%u active=%u changed=%d file=%s\n",
                          s->serial,slot,record[0x0f],*current!=s->object_address,s->name);
            continue;
        }
        unsigned before=released, before3d=released3d;
        unload(manager,slot);
        int cleared=!record[0x0f] && !*current;
        if(cleared && !s->live) ++removed;
        if(f) fprintf(f,"  unload load=%u slot=%u cleared=%d releases=%u interfaces=%u remaining_mask=%x file=%s\n",
            s->serial,slot,cleared,released-before,released3d-before3d,s->live,s->name);
    }
    if(f) fprintf(f,"  unloaded=%u unmatched=%u remaining3d=%u outstanding_interfaces=%ld\n",
            removed,skipped_groups,owned3d,(long)acquired3d-(long)released3d);
}
/* A paused battle is still loaded. Only unload on the transition out. */
void audio_battle_state(BOOL loaded) {
    typedef HRESULT (WINAPI *Status)(void *,DWORD *);
    typedef HRESULT (WINAPI *Stop)(void *);
    static BOOL in_battle;
    if(loaded) { in_battle=TRUE; return; }
    if(!in_battle) return;
    in_battle=FALSE;
    playback("exit-before");
    FILE *f=fopen(AUDIO_LOG_PREFIX "transitions.log","a");
    unsigned checked=0,stopped=0,errors_seen=0,status_errors=0;
    EnterCriticalSection(&lock);
    for(unsigned i=0;i<4096;++i) {
        Entry *e=&buffers[i];
        if(!e->id || !(e->flags & 0x10)) continue;
        ++checked;
        DWORD state=0;
        HRESULT status=METHOD(e->id,9,Status)(e->id,&state);
        if(FAILED(status)) ++status_errors;
        else if(!(state&1)) continue;
        HRESULT hr=METHOD(e->id,18,Stop)(e->id);
        if(FAILED(hr)) ++errors_seen;
        else ++stopped;
        if(f) fprintf(f,"  load=%u slot=%u state=%lx status=%08lx stop=%08lx file=%s\n",
                sounds[e->group].serial,e->slot,(unsigned long)state,(unsigned long)status,
                (unsigned long)hr,e->group?sounds[e->group].name:"(unlinked)");
    }
    /* Win32 critical sections permit same-thread reentry from Release. */
    if(f) fprintf(f,"pid=%lu clock=%lu mission exit: checked3d=%u stopped=%u stop_errors=%u status_errors=%u\n",
                (unsigned long)GetCurrentProcessId(),(unsigned long)GetTickCount(),
                checked,stopped,errors_seen,status_errors);
    unload_spatial(*(unsigned char **)0x699d98,(UnloadSound)(uintptr_t)0x435860,f);
#ifdef PG_DISTANCE_AUDIO
    ear_valid=0;
#ifdef PG_STEREO_AUDIO
    right_valid=0;
#endif
    next_mix=0;
#endif
    LeaveCriticalSection(&lock);
    if(f) fclose(f);
    playback("exit-after");
}
int install_audio60(int (*patch)(uintptr_t,const unsigned char *,void *)) {
    static const struct { unsigned site; unsigned char reg,offset; void *hook; } hooks[]={
#ifdef PG_DISTANCE_AUDIO
        {0x430548,0x52,60,distance_volume_bridge},{0x4307b2,0x50,60,distance_volume_bridge},
#endif
        {0x42eccd,0x51,12,sound_create_bridge},{0x42f1e1,0x50,12,sound_create_bridge},
        {0x42f54b,0x50,12,sound_create_bridge},{0x42ed57,0x51,20,sound_duplicate_bridge},
        {0x42f252,0x50,20,sound_duplicate_bridge},{0x42fbc3,0x52,8,sound_release_bridge},
        {0x42fc09,0x51,8,sound_release3d_bridge},{0x436e7e,0x52,68,sound_commit_bridge}
    };
    LARGE_INTEGER freq;
    if(!QueryPerformanceFrequency(&freq)) return 0;
    frequency=freq.QuadPart;
    InitializeCriticalSection(&lock);
#ifdef PG_NO_AUDIO_COMMITS
    extern void cpu_init(void);
    cpu_init();
#endif
    for(unsigned i=0;i<sizeof hooks/sizeof hooks[0];++i) {
        unsigned char original[]={0xff,hooks[i].reg,hooks[i].offset,0x3b,0xf4};
        if(!patch(hooks[i].site,original,hooks[i].hook)) return 0;
    }
    static const unsigned char query[]={0xe8,0xf7,0x18,0xfd,0xff};
    static const unsigned char load[]={0xe8,0x69,0xb4,0xfc,0xff};
#ifdef PG_DISTANCE_AUDIO
    static const unsigned char ear_call[]={0xe8,0xc1,0xc1,0xfc,0xff};
    static const unsigned char source_call[]={0xe8,0x72,0xb4,0xfc,0xff};
#ifdef PG_STEREO_AUDIO
    static const unsigned char facing_call[]={0xe8,0x7b,0xd6,0xfc,0xff};
    if(!patch(0x4362bb,facing_call,stereo_orientation)) return 0;
#endif
    if(!patch(0x436267,ear_call,distance_listener) ||
       !patch(0x437a88,source_call,distance_source)) return 0;
#endif
    return patch(0x42f98e,query,acquire3d) && patch(0x4378cf,load,load_wave);
}
