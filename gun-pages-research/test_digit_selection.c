#include "digit_selection.h"
#include <stdio.h>
#include <stdlib.h>
static int init(void *p,void *c) { (void)p;(void)c;return 1; }
static void done(void *p,void *c) { (void)p;(void)c; }
static void check(int ok) { if(!ok) { fputs("Digit selection failed\n",stderr); exit(1); } }
int main(void) {
    static struct extended_gun_storage storage; static unsigned char player[0xb328],keys[10];
    struct gun_lifecycle ops={init,done,init,done,0}; int i;
    check(gun_storage_init(&storage,&ops));
    for(i=0;i<20;i++) ((unsigned char *)gun_storage_weapon(&storage,player,i))[0x1174]=1;
    check(gun_digit_selection(&storage,player,0,keys)==-1);
    for(i=0;i<10;i++) {
        keys[i]=2; check(gun_digit_selection(&storage,player,0,keys)==i);
        check(gun_digit_selection(&storage,player,1,keys)==i+10); keys[i]=0;
    }
    keys[0]=keys[9]=2; check(gun_digit_selection(&storage,player,1,keys)==19);
    ((unsigned char *)gun_storage_weapon(&storage,player,19))[0x1174]=0;
    check(gun_digit_selection(&storage,player,1,keys)==10);
    keys[0]=1; check(gun_digit_selection(&storage,player,1,keys)==-1);
    check(gun_digit_selection(&storage,player,2,keys)==-1);
    gun_storage_destroy(&storage);
    check(gun_digit_selection(&storage,player,1,keys)==-1);
    puts("Page-aware number keys passed for 20 gun positions"); return 0;
}
