#include "terrain_radar.h"

/* The original radar texture uses mostly 74–111 alpha (out of 255). */
#define RADAR_LAND 0x60315333u
#define RADAR_WATER 0x60b8b8b2u

int terrain_radar_render(unsigned *out, int width, int height,
                         const short *grid, int columns, int rows,
                         float center_x, float center_z,
                         float right_x, float right_z, float up_x, float up_z,
                         float half_span, short water_height) {
    int x, y;
    if (!out || !grid || width <= 0 || height <= 0 || columns <= 0 || rows <= 0 || half_span <= 0)
        return 0;
    for (y = 0; y < height; ++y) {
        float v = 1.0f - (2.0f * (y + 0.5f) / height);
        for (x = 0; x < width; ++x) {
            float u = 2.0f * (x + 0.5f) / width - 1.0f;
            unsigned color = 0;
            if (u*u + v*v <= 1.0f) {
                float wx = center_x + half_span * (u*right_x + v*up_x);
                float wz = center_z + half_span * (u*right_z + v*up_z);
                /* Match mapview's world_to_grid: truncation towards zero,
                 * including its double-width cell at the world origin. */
                int col = (int)(wx / 50.0f) + columns/2 - 1;
                int row = (int)(wz / 50.0f) + rows/2 - 1;
                /* The game's height lookup clamps at the grid edge. */
                if (col < 0) col = 0;
                if (col >= columns) col = columns - 1;
                if (row < 0) row = 0;
                if (row >= rows) row = rows - 1;
                if (grid[row * columns + col] > water_height)
                    color = RADAR_LAND;
                else
                    color = RADAR_WATER;
            }
            out[y * width + x] = color;
        }
    }
    return 1;
}
