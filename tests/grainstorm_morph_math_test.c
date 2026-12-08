/* SPDX-License-Identifier: GPL-3.0-only */
#define FELUCCA_GRAINSTORM_MORPH 1
#define FELUCCA_GRAINSTORM_CONDUCTING 1
#define FS 44100u
#define CTL 32u
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
static unsigned divisions;
#define GX_SETUP_DIV(a,b) (divisions++,(a)/(b))
#include "../firmware/src/grainstorm_morph_math.h"
int main(void)
{
 uint64_t checks=0;
 for(unsigned n=1;n<=44100;n++)for(unsigned m=0;m<128;m++){assert(gx_quotient(m,n)==m/n);checks++;}
 assert(!divisions);
 const unsigned spans[]={1379,2757,5513,11025,22050,44100};
 for(unsigned s=0;s<6;s++){
  unsigned n=spans[s];for(unsigned a=0;a<128;a++)for(unsigned b=0;b<128;b++){
   ge_ramp_t r;ge_ramp_set(&r,a,b,n);unsigned mag=a>b?a-b:b-a;assert(r.q==mag/n&&r.rem==mag%n);ge_ramp_step(&r,n);assert(r.value==a+(a>b?-1:1)*(int)(mag/n));checks++;
  }
  for(unsigned m=0;m<128;m++)for(unsigned dir=0;dir<2;dir++){
   ge_ramp_t r;unsigned a=dir?127:0,b=dir?127-m:m;ge_ramp_set(&r,a,b,n);
   for(unsigned k=1;k<=n;k++){ge_ramp_step(&r,n);assert(r.value==a+(dir?-1:1)*(int)(m*k/n));checks++;}assert(r.value==b);
  }
  const unsigned values[]={CTL,33,127,128,1000,FS/4,FS,4*FS};
  for(unsigned a=0;a<8;a++)for(unsigned b=0;b<8;b++){
   ge_ramp_t r;unsigned from=values[a],to=values[b],mag=from>to?from-to:to-from;ge_ramp_set(&r,from,to,n);uint32_t v=from;unsigned old=divisions;
   for(unsigned k=1;k<=n;k++){gx_duration_step(&r,&v,n);assert(v==from+(from>to?-1:1)*(int)((uint64_t)mag*k/n));assert(v>=CTL&&v<=4*FS);checks++;}assert(v==to&&divisions==old);
  }
 }
 printf("MORPH strict math checks=%llu all128 endpoints, all7bit quotients N1..44100, six durations, signed/full-width response duration and no tick division PASS\n",(unsigned long long)checks);return 0;
}
