#include "bridge.h"
/* 014Y triangular shaper, without its shared delay branch. Bounded input. */
static float fold_shape(float x,float a){
    float t=((1.f+11.f*a*a)*x+1.f)*.25f;
    int q=(int)t; if(t<(float)q) --q;
    return 1.f-__builtin_fabsf(4.f*(t-(float)q)-2.f);
}
static float approach(float x,float target){
    const float step=1.f/240.f;
    if(x<target){x+=step;if(target-x<1e-5f)x=target;}
    else if(x>target){x-=step;if(x-target<1e-5f)x=target;}
    return x;
}
void abyss_bridge_mode(AbyssBridge *s,unsigned mode){if(s)s->mode_target=mode?1.f:0.f;}
int abyss_bridge_init(AbyssBridge *s, float deform, float level, int enabled) {
    if (!s || !crush_init(&s->dsp,deform,level)) return 0;
    s->wet=s->wet_target=enabled?1.f:0.f;
    s->fold_prev=s->mode_mix=s->mode_target=0.f;
    return 1;
}
int abyss_bridge_control(AbyssBridge *s, float deform, float level, int enabled) {
    if (!s || !crush_target(&s->dsp,deform,level)) return 0;
    s->wet_target=enabled?1.f:0.f;
    return 1;
}
int abyss_bridge_strided(AbyssBridge *s, const float *in, float *out, size_t stride) {
    if (!s || !in || !out || (stride != 1 && stride != 2)) return 0;
    for (size_t i=0;i<ABYSS_FRAMES;i++) {
        float dry=in[i*stride];
        if (!__builtin_isfinite(dry)) dry=0.f;
        if (dry>1.f) dry=1.f;
        if (dry< -1.f) dry=-1.f;
        float wet;
        crush_process(&s->dsp,&dry,&wet,1);
        float a=s->dsp.deform,sum=0.f;
        for(unsigned k=1;k<=4;k++)sum+=fold_shape(s->fold_prev+(dry-s->fold_prev)*(.25f*k),a);
        s->fold_prev=dry;
        float mix=.35f+.60f*a;
        float fold=.85f*s->dsp.level*((1.f-mix)*dry+mix*.25f*sum);
        s->mode_mix=approach(s->mode_mix,s->mode_target);
        wet=s->mode_mix==0.f?wet:s->mode_mix==1.f?fold:wet+s->mode_mix*(fold-wet);
        s->wet=approach(s->wet,s->wet_target);
        out[i*stride]=s->wet==0.f?dry:s->wet==1.f?wet:dry+s->wet*(wet-dry);
    }
    return 1;
}

int abyss_bridge_block(AbyssBridge *s, const float in[ABYSS_FRAMES], float out[ABYSS_FRAMES]) {
    return abyss_bridge_strided(s,in,out,1);
}
