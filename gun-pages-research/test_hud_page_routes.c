#include <stdio.h>
#include <stdlib.h>

unsigned gun_hud_page;
int __attribute__((thiscall)) mock_activity_getter(void *receiver,int id) {
    return (receiver==(void *)0x1234 ? 100 : -1000)+id;
}
int __attribute__((thiscall)) mock_ammo_getter(void *receiver,int id) {
    return (receiver==(void *)0x1234 ? 200 : -1000)+id;
}
int *__attribute__((thiscall)) mock_position_getter(void *receiver,int *out,int id) {
    *out=(receiver==(void *)0x1234 ? 300 : -1000)+id; return out;
}
extern int __attribute__((thiscall)) hud_activity_getter(void *,int);
extern int __attribute__((thiscall)) hud_ammo_getter(void *,int);
extern int __attribute__((thiscall)) radar_activity_getter(void *,int),radar_ammo_getter(void *,int);
extern int *__attribute__((thiscall)) radar_position_getter(void *,int *,int);
extern int test_hud_compare(int slot,int selected);

static void check(int ok) { if(!ok) { fputs("HUD route failed\n",stderr); exit(1); } }
int main(void) {
    unsigned page; int slot, selected;
    for(page=0;page<2;page++) {
        gun_hud_page=page;
        for(slot=0;slot<10;slot++) {
            int logical=(int)page*10+slot;
            check(hud_activity_getter((void *)0x1234,slot)==100+logical);
            check(hud_ammo_getter((void *)0x1234,slot)==200+logical);
            check(radar_activity_getter((void *)0x1234,slot)==100+logical);
            check(radar_ammo_getter((void *)0x1234,slot)==200+logical);
            { int position=-1; check(radar_position_getter((void *)0x1234,&position,slot)==&position && position==300+logical); }
            for(selected=0;selected<20;selected++)
                check(test_hud_compare(slot,selected)==(logical==selected));
        }
    }
    puts("HUD getter arguments, receiver and selected comparison passed on both pages");
    return 0;
}
