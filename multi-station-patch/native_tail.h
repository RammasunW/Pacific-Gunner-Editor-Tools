#ifndef NATIVE_TAIL_H
#define NATIVE_TAIL_H

#include "movement_registry.h"

/* cursor points immediately after the last mandatory spawn argument. On a
 * valid extension, *end points past the optional arguments. On no extension or
 * error, it stays at cursor. Does not read beyond the current line or NUL.
 * Returns 1 for a valid extension, 0 for no extension, -1 for malformed input.
 */
int parse_native_tail(const char *cursor, const char **end,
                      struct movement_setting *setting);

#endif
