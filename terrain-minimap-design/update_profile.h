/* Included only by the diagnostic frame scheduler. All counters are local
   to the game thread and use the scheduler's two-second sample window. */
#define PROFILE_BEGIN() LONGLONG profile_start = clock_ticks()
#define PROFILE_END(field) (profile.field += clock_ticks() - profile_start)
typedef struct {
    unsigned type, target, calls;
    LONGLONG elapsed, peak;
} EntitySample;
static struct {
    LONGLONG script, manager, player, collision, peak;
    unsigned pairs, passes;
    EntitySample groups[129]; /* last bucket reserved for overflow */
    LONGLONG spans[32], max_span[32], last;
    unsigned calls[32], current;
} profile;

/* Each segment starts immediately before a native call and ends at the
   next executed marker. Branches can skip markers. Close the pre-script
   segment explicitly so the already timed central stages stay separate. */
static const struct { unsigned site,target; } sites[] = {
    {0,0},{0x4a1440,0},
    {0x4a1589,0x401de3},{0x4a15a4,0x402d42},{0x4a15ab,0x401e3d},
    {0x4a15b0,0x4034ef},{0x4a15b7,0x403058},{0x4a15bc,0x4019b5},
    {0x4a15c3,0x4035a3},{0x4a15c8,0x402fae},
    {0x4a160f,0x4020e5},{0x4a161c,0x4018cf},{0x4a164b,0x40159b},
    {0x4a1680,0x402162},{0x4a168f,0x402da6},{0x4a1694,0x40153c},
    {0x4a169b,0x402bc6},{0x4a16a0,0x40153c},{0x4a16a7,0x402dd3},
    {0x4a16af,0x4026cb},{0x4a16c5,0x401870},{0x4a16e6,0x403337},
    {0x4a16ee,0x401dfc},{0x4a1704,0x401870},{0x4a1725,0x4015c8},
    {0x4a1735,0x401fdc},{0x4a1743,0x402b1c}
};
enum { site_count=sizeof sites/sizeof sites[0] };
typedef char check_capacity[site_count<=32 ? 1 : -1];
static void segment(unsigned next,LONGLONG now) {
    unsigned i=profile.current;
    if (i) {
        LONGLONG d=now-profile.last;
        profile.spans[i]+=d;
        ++profile.calls[i];
        if (d>profile.max_span[i]) profile.max_span[i]=d;
    }
    profile.current=next;
    profile.last=now;
}
extern void profile_boundary(void);
/* Preserve the native call frame, flags and all integer registers. */
__asm__(".text\n.globl _profile_boundary\n_profile_boundary:\n"
        "pushl %eax\npushfl\npushal\npushl 40(%esp)\ncall _mark_boundary\n"
        "addl $4,%esp\nmovl %eax,36(%esp)\npopal\npopfl\n"
        "leal 4(%esp),%esp\njmp *-4(%esp)\n");
unsigned __attribute__((used,force_align_arg_pointer)) mark_boundary(unsigned ret) {
    for (unsigned i=2;i<site_count;++i)
        if (sites[i].site+5==ret) {
            segment(i,clock_ticks());
            return sites[i].target;
        }
    abort();
}
int install_boundaries(int (*patch)(uintptr_t,const unsigned char *,void *)) {
    for (unsigned i=2;i<site_count;++i) {
        unsigned char bytes[5]={0xe8};
        unsigned delta=sites[i].target-sites[i].site-5;
        memcpy(bytes+1,&delta,4);
        if (!patch(sites[i].site,bytes,profile_boundary)) return 0;
    }
    return 1;
}

void profile_map(char *);
void profile_pairs(LONGLONG duration,unsigned pairs) {
    profile.collision += duration;
    profile.pairs += pairs;
    ++profile.passes;
}

/* Replace mov esi,esp / call [eax+8]. The native stack check following
   this call expects ESI to hold ESP before the return address was pushed. */
__asm__(".text\n.globl _profile_dispatch\n_profile_dispatch:\n"
        "leal 4(%esp),%esi\njmp _profile_entity\n");
void __attribute__((thiscall,noinline,used)) profile_entity(unsigned char *entity) {
    typedef void (__attribute__((thiscall)) *Update)(void *);
    Update update = (*(Update **)entity)[2];
    unsigned type = *(uint16_t *)(entity+0x280);
    unsigned target = (uintptr_t)update;
    LONGLONG start = clock_ticks();
    update(entity);
    LONGLONG duration = clock_ticks()-start;
    /* An update can remove the entity. Only use the saved identifiers. */
    unsigned i = 0;
    while (i<128 && profile.groups[i].calls &&
           (profile.groups[i].type!=type || profile.groups[i].target!=target)) ++i;
    EntitySample *g = &profile.groups[i];
    g->type = i==128 ? 65536 : type;
    g->target = i==128 ? 0 : target;
    ++g->calls;
    g->elapsed += duration;
    if (duration>g->peak) g->peak=duration;
}

static void report_profile(FILE *log,unsigned ticks,double ms,LONGLONG total) {
    char path[MAX_PATH];
    profile_map(path);
    double scale = ticks ? ms/ticks : 0;
    LONGLONG dispatch = 0;
    for (unsigned i=0;i<129;++i) dispatch+=profile.groups[i].elapsed;
    fprintf(log,"\n  map=%s ticks=%u peak_update_ms=%.3f pairs/pass=%.1f passes=%u",
            path,ticks,profile.peak*ms,profile.passes?(double)profile.pairs/profile.passes:0,profile.passes);
    fprintf(log,"\n  ms/tick: script=%.4f entity_calls=%.4f manager_other=%.4f collision=%.4f player=%.4f other=%.4f",
            profile.script*scale,dispatch*scale,(profile.manager-dispatch)*scale,
            profile.collision*scale,profile.player*scale,
            (total-profile.manager-profile.script-profile.collision-profile.player)*scale);
    for (unsigned i=1;i<site_count;++i) if (profile.calls[i])
        fprintf(log,"\n    site=%08x target=%08x calls=%u ms/tick=%.4f peak_ms=%.4f",
                sites[i].site,sites[i].target,profile.calls[i],profile.spans[i]*scale,profile.max_span[i]*ms);
    for (unsigned i=0;i<129 && profile.groups[i].calls;++i) {
        EntitySample *g=&profile.groups[i];
        fprintf(log,"\n    type=%u update=%08x calls=%u ms/tick=%.4f peak_call_ms=%.4f",
                g->type,g->target,g->calls,g->elapsed*scale,g->peak*ms);
    }
}
