/* SPDX-License-Identifier: GPL-3.0-only */
#define FELUCCA_GRAINSTORM_MOTION 1
#define FS 44100u
#define CTL 32u
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include "../firmware/src/grainstorm_motion.h"
int main(void)
{
 unsigned checks=0;
 for(unsigned ceiling=0;ceiling<128;ceiling++)for(unsigned depth=0;depth<128;depth++)for(unsigned wave=0;wave<128;wave++){
  uint64_t expected=(uint64_t)ceiling*((127u-depth)*127u+depth*wave)/(127u*127u);
  unsigned actual=gm_scale(ceiling,depth,wave);assert(actual==expected&&actual<=ceiling);if(wave)assert(actual>=gm_scale(ceiling,depth,wave-1));
  if(depth)assert(actual<=gm_scale(ceiling,depth-1,wave));
  if(!depth)assert(actual==ceiling);
  if(depth==127&&wave==0)assert(!actual);
  if(wave==127)assert(actual==ceiling);
  checks++;
 }
 for(uint32_t p=0;p<GM_PERIOD;p++)for(unsigned s=0;s<4;s++){
  uint32_t at=(p+s*GM_QUARTER)%GM_PERIOD,h=at<=GM_HALF?at:GM_PERIOD-at;
  unsigned expected=(unsigned)(((uint64_t)h*127u+GM_HALF/2u)/GM_HALF);
  assert(gm_wave(s,p)==expected&&expected<=127);
  unsigned previous=gm_wave(s,(p+GM_PERIOD-1u)%GM_PERIOD);assert(expected<=previous+1u&&previous<=expected+1u);checks++;
 }
 gm_reset();assert(!gm_phase);gm_step(0);gm_step(UINT32_MAX);assert(!gm_phase);
 unsigned min[4]={127,127,127,127},max[4]={0};
 for(unsigned i=0;i<GM_PERIOD/CTL;i++){
  for(unsigned s=0;s<4;s++){unsigned w=gm_wave(s,gm_phase);if(w<min[s])min[s]=w;if(w>max[s])max[s]=w;}
  gm_step(CTL);
 }
 assert(!gm_phase);for(unsigned s=0;s<4;s++)assert(min[s]==0&&max[s]==127);
 for(unsigned i=0;i<5000000;i++){gm_step(CTL);assert(gm_phase==(uint64_t)(i+1)*CTL%GM_PERIOD);checks++;}
 for(unsigned depth=0;depth<128;depth++){gm_phase=GM_HALF;assert(gm_link(0,127,depth)==127);assert(gm_link(0,0,depth)==0);}gm_reset();assert(gm_link(0,127,0)==127);
 printf("P4.2 strict math/wave/phase checks=%u period=%u frames; four extrema and 5M-step soak PASS\n",checks,GM_PERIOD);return 0;
}
