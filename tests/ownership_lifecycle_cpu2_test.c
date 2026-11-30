/* SPDX-License-Identifier: GPL-3.0-only */
#include "c1_host.h"
/* Failure modes: not started, full job then error, prefix of parts then error.
 * These model the existing hold-before-fallback contract, not unsafe live C1. */
static unsigned failure,failedmask;
static int mirror_run(void(*fn)(uint32_t),uint32_t arg)
{
 failedmask=arg&15u;
 if(failure==1)return 1;
 if(failure==3){unsigned bit=failedmask&-failedmask;fn((arg&~15u)|bit);return 1;}
 return c1h_run(fn,arg);
}
static int mirror_wait(void)
{
 if(failure==1||failure==3)return -1;
 c1h_wait();return failure==2?-1:0;
}
#undef C1_RUN
#undef C1_WAIT
#define C1_RUN(fn,arg) mirror_run(fn,arg)
#define C1_WAIT() mirror_wait()
#define main hostsim_main
#include "hostsim.c"
#undef main
#include <assert.h>
static uint64_t hash(uint64_t h,const void*p,size_t n){const unsigned char*b=p;while(n--)h=(h^*b++)*1099511628211ull;return h;}
int main(int argc,char**argv)
{
 assert(argc==4);failure=atoi(argv[1]);setenv("C1_MASK",argv[2],1);
 host_tracks_init();assert(ow_activate()==OW_PENDING);uint64_t h=14695981039346656037ull;
 for(unsigned ti=0;ti<4;ti++){host_preset(&trk[ti],ENGI_GRAIN,0);trk[ti].p[P_VOICE]=atoi(argv[3]);trk[ti].p[P_PRIO]=ti%3;trk[ti].p[P_REL]=0;trk[ti].p[P_GTYPE]=ti;trk[ti].p[P_GRC]=50;}
 for(unsigned block=0;block<1000;block++){
  if(block==1)for(unsigned ti=0;ti<4;ti++)midi_note_event(ti,48+ti*3,100);
  if(block==8)for(unsigned ti=0;ti<4;ti++){IO_ON_(IO_STORM,&trk[ti],48+ti*3,100);}
  if(block==12)assert(ow_storm_stop(15)==OW_PENDING);
  if(block==16)for(unsigned ti=0;ti<4;ti++){step_t s={0};s.time=ST_NOTE;s.n=1;s.note[0]=48+ti*3;seq_step(&trk[ti],&s,0,div_samples(2),0);}
  if(block==20){
   uint32_t before=0,after=0;for(unsigned ti=0;ti<4;ti++)for(unsigned k=0;k<NVOICE;k++)if(trk[ti].v[k].gate)before|=1u<<(ti*NVOICE+k);
   for(unsigned ti=0;ti<4;ti++)midi_note_event(ti,48+ti*3,0);
   for(unsigned ti=0;ti<4;ti++)for(unsigned k=0;k<NVOICE;k++)if(trk[ti].v[k].gate)after|=1u<<(ti*NVOICE+k);
   assert(before==after); /* SEQ survives LIVE off; STORM STOP was independent. */
  }
  if(block==24)assert(ow_deactivate()==OW_PENDING);
  if(block==28)for(unsigned ti=0;ti<4;ti++){midi_note_event(ti,80+ti,100);assert(ad_state.status==AD_DRAIN);}
  if(block==40)for(unsigned ti=0;ti<4;ti++)seq_release(&trk[ti]);
  if(block==60)assert(ow_activate()==OW_PENDING);
  if(block==61)for(unsigned ti=0;ti<4;ti++){IO_ON_(IO_STORM,&trk[ti],48+ti*3,100);}
  if(block==64)assert(ow_storm_stop(15)==OW_PENDING);
  if(block==80)assert(ow_deactivate()==OW_PENDING);
  int32_t o[2*CTL];mix_block(o,CTL);h=hash(h,o,sizeof o);
  if(block==0||block==12||block==64)assert(ow_state.state==OW_OWNED);
  if(block==24||block==28)assert(ow_state.state==OW_DRAIN);
  if(block==50||block==90)assert(ow_state.state==OW_OFF&&!or_enabled&&!ot_enabled);
#if FELUCCA_VOICE_LIFECYCLE
  for(unsigned ti=0;ti<4;ti++)for(unsigned k=0;k<NVOICE;k++){
   vl_slot_t*b=&vl_tracks[ti].slot[k];assert(!b->published);assert(!vl_tracks[ti].fault);
   if(b->bound){assert(trk[ti].v[k].active);assert(b->note==trk[ti].v[k].note);assert(b->generation&&b->revision);}
  }
#endif
 }
#if FELUCCA_OWNERSHIP_SHADOW
 for(unsigned k=0;k<OL_GROUPS;k++)if(ol_state.slot_group[k]){
  assert(vl_tracks[k/NVOICE].slot[k%NVOICE].generation==ol_state.binding[k].generation);
  assert(vl_tracks[k/NVOICE].slot[k%NVOICE].revision==ol_state.binding[k].revision);
 }
 assert(!ol_state.fault&&!ol_state.gap_tracks);
#endif
 h=hash(h,trk,sizeof trk);h=hash(h,&vage,sizeof vage);h=hash(h,gr_rng,sizeof gr_rng);
#if FELUCCA_VOICE_LIFECYCLE
 unsigned completions=0,fallbacks=0;for(unsigned ti=0;ti<4;ti++){completions+=vl_tracks[ti].completions;fallbacks+=vl_tracks[ti].fallbacks;}
 assert(completions);if(failure)assert(fallbacks);fprintf(stderr,"completions=%u fallbacks=%u\n",completions,fallbacks);
#endif
 printf("%016llx\n",(unsigned long long)h);return 0;
}
