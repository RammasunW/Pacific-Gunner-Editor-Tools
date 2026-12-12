#include <math.h>
#include <stdint.h>
#include "extended_storage.h"

struct extended_gun_storage *allocator_routes_storage(void);

/* The legacy aim angles already include the mount's heading. Remove that
   heading before applying its full local-to-world rotation. */
void apply_gun_mount_tilt(float direction[3], const float mount[16]) {
    if (fabsf(mount[4]) < 1e-6f && fabsf(mount[6]) < 1e-6f &&
        fabsf(mount[5] - 1.0f) < 1e-6f) return;

    float heading_x = mount[8];
    float heading_z = mount[10];
    float horizontal = sqrtf(heading_x * heading_x + heading_z * heading_z);
    if (horizontal < 1e-4f) {
        /* At a vertical pitch, use the mount's right axis for the heading. */
        heading_x = -mount[2];
        heading_z = mount[0];
        horizontal = sqrtf(heading_x * heading_x + heading_z * heading_z);
    }
    float up_length_sq = mount[4] * mount[4] + mount[5] * mount[5] + mount[6] * mount[6];
    if (!(horizontal >= 1e-4f && up_length_sq > 0.99f && up_length_sq < 1.01f)) return;
    heading_x /= horizontal;
    heading_z /= horizontal;
    float local_x = direction[0] * heading_z - direction[2] * heading_x;
    float local_y = direction[1];
    float local_z = direction[0] * heading_x + direction[2] * heading_z;
    for (unsigned i = 0; i < 3; ++i)
        direction[i] = local_x * mount[i] + local_y * mount[4 + i] + local_z * mount[8 + i];
}

static const float *selected_mount(void) {
    typedef int (__attribute__((thiscall)) *selection_fn)(void *);
    unsigned char *game = *(unsigned char **)(uintptr_t)0x699bc4;
    if (!game) return NULL;
    int selected = ((selection_fn)(uintptr_t)0x4018cf)(game);
    const unsigned char *station = gun_storage_station(allocator_routes_storage(), game, selected);
    return station && station[0x84] ? (const float *)(station + 0x28) : NULL;
}

float *gun_aim_direction(float *direction, float yaw, float elevation) {
    typedef float *(*direction_fn)(float *, float, float);
    float *result = ((direction_fn)(uintptr_t)0x403495)(direction, yaw, elevation);
    const float *mount = selected_mount();
    if (mount) apply_gun_mount_tilt(result, mount);
    return result;
}

float *__attribute__((thiscall)) gun_aim_up(float *vector, float x, float y, float z) {
    typedef float *(__attribute__((thiscall)) *vector_fn)(float *, float, float, float);
    float up[3] = {x, y, z};
    const float *mount = selected_mount();
    if (mount) apply_gun_mount_tilt(up, mount);
    return ((vector_fn)(uintptr_t)0x401901)(vector, up[0], up[1], up[2]);
}
