#include "digit_selection.h"
int gun_digit_selection(struct extended_gun_storage *s,void *player,unsigned page,const unsigned char states[10]) {
    int i,result=-1;
    if(!s || !player || !states || page>1) return -1;
    for(i=0;i<10;i++) if(states[i]==2) {
        int id=(int)page*10+i;
        unsigned char *weapon=(unsigned char *)gun_storage_weapon(s,player,id);
        if(weapon && weapon[0x1174]) result=id;
    }
    return result;
}
