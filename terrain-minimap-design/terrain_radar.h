#ifndef TERRAIN_RADAR_H
#define TERRAIN_RADAR_H

/* Grid samples use the game's 50-unit cells and row-major Z/X ordering.
 * out is a width*height array of ARGB pixels; outside the circle is transparent.
 * right and up are world-space unit vectors corresponding to the screen axes.
 * half_span is the world distance from the center to the circular edge. */
int terrain_radar_render(unsigned *out, int width, int height,
                         const short *grid, int columns, int rows,
                         float center_x, float center_z,
                         float right_x, float right_z, float up_x, float up_z,
                         float half_span, short water_height);

#endif
