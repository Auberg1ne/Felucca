/* SPDX-License-Identifier: GPL-3.0-only */
#include "release_no_main.h"
static void block_end(void){ga_end_events();ga_after();}
static uint32_t prob_seed(void){for(uint32_t s=1;s<100000;s++){uint32_t x=s;x^=x<<13;x^=x>>17;x^=x<<5;if((((x>>16)&255u)*127u>>8)==0)return s;}Q(0);return 0;}
int main(void)
{
 release_start(V_POLY);Q(!ga.config.space&&!gs.hit);ga_config_t c=ga.config,old=c;gs_hit(2);c.space=128;uint32_t rng=gc_rng,phase=gm_phase;Q(!ga_configure(&c)&&gs.recent[2]==GS_RECENT&&gc_rng==rng&&gm_phase==phase&&!memcmp(&old,&ga.config,sizeof old));c=old;Q(ga_configure(&c));for(unsigned t=0;t<4;t++)Q(!gs.recent[t]);close_all();
 /* Every source/target pair, gesture and relationship commits actual target only. */
 for(unsigned source=0;source<4;source++)for(unsigned target=0;target<4;target++)for(unsigned relation=0;relation<3;relation++){
  release_start(V_POLY);song.sel=source;c=ga.config;c.space=127;c.chaos=127;c.energy=127;c.target[source]=target;c.relation[source]=relation;Q(ga_configure(&c));
  opportunity();midi_event(0x90,source,60,100);Q(ga.accepted==1&&gs.recent[target]==GS_RECENT&&gs.hit==(1u<<target));for(unsigned t=0;t<4;t++)if(t!=target)Q(!gs.recent[t]);block_end();Q(gs.recent[target]==GS_RECENT&&!gs.hit);
  gcp_state_t history=gcp;uint16_t recent[4];memcpy(recent,gs.recent,sizeof recent);unsigned accepted=ga.accepted;uint32_t cr=gc_rng;opportunity();ga.attempted=1;Q(!gcp_admit(source,target,64,100)&&!memcmp(recent,gs.recent,sizeof recent)&&!memcmp(&history,&gcp,sizeof history)&&gc_rng==cr&&ga.accepted==accepted);ga.window=0;close_all();
 }
 /* Allocator refusal is not success and cannot refresh a destination. */
 release_start(V_MONO);c=ga.config;c.space=127;c.chaos=127;Q(ga_configure(&c));song.sel=1;opportunity();midi_event(0x90,1,36,100);gs.recent[1]=100;gs.hit=0;gcp_state_t history=gcp;opportunity();Q(!gcp_admit(0,1,72,100)&&gs.recent[1]==100&&!gs.hit&&!memcmp(&history,&gcp,sizeof history));midi_event(0x80,1,36,0);close_all();
 /* Four-STORM capacity refusal leaves history unchanged. */
 release_start(V_POLY);c=ga.config;c.space=127;Q(ga_configure(&c));for(unsigned t=0;t<4;t++){opportunity();Q(ga_admit(t,60,100));ga_end_events();}uint16_t recent[4];memcpy(recent,gs.recent,sizeof recent);opportunity();rng=gc_rng;Q(!ga_admit(1,72,100)&&!memcmp(recent,gs.recent,sizeof recent)&&!gs.hit&&gc_rng==rng);ga.window=0;close_all();
 /* End-of-block recovery preserves fresh hits, updates each counter at most once. */
 release_start(V_POLY);c=ga.config;c.space=127;Q(ga_configure(&c));gs.recent[0]=24;gs.recent[1]=12;gs.recent[2]=GS_RECENT;gs.recent[3]=37;opportunity();ga_end_events();Q(gs.recent[0]==12&&!gs.recent[1]&&gs.recent[2]==GS_RECENT-12&&gs.recent[3]==25);
 memcpy(recent,gs.recent,sizeof recent);c.space=64;Q(ga_configure(&c)&&!memcmp(recent,gs.recent,sizeof recent));rng=gc_rng;phase=gm_phase;history=gcp;c.space=0;Q(ga_configure(&c)&&!gs.hit&&gc_rng==rng&&gm_phase==phase&&!memcmp(&history,&gcp,sizeof history));for(unsigned t=0;t<4;t++)Q(!gs.recent[t]);c.space=127;Q(ga_configure(&c));for(unsigned t=0;t<4;t++)Q(!gs.recent[t]);close_all();
 /* SPACE edits preserve HOLD seeds; participation invalidates only changed destinations. */
 release_start(V_POLY);Q(gh_request_on());render(1);opportunity();midi_event(0x90,0,60,100);midi_event(0x80,0,60,0);Q(gh.valid==1);gh_seed_t seed=gh.seed[0];history=gcp;phase=gm_phase;rng=gc_rng;
 for(unsigned depth=0;depth<128;depth++){c=ga.config;c.space=depth;Q(ga_configure(&c)&&!memcmp(&seed,&gh.seed[0],sizeof seed)&&!memcmp(&history,&gcp,sizeof history)&&phase==gm_phase&&rng==gc_rng);}
 for(unsigned t=0;t<4;t++)gs_hit(t);gs.hit=0;c=ga.config;c.mask&=~2u;Q(ga_configure(&c));Q(!gs.recent[1]&&gs.recent[0]==GS_RECENT&&gs.recent[2]==GS_RECENT&&gs.recent[3]==GS_RECENT);c.mask|=2;Q(ga_configure(&c)&&!gs.recent[1]);close_all();
 /* Quantized zero retains PRESS/RELEASE/HOLD opportunity priority and draws. */
 release_start(V_POLY);c=ga.config;c.space=127;c.chaos=127;c.energy=127;c.link[0]=1;Q(ga_configure(&c));gs_hit(1);gs.hit=0;rng=gc_rng;ga.rng=prob_seed();opportunity();midi_event(0x90,0,60,100);Q(!ga.accepted&&gp.press&&!gcp.valid&&gc_rng==rng);
 opportunity();gp.rng=prob_seed();uint32_t pr=gp.rng;midi_event(0x80,0,60,0);gp_end();Q(gp.block&&gp.rng!=pr&&!ga.accepted&&!gcp.valid&&gc_rng==rng);close_all();
 release_start(V_POLY);Q(gh_request_on());render(1);c=ga.config;c.space=127;c.chaos=127;c.energy=0;c.link[0]=1;Q(ga_configure(&c));opportunity();midi_event(0x90,0,60,100);midi_event(0x80,0,60,0);gp_request_off();render(256);Q(gh.valid==1);c.energy=127;Q(ga_configure(&c));gs_hit(1);gs.hit=0;rng=gc_rng;ga.now+=FS;opportunity();gh_begin();gh.rng=prob_seed();pr=gh.rng;gh_end_events();Q(gh.rng!=pr&&!ga.accepted&&!gcp.valid&&gc_rng==rng&&gh.valid==1);close_all();
 /* Existing scoped MIDI cleanup, same mask; never clear unrelated history. */
 for(unsigned cc=120;cc<=123;cc+=3){release_start(V_POLY);c=ga.config;c.space=127;Q(ga_configure(&c));for(unsigned t=0;t<4;t++)gs_hit(t);gs.hit=0;unsigned mask=midi_targets(0);midi_control(0,cc,0);for(unsigned t=0;t<4;t++)Q(gs.recent[t]==(mask>>t&1?0:GS_RECENT));close_all();}
 /* Global fences retire recency without modifying the macro value. */
 for(unsigned reset=0;reset<6;reset++){
  release_start(V_POLY);c=ga.config;c.space=127;Q(ga_configure(&c));for(unsigned t=0;t<4;t++)gs_hit(t);gs.hit=0;
  if(reset==0)ga_stop();if(reset==1)panic_req=15;if(reset==2)midi_in_overflow=1;if(reset==3){static project_t p;project_capture(&p);Q(!project_restore_runtime(&p));}if(reset==4)trk[1].p[P_VOICE]=V_MONO;if(reset==5)trk[1].eng_req=ENGI_SAMPLE;
  render(1);for(unsigned t=0;t<4;t++)Q(!gs.recent[t]);Q(!gs.hit&&ga.config.space==127);if(reset==4)trk[1].p[P_VOICE]=V_POLY;close_all();
 }
 printf("SPACE actual checks=%u state=%zu config=%zu GA=%zu PASS\n",checks,sizeof gs,sizeof(ga_config_t),sizeof ga);return 0;
}
