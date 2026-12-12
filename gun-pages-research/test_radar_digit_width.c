#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
uint32_t test_radar_digit_width(int);
int main(void) {
    int i;
    for(i=0;i<20;i++) if(test_radar_digit_width(i)!=(i<10?0x3c9930beu:0x3c5c981cu)) {
        fputs("Radar digit width hook failed\n",stderr); return 1;
    }
    puts("Radar digit width keeps original singles and narrows double-digit labels"); return 0;
}
