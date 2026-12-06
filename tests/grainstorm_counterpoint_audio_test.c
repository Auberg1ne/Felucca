/* SPDX-License-Identifier: GPL-3.0-only */
#include "hold_no_main.h"
int main(int argc,char**argv)
{
 Q(argc==3);unsigned mode=atoi(argv[1]),gesture=atoi(argv[2]);Q(mode<3&&gesture<3);unsigned ids[]={0,2,3,13,14};
 for(unsigned source=0;source<5;source++)for(unsigned kind=0;kind<4;kind++){
  hold_start();gh_request_off();render(1);Q(!gh.enabled);
  memset(&gp,0,sizeof gp);memset(&gp_mail,0,sizeof gp_mail);
  if(gesture==1){Q(gp_request_on());render(1);Q(gp.enabled);}
  if(gesture==2){Q(gh_request_on());render(1);Q(gh.enabled);}
  ga_config_t c=ga.config;for(unsigned i=0;i<4;i++){c.relation[i]=mode;c.interval[i]=7;}Q(ga_configure(&c));
  for(unsigned t=0;t<4;t++){track_t*p=&trk[t];p->p[P_E0]=ids[source];p->p[P_GTYPE]=kind;gr_part_t*g=gr_of(p);memset(g,0,sizeof *g);gr_reset(g,ids[source],gr_stamp(ids[source]));for(unsigned n=0;n<GR_NIDX;n++)gr_build(g,p);}
  uint64_t h=14695981039346656037ull;unsigned nonzero=0,before=ga.accepted;
  for(unsigned round=0;round<8;round++){
   unsigned t=round%4,pitch=round<4?60:64;c=ga.config;c.energy=gesture==0?127:0;Q(ga_configure(&c));unsigned admitted=ga.accepted;
   live(t,pitch,100);render(1);if(gesture==0)Q(ga.accepted==admitted+1);render(40);
   c.energy=gesture==0?0:127;Q(ga_configure(&c));midi_in_q[mi_w%MQ]=8u|(0x80u|t)<<8|pitch<<16;RING_PUBLISH();mi_w++;render(1);
   if(gesture==1)Q(ga.accepted==admitted+1);
   for(unsigned b=0;b<FS/CTL/4;b++){int32_t out[CTL*2];mix_block(out,CTL);h=hash(h,out,sizeof out);for(unsigned n=0;n<CTL*2;n++)nonzero+=out[n]!=0;Q(count_storm()<=4&&!ga.failures);}
   valid();
  }
  Q(ga.accepted>=before+8&&nonzero);
  printf("P3 mode=%u gesture=%u source=%u type=%u PCM=%016llx admitted=%u\n",mode,gesture,ids[source],kind,(unsigned long long)h,ga.accepted-before);close_all();
 }
 printf("P3 checks=%u PASS\n",checks);return 0;
}
