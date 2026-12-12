#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int readmem(HANDLE h, uintptr_t addr, void *out, size_t size) {
    SIZE_T got = 0;
    return addr && ReadProcessMemory(h, (void *)addr, out, size, &got) && got == size;
}

int main(void) {
    char folder[MAX_PATH], exe[MAX_PATH], output[MAX_PATH], *slash;
    STARTUPINFOA si = {0}; PROCESS_INFORMATION pi = {0}; SYSTEMTIME t;
    DWORD started; FILE *f; unsigned samples = 0;
    if (!GetModuleFileNameA(NULL, folder, sizeof folder)) return 1;
    slash = strrchr(folder, '\\'); if (!slash) return 1; *slash = 0;
    if (snprintf(exe, sizeof exe, "%s\\PacificGunner-radar-diagnostic.exe", folder) >= (int)sizeof exe) return 1;
    GetLocalTime(&t);
    if (snprintf(output, sizeof output, "%s\\radar-diagnostic-%04u%02u%02u-%02u%02u%02u.csv", folder,
                 t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond) >= (int)sizeof output) return 1;
    f = fopen(output, "w"); if (!f) { puts("Cannot create diagnostic file."); return 1; }
    fputs("seconds,updates,angle,hud,selected,center_x,center_y,center_z,slot_x,slot_z,radar_sprite,ui_manager,texture_manager,texture_id,texture_words\n",f);
    si.cb=sizeof si;
    if (!CreateProcessA(exe,NULL,NULL,NULL,FALSE,0,NULL,folder,&si,&pi)) {
        printf("Could not launch game: %lu\n", (unsigned long)GetLastError()); fclose(f); return 1;
    }
    CloseHandle(pi.hThread);
    puts("Choose a level with terrain. Switch guns, turn your view, and use a moving gun if available. Close the game when finished.");
    started=GetTickCount();
    while (WaitForSingleObject(pi.hProcess,250)==WAIT_TIMEOUT) {
        uint32_t hud=0, updates=0, game=0, player=0, sprite=0, ui=0, tm=0;
        uint32_t pool=0, tpool=0, texture=0, words[21]={0}; unsigned j;
        int selected=-1; float angle=0, center[3]={0}, sx=0,sz=0;
        if (!readmem(pi.hProcess,0x794108,&updates,4) || !updates) continue;
        readmem(pi.hProcess,0x794100,&angle,4); readmem(pi.hProcess,0x794104,&hud,4);
        readmem(pi.hProcess,0x699bc4,&game,4);
        if (game) {
            readmem(pi.hProcess,game+0x2d390,center,sizeof center);
            readmem(pi.hProcess,game+0x1c8,&player,4);
            if (player) readmem(pi.hProcess,player+0xb328,&selected,4);
            if (selected>=0 && selected<10) {
                readmem(pi.hProcess,game+0x2c878+selected*0x11c,&sx,4);
                readmem(pi.hProcess,game+0x2c880+selected*0x11c,&sz,4);
            }
        }
        if (hud) readmem(pi.hProcess,hud+4,&sprite,4);
        readmem(pi.hProcess,0x699bec,&ui,4); readmem(pi.hProcess,0x699be0,&tm,4);
        if (ui && sprite && sprite<=96 && readmem(pi.hProcess,ui+4,&pool,4) && pool)
            readmem(pi.hProcess,pool+(sprite-1)*0x7c+0x2c,&texture,4);
        if (tm && texture && texture<=256 && readmem(pi.hProcess,tm+4,&tpool,4) && tpool)
            readmem(pi.hProcess,tpool+(texture-1)*0x54,words,sizeof words);
        fprintf(f,"%.2f,%lu,%.6f,%08lx,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%lu,%08lx,%08lx,%lu,",
                (GetTickCount()-started)/1000.0,(unsigned long)updates,angle,(unsigned long)hud,selected,
                center[0],center[1],center[2],sx,sz,(unsigned long)sprite,(unsigned long)ui,(unsigned long)tm,(unsigned long)texture);
        for (j=0;j<21;j++) fprintf(f,"%s%08lx",j?" ":"",(unsigned long)words[j]);
        fputc('\n',f);
        fflush(f); ++samples;
    }
    fclose(f); CloseHandle(pi.hProcess);
    printf("Recording complete: %s (%u samples)\n",output,samples);
    return samples ? 0 : 2;
}
