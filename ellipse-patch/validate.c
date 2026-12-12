#include "event_options.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    FILE *file;
    char line[4099], error[128];
    unsigned long line_number = 0, events = 0, extended = 0;
    int bad = 0;
    struct event_options options;
    if (argc != 2) { fprintf(stderr, "Usage: validate-events <level.dat>\n"); return 2; }
    file = fopen(argv[1], "rb");
    if (!file) { perror(argv[1]); return 2; }
    while (fgets(line, sizeof(line), file)) {
        ++line_number;
        if (!strchr(line, '\n') && !feof(file)) {
            fprintf(stderr, "%s:%lu: line too long\n", argv[1], line_number);
            bad = 1; break;
        }
        if (parse_event_options(line, &options, error, sizeof(error))) {
            fprintf(stderr, "%s:%lu: %s\n", argv[1], line_number, error);
            bad = 1;
        } else if (options.event != EVENT_OTHER) {
            ++events;
            if (options.movement != MOVEMENT_ORIGINAL) ++extended;
        }
    }
    if (ferror(file)) { perror(argv[1]); bad = 1; }
    fclose(file);
    printf("%s: %lu spawn events, %lu with movement options\n", argv[1], events, extended);
    return bad ? 1 : 0;
}
