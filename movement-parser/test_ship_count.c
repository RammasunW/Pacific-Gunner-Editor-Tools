#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int __attribute__((thiscall)) ship_count_scan(void *manager) __asm__("ship_count_scan");

struct entity { unsigned char prefix[0x280]; uint16_t type, state; };
struct manager { unsigned char prefix[4]; struct entity *slots[300]; int capacity; };

int main(void) {
    struct manager manager;
    struct entity first, second, dying, plane, structure;
    memset(&manager, 0, sizeof(manager));
    memset(&first, 0, sizeof(first)); memset(&second, 0, sizeof(second));
    memset(&dying, 0, sizeof(dying)); memset(&plane, 0, sizeof(plane));
    memset(&structure, 0, sizeof(structure));
    assert((unsigned char *)&manager.capacity - (unsigned char *)&manager == 0x4b4);
    first.type = second.type = dying.type = 0x0e;
    first.state = second.state = 1; dying.state = 2;
    plane.type = 0x0d; plane.state = 1;
    structure.type = 0x0f; structure.state = 1;
    manager.capacity = 7;
    manager.slots[0] = &first; manager.slots[2] = &second;
    manager.slots[3] = &dying; manager.slots[4] = &plane; manager.slots[6] = &structure;
    assert(ship_count_scan(&manager) == 2);
    second.state = 2;
    assert(ship_count_scan(&manager) == 1);
    first.state = 3;
    assert(ship_count_scan(&manager) == 0);
    puts("Ship-count assembly test passed.");
    return 0;
}
