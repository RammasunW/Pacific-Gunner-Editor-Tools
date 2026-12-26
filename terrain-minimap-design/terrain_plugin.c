#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "terrain_radar.h"
#ifdef PG_HIGH_SIMULATION_RATE
#include "simulation_trace.h"
#endif

/* The injected plugin patches only the current game process. */
static CRITICAL_SECTION map_lock;
static short *map_grid;
static int map_cols, map_rows;
static volatile LONG map_serial;
static char pending_path[MAX_PATH];
#ifdef PG_UPDATE_PROFILE
void profile_map(char *out) {
    EnterCriticalSection(&map_lock);
    memcpy(out,pending_path,MAX_PATH);
    LeaveCriticalSection(&map_lock);
}
#endif
static HANDLE (WINAPI *real_create_file)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
volatile float radar_angle;
static unsigned pixels[128*128];
static LONG reported_serial = -1;

static void log_message(const char *message) {
    FILE *f=fopen("terrain-minimap.log","a");
    if (f) { fprintf(f,"%s\n",message); fclose(f); }
}

static int ends_in_map(const char *s) {
    size_t n = s ? strlen(s) : 0;
    return n >= 4 && !lstrcmpiA(s+n-4,".map");
}

static HANDLE WINAPI intercepted_create_file(LPCSTR name,DWORD access,DWORD share,
    LPSECURITY_ATTRIBUTES security,DWORD creation,DWORD flags,HANDLE template_file) {
#ifdef PG_SCALED_CURSOR
    if (name && creation == OPEN_EXISTING && !lstrcmpiA(name,"resource\\ui\\ui_radar.tga")) {
        HANDLE radar = real_create_file("resource\\ui\\pg_radar_128.tga",access,share,security,creation,flags,template_file);
        if (radar != INVALID_HANDLE_VALUE) return radar;
    }
#endif
    HANDLE h = real_create_file(name,access,share,security,creation,flags,template_file);
    if (h != INVALID_HANDLE_VALUE && creation == OPEN_EXISTING && ends_in_map(name)) {
        EnterCriticalSection(&map_lock);
        strncpy(pending_path,name,MAX_PATH-1); pending_path[MAX_PATH-1]=0;
        free(map_grid); map_grid=NULL; map_cols=map_rows=0;
        InterlockedIncrement(&map_serial);
        LeaveCriticalSection(&map_lock);
    }
    return h;
}

static short *read_map(const char *path,int *cols_out,int *rows_out) {
    FILE *f=fopen(path,"r"); char *line; short *values=NULL; size_t count=0,capacity=0;
    int cols=0,rows=0;
    if (!f) return NULL;
    line=(char *)malloc(65536); if (!line) { fclose(f); return NULL; }
    while (fgets(line,65536,f)) {
        char *p=line, *end; int width=0;
        while (*p==' ' || *p=='\t') p++;
        if (*p=='\r' || *p=='\n' || !*p) continue;
        if (!((*p>='0' && *p<='9') || *p=='-')) break;
        while (*p && *p!='\r' && *p!='\n') {
            long value;
            while (*p==' ' || *p=='\t') p++;
            if (!*p || *p=='\r' || *p=='\n') break;
            value=strtol(p,&end,10); if (end==p || value < -32768 || value > 32767) goto fail;
            if (count==capacity) {
                short *next; size_t new_capacity=capacity ? capacity*2 : 65536;
                if (new_capacity>2097152) goto fail;
                next=(short *)realloc(values,new_capacity*sizeof(short)); if (!next) goto fail;
                values=next; capacity=new_capacity;
            }
            values[count++]=(short)value; width++; p=end;
        }
        if (!width || (cols && width!=cols) || width>1200 || ++rows>1200) goto fail;
        cols=width;
    }
    free(line); fclose(f);
    if (!cols || !rows) { free(values); return NULL; }
    *cols_out=cols; *rows_out=rows; return values;
fail:
    free(values); free(line); fclose(f); return NULL;
}

#ifdef PG_SCALED_CURSOR
BOOL install_scaled_cursor(void);
void __attribute__((thiscall)) draw_scaled_cursor(void *mouse, void *renderer);
unsigned char __attribute__((thiscall)) present_scaled_frame(void *renderer);
extern BOOL native_hud_frame_hook_installed;
void native_armor_hud(void);
void native_score_hud(void);
void native_gun_button_hook(void);
#endif

static DWORD WINAPI map_worker(void *unused) {
    LONG loaded=0; (void)unused;
#ifdef PG_SCALED_CURSOR
    log_message(install_scaled_cursor() ? "Gameplay cursor handling installed." : "Gameplay cursor handling could not be installed.");
#endif
    for (;;) {
#ifdef PG_NO_AUDIO_COMMITS
        extern void cpu_sample(void);
        cpu_sample();
#endif
#ifdef PG_HIGH_SIMULATION_RATE
        report_simulation_stall();
#endif
        LONG current=map_serial;
        if (current != loaded) {
            char path[MAX_PATH]; int cols=0,rows=0; short *grid;
            EnterCriticalSection(&map_lock); strncpy(path,pending_path,MAX_PATH); path[MAX_PATH-1]=0; LeaveCriticalSection(&map_lock);
            grid=read_map(path,&cols,&rows);
            {
                char message[MAX_PATH+100];
                snprintf(message,sizeof message,"Map %s: %s (%d x %d)",path,grid?"loaded":"failed",cols,rows);
                log_message(message);
            }
            EnterCriticalSection(&map_lock);
            if (current==map_serial) { free(map_grid); map_grid=grid; map_cols=cols; map_rows=rows; grid=NULL; loaded=current; }
            LeaveCriticalSection(&map_lock);
            free(grid);
        }
        Sleep(200);
    }
    return 0;
}

