/* SPDX-License-Identifier: GPL-3.0-only */
#define FELUCCA_GRAINSTORM_CONDUCTING 1
#define FS 44100u
#define CTL 32u
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include "../firmware/src/grainstorm_conduct_math.h"
int main(void)
{
 unsigned durations[]={0,1,2,7,31,127,128,GE_BLOCKS(250),GE_BLOCKS(500),GE_BLOCKS(1000),GE_BLOCKS(2000),GE_BLOCKS(3000),GE_BLOCKS(4000)};uint64_t groups=0;
 for(unsigned a=0;a<128;a++)for(unsigned b=0;b<128;b++)for(unsigned j=0;j<sizeof durations/sizeof*durations;j++){
  unsigned n=durations[j];ge_ramp_t r;ge_ramp_set(&r,a,b,n);assert(r.value==(n?a:b));
  for(unsigned k=1;k<=n;k++){unsigned old=r.value;ge_ramp_step(&r,n);unsigned mag=a>b?a-b:b-a,move=(unsigned)((uint64_t)mag*k/n),expected=a>b?a-move:a+move;assert(r.value==expected&&r.value<=127);assert(a>b?r.value<=old:r.value>=old);groups++;}
  assert(r.value==b);if(!n){ge_ramp_step(&r,0);assert(r.value==b);}
 }
 /* Every possible remaining duration and magnitude: setup invariant and
  * carry boundaries. Full trajectories above cover every endpoint pair. */
 for(unsigned n=1;n<=GE_BLOCKS(4000);n++)for(unsigned mag=0;mag<128;mag++){
  ge_ramp_t r;ge_ramp_set(&r,0,mag,n);assert(r.q*n+r.rem==mag&&r.rem<n);
  unsigned errors[]={0,n-1,(n-r.rem)%n};
  for(unsigned j=0;j<3;j++){ge_ramp_t t=r;t.err=(uint16_t)errors[j];ge_ramp_step(&t,n);unsigned sum=errors[j]+r.rem;assert(t.value==r.q+(sum>=n)&&t.err==sum%n);groups++;}
 }
 assert(GE_BLOCKS(250)==345&&GE_BLOCKS(500)==690&&GE_BLOCKS(1000)==1379&&GE_BLOCKS(2000)==2757&&GE_BLOCKS(3000)==4135&&GE_BLOCKS(4000)==5513);
 printf("Conduct strict interpolation groups=%llu all128 endpoints, zero/short/real durations, exact endpoints, monotonic bounds PASS; lane=%zu table=%zu\n",(unsigned long long)groups,sizeof(ge_ramp_t),sizeof GE_SPEC);return 0;
}
