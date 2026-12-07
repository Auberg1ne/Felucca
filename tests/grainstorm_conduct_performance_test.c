/* SPDX-License-Identifier: GPL-3.0-only */
#include "hold_no_main.h"
static unsigned target(unsigned topology,unsigned s)
{static const uint8_t map[4][4]={{1,2,3,0},{1,1,1,1},{1,0,3,2},{0,1,2,3}};return map[topology][s];}
int main(int argc,char**argv)
{
 Q(argc==6);unsigned mode=atoi(argv[1]),gesture=atoi(argv[2]),id=atoi(argv[3]),topology=atoi(argv[4]),longrun=atoi(argv[5]);Q(mode<3&&gesture<3&&id<=6&&topology<4&&longrun<2);unsigned ids[]={0,2,3,13,14};
 for(unsigned source=longrun?3:0;source<(longrun?4:5);source++)for(unsigned kind=0;kind<(longrun?1:4);kind++){
  hold_start();gh_request_off();render(1);Q(!gh.enabled);memset(&gp,0,sizeof gp);memset(&gp_mail,0,sizeof gp_mail);
  if(gesture==1){Q(gp_request_on());render(1);Q(gp.enabled);}if(gesture==2){Q(gh_request_on());render(1);Q(gh.enabled);}
  ga_config_t c=ga.config;c.space=64;c.chaos=64;c.motion=64;c.duration=FS/16;c.energy=gesture==0?127:0;
  for(unsigned s=0;s<4;s++){c.target[s]=(uint8_t)target(topology,s);c.relation[s]=mode;c.interval[s]=7;c.focus[s]=127;c.link[s]=127;}Q(ga_configure(&c));
  for(unsigned t=0;t<4;t++){track_t*p=&trk[t];p->p[P_E0]=ids[source];p->p[P_GTYPE]=kind;gr_part_t*g=gr_of(p);memset(g,0,sizeof *g);gr_reset(g,ids[source],gr_stamp(ids[source]));for(unsigned n=0;n<GR_NIDX;n++)gr_build(g,p);}
  if(id){Q(ge_request_trigger(id)==GE_ACCEPTED);render(1);Q(ge.id==id);}
  unsigned phase_admitted[4]={0},press_count=0,release_count=0,hold_count=0,zero_blocks=0;
  uint64_t pcm=14695981039346656037ull,state=pcm,last=0;unsigned nonzero=0,before=ga.accepted,dest[4]={0},repeat=0,previous=4,recoveries=0,peak=0;uint32_t last_frame[4]={0},gap[4]={UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX};
  unsigned blocks=longrun?9*FS/CTL:2048;
  for(unsigned b=0;b<blocks;b++){
   unsigned round=b/128,t=round%4,pitch=60+(round/4)%4*2,edge=b%128;
   if(edge==0){c.energy=gesture==0?127:0;Q(ga_configure(&c));live(t,pitch,100);}
   if(edge==24){c.energy=gesture==0?0:127;Q(ga_configure(&c));midi_in_q[mi_w%MQ]=8u|(0x80u|t)<<8|pitch<<16;RING_PUBLISH();mi_w++;}
   unsigned accepted=ga.accepted,released=gp.admitted;uint16_t prior[4];memcpy(prior,gs.recent,sizeof prior);int32_t out[CTL*2];mix_block(out,CTL);pcm=hash(pcm,out,sizeof out);Q(ga.accepted-accepted<=1&&count_storm()<=4&&!ga.failures);
   unsigned hit=4;if(ga.accepted!=accepted){uint64_t ticket=0;for(unsigned i=0;i<4;i++)if(ga.note[i].ticket>last&&ga.note[i].ticket>ticket)ticket=ga.note[i].ticket;Q(ticket);last=ticket;unsigned id=ga_request(ticket);Q(id);hit=ol_state.request[id-1].track;unsigned s;if(gp.admitted!=released){s=gp.value.track;release_count++;}else if(edge==0){s=t;press_count++;}else {Q(gesture==2);s=(gh.cursor+3u)&3u;hold_count++;}Q(hit==c.target[s]);phase_admitted[ge.phase]++;if(dest[hit]){uint32_t elapsed=ga.now-last_frame[hit];if(elapsed<gap[hit])gap[hit]=elapsed;}last_frame[hit]=ga.now;dest[hit]++;repeat+=previous==hit;previous=hit;}
   for(unsigned d=0;d<4;d++){Q(gs.recent[d]<=GS_RECENT);if(!GE_SPACE)Q(!gs.recent[d]);recoveries+=prior[d]&&!gs.recent[d];}Q(!gs.hit);if(!GE_ENERGY){zero_blocks++;Q(ga.accepted==accepted);}
   for(unsigned n=0;n<CTL*2;n++){nonzero+=out[n]!=0;unsigned mag=out[n]<0?(unsigned)-(int64_t)out[n]:(unsigned)out[n];if(mag>peak)peak=mag;}
   if(!(b%64)){uint64_t physical=physical_state();state=hash(state,&physical,sizeof physical);state=hash(state,&ga,sizeof ga);state=hash(state,&gcp,sizeof gcp);state=hash(state,&gp,sizeof gp);state=hash(state,&gh,sizeof gh);state=hash(state,&gs,sizeof gs);state=hash(state,&gm_phase,sizeof gm_phase);state=hash(state,&gc_rng,sizeof gc_rng);state=hash(state,&ge,sizeof ge);valid();}
  }
  Q(nonzero);if(topology==1)Q(!dest[0]&&!dest[2]&&!dest[3]);Q(dest[0]+dest[1]+dest[2]+dest[3]==ga.accepted-before);
  if(longrun){Q(!ge.id);c.energy=0;Q(ga_configure(&c));render((GS_RECENT+GS_DECAY-1)/GS_DECAY);for(unsigned d=0;d<4;d++)Q(!gs.recent[d]);}
  printf("CONDUCT mode=%u gesture=%u id=%u topology=%u long=%u source=%u type=%u PCM=%016llx STATE=%016llx admitted=%u dest=%u,%u,%u,%u paths=%u,%u,%u phases=%u,%u,%u,%u E0blocks=%u peak=%u\n",mode,gesture,id,topology,longrun,ids[source],kind,(unsigned long long)pcm,(unsigned long long)state,ga.accepted-before,dest[0],dest[1],dest[2],dest[3],press_count,release_count,hold_count,phase_admitted[0],phase_admitted[1],phase_admitted[2],phase_admitted[3],zero_blocks,peak);close_all();for(unsigned d=0;d<4;d++)Q(!gs.recent[d]);
 }
 printf("Conduct audio checks=%u PASS\n",checks);return 0;
}
