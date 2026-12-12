#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "entity_ids.h"

#define ID_REGISTRY_ADDRESS ((uintptr_t)0x00730200)
#define ID_ERRORS_ADDRESS ((uintptr_t)0x00786e20)
static struct entity_ids snapshot;

static int read_exact(HANDLE h, uintptr_t address, void *out, size_t size) {
    SIZE_T got = 0;
    return address && ReadProcessMemory(h,(void *)address,out,size,&got) && got==size;
}

static void record(HANDLE h, FILE *out, double seconds) {
    unsigned errors = 0;
    unsigned skips = 0, accepts = 0;
    uintptr_t owners[10] = {0};
    size_t i;
    if (!read_exact(h,ID_REGISTRY_ADDRESS,&snapshot,sizeof(snapshot)) || snapshot.count>ENTITY_IDS_MAX) return;
    read_exact(h,ID_ERRORS_ADDRESS,&errors,sizeof(errors));
    read_exact(h,0x00786e2c,&skips,sizeof(skips));
    read_exact(h,0x00786e24,&accepts,sizeof(accepts));
    read_exact(h,0x006b01a0,owners,sizeof(owners));
    for (i=0; i<snapshot.count; ++i) {
        unsigned mask=0, j;
        struct entity_id_entry *entry=&snapshot.entries[i];
        unsigned short life_state=0xffff;
        float life=0, x=0, z=0;
        if (entry->object) {
            read_exact(h,(uintptr_t)entry->object+0x282,&life_state,sizeof(life_state));
            read_exact(h,(uintptr_t)entry->object+0x2c4,&life,sizeof(life));
            read_exact(h,(uintptr_t)entry->object+0xf4,&x,sizeof(x));
            read_exact(h,(uintptr_t)entry->object+0xfc,&z,sizeof(z));
        }
        entry->name[ENTITY_ID_NAME_MAX]=0;
        for (j=0;j<10;j++) if (entry->object && owners[j] == (uintptr_t)entry->object) mask |= 1u << j;
        fprintf(out,"%.1f,%s,%lu,%d,%p,%u,%.2f,%.2f,%.2f,%u,%u,%u,%u\n",seconds,entry->name,
                (unsigned long)entry->event_ordinal,(int)entry->state,entry->object,
                (unsigned)life_state,life,x,z,errors,accepts,skips,mask);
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
