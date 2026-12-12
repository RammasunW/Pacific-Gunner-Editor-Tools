#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "entity_ids.h"

#define ID_REGISTRY_ADDRESS ((uintptr_t)0x00732b40)
#define ID_ERRORS_ADDRESS ((uintptr_t)0x00789760)
static struct entity_ids snapshot;

static int read_exact(HANDLE h, uintptr_t address, void *out, size_t size) {
    SIZE_T got = 0;
    return address && ReadProcessMemory(h,(void *)address,out,size,&got) && got==size;
}

static void record(HANDLE h, FILE *out, double seconds) {
    unsigned errors = 0;
    unsigned skips = 0, accepts = 0;
    unsigned tagged=0, ignored=0, tag_errors=0;
    uintptr_t owners[10] = {0};
    uintptr_t game=0, player=0;
    int selected=-1;
    float aim[3]={0}, lo[3]={0}, hi[3]={0}, slot_health[3]={0}, sx[3]={0}, sz[3]={0};
    size_t i;
    if (!read_exact(h,ID_REGISTRY_ADDRESS,&snapshot,sizeof(snapshot)) || snapshot.count>ENTITY_IDS_MAX) return;
    read_exact(h,ID_ERRORS_ADDRESS,&errors,sizeof(errors));
    read_exact(h,0x00789778,&skips,sizeof(skips));
    read_exact(h,0x0078976c,&accepts,sizeof(accepts));
    read_exact(h,0x00789764,&tagged,sizeof(tagged));
    read_exact(h,0x00789768,&ignored,sizeof(ignored));
    read_exact(h,0x00789770,&tag_errors,sizeof(tag_errors));
    read_exact(h,0x006b2ae0,owners,sizeof(owners));
    if (read_exact(h,0x00699bc4,&game,sizeof(game)) && game &&
        read_exact(h,game+0x1c8,&player,sizeof(player)) && player) {
        unsigned n;
        read_exact(h,player+0xb328,&selected,sizeof(selected));
        for(n=0;n<3;n++) {
            read_exact(h,game+0x2c888+n*0x11c,&aim[n],sizeof(float));
            read_exact(h,game+0x2c8e0+n*0x11c,&lo[n],sizeof(float));
            read_exact(h,game+0x2c8e4+n*0x11c,&hi[n],sizeof(float));
            read_exact(h,game+0x2c8f8+n*0x11c,&slot_health[n],sizeof(float));
            read_exact(h,game+0x2c878+n*0x11c,&sx[n],sizeof(float));
            read_exact(h,game+0x2c880+n*0x11c,&sz[n],sizeof(float));
        }
    }
    for (i=0; i<snapshot.count; ++i) {
        unsigned mask=0, j;
        struct entity_id_entry *entry=&snapshot.entries[i];
        unsigned short life_state=0xffff;
        uintptr_t pose=0;
        int owner_slot=-1;
        float ship_heading=0;
        float life=0, x=0, z=0;
        if (entry->object) {
            read_exact(h,(uintptr_t)entry->object+0x282,&life_state,sizeof(life_state));
            read_exact(h,(uintptr_t)entry->object+0x2c4,&life,sizeof(life));
            read_exact(h,(uintptr_t)entry->object+0xf4,&x,sizeof(x));
            read_exact(h,(uintptr_t)entry->object+0xfc,&z,sizeof(z));
            read_exact(h,(uintptr_t)entry->object+0x3830,&owner_slot,sizeof(owner_slot));
            if (read_exact(h,(uintptr_t)entry->object+0xa0,&pose,sizeof(pose)) && pose)
                read_exact(h,pose+0x10,&ship_heading,sizeof(ship_heading));
        }
        entry->name[ENTITY_ID_NAME_MAX]=0;
        for (j=0;j<10;j++) if (entry->object && owners[j] == (uintptr_t)entry->object) mask |= 1u << j;
        fprintf(out,"%.1f,%s,%lu,%d,%p,%u,%.2f,%.2f,%.2f,%u,%u,%u,%u,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%u,%u,%u\n",seconds,entry->name,
                (unsigned long)entry->event_ordinal,(int)entry->state,entry->object,
                (unsigned)life_state,life,x,z,errors,accepts,skips,mask,selected,
                aim[0],lo[0],hi[0],aim[1],lo[1],hi[1],aim[2],lo[2],hi[2],owner_slot,ship_heading,
                slot_health[0],slot_health[1],slot_health[2],sx[0],sz[0],sx[1],sz[1],sx[2],sz[2],
                tagged,ignored,tag_errors);
    }
    if (snapshot.count) fflush(out);
}

int main(void) {
    STARTUPINFOA si={0}; PROCESS_INFORMATION pi={0}; SYSTEMTIME now;
    char exe[MAX_PATH], filename[MAX_PATH], *slash;
    HANDLE file; int fd; FILE *out; DWORD start;
    if (!GetModuleFileNameA(NULL,exe,sizeof(exe))) return 1;
    slash=strrchr(exe,'\\');
    if (!slash || (size_t)(slash-exe)+42>=sizeof(exe)) return 1;
    strcpy(slash+1,"PacificGunner-carrier-condition-v3.exe");
    *slash=0; if (!SetCurrentDirectoryA(exe)) return 1; *slash='\\';
    si.cb=sizeof(si);
    if (!CreateProcessA(exe,NULL,NULL,NULL,FALSE,0,NULL,NULL,&si,&pi)) {
        printf("Could not start the game (Windows error %lu).\n",(unsigned long)GetLastError()); return 1;
    }
    CloseHandle(pi.hThread); GetLocalTime(&now);
    snprintf(filename,sizeof(filename),"carrier-diagnostic-%04u%02u%02u-%02u%02u%02u-%lu.csv",
             now.wYear,now.wMonth,now.wDay,now.wHour,now.wMinute,now.wSecond,(unsigned long)pi.dwProcessId);
    file=CreateFileA(filename,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if (file==INVALID_HANDLE_VALUE) { CloseHandle(pi.hProcess); return 1; }
    fd=_open_osfhandle((intptr_t)file,_O_WRONLY|_O_TEXT);
    if (fd<0) { CloseHandle(file); CloseHandle(pi.hProcess); return 1; }
    out=_fdopen(fd,"w"); if (!out) { _close(fd); CloseHandle(pi.hProcess); return 1; }
    fputs("seconds,id,event_ordinal,id_state,object,game_state,health,x,z,id_errors,accepted,skipped\n",out); fflush(out);
    printf("Game started. Recording %s. Keep this window open.\n",filename);
    start=GetTickCount();
    while (WaitForSingleObject(pi.hProcess,1000)==WAIT_TIMEOUT)
        record(pi.hProcess,out,(GetTickCount()-start)/1000.0);
    fclose(out); CloseHandle(pi.hProcess);
    printf("Diagnostic saved: %s\nPress Enter to close.\n",filename); getchar();
    return 0;
}
