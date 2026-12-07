/* SPDX-License-Identifier: GPL-3.0-only */
#define FELUCCA_GRAINSTORM_SPACE 1
#define FS 44100u
#define CTL 32u
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/src/grainstorm_space.h"
int main(void)
{
 uint64_t checks=0;
 for(unsigned r=0;r<=GS_RECENT;r++)for(unsigned depth=0;depth<128;depth++)for(unsigned ceiling=0;ceiling<128;ceiling++){
  uint64_t denom=4ull*127*GS_RECENT;
  unsigned expected=(unsigned)((uint64_t)ceiling*(denom-3ull*depth*r)/denom),actual=gs_scale(ceiling,depth,r);
  assert(actual==expected&&actual<=ceiling);if(depth)assert(actual<=gs_scale(ceiling,depth-1,r));if(r)assert(actual<=gs_scale(ceiling,depth,r-1));
  if(!depth||!r)assert(actual==ceiling);
  checks++;
 }
 assert(GS_DECAY==12&&GS_DENOM==8323072&&GS_RECENT==16384);
 assert(gs_scale(127,127,GS_RECENT)==31&&gs_scale(4,127,GS_RECENT)==1);
 for(unsigned r=0;r<=GS_RECENT;r++){assert(gs_recover(r)==(r>12?r-12:0));checks++;}
 gs_reset();for(unsigned t=0;t<4;t++)gs_hit(t);gs_step();for(unsigned t=0;t<4;t++)assert(gs.recent[t]==GS_RECENT);assert(!gs.hit);
 unsigned blocks=0;while(gs.recent[0]){gs_step();blocks++;assert(blocks<=1366);}assert(blocks==1366);for(unsigned t=0;t<4;t++)assert(!gs.recent[t]);
 for(unsigned cycle=0;cycle<10000;cycle++){
  for(unsigned t=0;t<4;t++)gs.recent[t]=(uint16_t)((cycle*997u+t*4093u)%(GS_RECENT+1));
  gs.hit=0;
  for(unsigned k=0;k<1366;k++){uint16_t old[4];memcpy(old,gs.recent,sizeof old);gs_step();for(unsigned t=0;t<4;t++)assert(gs.recent[t]==gs_recover(old[t]));checks++;}
  for(unsigned t=0;t<4;t++)assert(!gs.recent[t]);
 }
 for(unsigned mask=0;mask<16;mask++){for(unsigned t=0;t<4;t++)gs_hit(t);gs_scope(mask);for(unsigned t=0;t<4;t++)assert(gs.recent[t]==(mask>>t&1?0:GS_RECENT));assert(gs.hit==(15u&~mask));}
 gs_reset();gs_hit(4);assert(!gs.hit);for(unsigned t=0;t<8;t++)assert(gs_link(t,127,127)==127);
 printf("SPACE strict groups=%llu; exhaustive scaling/monotonicity, all recovery states, 10000 lifecycle/recovery cycles PASS; state=%zu decay=%u full=%u blocks=%u frames=%u\n",(unsigned long long)checks,sizeof gs,GS_DECAY,GS_RECENT,blocks,blocks*CTL);return 0;
}
