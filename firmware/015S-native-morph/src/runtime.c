#include "runtime.h"
int abyss_runtime_init(AbyssRuntime *s,float d,float l,int e){
    if(!s || !__builtin_isfinite(d) || !__builtin_isfinite(l)) return 0;
    return abyss_bridge_init(&s->channel[0],d,l,e) && abyss_bridge_init(&s->channel[1],d,l,e);
}
int abyss_runtime_control(AbyssRuntime *s,float d,float l,int e){
    if(!s || !__builtin_isfinite(d) || !__builtin_isfinite(l)) return 0;
    return abyss_bridge_control(&s->channel[0],d,l,e) && abyss_bridge_control(&s->channel[1],d,l,e);
}
int abyss_runtime_block(AbyssRuntime *s,const float *in,float *out){
    if(!s || !in || !out) return 0;
    /* Process each channel directly; exact in-place is safe. */
    return abyss_bridge_strided(&s->channel[0],in,out,2) &&
           abyss_bridge_strided(&s->channel[1],in+1,out+1,2);
}
