#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned char gun_digit_test_memory[0x1000];
int install_digit_probe(void);
void gun_digit_hook(void) {}
static void check(int ok) { if(!ok) { fputs("Digit install failed\n",stderr); exit(1); } }
int main(int argc,char **argv) {
    unsigned char orig[0x1000]; FILE *f; unsigned i; int32_t rel;
    check(argc==2); f=fopen(argv[1],"rb"); check(f!=NULL);
    check(!fseek(f,0xb2000,SEEK_SET) && fread(orig,1,sizeof orig,f)==sizeof orig); fclose(f);
    memcpy(gun_digit_test_memory,orig,sizeof orig); gun_digit_test_memory[0xe5a]^=1;
    check(!install_digit_probe()); check(gun_digit_test_memory[0xe59]==orig[0xe59]);
    memcpy(gun_digit_test_memory,orig,sizeof orig); check(install_digit_probe());
    check(gun_digit_test_memory[0xe59]==0xe9);
    memcpy(&rel,gun_digit_test_memory+0xe5a,4);
    check((uintptr_t)(0x4b2e59u+5+rel)==(uintptr_t)gun_digit_hook);
    for(i=0;i<sizeof orig;i++) if(i<0xe59 || i>=0xe61) check(orig[i]==gun_digit_test_memory[i]);
    puts("Digit patch installation validated against baseline"); return 0;
}
