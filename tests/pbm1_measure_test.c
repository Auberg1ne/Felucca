/* SPDX-License-Identifier: GPL-3.0-only */
#define FELUCCA_TARGET_T2 1
#define FELUCCA_PB_M1 1
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static uint32_t clock_ticks;
#define PBM_TICKS() clock_ticks
#include "../firmware/hal/fm1_pbm1.h"
static unsigned checks;
#define C(x) do{assert(x);checks++;}while(0)
int main(void)
{
 C(sizeof(pbm_metric_t)==16);C(sizeof(pbm_profile_t)==256);C(sizeof(pbm_receipt_t)==64);
 for(unsigned i=0;i<65536;i++){
  clock_ticks=UINT32_MAX-i; t5_nested_ticks=UINT32_MAX-i;
  pbm_stamp_t s=pbm_begin(0);clock_ticks+=2*i+1;t5_nested_ticks+=i;
  pbm_end(PBM_EVENTS,s);C(pbm_profile.stage[PBM_EVENTS].max==2*i+1);
 }
 pbm_metric_t m={UINT32_MAX-1,UINT32_MAX-1,UINT32_MAX,UINT32_MAX-1};
 pbm_record(&m,2,2);C(m.total==UINT32_MAX&&m.count==UINT32_MAX&&m.nested==UINT32_MAX);
 pbm_record(&m,UINT32_MAX,0);C(m.max==UINT32_MAX);
 memset(&pbm_profile,0,sizeof pbm_profile);
 for(unsigned mask=1;mask<16;mask++)for(unsigned generation=0;generation<16;generation++){
  uint32_t job=UINT32_MAX-generation;
  pbm_job_begin(job);uint32_t start=clock_ticks;
  pbm_profile_t before=pbm_profile;
  for(unsigned i=0;i<4;i++)if(mask>>i&1){pbm_stamp_t s=pbm_begin(1);clock_ticks+=i+1;pbm_track_end(1,i,s);}
  C(!memcmp(&before,&pbm_profile,sizeof before)); /* C1 cannot touch C0 */
  pbm_accept(&pbm_profile,&pbm_receipt,job,mask);C(!pbm_profile.c1_valid); /* incomplete */
  pbm_job_end(start);pbm_profile_t saved=pbm_profile;
  pbm_accept(&pbm_profile,&pbm_receipt,job+1,mask);C(!pbm_profile.c1_valid);
  C(pbm_profile.stage[PBM_JOB].count==saved.stage[PBM_JOB].count);
  pbm_accept(&pbm_profile,&pbm_receipt,job,mask^1);C(!pbm_profile.c1_valid);
  saved=pbm_profile;pbm_accept(&pbm_profile,&pbm_receipt,job,mask);
  C(pbm_profile.c1_valid&&pbm_profile.stage[PBM_JOB].count==saved.stage[PBM_JOB].count+1);
  for(unsigned i=0;i<4;i++)C(pbm_profile.track[1][i].count==saved.track[1][i].count+((mask>>i)&1));
 }
 pbm_accept(&pbm_profile,0,0,0);C(!pbm_profile.c1_valid);
 pbm_receipt_t before;memcpy(&before,(const void*)&pbm_receipt,sizeof before);
 pbm_stamp_t s=pbm_begin(0);clock_ticks+=10;t5_nested_ticks+=4;pbm_track_end(0,0,s);
 C(!memcmp(&before,(const void*)&pbm_receipt,sizeof before));C(pbm_profile.track[0][0].nested==4);
 s=pbm_begin(0);clock_ticks+=1;t5_nested_ticks+=20;pbm_end(PBM_WAIT,s);
 C(pbm_profile.nested_skew==1);C(pbm_profile.stage[PBM_WAIT].max==1); /* never subtract nesting */
 printf("PBM strict helper checks=%u profile=%zu receipt=%zu stamp=%zu\n",checks,sizeof pbm_profile,sizeof pbm_receipt,sizeof s);
}
