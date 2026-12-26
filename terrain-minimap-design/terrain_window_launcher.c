#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static char game_folder[MAX_PATH];
static HANDLE game_process;

#ifdef HIGH_SIMULATION_RATE_EXPERIMENT
struct stall_probe {
    char heartbeat[MAX_PATH];
    FILETIME last_write;
    DWORD next_poll, progress, last_sample;
    unsigned samples;
};

static void log_thread_state(FILE *log, HANDLE process, const CONTEXT *context) {
    MEMORY_BASIC_INFORMATION region;
    fprintf(log, "  EIP=%08lx ESP=%08lx EBP=%08lx EAX=%08lx EBX=%08lx ECX=%08lx EDX=%08lx ESI=%08lx EDI=%08lx\n",
            context->Eip, context->Esp, context->Ebp, context->Eax, context->Ebx,
            context->Ecx, context->Edx, context->Esi, context->Edi);
    if (VirtualQueryEx(process, (void *)(uintptr_t)context->Eip, &region, sizeof region))
        fprintf(log, "  Instruction allocation base=%p\n", region.AllocationBase);

    DWORD frame = context->Ebp;
    for (unsigned i = 0; i < 8; ++i) {
        DWORD record[2];
        if (frame < context->Esp || frame - context->Esp > 1024 * 1024 ||
            !ReadProcessMemory(process, (void *)(uintptr_t)frame, record, sizeof record, NULL))
            break;
        fprintf(log, "  Frame %u return=%08lx\n", i, record[1]);
        if (record[0] <= frame) break;
        frame = record[0];
    }
    fflush(log);
}

static void poll_mission_stall(struct stall_probe *probe, const PROCESS_INFORMATION *game, FILE *log) {
    DWORD now = GetTickCount();
    if ((LONG)(now - probe->next_poll) < 0) return;
    probe->next_poll = now + 250;

    WORD phase;
    BYTE paused;
    WIN32_FILE_ATTRIBUTE_DATA file;
    BOOL have_report = GetFileAttributesExA(probe->heartbeat, GetFileExInfoStandard, &file);
    BOOL new_report = have_report && CompareFileTime(&file.ftLastWriteTime, &probe->last_write) != 0;
    if (new_report) probe->last_write = file.ftLastWriteTime;
    if (!ReadProcessMemory(game->hProcess, (void *)0x66360a, &phase, sizeof phase, NULL) ||
        !ReadProcessMemory(game->hProcess, (void *)0x663608, &paused, sizeof paused, NULL) ||
        phase != 4 || paused || new_report) {
        probe->progress = now;
        probe->samples = 0;
        return;
    }
    if (now - probe->progress < 5000 || probe->samples >= 3 ||
        (probe->samples && now - probe->last_sample < 1000))
        return;

    CONTEXT context = {0};
    context.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
    if (SuspendThread(game->hThread) == (DWORD)-1) return;
    BOOL captured = GetThreadContext(game->hThread, &context);
    ResumeThread(game->hThread);
    probe->last_sample = now;
    ++probe->samples;
    fprintf(log, "%lu ms: no mission frame-rate report for %.2f s (sample %u)\n",
            now, (now - probe->progress) / 1000.0, probe->samples);
    if (captured) log_thread_state(log, game->hProcess, &context);
    else fflush(log);
}
#endif

#ifdef SCALED_PRESENTATION_EXPERIMENT
/* Keep the logical game dimensions separate from the presentation target. */
#if defined(WIDE_PRESENTATION_EXPERIMENT)
enum { target_width = 1920, target_height = 1080, window_aspect_x = 16, window_aspect_y = 9 };
#elif defined(NATIVE_PRESENTATION_EXPERIMENT)
enum { target_width = 1440, target_height = 1080 };
#else
enum { target_width = 800, target_height = 600 };
#endif
#ifndef WIDE_PRESENTATION_EXPERIMENT
enum { window_aspect_x = 4, window_aspect_y = 3 };
#endif
static int scaled_device_ready;
static const uintptr_t prepare_device = 0x40db48;

#ifdef D3D9_WRAPPER_TEST
static HMONITOR test_monitor;
enum { vertex_processing_offset = 0x108, software_vertices = 0x20, hardware_vertices = 0x40 };
static BOOL trying_hardware_vertices;

