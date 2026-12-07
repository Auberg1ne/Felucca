/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_GRAINSTORM_RELEASE
static unsigned ga_request(uint64_t);
/* Serialized C0 only, after the existing join. This is one ephemeral value,
 * never an ownership channel or backlog. Reset at the next control block. */
typedef struct {uint64_t ticket;uint8_t track,pitch,velocity,producer,channel,key;} gp_value_t;
static struct {
 gp_value_t value;
 uint32_t rng,events,admitted;
 uint8_t enabled,have,press,suppress,block,project_wait;
 uint32_t project_seen;
} gp;
static gh_mailbox_t gp_mail;
#define GP_INITIAL UINT32_C(0x50323052)
static void gp_fence(void)
{
 gp.enabled=gp.have=gp.press=gp.block=0;gp.rng=0;
 gp.value=(gp_value_t){0};gh_mail_fence(&gp_mail);
}
static void gp_project(void){gh_send_project(&gp_mail);}
static void gp_suppress(void){gp.have=0;gp.suppress=1;}
static int gp_priority(void){return gp.block;}
/* Before an explicit physical edge only, never from generic release/cleanup.
 * Require a full-origin ticket and a live generation/revision-checked binding.
 * Pending/unbound components cannot claim an admitted musical release. */
static uint64_t gp_prepare(unsigned producer,unsigned track,unsigned channel,unsigned key)
{
 if(!gp.enabled||gp.have||gp.suppress||!ga.window||ga.command||ga.state!=GA_PLAYING||ow_state.state!=OW_OWNED||track>=4||io_state.depth||!ow_configuration(1))return 0;
 if(producer!=IO_LOCAL&&producer!=IO_MIDI)return 0;
 unsigned id=ol_find(producer,track,channel,key);if(!id)return 0;
 ol_request_t*r=&ol_state.request[id-1];
 if(!r->ticket||r->mode!=trk_vmode(&trk[track])||!or_scope(&trk[track]))return 0;
 unsigned node=ol_state.head[id-1];
 for(unsigned k=0;k<4&&node;k++){
  ol_component_t*c=&ol_state.component[node-1];node=c->next;
  if(or_eligible(c)&&c->group&&!c->pending&&or_binding(c->group)){
   gp.value=(gp_value_t){r->ticket,(uint8_t)track,c->pitch,trk[track].m_vel?trk[track].m_vel:96,(uint8_t)producer,(uint8_t)channel,(uint8_t)key};return r->ticket;
  }
 }
 return 0;
}
/* Commit only after the actual release retired that exact ticket, or its first
 * explicit MIDI key-up moved it to PEDAL. Pedal-up itself never calls here. */
static void gp_commit(uint64_t ticket,int deferred)
{
 if(!ticket||gp.suppress||!gp.enabled||gp.have||ticket!=gp.value.ticket)return;
 unsigned id=ga_request(ticket);
 if(id&&(!deferred||!(ol_state.request[id-1].state&OL_PEDAL)))return;
 gp.have=1;ga_count(&gp.events);
}
static void gp_begin(void)
{
 gp.have=gp.press=gp.suppress=gp.block=0;
 if(gp_mail.project_req!=gp_mail.project_ack){uint32_t r=gp_mail.project_req;gp_fence();gp.project_seen=r;gp.project_wait=1;GCP_CLEAR();
#if FELUCCA_GRAINSTORM_MOTION
 gm_reset();
#if FELUCCA_GRAINSTORM_CHAOS
 gc_reset();
#if FELUCCA_GRAINSTORM_SPACE
 gs_reset();
#if FELUCCA_GRAINSTORM_CONDUCTING
 ge_fence();
#if FELUCCA_GRAINSTORM_MEMORY
 gb_fence(1);
#endif
#endif
#endif
#endif
#endif
 return;}
 if(gp_mail.off_req!=gp_mail.off_ack){uint32_t r=gp_mail.off_req;gp_fence();GH_BARRIER();gp_mail.off_ack=r;return;}
 if(gp_mail.ready==1){
  GH_BARRIER();gh_token_t t=gp_mail.token;
  if(!gh_token_valid(&gp_mail,&t))gp_mail.result=gp_mail.generation==UINT32_MAX?GH_EXHAUSTED:GH_STALE;
  else if(ga.state!=GA_PLAYING||ga.command||ow_state.state!=OW_OWNED||!ow_configuration(1))gp_mail.result=GH_BLOCKED;
  else if(gp.enabled)gp_mail.result=GH_ALREADY;
  else {gp.enabled=1;gp.rng=GP_INITIAL;gp_mail.result=GH_ON;}
  GH_BARRIER();gp_mail.ready=0;
 }
}
static void gp_end(void)
{
 if(gp.project_wait){GH_BARRIER();gp_mail.project_ack=gp.project_seen;gp.project_wait=0;}
 if(!gp.enabled)return;
 if(ga.state!=GA_PLAYING||ga.command||ow_state.state!=OW_OWNED||!ow_configuration(1)){gp_fence();return;}
 if(!gp.have||gp.press||gp.suppress||!ga.window||ga.attempted||!GE_ENERGY)return;
 unsigned s=gp.value.track,t=ga.config.target[s];gp.have=0;
 if(!(ga.config.mask>>s&1)||!(ga.config.mask>>t&1)||!ga.config.link[s]||trk[s].p[P_MUTE]||trk[t].p[P_MUTE]||!ga_rate_ready(ga.now,GA_MILLIS()))return;
 /* An eligible RELEASE owns this opportunity even if its probability misses.
  * PRESS already won above; HOLD must not take a second probability decision. */
 gp.block=1;uint32_t x=gp.rng;x^=x<<13;x^=x>>17;x^=x<<5;gp.rng=x;
 if(((x>>24)*127u>>8)<GE_ENERGY&&((((x>>16)&255u)*127u)>>8)<GS_LINK(s,t,ga.config.link[s]))
  if(GCP_ADMIT(s,t,gp.value.pitch,gp.value.velocity))ga_count(&gp.admitted);
}
#endif
