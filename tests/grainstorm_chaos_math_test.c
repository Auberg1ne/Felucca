/* SPDX-License-Identifier: GPL-3.0-only */
#define FELUCCA_GRAINSTORM_CHAOS 1
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include "../firmware/src/grainstorm_chaos.h"
static uint32_t reference(uint32_t x){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
int main(void)
{
 unsigned long checks=0;
 const int offsets[4]={-12,-7,7,12};
 for(unsigned depth=0;depth<128;depth++)for(unsigned pitch=0;pitch<128;pitch++)for(unsigned byte=0;byte<256;byte++)for(unsigned slot=0;slot<4;slot++){
  uint32_t draw=byte<<24|slot<<16|0x19a5u;int candidate=(int)pitch+offsets[slot];unsigned expected=byte<depth&&candidate>=0&&candidate<128?(unsigned)candidate:pitch;
  assert(gc_select(pitch,depth,1,draw)==expected);assert(gc_select(pitch,depth,0,draw)==pitch);checks++;
 }
 for(unsigned depth=0;depth<128;depth++){
  unsigned varied=0,bin[4]={0};for(unsigned b=0;b<256;b++)for(unsigned k=0;k<4;k++){unsigned out=gc_select(64,depth,1,b<<24|k<<16);if(out!=64){varied++;bin[k]++;}}
  assert(varied==depth*4);for(unsigned k=0;k<4;k++)assert(bin[k]==depth);
 }
 gc_reset();assert(gc_rng==GC_INITIAL);uint32_t expected=GC_INITIAL;
 unsigned selected=0,bin[4]={0};
 for(unsigned i=0;i<2000000;i++){
  assert(gc_candidate(i&127,0,1)==(i&127)&&gc_rng==expected);
  expected=reference(expected);assert(gc_next()==expected&&expected);if((expected>>24)<127){selected++;bin[expected>>16&3]++;}checks++;
 }
 assert(selected>980000&&selected<1005000);for(unsigned k=0;k<4;k++)assert(bin[k]>240000&&bin[k]<260000);
 printf("CHAOS strict checks=%lu xorshift draws=2000000 selected=%u offsets=%u,%u,%u,%u seed=%08x PASS\n",checks,selected,bin[0],bin[1],bin[2],bin[3],GC_INITIAL);return 0;
}