static BOOL CALLBACK find_second_monitor(HMONITOR monitor, HDC dc, LPRECT bounds, LPARAM data) {
    MONITORINFO info = {sizeof(MONITORINFO), {0}, {0}, 0};
    (void)dc;
    (void)bounds;
    (void)data;
    if (GetMonitorInfoA(monitor, &info) && !(info.dwFlags & MONITORINFOF_PRIMARY)) {
        test_monitor = monitor;
        return FALSE;
    }
    return TRUE;
}
#endif

static BOOL fix_back_buffer(HANDLE process, DWORD thread_id, BYTE original, FILE *log) {
    HANDLE thread = OpenThread(THREAD_GET_CONTEXT | THREAD_SET_CONTEXT, FALSE, thread_id);
    CONTEXT context = {0};
    uint32_t object, parameters[15];
    BOOL configured = FALSE, resumed = FALSE;
    if (!thread) return FALSE;
    context.ContextFlags = CONTEXT_CONTROL;
    if (GetThreadContext(thread, &context)) {
        if (ReadProcessMemory(process, (void *)(context.Ebp - 4), &object, sizeof object, NULL) && object &&
            ReadProcessMemory(process, (void *)(object + 0x6c), parameters, sizeof parameters, NULL) &&
            parameters[7] && parameters[13]) {
            parameters[0] = target_width;
            parameters[1] = target_height;
#ifdef NATIVE_PRESENTATION_EXPERIMENT
            /* Windowed D3D8 requires COPY for a source rectangle on Present. */
            parameters[5] = 3;
#endif
#if defined(HIGH_SIMULATION_RATE_EXPERIMENT) && !defined(D3D9_WRAPPER_TEST)
            /* The on-demand frame probe locks one pixel of the back buffer. */
            parameters[10] |= 1; /* D3DPRESENTFLAG_LOCKABLE_BACKBUFFER */
#endif
            configured = WriteProcessMemory(process, (void *)(object + 0x6c), parameters, 13 * sizeof(uint32_t), NULL);
#ifdef D3D9_WRAPPER_TEST
            DWORD behavior;
            void *behavior_address = (void *)(context.Ebp - vertex_processing_offset);
            if (ReadProcessMemory(process, behavior_address, &behavior, sizeof behavior, NULL)) {
                fprintf(log, "Game selected vertex-processing flags 0x%08lx\n", (unsigned long)behavior);
                if (behavior == software_vertices) {
                    behavior = hardware_vertices;
                    trying_hardware_vertices = WriteProcessMemory(process, behavior_address,
                                                                  &behavior, sizeof behavior, NULL);
                    if (trying_hardware_vertices) fputs("Trying hardware vertex processing first.\n", log);
                }
            }
#endif
        }
        if (WriteProcessMemory(process, (void *)prepare_device, &original, 1, NULL)) {
            FlushInstructionCache(process, (void *)prepare_device, 1);
            context.Eip = (DWORD)prepare_device;
            resumed = SetThreadContext(thread, &context);
        }
    }
    CloseHandle(thread);
    fprintf(log, "Explicit %dx%d back buffer configured: %d\n", target_width, target_height, configured);
    fflush(log);
    return resumed;
}

static void resize_presentation(HWND window, FILE *log) {
    MONITORINFO monitor = {sizeof(MONITORINFO), {0}, {0}, 0};
    RECT client;
    int width, height, x, y, units;
    LONG style;
    if (!window) return;
    HMONITOR target = MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST);
#ifdef D3D9_WRAPPER_TEST
    if (test_monitor) target = test_monitor;
