/* SPDX-License-Identifier: GPL-3.0-only */
#define _POSIX_C_SOURCE 200809L
#define FELUCCA_GRAINSTORM_CONDUCTING 1
#define FS 44100u
#define CTL 32u
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include "../firmware/src/grainstorm_conduct_math.h"
static volatile uint32_t sink;
static uint64_t ns(void){struct timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return (uint64_t)t.tv_sec*1000000000u+t.tv_nsec;}
int main(void)
{
 const unsigned count=2000000,n=GE_BLOCKS(1000);
 for(unsigned trial=0;trial<5;trial++)for(unsigned mode=0;mode<2;mode++){
  ge_ramp_t lane[4];for(unsigned k=0;k<4;k++)ge_ramp_set(&lane[k],0,127,n);volatile unsigned active=mode;unsigned left=n;uint32_t sum=0;uint64_t begin=ns();
  for(unsigned i=0;i<count;i++){if(active){for(unsigned k=0;k<4;k++)ge_ramp_step(&lane[k],n);if(!--left){left=n;for(unsigned k=0;k<4;k++)ge_ramp_set(&lane[k],lane[k].value,127-lane[k].value,n);}}sum+=lane[i&3u].value;}uint64_t elapsed=ns()-begin;sink=sum;
  printf("native trial=%u active=%u ns=%llu count=%u ns/op=%.3f checksum=%u\n",trial,mode,(unsigned long long)elapsed,count,(double)elapsed/count,sum);
 }
 return 0;
}
