/* SPDX-License-Identifier: GPL-3.0-only */
#include "release_no_main.h"
int main(void)
{
 release_start(V_POLY);ga_config_t c=ga.config;c.energy=127;c.motion=0;c.chaos=127;c.space=127;c.target[0]=0;c.duration=4*FS;Q(ga_configure(&c));
 Q(ge_request_trigger(1)==GE_ACCEPTED);render(1);render(GE_SPEC[0].attack);Q(ge.phase==GE_HOLD&&!GE_CHAOS&&!GE_SPACE);ga.rng=1;opportunity();input(0,60);Q(count_storm()==1);unsigned local=rid(IO_LOCAL,0,255,0);Q(local&&ol_state.request[local-1].root==60);
 IO_ON_(IO_SEQ,&trk[0],60,96);Q(ol_owners(component(local,0)->group)==3);unsigned seq=rid(IO_SEQ,0,255,60);Q(seq);uint64_t ticket=0;for(unsigned i=0;i<4;i++)if(ga.note[i].ticket)ticket=ga.note[i].ticket;Q(ticket);
 Q(ge_request_cancel()==GE_ACCEPTED);render(1);render(GE_BLOCKS(250));Q(!ge.id&&ga_request(ticket)&&rid(IO_LOCAL,0,255,0)&&rid(IO_SEQ,0,255,60));unsigned storm=ga_request(ticket);Q(ol_state.request[storm-1].root==60);
 Q(ge_request_trigger(2)==GE_ACCEPTED);render(1);Q(ga_request(ticket)&&ol_state.request[storm-1].root==60);ga_stop();render(1);Q(!count_storm()&&rid(IO_SEQ,0,255,60)&&rid(IO_LOCAL,0,255,0)&&ow_state.state==OW_DRAIN);IO_OFF_(IO_SEQ,&trk[0],60);Q(trk[0].v[0].gate);close_all();
 printf("Conduct owners checks=%u shared LIVE/SEQ/STORM, no retune, CANCEL normal completion and scoped STOP PASS\n",checks);return 0;
}
