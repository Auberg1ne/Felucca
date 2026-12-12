/* SPDX-License-Identifier: GPL-3.0-only */
/* A1: C0 serialized event stage only. No UI, persistent fields or event queue. */
#if FELUCCA_GRAINSTORM_ALPHA
_Static_assert(NTRK==4 && CTL==32 && NVOICE==8,"A1 qualified bounds");
enum {GA_IDLE,GA_STARTING,GA_PLAYING,GA_DRAINING,GA_BLOCKED,GA_FAULT};
enum {GA_ACCEPT,GA_SKIP_PROB,GA_SKIP_MASK,GA_SKIP_RATE,GA_SKIP_FULL,GA_SKIP_ALLOC,GA_SKIP_STATE,GA_REASONS};
typedef struct {uint32_t duration;uint8_t mask,energy,target[4],link[4];
#if FELUCCA_GRAINSTORM_COUNTERPOINT
 uint8_t relation[4];int8_t interval[4];
#endif
#if FELUCCA_GRAINSTORM_CONDUCTOR
 uint8_t focus[4];
#endif
#if FELUCCA_GRAINSTORM_MOTION
 uint8_t motion;
#if FELUCCA_GRAINSTORM_CHAOS
 uint8_t chaos;
#if FELUCCA_GRAINSTORM_SPACE
 uint8_t space;
#endif
#endif
#endif
} ga_config_t;
typedef struct {uint64_t ticket;uint32_t due;} ga_note_t;
static struct {
 ga_config_t config;
 ga_note_t note[4];
 uint32_t now,rng,event_rng,last_attempt,last_ms,attempts,accepted,skipped[GA_REASONS],released,failures,live_events;
 uint8_t command,state,window,attempted,have_attempt;
} ga;
#ifndef GA_MILLIS
#define GA_MILLIS() fm1_ms
#endif
#include "grainstorm_focus.h"
#include "grainstorm_motion.h"
#include "grainstorm_chaos.h"
#include "grainstorm_space.h"
#include "grainstorm_conduct.h"
#include "grainstorm_counterpoint.h"
#include "grainstorm_hold.h"
/* Reproduction sink only: synchronous C0 values, never an acoustic decision. */
#ifndef GA_TRACE
#define GA_TRACE(t,n,r) ((void)0)
#endif
static void ga_count(uint32_t*p){if(*p!=UINT32_MAX)++*p;}
#include "grainstorm_release.h"
/* Caller: serialized C0, no job outstanding (same contract as ow_request).
 * UI/navigation cannot call this asynchronously; a later UI adapter must
 * publish controls at that boundary. No new transport/lock is implied. */
