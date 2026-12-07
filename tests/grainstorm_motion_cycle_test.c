/* SPDX-License-Identifier: GPL-3.0-only */
#include "hold_no_main.h"
int main(int argc,char**argv)
{
 Q(argc==4);unsigned mode=atoi(argv[1]),gesture=atoi(argv[2]),depth=atoi(argv[3]);Q(mode<3&&gesture<3&&depth<=127);unsigned ids[]={0,2,3,13,14};
 for(unsigned source=0;source<5;source++)for(unsigned kind=0;kind<4;kind++){
  hold_start();gh_request_off();render(1);Q(!gh.enabled);memset(&gp,0,sizeof gp);memset(&gp_mail,0,sizeof gp_mail);
  if(gesture==1){Q(gp_request_on());render(1);Q(gp.enabled);}
  if(gesture==2){Q(gh_request_on());render(1);Q(gh.enabled);}
  ga_config_t c=ga.config;c.motion=depth;c.duration=FS/16;c.energy=gesture==0?127:0;
  for(unsigned i=0;i<4;i++){c.relation[i]=mode;c.interval[i]=7;c.focus[i]=127;}Q(ga_configure(&c));
  for(unsigned t=0;t<4;t++){track_t*p=&trk[t];p->p[P_E0]=ids[source];p->p[P_GTYPE]=kind;gr_part_t*g=gr_of(p);memset(g,0,sizeof *g);gr_reset(g,ids[source],gr_stamp(ids[source]));for(unsigned n=0;n<GR_NIDX;n++)gr_build(g,p);}
  unsigned opp[8]={0},admit[8]={0},nonzero=0,before=ga.accepted;uint64_t pcm=14695981039346656037ull,state=pcm;
  for(unsigned b=0;b<2*GM_PERIOD/CTL;b++){
   unsigned round=b/128,t=round%4,pitch=60+(round/4)%8,edge=b%128;
   if(edge==0){c.energy=gesture==0?127:0;Q(ga_configure(&c));live(t,pitch,100);}
   if(edge==24){c.energy=gesture==0?0:127;Q(ga_configure(&c));midi_in_q[mi_w%MQ]=8u|(0x80u|t)<<8|pitch<<16;RING_PUBLISH();mi_w++;}
   unsigned accepted=ga.accepted,le=ga.live_events,re=gp.events;uint32_t held=gh.last_frame;
   int32_t out[CTL*2];mix_block(out,CTL);pcm=hash(pcm,out,sizeof out);for(unsigned n=0;n<CTL*2;n++)nonzero+=out[n]!=0;
   unsigned eligible=gesture==0?ga.live_events!=le:gesture==1?gp.events!=re:gh.last_frame!=held;
   if(eligible){unsigned src=gesture==2?(gh.cursor+3u)%4:t;unsigned bin=((gm_phase+src*GM_QUARTER)%GM_PERIOD)/(GM_PERIOD/8);opp[bin]++;admit[bin]+=ga.accepted-accepted;}
   Q(ga.accepted-accepted<=1&&count_storm()<=4&&!ga.failures);
   if(!(b%128)){uint64_t physical=physical_state();state=hash(state,&physical,sizeof physical);state=hash(state,&gcp,sizeof gcp);state=hash(state,&gm_phase,sizeof gm_phase);valid();}
  }
  Q(!gm_phase&&nonzero&&ga.accepted>before);
  printf("cycle mode=%u gesture=%u depth=%u source=%u type=%u PCM=%016llx STATE=%016llx admitted=%u bins=",mode,gesture,depth,ids[source],kind,(unsigned long long)pcm,(unsigned long long)state,ga.accepted-before);
  for(unsigned i=0;i<8;i++){Q(admit[i]<=opp[i]);printf("%s%u/%u",i?",":"",admit[i],opp[i]);}puts("");close_all();
 }
 printf("P4.2 cycle checks=%u PASS\n",checks);return 0;
}
