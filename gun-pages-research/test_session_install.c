#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned char gun_session_spawn_memory[5],gun_session_reset_memory[5],gun_session_clear_memory[5],gun_session_update_memory[5];
int install_session_probe(void);
void gun_session_spawn_hook(void) {} void gun_session_reset_hook(void) {} void gun_session_player_clear_hook(void) {} void gun_session_player_update_hook(void) {}
static void check(int ok) { if(!ok) { fputs("Session installer failed\n",stderr); exit(1); } }
int main(int argc,char **argv) {
    unsigned char a[5],b[5],c[5],d[5]; int32_t rel; FILE *f;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0xa531e,SEEK_SET) && fread(a,1,5,f)==5);
    check(!fseek(f,0x875b0,SEEK_SET) && fread(b,1,5,f)==5);
    check(!fseek(f,0xa4442,SEEK_SET) && fread(c,1,5,f)==5);
    check(!fseek(f,0xb2550,SEEK_SET) && fread(d,1,5,f)==5); fclose(f);
    memcpy(gun_session_spawn_memory,a,5); memcpy(gun_session_reset_memory,b,5); memcpy(gun_session_clear_memory,c,5); memcpy(gun_session_update_memory,d,5);
    gun_session_spawn_memory[1]^=1; check(!install_session_probe()); check(!memcmp(gun_session_reset_memory,b,5));
    memcpy(gun_session_spawn_memory,a,5); check(install_session_probe());
    check(gun_session_spawn_memory[0]==0xe8 && gun_session_reset_memory[0]==0xe9);
    memcpy(&rel,gun_session_spawn_memory+1,4); check((uintptr_t)(0x4a531eu+5+rel)==(uintptr_t)gun_session_spawn_hook);
    memcpy(&rel,gun_session_reset_memory+1,4); check((uintptr_t)(0x4875b0u+5+rel)==(uintptr_t)gun_session_reset_hook);
    check(gun_session_clear_memory[0]==0xe8);
    memcpy(&rel,gun_session_clear_memory+1,4); check((uintptr_t)(0x4a4442u+5+rel)==(uintptr_t)gun_session_player_clear_hook);
    check(gun_session_update_memory[0]==0xe9);
    memcpy(&rel,gun_session_update_memory+1,4); check((uintptr_t)(0x4b2550u+5+rel)==(uintptr_t)gun_session_player_update_hook);
    puts("Session patch installation validated against baseline"); return 0;
}
