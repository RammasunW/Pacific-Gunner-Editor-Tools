#include "terrain_radar.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    short grid[25] = {0};
    unsigned pixels[25];
    /* One land cell east of the center. */
    grid[1 * 5 + 2] = 10;
    assert(!terrain_radar_render(0, 5, 5, grid, 5, 5, 0, 0, 1, 0, 0, 1, 100, 0));
    assert(terrain_radar_render(pixels, 5, 5, grid, 5, 5, 0, 0, 1, 0, 0, 1, 100, 0));
    assert(pixels[0] == 0); /* corner is clipped */
    assert(pixels[2*5+4] == 0x60315333u); /* east */
    assert(pixels[2*5+2] == 0x60b8b8b2u); /* center is sea */
    assert(terrain_radar_render(pixels, 5, 5, grid, 5, 5, 0, 0, 0, -1, 1, 0, 100, 0));
    assert(pixels[0*5+2] == 0x60315333u); /* east is now up */
    assert(terrain_radar_render(pixels, 5, 5, grid, 5, 5, 75, 0, 1, 0, 0, 1, 100, 0));
    assert(pixels[2*5+2] == 0x60315333u); /* moving center */
    assert(terrain_radar_render(pixels, 5, 5, grid, 5, 5, 75, 0, 1, 0, 0, 1, 100, 10));
    assert(pixels[2*5+2] == 0x60b8b8b2u); /* water level */
    grid[1 * 5 + 4] = 10;
    assert(terrain_radar_render(pixels, 5, 5, grid, 5, 5, 10000, 0, 1, 0, 0, 1, 100, 0));
    assert(pixels[2*5+2] == 0x60315333u); /* height lookup clamps to edge */
    puts("terrain radar sampling tests passed");
    return 0;
}