#endif
    if (!GetMonitorInfoA(target, &monitor)) return;
    units = (monitor.rcMonitor.right - monitor.rcMonitor.left) / window_aspect_x;
    if ((monitor.rcMonitor.bottom - monitor.rcMonitor.top) / window_aspect_y < units)
        units = (monitor.rcMonitor.bottom - monitor.rcMonitor.top) / window_aspect_y;
    if (units > 1080 / window_aspect_y) units = 1080 / window_aspect_y;
    width = units * window_aspect_x;
    height = units * window_aspect_y;
    x = (monitor.rcMonitor.left + monitor.rcMonitor.right - width) / 2;
    y = (monitor.rcMonitor.top + monitor.rcMonitor.bottom - height) / 2;
    style = GetWindowLongA(window,GWL_STYLE);
    SetLastError(0);
    if (!SetWindowLongA(window,GWL_STYLE,(style & ~(WS_OVERLAPPEDWINDOW)) | WS_POPUP) && GetLastError()) {
        if (log) fprintf(log,"Borderless window setup failed: %lu\n",(unsigned long)GetLastError());
        return;
    }
    if (!SetWindowPos(window,NULL,x,y,width,height,SWP_NOZORDER|SWP_FRAMECHANGED|SWP_NOACTIVATE)) {
        if (log) fprintf(log,"Presentation resize failed: %lu\n",(unsigned long)GetLastError());
    } else if (GetClientRect(window,&client)) {
        if (!SetPropA(window, "PG.ScaledPresentation", (HANDLE)(uintptr_t)1) && log)
            fprintf(log, "Could not enable the native HUD: %lu\n", (unsigned long)GetLastError());
        if (log) fprintf(log,"Scaled presentation client: %ldx%ld\n",(long)client.right,(long)client.bottom);
#ifdef D3D9_WRAPPER_TEST
        RECT placed;
        if (log && GetWindowRect(window, &placed)) {
            MONITORINFOEXA info = {0};
            info.cbSize = sizeof info;
            if (GetMonitorInfoA(target, (MONITORINFO *)&info))
                fprintf(log, "Target %s (%ld,%ld)-(%ld,%ld); game window (%ld,%ld)-(%ld,%ld)\n",
                        info.szDevice, monitor.rcMonitor.left, monitor.rcMonitor.top,
                        monitor.rcMonitor.right, monitor.rcMonitor.bottom,
                        placed.left, placed.top, placed.right, placed.bottom);
        }
#endif
    }
}
#endif

#ifdef MESH_CAPACITY_EXPERIMENT
/* Sample the native manager. Loads and releases between samples can be missed. */
static void sample_mesh_capacity(FILE *log) {
    enum { capacity = 1024, record_words = 0x54 / 4, state_word = 0x18 / 4 };
    uint32_t records[capacity * record_words], manager, table;
    uint32_t entities[capacity], entity_manager, entity_capacity;
    unsigned previous = UINT32_MAX, previous_highest = UINT32_MAX, peak = 0;
    unsigned previous_entities = UINT32_MAX, entity_peak = 0;
    while (WaitForSingleObject(game_process, 250) == WAIT_TIMEOUT) {
        unsigned occupied = 0, highest = 0, index;
        if (ReadProcessMemory(game_process, (void *)0x69a058, &entity_manager, sizeof entity_manager, NULL) && entity_manager &&
            ReadProcessMemory(game_process, (void *)(uintptr_t)(entity_manager + 4 + sizeof entities),
                              &entity_capacity, sizeof entity_capacity, NULL) && entity_capacity == capacity &&
            ReadProcessMemory(game_process, (void *)(uintptr_t)(entity_manager + 4), entities, sizeof entities, NULL)) {
            unsigned occupied_entities = 0;
            for (index = 0; index < capacity; index++) if (entities[index]) occupied_entities++;
            if (occupied_entities > entity_peak) entity_peak = occupied_entities;
            if (occupied_entities != previous_entities) {
                fprintf(log, "Entity slots: %u/%u occupied, session peak %u\n",
                        occupied_entities, (unsigned)capacity, entity_peak);
                fflush(log);
                previous_entities = occupied_entities;
            }
        }
        if (!ReadProcessMemory(game_process, (void *)0x699bd0, &manager, sizeof manager, NULL) || !manager ||
            !ReadProcessMemory(game_process, (void *)(uintptr_t)(manager + 4), &table, sizeof table, NULL) || !table ||
            !ReadProcessMemory(game_process, (void *)(uintptr_t)table, records, sizeof records, NULL)) continue;
        for (index = 0; index < capacity; index++) {
            if (records[index * record_words + state_word] == 1) {
                occupied++;
                highest = index + 1;
            }
        }
        if (occupied > peak) peak = occupied;
        if (occupied != previous || highest != previous_highest) {
            fprintf(log, "Mesh slots: %u/%u occupied, highest active ID %u, session peak %u\n",
                    occupied, (unsigned)capacity, highest, peak);
            fflush(log);
            previous = occupied;
            previous_highest = highest;
        }
    }
}
#endif

