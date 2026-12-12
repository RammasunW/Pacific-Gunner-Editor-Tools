#ifndef GUN_ENGINE_LIFECYCLE_H
#define GUN_ENGINE_LIFECYCLE_H
#include "extended_storage.h"

/* Addresses are specific to the audited 32-bit executable.  Calling these
 * outside that process (or without mapped test stubs) is invalid. */
struct gun_lifecycle gun_engine_lifecycle(void);

#endif
