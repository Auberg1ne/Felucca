/* SPDX-License-Identifier: GPL-3.0-only */
#define _POSIX_C_SOURCE 200809L
#define FELUCCA_GRAINSTORM_SPACE 1
#define FS 44100u
#define CTL 32u
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include "../firmware/src/grainstorm_space.h"
static volatile uint32_t sink;
static uint64_t ns(void){struct timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return (uint64_t)t.tv_sec*1000000000u+t.tv_nsec;}
int main(void)
{
 const unsigned count=2000000;
 for(unsigned trial=0;trial<5;trial++)for(unsigned depth=0;depth<=127;depth+=127){
  gs_reset();gs_scope(15);uint32_t sum=0;uint64_t begin=ns();for(unsigned i=0;i<count;i++){sum+=gs_link(i&3u,127,depth);if(depth){if(!(i&127u))gs_hit((i>>7)&3u);gs_step();}}uint64_t elapsed=ns()-begin;sink=sum;
  printf("native trial=%u depth=%u step+threshold=%llu ns count=%u ns/op=%.3f checksum=%u\n",trial,depth,(unsigned long long)elapsed,count,(double)elapsed/count,sum);
 }
 return 0;
}
