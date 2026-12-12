#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static int rd(HANDLE h,uintptr_t a,void *p,size_t n){SIZE_T z=0;return a&&ReadProcessMemory(h,(void*)a,p,n,&z)&&z==n;}
int main(void){char d[MAX_PATH],e[MAX_PATH],n[MAX_PATH],*s;STARTUPINFOA si={0};PROCESS_INFORMATION pi={0};SYSTEMTIME t;FILE *f;DWORD start;unsigned found=0;
 GetModuleFileNameA(NULL,d,MAX_PATH);s=strrchr(d,'\\');if(!s)return 1;*s=0;snprintf(e,sizeof e,"%s\\PacificGunner-attack-v2.exe",d);GetLocalTime(&t);snprintf(n,sizeof n,"%s\\combat-track-%04u%02u%02u-%02u%02u%02u-%lu.csv",d,t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,(unsigned long)GetCurrentProcessId());f=fopen(n,"w");if(!f){puts("Cannot create recording.");return 1;}fputs("seconds,slot,object,vtable,type,state,x,y,z,health\n",f);si.cb=sizeof si;
 if(!CreateProcessA(e,NULL,NULL,NULL,FALSE,0,NULL,d,&si,&pi)){printf("Game launch failed: %lu\n",GetLastError());fclose(f);return 1;}CloseHandle(pi.hThread);puts("Load Game 9 and Okinawa Selection - Water On. Keep this window open; let the battle run for at least two minutes, then close the game.");start=GetTickCount();
 while(WaitForSingleObject(pi.hProcess,500)==WAIT_TIMEOUT){uint32_t mgr=0,count=0,slots[300];unsigned i;if(!rd(pi.hProcess,0x69a058,&mgr,4)||!rd(pi.hProcess,mgr+0x4b4,&count,4)||count>300||!rd(pi.hProcess,mgr+4,slots,count*4))continue;for(i=0;i<count;i++){unsigned char b[0x2c8];uint32_t vt;uint16_t ty,st;float x,y,z,hp;if(!rd(pi.hProcess,slots[i],b,sizeof b))continue;memcpy(&vt,b,4);memcpy(&ty,b+0x280,2);memcpy(&st,b+0x282,2);if(!((ty==12&&vt==0x6117c8)||ty==13||ty==14||ty==15))continue;memcpy(&x,b+0xf4,4);memcpy(&y,b+0xf8,4);memcpy(&z,b+0xfc,4);memcpy(&hp,b+0x2c4,4);fprintf(f,"%.1f,%u,%08lx,%08lx,%u,%u,%.2f,%.2f,%.2f,%.2f\n",(GetTickCount()-start)/1000.0,i,(unsigned long)slots[i],(unsigned long)vt,ty,st,x,y,z,hp);found++;}fflush(f);}
 fclose(f);CloseHandle(pi.hProcess);printf(found?"Recording complete: %s\n":"No tracked entities detected: %s\n",n);return 0;}