static int ga_configure(const ga_config_t*c)
{
 if(SM_BLOCKED())return 0;
 if(!c||c->mask&~15u||c->energy>127||c->duration<CTL||c->duration>4u*FS)return 0;
 for(unsigned t=0;t<4;t++)if(c->target[t]>3||c->link[t]>127)return 0;
#if FELUCCA_GRAINSTORM_COUNTERPOINT
#if FELUCCA_GRAINSTORM_CONDUCTOR
 for(unsigned t=0;t<4;t++)if(c->focus[t]>127)return 0;
#endif
#if FELUCCA_GRAINSTORM_MOTION
 if(c->motion>127)return 0;
#if FELUCCA_GRAINSTORM_CHAOS
 if(c->chaos>127)return 0;
#if FELUCCA_GRAINSTORM_SPACE
 if(c->space>127)return 0;
#endif
#endif
#endif
 if(!gcp_configure(c))return 0;
#endif
#if FELUCCA_GRAINSTORM_HOLD
 gh_mask(c->mask);
#endif
#if FELUCCA_GRAINSTORM_SPACE
#if FELUCCA_GRAINSTORM_CONDUCTING
 unsigned old_space=GE_SPACE;
 if(!ge.id&&!c->space)gs_reset();else gs_scope(ga.config.mask^c->mask);
#else
 if(!c->space)gs_reset();else gs_scope(ga.config.mask^c->mask);
#endif
#endif
 ga.config=*c;
#if FELUCCA_GRAINSTORM_CONDUCTING
 ge_base_edit(old_space);
#endif
 return 1;
}
static int ga_seed(uint32_t seed)
{if(SM_BLOCKED()||ga.state!=GA_IDLE||ga.command||!seed)return 0;ga.rng=seed;ga.event_rng=seed^UINT32_C(0xa511e9b3);if(!ga.event_rng)ga.event_rng=1;return 1;}
static void ga_play(void)
{
 if(SM_BLOCKED())return;
 if(!ga.config.duration){ga_config_t c={FS/4u,15,64,{1,2,3,0},{64,64,64,64}
#if FELUCCA_GRAINSTORM_COUNTERPOINT
 ,{0},{7,7,7,7}
#endif
#if FELUCCA_GRAINSTORM_CONDUCTOR
 ,{127,127,127,127}
#endif
#if FELUCCA_GRAINSTORM_MOTION
 ,0
#if FELUCCA_GRAINSTORM_CHAOS
 ,0
#if FELUCCA_GRAINSTORM_SPACE
 ,0
#endif
#endif
#endif
 };ga_configure(&c);}
#if FELUCCA_GRAINSTORM_COUNTERPOINT
 if(ga.command!=2){gcp_clear();
#if FELUCCA_GRAINSTORM_MOTION
 gm_reset();
#if FELUCCA_GRAINSTORM_CHAOS
 gc_reset();
#if FELUCCA_GRAINSTORM_SPACE
 gs_reset();
#if FELUCCA_GRAINSTORM_CONDUCTING
 ge_fence();
#if FELUCCA_GRAINSTORM_MEMORY
 gb_fence(0);
#endif
#endif
#endif
#endif
#endif
 ga.command=1;}
#else
 if(ga.command!=2)ga.command=1;
#endif
}
static void ga_stop(void){ga.command=2;ga.window=0;GH_PANIC();GP_FENCE();GCP_CLEAR();
#if FELUCCA_GRAINSTORM_MOTION
 gm_reset();
#if FELUCCA_GRAINSTORM_CHAOS
 gc_reset();
#if FELUCCA_GRAINSTORM_SPACE
 gs_reset();
#if FELUCCA_GRAINSTORM_CONDUCTING
 ge_fence();
#if FELUCCA_GRAINSTORM_MEMORY
 gb_fence(0);
#endif
#endif
#endif
#endif
#endif
}
static uint32_t ga_random(void)
{uint32_t x=ga.rng?ga.rng:UINT32_C(0x71a1b37d);x^=x<<13;x^=x>>17;x^=x<<5;return ga.rng=x;}
static unsigned ga_request(uint64_t ticket)
{for(unsigned i=0;i<OL_REQUESTS;i++)if(ticket&&ol_state.request[i].ticket==ticket)return i+1;return 0;}
/* Returns shared gid, 0 for fresh capacity, or UINT32_MAX for SKIP. Pure:
 * no victim ranking, allocation, RNG, reconciliation or input mutation. */
