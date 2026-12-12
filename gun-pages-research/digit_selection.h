#ifndef GUN_DIGIT_SELECTION_H
#define GUN_DIGIT_SELECTION_H
#include "extended_storage.h"

/* The native input array has one state per visible digit, and state 2 means
 * pressed. Returns a logical gun id, or -1 when no available gun is pressed. */
int gun_digit_selection(struct extended_gun_storage *,void *player,unsigned page,const unsigned char states[10]);
#endif
