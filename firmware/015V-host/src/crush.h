#ifndef ABYSS_CRUSH_H
#define ABYSS_CRUSH_H
#include <stddef.h>
/* Standalone fixed CRUSH at 48 kHz; not the NanoCore callback ABI. */
typedef struct { float hp, prev, deform, target, level, level_target; } Crush;
int crush_init(Crush *s, float deform, float level);
int crush_target(Crush *s, float deform, float level);
int crush_process(Crush *s, const float *in, float *out, size_t n);
#endif
