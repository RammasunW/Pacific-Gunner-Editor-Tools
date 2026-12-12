#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
static int rd(HANDLE h, uintptr_t p, void *v, size_t n){SIZE_T z=0;return ReadProcessMemory(h,(void*)p,v,n,&z)&&z==n;}
int main(void){
 char dir[MAX_PATH], exe[MAX_PATH], csv[MAX_PATH], *slash; HANDLE process=NULL; FILE *f; DWORD start; unsigned seen=0;
 GetModuleFileNameA(NULL,dir,MAX_PATH); slash=strrchr(dir,'\\'); if(!slash)return 1; *slash=0;
 snprintf(exe,sizeof exe,"%s\\PacificGunner-friendly-plane.exe",dir); { SYSTEMTIME t; GetLocalTime(&t); snprintf(csv,sizeof csv,"%s\\plane-track-%04u%02u%02u-%02u%02u%02u-%lu.csv",dir,t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,(unsigned long)GetCurrentProcessId()); }
 f=fopen(csv,"w"); if(!f){puts("Cannot create plane-track.csv");return 1;} fputs("seconds,object,type,state,x,y,z,path_field_3854,health\n",f); fflush(f);
 puts("Waiting for the matching game. Start PacificGunner-friendly-plane.exe from this folder if it is not running.");
 while(!process){HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0); PROCESSENTRY32 e; e.dwSize=sizeof e;
  if(snap!=INVALID_HANDLE_VALUE){if(Process32First(snap,&e))do {if(!_stricmp(e.szExeFile,"PacificGunner-friendly-plane.exe")){HANDLE h=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,e.th32ProcessID); if(h){char path[MAX_PATH]; if(GetModuleFileNameExA(h,NULL,path,MAX_PATH)&&!_stricmp(path,exe)){process=h;break;} CloseHandle(h);}}}while(Process32Next(snap,&e));CloseHandle(snap);} if(!process)Sleep(1000);
 }
 puts("Attached to game.");
 puts("Recording a plane-track CSV in the game folder. Load Game 9, Okinawa Selection - Water On. Keep this window open and close the game when done."); start=GetTickCount();
 while(WaitForSingleObject(process,500)==WAIT_TIMEOUT){uint32_t mgr=0,count=0,slots[300]; unsigned i;
  if(!rd(process,0x69a058,&mgr,4)||!mgr||!rd(process,mgr+0x4b4,&count,4)||count>300||!rd(process,mgr+4,slots,count*4))continue;
  for(i=0;i<count;i++){unsigned char b[0x3858]; uint32_t v,path; uint16_t type,state;float x,y,z,h;
   if(!slots[i]||!rd(process,slots[i],b,sizeof b))continue;
   memcpy(&v,b,4);if(v!=0x6117c8)continue;
   memcpy(&type,b+0x280,2);memcpy(&state,b+0x282,2);memcpy(&x,b+0xf4,4);memcpy(&y,b+0xf8,4);memcpy(&z,b+0xfc,4);memcpy(&path,b+0x3854,4);memcpy(&h,b+0x2c4,4);
   fprintf(f,"%.1f,%08lx,%u,%u,%.3f,%.3f,%.3f,%lu,%.3f\n",(GetTickCount()-start)/1000.0,(unsigned long)slots[i],type,state,x,y,z,(unsigned long)path,h);fflush(f); if(!seen++){puts("Aircraft found; recording.");}
  }
 }
 fclose(f); CloseHandle(process); puts(seen?"Recording complete.":"No aircraft found; send the CSV and debug.txt."); return 0;
}