static unsigned ga_allocation(unsigned ti,unsigned pitch)
{
 track_t*t=&trk[ti];unsigned mode=trk_vmode(t),np=trk_nvoice(t),free=0,same=0;
 if(!or_scope(t)||!ow_health()||t->p[P_MUTE]||t->xf_on||t->xp_n||t->eng_req!=t->engine)return UINT32_MAX;
 for(unsigned k=0;k<NVOICE;k++)if(t->v[k].active&&t->v[k].note==pitch)same|=1u<<(ti*NVOICE+k);
 if(same){
  for(unsigned g=0;g<OL_GROUPS;g++)if(ol_state.group[g].used&&ol_state.group[g].track==ti&&ol_state.group[g].pitch==pitch&&ol_state.group[g].mask==same&&or_binding(g+1)){
   for(unsigned k=0;k<NVOICE;k++)if(same>>(ti*NVOICE+k)&1)if(!t->v[k].gate||t->v[k].stage==4)return UINT32_MAX;
   if(mode!=V_POLY&&t->mono_note!=pitch)return UINT32_MAX;
   return g+1;
  }
  return UINT32_MAX;
 }
 unsigned group_free=0;for(unsigned g=0;g<OL_GROUPS;g++)group_free|=!ol_state.group[g].used;
 if(!group_free)return UINT32_MAX;
 if(mode==V_POLY){
  for(unsigned k=0;k<np;k++)free+=!t->v[k].active;
  if(free&&voices_busy()<NVOICE)return 0;
 }else{
  if(t->nmono||t->mono_note)return UINT32_MAX;
  for(unsigned k=0;k<NVOICE;k++)if(t->v[k].active||t->v[k].gate)return UINT32_MAX;
  unsigned need=mode==V_UNISON?np:1;
  if(voices_busy()+need<=NVOICE)return 0;
 }
 return UINT32_MAX;
}
static unsigned ga_skip(unsigned reason,unsigned track,unsigned note)
{(void)track;(void)note;ga_count(&ga.skipped[reason]);GA_TRACE(track,note,reason);return 0;}
#ifndef GA_MILLIS
#define GA_MILLIS() fm1_ms
#endif
static int ga_rate_ready(uint32_t frame,uint32_t ms)
{return !ga.have_attempt||((uint32_t)(frame-ga.last_attempt)>=(FS+11u)/12u&&(uint32_t)(ms-ga.last_ms)>=84u);}
#if FELUCCA_GRAINSTORM_CHAOS
static unsigned __attribute__((noinline)) ga_admit_pitch(unsigned ti,unsigned pitch,unsigned velocity,unsigned vary,unsigned*actual)
#else
#if FELUCCA_GRAINSTORM_HOLD
static unsigned __attribute__((noinline)) ga_admit(unsigned ti,unsigned pitch,unsigned velocity)
#else
static unsigned ga_admit(unsigned ti,unsigned pitch,unsigned velocity)
#endif
#endif
{
 if(SM_BLOCKED())return ga_skip(GA_SKIP_STATE,ti,pitch);
 if(!ga.window||ga.state!=GA_PLAYING||ow_state.state!=OW_OWNED)return ga_skip(GA_SKIP_STATE,ti,pitch);
 uint32_t ms=GA_MILLIS();
 if(ga.attempted||!ga_rate_ready(ga.now,ms))return ga_skip(GA_SKIP_RATE,ti,pitch);
 ga.attempted=ga.have_attempt=1;ga.last_attempt=ga.now;ga.last_ms=ms;ga_count(&ga.attempts);
 if(ti>=NTRK||pitch>127||!velocity||velocity>127||!ow_packet_idle()||!ow_configuration(1))return ga_skip(GA_SKIP_STATE,ti,pitch);
 unsigned count=0,slot=4;
 for(unsigned i=0;i<OL_REQUESTS;i++)count+=ol_state.request[i].ticket&&ol_state.request[i].producer==IO_STORM;
 for(unsigned i=0;i<4;i++)if(!ga.note[i].ticket&&slot==4)slot=i;
 if(count>=4||slot==4)return ga_skip(GA_SKIP_FULL,ti,pitch);
 /* Key collisions with another STORM producer are refusals, never replacements. */
 for(unsigned i=0;i<OL_REQUESTS;i++)if(ol_state.request[i].ticket&&ol_state.request[i].producer==IO_STORM&&ol_state.request[i].channel==255&&ol_state.request[i].key==slot)return ga_skip(GA_SKIP_FULL,ti,pitch);
#if FELUCCA_GRAINSTORM_CHAOS
 pitch=gc_candidate(pitch,GE_CHAOS,vary);
#endif
 unsigned group=ga_allocation(ti,pitch);
 if(group==UINT32_MAX)return ga_skip(GA_SKIP_ALLOC,ti,pitch);
 uint8_t note=(uint8_t)pitch;
 ad_begin(&trk[ti],IO_STORM,255,slot,pitch,&note,1,0,0,ti);
 if(!ot_ready())return ga_skip(GA_SKIP_FULL,ti,pitch);
 io_begin(IO_STORM,&trk[ti],255,slot,IO_ON,pitch);
 if(!ol_prepare(1,&note)){
  io_end();ad_end();ga_count(&ga.failures);ga.state=GA_FAULT;ga_stop();return 0;
 }
 unsigned id=ol_state.context[io_state.depth-1].request;
 uint64_t ticket=ol_state.request[id-1].ticket;
 io_component(pitch,group?IO_SHARED:IO_DISPATCH);
 if(!group){
  /* mod_note's private RAND stream is normally shared by notes. During this
   * synchronous GRAIN-only C0 call, lend it an A1-owned context and restore it
   * unconditionally before any other input or C1 dispatch. No DSP/matrix
   * algorithm change, shared seed advance, pending replay or callback escape. */
  uint32_t saved=mod_seed,kills=voice_kills;mod_seed=ga.event_rng?ga.event_rng:1;
  vl_result_t result=trk_note_on(&trk[ti],pitch,velocity);
  ga.event_rng=mod_seed;mod_seed=saved;
  if(result.stolen||result.flags&(VL_REFUSED|VL_PARTIAL|VL_QUEUED|VL_FAULT)||voice_kills!=kills){ga_count(&ga.failures);ga.state=GA_FAULT;ga_stop();}
 }
 io_end();ad_end();
 if(ga.state==GA_FAULT)return 0;
#if FELUCCA_GRAINSTORM_CHAOS
 if(actual)*actual=pitch;
#endif
 ga.note[slot]=(ga_note_t){ticket,ga.now+ga.config.duration};ga_count(&ga.accepted);
#if FELUCCA_GRAINSTORM_SPACE
 if(GE_SPACE)gs_hit(ti);
#endif
 GA_TRACE(ti,pitch,GA_ACCEPT);return 1;
}
#if FELUCCA_GRAINSTORM_CHAOS
/* Legacy direct callers share the same single admission kernel. */
static unsigned ga_admit(unsigned t,unsigned p,unsigned v){return ga_admit_pitch(t,p,v,1,0);}
#endif
/* Called ONLY after an accepted LIVE outer transaction has ended. The saved
 * ticket is checked again; actual admitted chord components, not raw intent,
 * select one response. Generated/SEQ/ARP events never enter this hook. */
