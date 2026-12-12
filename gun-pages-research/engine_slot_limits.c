#include <stddef.h>
#include <string.h>
/* Candidate limits in engine allocation and add-ammo paths. The native
 * clear-all loop remains ten until its pre-construction behavior is handled;
 * these changes also stay uninstalled until every dependent route is safe. */
struct change { unsigned offset; unsigned char before[4],after[4]; };
static const struct change changes[]={
    {0x7cd,{0x83,0x7d,0x08,0x0a},{0x83,0x7d,0x08,0x14}},
    {0xd48,{0x83,0x7d,0xec,0x0a},{0x83,0x7d,0xec,0x14}}
};
int prepare_engine_slot_limits(unsigned char *code,size_t len) {
    size_t i;
    if(!code) return 0;
    for(i=0;i<sizeof changes/sizeof changes[0];i++)
        if(changes[i].offset+4>len || memcmp(code+changes[i].offset,changes[i].before,4)) return 0;
    for(i=0;i<sizeof changes/sizeof changes[0];i++) memcpy(code+changes[i].offset,changes[i].after,4);
    return 1;
}
