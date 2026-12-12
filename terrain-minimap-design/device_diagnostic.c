#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Observe the return of the game's IDirect3D8::CreateDevice call. */
int main(void) {
    char folder[MAX_PATH],exe[MAX_PATH],outpath[MAX_PATH],*s;
    STARTUPINFOA si={0}; PROCESS_INFORMATION pi={0}; DEBUG_EVENT ev;
    HANDLE thread=NULL; FILE *out; BYTE saved=0xcc,bp=0xcc; SIZE_T n; DWORD old;
    unsigned attempts=0;
    const uintptr_t address=0x40db87;
    if(!GetModuleFileNameA(NULL,folder,sizeof folder) || !(s=strrchr(folder,'\\'))) return 1;
    *s=0;
    if(snprintf(exe,sizeof exe,"%s\\PacificGunner-radar-diagnostic.exe",folder)>=(int)sizeof exe ||
       snprintf(outpath,sizeof outpath,"%s\\device-diagnostic.txt",folder)>=(int)sizeof outpath) return 1;
    out=fopen(outpath,"w"); if(!out) return 1;
    si.cb=sizeof si;
    if(!CreateProcessA(exe,NULL,NULL,NULL,FALSE,DEBUG_ONLY_THIS_PROCESS,NULL,folder,&si,&pi)) { fprintf(out,"CreateProcess error %lu\n",(unsigned long)GetLastError()); fclose(out); return 1; }
    CloseHandle(pi.hThread);
    while(WaitForDebugEvent(&ev,30000)) {
        DWORD status=DBG_CONTINUE; int finish=0; HWND show_window=NULL;
        if(ev.dwDebugEventCode==CREATE_PROCESS_DEBUG_EVENT) {
            if(ev.u.CreateProcessInfo.hFile) CloseHandle(ev.u.CreateProcessInfo.hFile);
            if(!ReadProcessMemory(pi.hProcess,(void *)address,&saved,1,&n) || n!=1 || saved!=0x3b ||
               !VirtualProtectEx(pi.hProcess,(void *)address,1,PAGE_EXECUTE_READWRITE,&old) ||
               !WriteProcessMemory(pi.hProcess,(void *)address,&bp,1,&n) || n!=1) {
                fputs("Could not install breakpoint.\n",out); finish=1;
            }
            FlushInstructionCache(pi.hProcess,(void *)address,1);
        } else if(ev.dwDebugEventCode==LOAD_DLL_DEBUG_EVENT) {
            if(ev.u.LoadDll.hFile) CloseHandle(ev.u.LoadDll.hFile);
        } else if(ev.dwDebugEventCode==EXCEPTION_DEBUG_EVENT) {
            EXCEPTION_RECORD *e=&ev.u.Exception.ExceptionRecord;
            if(e->ExceptionCode==EXCEPTION_BREAKPOINT && (uintptr_t)e->ExceptionAddress==address) {
                CONTEXT ctx; uint32_t obj=0, pp[15]={0}; int i;
                thread=OpenThread(THREAD_GET_CONTEXT|THREAD_SET_CONTEXT,FALSE,ev.dwThreadId);
                memset(&ctx,0,sizeof ctx); ctx.ContextFlags=CONTEXT_CONTROL|CONTEXT_INTEGER;
                if(thread && GetThreadContext(thread,&ctx)) {
                    ReadProcessMemory(pi.hProcess,(void *)(ctx.Ebp-4),&obj,4,&n);
                    if(obj) ReadProcessMemory(pi.hProcess,(void *)(obj+0x6c),pp,sizeof pp,&n);
                    fprintf(out,"CreateDevice attempt %u HRESULT=0x%08lx; object=0x%08lx\nPresentation parameters (hex):",++attempts,(unsigned long)ctx.Eax,(unsigned long)obj);
                    for(i=0;i<15;i++) fprintf(out," %08lx",(unsigned long)pp[i]);
                    fputc('\n',out); fflush(out);
                    if (attempts==1 && (LONG)ctx.Eax<0 && obj) {
                        /* Retry in a window using the desktop's back-buffer
                           format; this only modifies the diagnostic process. */
                        pp[2]=22; pp[7]=1; pp[11]=0; pp[12]=0;
                        if (WriteProcessMemory(pi.hProcess,(void *)(obj+0x6c),pp,13*sizeof(uint32_t),&n) && n==13*sizeof(uint32_t)) {
                            fputs("Retrying with windowed desktop format.\n",out); fflush(out);
                            ctx.Eip=0x40db48;
                        } else { WriteProcessMemory(pi.hProcess,(void *)address,&saved,1,&n); ctx.Eip=(DWORD)address; }
                    } else {
                        if (attempts==2 && (LONG)ctx.Eax>=0) show_window=(HWND)(uintptr_t)pp[6];
                        WriteProcessMemory(pi.hProcess,(void *)address,&saved,1,&n); ctx.Eip=(DWORD)address;
                    }
                    FlushInstructionCache(pi.hProcess,(void *)address,1);
                    SetThreadContext(thread,&ctx);
                } else fputs("Could not read thread context.\n",out);
                if(thread) CloseHandle(thread);
            } else if(e->ExceptionCode!=EXCEPTION_BREAKPOINT) {
                fprintf(out,"Exception 0x%08lx at %p (first chance %lu)\n",(unsigned long)e->ExceptionCode,e->ExceptionAddress,(unsigned long)ev.u.Exception.dwFirstChance);
                status=DBG_EXCEPTION_NOT_HANDLED;
            }
        } else if(ev.dwDebugEventCode==EXIT_PROCESS_DEBUG_EVENT) { fprintf(out,"Exit code 0x%08lx\n",(unsigned long)ev.u.ExitProcess.dwExitCode); finish=1; }
        ContinueDebugEvent(ev.dwProcessId,ev.dwThreadId,status);
        if (show_window) {
            BOOL shown=ShowWindowAsync(show_window,SW_RESTORE);
            BOOL focused=SetForegroundWindow(show_window);
            fprintf(out,"Window restore requested: %d; foreground requested: %d\n",shown,focused); fflush(out);
        }
        if(finish) break;
    }
    fclose(out); CloseHandle(pi.hProcess); return 0;
}
