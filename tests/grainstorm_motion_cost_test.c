/* SPDX-License-Identifier: GPL-3.0-only */
#define _POSIX_C_SOURCE 200809L
#define FELUCCA_GRAINSTORM_MOTION 1
#define FS 44100u
#define CTL 32u
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include "../firmware/src/grainstorm_motion.h"
static volatile uint32_t sink;
static uint64_t ns(void){struct timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return (uint64_t)t.tv_sec*1000000000u+t.tv_nsec;}
int main(void)
{
 const unsigned count=4000000;gm_reset();
 for(unsigned trial=0;trial<5;trial++)for(unsigned depth=0;depth<=127;depth+=127){
  uint32_t sum=0;uint64_t begin=ns();for(unsigned i=0;i<count;i++){gm_step(CTL);sum+=gm_link(i&3u,(i>>2)&127u,depth);}uint64_t elapsed=ns()-begin;sink=sum;
  printf("native trial=%u depth=%u step+threshold=%llu ns count=%u ns/op=%.3f checksum=%u\n",trial,depth,(unsigned long long)elapsed,count,(double)elapsed/count,sum);
 }
 return 0;
}
