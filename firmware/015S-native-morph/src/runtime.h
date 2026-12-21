#ifndef ABYSS_RUNTIME_H
#define ABYSS_RUNTIME_H
#include "bridge.h"
/* Proposed portable stereo contract, not a verified vendor ABI. Call control
   between blocks on the audio thread; no concurrent access. */
#define ABYSS_CHANNELS 2u
#define ABYSS_INTERLEAVED (ABYSS_FRAMES*ABYSS_CHANNELS)
typedef struct { AbyssBridge channel[2]; } AbyssRuntime;
int abyss_runtime_init(AbyssRuntime *s, float deform, float level, int enabled);
int abyss_runtime_control(AbyssRuntime *s, float deform, float level, int enabled);
/* 64 stereo frames of normalized float PCM, interleaved L,R. Exact same-buffer
   operation supported; partially overlapping buffers are not supported. */
int abyss_runtime_block(AbyssRuntime *s, const float *in, float *out);
#endif