static void ga_live(uint64_t ticket)
{
 if(SM_BLOCKED())return;
 if(!ga.window||ga.state!=GA_PLAYING||ga.command||ow_state.state!=OW_OWNED)return;
 unsigned id=ga_request(ticket);if(!id)return;
 ol_request_t*r=&ol_state.request[id-1];
 if(r->producer!=IO_LOCAL&&r->producer!=IO_MIDI)return;
 unsigned src=r->track,ti=ga.config.target[src];ga_count(&ga.live_events);
#if FELUCCA_GRAINSTORM_HOLD
 if(!(ga.config.mask>>src&1)||(!gh.enabled&&!(ga.config.mask>>ti&1))){
#else
 if(!(ga.config.mask>>src&1)||!(ga.config.mask>>ti&1)){
#endif
 ga_skip(GA_SKIP_MASK,ti,r->root);return;}
 unsigned node=ol_state.head[id-1],pitch=128;
 for(unsigned k=0;k<4&&node;k++){
  ol_component_t*c=&ol_state.component[node-1];node=c->next;
  if(or_eligible(c)&&c->group&&or_binding(c->group)&&!c->pending){pitch=c->pitch;break;}
 }
 if(pitch>=128)return;
#if FELUCCA_GRAINSTORM_RELEASE
 if(gp.enabled)gp.press=1;
#endif
#if FELUCCA_GRAINSTORM_HOLD
 gh_capture(r,pitch);
 if(!(ga.config.mask>>ti&1)){ga_skip(GA_SKIP_MASK,ti,pitch);return;}
#endif
 uint32_t random=ga_random();unsigned energy=((random>>24)*127u)>>8,link=(((random>>16)&255u)*127u)>>8;
 if(energy>=GE_ENERGY||link>=GS_LINK(src,ti,ga.config.link[src])){ga_skip(GA_SKIP_PROB,ti,pitch);return;}
 GCP_ADMIT(src,ti,pitch,trk[src].m_vel?trk[src].m_vel:96);
}
/* Reliable invalidation can leave a logical ticket after its acoustic group
 * has gone (engine reset/steal). Retire only our fully lost, unbound request;
 * no pitch release or allocation is permitted on a replacement engine/voice. */
static int ga_retire_lost(uint64_t ticket)
{
 unsigned id=ga_request(ticket);if(!id)return 1;
 ol_request_t*r=&ol_state.request[id-1];if(r->producer!=IO_STORM)return 0;
 ol_context_t x={0};x.request=id;
 for(unsigned k=0;k<r->n;k++){
  ol_component_t*c=ol_component(&x,k);
  if(!c||!(c->flags&OL_LOST)||c->group||c->pending)return 0;
 }
 ol_release(ticket);return !ga_request(ticket);
}
static void ga_block(uint32_t n)
{
 ga.window=0;ga.attempted=0;ga.now+=n;
 if(!ow_packet_idle())return; /* required work waits for packet completion, never spins */
 /* Required releases are always serviced, including zero ENERGY/mask, STOP,
  * rate/capacity refusal, drain and time wrap. No admission budget applies. */
 for(unsigned i=0;i<4;i++)if(ga.note[i].ticket){
  if(ga_retire_lost(ga.note[i].ticket))ga.note[i].ticket=0;
  else if((int32_t)(ga.now-ga.note[i].due)>=0&&or_release_ticket(ga.note[i].ticket)){ga.note[i].ticket=0;ga_count(&ga.released);}
 }
 if(ga.command==2){
  ga.state=GA_DRAINING;unsigned s=ow_deactivate();if(s!=OW_BUSY)ga.command=0;
 }else if(ga.command==1){
  if(ow_state.state==OW_OFF){unsigned s=ow_activate();ga.state=s==OW_PENDING?GA_STARTING:GA_BLOCKED;}
  else if(ow_state.state==OW_OWNED&&ow_state.storm_open==15)ga.state=GA_PLAYING;
  else ga.state=GA_BLOCKED;
  ga.command=0;
 }
 if(ga.state==GA_PLAYING&&ow_state.state!=OW_OWNED)ga.state=GA_DRAINING;
 ga.window=n==CTL&&ga.state==GA_PLAYING&&ow_state.state==OW_OWNED;
#if FELUCCA_GRAINSTORM_CONDUCTING
#if FELUCCA_GRAINSTORM_MORPH
 gx_block(ga.state==GA_PLAYING&&ow_state.state==OW_OWNED&&ow_configuration(1)&&!panic_req&&!midi_in_overflow&&gh_mail.project_req==gh_mail.project_ack&&gp_mail.project_req==gp_mail.project_ack,n==CTL);
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
 gy_block(n==CTL);
#endif
 ge_control(ga.state==GA_PLAYING&&ow_state.state==OW_OWNED&&ow_configuration(1)&&gh_mail.project_req==gh_mail.project_ack&&gp_mail.project_req==gp_mail.project_ack,n==CTL);
#endif
#if FELUCCA_GRAINSTORM_MOTION
 if(ga.window&&GE_MOTION&&ow_configuration(1))gm_step(n);
#endif
#if FELUCCA_GRAINSTORM_HOLD
 gh_begin();
#endif
#if FELUCCA_GRAINSTORM_RELEASE
 gp_begin();
#endif
}
static void ga_end_events(void){
#if FELUCCA_GRAINSTORM_RELEASE
 gp_end();
#endif
#if FELUCCA_GRAINSTORM_HOLD
 gh_end_events();
#endif
#if FELUCCA_GRAINSTORM_SPACE
 if(ga.window&&ga.state==GA_PLAYING&&ow_state.state==OW_OWNED&&GE_SPACE&&ow_configuration(1))gs_step();
 gs.hit=0;
#endif
 ga.window=0;
}
static void ga_after(void)
{
#if FELUCCA_GRAINSTORM_COUNTERPOINT
#if FELUCCA_GRAINSTORM_MOTION
 if(ga.state!=GA_PLAYING||ow_state.state!=OW_OWNED||!ow_configuration(1)){gcp_clear();gm_reset();
#if FELUCCA_GRAINSTORM_CHAOS
 gc_reset();
#if FELUCCA_GRAINSTORM_SPACE
 gs_reset();
#if FELUCCA_GRAINSTORM_CONDUCTING
 if(ge.domain||ge.id){
#if FELUCCA_GRAINSTORM_MEMORY
 gb_fence(0);
#endif
 }
 ge_domain_lost();
#endif
#endif
#endif
 }
#else
 if(ga.state!=GA_PLAYING||ow_state.state!=OW_OWNED||!ow_configuration(1))gcp_clear();
#endif
#endif
 ga.window=0;
 if(ga.state==GA_STARTING&&!ow_state.command)ga.state=ow_state.state==OW_OWNED?GA_PLAYING:GA_BLOCKED;
 if(ga.state==GA_PLAYING&&ow_state.state!=OW_OWNED)ga.state=GA_DRAINING;
 if(ow_state.state==OW_OFF&&(ga.state==GA_DRAINING||ga.state==GA_FAULT))ga.state=GA_IDLE;
#if FELUCCA_GRAINSTORM_HOLD
 if(gh.enabled&&(ga.state!=GA_PLAYING||ow_state.state!=OW_OWNED))gh_fence();
#if FELUCCA_GRAINSTORM_RELEASE
 if(gp.enabled&&(ga.state!=GA_PLAYING||ow_state.state!=OW_OWNED))gp_fence();
#endif
#endif
}
#endif
