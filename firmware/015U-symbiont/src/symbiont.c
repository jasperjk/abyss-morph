#include "symbiont.h"
static int ready(const Symbiont *s){return s&&(s->channels==1||s->channels==2);}
int symbiont_init(Symbiont *s,unsigned rate,unsigned channels){
 if(!s)return 0;
 s->channels=0;
 if(rate!=48000||(channels!=1&&channels!=2))return 0;
 for(unsigned i=0;i<channels;i++)if(!abyss_bridge_init(&s->ch[i],70,30,0))return 0;
 s->channels=channels;return 1;
}
int symbiont_set(Symbiont *s,SymbiontControl p){
 if(!ready(s)||!(p.deform>=0&&p.deform<=1&&p.level>=0&&p.level<=1)||p.fold>1||p.enabled>1)return 0;
 for(unsigned i=0;i<s->channels;i++){
  abyss_bridge_control(&s->ch[i],100.f*p.deform,100.f*p.level,p.enabled);
  abyss_bridge_mode(&s->ch[i],p.fold);
 }
 return 1;
}
int symbiont_process(Symbiont *s,const float *in,float *out,unsigned frames){
 if(!ready(s)||!in||!out||frames!=64)return 0;
 for(unsigned i=0;i<s->channels;i++)if(!abyss_bridge_strided(&s->ch[i],in+i,out+i,s->channels))return 0;
 return 1;
}