struct locked_rect { int pitch; void *bits; };
struct surface_desc { unsigned format,type,usage,pool,size,multisample,width,height; };
typedef long (WINAPI *get_desc_fn)(void *,unsigned,struct surface_desc *);
typedef long (WINAPI *lock_fn)(void *,unsigned,struct locked_rect *,const RECT *,DWORD);
typedef long (WINAPI *unlock_fn)(void *,unsigned);
#ifdef GUN_STORAGE_PROBE
void gun_storage_probe_frame(void *game);
#endif
#ifdef GUN_ALLOCATOR_PROBE
int install_allocator_probe(void);
void report_allocator_probe(void);
static int allocator_probe_status;
#endif
#ifdef GUN_AMMO_PROBE
int install_ammo_probe(void);
static int ammo_probe_status;
#endif
#ifdef GUN_HUD_PROBE
int install_hud_probe(void);
static int hud_probe_status;
#endif
#ifdef GUN_PAGE_ROUTING_PROBE
int install_hud_page_probe(void),install_getter_probe(void);
static int page_routing_probe_status;
#endif
#ifdef GUN_PLAYER_PROBE
int install_player_probe(void);
static int player_probe_status;
#endif
#ifdef GUN_FIRE_PROBE
int install_fire_probe(void);
static int fire_probe_status;
#endif
#ifdef GUN_DIGIT_PROBE
int install_digit_probe(void);
static int digit_probe_status;
#endif
#ifdef GUN_SESSION_PROBE
int install_session_probe(void);
static int session_probe_status;
#endif
#ifdef GUN_SHIP_STATION_PROBE
int install_ship_station_probe(void);
static int ship_station_probe_status;
#endif
#ifdef GUN_OWNER_PROBE
int install_ship_owner_probe(void);
static int owner_probe_status;
#endif
#ifdef GUN_PLANE_STATION_PROBE
int install_plane_owner_probe(void),install_plane_station_probe(void);
static int plane_station_probe_status;
#endif
#ifdef GUN_CORE_PROBE
int install_core_station_probe(void);
static int core_probe_status;
#endif
#ifdef GUN_RADAR_PAGE_PROBE
int install_radar_probe(void),install_radar_label_probe(void);
static int radar_page_probe_status;
#endif
#ifdef GUN_WORLD_PROBE
int install_world_station_probe(void);
static int world_probe_status;
#endif
#ifdef GUN_AUX_PROBE
int install_aux_station_probe(void);
static int aux_probe_status;
#endif
#ifdef GUN_PAGE_CONTROL_PROBE
void gun_page_input_tick(void);
#endif
#ifdef GUN_TWENTY_EXPERIMENT
void gun_twenty_arm(void);
static int twenty_arm_status;
#endif

