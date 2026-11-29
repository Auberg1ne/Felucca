/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdio.h>
#include <stdlib.h>
static void capture(const void*);
#define VL_RESULT(r) capture(r)
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
#if !FELUCCA_VOICE_LIFECYCLE
#error "this qualification requires mirror"
#endif
static unsigned checks,nresults,partials,retargets,coalesced,steals,maxstarts,maxretargets,maxsteals;
static uint64_t digest=14695981039346656037ull;
static vl_result_t results[512];
#define Q(x) do{checks++;if(!(x)){fprintf(stderr,"lifecycle line %u: %s\n",__LINE__,#x);exit(2);}}while(0)
static void capture(const void*p)
{
 const vl_result_t*r=p;Q(nresults<512);results[nresults++]=*r;
 partials+=!!(r->flags&VL_PARTIAL);coalesced+=!!(r->flags&VL_COALESCED);
 retargets+=!!r->retargeted;steals+=!!r->stolen;
 unsigned ns=__builtin_popcount(r->started),nr=__builtin_popcount(r->retargeted),nk=__builtin_popcount(r->stolen);
 if(ns>maxstarts)maxstarts=ns;if(nr>maxretargets)maxretargets=nr;if(nk>maxsteals)maxsteals=nk;
 const unsigned char*b=p;for(unsigned k=0;k<sizeof *r;k++)digest=(digest^b[k])*1099511628211ull;
}
static void clear(void){memset(vl_tracks,0,sizeof vl_tracks);vl_tx=0;vl_replay_token=0;nresults=0;}
static void lifecycle_blocks(unsigned n)
{
 while(n--){int32_t o[2*CTL];mix_block(o,CTL);
 for(unsigned t=0;t<NTRK;t++)for(unsigned k=0;k<NVOICE;k++){
  vl_slot_t*b=&vl_tracks[t].slot[k];Q(!b->published);if(b->bound){Q(trk[t].v[k].active);Q(b->generation&&b->revision);Q(b->note==trk[t].v[k].note);}
 }}
}
static void metadata(void)
{
 clear();track_t*t=&trk[0];voice_t*v=&t->v[0];
 v->active=1;v->note=60;vl_start(t,v);uint64_t g=vl_tracks[0].slot[0].generation;
 v->active=0;vl_finish(t,v);Q(vl_tracks[0].slot[0].published);vl_reconcile();Q(vl_tracks[0].completions==1&&!vl_tracks[0].slot[0].bound);
 vl_finish(t,v);vl_reconcile();Q(vl_tracks[0].completions==1);
 v->active=1;vl_start(t,v);vl_slot_t*b=&vl_tracks[0].slot[0];uint64_t next=b->generation;
 b->completed=g;b->published=1;vl_reconcile();Q(b->bound&&b->generation==next&&v->active);Q(vl_tracks[0].completions==1);
 b->completed=g;b->published=1;vl_reconcile();Q(b->bound);
 vl_retarget(t,v,72);Q(b->generation==next&&b->revision>next);v->note=72;
 vl_invalidate(t,v);Q(!b->bound);v->active=1;vl_start(t,v);Q(b->generation>next);
 /* Simulate halt after ANY prefix of a multiword mailbox write. Fallback must
  * discard payload without reading it, then recover even if inactive skipped. */
 for(unsigned prefix=0;prefix<4;prefix++){
  v->active=0;b->completed=prefix==0?0:prefix==1?UINT64_MAX:prefix==2?0xffffffffu:b->generation;b->published=prefix&1;
  vl_fallback(1);Q(!b->published);vl_reconcile();Q(!b->bound);
  v->active=1;vl_start(t,v);
 }
 vl_tracks[0].serial=UINT64_MAX;vl_start(t,v);Q(vl_tracks[0].fault&&!b->bound&&!b->generation&&v->active);
 vl_start(t,v);Q(!b->generation&&v->active);
 printf("strict lifecycle metadata: %u checks; slot=%zu track=%zu state=%zu result=%zu\n",checks,sizeof(vl_slot_t),sizeof(vl_track_t),sizeof vl_tracks,sizeof(vl_result_t));
}
int main(int argc,char**argv)
{
 if(argc>1){metadata();return 0;}
 for(unsigned mode=0;mode<4;mode++)for(unsigned priority=0;priority<3;priority++){
  ui_power_on();clear();
  for(unsigned t=0;t<NTRK;t++){host_preset(&trk[t],ENGI_GRAIN,0);trk[t].p[P_VOICE]=mode;trk[t].p[P_PRIO]=priority;trk[t].p[P_REL]=0;}
  vl_result_t a=trk_note_on(&trk[0],60,100);Q(a.started&&!(a.flags&VL_REFUSED));lifecycle_blocks(8);
  a=trk_note_on(&trk[0],60,100);Q(a.started||a.flags&VL_COALESCED);lifecycle_blocks(1);
  a=trk_note_on(&trk[0],67,100);lifecycle_blocks(1);a=trk_note_on(&trk[0],48,100);lifecycle_blocks(1);
  a=trk_note_off(&trk[0],48);lifecycle_blocks(1);a=trk_note_off(&trk[0],67);lifecycle_blocks(1);
  for(unsigned t=1;t<4;t++){trk_note_on(&trk[t],40+t,100);trk_note_on(&trk[t],65+t,100);}lifecycle_blocks(8);
  trk[0].p[P_MUTE]=1;a=trk_note_on(&trk[0],77,100);Q(a.flags&VL_REFUSED);trk[0].p[P_MUTE]=0;
  trk_all_off(&trk[0]);lifecycle_blocks(96);panic_req=15;lifecycle_blocks(96);Q(vl_tracks[0].panics==1);
  /* Mirror fault does not refuse playback or stop required off. */
  vl_tracks[0].serial=UINT64_MAX;a=trk_note_on(&trk[0],60,100);Q(a.flags&VL_FAULT);Q(trk[0].v[trk[0].m_vi].gate);
  a=trk_note_off(&trk[0],60);Q(a.released);lifecycle_blocks(96);
 }
 ui_power_on();clear();
 for(unsigned ti=0;ti<4;ti++){host_preset(&trk[ti],ENGI_GRAIN,0);trk[ti].p[P_VOICE]=ti?V_POLY:V_UNISON;}
 for(unsigned ti=1;ti<4;ti++)for(unsigned j=0;j<(ti==3?2:3);j++)trk_note_on(&trk[ti],40+ti*8+j,100);
 vl_result_t partial=trk_note_on(&trk[0],60,100);Q(partial.flags&VL_PARTIAL);Q(partial.started&&partial.stolen);
 lifecycle_blocks(4);
 ui_power_on();clear();host_preset(&trk[0],ENGI_GRAIN,0);track_t*t=&trk[0];trk_note_on(t,60,100);lifecycle_blocks(4);
 t->xf_on=1;t->xf=XF_BLOCKS;
 uint64_t tokens[4];for(unsigned k=0;k<4;k++){vl_result_t a=trk_note_on(t,70+k,100);Q(a.flags&VL_QUEUED);tokens[k]=a.pending_new;Q(tokens[k]);}
 vl_result_t a=trk_note_on(t,80,100);Q(a.pending_old==tokens[3]&&a.pending_new>tokens[3]);Q(t->xp_n==4&&t->xp_note[3]==80);
 a=trk_note_off(t,71);Q(a.count_before==4&&a.count_after==3);Q(vl_tracks[0].pending[1]==tokens[2]);
 lifecycle_blocks(8);unsigned replay=0;for(unsigned i=0;i<nresults;i++)if(results[i].flags&VL_REPLAYED){Q(results[i].replay);replay++;}Q(replay==3);
#if FELUCCA_VOICE_OBSERVER
 for(unsigned i=0;i<100;i++)vo_emit(t,VO_REQUEST,255,60,0);Q(vo_tracks[0].dropped);a=trk_note_on(t,85,100);Q(a.started&&!(a.flags&VL_FAULT));trk_note_off(t,85);lifecycle_blocks(96);
#endif
 fprintf(stderr,"coverage partial=%u retarget=%u coalesced=%u steals=%u\n",partials,retargets,coalesced,steals);
 Q(retargets&&coalesced&&steals&&partials);
 printf("lifecycle allocator: %u checks; partial=%u retarget=%u coalesced=%u steals=%u trace=%016llx\n",checks,partials,retargets,coalesced,steals,(unsigned long long)digest);
 printf("largest tested transaction masks: starts=%u retargets=%u steals=%u; pending pressure=4 entries\n",maxstarts,maxretargets,maxsteals);
 return 0;
}
