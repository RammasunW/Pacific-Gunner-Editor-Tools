#include <stdio.h>
#include <stdlib.h>
extern float gun_radar_positions[60];
float *test_radar_vector_edx(int),*test_radar_vector_ecx(int);
float test_radar_vector_x(int),test_radar_vector_z(int);
static void check(int ok) { if(!ok) { fputs("All-gun radar route failed\n",stderr); exit(1); } }
int main(void) {
    int i;
    for(i=0;i<20;i++) {
        gun_radar_positions[i*3]=(float)(i+1);
        gun_radar_positions[i*3+2]=(float)(i+100);
        check(test_radar_vector_edx(i)==gun_radar_positions+i*3);
        check(test_radar_vector_ecx(i)==gun_radar_positions+i*3);
        check(test_radar_vector_x(i)==(float)(i+1));
        check(test_radar_vector_z(i)==(float)(i+100));
    }
    puts("Radar buffer address and x87 reads passed for all 20 positions"); return 0;
}
