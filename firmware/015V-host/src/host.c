#include "host.h"
#include <stddef.h>
_Static_assert(offsetof(AbyssHost,marker)==4,"reset marker");
_Static_assert(sizeof(AbyssHost)<=12300,"state budget");
#define MAGIC 0x41425953u
static void copy_channel(const float *in,float *out,uint32_t n){if(out)for(uint32_t i=0;i<n;i++)out[i]=in?in[i]:0.f;}
/* Only stock RATE parameter is consumed. Fixed LEVEL 70. No UI changes. */
void abyss_host(void *state,const float *inL,const float *inR,float *outL,float *outR,uint32_t frames,const float *params,uint32_t input_mode,uint8_t *output_mode){
 AbyssHost *s=state; unsigned stereo=input_mode!=0;
 if(output_mode)*output_mode=(uint8_t)stereo;
 if(!frames||!outL)return;
 if(!s||s->sample_rate!=48000.f||frames!=64||!inL||(stereo&&(!inR||!outR))){copy_channel(inL,outL,frames);if(stereo)copy_channel(inR,outR,frames);return;}
 float p=params?params[0]:.7f; if(!(p>=0.f))p=0.f; if(p>1.f)p=1.f; p*=100.f;
 if(s->marker!=MAGIC){crush_init(&s->ch[0],p,70.f);crush_init(&s->ch[1],p,70.f);s->marker=MAGIC;}
 crush_target(&s->ch[0],p,70.f);crush_process(&s->ch[0],inL,outL,frames);
 if(stereo){crush_target(&s->ch[1],p,70.f);crush_process(&s->ch[1],inR,outR,frames);}
}
