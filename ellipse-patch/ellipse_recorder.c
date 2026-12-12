#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "movement_registry.h"

/* Bound to the accompanying, hash-verified ellipse-v2 executable. */
#define REGISTRY_ADDRESS ((uintptr_t)0x006aed20)
#include <stdint.h>

static struct movement_binding bindings[MOVEMENT_MAX_OBJECTS];
static float last_x, last_z;

static int read_exact(HANDLE process, const void *address, void *dest, size_t size) {
    SIZE_T got = 0;
    return ReadProcessMemory(process, address, dest, size, &got) && got == size;
}

static int sample(HANDLE process, uintptr_t registry_address, FILE *log, double elapsed) {
    size_t i;
    int found = 0;
    uintptr_t array = registry_address + offsetof(struct movement_registry, objects);
    if (!read_exact(process, (void *)array, bindings, sizeof(bindings))) return -1;
    for (i = 0; i < MOVEMENT_MAX_OBJECTS; ++i) {
        unsigned char data[0x100];
        float x, y, z;
        const struct movement_setting *s = &bindings[i].setting;
        if (!bindings[i].object || s->kind != MOVEMENT_ELLIPSE) continue;
        if (!read_exact(process, bindings[i].object, data, sizeof(data))) continue;
        memcpy(&x, data + 0xf4, sizeof(x));
        memcpy(&y, data + 0xf8, sizeof(y));
        memcpy(&z, data + 0xfc, sizeof(z));
        if (s->radius_x <= 0 || s->radius_z <= 0) continue;
        fprintf(log, "%.1f,%p,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f,%.2f,%d\n",
                elapsed, bindings[i].object, x, y, z, s->center_x, s->center_z,
                s->radius_x, s->radius_z, s->direction);
        last_x = x;
        last_z = z;
        ++found;
    }
    if (found) fflush(log);
    return found;
}

static int self_test(void) {
    struct movement_registry *r = calloc(1, sizeof(*r));
    unsigned char object[0x100] = {0};
    float x = 123.0f, y = 456.0f, z = -789.0f;
    char temp_dir[MAX_PATH], temp_name[MAX_PATH];
    FILE *file;
    char line[512];
    int ok;
    if (!r || !GetTempPathA(sizeof(temp_dir), temp_dir) ||
        !GetTempFileNameA(temp_dir, "elt", 0, temp_name)) return 1;
    file = fopen(temp_name, "w+");
    if (!file) { DeleteFileA(temp_name); free(r); return 1; }
    memcpy(object + 0xf4, &x, 4); memcpy(object + 0xf8, &y, 4); memcpy(object + 0xfc, &z, 4);
    r->objects[0].object = object;
    r->objects[0].setting.kind = MOVEMENT_ELLIPSE;
    r->objects[0].setting.radius_x = 900; r->objects[0].setting.radius_z = 250;
    r->objects[0].setting.direction = 1;
    ok = sample(GetCurrentProcess(), (uintptr_t)r, file, 1.0) == 1;
    rewind(file);
    ok = ok && fgets(line, sizeof(line), file) && strstr(line, "123.000,456.000,-789.000");
    fclose(file); DeleteFileA(temp_name); free(r);
    puts(ok ? "Recorder self-test passed." : "Recorder self-test failed.");
    return ok ? 0 : 1;
}

int main(int argc, char **argv) {
    STARTUPINFOA startup;
    PROCESS_INFORMATION process;
    SYSTEMTIME now;
    char exe[MAX_PATH], logname[MAX_PATH], *last;
    DWORD began, last_report = 0;
    HANDLE log_handle;
    int fd;
    FILE *log = NULL;
    int ever_seen = 0;
    if (argc == 2 && !strcmp(argv[1], "--self-test")) return self_test();
    if (!GetModuleFileNameA(NULL, exe, sizeof(exe))) return 1;
    last = strrchr(exe, '\\');
    if (!last || (size_t)(last - exe) + 32 >= sizeof(exe)) return 1;
    strcpy(last + 1, "PacificGunner-ellipse-v2.exe");
    *last = 0;
    if (!SetCurrentDirectoryA(exe)) { puts("Cannot open the game folder."); return 1; }
    *last = '\\';
    memset(&startup, 0, sizeof(startup)); startup.cb = sizeof(startup);
    memset(&process, 0, sizeof(process));
    if (!CreateProcessA(exe, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process)) {
        printf("Could not start the game (Windows error %lu).\n", (unsigned long)GetLastError());
        return 1;
    }
    CloseHandle(process.hThread);
    GetLocalTime(&now);
    snprintf(logname, sizeof(logname), "ellipse-track-%04u%02u%02u-%02u%02u%02u-%lu.csv",
             now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond,
             (unsigned long)process.dwProcessId);
    log_handle = CreateFileA(logname, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_NEW,
                             FILE_ATTRIBUTE_NORMAL, NULL);
    if (log_handle == INVALID_HANDLE_VALUE) {
        printf("Could not create %s. The game is still running.\n", logname);
        CloseHandle(process.hProcess);
        return 1;
    }
    fd = _open_osfhandle((intptr_t)log_handle, _O_WRONLY | _O_TEXT);
    if (fd < 0) { CloseHandle(log_handle); CloseHandle(process.hProcess); return 1; }
    log = _fdopen(fd, "w");
    if (!log) { _close(fd); CloseHandle(process.hProcess); return 1; }
    fputs("elapsed_seconds,object,x,y,z,center_x,center_z,radius_x,radius_z,direction\n", log);
    fflush(log);
    printf("Game started. Recording to %s in the game folder.\n", logname);
    puts("Keep this window open while playing. Close the game when finished.");
    began = GetTickCount();
    while (WaitForSingleObject(process.hProcess, 1000) == WAIT_TIMEOUT) {
        DWORD elapsed_ms = GetTickCount() - began;
        int result = sample(process.hProcess, REGISTRY_ADDRESS, log, elapsed_ms / 1000.0);
        if (result > 0) ever_seen = 1;
        if (elapsed_ms - last_report >= 15000) {
            if (result > 0) printf("Ship position: X %.1f, Z %.1f\n", last_x, last_z);
            else puts(ever_seen ? "Waiting for the ship..." : "Waiting for the ellipse patrol level...");
            last_report = elapsed_ms;
        }
    }
    fclose(log);
    CloseHandle(process.hProcess);
    printf("Game closed. %s\n", ever_seen ? "Track saved." : "No ellipse-controlled ship was detected.");
    printf("File: %s\n", logname);
    puts("Press Enter to close this window.");
    getchar();
    return 0;
}
