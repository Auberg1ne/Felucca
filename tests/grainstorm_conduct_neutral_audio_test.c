/* SPDX-License-Identifier: GPL-3.0-only */
#include "hold_no_main.h"
static uint64_t legacy_ga(uint64_t h){
#define H(x) h=hash(h,&(x),sizeof(x))
 H(ga.config.duration);H(ga.config.mask);H(ga.config.energy);H(ga.config.target);H(ga.config.link);H(ga.config.relation);H(ga.config.interval);H(ga.config.focus);H(ga.config.motion);H(ga.config.chaos);H(ga.config.space);H(gs);H(gc_rng);H(ow_state);H(ga.note);
 H(ga.now);H(ga.rng);H(ga.event_rng);H(ga.last_attempt);H(ga.last_ms);H(ga.attempts);H(ga.accepted);H(ga.skipped);H(ga.released);H(ga.failures);H(ga.live_events);H(ga.command);H(ga.state);H(ga.window);H(ga.attempted);H(ga.have_attempt);
#undef H
 return h;
}

int main(int argc,char**argv)
{
 Q(argc==4);unsigned space=atoi(argv[3]),chaos=64,motion=64,influence=127;Q(influence<=127);unsigned mode=atoi(argv[1]),gesture=atoi(argv[2]);Q(mode<3&&gesture<3);unsigned ids[]={0,2,3,13,14};
 for(unsigned source=0;source<5;source++)for(unsigned kind=0;kind<4;kind++){
  hold_start();gh_request_off();render(1);Q(!gh.enabled);
  memset(&gp,0,sizeof gp);memset(&gp_mail,0,sizeof gp_mail);
  if(gesture==1){Q(gp_request_on());render(1);Q(gp.enabled);}
  if(gesture==2){Q(gh_request_on());render(1);Q(gh.enabled);}
  ga_config_t c=ga.config;c.motion=motion;c.chaos=chaos;c.space=space;for(unsigned i=0;i<4;i++){c.relation[i]=mode;c.interval[i]=7;}
#if FELUCCA_GRAINSTORM_CONDUCTOR
  for(unsigned i=0;i<4;i++)c.focus[i]=(uint8_t)influence;
#endif
  Q(ga_configure(&c));
  for(unsigned t=0;t<4;t++){track_t*p=&trk[t];p->p[P_E0]=ids[source];p->p[P_GTYPE]=kind;gr_part_t*g=gr_of(p);memset(g,0,sizeof *g);gr_reset(g,ids[source],gr_stamp(ids[source]));for(unsigned n=0;n<GR_NIDX;n++)gr_build(g,p);}
  uint64_t h=14695981039346656037ull,audit=h;unsigned nonzero=0,before=ga.accepted;
  for(unsigned round=0;round<8;round++){
   unsigned t=round%4,pitch=round<4?60:64;c=ga.config;c.energy=gesture==0?127:0;Q(ga_configure(&c));unsigned admitted=ga.accepted;
   live(t,pitch,100);render(1);if(gesture==0&&influence==127&&!motion)Q(ga.accepted==admitted+1);render(40);
   c.energy=gesture==0?0:127;Q(ga_configure(&c));midi_in_q[mi_w%MQ]=8u|(0x80u|t)<<8|pitch<<16;RING_PUBLISH();mi_w++;render(1);
   if(gesture==1&&influence==127&&!motion)Q(ga.accepted==admitted+1);
   for(unsigned b=0;b<FS/CTL/4;b++){int32_t out[CTL*2];mix_block(out,CTL);h=hash(h,out,sizeof out);uint64_t state=physical_state();audit=hash(audit,&state,sizeof state);audit=legacy_ga(audit);audit=hash(audit,&gp,sizeof gp);audit=hash(audit,&gh,sizeof gh);audit=hash(audit,&gcp,sizeof gcp);for(unsigned n=0;n<CTL*2;n++)nonzero+=out[n]!=0;Q(count_storm()<=4&&!ga.failures);}
   valid();
  }
  Q(nonzero);if(influence==127&&!motion)Q(ga.accepted>=before+8);if(!influence)Q(ga.accepted==before&&!gcp.valid);
  printf("P3 mode=%u gesture=%u source=%u type=%u PCM=%016llx admitted=%u STATE=%016llx\n",mode,gesture,ids[source],kind,(unsigned long long)h,ga.accepted-before,(unsigned long long)audit);close_all();
 }
 printf("P3 checks=%u PASS\n",checks);return 0;
}
