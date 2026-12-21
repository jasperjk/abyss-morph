#include "hal.h"
_Static_assert(sizeof(uint32_t)==4 && ATOMIC_INT_LOCK_FREE==2,"32-bit lock-free atomics required");
uint32_t abyss_pack(AbyssParams p){return (uint32_t)p.deform|((uint32_t)p.level<<8)|((uint32_t)p.enabled<<16)|((uint32_t)p.mode<<17);}
int abyss_unpack(uint32_t v,AbyssParams*p){
 if(!p || (v&0xfffc0000u) || (v&255u)>100 || ((v>>8)&255u)>100) return 0;
 p->deform=v&255u;p->level=(v>>8)&255u;p->enabled=(v>>16)&1u;p->mode=(v>>17)&1u;return 1;
}
static uint32_t crc(const uint8_t*p,size_t n){uint32_t c=~0u;while(n--){c^=*p++;for(int i=0;i<8;i++) c=(c>>1)^(0xedb88320u & (0u-(c&1u)));}return ~c;}
void abyss_preset_encode(AbyssParams p,uint8_t*out){
 out[0]='A';out[1]='B';out[2]='Y';out[3]=2;out[4]=p.deform;out[5]=p.level;out[6]=p.enabled;out[7]=p.mode;
 uint32_t c=crc(out,8);for(int i=0;i<4;i++)out[8+i]=(uint8_t)(c>>(8*i));
}
int abyss_preset_decode(const uint8_t*in,AbyssParams*p){
 if(!in||!p||in[0]!='A'||in[1]!='B'||in[2]!='Y'||(in[3]!=1&&in[3]!=2)||(in[3]==1?in[7]!=0:in[7]>1)||in[6]>1) return 0;
 uint32_t c=0;for(int i=0;i<4;i++)c|=(uint32_t)in[8+i]<<(8*i);
 return c==crc(in,8)&&abyss_unpack((uint32_t)in[4]|((uint32_t)in[5]<<8)|((uint32_t)in[6]<<16)|((uint32_t)in[7]<<17),p);
}
void abyss_ui_init(AbyssUI*u,AbyssMailbox*m,const AbyssStorage*s){
 uint8_t b[ABYSS_PRESET_BYTES];AbyssParams p={70,30,0,0};
 if(s&&s->load&&s->load(s->ctx,b,sizeof b)) (void)abyss_preset_decode(b,&p);
 /* Always start bypassed, even if the stored record was enabled. */
 p.enabled=0;u->params=u->saved=p;u->page=ABYSS_HOME;u->selected=u->dirty=u->save_error=0;atomic_init(&m->word,abyss_pack(p));
}
int abyss_audio_init(AbyssAudio*a,const AbyssMailbox*m){AbyssParams p;uint32_t w=atomic_load_explicit(&m->word,memory_order_acquire);if(!abyss_unpack(w,&p))return 0;a->applied=w;if(!abyss_runtime_init(&a->runtime,p.deform,p.level,p.enabled))return 0;for(unsigned i=0;i<2;i++){abyss_bridge_mode(&a->runtime.channel[i],p.mode);a->runtime.channel[i].mode_mix=(float)p.mode;}return 1;}
int abyss_audio_block(AbyssAudio*a,const AbyssMailbox*m,const float*in,float*out){
 uint32_t w=atomic_load_explicit(&m->word,memory_order_acquire);
 if(w!=a->applied){AbyssParams p;if(!abyss_unpack(w,&p)||!abyss_runtime_control(&a->runtime,p.deform,p.level,p.enabled))return 0;for(unsigned i=0;i<2;i++)abyss_bridge_mode(&a->runtime.channel[i],p.mode);a->applied=w;}
 return abyss_runtime_block(&a->runtime,in,out);
}
static uint8_t adjust(uint8_t v,int delta){if(delta>100)delta=100;if(delta< -100)delta=-100;int n=v+delta;return n<0?0:n>100?100:(uint8_t)n;}
void abyss_ui_event(AbyssUI*u,AbyssMailbox*m,const AbyssStorage*s,AbyssEvent e,int d){
 switch(e){
 case ABYSS_LEFT_TURN: if(u->page==ABYSS_EDIT&&d)u->selected^=(uint8_t)((unsigned)d&1u);else if(u->page==ABYSS_FOCUS&&d)u->params.mode^=(uint8_t)((unsigned)d&1u);break;
 case ABYSS_RIGHT_TURN: if(u->page==ABYSS_EDIT&&u->selected)u->params.level=adjust(u->params.level,d);else u->params.deform=adjust(u->params.deform,d);break;
 case ABYSS_LEFT_PRESS: u->page=u->page==ABYSS_HOME?ABYSS_FOCUS:u->page==ABYSS_FOCUS?ABYSS_HOME:ABYSS_FOCUS;break;
 case ABYSS_RIGHT_PRESS: if(u->page!=ABYSS_EDIT){u->page=ABYSS_EDIT;u->selected=0;}else{uint8_t b[ABYSS_PRESET_BYTES];abyss_preset_encode(u->params,b);if(s&&s->save&&s->save(s->ctx,b,sizeof b)){u->saved=u->params;u->save_error=0;u->page=ABYSS_FOCUS;}else u->save_error=1;}break;
 case ABYSS_RIGHT_HOLD: u->params.enabled^=1u;break;
 default: return;
 }
 uint32_t w=abyss_pack(u->params);u->dirty=(w!=abyss_pack(u->saved));atomic_store_explicit(&m->word,w,memory_order_release);
}
