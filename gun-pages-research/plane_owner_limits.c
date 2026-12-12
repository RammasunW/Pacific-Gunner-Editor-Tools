#include <stddef.h>
#include <string.h>
/* Prepared in memory only. The function at 0x78c41e is separately replaced
 * and must itself iterate twenty owners before these changes are installed. */
struct change { unsigned offset; unsigned char before[3],after[3]; };
static const struct change changes[]={
    {0x2c1,{0x83,0xf8,0x28},{0x83,0xf8,0x50}},
    {0x406,{0x83,0xfe,0x09},{0x83,0xfe,0x13}},
    {0x506,{0x83,0xf8,0x09},{0x83,0xf8,0x13}},
    {0x556,{0x83,0xf8,0x09},{0x83,0xf8,0x13}},
    {0x600,{0x83,0xf8,0x09},{0x83,0xf8,0x13}},
    {0x6fb,{0x83,0xfb,0x0a},{0x83,0xfb,0x14}}
};
int prepare_plane_owner_limits(unsigned char *code,size_t len) {
    size_t i;
    if(!code) return 0;
    for(i=0;i<sizeof changes/sizeof changes[0];i++)
        if(changes[i].offset+3>len || memcmp(code+changes[i].offset,changes[i].before,3)) return 0;
    for(i=0;i<sizeof changes/sizeof changes[0];i++) memcpy(code+changes[i].offset,changes[i].after,3);
    return 1;
}
