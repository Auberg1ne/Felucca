/* SPDX-License-Identifier: GPL-3.0-only */
#include "release_no_main.h"
static uint32_t zero_phase(unsigned source){return (GM_PERIOD-source*GM_QUARTER)%GM_PERIOD;}
static uint32_t peak_phase(unsigned source){return (GM_HALF+GM_PERIOD-source*GM_QUARTER)%GM_PERIOD;}
int main(void)
{
 release_start(V_POLY);Q(!ga.config.motion&&!gm_phase);ga_config_t c=ga.config,old=ga.config;c.motion=128;gm_phase=77;Q(!ga_configure(&c)&&gm_phase==77&&!memcmp(&old,&ga.config,sizeof old));gm_reset();
 c=ga.config;c.motion=64;Q(ga_configure(&c)&&!gm_phase);render(1);Q(gm_phase==CTL);c.motion=0;Q(ga_configure(&c));render(100);Q(gm_phase==CTL);c.motion=127;Q(ga_configure(&c));render(1);Q(gm_phase==2*CTL);
 c.energy=0;for(unsigned i=0;i<4;i++)c.focus[i]=0;Q(ga_configure(&c));render(10);Q(gm_phase==12*CTL&&!ga.accepted);gp_request_off();gh_request_off();render(1);Q(gm_phase==13*CTL);
 uint32_t phase=gm_phase;ga_block(16);Q(gm_phase==phase);ga_block(CTL);Q(gm_phase==phase+CTL);ga_after();close_all();Q(!gm_phase);
 /* Actual gestures, all source/target pairs, zero and peak source phases. */
 for(unsigned source=0;source<4;source++)for(unsigned target=0;target<4;target++){
  release_start(V_POLY);song.sel=source;c=ga.config;c.target[source]=target;c.motion=127;c.energy=127;c.relation[source]=GCP_CONTRAST;Q(ga_configure(&c));
  gm_phase=zero_phase(source);opportunity();midi_event(0x90,source,60,100);Q(gp.press&&!ga.accepted&&!gcp.valid);
  opportunity();uint32_t rng=gp.rng;midi_event(0x80,source,60,0);gp_end();Q(gp.block&&gp.rng!=rng&&!ga.accepted&&!gcp.valid);
  gm_phase=peak_phase(source);opportunity();midi_event(0x90,source,60,100);Q(ga.accepted==1&&(gcp.valid>>source&1));
  gcp_state_t history=gcp;phase=gm_phase;uint64_t ticket=0;for(unsigned n=0;n<4;n++)if(ga.note[n].ticket)ticket=ga.note[n].ticket;Q(ticket);
  c=ga.config;c.motion=0;Q(ga_configure(&c)&&gm_phase==phase&&!memcmp(&history,&gcp,sizeof history)&&ga_request(ticket));c.energy=0;Q(ga_configure(&c));midi_event(0x80,source,60,0);render(FS/CTL+4);Q(!ga_request(ticket)&&gm_phase==phase);
  Q(gh_request_on());render(1);opportunity();midi_event(0x90,source,60,100);midi_event(0x80,source,60,0);Q(gh.valid==(1u<<source));gp_request_off();render(256);
  c=ga.config;c.energy=127;c.motion=127;Q(ga_configure(&c));history=gcp;gm_phase=zero_phase(source);opportunity();gh_begin();unsigned accepted=ga.accepted;uint32_t hr=gh.rng;gh_end_events();Q(ga.accepted==accepted&&gh.rng!=hr&&!memcmp(&history,&gcp,sizeof history)&&gh.valid==(1u<<source));
  ga.now+=FS;gm_phase=peak_phase(source);opportunity();gh_begin();gh_end_events();Q(ga.accepted==accepted+1);close_all();Q(!gm_phase);
 }
 /* Active MOTION cannot bypass eligibility or a zero configured ceiling. */
 for(unsigned source=0;source<4;source++)for(unsigned rule=0;rule<6;rule++){
  release_start(V_POLY);song.sel=source;unsigned target=(source+1)&3u;c=ga.config;c.motion=127;c.energy=127;c.target[source]=target;
  if(rule==0)c.mask&=(uint8_t)~(1u<<source);
  if(rule==1)c.mask&=(uint8_t)~(1u<<target);
  if(rule==2)c.link[source]=0;
  if(rule==3)c.focus[target]=0;
  if(rule==4)trk[source].p[P_MUTE]=1;
  if(rule==5)trk[target].p[P_MUTE]=1;
  Q(ga_configure(&c));gm_phase=peak_phase(source);opportunity();midi_event(0x90,source,60,100);Q(!ga.accepted&&!gcp.valid&&!count_storm());
  trk[source].p[P_MUTE]=trk[target].p[P_MUTE]=0;close_all();
 }
 /* New depth edits retain seeds/history and do not invent note opportunities. */
 release_start(V_POLY);Q(gh_request_on());render(1);ga.config.energy=0;opportunity();midi_event(0x90,0,60,100);midi_event(0x80,0,60,0);Q(gh.valid==1);gh_seed_t seed=gh.seed[0];gcp_state_t history=gcp;
 for(unsigned depth=0;depth<128;depth++){c=ga.config;c.motion=depth;Q(ga_configure(&c)&&!memcmp(&seed,&gh.seed[0],sizeof seed)&&!memcmp(&history,&gcp,sizeof history));render(1);Q(!ga.accepted);}
 close_all();
 /* Authoritative lifecycle resets, including successful project restoration. */
 for(unsigned reset=0;reset<6;reset++){
  release_start(V_POLY);c=ga.config;c.motion=127;Q(ga_configure(&c));render(16);Q(gm_phase>0);
  if(reset==0)ga_stop();if(reset==1)panic_req=15;if(reset==2)midi_in_overflow=1;
  if(reset==3){static project_t project;project_capture(&project);Q(!project_restore_runtime(&project));}
  if(reset==4)trk[1].p[P_VOICE]=V_MONO;if(reset==5)trk[1].eng_req=ENGI_SAMPLE;
  render(1);Q(!gm_phase&&ga.config.motion==127);if(reset==4)trk[1].p[P_VOICE]=V_POLY;close_all();
 }
 /* Phase is independent of the wrapping absolute GA sample counter. */
 release_start(V_POLY);c=ga.config;c.motion=127;Q(ga_configure(&c));ga.now=UINT32_MAX-CTL+1;gm_phase=GM_PERIOD-CTL;render(1);Q(!ga.now&&!gm_phase);render(1);Q(ga.now==CTL&&gm_phase==CTL);close_all();
 printf("P4.2 MOTION actual checks=%u phase=%zu config=%zu GA=%zu PASS\n",checks,sizeof gm_phase,sizeof(ga_config_t),sizeof ga);return 0;
}
