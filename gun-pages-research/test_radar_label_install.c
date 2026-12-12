#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned char gun_radar_label_test_memory[6];
int install_radar_label_probe(void);
void gun_radar_label_override(void) {}
static void check(int ok) { if(!ok) { fputs("Radar label installer failed\n",stderr); exit(1); } }
int main(int argc,char **argv) {
    unsigned char original[6]; int32_t rel; FILE *f;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0x27675e,SEEK_SET) && fread(original,1,6,f)==6); fclose(f);
    memcpy(gun_radar_label_test_memory,original,6); gun_radar_label_test_memory[0]^=1; check(!install_radar_label_probe());
    memcpy(gun_radar_label_test_memory,original,6); check(install_radar_label_probe());
    check(gun_radar_label_test_memory[0]==0xe9 && gun_radar_label_test_memory[5]==0x90);
    memcpy(&rel,gun_radar_label_test_memory+1,4); check((uintptr_t)(0x6af75eu+5+rel)==(uintptr_t)gun_radar_label_override);
    puts("Radar label hook validated against baseline"); return 0;
}
