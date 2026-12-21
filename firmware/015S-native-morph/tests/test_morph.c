#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "hal.h"
static void mode(AbyssAudio *a,AbyssMailbox *m,unsigned v){AbyssParams p;assert(abyss_unpack(atomic_load(&m->word),&p));p.mode=v;atomic_store(&m->word,abyss_pack(p));(void)a;}
int main(void){
 AbyssMailbox m;AbyssAudio a;AbyssParams p={70,30,1,0};atomic_init(&m.word,abyss_pack(p));assert(abyss_audio_init(&a,&m));
 assert(fabsf(a.runtime.channel[0].dsp.deform-.7f)<1e-6f);assert(fabsf(a.runtime.channel[0].dsp.level-.3f)<1e-6f);
 float in[128],out[128],crush[128];for(unsigned i=0;i<64;i++){in[2*i]=.9f*sinf(i*.23f);in[2*i+1]=0;}
 for(unsigned b=0;b<32;b++)assert(abyss_audio_block(&a,&m,in,crush));
 mode(&a,&m,1);for(unsigned b=0;b<3;b++){assert(abyss_audio_block(&a,&m,in,out));assert(a.runtime.channel[0].mode_mix<1.f);}assert(abyss_audio_block(&a,&m,in,out));assert(a.runtime.channel[0].mode_mix==1.f);
 double diff=0;for(unsigned i=0;i<64;i++){double d=out[2*i]-crush[2*i];diff+=d*d;assert(out[2*i+1]==0);assert(fabsf(out[2*i])<=.255001f);}assert(sqrt(diff/64)>.025);
 printf("PASS: correct 70/30 units, 240-sample engine ramp, stereo isolation; CRUSH/FOLD RMS difference %.6f\n",sqrt(diff/64));
 unsigned cases=0;for(unsigned d=0;d<=100;d+=25)for(unsigned l=0;l<=100;l+=25)for(unsigned k=0;k<2;k++){
  p=(AbyssParams){d,l,1,k};atomic_store(&m.word,abyss_pack(p));assert(abyss_audio_init(&a,&m));AbyssAudio copy=a;
  for(unsigned i=0;i<128;i++)in[i]=i%2?0:((i%10==0)?NAN:((i%7==0)?INFINITY:sinf(i*.71f)*2));
  memcpy(crush,in,sizeof in);assert(abyss_audio_block(&a,&m,in,out));assert(abyss_audio_block(&copy,&m,crush,crush));assert(!memcmp(out,crush,sizeof out));
  for(unsigned i=0;i<128;i++){assert(isfinite(out[i]));assert(fabsf(out[i])<=.850001f);if(i%2||!l)assert(out[i]==0);}cases++;
 }
 uint8_t record[ABYSS_PRESET_BYTES];p=(AbyssParams){82,37,1,1};abyss_preset_encode(p,record);AbyssParams decoded;assert(abyss_preset_decode(record,&decoded)&&abyss_pack(decoded)==abyss_pack(p));record[7]^=1;assert(!abyss_preset_decode(record,&decoded));
 /* version 1 legacy CRC generated separately from bytes ABY 01 70 30 00 00 */
 const uint8_t legacy[]={0x41,0x42,0x59,1,70,30,0,0,94,128,167,237};assert(abyss_preset_decode(legacy,&decoded));assert(decoded.mode==0&&decoded.deform==70&&decoded.level==30);
 printf("PASS: %u settings cases, nonfinite input guard, bounded output, exact in-place, zero level, v1 migration and v2 CRC\n",cases);
}
