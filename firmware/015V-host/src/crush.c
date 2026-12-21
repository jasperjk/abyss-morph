#include "crush.h"
static float clamp(float x,float lo,float hi){return x<lo?lo:x>hi?hi:x;}
static float shape(float x,float a){
    float q=a*a, g=3+24*a, z=g*x;
    float soft=(z/(1+__builtin_fabsf(z)))*(1+g)/g;
    float edge=clamp((3+32*a)*x,-1,1);
    return soft+(.85f*q)*(edge-soft);
}
int crush_init(Crush *s,float d,float l){
    if(!s||!__builtin_isfinite(d)||!__builtin_isfinite(l))return 0;
    s->hp=s->prev=0;
    s->deform=s->target=clamp(d,0,100)*.01f;
    s->level=s->level_target=clamp(l,0,100)*.01f;
    return 1;
}
int crush_target(Crush *s,float d,float l){
    if(!s||!__builtin_isfinite(d)||!__builtin_isfinite(l))return 0;
    s->target=clamp(d,0,100)*.01f; s->level_target=clamp(l,0,100)*.01f;return 1;
}
int crush_process(Crush *s,const float *in,float *out,size_t n){
    if(!s||(!in&&n)||(!out&&n))return 0;
    for(size_t j=0;j<n;j++){
        s->deform+=(s->target-s->deform)*.000595061f;
        s->level+=(s->level_target-s->level)*.00260078f;
        float a=s->deform,x=__builtin_isfinite(in[j])?clamp(in[j],-1,1):0;
        s->hp+=.12f*(x-s->hp);
        float shaped=clamp(x+1.8f*a*a*(x-s->hp),-1,1),sum=0;
#ifdef ABYSS_EXACT_REPEAT
        /* Identical endpoints give four equal interpolants. Keep the
           original left-to-right additions, including the initial +0. */
        float delta=shaped-s->prev;
        for(unsigned k=delta==0.f ? 4 : 1;k<=4;k++){
            sum+=shape(s->prev+delta*(.25f*k),a);
        }
        if(delta==0.f){
            float first=sum;
            sum+=first; sum+=first; sum+=first;
        }
#else
        for(unsigned k=1;k<=4;k++){
            float v=s->prev+(shaped-s->prev)*(.25f*k);sum+=shape(v,a);
        }
#endif
        s->prev=shaped;
        float mix=.55f+.4f*a;
        out[j]=.85f*s->level*((1-mix)*x+mix*.25f*sum);
    }
    return 1;
}
