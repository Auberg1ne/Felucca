/* SPDX-License-Identifier: GPL-3.0-only */
#include "release_no_main.h"
int main(void)
{
 release_start(V_POLY);for(unsigned i=0;i<4;i++)Q(ga.config.focus[i]==127);
 ga_config_t c=ga.config,old=ga.config;c.focus[3]=128;Q(!ga_configure(&c)&&!memcmp(&old,&ga.config,sizeof old));close_all();
 /* Every source/target pair uses destination receptivity for all gestures. */
 for(unsigned source=0;source<4;source++)for(unsigned target=0;target<4;target++){
  release_start(V_POLY);song.sel=source;c=ga.config;c.target[source]=target;c.relation[source]=GCP_CONTRAST;c.energy=0;Q(ga_configure(&c));
  opportunity();midi_event(0x90,source,60,100);Q(!ga.accepted);unsigned request=rid(IO_MIDI,source,source,60);Q(request);
  c=ga.config;c.energy=127;c.focus[target]=0;Q(ga_configure(&c));gcp_state_t history=gcp;
  opportunity();midi_event(0x90,source,60,100);Q(gp.press&&!ga.accepted&&!memcmp(&history,&gcp,sizeof history));
  opportunity();uint32_t rng=gp.rng;midi_event(0x80,source,60,0);Q(gp.have);gp_end();Q(gp.block&&gp.rng!=rng&&!ga.accepted&&!memcmp(&history,&gcp,sizeof history));
  c.focus[target]=127;Q(ga_configure(&c));opportunity();midi_event(0x90,source,60,100);Q(ga.accepted==1&&(gcp.valid>>source&1));
  uint64_t ticket=0;for(unsigned n=0;n<4;n++)if(ga.note[n].ticket)ticket=ga.note[n].ticket;Q(ticket);
  history=gcp;c=ga.config;c.focus[target]=128;Q(!ga_configure(&c)&&!memcmp(&history,&gcp,sizeof history));c.focus[target]=0;Q(ga_configure(&c));Q(!memcmp(&history,&gcp,sizeof history)&&ga_request(ticket));
  c.energy=0;Q(ga_configure(&c));midi_event(0x80,source,60,0);render(FS/CTL+4);Q(!ga_request(ticket));
  /* The same destination rule also governs continuing HOLD on every pair. */
  Q(gh_request_on());render(1);Q(gh.enabled);opportunity();midi_event(0x90,source,60,100);midi_event(0x80,source,60,0);Q(gh.valid==(1u<<source));
  gp_request_off();render(1);c=ga.config;c.energy=127;Q(ga_configure(&c));unsigned admitted=ga.accepted;
  render(FS/CTL);Q(ga.accepted==admitted&&gh.valid==(1u<<source));c.focus[target]=127;Q(ga_configure(&c));render(FS/CTL);Q(ga.accepted>admitted);close_all();
 }
 /* Zero focus is a probability miss: retained HOLD seeds and RR still advance. */
 release_start(V_POLY);Q(gh_request_on());gh_begin();opportunity();ga.config.energy=0;midi_event(0x90,0,60,100);Q(gh.valid==1);midi_event(0x80,0,60,0);
 c=ga.config;c.energy=127;c.focus[1]=0;Q(ga_configure(&c));gp_request_off();render(1);Q(!gp.enabled&&gh.valid==1);
 uint32_t hr=gh.rng;render(FS/CTL);Q(gh.rng!=hr&&gh.valid==1&&!ga.accepted);
 c.focus[1]=127;Q(ga_configure(&c));render(FS/CTL);Q(ga.accepted&&gh.valid==1);close_all();

 /* Zero focus is probability suppression, not an eligibility rewrite. */
 release_start(V_POLY);Q(gh_request_on());gh_begin();ga.config.energy=0;opportunity();midi_event(0x90,0,60,100);Q(gh.valid);
 c=ga.config;c.energy=127;c.focus[1]=0;Q(ga_configure(&c));opportunity();gh_begin();midi_event(0x80,0,60,0);hr=gh.rng;gp_end();Q(gp.block);gh_end_events();Q(gh.rng==hr&&!ga.accepted);
 opportunity();gh_begin();hr=gh.rng;gh_end_events();Q(gh.rng!=hr&&!ga.accepted&&gh.valid);
 /* Independent hard gates retain their pre-existing no-draw behavior. */
 for(unsigned gate=0;gate<4;gate++){
  c=ga.config;c.mask=gate==0?1:15;c.link[0]=gate==1?0:127;c.energy=gate==2?0:127;Q(ga_configure(&c));trk[1].p[P_MUTE]=gate==3;
  opportunity();gh_begin();hr=gh.rng;gh_end_events();Q(gh.rng==hr&&!ga.accepted);trk[1].p[P_MUTE]=0;
 }
 close_all();

 /* Independent receptivity and fair HOLD traversal with one zero-focus target. */
 release_start(V_POLY);Q(gh_request_on());gh_begin();ga.config.energy=0;
 for(unsigned t=0;t<4;t++){song.sel=t;opportunity();midi_event(0x90,t,60+t,100);midi_event(0x80,t,60+t,0);}
 Q(gh.valid==15);gp_request_off();render(1);c=ga.config;c.energy=127;c.duration=CTL;c.focus[0]=0;Q(ga_configure(&c));
 unsigned targets[4]={0};uint64_t last=0;
 for(unsigned b=0;b<4096;b++){render(1);for(unsigned n=0;n<4;n++)if(ga.note[n].ticket>last){last=ga.note[n].ticket;unsigned id=ga_request(last);Q(id);targets[ol_state.request[id-1].track]++;}}
 Q(!targets[0]&&targets[1]&&targets[2]&&targets[3]&&gh.valid==15);close_all();

 /* FOCUS never modifies ordinary SEQ ownership or substitutes for note release. */
 release_start(V_POLY);c=ga.config;for(unsigned i=0;i<4;i++)c.focus[i]=0;Q(ga_configure(&c));
 IO_ON_(IO_SEQ,&trk[0],60,96);unsigned sequence=rid(IO_SEQ,0,255,60);Q(sequence&&!ga.live_events&&!ga.accepted&&or_binding(component(sequence,0)->group));
 c.focus[0]=127;Q(ga_configure(&c)&&rid(IO_SEQ,0,255,60));IO_OFF_(IO_SEQ,&trk[0],60);Q(!rid(IO_SEQ,0,255,60));close_all();
 /* Runtime FOCUS config survives authoritative cleanup and successful project restore. */
 for(unsigned cleanup=0;cleanup<4;cleanup++){
  release_start(V_POLY);c=ga.config;c.focus[0]=0;c.focus[1]=64;c.focus[2]=127;c.focus[3]=99;c.energy=0;Q(ga_configure(&c));opportunity();midi_event(0x90,0,60,100);
  if(cleanup<2)midi_control(0,cleanup?123:120,0);
  else if(cleanup==2)panic_req=15;
  else {static project_t project;project_capture(&project);Q(!project_restore_runtime(&project));}
  render(1);Q(!memcmp(ga.config.focus,c.focus,4));close_all();Q(!memcmp(ga.config.focus,c.focus,4));
 }
 /* Sustain cleanup remains independent when every generated response is suppressed. */
 release_start(V_POLY);c=ga.config;c.focus[1]=0;c.energy=0;Q(ga_configure(&c));opportunity();midi_event(0x90,0,60,100);midi_control(0,64,127);
 c.energy=127;Q(ga_configure(&c));opportunity();midi_event(0x80,0,60,0);gp_end();Q(!ga.accepted&&rid(IO_MIDI,0,0,60));midi_control(0,64,0);Q(!rid(IO_MIDI,0,0,60));close_all();
 printf("P4 FOCUS actual gesture/lifecycle checks=%u config=%zu GA=%zu PASS\n",checks,sizeof(ga_config_t),sizeof ga);return 0;
}