void draw_terrain(void *hud) {
    unsigned char *game=*(unsigned char **)0x699bc4, *ui=*(unsigned char **)0x699bec, *tm=*(unsigned char **)0x699be0;
    unsigned sprite,id,x,y; unsigned char *object,*entry; void *texture,**vtable;
    float angle,c,s,*center; struct locked_rect lock; struct surface_desc desc;
    if (!hud || !game || !ui || !tm) return;
#ifdef GUN_PAGE_CONTROL_PROBE
    gun_page_input_tick();
#endif
#ifdef GUN_TWENTY_EXPERIMENT
    if(twenty_arm_status==1) { log_message("Experimental 20-gun support armed; waiting for player records."); twenty_arm_status=2; }
    else if(twenty_arm_status==-1) { log_message("Experimental 20-gun support not armed: prerequisite hook failed."); twenty_arm_status=-2; }
#endif
#ifdef GUN_STORAGE_PROBE
    gun_storage_probe_frame(game);
#endif
#ifdef GUN_ALLOCATOR_PROBE
    if (allocator_probe_status==1) report_allocator_probe();
    else if (allocator_probe_status==-1) { log_message("Allocator probe was not installed: code validation failed."); allocator_probe_status=-2; }
#endif
#ifdef GUN_AMMO_PROBE
    if (ammo_probe_status==1) { log_message("Ammo routing probe installed; original ten-slot limit retained."); ammo_probe_status=2; }
    else if (ammo_probe_status==-1) { log_message("Ammo routing probe not installed: code validation failed."); ammo_probe_status=-2; }
#endif
#ifdef GUN_HUD_PROBE
    if (hud_probe_status==1) { log_message("HUD health routing probe installed; page remains 1."); hud_probe_status=2; }
    else if (hud_probe_status==-1) { log_message("HUD health routing probe not installed: code validation failed."); hud_probe_status=-2; }
#endif
#ifdef GUN_PAGE_ROUTING_PROBE
    if (page_routing_probe_status==1) { log_message("HUD page and getter routing probes installed; page remains 1."); page_routing_probe_status=2; }
    else if (page_routing_probe_status==-1) { log_message("HUD page or getter routing probe failed validation."); page_routing_probe_status=-2; }
#endif
#ifdef GUN_PLAYER_PROBE
    if (player_probe_status==1) { log_message("Player gun-record routing probe installed; ten-gun limit retained."); player_probe_status=2; }
    else if (player_probe_status==-1) { log_message("Player gun-record routing probe failed validation."); player_probe_status=-2; }
#endif
#ifdef GUN_FIRE_PROBE
    if (fire_probe_status==1) { log_message("Firing and camera routing probe installed; ten-gun limit retained."); fire_probe_status=2; }
    else if (fire_probe_status==-1) { log_message("Firing and camera routing probe failed validation."); fire_probe_status=-2; }
#endif
#ifdef GUN_DIGIT_PROBE
    if (digit_probe_status==1) { log_message("Digit selection probe installed; page remains 1."); digit_probe_status=2; }
    else if (digit_probe_status==-1) { log_message("Digit selection probe failed validation."); digit_probe_status=-2; }
#endif
#ifdef GUN_SESSION_PROBE
    if (session_probe_status==1) { log_message("Extra-record lifecycle probe installed; ten-gun limit retained."); session_probe_status=2; }
    else if (session_probe_status==-1) { log_message("Extra-record lifecycle probe failed validation."); session_probe_status=-2; }
#endif
#ifdef GUN_SHIP_STATION_PROBE
    if (ship_station_probe_status==1) { log_message("Ship station helper probe installed; ten-gun limit retained."); ship_station_probe_status=2; }
    else if (ship_station_probe_status==-1) { log_message("Ship station helper probe failed validation."); ship_station_probe_status=-2; }
#endif
#ifdef GUN_OWNER_PROBE
    if (owner_probe_status==1) { log_message("Ship owner registry relocation installed; ten-gun limit retained."); owner_probe_status=2; }
    else if (owner_probe_status==-1) { log_message("Ship owner registry relocation failed validation."); owner_probe_status=-2; }
#endif
#ifdef GUN_PLANE_STATION_PROBE
    if (plane_station_probe_status==1) { log_message("Plane owner and station probes installed; ten-gun limit retained."); plane_station_probe_status=2; }
    else if (plane_station_probe_status==-1) { log_message("Plane owner or station probe failed validation."); plane_station_probe_status=-2; }
#endif
#ifdef GUN_CORE_PROBE
    if (core_probe_status==1) { log_message("Selected-gun HUD and removal probe installed; ten-gun limit retained."); core_probe_status=2; }
    else if (core_probe_status==-1) { log_message("Selected-gun HUD or removal probe failed validation."); core_probe_status=-2; }
#endif
#ifdef GUN_RADAR_PAGE_PROBE
    if (radar_page_probe_status==1) { log_message("Paged radar position, status and label probes installed; page remains 1."); radar_page_probe_status=2; }
    else if (radar_page_probe_status==-1) { log_message("Paged radar probe failed validation."); radar_page_probe_status=-2; }
#endif
#ifdef GUN_WORLD_PROBE
    if (world_probe_status==1) { log_message("World station access probe installed; ten-gun limit retained."); world_probe_status=2; }
    else if (world_probe_status==-1) { log_message("World station access probe failed validation."); world_probe_status=-2; }
#endif
#ifdef GUN_AUX_PROBE
    if (aux_probe_status==1) { log_message("Auxiliary gun lookup and cleanup probe installed; ten-gun limit retained."); aux_probe_status=2; }
    else if (aux_probe_status==-1) { log_message("Auxiliary gun lookup or cleanup probe failed validation."); aux_probe_status=-2; }
#endif
#ifdef PG_RADAR_TEXTURE_CONTROL
    /* Keep the HUD and gun hooks active while leaving the stock radar texture alone. */
    return;
#endif
    if (!TryEnterCriticalSection(&map_lock)) return;
    if (!map_grid) goto done;
    sprite=*(unsigned *)((unsigned char *)hud+4);
    if (!sprite || sprite>96 || !*(unsigned char **)(ui+4)) goto done;
    object=*(unsigned char **)(ui+4)+(sprite-1)*0x7c; id=*(unsigned *)(object+0x2c);
    if (!id || id>256 || !*(unsigned char **)(tm+4)) goto done;
    entry=*(unsigned char **)(tm+4)+(id-1)*0x54;
    texture=*(void **)(entry+0x50); if (!texture) goto done;
    vtable=*(void ***)texture;
    if (((get_desc_fn)vtable[14])(texture,0,&desc)<0) goto done;
    if (reported_serial!=map_serial) {
        char message[150];
        snprintf(message,sizeof message,"Radar texture: %u x %u, format %u",desc.width,desc.height,desc.format);
        log_message(message); reported_serial=map_serial;
    }
    if (!desc.width || desc.width>128 || desc.width!=desc.height || desc.format!=21) goto done;
    /* The diagnostic executable already records the game's actual radar
       angle at this address before transforming its markers. */
    angle=(*(volatile float *)0x794100)*0.017453292519943295f; c=(float)cos(angle); s=(float)sin(angle);
    center=(float *)(game+0x2d390);
    if (!terrain_radar_render(pixels,desc.width,desc.height,map_grid,map_cols,map_rows,center[0],center[2],c,s,-s,c,2800.0f,0)) goto done;
    if (((lock_fn)vtable[16])(texture,0,&lock,NULL,0)<0) goto done;
    if (lock.bits && lock.pitch>=(int)(desc.width*4)) for(y=0;y<desc.height;y++) {
        unsigned *dest=(unsigned *)((unsigned char *)lock.bits+y*lock.pitch);
        for(x=0;x<desc.width;x++) dest[x]=pixels[y*desc.width+x];
    }
    ((unlock_fn)vtable[17])(texture,0);
done:
    LeaveCriticalSection(&map_lock);
}

