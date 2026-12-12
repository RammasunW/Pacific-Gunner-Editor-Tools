#include "native_tail.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void check(const char *input, int expected, double expected_rate) {
    const char *end = NULL;
    struct movement_setting s = { MOVEMENT_ORIGINAL, 0 };
    int result = parse_native_tail(input, &end, &s);
    assert(result == expected);
    if (expected == 1) {
        assert(s.kind == MOVEMENT_TURN && s.turn_rate == expected_rate);
        assert(*end == '\r' || *end == '\n' || *end == '\0' || *end == ';');
    } else assert(end == input && s.kind == MOVEMENT_ORIGINAL);
}

int main(void) {
    check("\r\nevent_add_entity: 0 x y z", 0, 0);
    check(" \tmove=turn turn_rate=2.5\r\nevent_end:", 1, 2.5);
    check(" turn_rate=-3 move=turn ; test", 1, -3);
    check(" move=turn turn_rate=+0.5", 1, 0.5);
    check(" move=turn", -1, 0);
    check(" move=turn turn_rate=nan", -1, 0);
    check(" move=turn turn_rate=2e9", -1, 0);
    check(" move=turn turn_rate=10001", -1, 0);
    check(" move=turn turn_rate=1 extra=x", -1, 0);
    check(" move=turn turn_rate=1 turn_rate=2", -1, 0);
    check(" arbitrary_token", 0, 0);
    puts("Native tail parser tests passed.");
    return 0;
}
