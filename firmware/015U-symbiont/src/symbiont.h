#ifndef ABYSS_SYMBIONT_H
#define ABYSS_SYMBIONT_H
#include "bridge.h"
#include <stdint.h>
/* ABYSS-owned interface, NOT the vendor ABI. All calls on one audio thread,
 * or initialization before it starts. Caller owns state and buffers. */
typedef struct { AbyssBridge ch[2]; uint32_t channels; } Symbiont;
typedef struct { float deform, level; unsigned fold, enabled; } SymbiontControl;
/* Normalized controls 0..1; reject invalid controls, never partially apply. */
int symbiont_init(Symbiont *s, unsigned rate, unsigned channels);
int symbiont_set(Symbiont *s, SymbiontControl p);
/* Exactly 64 frames, normalized float PCM, mono or interleaved stereo.
 * Exact in-place or disjoint buffers only. On error output is untouched;
 * caller must implement its own fallback. */
int symbiont_process(Symbiont *s, const float *in, float *out, unsigned frames);
#endif