extern void capture_hook(void);
extern void draw_hook(void);
#ifdef PG_HIGH_SIMULATION_RATE
void profile_terrain_draw(void *hud) {
    extern void update_torpedo_radar_palette(void);
    update_torpedo_radar_palette();
    int64_t start = begin_draw_section();
    draw_terrain(hud);
    end_draw_section(DRAW_RADAR, start);
}
#endif
#ifdef GUN_PAGE_PREVIEW
extern void page_preview_hook(void);
#endif

static int patch_jump(uintptr_t at,const unsigned char *expected,unsigned len,void *target) {
    DWORD old; unsigned char *p=(unsigned char *)at; int32_t delta;
    if (len<5 || memcmp(p,expected,len) || !VirtualProtect(p,len,PAGE_EXECUTE_READWRITE,&old)) return 0;
    delta=(int32_t)((uintptr_t)target-at-5); p[0]=0xe9; memcpy(p+1,&delta,4);
    if (len>5) memset(p+5,0x90,len-5);
    FlushInstructionCache(GetCurrentProcess(),p,len); VirtualProtect(p,len,old,&old); return 1;
}

#if defined(GUN_PAGE_PREVIEW) || defined(PG_HIGH_FRAME_RATE)
static int patch_call(uintptr_t at,const unsigned char *expected,void *target) {
    DWORD old; unsigned char *p=(unsigned char *)at; int32_t delta;
    if (memcmp(p,expected,5) || !VirtualProtect(p,5,PAGE_EXECUTE_READWRITE,&old)) return 0;
    delta=(int32_t)((uintptr_t)target-at-5); p[0]=0xe8; memcpy(p+1,&delta,4);
    FlushInstructionCache(GetCurrentProcess(),p,5); VirtualProtect(p,5,old,&old); return 1;
}
#endif

#ifdef PG_SCALED_CURSOR
int script_sfx_muted;

static void __attribute__((thiscall)) set_script_sfx_muted(void *game, int muted) {
    typedef void (__attribute__((thiscall)) *mute_fn)(void *, int);
    unsigned char *settings = *(unsigned char **)((unsigned char *)game + 0x1c4);
    float *sfx_level = (float *)(settings + 0x2f04);
    float preferred_level = *sfx_level;
    /* The native unmute reads its backup. Use the current preference, which
       can have changed in Options since the script muted playback. */
    if (!muted) *(float *)0x69afa4 = preferred_level;
    script_sfx_muted = muted != 0;
    ((mute_fn)(uintptr_t)0x4a4860)(game, muted);
    *sfx_level = preferred_level;
}
#endif

