/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_GRAINSTORM_HOLD
/* Serialized C0 owns every cached musical value. No acoustic references, gates,
 * retained requests or new voices: ticket is provenance only, never dereferenced.
 * ga_end_events services at most one eligible seed, after direct LIVE priority. */
#include "grainstorm_hold_mailbox.h"
static unsigned ga_admit(unsigned,unsigned,unsigned);
#if FELUCCA_GRAINSTORM_RELEASE
static int gp_priority(void);
#endif
static int ga_rate_ready(uint32_t,uint32_t);
/* A fresh acknowledged OFF -> ON starts the same private probability stream. */
#define GH_RNG_INITIAL UINT32_C(0x484f4c44)
typedef struct {uint64_t ticket;uint8_t pitch,velocity,producer,channel,key;} gh_seed_t;
static struct {
 gh_seed_t seed[4];
 uint32_t rng,last_frame,last_ms,project_seen;
 uint8_t enabled,valid,cursor,live,have_tick,project_wait;
} gh;
static gh_mailbox_t gh_mail;
static void gh_fence(void)
{
 gh.enabled=gh.valid=gh.cursor=gh.live=gh.have_tick=0;gh.rng=gh.last_frame=gh.last_ms=0;
 memset(gh.seed,0,sizeof gh.seed);gh_mail_fence(&gh_mail);
}
static void gh_project_publish(void){gh_send_project(&gh_mail);}
static void gh_mask(unsigned mask){gh.valid&=(uint8_t)mask;}
static void gh_cc(unsigned mask,unsigned channel,int all_sound)
{
 for(unsigned s=0;s<4;s++)if((gh.valid>>s&1)&&
  ((gh.seed[s].producer==IO_MIDI&&gh.seed[s].channel==channel)||(all_sound&&((mask>>s&1)||(mask>>ga.config.target[s]&1)))))gh.valid&=(uint8_t)~(1u<<s);
}
static void gh_route(void)
{for(unsigned s=0;s<4;s++)if((gh.valid>>s&1)&&gh.seed[s].producer==IO_MIDI&&!midi_in_block(gh.seed[s].channel))gh.valid&=(uint8_t)~(1u<<s);}
/* Runs after previous C1 completion, before ordinary queued input is consumed. */
static void gh_begin(void)
{
 gh.live=0;
 if(gh_mail.project_req!=gh_mail.project_ack){
  uint32_t req=gh_mail.project_req;gh_fence();gh.project_seen=req;gh.project_wait=1;return;
 }
 if(gh_mail.off_req!=gh_mail.off_ack){
  uint32_t req=gh_mail.off_req;gh_fence();GH_BARRIER();gh_mail.off_ack=req;return;
 }
 if(gh_mail.ready==1){
  GH_BARRIER();gh_token_t t=gh_mail.token;
  if(!gh_token_valid(&gh_mail,&t))gh_mail.result=gh_mail.generation==UINT32_MAX?GH_EXHAUSTED:GH_STALE;
  else if(ga.state!=GA_PLAYING||ga.command||ow_state.state!=OW_OWNED||!ow_configuration(1))gh_mail.result=GH_BLOCKED;
  else if(gh.enabled)gh_mail.result=GH_ALREADY;
  else {gh.enabled=1;gh.rng=GH_RNG_INITIAL;gh.cursor=gh.have_tick=0;gh_mail.result=GH_ON;}
  GH_BARRIER();gh_mail.ready=0;
 }
}
static void gh_capture(const ol_request_t*r,unsigned pitch)
{
 if(!gh.enabled)return;
 gh.live=1;
 if(trk[r->track].p[P_MUTE]||!ow_configuration(1))return;
 unsigned s=r->track;
 gh.seed[s]=(gh_seed_t){r->ticket,(uint8_t)pitch,trk[s].m_vel?trk[s].m_vel:96,r->producer,r->channel,r->key};
 gh.valid|=(uint8_t)(1u<<s);
}
static void gh_end_events(void)
{
 if(gh.project_wait){ /* Existing event processing has drained the pre-load queue. */
  GH_BARRIER();gh_mail.project_ack=gh.project_seen;gh.project_wait=0;
 }
 if(!gh.enabled)return;
 if(ga.state!=GA_PLAYING||ga.command||ow_state.state!=OW_OWNED||!ow_configuration(1)){gh_fence();return;}
#if FELUCCA_GRAINSTORM_RELEASE
 if(gp_priority())return;
#endif
 if(!ga.window||gh.live||ga.attempted||!gh.valid||!ga.config.energy)return;
 uint32_t ms=GA_MILLIS();
 if(!ga_rate_ready(ga.now,ms)||(gh.have_tick&&((uint32_t)(ga.now-gh.last_frame)<(FS+11u)/12u||(uint32_t)(ms-gh.last_ms)<84u)))return;
 for(unsigned k=0;k<4;k++){
  unsigned s=(gh.cursor+k)&3u,t=ga.config.target[s];
  if(!(gh.valid>>s&1)||!(ga.config.mask>>s&1)||!(ga.config.mask>>t&1)||!ga.config.link[s]||trk[s].p[P_MUTE]||trk[t].p[P_MUTE])continue;
  gh.cursor=(uint8_t)((s+1)&3u);gh.last_frame=ga.now;gh.last_ms=ms;gh.have_tick=1;
  uint32_t x=gh.rng;x^=x<<13;x^=x>>17;x^=x<<5;gh.rng=x;
  if(((x>>24)*127u>>8)<ga.config.energy&&((((x>>16)&255u)*127u)>>8)<GS_LINK(s,t,ga.config.link[s]))GCP_ADMIT(s,t,gh.seed[s].pitch,gh.seed[s].velocity);
  return; /* No retry, queue or catch-up, including refused admission. */
 }
}
#endif
