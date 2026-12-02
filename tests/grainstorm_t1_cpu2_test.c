/* SPDX-License-Identifier: GPL-3.0-only */
#define T1_START_BLOCKS 0
#define T1_HOLD_BLOCKS 32
#include "c1_host.h"
static unsigned failure;
static int t1_run(void(*fn)(uint32_t),uint32_t arg)
{
 if(failure==1)return 1; /* job never started; held before fallback */
 if(failure==3){unsigned mask=arg&15u;fn((arg&~15u)|(mask&-mask));return 1;}
 return c1h_run(fn,arg);
}
static int t1_wait(void)
{if(failure==1||failure==3)return -1;c1h_wait();return failure==2?-1:0;}
#undef C1_RUN
#undef C1_WAIT
#define C1_RUN(fn,arg) t1_run(fn,arg)
#define C1_WAIT() t1_wait()
#define main hostsim_main
#include "hostsim.c"
#undef main
#include <assert.h>
static uint64_t hash(uint64_t h,const void*p,size_t n)
{const uint8_t*b=p;while(n--)h=(h^*b++)*1099511628211ull;return h;}
int main(int argc,char**argv)
{
 assert(argc==4);failure=atoi(argv[1]);setenv("C1_MASK",argv[2],1);
 host_tracks_init();song.master_q12=4096;
 for(unsigned ti=0;ti<4;ti++){
  host_preset(&trk[ti],ENGI_GRAIN,0);trk[ti].p[P_VOICE]=atoi(argv[3]);trk[ti].p[P_PRIO]=ti%3;
  trk[ti].p[P_REL]=0;trk[ti].p[P_GTYPE]=ti;trk[ti].p[P_GRC]=50;trk[ti].p[P_E3]=127;
  trk[ti].p[P_E0]=13;trk[ti].p[P_E2]=80;trk[ti].p[P_E4]=0;trk[ti].p[P_E5]=40;trk[ti].p[P_E6]=127;trk[ti].p[P_E7]=127;
  trk[ti].p[P_ATK]=trk[ti].p[P_DEC]=0;trk[ti].p[P_SUS]=127;trk[ti].p[P_LEVEL]=100;
  gr_part_t*g=gr_of(&trk[ti]);gr_reset(g,13,gr_stamp(13));for(unsigned i=0;i<GR_NIDX;i++)gr_build(g,&trk[ti]);
 }
 uint64_t h=0;unsigned dense=0,nonzero=0;
 for(unsigned block=0;block<8192;block++){
  if(t1.done&&!dense){
   assert(!t1.failures&&t1.seen==7&&ow_state.state==OW_OFF);
   for(unsigned ti=0;ti<4;ti++){IO_ON_(IO_SEQ,&trk[ti],48+ti*3,96);}dense=1;
  }
  if(dense==100)for(unsigned ti=0;ti<4;ti++){IO_OFF_(IO_SEQ,&trk[ti],48+ti*3);}
  int32_t out[CTL*2];mix_block(out,CTL);h=hash(h,out,sizeof out);
  for(unsigned i=0;i<CTL*2;i++)nonzero+=out[i]!=0;
  for(unsigned ti=0;ti<4;ti++)for(unsigned k=0;k<NVOICE;k++){
   vl_slot_t*b=&vl_tracks[ti].slot[k];assert(!b->published&&!vl_tracks[ti].fault);
   if(b->bound)assert(trk[ti].v[k].active&&b->generation&&b->revision&&b->note==trk[ti].v[k].note);
  }
  if(dense&&++dense==200)break;
 }
 assert(t1.done&&!t1.failures&&dense==200&&!ol_state.fault&&!ol_state.gap_tracks);
 unsigned completions=0,fallbacks=0;
 for(unsigned ti=0;ti<4;ti++){completions+=vl_tracks[ti].completions;fallbacks+=vl_tracks[ti].fallbacks;}
 assert(completions&&nonzero);if(failure)assert(fallbacks);
 printf("T1 CPU2 %016llx completions=%u fallbacks=%u nonzero=%u\n",(unsigned long long)h,completions,fallbacks,nonzero);
 return 0;
}