static DWORD WINAPI inject_when_ready(void *unused) {
    char path[MAX_PATH],dll[MAX_PATH],logpath[MAX_PATH],buf[16384]; DWORD start=GetTickCount(); FILE *log;
    void *remote; HANDLE loader; DWORD module=0; (void)unused;
    snprintf(path,sizeof path,"%s\\debug.txt",game_folder);
#ifdef GUN_STORAGE_PROBE
    snprintf(dll,sizeof dll,"%s\\terrain-gunstorage-probe.dll",game_folder);
#elif defined(D3D9_WRAPPER_TEST)
#ifdef PG_STEREO_AUDIO
    snprintf(dll,sizeof dll,"%s\\terrain-stereo.dll",game_folder);
#elif defined(PG_DISTANCE_AUDIO)
    snprintf(dll,sizeof dll,"%s\\terrain-distance-audio.dll",game_folder);
#elif defined(PG_NO_AUDIO_COMMITS)
    snprintf(dll,sizeof dll,"%s\\terrain-no-commits.dll",game_folder);
#elif defined(PG_AUDIO30)
    snprintf(dll,sizeof dll,"%s\\terrain-audio30.dll",game_folder);
#elif defined(PG_AUDIO60)
    snprintf(dll,sizeof dll,"%s\\terrain-audio60.dll",game_folder);
#elif defined(PG_UPDATE_PROFILE)
    snprintf(dll,sizeof dll,"%s\\terrain-update-profile.dll",game_folder);
#else
    snprintf(dll,sizeof dll,"%s\\terrain-wide-d3d9-test.dll",game_folder);
#endif
#elif defined(WIDE_PRESENTATION_EXPERIMENT)
    snprintf(dll,sizeof dll,"%s\\terrain-wide-simulation120.dll",game_folder);
#elif defined(HIGH_SIMULATION_RATE_EXPERIMENT)
    snprintf(dll,sizeof dll,"%s\\terrain-native-simulation120.dll",game_folder);
#elif defined(HIGH_FRAME_RATE_EXPERIMENT)
    snprintf(dll,sizeof dll,"%s\\terrain-native-120fps.dll",game_folder);
#elif defined(NATIVE_PRESENTATION_EXPERIMENT)
    snprintf(dll,sizeof dll,"%s\\terrain-native-presentation.dll",game_folder);
#elif defined(SCALED_PRESENTATION_EXPERIMENT)
    snprintf(dll,sizeof dll,"%s\\terrain-scaled-presentation.dll",game_folder);
#elif defined(RADAR_TEXTURE_CONTROL_EXPERIMENT)
    snprintf(dll,sizeof dll,"%s\\terrain-radar-texture-control.dll",game_folder);
#elif defined(MESH_COLLISION_PROFILE)
    snprintf(dll,sizeof dll,"%s\\terrain-collision-performance.dll",game_folder);
#elif defined(GUN_DEFEAT_FIX_EXPERIMENT) || defined(MESH_CAPACITY_EXPERIMENT)
    snprintf(dll,sizeof dll,"%s\\terrain-guntwenty-defeat-fix.dll",game_folder);
#elif defined(GUN_RADAR_COMPACT_EXPERIMENT)
    snprintf(dll,sizeof dll,"%s\\terrain-guntwenty-radar-compact.dll",game_folder);
#elif defined(GUN_RADAR_ALL_EXPERIMENT)
    snprintf(dll,sizeof dll,"%s\\terrain-guntwenty-radar-all.dll",game_folder);
#elif defined(GUN_TWENTY_EXPERIMENT)
    snprintf(dll,sizeof dll,"%s\\terrain-guntwenty-experiment.dll",game_folder);
#elif defined(GUN_PAGE_CONTROL_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-gunpage-control-probe.dll",game_folder);
#elif defined(GUN_LIFECYCLE_V3_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-gunlifecycle-v3-probe.dll",game_folder);
#elif defined(GUN_LIFECYCLE_V2_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-gunlifecycle-v2-probe.dll",game_folder);
#elif defined(GUN_AUX_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-guncleanup-probe.dll",game_folder);
#elif defined(GUN_WORLD_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-gunworld-probe.dll",game_folder);
#elif defined(GUN_RADAR_PAGE_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-gunradarpage-probe.dll",game_folder);
#elif defined(GUN_CORE_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-guncore-probe.dll",game_folder);
#elif defined(GUN_PLANE_STATION_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-gunplane-probe.dll",game_folder);
#elif defined(GUN_OWNER_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-gunowners-probe.dll",game_folder);
#elif defined(GUN_SHIP_STATION_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-gunship-probe.dll",game_folder);
#elif defined(GUN_SESSION_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-gunsession-probe.dll",game_folder);
#elif defined(GUN_DIGIT_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-gundigit-probe.dll",game_folder);
#elif defined(GUN_FIRE_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-gunfire-probe.dll",game_folder);
#elif defined(GUN_PLAYER_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-gunplayer-probe.dll",game_folder);
#elif defined(GUN_PAGE_ROUTING_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-gunpage-routing-probe.dll",game_folder);
#elif defined(GUN_HUD_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-gunhud-probe.dll",game_folder);
#elif defined(GUN_AMMO_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-gunammo-probe.dll",game_folder);
#elif defined(GUN_ALLOCATOR_PROBE)
    snprintf(dll,sizeof dll,"%s\\terrain-gunallocator-probe.dll",game_folder);
#elif defined(GUN_PAGE_PREVIEW)
    snprintf(dll,sizeof dll,"%s\\terrain-gunpage-preview.dll",game_folder);
#else
    snprintf(dll,sizeof dll,"%s\\terrain-minimap.dll",game_folder);
#endif
#if defined(D3D9_WRAPPER_TEST)
    snprintf(logpath,sizeof logpath,"%s\\d3d9-test-presentation.log",game_folder);
#elif defined(WIDE_PRESENTATION_EXPERIMENT)
    snprintf(logpath,sizeof logpath,"%s\\wide-simulation120-presentation.log",game_folder);
#elif defined(HIGH_SIMULATION_RATE_EXPERIMENT)
    snprintf(logpath,sizeof logpath,"%s\\native-simulation120-presentation.log",game_folder);
#elif defined(HIGH_FRAME_RATE_EXPERIMENT)
    snprintf(logpath,sizeof logpath,"%s\\native-120fps-presentation.log",game_folder);
#elif defined(NATIVE_PRESENTATION_EXPERIMENT)
    snprintf(logpath,sizeof logpath,"%s\\native-presentation.log",game_folder);
#elif defined(SCALED_PRESENTATION_EXPERIMENT)
    snprintf(logpath,sizeof logpath,"%s\\scaled-presentation.log",game_folder);
#elif defined(RADAR_TEXTURE_CONTROL_EXPERIMENT)
    snprintf(logpath,sizeof logpath,"%s\\radar-texture-control.log",game_folder);
#elif defined(MESH_CAPACITY_EXPERIMENT)
    snprintf(logpath,sizeof logpath,"%s\\mesh-capacity.log",game_folder);
#else
    snprintf(logpath,sizeof logpath,"%s\\terrain-launch.log",game_folder);
#endif
    log=fopen(logpath,"w");
    while(GetTickCount()-start<30000 && WaitForSingleObject(game_process,0)==WAIT_TIMEOUT) {
        HANDLE f=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,0,NULL);
        if(f!=INVALID_HANDLE_VALUE) {
            DWORD n=0;
            if(ReadFile(f,buf,sizeof buf-1,&n,NULL)) { buf[n]=0; if(strstr(buf,"Sunrise Engine: Initializing Complete")) { CloseHandle(f); break; } }
            CloseHandle(f);
        }
        Sleep(100);
    }
    if(GetTickCount()-start>=30000 || WaitForSingleObject(game_process,0)!=WAIT_TIMEOUT) { if(log){fputs("Engine did not initialize.\n",log);fclose(log);} return 1; }
    remote=VirtualAllocEx(game_process,NULL,strlen(dll)+1,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    if(!remote || !WriteProcessMemory(game_process,remote,dll,strlen(dll)+1,NULL)) goto fail;
    loader=CreateRemoteThread(game_process,NULL,0,(LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleA("kernel32.dll"),"LoadLibraryA"),remote,0,NULL);
    if(!loader) goto fail;
    if(WaitForSingleObject(loader,10000)==WAIT_OBJECT_0) GetExitCodeThread(loader,&module);
    CloseHandle(loader);
    if(!module) goto fail;
    VirtualFreeEx(game_process,remote,0,MEM_RELEASE);
#ifdef SCALED_PRESENTATION_EXPERIMENT
    if (scaled_device_ready) resize_presentation((HWND)unused,log);
    else if (log) fprintf(log,"Presentation requires a %dx%d windowed device.\n",target_width,target_height);
#endif
    if(log){
        fputs("Terrain plugin loaded.\n",log);
        fflush(log);
#ifdef MESH_CAPACITY_EXPERIMENT
        sample_mesh_capacity(log);
#endif
        fclose(log);
    }
    return 0;
fail:
    if(log){fprintf(log,"Terrain plugin load failed: %lu\n",(unsigned long)GetLastError());fclose(log);} return 1;
}

