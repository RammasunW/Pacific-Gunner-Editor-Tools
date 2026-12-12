#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>

static int read_exact(HANDLE h, uintptr_t address, void *out, size_t size) {
    SIZE_T bytes = 0;
    return address && ReadProcessMemory(h, (void *)address, out, size, &bytes) && bytes == size;
}

static void record(HANDLE h, FILE *out, double seconds) {
    uint32_t manager = 0, info[4] = {0}, event[0xd4/4] = {0};
    uint32_t slots[300], capacity = 0, string_ptr;
    int alive = 0, dying = 0, removed = 0, other = 0, planes = 0;
    int32_t cmp;
    char category[32] = "";
    unsigned i;
    if (!read_exact(h, 0x69a058, &manager, 4) || !manager ||
        !read_exact(h, 0x6f6e00, info, sizeof(info)) ||
        !read_exact(h, manager + 0x4b4, &capacity, 4) || capacity > 300 ||
        !read_exact(h, manager + 4, slots, capacity * sizeof(slots[0]))) return;
    for (i = 0; i < capacity; ++i) {
        uint16_t type_state[2];
        if (!slots[i] || !read_exact(h, slots[i] + 0x280, type_state, sizeof(type_state))) continue;
        if (type_state[0] == 0x0d && type_state[1] != 3) ++planes;
        if (type_state[0] != 0x0e) continue;
        if (type_state[1] == 1) ++alive;
        else if (type_state[1] == 2) ++dying;
        else if (type_state[1] == 3) ++removed;
        else ++other;
    }
    if (info[3] && read_exact(h, info[3], event, sizeof(event))) {
        string_ptr = event[0x88/4];
        if (string_ptr) read_exact(h, string_ptr, category, sizeof(category)-1);
        category[sizeof(category)-1] = 0;
    }
    memcpy(&cmp, &info[0], sizeof(cmp));
    fprintf(out, "%.1f,%lu,%ld,%lu,%08lX,%lu,%ld,%s,%d,%d,%d,%d,%d\n", seconds,
            (unsigned long)info[1], (long)cmp, (unsigned long)info[2],
            (unsigned long)info[3], (unsigned long)event[1], (long)(int32_t)event[0x20/4],
            category, alive, dying, removed, other, planes);
    fflush(out);
}

int main(void) {
    STARTUPINFOA si = {0}; PROCESS_INFORMATION pi = {0}; SYSTEMTIME now;
    char exe[MAX_PATH], filename[MAX_PATH], *slash;
    HANDLE file; int fd; FILE *out; DWORD start;
    if (!GetModuleFileNameA(NULL, exe, sizeof(exe))) return 1;
    slash = strrchr(exe, '\\');
    if (!slash || (size_t)(slash - exe) + 40 >= sizeof(exe)) return 1;
    strcpy(slash + 1, "PacificGunner-ship-count-v2.exe");
    *slash = 0;
    if (!SetCurrentDirectoryA(exe)) return 1;
    *slash = '\\'; si.cb = sizeof(si);
    if (!CreateProcessA(exe, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        printf("Could not start game (Windows error %lu).\n", (unsigned long)GetLastError()); return 1;
    }
    CloseHandle(pi.hThread); GetLocalTime(&now);
    snprintf(filename, sizeof(filename), "ship-count-diagnostic-%04u%02u%02u-%02u%02u%02u-%lu.csv",
             now.wYear,now.wMonth,now.wDay,now.wHour,now.wMinute,now.wSecond,(unsigned long)pi.dwProcessId);
    file=CreateFileA(filename,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE) { puts("Cannot create diagnostic file; game is still running."); CloseHandle(pi.hProcess); return 1; }
    fd=_open_osfhandle((intptr_t)file,_O_WRONLY|_O_TEXT);
    if(fd<0) { CloseHandle(file); CloseHandle(pi.hProcess); return 1; }
    out=_fdopen(fd,"w");
    if(!out) { _close(fd); CloseHandle(pi.hProcess); return 1; }
    fputs("seconds,calls,category_comparison,hook_live_ships,event_ptr,event_type,threshold,category,alive,dying,removed,other,planes\n",out);
    fflush(out);
    printf("Game started. Recording %s in the game folder.\n",filename);
    puts("Keep this window open, and close the game after the test.");
    start=GetTickCount();
    while(WaitForSingleObject(pi.hProcess,1000)==WAIT_TIMEOUT)
        record(pi.hProcess,out,(GetTickCount()-start)/1000.0);
    fclose(out); CloseHandle(pi.hProcess);
    printf("Diagnostic saved: %s\nPress Enter to close.\n",filename); getchar();
    return 0;
}
