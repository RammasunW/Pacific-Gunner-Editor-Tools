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
    int saw_move = 0, saw_rate = 0;
    double rate = 0;
    if (!cursor || !end || !setting) return -1;
    *end = cursor;
    while (1) {
        while (horizontal(*p)) ++p;
        if (!*p || *p == '\r' || *p == '\n' || *p == ';') break;
        if (starts(p, "move=")) {
            if (saw_move++ || !starts(p + 5, "turn") || !delimiter(p[9])) return -1;
            p += 9;
        } else if (starts(p, "turn_rate=")) {
            if (saw_rate++ || number(p + 10, &p, &rate)) return -1;
        } else {
            /* No extension: preserve the legacy parser's input unchanged. */
            if (!saw_move && !saw_rate) return 0;
            return -1;
        }
    }
    if (!saw_move && !saw_rate) return 0;
    if (!saw_move || !saw_rate) return -1;
    setting->kind = MOVEMENT_TURN;
    setting->turn_rate = rate;
    *end = p;
    return 1;
}