int main(void) {
    char folder[MAX_PATH],exe[MAX_PATH],outpath[MAX_PATH],*s;
    STARTUPINFOA si={0}; PROCESS_INFORMATION pi={0}; DEBUG_EVENT ev;
    HANDLE thread=NULL; FILE *out; BYTE saved=0xcc,bp=0xcc; SIZE_T n; DWORD old;
    unsigned attempts=0; int worker_started=0;
    BOOL format_retry = FALSE;
    const uintptr_t address=0x40db87;
    if(!GetModuleFileNameA(NULL,folder,sizeof folder) || !(s=strrchr(folder,'\\'))) return 1;
    *s=0;
#ifdef SCALED_PRESENTATION_EXPERIMENT
    BYTE saved_prepare = 0;
    char command_line[MAX_PATH+16];
#if defined(D3D9_WRAPPER_TEST)
    const char *game_executable="PacificGunner-wide-d3d9-test.exe";
    const char *display_log="terrain-display-d3d9-test.log";
#elif defined(WIDE_PRESENTATION_EXPERIMENT)
    const char *game_executable="PacificGunner-wide-simulation120.exe";
    const char *display_log="terrain-display-wide-simulation120.log";
#elif defined(HIGH_SIMULATION_RATE_EXPERIMENT)
    const char *game_executable="PacificGunner-simulation120.exe";
    const char *display_log="terrain-display-simulation120.log";
#elif defined(HIGH_FRAME_RATE_EXPERIMENT)
    const char *game_executable="PacificGunner-120fps.exe";
    const char *display_log="terrain-display-120fps.log";
#else
    const char *game_executable="PacificGunner-mesh1024.exe";
#ifdef NATIVE_PRESENTATION_EXPERIMENT
    const char *display_log="terrain-display-native.log";
#else
    const char *display_log="terrain-display-scaled.log";
#endif
#endif
    BOOL (WINAPI *enable_dpi)(void) = (void *)GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDPIAware");
    if (enable_dpi) enable_dpi();
#elif defined(HIGH_RESOLUTION_EXPERIMENT)
    const char *game_executable="PacificGunner-1440x1080.exe";
    const char *display_log="terrain-display-1440x1080.log";
#elif defined(RADAR_TEXTURE_CONTROL_EXPERIMENT)
    const char *game_executable="PacificGunner-mesh1024.exe";
    const char *display_log="terrain-display-radar-control.log";
#elif defined(MESH_CAPACITY_EXPERIMENT)
    const char *game_executable="PacificGunner-mesh1024.exe";
    const char *display_log="terrain-display.log";
#else
    const char *game_executable="PacificGunner-radar-diagnostic.exe";
    const char *display_log="terrain-display.log";
#endif
    if(snprintf(exe,sizeof exe,"%s\\%s",folder,game_executable)>=(int)sizeof exe ||
       snprintf(outpath,sizeof outpath,"%s\\%s",folder,display_log)>=(int)sizeof outpath) return 1;
    out=fopen(outpath,"w"); if(!out) return 1;
    si.cb=sizeof si;
#ifdef D3D9_WRAPPER_TEST
    EnumDisplayMonitors(NULL, NULL, find_second_monitor, 0);
    MONITORINFO monitor = {sizeof(MONITORINFO), {0}, {0}, 0};
    if (test_monitor && GetMonitorInfoA(test_monitor, &monitor)) {
        si.dwFlags |= STARTF_USEPOSITION;
        si.dwX = (DWORD)monitor.rcMonitor.left;
        si.dwY = (DWORD)monitor.rcMonitor.top;
    } else {
        fputs("No secondary display found. Using the game's initial monitor.\n", out);
    }
#endif
#ifdef SCALED_PRESENTATION_EXPERIMENT
    snprintf(command_line,sizeof command_line,"\"%s\" -window",exe);
    char *arguments=command_line;
#else
    char *arguments=NULL;
#endif
    if(!CreateProcessA(exe,arguments,NULL,NULL,FALSE,DEBUG_ONLY_THIS_PROCESS,NULL,folder,&si,&pi)) { fprintf(out,"CreateProcess error %lu\n",(unsigned long)GetLastError()); fclose(out); return 1; }
    strcpy(game_folder,folder); game_process=pi.hProcess;
#ifdef HIGH_SIMULATION_RATE_EXPERIMENT
    struct stall_probe probe = {0};
    probe.progress = probe.next_poll = GetTickCount();
    snprintf(probe.heartbeat, sizeof probe.heartbeat, "%s\\simulation-rate-120.log", folder);
#endif
    for (;;) {
#ifdef HIGH_SIMULATION_RATE_EXPERIMENT
        poll_mission_stall(&probe, &pi, out);
        if (!WaitForDebugEvent(&ev, 250)) {
            if (GetLastError() != ERROR_SEM_TIMEOUT) break;
            continue;
        }
#else
        if (!WaitForDebugEvent(&ev, INFINITE)) break;
#endif
        DWORD status=DBG_CONTINUE; int finish=0; HWND show_window=NULL;
        if(ev.dwDebugEventCode==CREATE_PROCESS_DEBUG_EVENT) {
            if(ev.u.CreateProcessInfo.hFile) CloseHandle(ev.u.CreateProcessInfo.hFile);
            if(!ReadProcessMemory(pi.hProcess,(void *)address,&saved,1,&n) || n!=1 || saved!=0x3b ||
               !VirtualProtectEx(pi.hProcess,(void *)address,1,PAGE_EXECUTE_READWRITE,&old) ||
               !WriteProcessMemory(pi.hProcess,(void *)address,&bp,1,&n) || n!=1) {
                fputs("Could not install breakpoint.\n",out); finish=1;
            }
            FlushInstructionCache(pi.hProcess,(void *)address,1);
#ifdef SCALED_PRESENTATION_EXPERIMENT
            if (!ReadProcessMemory(pi.hProcess,(void *)prepare_device,&saved_prepare,1,&n) || n!=1 || saved_prepare!=0x8b ||
                !VirtualProtectEx(pi.hProcess,(void *)prepare_device,1,PAGE_EXECUTE_READWRITE,&old) ||
                !WriteProcessMemory(pi.hProcess,(void *)prepare_device,&bp,1,&n) || n!=1) {
                fputs("Could not install back-buffer breakpoint.\n",out); finish=1;
            }
            FlushInstructionCache(pi.hProcess,(void *)prepare_device,1);
#endif
        } else if(ev.dwDebugEventCode==LOAD_DLL_DEBUG_EVENT) {
            if(ev.u.LoadDll.hFile) CloseHandle(ev.u.LoadDll.hFile);
        } else if(ev.dwDebugEventCode==EXCEPTION_DEBUG_EVENT) {
            EXCEPTION_RECORD *e=&ev.u.Exception.ExceptionRecord;
#ifdef SCALED_PRESENTATION_EXPERIMENT
            if (e->ExceptionCode==EXCEPTION_BREAKPOINT && (uintptr_t)e->ExceptionAddress==prepare_device) {
                if (!fix_back_buffer(pi.hProcess,ev.dwThreadId,saved_prepare,out)) {
                    fputs("Could not resume device creation.\n",out); finish=1;
                }
            } else
#endif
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
#ifdef D3D9_WRAPPER_TEST
                    if (trying_hardware_vertices && (LONG)ctx.Eax < 0) {
                        DWORD behavior = software_vertices;
                        trying_hardware_vertices = FALSE;
                        if (WriteProcessMemory(pi.hProcess, (void *)(ctx.Ebp - vertex_processing_offset),
                                               &behavior, sizeof behavior, NULL)) {
                            fputs("Hardware vertex processing was rejected. Retrying the game's original flags.\n", out);
                            ctx.Eip = (DWORD)prepare_device;
                        } else {
                            WriteProcessMemory(pi.hProcess, (void *)address, &saved, 1, NULL);
                            ctx.Eip = (DWORD)address;
                        }
                    } else
#endif
                    if (!format_retry && (LONG)ctx.Eax<0 && obj) {
                        format_retry = TRUE;
                        /* Retry in a window using the desktop's back-buffer
                           format; this only modifies the diagnostic process. */
                        pp[2]=22; pp[7]=1; pp[11]=0; pp[12]=0;
#if defined(SCALED_PRESENTATION_EXPERIMENT) && !defined(NATIVE_PRESENTATION_EXPERIMENT)
                        /* Preserve startup on adapters that reject the explicit size. */
                        pp[0]=0; pp[1]=0;
#endif
                        if (WriteProcessMemory(pi.hProcess,(void *)(obj+0x6c),pp,13*sizeof(uint32_t),&n) && n==13*sizeof(uint32_t)) {
                            fputs("Retrying with windowed desktop format.\n",out); fflush(out);
                            ctx.Eip=0x40db48;
                        } else { WriteProcessMemory(pi.hProcess,(void *)address,&saved,1,&n); ctx.Eip=(DWORD)address; }
                    } else {
                        if ((LONG)ctx.Eax>=0) {
                            show_window=(HWND)(uintptr_t)pp[6];
#ifdef SCALED_PRESENTATION_EXPERIMENT
                            if (!show_window) show_window=(HWND)(uintptr_t)pp[13];
                            scaled_device_ready=pp[7] && pp[0]==target_width && pp[1]==target_height;
#endif
                        }
                        WriteProcessMemory(pi.hProcess,(void *)address,&saved,1,&n); ctx.Eip=(DWORD)address;
                    }
                    fflush(out);
                    FlushInstructionCache(pi.hProcess,(void *)address,1);
                    SetThreadContext(thread,&ctx);
                } else fputs("Could not read thread context.\n",out);
                if(thread) CloseHandle(thread);
            } else if(e->ExceptionCode!=EXCEPTION_BREAKPOINT) {
                fprintf(out,"Exception 0x%08lx at %p (first chance %lu)\n",(unsigned long)e->ExceptionCode,e->ExceptionAddress,(unsigned long)ev.u.Exception.dwFirstChance);
#ifdef HIGH_SIMULATION_RATE_EXPERIMENT
                if (e->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && e->NumberParameters >= 2) {
                    CONTEXT context = {0};
                    context.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
                    fprintf(out, "  Access type=%lu address=%p\n",
                            (unsigned long)e->ExceptionInformation[0], (void *)e->ExceptionInformation[1]);
                    HANDLE faulting = OpenThread(THREAD_GET_CONTEXT, FALSE, ev.dwThreadId);
                    if (faulting) {
                        if (GetThreadContext(faulting, &context)) log_thread_state(out, pi.hProcess, &context);
                        CloseHandle(faulting);
                    }
                }
#endif
                fflush(out);
                status=DBG_EXCEPTION_NOT_HANDLED;
            }
        } else if(ev.dwDebugEventCode==EXIT_PROCESS_DEBUG_EVENT) { fprintf(out,"Exit code 0x%08lx\n",(unsigned long)ev.u.ExitProcess.dwExitCode); finish=1; }
        ContinueDebugEvent(ev.dwProcessId,ev.dwThreadId,status);
        if (show_window) {
            BOOL shown=ShowWindowAsync(show_window,SW_RESTORE);
            BOOL focused=SetForegroundWindow(show_window);
            fprintf(out,"Window restore requested: %d; foreground requested: %d\n",shown,focused); fflush(out);
            if(!worker_started) { HANDLE worker=CreateThread(NULL,0,inject_when_ready,show_window,0,NULL); if(worker){CloseHandle(worker);worker_started=1;} }
        }
        if(finish) break;
    }
    fclose(out); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); return 0;
}
