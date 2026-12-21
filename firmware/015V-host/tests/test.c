#include "host.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
int main(void){
 struct {uint32_t pre; AbyssHost s; uint32_t post;} box={.pre=0x12345678,.s={.sample_rate=48000},.post=0x87654321};
 Crush ref[2];float l[64],r[64],a[64],b[64],x[64],y[64];uint8_t mode=99; unsigned blocks=0;
 for(unsigned i=0;i<64;i++){l[i]=(float)((int)i-32)/64;r[i]=(float)((int)(i*7%64)-32)/80;}
 for(unsigned reset=0;reset<8;reset++){
 box.s.marker=0;float p=(float)reset/7;crush_init(ref,p*100,70);crush_init(ref+1,p*100,70);
 for(unsigned j=0;j<100;j++){
 p=(float)((j+reset)%101)/100;
 crush_target(ref,p*100,70);crush_target(ref+1,p*100,70);crush_process(ref,l,x,64);crush_process(ref+1,r,y,64);
 if(j==0){crush_init(ref,p*100,70);crush_init(ref+1,p*100,70);crush_process(ref,l,x,64);crush_process(ref+1,r,y,64);}
 if(j%2){memcpy(a,l,sizeof a);memcpy(b,r,sizeof b);abyss_host(&box.s,a,b,a,b,64,&p,1,&mode);}else abyss_host(&box.s,l,r,a,b,64,&p,1,&mode);
 assert(mode==1&&memcmp(a,x,sizeof a)==0&&memcmp(b,y,sizeof b)==0);assert(box.pre==0x12345678&&box.post==0x87654321);assert(box.s.sample_rate==48000);blocks++;
 }}
 Crush before=box.s.ch[1];float p=.5;for(unsigned i=0;i<64;i++)b[i]=123;
 abyss_host(&box.s,l,r,a,b,64,&p,0,&mode);assert(mode==0&&memcmp(&before,&box.s.ch[1],sizeof before)==0);for(unsigned i=0;i<64;i++)assert(b[i]==123);
 box.s.sample_rate=44100;abyss_host(&box.s,l,r,a,b,64,&p,1,&mode);assert(!memcmp(a,l,sizeof a)&&!memcmp(b,r,sizeof b));
 box.s.sample_rate=48000;abyss_host(&box.s,l,r,a,b,32,&p,1,&mode);assert(!memcmp(a,l,32*sizeof(float)));
 p=NAN;abyss_host(&box.s,l,r,a,b,64,&p,1,&mode);for(unsigned i=0;i<64;i++)assert(isfinite(a[i])&&isfinite(b[i]));
 printf("PASS: %u stereo blocks bit-identical to standalone CRUSH, reset, in-place, mono isolation, canaries, rate/frame fallback, NaN control; state=%zu B\n",blocks,sizeof(AbyssHost));
}
