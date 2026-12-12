/* SPDX-License-Identifier: GPL-3.0-only */
/* U4.3b.2a intermediate foundation. This is NOT a maintenance lease.
 * Single foreground producer, serialized C0 consumer on the same core.
 * phase transfers exclusive ownership of command/result; RING_PUBLISH is the
 * existing compiler publication barrier, not cross-core synchronization.
 * No operational grant exists until the entire-lease fence is implemented. */
#if FELUCCA_OWNERSHIP_LIFECYCLE_TEST
#include "sample_maintenance_mailbox.h"
static sm_mailbox_t sm_mail;
#ifndef SM_PRODUCER_CLOSING_OBSERVE
#define SM_PRODUCER_CLOSING_OBSERVE() ((void)0)
#endif
/* Foreground-owned intent is inspected only at the joined boundary; an
 * acknowledged producer fence additionally requires frozen depth0 foreground. */
static int sm_commands_quiet(void)
{
#if FELUCCA_GRAINSTORM_ALPHA
 if(ga.state!=GA_IDLE||ga.command||g2_mailbox.ready||g2_mailbox.stop_req!=g2_mailbox.stop_ack||g2_ui.play)return 0;
#endif
#if FELUCCA_GRAINSTORM_HOLD
 if(gh.enabled||gh.valid||gh_mail.ready||gh_mail.off_req!=gh_mail.off_ack||gh_mail.project_req!=gh_mail.project_ack)return 0;
#endif
#if FELUCCA_GRAINSTORM_RELEASE
 if(gp.enabled||gp.have||gp_mail.ready||gp_mail.off_req!=gp_mail.off_ack||gp_mail.project_req!=gp_mail.project_ack)return 0;
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
 if(ge.id||ge.domain||ge_mail.ready||ge_mail.cancel_req!=ge_mail.cancel_ack)return 0;
#endif
#if FELUCCA_GRAINSTORM_MEMORY
 if(g2_ui.memory_pending)return 0;
#endif
#if FELUCCA_GRAINSTORM_MORPH
 if(gx.active)return 0;
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
 if(gy.active||gy.entry||ge_c0_pending)return 0;
#endif
 if(aud_req)return 0;
 if(mpc_io)for(unsigned t=0;t<NTRK;t++)if(mpc_io[t])return 0;
 return 1;
}
static int sm_release_clean(void)
{
 if(mi_r!=mi_w||midi_in_overflow||!sm_commands_quiet()||!ow_packet_idle()||!ow_health()||ol_state.used_requests||ol_state.used_components)return 0;
 for(unsigned k=0;k<27;k++)if(kb_chn[k])return 0;
 for(unsigned t=0;t<NTRK;t++){
  track_t*p=&trk[t];
  if(p->xp_n||p->nmono||p->mono_note||p->nheld||p->seq_n||p->seq_hold||p->rat_left||p->nd_late||p->nd_early||p->rh_n||midi_owners[t]||ol_state.pending_count[t])return 0;
  for(unsigned k=0;k<NVOICE;k++)if(p->v[k].active||p->v[k].gate||vl_tracks[t].slot[k].bound||vl_tracks[t].slot[k].published)return 0;
 }
 return 1;
}
static int sm_music_quiet(void)
{
 if(!sm_commands_quiet())return 0;
 if(ow_state.state!=OW_OFF||ow_state.command||or_enabled||ot_enabled||!ow_packet_idle()||!ow_health()||!ow_quiet(0))return 0;
#if FELUCCA_GRAINSTORM_ALPHA
 if(ga.state!=GA_IDLE||ga.command||ga.window||g2_mailbox.ready||g2_mailbox.stop_req!=g2_mailbox.stop_ack)return 0;
 for(unsigned k=0;k<4;k++)if(ga.note[k].ticket)return 0;
#endif
#if FELUCCA_GRAINSTORM_HOLD
 if(gh.enabled||gh.valid||gh_mail.ready||gh_mail.off_req!=gh_mail.off_ack||gh_mail.project_req!=gh_mail.project_ack)return 0;
#endif
#if FELUCCA_GRAINSTORM_RELEASE
 if(gp.enabled||gp.have||gp_mail.ready||gp_mail.off_req!=gp_mail.off_ack||gp_mail.project_req!=gp_mail.project_ack)return 0;
#endif
 for(unsigned t=0;t<NTRK;t++){
  if(trk[t].nmono||trk[t].mono_note||trk[t].p[P_AHOLD])return 0;
  for(unsigned k=0;k<NVOICE;k++)if(trk[t].v[k].gate)return 0;
 }
 return 1;
}
static void sm_joined_poll(unsigned joined)
{
 if(sm_mail.phase!=SM_REQUEST)return;
 RING_PUBLISH();
 /* Storage-only exclusion. It never authorizes sample flash access. */
 unsigned result;
 if(!joined)result=SM_JOIN_FAILED;
 else if(sm_mail.command==SM_RELEASE){
  if(fsr.mode==FSR_OPEN&&!fsr.fault&&!SM_BLOCKED())result=SM_ALREADY_OFF;
  else if(SM_BLOCKED()&&!sm_release_clean())result=SM_MUSIC_BUSY;
  else {
   if(SM_BLOCKED())SM_REARM_KEYS(); /* all keys need a subsequent physical-UP observation */
   if(fsr_release()){sm_producer_fenced=0;RING_PUBLISH();result=SM_STORAGE_RELEASED;}
   else result=SM_STORAGE_UNCERTAIN;
  }
 }else if(!sm_music_quiet()){
  if(fsr.mode==FSR_CLOSING&&!fsr.fault)fsr.mode=FSR_OPEN;
  result=SM_MUSIC_BUSY;
 }else{
  unsigned r=fsr_reserve();
  if(!r)return; /* bounded poll, keep request; no wait in the IRQ */
  result=r==1?SM_STORAGE_RESERVED:r==2?SM_FENCE_UNAVAILABLE:r==3?SM_STORAGE_UNCERTAIN:SM_STORAGE_BUSY;
  if(r==1&&sm_mail.command==SM_PRODUCER_ACQUIRE){
   /* FG is now frozen; repeat all authoritative quiet checks after closing.
    * IRQ arrivals before closing remain visible; no UI snapshot is authority. */
   SM_PRODUCER_CLOSING_OBSERVE(); /* normally empty; host nested-IRQ injection */
   SM_REARM_KEYS();sm_producer_fenced=1;RING_PUBLISH();
   /* Close ingress BEFORE the final snapshot. Earlier queued admissions make
    * this a busy, unacknowledged fence; only explicit safe RELEASE reopens. */
   result=sm_music_quiet()?SM_PRODUCER_RESERVED:SM_MUSIC_BUSY;
  }
 }
 sm_mail.result=(uint8_t)result;RING_PUBLISH();sm_mail.phase=SM_RESULT;
}
#endif
