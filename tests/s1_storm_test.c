/* SPDX-License-Identifier: GPL-3.0-only */
#include "hold_no_main.h"
int main(void)
{
 unsigned ids[]={0,2,3,13,14};
 for(unsigned source=0;source<5;source++)for(unsigned kind=0;kind<4;kind++){
  hold_start();
  for(unsigned t=0;t<4;t++){track_t*p=&trk[t];p->p[P_E0]=ids[source];p->p[P_GTYPE]=kind;gr_part_t*g=gr_of(p);memset(g,0,sizeof *g);gr_reset(g,ids[source],gr_stamp(ids[source]));for(unsigned n=0;n<GR_NIDX;n++)gr_build(g,p);}
  unsigned direct=ga.accepted;
  for(unsigned t=0;t<4;t++){live(t,60+t,100);render(1);midi_event(0x80,t,60+t,0);}
  Q(ga.accepted>direct&&gh.valid==15);unsigned after=ga.accepted,nonzero=0;uint64_t h=14695981039346656037ull;
  for(unsigned b=0;b<FS/CTL;b++){int32_t out[CTL*2];mix_block(out,CTL);h=hash(h,out,sizeof out);for(unsigned n=0;n<CTL*2;n++)nonzero+=out[n]!=0;Q(count_storm()<=4&&!ga.failures);}
  Q(ga.accepted>after&&nonzero&&gh.enabled);printf("S1 STORM source=%u type=%u PCM=%016llx admitted=%u\n",ids[source],kind,(unsigned long long)h,ga.accepted-direct);close_all();
 }
 printf("S1 STORM 20 source/personality direct + HOLD cases, %u checks PASS\n",checks);return 0;
}
