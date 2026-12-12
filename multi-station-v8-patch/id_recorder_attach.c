/* Reuse the recorder's snapshot routine, but let DxWnd launch the game. */
#define main recorder_launch_main
#include "id_recorder.c"
#undef main
#include <tlhelp32.h>
#include <psapi.h>

static HANDLE find_game(const char *expected, DWORD *pid, int explain) {
    HANDLE list=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0), found=NULL;
    PROCESSENTRY32 entry;
    unsigned matches=0, candidates=0;
    typedef BOOL (WINAPI *query_image_fn)(HANDLE,DWORD,LPSTR,PDWORD);
    query_image_fn query_image=(query_image_fn)GetProcAddress(GetModuleHandleA("kernel32.dll"),"QueryFullProcessImageNameA");
    if (list==INVALID_HANDLE_VALUE) {
        if(explain) printf("Process listing failed (Windows error %lu).\n",(unsigned long)GetLastError());
        return NULL;
    }
    memset(&entry,0,sizeof(entry)); entry.dwSize=sizeof(entry);
    if (Process32First(list,&entry)) do {
        HANDLE candidate;
        char actual[MAX_PATH] = "";
        DWORD length=sizeof(actual), error;
        if (_strnicmp(entry.szExeFile,"PacificGunner",13)) continue;
        ++candidates;
        candidate=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,entry.th32ProcessID);
        if (!candidate) {
            error=GetLastError();
            if(explain) printf("Found %s (PID %lu), but access was denied or unavailable (error %lu).\n",
                               entry.szExeFile,(unsigned long)entry.th32ProcessID,(unsigned long)error);
            continue;
        }
        if (!(query_image && query_image(candidate,0,actual,&length)))
            GetModuleFileNameExA(candidate,NULL,actual,sizeof(actual));
        if (actual[0] && !_stricmp(actual,expected)) {
            ++matches;
            if (found) CloseHandle(found);
            found=candidate; *pid=entry.th32ProcessID;
        } else {
            if(explain) printf("Found %s (PID %lu), path: %s\n",entry.szExeFile,
                               (unsigned long)entry.th32ProcessID,actual[0]?actual:"unavailable");
            CloseHandle(candidate);
        }
    } while (Process32Next(list,&entry));
    CloseHandle(list);
    if(explain && !candidates) puts("No PacificGunner process was found.");
    if(explain && matches>1) puts("More than one matching game is open; close the extra copies.");
    if (matches != 1) { if (found) CloseHandle(found); return NULL; }
    return found;
}

static int positive_self_test(void) {
    char temp_root[MAX_PATH], directory[MAX_PATH], self[MAX_PATH], child[MAX_PATH], command[MAX_PATH+40];
    STARTUPINFOA si; PROCESS_INFORMATION pi; DWORD pid=0; HANDLE match=NULL;
    int ok=0, attempt;
    if (!GetTempPathA(sizeof(temp_root),temp_root) ||
        !GetTempFileNameA(temp_root,"dxa",0,directory) ||
        !DeleteFileA(directory) || !CreateDirectoryA(directory,NULL) ||
        !GetModuleFileNameA(NULL,self,sizeof(self))) return 1;
    if (strlen(directory)+42 >= sizeof(child)) { RemoveDirectoryA(directory); return 1; }
    snprintf(child,sizeof(child),"%s\\PacificGunner-multi-station-v8.exe",directory);
    if (!CopyFileA(self,child,TRUE)) { RemoveDirectoryA(directory); return 1; }
    snprintf(command,sizeof(command),"\"%s\" --child-test",child);
    memset(&si,0,sizeof(si)); si.cb=sizeof(si); memset(&pi,0,sizeof(pi));
    if (CreateProcessA(child,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,directory,&si,&pi)) {
        CloseHandle(pi.hThread);
        for(attempt=0;attempt<20 && !match;++attempt) { match=find_game(child,&pid,0); if(!match) Sleep(100); }
        ok=match && pid==pi.dwProcessId;
        if(match) CloseHandle(match);
        WaitForSingleObject(pi.hProcess,6000);
        CloseHandle(pi.hProcess);
    }
    DeleteFileA(child); RemoveDirectoryA(directory);
    puts(ok?"Attach positive process lookup test passed.":"Attach positive process lookup test failed.");
    return ok?0:1;
}

int main(int argc,char **argv) {
    char exe[MAX_PATH],filename[MAX_PATH],*slash;
    DWORD pid=0,start,last_message=0; HANDLE process=NULL,file; SYSTEMTIME now;
    int fd; FILE *out;
    if(argc==2 && !strcmp(argv[1],"--child-test")) { Sleep(3000); return 0; }
    if(argc==2 && !strcmp(argv[1],"--self-test")) {
        DWORD unused=0;
        HANDLE h=find_game("this-path-does-not-exist",&unused,0);
        if(h) { CloseHandle(h); return 1; }
        puts("Attach negative process lookup test passed.");
        return positive_self_test();
    }
    if(!GetModuleFileNameA(NULL,exe,sizeof(exe))) return 1;
    slash=strrchr(exe,'\\');
    if(!slash || (size_t)(slash-exe)+42>=sizeof(exe)) return 1;
    strcpy(slash+1,"PacificGunner-multi-station-v8.exe");
    *slash=0; if(!SetCurrentDirectoryA(exe)) return 1; *slash='\\';
    printf("Expected game: %s\n",exe);
    puts("Start that exact game in DxWnd. Waiting to attach...");
    while(!process) {
        DWORD now_ms=GetTickCount();
        int explain=!last_message || now_ms-last_message>=10000;
        process=find_game(exe,&pid,explain);
        if(explain) last_message=now_ms;
        if(!process) Sleep(1000);
    }
    GetLocalTime(&now);
    snprintf(filename,sizeof(filename),"station-v8-diagnostic-%04u%02u%02u-%02u%02u%02u-%lu.csv",
             now.wYear,now.wMonth,now.wDay,now.wHour,now.wMinute,now.wSecond,(unsigned long)pid);
    file=CreateFileA(filename,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE) { puts("Could not create the diagnostic file."); CloseHandle(process); return 1; }
    fd=_open_osfhandle((intptr_t)file,_O_WRONLY|_O_TEXT);
    if(fd<0) { CloseHandle(file); CloseHandle(process); return 1; }
    out=_fdopen(fd,"w"); if(!out) { _close(fd); CloseHandle(process); return 1; }
    fputs("seconds,id,event_ordinal,id_state,object,game_state,health,x,z,id_errors,attach_success,attach_errors,station_mask,selected,aim0,lo0,hi0,aim1,lo1,hi1,aim2,lo2,hi2,owner_slot,ship_heading,health0,health1,health2,slot0_x,slot0_z,slot1_x,slot1_z,slot2_x,slot2_z,shots_tagged,own_checks_skipped,tag_errors\n",out);
    fflush(out);
    printf("Attached. Saving %s in this game folder.\nKeep this window open.\n",filename);
    start=GetTickCount();
    while(WaitForSingleObject(process,1000)==WAIT_TIMEOUT)
        record(process,out,(GetTickCount()-start)/1000.0);
    fclose(out); CloseHandle(process);
    printf("Diagnostic saved: %s\nPress Enter to close.\n",filename); getchar();
    return 0;
}
