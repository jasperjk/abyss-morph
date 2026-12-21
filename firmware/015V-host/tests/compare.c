/* Compile this translation unit alongside the default src/crush.c. */
#include "crush.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define ABYSS_EXACT_REPEAT
#define crush_init repeat_init
#define crush_target repeat_target
#define crush_process repeat_process
#include "../src/crush.c"
#undef crush_init
#undef crush_target
#undef crush_process

int main(void) {
    Crush baseline = {0}, repeat = {0};
    float input[64], left[64], right[64];
    uint32_t seed = 7;
    assert(crush_init(&baseline, 0, 70) && repeat_init(&repeat, 0, 70));
    for (unsigned block = 0; block < 10000; ++block) {
        float deform = (float)((block / 13) % 101);
        assert(crush_target(&baseline, deform, 70) && repeat_target(&repeat, deform, 70));
        for (unsigned i = 0; i < 64; ++i) {
            seed = 1664525u * seed + 1013904223u;
            switch ((block / 100) % 5) {
            case 0: input[i] = 0.f; break;
            case 1: input[i] = 1.f; break;
            case 2: input[i] = -1.f; break;
            case 3: input[i] = i % 2 ? 1.f : -1.f; break;
            default: input[i] = (float)(seed >> 8) / 8388608.f - 1.f;
            }
        }
        assert(crush_process(&baseline, input, left, 64));
        assert(repeat_process(&repeat, input, right, 64));
        assert(!memcmp(left, right, sizeof left));
        assert(!memcmp(&baseline, &repeat, sizeof baseline));
    }
    puts("PASS default and exact-repeat CRUSH audio and state match over 10000 blocks");
}
