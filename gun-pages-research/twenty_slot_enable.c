#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int prepare_engine_slot_limits(unsigned char *,size_t);
int prepare_extended_player_limits(unsigned char *,size_t);
int prepare_ship_owner_limits(unsigned char *,size_t);
int prepare_plane_owner_limits(unsigned char *,size_t);
#ifdef GUN_RADAR_ALL_20
int validate_radar_all(void),install_radar_all(void);
#endif
static int armed,attempted;
static unsigned char player_before[0x3000],player_after[0x3000];
static unsigned char engine_before[0x1000],engine_after[0x1000];
static unsigned char ship_before[0x2000],ship_after[0x2000];
static unsigned char plane_before[0x1000],plane_after[0x1000];
static unsigned char defeat_before[4],defeat_after[4];
struct region { uintptr_t address; size_t length; unsigned char *before,*after; DWORD protection; };
static void record(const char *message) {
#ifdef GUN_TWENTY_INSTALL_TEST
    (void)message;
#else
    FILE *f=fopen("gun-twenty-test.log","a");
    if(f) { fprintf(f,"%s\n",message); fclose(f); }
#endif
}
void gun_twenty_arm(void) { armed=1; }
#ifdef GUN_TWENTY_INSTALL_TEST
void gun_twenty_test_reset(void) { armed=attempted=0; }
#endif
void gun_twenty_enable_when_ready(void) {
#ifdef GUN_TWENTY_INSTALL_TEST
    extern unsigned char gun_twenty_test_player[0x3000],gun_twenty_test_engine[0x1000],gun_twenty_test_ship[0x2000],gun_twenty_test_plane[0x1000],gun_twenty_test_defeat[4];
    struct region r[]={
        {(uintptr_t)gun_twenty_test_player,0x3000,player_before,player_after,0},
        {(uintptr_t)gun_twenty_test_engine,0x1000,engine_before,engine_after,0},
        {(uintptr_t)gun_twenty_test_ship,0x2000,ship_before,ship_after,0},
        {(uintptr_t)gun_twenty_test_plane,0x1000,plane_before,plane_after,0},
        {(uintptr_t)gun_twenty_test_defeat,4,defeat_before,defeat_after,0}
    };
#else
    struct region r[]={
        {0x4b3000,0x3000,player_before,player_after,0},
        {0x4b6000,0x1000,engine_before,engine_after,0},
        {0x6af000,0x2000,ship_before,ship_after,0},
        {0x78c000,0x1000,plane_before,plane_after,0},
        {0x4a3eb3,4,defeat_before,defeat_after,0}
    };
#endif
    size_t i,j,protected_count=0; int success=0;
    if(!armed || attempted) return;
    attempted=1;
    for(i=0;i<5;i++) {
        memcpy(r[i].before,(void *)r[i].address,r[i].length);
        memcpy(r[i].after,r[i].before,r[i].length);
    }
    if(!prepare_extended_player_limits(player_after,sizeof player_after) ||
       !prepare_engine_slot_limits(engine_after,sizeof engine_after) ||
       !prepare_ship_owner_limits(ship_after,sizeof ship_after) ||
       !prepare_plane_owner_limits(plane_after,sizeof plane_after) ||
       memcmp(defeat_after,"\x83\x7d\xf4\x0a",4)) {
        record("ERROR: 20-slot limit validation failed; ten-slot limits retained."); return;
    }
    defeat_after[3]=20;
#ifdef GUN_RADAR_ALL_20
    if(!validate_radar_all()) { record("ERROR: 20-position radar validation failed; ten-slot limits retained."); return; }
#endif
    for(i=0;i<5;i++) {
        if(!VirtualProtect((void *)r[i].address,r[i].length,PAGE_EXECUTE_READWRITE,&r[i].protection)) goto failure;
        protected_count++;
    }
    for(i=0;i<5;i++) if(memcmp((void *)r[i].address,r[i].before,r[i].length)) goto failure;
#ifdef GUN_RADAR_ALL_20
    if(!install_radar_all()) goto failure;
#endif
    for(i=0;i<5;i++) for(j=0;j<r[i].length;j++)
        if(r[i].before[j]!=r[i].after[j]) ((unsigned char *)r[i].address)[j]=r[i].after[j];
    for(i=0;i<5;i++) FlushInstructionCache(GetCurrentProcess(),(void *)r[i].address,r[i].length);
    success=1;
    record("Enabled the experimental 20-slot limits after extra-record construction.");
failure:
    while(protected_count) {
        DWORD ignored; --protected_count;
        VirtualProtect((void *)r[protected_count].address,r[protected_count].length,r[protected_count].protection,&ignored);
    }
    if(!success) record("ERROR: 20-slot limit installation failed; ten-slot limits retained.");
}
