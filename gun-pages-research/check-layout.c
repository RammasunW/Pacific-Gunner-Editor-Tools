#include <stdio.h>
#include "gun-pages-research/extended_storage.h"
int main(void){printf("station=%u weapon=%u\n",(unsigned)sizeof(union station_slot),(unsigned)sizeof(union weapon_slot));return 0;}
