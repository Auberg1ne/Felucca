/* SPDX-License-Identifier: GPL-3.0-only */
#define OWNERSHIP_TEST_MAIN lifecycle_unused_scenarios
#include "ownership_shadow_test.c"
#undef OWNERSHIP_TEST_MAIN
int main(void)
{
 for(unsigned mode=0;mode<4;mode++)for(unsigned pr=0;pr<3;pr++){
  fresh();for(unsigned t=0;t<4;t++){trk[t].p[P_VOICE]=mode;trk[t].p[P_PRIO]=pr;}
  key(0,60,1);midi_event(0x90,4,60,100);midi_event(0x90,5,64,100);render(3);
  midi_control(4,64,127);midi_event(0x80,4,60,0);key(0,0,0);render(3);midi_control(4,64,0);midi_event(0x80,5,64,0);render(8);
  for(unsigned t=0;t<4;t++){track_t*p=&trk[t];step_t s={0};s.time=ST_NOTE;s.n=1;s.note[0]=60+t*3;seq_step(p,&s,0,div_samples(2),0);}render(4);seq_stop();render(16);
 }
 printf("legacy OFF PCM/state=%016llx\n",(unsigned long long)signature);return 0;
}
