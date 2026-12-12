#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
static int rd(HANDLE h,uintptr_t a,void *p,size_t n){SIZE_T z=0;return a&&ReadProcessMemory(h,(void*)a,p,n,&z)&&z==n;}
int main(void){char d[MAX_PATH],e[MAX_PATH],n[MAX_PATH],*s;STARTUPINFOA si={0};PROCESS_INFORMATION pi={0};SYSTEMTIME t;FILE *f;DWORD start;uint32_t a[13];
 GetModuleFileNameA(NULL,d,MAX_PATH);s=strrchr(d,'\\');if(!s)return 1;*s=0;snprintf(e,sizeof e,"%s\\PacificGunner-attack-v2.exe",d);GetLocalTime(&t);snprintf(n,sizeof n,"%s\\friendly-gun-%04u%02u%02u-%02u%02u%02u.csv",d,t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);f=fopen(n,"w");if(!f)return 1;fputs("seconds,candidates,rejected,accepted,target_ptr,plane_ptr,stage1,stage2,target_type,target_state,target_x,target_y,target_z,plane_x,plane_y,plane_z,distance,target_health\n",f);si.cb=sizeof si;
 if(!CreateProcessA(e,NULL,NULL,NULL,FALSE,0,NULL,d,&si,&pi)){fclose(f);return 1;}CloseHandle(pi.hThread);puts("Load Game 9, Okinawa Selection - Water On. Keep this window open. Let the plane fly for at least a minute, then close the game.");start=GetTickCount();
 while(WaitForSingleObject(pi.hProcess,1000)==WAIT_TIMEOUT){float p[3]={0},q[3]={0},hp=0;uint16_t ty=0,st=0;float dist=-1;if(!rd(pi.hProcess,0x78ab00,a,sizeof a))continue;if(rd(pi.hProcess,a[9]+0xf4,p,12)&&rd(pi.hProcess,a[10]+0xf4,q,12)){float x=p[0]-q[0],y=p[1]-q[1],z=p[2]-q[2];dist=sqrtf(x*x+y*y+z*z);}rd(pi.hProcess,a[9]+0x280,&ty,2);rd(pi.hProcess,a[9]+0x282,&st,2);rd(pi.hProcess,a[9]+0x2c4,&hp,4);fprintf(f,"%.1f,%lu,%lu,%lu,%08lx,%08lx,%lu,%lu,%u,%u,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f\n",(GetTickCount()-start)/1000.0,(unsigned long)a[5],(unsigned long)a[6],(unsigned long)a[7],(unsigned long)a[9],(unsigned long)a[10],(unsigned long)a[11],(unsigned long)a[12],ty,st,p[0],p[1],p[2],q[0],q[1],q[2],dist,hp);fflush(f);}
 fclose(f);CloseHandle(pi.hProcess);printf("Saved %s\n",n);return 0;}
