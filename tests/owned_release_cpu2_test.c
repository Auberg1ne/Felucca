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
 host_tracks_init();ot_enabled=or_enabled=1;uint64_t h=14695981039346656037ull;
 for(unsigned ti=0;ti<4;ti++){host_preset(&trk[ti],ENGI_GRAIN,0);trk[ti].p[P_VOICE]=atoi(argv[3]);trk[ti].p[P_PRIO]=ti%3;trk[ti].p[P_REL]=0;trk[ti].p[P_GTYPE]=ti;trk[ti].p[P_GRC]=50;}
 for(unsigned block=0;block<1500;block++){
  if(block==1||block==300)for(unsigned ti=0;ti<4;ti++)midi_note_event(ti,48+ti*3,100);
  if(block==8||block==308)for(unsigned ti=0;ti<4;ti++){IO_ON_(IO_STORM,&trk[ti],48+ti*3,100);}
  if(block==20||block==320){
   uint32_t before=0,after=0;for(unsigned ti=0;ti<4;ti++)for(unsigned k=0;k<NVOICE;k++)if(trk[ti].v[k].gate)before|=1u<<(ti*NVOICE+k);
   for(unsigned ti=0;ti<4;ti++)midi_note_event(ti,48+ti*3,0);
   for(unsigned ti=0;ti<4;ti++)for(unsigned k=0;k<NVOICE;k++)if(trk[ti].v[k].gate)after|=1u<<(ti*NVOICE+k);
   assert(before==after); /* MIDI removal preserves each surviving STORM group. */
  }
  if(block==40||block==340){for(unsigned ti=0;ti<4;ti++)assert(or_cancel_storm(ti)==1);for(unsigned ti=0;ti<4;ti++)for(unsigned k=0;k<NVOICE;k++)assert(!trk[ti].v[k].gate);}
  if(block==160||block==500)for(unsigned ti=0;ti<4;ti++)midi_control(ti,120,0);
  int32_t o[2*CTL];mix_block(o,CTL);h=hash(h,o,sizeof o);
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
