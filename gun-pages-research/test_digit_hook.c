#include <stdio.h>
#include <stdlib.h>
static void *expected;
int gun_digit_hook_lookup(void *p) { return p==expected ? 17 : -1; }
int test_digit_hook(void *p);
int main(void) {
    expected=(void *)0x1234;
    if(test_digit_hook(expected)!=17 || test_digit_hook((void *)0x5678)!=-1) {
        fputs("Digit hook frame or return failed\n",stderr); return 1;
    }
    puts("Digit hook frame and local result passed"); return 0;
}
