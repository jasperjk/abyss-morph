#include "symbiont.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
static uint32_t seed=0x42;
static float sample(void){seed=1664525u*seed+1013904223u;return (float)(seed>>8)*(2.f/16777216.f)-1.f;}
int main(void){
 Symbiont s={0},r={0};float in[128],out[128],ref[128],tmp[128];
 assert(!symbiont_init(&s,44100,2));assert(!symbiont_init(&s,48000,3));
 assert(!symbiont_process(&s,in,out,64));
 unsigned runs=0;
 for(unsigned c=1;c<=2;c++)for(unsigned mode=0;mode<2;mode++)for(unsigned d=0;d<=4;d++)for(unsigned l=0;l<=4;l++){
  assert(symbiont_init(&s,48000,c));assert(symbiont_init(&r,48000,c));
  SymbiontControl p={d*.25f,l*.25f,mode,1};assert(symbiont_set(&s,p));
  for(unsigned k=0;k<c;k++){assert(abyss_bridge_control(&r.ch[k],d*25.f,l*25.f,1));abyss_bridge_mode(&r.ch[k],mode);}
  for(unsigned b=0;b<32;b++){
   for(unsigned i=0;i<64*c;i++)in[i]=sample();
   if(b==7){in[0]=NAN;in[1]=INFINITY;}
   if(b==12){p.enabled=0;assert(symbiont_set(&s,p));for(unsigned k=0;k<c;k++)abyss_bridge_control(&r.ch[k],d*25.f,l*25.f,0);}
   if(b==20){p.enabled=1;assert(symbiont_set(&s,p));for(unsigned k=0;k<c;k++)abyss_bridge_control(&r.ch[k],d*25.f,l*25.f,1);}
   memcpy(tmp,in,64*c*sizeof(float));
   assert(symbiont_process(&s,tmp,tmp,64));
   for(unsigned k=0;k<c;k++)assert(abyss_bridge_strided(&r.ch[k],in+k,ref+k,c));
   assert(!memcmp(tmp,ref,64*c*sizeof(float)));
   for(unsigned i=0;i<64*c;i++){assert(isfinite(tmp[i]));assert(fabsf(tmp[i])<=1.000001f);}
   runs++;
  }
 }
 assert(symbiont_init(&s,48000,2));for(unsigned i=0;i<128;i++){in[i]=sample();out[i]=123.f;}
 assert(!symbiont_process(&s,in,out,63));for(unsigned i=0;i<128;i++)assert(out[i]==123.f);
 assert(symbiont_process(&s,in,out,64));assert(!memcmp(in,out,sizeof in));
 Symbiont snapshot=s;assert(!symbiont_set(&s,(SymbiontControl){NAN,.5f,0,1}));assert(!symbiont_set(&s,(SymbiontControl){.5f,1.1f,0,1}));assert(!symbiont_set(&s,(SymbiontControl){.5f,.5f,2,1}));assert(!memcmp(&s,&snapshot,sizeof s));
 assert(symbiont_set(&s,(SymbiontControl){.7f,.7f,1,1}));
 for(unsigned i=0;i<128;i++)in[i]=(i%2)?0:sample()*.5f;
 for(unsigned b=0;b<20;b++)assert(symbiont_process(&s,in,out,64));
 for(unsigned i=1;i<128;i+=2)assert(out[i]==0);
 printf("PASS: %u blocks bit-identical to 015S bridge, mono/stereo, in-place, both engines, 25 settings each, bypass transitions, nonfinite input, invalid control and frame rejection, channel isolation.\n",runs);
 printf("Caller-owned state: %zu bytes (host).\n",sizeof s);
 clock_t start=clock();for(unsigned b=0;b<100000;b++)assert(symbiont_process(&s,in,out,64));
 printf("Host-only CPU time: %.3f us/block (100000 blocks; not target timing).\n",1e6*(clock()-start)/CLOCKS_PER_SEC/100000.);
}
