#include "page_input.h"
unsigned gun_page_input_update(struct gun_page_input *state,unsigned held,int active) {
    unsigned pressed = active && state->active ? held & ~state->held : 0;
    state->held = held;
    state->active = active;
    return pressed;
}
