#include "page_input.h"
#include <stdio.h>
#include <stdlib.h>
static void check(int ok) { if(!ok) { fputs("Page input failed\n",stderr); exit(1); } }
int main(void) {
    struct gun_page_input s={0};
    const unsigned letters=(1u<<0)|(1u<<9), middle=1u<<10;
    check(gun_page_input_update(&s,letters,0)==0);
    check(gun_page_input_update(&s,letters,1)==0);
    check(gun_page_input_update(&s,letters|middle,1)==middle);
    check(gun_page_input_update(&s,letters|middle,1)==0);
    check(gun_page_input_update(&s,0,1)==0);
    check(gun_page_input_update(&s,letters,1)==letters);
    check(gun_page_input_update(&s,middle,0)==0);
    check(gun_page_input_update(&s,middle,1)==0);
    check(gun_page_input_update(&s,0,1)==0);
    check(gun_page_input_update(&s,middle,1)==middle);
    puts("Gun key and middle-button edges passed"); return 0;
}
