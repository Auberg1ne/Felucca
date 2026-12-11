/* SPDX-License-Identifier: GPL-3.0-only */
/* U4.3b.2a intermediate foundation. This is NOT a maintenance lease.
 * Single foreground producer, serialized C0 consumer on the same core.
 * phase transfers exclusive ownership of command/result; RING_PUBLISH is the
 * existing compiler publication barrier, not cross-core synchronization.
 * No operational grant exists until the entire-lease fence is implemented. */
#if FELUCCA_OWNERSHIP_LIFECYCLE_TEST
#include "sample_maintenance_mailbox.h"
static sm_mailbox_t sm_mail;
static int sm_music_quiet(void)
{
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
 /* No foreground/storage rendezvous, input quarantine or CPU2 dispatch fence
  * is established yet. Even a joined, musically quiet block MUST refuse. */
 unsigned result=!joined?SM_JOIN_FAILED:!sm_music_quiet()?SM_MUSIC_BUSY:SM_FENCE_UNAVAILABLE;
 if(sm_mail.command==SM_RELEASE)result=SM_ALREADY_OFF; /* no lease can exist */
 sm_mail.result=(uint8_t)result;RING_PUBLISH();sm_mail.phase=SM_RESULT;
}
#endif
