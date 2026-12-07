/* SPDX-License-Identifier: GPL-3.0-only */
#include "release_no_main.h"
int main(void)
{
 release_start(V_POLY);Q(gh_request_on());render(1);ga_config_t c=ga.config;c.energy=127;c.motion=0;c.chaos=127;c.space=127;Q(ga_configure(&c));
 Q(ge_request_trigger(1)==GE_ACCEPTED);render(1);render(GE_SPEC[0].attack);Q(ge.phase==GE_HOLD&&!GE_CHAOS&&!GE_SPACE&&ga.config.chaos==127&&ga.config.space==127);
 uint32_t private_rng=gc_rng;opportunity();ga.rng=1;midi_event(0x90,0,60,100);Q(ga.accepted==1&&gc_rng==private_rng&&gh.valid==1);for(unsigned t=0;t<4;t++)Q(!gs.recent[t]);uint64_t ticket=0;for(unsigned i=0;i<4;i++)if(ga.note[i].ticket)ticket=ga.note[i].ticket;Q(ticket);
 Q(ge_request_trigger(5)==GE_ACCEPTED);render(1);Q(!GE_ENERGY&&!GE_MOTION&&gh.valid==1);uint32_t phase=gm_phase;render(FS/CTL/4);Q(!ga_request(ticket)&&rid(IO_MIDI,0,0,60)&&gh.valid==1&&gm_phase==phase&&!song.playing&&ge.id==5);
 opportunity();midi_event(0x90,0,62,100);Q(ga.accepted==1&&gh.valid==1);midi_event(0x80,0,62,0);midi_event(0x80,0,60,0);ga.window=0;close_all();
 /* A positive overlay ignores base SPACE0 until its effective return reaches0. */
 release_start(V_POLY);c=ga.config;c.energy=0;c.space=127;Q(ga_configure(&c));Q(ge_request_trigger(2)==GE_ACCEPTED);render(1);render(GE_SPEC[1].attack);Q(GE_SPACE==127);gs.recent[0]=GS_RECENT;
 c.space=0;Q(ga_configure(&c)&&GE_SPACE==127&&gs.recent[0]==GS_RECENT);Q(ge_request_cancel()==GE_ACCEPTED);render(1);render(GE_BLOCKS(250)-1);Q(ge.id&&GE_SPACE>0&&gs.recent[0]>0);render(1);Q(!ge.id&&!GE_SPACE&&!gs.recent[0]);close_all();
 /* Long bounded C0 runtime soak, without pretending these are audio timings. */
 release_start(V_POLY);
 for(unsigned cycle=0;cycle<10000;cycle++){
  Q(ge_request_trigger(1+cycle%6)==GE_ACCEPTED);ge_block(1,1,g2_mailbox.stop_req,g2_mailbox.stop_ack);for(unsigned n=0;n<17;n++)ge_block(1,1,g2_mailbox.stop_req,g2_mailbox.stop_ack);
  Q(ge_request_cancel()==GE_ACCEPTED);ge_block(1,1,g2_mailbox.stop_req,g2_mailbox.stop_ack);Q(ge.left==GE_BLOCKS(250));
  for(unsigned n=GE_BLOCKS(250);n;n--){if(n==172){c=ga.config;c.energy=cycle%128;c.motion=(cycle*3)%128;c.chaos=(cycle*5)%128;c.space=(cycle*7)%128;Q(ga_configure(&c));}if(n%13==0)Q(ge_request_cancel()==GE_ACCEPTED);ge_block(1,1,g2_mailbox.stop_req,g2_mailbox.stop_ack);Q(ge.left==n-1);for(unsigned k=0;k<4;k++)Q(ge_value(k)<=127);}
  Q(!ge.id&&!ge_mail.ready&&ge_mail.cancel_req==ge_mail.cancel_ack);for(unsigned k=0;k<4;k++)Q(ge_value(k)==ge_base(k));
 }
 close_all();printf("Conduct zero/lifecycle checks=%u effective ENERGY/MOTION/CHAOS/SPACE, retained seeds/notes, base/effective SPACE and10000 runtime cycles PASS\n",checks);return 0;
}
