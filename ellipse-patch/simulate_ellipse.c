#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void native_reset(void);
const char *native_record(const char *, uintptr_t, uintptr_t);
int native_bind(void *, uintptr_t, uintptr_t);
void native_ellipse_step(void *);

static double wrap(double a) {
    const double pi = 3.14159265358979323846;
    while (a > pi) a -= 2*pi;
    while (a < -pi) a += 2*pi;
    return a;
}

int main(int argc, char **argv) {
    union { double alignment; unsigned char bytes[0x300]; } object;
    double rx = 900, rz = argc > 1 ? atof(argv[1]) : 450;
    double x = rx, z = 0, heading = 3.14159265358979323846;
    double previous = 0, swept = 0, errors = 0, max_error = 0;
    double minx = x, maxx = x, minz = z, maxz = z;
    int i, samples = 0;
    char tail[256];
    const double pi = 3.14159265358979323846, dt = 1.0/60;
    snprintf(tail,sizeof(tail)," move=ellipse center_x=0 center_z=0 radius_x=900 radius_z=%.0f direction=positive\n",rz);
    memset(&object,0,sizeof(object));
    native_reset();
    if (native_record(tail,0x1000,0x1000) == tail || native_bind(object.bytes,0x1000,0x1000)) return 1;
    for (i=0; i<60*600 && swept<4*pi; ++i) {
        double target, error, phase, normalized;
        *(float *)(object.bytes+0xf4)=(float)x;
        *(float *)(object.bytes+0xfc)=(float)z;
        native_ellipse_step(object.bytes);
        target=*(float *)(object.bytes+0x278);
        error=wrap(target-heading);
        if (error>0.25) error=0.25;
        if (error< -0.25) error= -0.25;
        /* Game applies half the radian error as degrees per 60 Hz update. */
        heading=wrap(heading+error*0.5*pi/180);
        x-=sin(heading)*22.5*dt;
        z-=cos(heading)*22.5*dt;
        phase=atan2(z/rz,x/rx);
        swept+=wrap(phase-previous);
        previous=phase;
        if (swept>2*pi) {
            normalized=sqrt((x/rx)*(x/rx)+(z/rz)*(z/rz));
            error=fabs(normalized-1);
            errors+=error; if (error>max_error) max_error=error;
            ++samples;
            if(x<minx)minx=x;
            if(x>maxx)maxx=x;
            if(z<minz)minz=z;
            if(z>maxz)maxz=z;
        }
    }
    if (!samples) { puts("Did not complete a circuit in the simulation."); return 1; }
    printf("Simulated %.1f seconds, %.2f circuits; second circuit X %.1f..%.1f Z %.1f..%.1f; mean/max normalized error %.3f/%.3f\n",
           i*dt,swept/(2*pi),minx,maxx,minz,maxz,errors/samples,max_error);
    return 0;
}
