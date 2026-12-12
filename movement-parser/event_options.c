#include "event_options.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE_LENGTH 4096
#define MAX_TOKENS 32

static int fail(char *error, size_t size, const char *message) {
    if (error && size) snprintf(error, size, "%s", message);
    return -1;
}

static int copy_token(char *destination, size_t size, const char *source) {
    size_t length = strlen(source);
    if (length >= size) return -1;
    memcpy(destination, source, length + 1);
    return 0;
}

int parse_event_options(const char *line, struct event_options *out,
                        char *error, size_t error_size) {
    char buffer[MAX_LINE_LENGTH + 1], *tokens[MAX_TOKENS], *p;
    size_t length, count = 0, required, i;
    int seen_move = 0, seen_rate = 0;
    if (!line || !out) return fail(error, error_size, "missing input");
    memset(out, 0, sizeof(*out));
    if (error && error_size) *error = '\0';
    length = strcspn(line, "\r\n");
    if (length > MAX_LINE_LENGTH) return fail(error, error_size, "line exceeds 4096 bytes");
    memcpy(buffer, line, length);
    buffer[length] = '\0';
    p = buffer;
    while (*p) {
        while (*p && isspace((unsigned char)*p)) ++p;
        if (!*p || *p == ';') break;
        if (count == MAX_TOKENS) return fail(error, error_size, "too many tokens");
        tokens[count++] = p;
        while (*p && !isspace((unsigned char)*p)) ++p;
        if (*p) *p++ = '\0';
    }
    if (!count) return 0;
    if (!strcmp(tokens[0], "event_add_entity:")) {
        out->event = EVENT_ENTITY;
        required = 5; /* command, time, faction, definition, placement */
    } else if (!strcmp(tokens[0], "event_add_entity_gun:")) {
        out->event = EVENT_ENTITY_GUN;
        required = 7; /* plus gun and player-controlled flag */
    } else return 0;
    if (count < required) return fail(error, error_size, "missing required event arguments");
    if (copy_token(out->faction, sizeof(out->faction), tokens[2]) ||
        copy_token(out->entity_name, sizeof(out->entity_name), tokens[3]) ||
        copy_token(out->placement_name, sizeof(out->placement_name), tokens[4]) ||
        (out->event == EVENT_ENTITY_GUN && copy_token(out->gun_name, sizeof(out->gun_name), tokens[5])))
        return fail(error, error_size, "event identifier exceeds 127 bytes");
    for (i = required; i < count; ++i) {
        if (!strncmp(tokens[i], "move=", 5)) {
            if (seen_move++) return fail(error, error_size, "duplicate move option");
            if (strcmp(tokens[i] + 5, "turn")) return fail(error, error_size, "unsupported movement type");
            out->movement = MOVEMENT_TURN;
        } else if (!strncmp(tokens[i], "turn_rate=", 10)) {
            char *end;
            if (seen_rate++) return fail(error, error_size, "duplicate turn_rate option");
            errno = 0;
            out->turn_rate_degrees_per_second = strtod(tokens[i] + 10, &end);
            if (end == tokens[i] + 10 || *end || errno == ERANGE ||
                !isfinite(out->turn_rate_degrees_per_second))
                return fail(error, error_size, "invalid turn_rate");
        } else return fail(error, error_size, "unknown optional argument");
    }
    if (seen_rate && !seen_move) return fail(error, error_size, "turn_rate requires move=turn");
    if (seen_move && !seen_rate) return fail(error, error_size, "move=turn requires turn_rate");
    return 0;
}
