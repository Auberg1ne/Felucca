/* SPDX-License-Identifier: GPL-3.0-only */
#include "a2_no_main.h"
static void release_start(unsigned mode)
{
 ui_setup();memset(&gp,0,sizeof gp);memset(&gp_mail,0,sizeof gp_mail);
 for(unsigned t=0;t<4;t++)trk[t].p[P_VOICE]=mode;
 g2_ui.desired.energy=0;g2_ui.desired.duration=FS/8;
 for(unsigned t=0;t<4;t++)g2_ui.desired.link[t]=127;
 g2_play(&g2_ui);flush_controls();Q(ga.state==GA_PLAYING);
 Q(gh_send_on(&gp_mail,g2_mailbox.stop_req,g2_mailbox.stop_ack));render(1);Q(gp.enabled);
}
static void opportunity(void)
{gp_begin();ga.window=1;ga.attempted=0;ga.have_attempt=0;}
int main(void)
{
 for(unsigned mode=0;mode<4;mode++){
  release_start(mode);opportunity();midi_event(0x90,0,60,100);Q(!gp.have&&gp.press);
  opportunity();uint32_t events=gp.events;midi_event(0x80,0,60,0);Q(gp.have&&gp.events==events+1);Q(!rid(IO_MIDI,0,0,60));
  ga.config.energy=127;unsigned accepted=ga.accepted;gp_end();Q(ga.accepted==accepted+1&&count_storm()==1);valid();
  /* A second off and replacement are not a physical accepted release. */
  opportunity();midi_event(0x80,0,60,0);Q(!gp.have);midi_event(0x90,0,62,100);opportunity();midi_event(0x90,0,62,100);Q(!gp.have&&gp.press);
  /* CC123 calls the internal note function, not the explicit wire boundary. */
  opportunity();midi_control(0,123,0);Q(!gp.have);close_all();
 }
 release_start(V_POLY);opportunity();midi_event(0x90,0,60,100);midi_control(0,64,127);
 opportunity();midi_event(0x80,0,60,0);Q(gp.have&&rid(IO_MIDI,0,0,60));
 opportunity();midi_event(0x80,0,60,0);Q(!gp.have);midi_control(0,64,0);Q(!gp.have&&!rid(IO_MIDI,0,0,60));close_all();
 /* STOP fences an unconsumed ON; OFF cannot be overtaken by ON. */
 release_start(V_POLY);gh_send_off(&gp_mail);Q(!gh_send_on(&gp_mail,0,0));render(1);Q(!gp.enabled&&gp_mail.off_req==gp_mail.off_ack);
 Q(gh_send_on(&gp_mail,0,0));ga_stop();gp_begin();Q(!gp.enabled&&!gp_mail.ready);close_all();

 /* Physical LOCAL key edge, actual chord ownership and same-pitch SEQ sharing. */
 release_start(V_POLY);song.sel=0;song.grid=0;fm1_in.notes=kb_prev=0;trk[0].p[P_CHRD]=CH_MAJ7;
 opportunity();fm1_in.notes=1;keyboard_block();unsigned local=rid(IO_LOCAL,0,255,0);Q(local);unsigned pitch=component(local,0)->pitch;
 IO_ON_(IO_SEQ,&trk[0],pitch,96);unsigned seq=rid(IO_SEQ,0,255,pitch);Q(seq);
 opportunity();fm1_in.notes=0;keyboard_block();Q(gp.have&&gp.value.pitch==pitch&&!rid(IO_LOCAL,0,255,0)&&rid(IO_SEQ,0,255,pitch));
 ga.config.energy=127;gp_end();Q(count_storm()==1);IO_OFF_(IO_SEQ,&trk[0],pitch);close_all();
 /* First release wins within a block, PRESS suppresses it, no delayed replay. */
 release_start(V_POLY);opportunity();midi_event(0x90,0,60,100);midi_event(0x90,1,62,100);
 opportunity();midi_event(0x80,0,60,0);midi_event(0x80,1,62,0);Q(gp.have&&gp.value.track==0);
 midi_event(0x90,2,64,100);ga.config.energy=127;unsigned before=ga.accepted;gp_end();Q(ga.accepted==before);opportunity();gp_end();Q(ga.accepted==before);close_all();
 /* Probability stream and zero/mask/mute outcomes are deterministic and bounded. */
 release_start(V_POLY);opportunity();midi_event(0x90,0,60,100);opportunity();midi_event(0x80,0,60,0);
 uint32_t rng=gp.rng;gp_end();Q(gp.rng==rng);ga.config.energy=127;ga.config.mask=0;gp_end();Q(gp.rng==rng);close_all();
 /* CC120/123/panic/overflow invalidate a same-block candidate. */
 for(unsigned cleanup=0;cleanup<4;cleanup++){
  release_start(V_POLY);opportunity();midi_event(0x90,0,60,100);opportunity();midi_event(0x80,0,60,0);Q(gp.have);
  if(cleanup<2)midi_control(0,cleanup?123:120,0);else {panic_req=cleanup==2?1:0;midi_in_overflow=cleanup==3;events_block(CTL);}
  ga.config.energy=127;before=ga.accepted;gp_end();Q(ga.accepted==before);close_all();
 }
 /* Project fences hold old input until the existing event-consumption ACK. */
 release_start(V_POLY);static project_t project;project_capture(&project);Q(gp_request_on());
 Q(!project_restore_runtime(&project));Q(!gp_request_on());render(1);Q(!gp.enabled&&gp_mail.project_req==gp_mail.project_ack);
 Q(gp_request_on());render(1);Q(gp.enabled);close_all();
 /* INFO K4 uses foreground publication; leaving its page cannot toggle runtime. */
 release_start(V_POLY);gp_request_off();render(1);Q(!gp.enabled);
 const page_t*info=0;for(unsigned i=0;i<NELEM(PAGES);i++)if(PAGES[i].graph==GR_STORM_INFO)info=&PAGES[i];Q(info);
 g2_edit(info,3,1);Q(!gp.enabled&&g2_ui.release_notice==1);render(1);Q(gp.enabled);
 g2_edit(info,3,-1);Q(gp.enabled);g2_edit(info,3,1);Q(g2_ui.release_notice==3);render(1);Q(!gp.enabled);
 Q(gp_request_on());g2_stop(&g2_mailbox,&g2_ui);render(1);Q(!gp.enabled);close_all();

 /* RELEASE takes an eligible opportunity ahead of persistent HOLD. */
 release_start(V_POLY);Q(gh_request_on());gh_begin();Q(gh.enabled);
 opportunity();midi_event(0x90,0,60,100);Q(gh.valid);
 opportunity();midi_event(0x80,0,60,0);ga.config.energy=127;uint32_t hr=gh.rng;gp_end();Q(gp.block);gh_end_events();Q(gh.rng==hr);close_all();
 /* No candidate from an allocator-pending/unbound component. */
 release_start(V_POLY);opportunity();midi_event(0x90,0,60,100);unsigned id=rid(IO_MIDI,0,0,60);Q(id);ol_component_t*c=component(id,0);uint8_t pending=c->pending;c->pending=1;
 opportunity();Q(!gp_prepare(IO_MIDI,0,0,60));c->pending=pending;midi_event(0x80,0,60,0);close_all();
 printf("P2 release checks=%u runtime=%zu mailbox=%zu PASS\n",checks,sizeof gp,sizeof gp_mail);return 0;
}
