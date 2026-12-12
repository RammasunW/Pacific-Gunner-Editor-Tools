#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Candidate limits for player update code. Buffer corresponds to VA
 * 0x4b3000. This does not change the allocator and is not installed in the
 * game: the extra records and every dependent access must be ready first. */
struct limit_change { unsigned offset; unsigned char before[7],after[7]; unsigned len; };
static const struct limit_change changes[]={
    {0x049,{0x83,0x7d,0xc4,0x0a},{0x83,0x7d,0xc4,0x14},4},
    {0x262,{0x83,0x7d,0xbc,0x0a},{0x83,0x7d,0xbc,0x14},4},
    {0x301,{0xc7,0x45,0xc8,0x09,0,0,0},{0xc7,0x45,0xc8,0x13,0,0,0},7},
    {0x36e,{0x83,0x7d,0xc8,0x09},{0x83,0x7d,0xc8,0x13},4},
    {0xf7c,{0x83,0x7d,0xb4,0x0a},{0x83,0x7d,0xb4,0x14},4},
    {0xfbb,{0xc7,0x45,0xb4,0x0a,0,0,0},{0xc7,0x45,0xb4,0x14,0,0,0},7},
    /* Periodic ammunition replenishment iterates the guns as well. */
    {0x2984,{0x83,0xbd,0x90,0xfd,0xff,0xff,0x0a},{0x83,0xbd,0x90,0xfd,0xff,0xff,0x14},7}
};
int prepare_extended_player_limits(unsigned char *code,size_t length) {
    size_t i;
    if(!code) return 0;
    for(i=0;i<sizeof changes/sizeof changes[0];i++)
        if(changes[i].offset+changes[i].len>length ||
           memcmp(code+changes[i].offset,changes[i].before,changes[i].len)) return 0;
    for(i=0;i<sizeof changes/sizeof changes[0];i++)
        memcpy(code+changes[i].offset,changes[i].after,changes[i].len);
    return 1;
}
