#include "host.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifdef NDEBUG
#error Assertions required
#endif

int main(void) {
    AbyssHost separate = {.sample_rate=48000}, shared = separate;
    uint32_t rng = 15022;
    float peak = 0;
    for (unsigned j=0; j<1000000; ++j) {
        float l[64],r[64],x[64],y[64],a[64],b[64];
        uint8_t m=255,n=255;
        unsigned stereo = (j%31)!=0;
        float param = j%997==0 ? NAN : (float)(j%2);
        if (j%100000==0) separate.marker = shared.marker = 0;
        for (unsigned i=0; i<64; ++i) {
            rng = rng*1664525u + 1013904223u;
            l[i] = (float)(rng>>16)/16384.f-2.f;
            r[i] = (float)(rng&65535)/16384.f-2.f;
        }
        if (j%173==0) { l[0]=INFINITY; r[63]=NAN; }
        memcpy(x,l,sizeof x);
        memcpy(y,r,sizeof y);
        abyss_host(&separate,l,r,a,stereo?b:NULL,64,&param,stereo,&m);
        abyss_host(&shared,x,y,x,stereo?y:NULL,64,&param,stereo,&n);
        assert(m==stereo && n==stereo && !memcmp(&shared,&separate,sizeof shared));
        assert(!memcmp(x,a,sizeof x) && !memcmp(y,stereo?b:r,sizeof y));
        for (unsigned i=0;i<64;++i) {
            assert(isfinite(a[i]) && (!stereo || isfinite(b[i])));
            if (fabsf(a[i])>peak) peak=fabsf(a[i]);
            if (stereo && fabsf(b[i])>peak) peak=fabsf(b[i]);
        }
    }
    printf("PASS HOST 1000000 paired blocks, 64000000 frames per path, max_abs=%.9g\n",peak);
}
