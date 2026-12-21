#ifndef ABYSS_BRIDGE_H
#define ABYSS_BRIDGE_H
#include "crush.h"
/* Experimental adapter, NOT a NanoCore ABI. One instance per mono stream.
   Caller owns state, buffers and control scheduling. 48 kHz, 64 samples. */
#define ABYSS_FRAMES 64u
typedef struct { Crush dsp; float wet, wet_target, fold_prev, mode_mix, mode_target; } AbyssBridge;
int abyss_bridge_init(AbyssBridge *s, float deform, float level, int enabled);
int abyss_bridge_control(AbyssBridge *s, float deform, float level, int enabled);
void abyss_bridge_mode(AbyssBridge *s, unsigned mode);
int abyss_bridge_block(AbyssBridge *s, const float in[ABYSS_FRAMES], float out[ABYSS_FRAMES]);
/* Exactly 64 samples at stride 1 or 2; caller provides valid buffers. */
int abyss_bridge_strided(AbyssBridge *s, const float *in, float *out, size_t stride);
#endif
