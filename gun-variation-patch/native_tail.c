#include "native_tail.h"

static int horizontal(char c) { return c == ' ' || c == '\t'; }
static int delimiter(char c) { return !c || c == '\r' || c == '\n' || horizontal(c) || c == ';'; }

static int starts(const char *p, const char *prefix) {
    while (*prefix) if (*p++ != *prefix++) return 0;
    return 1;
}

static int number(const char *p, const char **end, double *value) {
    double n = 0, scale = 1;
    int negative = 0, digits = 0;
    if (*p == '+' || *p == '-') { negative = *p == '-'; ++p; }
    while (*p >= '0' && *p <= '9') {
        n = n * 10 + (*p++ - '0');
        if (n > 10000) return -1;
        ++digits;
    }
    if (*p == '.') {
        ++p;
        while (*p >= '0' && *p <= '9') {
            scale *= 0.1;
            n += (*p++ - '0') * scale;
            ++digits;
        }
    }
    if (!digits || n > 10000 || !delimiter(*p)) return -1;
    *value = negative ? -n : n;
    *end = p;
    return 0;
}

int parse_native_tail(const char *cursor, const char **end,
                      struct movement_setting *setting) {
    const char *p = cursor;
    unsigned seen = 0;
    struct movement_setting parsed = { 0 };
    if (!cursor || !end || !setting) return -1;
    *end = cursor;
    while (1) {
        while (horizontal(*p)) ++p;
        if (!*p || *p == '\r' || *p == '\n' || *p == ';') break;
        if (starts(p, "move=")) {
            if (seen & 1) return -1;
            seen |= 1;
            if (starts(p + 5, "turn") && delimiter(p[9])) { parsed.kind = MOVEMENT_TURN; p += 9; }
            else if (starts(p + 5, "ellipse") && delimiter(p[12])) { parsed.kind = MOVEMENT_ELLIPSE; p += 12; }
            else return -1;
        } else if (starts(p, "turn_rate=")) {
            if ((seen & 2) || number(p + 10, &p, &parsed.turn_rate)) return -1;
            seen |= 2;
        } else if (starts(p, "center_x=")) {
            if ((seen & 4) || number(p + 9, &p, &parsed.center_x)) return -1;
            seen |= 4;
        } else if (starts(p, "center_z=")) {
            if ((seen & 8) || number(p + 9, &p, &parsed.center_z)) return -1;
            seen |= 8;
        } else if (starts(p, "radius_x=")) {
            if ((seen & 16) || number(p + 9, &p, &parsed.radius_x)) return -1;
            seen |= 16;
        } else if (starts(p, "radius_z=")) {
            if ((seen & 32) || number(p + 9, &p, &parsed.radius_z)) return -1;
            seen |= 32;
        } else if (starts(p, "direction=")) {
            if (seen & 64) return -1;
            seen |= 64;
            p += 10;
            if (starts(p, "positive") && delimiter(p[8])) { parsed.direction = 1; p += 8; }
            else if (starts(p, "negative") && delimiter(p[8])) { parsed.direction = -1; p += 8; }
            else return -1;
        } else if (starts(p, "rotation=")) {
            if ((seen & 128) || number(p + 9, &p, &parsed.rotation)) return -1;
            seen |= 128;
        } else {
            /* No extension: preserve the legacy parser's input unchanged. */
            if (!seen) return 0;
            return -1;
        }
    }
    if (!seen) return 0;
    if (parsed.kind == MOVEMENT_TURN && seen != 3) return -1;
    if (parsed.kind == MOVEMENT_ELLIPSE &&
        ((seen != 125 && seen != 253) || parsed.radius_x < 100 || parsed.radius_z < 100)) return -1;
    if (parsed.kind != MOVEMENT_TURN && parsed.kind != MOVEMENT_ELLIPSE) return -1;
    *setting = parsed;
    *end = p;
    return 1;
}
