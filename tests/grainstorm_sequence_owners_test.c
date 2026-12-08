/* SPDX-License-Identifier: GPL-3.0-only */
#include "release_no_main.h"
int main(void)
{
 release_start(V_POLY);ga_config_t c=ga.config;c.energy=127;c.duration=4*FS;c.target[0]=0;c.link[0]=127;c.motion=c.chaos=c.space=0;c.relation[0]=0;Q(ga_configure(&c));gb.slot[0]=c;gb.slot[1]=c;gb.slot[1].energy=0;gb.slot[1].duration=CTL;gb.slot[1].target[0]=1;gb.valid=3;
 gy_reset(1);gy.edit[0]=(gy_step_t){GY_MORPH,0,1,0};g2_packet_t p={0};p.memory_command=GB_SCORE_START;p.memory_seq=1;p.memory_generation=g2_mailbox.memory_generation;gb_consume(&p);Q(gy.active);gx_block(1,1);gy_block(1);ge_block(1,1,g2_mailbox.stop_req,g2_mailbox.stop_ack);
 ga.rng=1;opportunity();input(0,60);Q(count_storm()==1);unsigned local=rid(IO_LOCAL,0,255,0);Q(local);IO_ON_(IO_SEQ,&trk[0],60,96);Q(rid(IO_SEQ,0,255,60));uint64_t ticket=0;uint32_t due=0;for(unsigned i=0;i<4;i++)if(ga.note[i].ticket){ticket=ga.note[i].ticket;due=ga.note[i].due;}Q(ticket);
 unsigned attempts=ga.attempts;uint32_t rng=ga.rng,crng=gc_rng;
 for(unsigned i=0;i<GX_BLOCKS[0];i++){gx_block(1,1);gy_block(1);ge_block(1,1,g2_mailbox.stop_req,g2_mailbox.stop_ack);}Q(!gy.active&&!gx.active&&ga_request(ticket)&&ga.attempts==attempts&&ga.rng==rng&&gc_rng==crng);for(unsigned i=0;i<4;i++)if(ga.note[i].ticket==ticket)Q(ga.note[i].due==due);
 p.memory_seq++;p.memory_command=GB_MORPH_START;p.morph_argument=1;gb_consume(&p);Q(gx.active);p.memory_seq++;p.memory_command=GB_SCORE_STOP;p.morph_argument=0;gb_consume(&p);Q(gx.active&&ga_request(ticket));
 ga_stop();render(1);Q(!count_storm()&&rid(IO_SEQ,0,255,60)&&rid(IO_LOCAL,0,255,0)&&ow_state.state==OW_DRAIN);IO_OFF_(IO_SEQ,&trk[0],60);close_all();
 printf("SEQUENCE shared-owner checks=%u LIVE+SEQ+STORM, immutable accepted pitch/deadline, no added RNG/admission, inactive score STOP preserves manual MORPH, global scoped STOP PASS\n",checks);return 0;
}