static int install_import_hook(void) {
    unsigned char *base=(unsigned char *)GetModuleHandleA(NULL); IMAGE_DOS_HEADER *dos=(IMAGE_DOS_HEADER *)base;
    IMAGE_NT_HEADERS *nt=(IMAGE_NT_HEADERS *)(base+dos->e_lfanew);
    IMAGE_IMPORT_DESCRIPTOR *d=(IMAGE_IMPORT_DESCRIPTOR *)(base+nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    for (;d->Name;d++) if (!lstrcmpiA((char *)(base+d->Name),"KERNEL32.dll")) {
        IMAGE_THUNK_DATA *names=(IMAGE_THUNK_DATA *)(base+d->OriginalFirstThunk), *slots=(IMAGE_THUNK_DATA *)(base+d->FirstThunk);
        for (;names->u1.AddressOfData;names++,slots++) if (!(names->u1.Ordinal & IMAGE_ORDINAL_FLAG)) {
            IMAGE_IMPORT_BY_NAME *n=(IMAGE_IMPORT_BY_NAME *)(base+names->u1.AddressOfData);
            if (!strcmp((char *)n->Name,"CreateFileA")) {
                DWORD old; if (!VirtualProtect(&slots->u1.Function,sizeof(void *),PAGE_READWRITE,&old)) return 0;
                real_create_file=(void *)slots->u1.Function; slots->u1.Function=(DWORD)(uintptr_t)intercepted_create_file;
                VirtualProtect(&slots->u1.Function,sizeof(void *),old,&old); return 1;
            }
        }
    }
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID reserved) {
    static const unsigned char capture[]={0xe9,0x10,0x97,0x31,0x00,0x90,0x90};
    static const unsigned char draw[]={0x8b,0xf4,0x8b,0x55,0x08};
#ifdef GUN_PAGE_PREVIEW
    static const unsigned char page_call[]={0xe8,0x29,0x72,0xf8,0xff};
#endif
    (void)instance; (void)reserved;
    if (reason==DLL_PROCESS_ATTACH) {
        HANDLE worker; InitializeCriticalSection(&map_lock);
        if (memcmp((void *)0x47a8eb,capture,sizeof capture) || memcmp((void *)0x47b4c3,draw,sizeof draw)) return FALSE;
#ifdef GUN_PAGE_PREVIEW
        if (memcmp((void *)0x47aec1,page_call,sizeof page_call)) return FALSE;
#endif
        if (!install_import_hook() || !patch_jump(0x47b4c3,draw,sizeof draw,draw_hook)) return FALSE;
#ifdef PG_HIGH_FRAME_RATE
        extern void __attribute__((thiscall)) record_simulation_tick(void *);
        extern void high_rate_draw_hook(void);
        static const unsigned char simulation_call[]={0xe8,0x09,0xf6,0xf5,0xff};
        static const unsigned char draw_gate[]={0x74,0x08,0x8b,0x4d,0xf0};
        static const unsigned char draw_call[]={0xe8,0x78,0x02,0xf6,0xff};
        unsigned char *draw_skip = (unsigned char *)0x4a2b4d;
        DWORD old_draw_protection;
        if (memcmp((void *)0x4a2b18,simulation_call,sizeof simulation_call) ||
            memcmp((void *)0x4a2b4c,draw_gate,sizeof draw_gate) ||
            memcmp((void *)0x4a2b51,draw_call,sizeof draw_call)) return FALSE;
        if (!patch_call(0x4a2b18,simulation_call,record_simulation_tick) ||
            !patch_call(0x4a2b51,draw_call,high_rate_draw_hook) ||
            !VirtualProtect(draw_skip,1,PAGE_EXECUTE_READWRITE,&old_draw_protection)) return FALSE;
        /* Let the scheduler run even if the engine did not advance a tick. */
        *draw_skip = 0;
        FlushInstructionCache(GetCurrentProcess(),draw_skip,1);
        VirtualProtect(draw_skip,1,old_draw_protection,&old_draw_protection);
#ifdef PG_HIGH_SIMULATION_RATE
        extern void __attribute__((thiscall)) record_script_clock(void *);
        extern void __attribute__((thiscall)) trace_simulation_entities(void *);
        extern void scale_fast_simulation_ship_step(void *,float *);
        extern void fast_simulation_player_hook(void);
        extern void fast_simulation_air_path_hook(void);
        extern void fast_simulation_zoom_return_hook(void);
        extern void fast_simulation_gravity_hook(void);
        extern void fast_simulation_spin_hook(void);
        extern void fast_simulation_ship_rock_phase_hook(void);
        extern void fast_simulation_air_turn_input_hook(void);
        extern void fast_simulation_air_turn_hook(void);
        extern void fast_simulation_air_idle_turn_hook(void);
        extern void fast_simulation_air_turn_decay_hook(void);
        extern void fast_simulation_air_idle_decay_hook(void);
        extern void fast_simulation_air_idle_damping_hook(void);
        extern void torpedo_radar_palette_hook(void);
        extern void *integrate_fast_displacement(void *,const float *,const float *);
        static const struct {
            uintptr_t address;
            unsigned char original[6];
            void (*hook)(void);
        } angular_motion[] = {
            {0x4ab07a, {0xdc,0x05,0x00,0x1a,0x61,0x00}, fast_simulation_ship_rock_phase_hook},
            {0x4a9642, {0xd8,0x80,0x28,0x02,0x00,0x00}, fast_simulation_air_turn_input_hook},
            {0x4a9700, {0xd8,0x35,0x4c,0x0d,0x61,0x00}, fast_simulation_air_turn_hook},
            {0x4a91dd, {0xd8,0x82,0x28,0x02,0x00,0x00}, fast_simulation_air_idle_turn_hook},
            {0x4a9718, {0xdc,0x0d,0xc8,0x90,0x61,0x00}, fast_simulation_air_turn_decay_hook},
            {0x4a91f2, {0xdc,0x0d,0xc8,0x90,0x61,0x00}, fast_simulation_air_idle_decay_hook},
            {0x4a91c8, {0xdc,0x0d,0xd0,0x1b,0x61,0x00}, fast_simulation_air_idle_damping_hook},
        };
        static const unsigned char event_call[]={0xe8,0x71,0x1e,0xf6,0xff};
        static const unsigned char entity_update_call[]={0xe8,0xa4,0xaa,0x2e,0x00};
        static const unsigned char ship_speed_call[]={0xe8,0x50,0x09,0,0};
        static const unsigned char player_call[]={0xff,0x50,0x08,0x3b,0xf4};
        static const unsigned char aircraft_path_step[]={0xd8,0x80,0x14,0x01,0,0};
        static const unsigned char aircraft_translation[]={0xe8,0x31,0x76,0xf5,0xff};
        static const unsigned char zoom_return[]={0xd8,0x80,0x8c,0xc3,0,0};
        static const unsigned char ballistic_translation[]={0xe8,0x23,0x6a,0xf5,0xff};
        static const unsigned char ballistic_gravity[]={0xd8,0xa1,0,0x01,0,0};
        static const unsigned char ballistic_spin[]={0xd8,0x81,0xf0,0,0,0};
        static const unsigned char torpedo_palette[]={
            0xa1,0x7c,0xa0,0x69,0x00,0x99,0xb9,0x06,0,0,0,0xf7,0xf9,
            0x8b,0xc2,0x99,0xb9,0x03,0,0,0,0xf7,0xf9
        };
#ifdef PG_UPDATE_PROFILE
        extern void profile_dispatch(void);
        extern int install_boundaries(int (*)(uintptr_t,const unsigned char *,void *));
        if (!install_boundaries(patch_call)) return FALSE;
#ifdef PG_AUDIO60
        extern int install_audio60(int (*)(uintptr_t,const unsigned char *,void *));
        if (!install_audio60(patch_call)) return FALSE;
#endif
        static const unsigned char dispatch[]={0x8b,0xf4,0xff,0x50,0x08};
        if (!patch_call(0x461338,dispatch,profile_dispatch)) return FALSE;
#endif
        if (!patch_call(0x4a15cf,event_call,record_script_clock) ||
            !patch_call(0x4a15db,entity_update_call,trace_simulation_entities) ||
            !patch_call(0x78c22c,ship_speed_call,scale_fast_simulation_ship_step) ||
            !patch_jump(0x4a1602,player_call,sizeof player_call,fast_simulation_player_hook) ||
            !patch_jump(0x4a8964,aircraft_path_step,sizeof aircraft_path_step,fast_simulation_air_path_hook) ||
            !patch_call(0x4a9f65,aircraft_translation,integrate_fast_displacement) ||
            !patch_jump(0x4b541e,zoom_return,sizeof zoom_return,fast_simulation_zoom_return_hook) ||
            !patch_call(0x4aab73,ballistic_translation,integrate_fast_displacement) ||
            !patch_jump(0x4aab96,ballistic_gravity,sizeof ballistic_gravity,fast_simulation_gravity_hook) ||
            !patch_jump(0x4aac9e,ballistic_spin,sizeof ballistic_spin,fast_simulation_spin_hook) ||
            !patch_jump(0x47b706,torpedo_palette,sizeof torpedo_palette,torpedo_radar_palette_hook)) return FALSE;
        log_message("Torpedo radar colors alternate every 50 ms.");
        for (unsigned i = 0; i < sizeof angular_motion / sizeof angular_motion[0]; ++i) {
            if (!patch_jump(angular_motion[i].address, angular_motion[i].original,
                            sizeof angular_motion[i].original, angular_motion[i].hook))
                return FALSE;
        }
#endif
#endif
#ifdef PG_SCALED_CURSOR
        extern void background_input_error_hook(void);
        extern void script_sfx_playback_level_hook(void), script_sfx_apply_level_hook(void);
        static const unsigned char input_error[]={0x0f,0xbf,0x05,0x6c,0xa1,0x65,0x00};
        static const unsigned char mute_sfx[]={0xe8,0x72,0x26,0xf8,0xff};
        static const unsigned char restore_sfx[]={0xe8,0x29,0x3b,0xf8,0xff};
        static const unsigned char load_sfx[]={0xd9,0x80,0x04,0x2f,0x00,0x00};
        static const unsigned char apply_sfx[]={0x8b,0x82,0x04,0x2f,0x00,0x00};
        if (!patch_jump(0x42c901,input_error,sizeof input_error,background_input_error_hook) ||
            !patch_call(0x4805b8,mute_sfx,set_script_sfx_muted) ||
            !patch_call(0x47f101,restore_sfx,set_script_sfx_muted) ||
            !patch_jump(0x4a71f0,load_sfx,sizeof load_sfx,script_sfx_playback_level_hook) ||
            !patch_jump(0x49eaf9,apply_sfx,sizeof apply_sfx,script_sfx_apply_level_hook)) return FALSE;
        log_message("Background input log filter and SFX preference preservation installed.");
        static const unsigned char cursor_draw[]={0xe9,0xfb,0x77,0x04,0x00};
        static const unsigned char present_frame[]={0xe9,0x38,0xae,0x00,0x00};
        log_message(patch_jump(0x401e60,cursor_draw,sizeof cursor_draw,draw_scaled_cursor)
            ? "Gameplay cursor sprite filter installed." : "Gameplay cursor sprite filter could not be installed.");
        native_hud_frame_hook_installed = patch_jump(0x4033c3,present_frame,sizeof present_frame,present_scaled_frame);
        log_message(native_hud_frame_hook_installed
            ? "Native HUD and Windows cursor frame hook installed." : "Native HUD and Windows cursor frame hook could not be installed.");
        static const unsigned char armor_draw[]={0xe8,0xf5,0x70,0xf8,0xff};
        static const unsigned char score_draw[]={0xe8,0x2c,0x6c,0xf8,0xff};
#ifndef PG_NATIVE_SCENE
        static const unsigned char button_draw[]={0x8b,0x8d,0xf8,0xfe,0xff,0xff,0xff,0x52,0x1c};
#endif
        if (native_hud_frame_hook_installed) {
            BOOL armor = patch_call(0x47aff5,armor_draw,native_armor_hud);
            BOOL score = patch_call(0x47b4be,score_draw,native_score_hud);
            log_message(armor && score ? "Native armor and score hooks installed." : "Native armor or score hook could not be installed.");
#ifndef PG_NATIVE_SCENE
            log_message(patch_jump(0x47b324,button_draw,sizeof button_draw,native_gun_button_hook)
                ? "Native gun button hook installed." : "Native gun button hook could not be installed.");
#endif
        }
#ifdef PG_D3D9_WRAPPER_TEST
        extern float *gun_aim_direction(float *, float, float);
        extern float *__attribute__((thiscall)) gun_aim_up(float *, float, float, float);
        static const unsigned char camera_direction[] = {0xe8,0x2a,0xea,0xf4,0xff};
        static const unsigned char reticle_basis_direction[] = {0xe8,0x19,0xe6,0xf4,0xff};
        static const unsigned char barrel_direction[] = {0xe8,0xc3,0xe3,0xf4,0xff};
        static const unsigned char reticle_basis_up[] = {0xe8,0xb2,0xc9,0xf4,0xff};
        if (!patch_call(0x4b4a66,camera_direction,gun_aim_direction) ||
            !patch_call(0x4b4e77,reticle_basis_direction,gun_aim_direction) ||
            !patch_call(0x4b50cd,barrel_direction,gun_aim_direction) ||
            !patch_call(0x4b4f4a,reticle_basis_up,gun_aim_up)) return FALSE;
        log_message("Tilted gun camera and aiming vectors use the mount rotation.");
        extern void wide_station_background_hook(void), wide_station_bank_hook(void), wide_station_icon_hook(void);
        extern void wide_radar_end_hook(void);
        extern void __attribute__((thiscall)) draw_wide_mission_title(void *, void *);
        static const unsigned char title_draw[] = {0xe8,0x8a,0x13,0xf6,0xff};
        static const unsigned char radar_epilogue[] = {0x81,0xc4,0xc0,0x01,0x00,0x00};
        if (!patch_call(0x4a25d9,title_draw,draw_wide_mission_title) ||
            !patch_jump(0x47be2e,radar_epilogue,sizeof radar_epilogue,wide_radar_end_hook)) return FALSE;
        log_message("Mission title and radar anchored to the widescreen corners.");
        static const unsigned char console_draw[] = {0x8b,0x8d,0x30,0xff,0xff,0xff,0xff,0x52,0x1c};
        static const unsigned char station_loop[] = {0xc7,0x45,0xb0,0x00,0x00,0x00,0x00};
        static const unsigned char weapon_icon[] = {0x8b,0x8d,0xf0,0xfe,0xff,0xff,0xff,0x50,0x1c};
        if (memcmp((void *)0x47acfa,console_draw,sizeof console_draw) ||
            memcmp((void *)0x47affa,station_loop,sizeof station_loop) ||
            memcmp((void *)0x47b3e0,weapon_icon,sizeof weapon_icon)) return FALSE;
        if (!patch_jump(0x47acfa,console_draw,sizeof console_draw,wide_station_background_hook) ||
            !patch_jump(0x47affa,station_loop,sizeof station_loop,wide_station_bank_hook) ||
            !patch_jump(0x47b3e0,weapon_icon,sizeof weapon_icon,wide_station_icon_hook)) return FALSE;
        log_message("Full-width twenty-gun console hooks installed.");
#endif
#ifdef PG_NATIVE_SCENE
        extern void *copy_native_sprite(void *,const void *,size_t);
        extern void *fill_native_glyph(void *,const void *,DWORD,float,float);
        extern void native_menu_image_hook(void);
        static const unsigned char copy_sprite[]={0xe8,0xcd,0xa6,0x0e,0x00};
        static const unsigned char fill_glyph[]={0xe9,0x6c,0xb8,0x04,0x00};
        static const unsigned char copy_menu_image[]={0xff,0x51,0x70,0x3b,0xf4};
        BOOL sprite_scaled = patch_call(0x4286ce,copy_sprite,copy_native_sprite);
        BOOL glyph_scaled = patch_jump(0x40182f,fill_glyph,sizeof fill_glyph,fill_native_glyph);
        log_message(sprite_scaled && glyph_scaled
            ? "Native sprite and font scaling installed." : "Native sprite or font scaling could not be installed.");
        log_message(patch_jump(0x425b2d,copy_menu_image,sizeof copy_menu_image,native_menu_image_hook)
            ? "Native in-mission menu scaling installed." : "Native in-mission menu scaling could not be installed.");
#ifdef PG_WIDE_PRESENTATION
        extern void wide_projection_hook(void), wide_menu_mouse_hook(void);
        extern unsigned char __attribute__((thiscall)) begin_wide_scene(void *);
        static const unsigned char begin_scene[]={0xe9,0x44,0xbd,0x00,0x00};
        static const unsigned char projection_call[]={0xff,0x90,0x94,0x00,0x00,0x00,0x3b,0xf4};
        static const unsigned char mouse_draw[]={0x8b,0x4d,0xfc,0x83,0x79,0x10,0x00};
        if (!patch_jump(0x402207,begin_scene,sizeof begin_scene,begin_wide_scene) ||
            !patch_jump(0x40eadd,projection_call,sizeof projection_call,wide_projection_hook) ||
            !patch_jump(0x449760,mouse_draw,sizeof mouse_draw,wide_menu_mouse_hook)) return FALSE;
        log_message("Widescreen projection and centered menu input installed.");
#endif
#endif
#endif
#ifdef MESH_COLLISION_PROFILE
        extern void __attribute__((thiscall)) timed_collision_pass(void *);
        static const unsigned char original_collision_call[]={0xe8,0x15,0xfe,0xf5,0xff};
        static const unsigned char expanded_entity_capacity[]={0xc7,0x81,0x04,0x10,0,0,0,4,0,0};
        if (memcmp((void *)0x460a04,expanded_entity_capacity,sizeof expanded_entity_capacity) ||
            !patch_call(0x4a15e7,original_collision_call,timed_collision_pass)) return FALSE;
#ifdef PG_HIGH_SIMULATION_RATE
        extern int use_original_collision_pass(void);
        extern void collision_range_hook(void);
        static const unsigned char collision_distance_setup[]={0x8d,0x85,0x54,0xff,0xff,0xff};
        if (!use_original_collision_pass() &&
            !patch_jump(0x45f332,collision_distance_setup,sizeof collision_distance_setup,collision_range_hook))
            return FALSE;
#endif
#endif
#ifdef GUN_PAGE_PREVIEW
        if (!patch_call(0x47aec1,page_call,page_preview_hook)) return FALSE;
#endif
#ifdef GUN_ALLOCATOR_PROBE
        allocator_probe_status=install_allocator_probe()?1:-1;
#endif
#ifdef GUN_AMMO_PROBE
        ammo_probe_status=install_ammo_probe()?1:-1;
#endif
#ifdef GUN_HUD_PROBE
        hud_probe_status=install_hud_probe()?1:-1;
#endif
#ifdef GUN_PAGE_ROUTING_PROBE
        page_routing_probe_status=(install_getter_probe() && install_hud_page_probe())?1:-1;
#endif
#ifdef GUN_PLAYER_PROBE
        player_probe_status=install_player_probe()?1:-1;
#endif
#ifdef GUN_FIRE_PROBE
        fire_probe_status=install_fire_probe()?1:-1;
#endif
#ifdef GUN_DIGIT_PROBE
        digit_probe_status=install_digit_probe()?1:-1;
#endif
#ifdef GUN_SESSION_PROBE
        session_probe_status=install_session_probe()?1:-1;
#endif
#ifdef GUN_SHIP_STATION_PROBE
        ship_station_probe_status=install_ship_station_probe()?1:-1;
#endif
#ifdef GUN_OWNER_PROBE
        owner_probe_status=install_ship_owner_probe()?1:-1;
#endif
#ifdef GUN_PLANE_STATION_PROBE
        plane_station_probe_status=(install_plane_owner_probe() && install_plane_station_probe())?1:-1;
#endif
#ifdef GUN_CORE_PROBE
        core_probe_status=install_core_station_probe()?1:-1;
#endif
#ifdef GUN_RADAR_PAGE_PROBE
        radar_page_probe_status=(install_radar_probe() && install_radar_label_probe())?1:-1;
#endif
#ifdef GUN_WORLD_PROBE
        world_probe_status=install_world_station_probe()?1:-1;
#endif
#ifdef GUN_AUX_PROBE
        aux_probe_status=install_aux_station_probe()?1:-1;
#endif
#ifdef GUN_TWENTY_EXPERIMENT
        if(allocator_probe_status==1 && ammo_probe_status==1 && hud_probe_status==1 && page_routing_probe_status==1 &&
           player_probe_status==1 && fire_probe_status==1 && digit_probe_status==1 && session_probe_status==1 &&
           ship_station_probe_status==1 && owner_probe_status==1 && plane_station_probe_status==1 &&
           core_probe_status==1 && radar_page_probe_status==1 && world_probe_status==1 && aux_probe_status==1) {
            gun_twenty_arm(); twenty_arm_status=1;
        } else twenty_arm_status=-1;
#endif
        worker=CreateThread(NULL,0,map_worker,NULL,0,NULL); if (!worker) return FALSE; CloseHandle(worker);
    }
    return TRUE;
}
