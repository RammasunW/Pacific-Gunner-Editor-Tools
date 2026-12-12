#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

/* Inject only after the engine has created its display.  The original
   launcher injected a second thread while Direct3D was initializing. */
static int wait_for_renderer(HANDLE process, const char *folder) {
    char path[MAX_PATH], text[16384]; DWORD started=GetTickCount();
    if (snprintf(path,sizeof path,"%s\\debug.txt",folder)>=(int)sizeof path) return 0;
    while (GetTickCount()-started<30000) {
        HANDLE f; DWORD count=0;
        if (WaitForSingleObject(process,0)!=WAIT_TIMEOUT) return 0;
        f=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,0,NULL);
        if (f!=INVALID_HANDLE_VALUE) {
            if (ReadFile(f,text,sizeof text-1,&count,NULL)) {
                text[count]=0;
                if (strstr(text,"Sunrise Engine: Initializing Complete")) { CloseHandle(f); return 1; }
            }
            CloseHandle(f);
        }
        Sleep(100);
    }
    return 0;
}

int main(void) {
    char folder[MAX_PATH], game[MAX_PATH], dll[MAX_PATH], *slash;
    STARTUPINFOA si={0}; PROCESS_INFORMATION pi={0}; HANDLE thread; void *remote; DWORD result=0;
    if (!GetModuleFileNameA(NULL,folder,sizeof folder) || !(slash=strrchr(folder,'\\'))) return 1;
    *slash=0;
    if (snprintf(game,sizeof game,"%s\\PacificGunner-radar-diagnostic.exe",folder)>=(int)sizeof game ||
        snprintf(dll,sizeof dll,"%s\\terrain-minimap.dll",folder)>=(int)sizeof dll) return 1;
    si.cb=sizeof si;
    if (!CreateProcessA(game,NULL,NULL,NULL,FALSE,0,NULL,folder,&si,&pi)) { printf("Cannot start the game: %lu\n",(unsigned long)GetLastError()); return 1; }
    /* Allow the game to truncate its previous debug log before checking it. */
    if (WaitForSingleObject(pi.hProcess,500)!=WAIT_TIMEOUT || !wait_for_renderer(pi.hProcess,folder)) {
        puts("Game closed or display initialization did not finish; terrain plugin was not loaded.");
        CloseHandle(pi.hThread); CloseHandle(pi.hProcess); return 1;
    }
    remote=VirtualAllocEx(pi.hProcess,NULL,strlen(dll)+1,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if (!remote || !WriteProcessMemory(pi.hProcess,remote,dll,strlen(dll)+1,NULL)) goto fail;
    thread=CreateRemoteThread(pi.hProcess,NULL,0,(LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleA("kernel32.dll"),"LoadLibraryA"),remote,0,NULL);
    if (!thread) goto fail;
    if (WaitForSingleObject(thread,10000)==WAIT_OBJECT_0) GetExitCodeThread(thread,&result);
    CloseHandle(thread);
    if (!result) goto fail;
    VirtualFreeEx(pi.hProcess,remote,0,MEM_RELEASE);
    CloseHandle(pi.hThread);
    /* Keep the parent console/session alive, as the working diagnostic
       launcher does, until the game has finished using its display. */
    WaitForSingleObject(pi.hProcess,INFINITE);
    CloseHandle(pi.hProcess);
    return 0;
fail:
    printf("Terrain minimap could not be loaded. The game will close.\n");
    TerminateProcess(pi.hProcess,1);
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    return 1;
}
