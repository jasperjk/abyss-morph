#ifndef ABYSS_HOST_H
#define ABYSS_HOST_H
#include <stdint.h>
#include "crush.h"
/* Offline model of the dedicated MOD10 ABI from re-nanocore. */
typedef struct { float sample_rate; uint32_t marker; Crush ch[2]; } AbyssHost;
void abyss_host(void *state,const float *inL,const float *inR,float *outL,float *outR,uint32_t frames,const float *params,uint32_t input_mode,uint8_t *output_mode);
#endif
