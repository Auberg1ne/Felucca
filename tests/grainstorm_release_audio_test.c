/* SPDX-License-Identifier: GPL-3.0-only */
#include "hold_no_main.h"
int main(void)
{
 unsigned ids[]={0,2,3,13,14};
 for(unsigned source=0;source<5;source++)for(unsigned kind=0;kind<4;kind++){
  hold_start();memset(&gp,0,sizeof gp);memset(&gp_mail,0,sizeof gp_mail);
  gh_request_off();render(1);Q(!gh.enabled);Q(gp_request_on());render(1);Q(gp.enabled);
  for(unsigned t=0;t<4;t++){track_t*p=&trk[t];p->p[P_E0]=ids[source];p->p[P_GTYPE]=kind;gr_part_t*g=gr_of(p);memset(g,0,sizeof *g);gr_reset(g,ids[source],gr_stamp(ids[source]));for(unsigned n=0;n<GR_NIDX;n++)gr_build(g,p);}
  uint64_t h=14695981039346656037ull;unsigned nonzero=0,before=ga.accepted;
  for(unsigned round=0;round<32;round++){
   unsigned t=round%4;ga_config_t c=ga.config;c.energy=0;Q(ga_configure(&c));live(t,60+t,100);render(1);render(40);
   c.energy=127;Q(ga_configure(&c));midi_in_q[mi_w%MQ]=8u|(0x80u|t)<<8|(60u+t)<<16;RING_PUBLISH();mi_w++;
   unsigned accepted=ga.accepted;render(1);Q(ga.accepted==accepted+1&&gp.events==round+1);
   for(unsigned b=0;b<FS/CTL/4;b++){int32_t out[CTL*2];mix_block(out,CTL);h=hash(h,out,sizeof out);for(unsigned n=0;n<CTL*2;n++)nonzero+=out[n]!=0;Q(count_storm()<=4&&!ga.failures);}
   valid();
  }
  Q(ga.accepted==before+32&&nonzero&&gp.enabled&&!gh.enabled);
  printf("P2 RELEASE source=%u type=%u PCM=%016llx admitted=%u\n",ids[source],kind,(unsigned long long)h,ga.accepted-before);close_all();
 }
 printf("P2 20 source/personality RELEASE cases, %u checks PASS\n",checks);return 0;
}
