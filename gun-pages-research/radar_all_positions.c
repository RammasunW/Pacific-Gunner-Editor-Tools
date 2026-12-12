#include <stddef.h>
/* Twenty physical radar vectors; the original HUD has space for only ten. */
float gun_radar_positions[20*3];
float *gun_radar_position(int id) {
    return id>=0 && id<20 ? gun_radar_positions+id*3 : 0;
}
