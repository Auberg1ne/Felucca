/* SPDX-License-Identifier: GPL-3.0-only */
#include "release_no_main.h"
static uint32_t next_ref(uint32_t x){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
int main(void)
{
 release_start(V_POLY);ga_config_t c=ga.config;c.energy=127;c.chaos=127;c.space=127;c.target[0]=0;Q(ga_configure(&c));
 uint32_t seed;for(seed=1;seed<1000000;seed++)if((next_ref(seed)>>24)>=127)break;Q(seed<1000000);gc_rng=seed;
 opportunity();input(0,60);Q(count_storm()==1);unsigned local=rid(IO_LOCAL,0,255,0);Q(local&&ol_state.request[local-1].root==60);uint32_t private_rng=gc_rng;uint16_t recent=gs.recent[0];Q(recent==GS_RECENT);
 IO_ON_(IO_SEQ,&trk[0],60,96);unsigned sequence=rid(IO_SEQ,0,255,60);Q(sequence&&gs.recent[0]==recent&&gc_rng==private_rng&&ol_owners(component(local,0)->group)==3);
 ga_stop();render(1);Q(!count_storm()&&rid(IO_SEQ,0,255,60)&&rid(IO_LOCAL,0,255,0)&&ow_state.state==OW_DRAIN);IO_OFF_(IO_SEQ,&trk[0],60);Q(trk[0].v[0].gate);close_all();
 /* A varied STORM pitch does not rewrite the independently admitted LIVE note. */
 release_start(V_POLY);c=ga.config;c.energy=127;c.chaos=127;c.space=127;c.target[0]=0;Q(ga_configure(&c));gc_rng=1;song.sel=0;opportunity();midi_event(0x90,0,60,100);
 unsigned live=rid(IO_MIDI,0,0,60),storm=rid(IO_STORM,0,255,0);Q(live&&storm&&ol_state.request[live-1].root==60&&ol_state.request[storm-1].root==gc_select(60,127,1,next_ref(1)));
 ga_stop();render(1);Q(rid(IO_MIDI,0,0,60)&&!count_storm());midi_event(0x80,0,60,0);close_all();
 printf("SPACE owners checks=%u accepted LOCAL/MIDI, untouched SEQ, shared LIVE+SEQ+STORM, independent STOP and varied LIVE preservation PASS\n",checks);return 0;
}
