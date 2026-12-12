#include "station_registry.h"
void stations_reset(struct station_registry *r) {
    int i; for (i = 0; i < STATION_MAX; ++i) r->owners[i] = 0;
}
int stations_attach(struct station_registry *r, void *owner, int primary, int extra) {
    if (!r || !owner || primary < 0 || primary >= STATION_MAX || extra < 0 || extra >= STATION_MAX || primary == extra) return -1;
    if ((r->owners[primary] && r->owners[primary] != owner) || r->owners[extra]) return -1;
    r->owners[primary] = owner; r->owners[extra] = owner; return 0;
}
int stations_contains(const struct station_registry *r, const void *owner, int slot) {
    return r && owner && slot >= 0 && slot < STATION_MAX && r->owners[slot] == owner;
}
void stations_forget(struct station_registry *r, const void *owner) {
    int i; if (!r || !owner) return;
    for (i = 0; i < STATION_MAX; ++i) if (r->owners[i] == owner) r->owners[i] = 0;
}

/* The original ship initialization applies this once to its single station. */
void station_init_yaw(void *game, int slot, float ship_yaw) {
    unsigned char *g = (unsigned char *)game;
    float *aim, *left, *right;
    if (!g || slot < 0 || slot >= STATION_MAX) return;
    aim = (float *)(g + 0x2c888 + slot * 0x11c);
    left = (float *)(g + 0x2c8e0 + slot * 0x11c);
    right = (float *)(g + 0x2c8e4 + slot * 0x11c);
    *aim -= ship_yaw;
    *left += *aim;
    *right += *aim;
}

void station_sync_health(void *game, int slot, float health) {
    unsigned char *g = (unsigned char *)game;
    if (!g || slot < 0 || slot >= STATION_MAX) return;
    *(float *)(g + 0x2c8f8 + slot * 0x11c) = health;
}

void station_apply_yaw(void *game, int slot, float delta) {
    unsigned char *g = (unsigned char *)game;
    if (!g || slot < 0 || slot >= STATION_MAX) return;
    *(float *)(g + 0x2c888 + slot * 0x11c) -= delta;
    *(float *)(g + 0x2c8e0 + slot * 0x11c) -= delta;
    *(float *)(g + 0x2c8e4 + slot * 0x11c) -= delta;
}

/* Matches the game's vector-by-matrix transform and 16-float matrix copy. */
void station_sync_transform(void *game, int slot, const float *matrix) {
    unsigned char *g = (unsigned char *)game;
    float *offset, *world, *destination;
    int i;
    if (!g || !matrix || slot < 0 || slot >= STATION_MAX) return;
    offset = (float *)(g + 0x2c890 + slot * 0x11c);
    world = (float *)(g + 0x2c878 + slot * 0x11c);
    for (i = 0; i < 3; ++i)
        world[i] = offset[0] * matrix[i] + offset[1] * matrix[4+i] +
                   offset[2] * matrix[8+i] + matrix[12+i];
    destination = (float *)(g + 0x2c8a0 + slot * 0x11c);
    for (i = 0; i < 16; ++i) destination[i] = matrix[i];
}

/* positions are already rotated into the game's radar frame. Work in the
 * game's 800x600 reference pixels, then return normalized draw coordinates. */
static float radar_sqrt(float value) {
    float result;
    __asm__ volatile("flds %1; fsqrt; fstps %0" : "=m" (result) : "m" (value) : "st");
    return result;
}
void station_spread_radar(const struct station_registry *r, int slot, int selected, float *x, float *y, const float *positions) {
    const float min_spacing = 11.0f, zoom = 3.5f;
    float px[STATION_MAX], py[STATION_MAX], ref_x = 0, ref_z = 0;
    float anchor_x, anchor_y, min_x, max_x, min_y, max_y, shift_x = 0, shift_y = 0;
    int ids[STATION_MAX], count = 0, chosen = -1, target = -1, i, j, pass;
    void *owner;
    if (!r || !x || !y || !positions || slot < 0 || slot >= STATION_MAX) return;
    owner = r->owners[slot];
    if (!owner) return;
    for (i = 0; i < STATION_MAX; ++i) if (r->owners[i] == owner) {
        ids[count] = i;
        if (i == slot) target = count;
        if (i == selected) chosen = count;
        ref_x += positions[i * 3];
        ref_z += positions[i * 3 + 2];
        ++count;
    }
    if (count < 2 || target < 0) return;
    if (chosen >= 0) {
        ref_x = positions[selected * 3]; ref_z = positions[selected * 3 + 2];
    } else {
        ref_x /= count; ref_z /= count;
    }
    anchor_x = ref_x * 0.00002875f + 0.9f;
    anchor_y = ref_z * -0.0000375f + 0.135f;
    if (chosen >= 0) { anchor_x = 0.9f; anchor_y = 0.135f; }
    if (anchor_x > 0.9925f) anchor_x = 0.9925f;
    if (anchor_y < 0.0075f) anchor_y = 0.0075f;
    for (i = 0; i < count; ++i) {
        px[i] = (positions[ids[i] * 3] - ref_x) * 0.00002875f * 800.0f * zoom;
        py[i] = (positions[ids[i] * 3 + 2] - ref_z) * -0.0000375f * 600.0f * zoom;
    }
    /* Separate overlapping labels while keeping the selected station fixed. */
    for (pass = 0; pass < 24; ++pass) for (i = 0; i < count; ++i) for (j = i + 1; j < count; ++j) {
        float dx = px[j] - px[i], dy = py[j] - py[i], d2 = dx*dx + dy*dy, d, shift;
        if (d2 >= min_spacing * min_spacing) continue;
        if (d2 < 0.000001f) { dx = 1.0f; dy = 0; d2 = 1.0f; }
        d = radar_sqrt(d2);
        shift = (min_spacing - d) / d;
        if (i != chosen && j != chosen) shift *= 0.5f;
        if (i != chosen) { px[i] -= dx * shift; py[i] -= dy * shift; }
        if (j != chosen) { px[j] += dx * shift; py[j] += dy * shift; }
    }
    /* Shift unselected groups together near screen edges; selected stays fixed. */
    if (chosen < 0) {
        min_x = max_x = anchor_x * 800 + px[0];
        min_y = max_y = anchor_y * 600 + py[0];
        for (i = 1; i < count; ++i) {
            float a = anchor_x * 800 + px[i], b = anchor_y * 600 + py[i];
            if (a < min_x) min_x = a;
            if (a > max_x) max_x = a;
            if (b < min_y) min_y = b;
            if (b > max_y) max_y = b;
        }
        if (min_x < .8075f*800) shift_x = .8075f*800 - min_x;
        if (max_x + shift_x > .9925f*800) shift_x += .9925f*800 - (max_x + shift_x);
        if (min_y < .0075f*600) shift_y = .0075f*600 - min_y;
        if (max_y + shift_y > .2625f*600) shift_y += .2625f*600 - (max_y + shift_y);
    }
    *x = anchor_x + (px[target] + shift_x) / 800.0f;
    *y = anchor_y + (py[target] + shift_y) / 600.0f;
}
