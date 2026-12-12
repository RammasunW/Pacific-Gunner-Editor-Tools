#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
int main(void){char dir[MAX_PATH],exe[MAX_PATH],name[MAX_PATH],*s; STARTUPINFOA si={0}; PROCESS_INFORMATION pi={0}; SYSTEMTIME t;FILE *f;DWORD start;uint32_t a[9];SIZE_T n;
 GetModuleFileNameA(NULL,dir,MAX_PATH);s=strrchr(dir,'\\');if(!s)return 1;*s=0;snprintf(exe,sizeof exe,"%s\\PacificGunner-target-diagnostic.exe",dir);GetLocalTime(&t);snprintf(name,sizeof name,"%s\\target-diagnostic-%04u%02u%02u-%02u%02u%02u.csv",dir,t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);f=fopen(name,"w");if(!f)return 1;fputs("seconds,sprite_id,collector_candidates,classified,sprite_loads,draw_calls,target_candidates,rejected,accepted,last_target_type\n",f);si.cb=sizeof si;
 if(!CreateProcessA(exe,NULL,NULL,NULL,FALSE,0,NULL,dir,&si,&pi)){printf("Game launch failed: %lu\n",GetLastError());fclose(f);return 1;}CloseHandle(pi.hThread);puts("Load Game 9 and Okinawa Selection - Water On. Keep this window open, then close the game after observing the aircraft.");start=GetTickCount();while(WaitForSingleObject(pi.hProcess,1000)==WAIT_TIMEOUT){if(ReadProcessMemory(pi.hProcess,(void*)0x78ab00,a,sizeof a,&n)&&n==sizeof a){fprintf(f,"%.1f,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu\n",(GetTickCount()-start)/1000.0,(unsigned long)a[0],(unsigned long)a[1],(unsigned long)a[2],(unsigned long)a[3],(unsigned long)a[4],(unsigned long)a[5],(unsigned long)a[6],(unsigned long)a[7],(unsigned long)a[8]);fflush(f);}}fclose(f);CloseHandle(pi.hProcess);printf("Saved %s\n",name);return 0;}
