/* SPDX-License-Identifier: GPL-3.0-only */
#include "release_no_main.h"
static uint32_t next_ref(uint32_t x){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
static uint32_t varying_seed(void){for(uint32_t x=1;x<100000;x++)if((next_ref(x)>>24)<127)return x;Q(0);return 0;}
static void free_storm(void){ga_stop();render(1);close_all();}
int main(void)
{
 release_start(V_POLY);Q(!ga.config.chaos&&gc_rng==GC_INITIAL);ga_config_t c=ga.config,old=c;c.chaos=128;gc_rng=123;gm_phase=77;Q(!ga_configure(&c)&&gc_rng==123&&gm_phase==77&&!memcmp(&old,&ga.config,sizeof old));free_storm();
 /* Real shared admission and all source/target relationships. */
 for(unsigned source=0;source<4;source++)for(unsigned target=0;target<4;target++)for(unsigned mode=0;mode<3;mode++){
  release_start(V_POLY);c=ga.config;c.chaos=127;c.relation[source]=mode;c.target[source]=target;c.interval[source]=7;Q(ga_configure(&c));
  gc_rng=varying_seed();uint32_t before=gc_rng,draw=next_ref(before);unsigned normal=gcp_pitch(source,60),actual=gc_select(normal,127,1,draw);gcp_state_t history=gcp;
  opportunity();Q(gcp_admit(source,target,60,99));Q(gc_rng==draw&&ga.attempts==1&&ga.accepted==1);
  if(mode==GCP_CONTRAST)Q(gcp.source[source]==60&&gcp.response[source]==actual&&(gcp.valid>>source&1));else Q(!memcmp(&history,&gcp,sizeof history));
  unsigned request=rid(IO_STORM,target,255,0);Q(request&&ol_state.request[request-1].root==actual);
  uint32_t rng=gc_rng;unsigned attempts=ga.attempts;Q(!gcp_admit(source,target,61,99)&&gc_rng==rng&&ga.attempts==attempts);valid();free_storm();
 }
 /* Existing reflected interval and repeated-pitch invariant remain exact. */
 for(unsigned mode=0;mode<4;mode++){
  release_start(mode);c=ga.config;c.chaos=127;c.relation[0]=GCP_CONTRAST;Q(ga_configure(&c));gcp.source[0]=60;gcp.response[0]=72;gcp.valid=1;
  opportunity();gc_rng=varying_seed();uint32_t oldrng=gc_rng;Q(gcp_admit(0,1,60,100));Q(gcp.response[0]==72&&gc_rng==next_ref(oldrng));
  render(FS/CTL+4);oldrng=gc_rng;opportunity();Q(gcp_admit(0,1,62,100));Q(gcp.source[0]==62&&gcp.response[0]==70&&gc_rng==next_ref(oldrng));free_storm();
 }
 /* Pitch-dependent allocator refusal consumes one draw, no history or retry. */
 release_start(V_MONO);c=ga.config;c.chaos=127;c.relation[0]=GCP_CONTRAST;Q(ga_configure(&c));song.sel=1;midi_event(0x90,1,36,100);gc_rng=varying_seed();uint32_t oldrng=gc_rng;gcp_state_t history=gcp;
 opportunity();Q(!gcp_admit(0,1,72,100)&&gc_rng==next_ref(oldrng)&&!memcmp(&history,&gcp,sizeof history)&&ga.attempts==1);Q(!gcp_admit(0,1,72,100)&&gc_rng==next_ref(oldrng)&&ga.attempts==1);midi_event(0x80,1,36,0);free_storm();
 /* Capacity refusal is before the new draw; four requests remain the cap. */
 release_start(V_POLY);c=ga.config;c.chaos=0;Q(ga_configure(&c));for(unsigned i=0;i<4;i++){opportunity();Q(ga_admit(i,60,100));}c.chaos=127;Q(ga_configure(&c));oldrng=gc_rng;history=gcp;opportunity();Q(!gcp_admit(0,1,72,100)&&gc_rng==oldrng&&count_storm()==4&&!memcmp(&history,&gcp,sizeof history));free_storm();
 /* Probability/participation suppression draws nothing. Target mute is
  * verified by allocator preflight after the one permitted candidate draw. */
 for(unsigned rule=0;rule<7;rule++){
  release_start(V_POLY);c=ga.config;c.chaos=127;c.energy=127;c.link[0]=127;
  if(rule==0)c.energy=0;if(rule==1)c.link[0]=0;if(rule==2)c.focus[1]=0;if(rule==3)c.mask&=~1u;if(rule==4)c.mask&=~2u;if(rule==5)trk[1].p[P_MUTE]=1;
  if(rule==6){c.motion=127;gm_phase=0;}Q(ga_configure(&c));oldrng=gc_rng;opportunity();midi_event(0x90,0,60,100);Q(!ga.accepted&&gc_rng==(rule==5?next_ref(oldrng):oldrng)&&!gcp.valid);trk[1].p[P_MUTE]=0;free_storm();
 }
 /* Ordinary edits retain all three state domains; zero freezes private RNG. */
 release_start(V_POLY);Q(gh_request_on());render(1);opportunity();midi_event(0x90,0,60,100);midi_event(0x80,0,60,0);Q(gh.valid==1);gh_seed_t seed=gh.seed[0];history=gcp;gc_rng=567;gm_phase=77;
 for(unsigned depth=0;depth<128;depth++){c=ga.config;c.chaos=depth;Q(ga_configure(&c)&&gc_rng==567&&gm_phase==77&&!memcmp(&seed,&gh.seed[0],sizeof seed)&&!memcmp(&history,&gcp,sizeof history));}free_storm();
 for(unsigned reset=0;reset<6;reset++){
  release_start(V_POLY);c=ga.config;c.chaos=127;Q(ga_configure(&c));gc_rng=567;
  if(reset==0)ga_stop();if(reset==1)panic_req=15;if(reset==2)midi_in_overflow=1;
  if(reset==3){static project_t project;project_capture(&project);Q(!project_restore_runtime(&project));}
  if(reset==4)trk[1].p[P_VOICE]=V_MONO;if(reset==5)trk[1].eng_req=ENGI_SAMPLE;
  render(1);Q(gc_rng==GC_INITIAL&&ga.config.chaos==127);if(reset==4)trk[1].p[P_VOICE]=V_POLY;free_storm();
 }
 printf("CHAOS actual checks=%u RNG=%zu config=%zu GA=%zu PASS\n",checks,sizeof gc_rng,sizeof(ga_config_t),sizeof ga);return 0;
}
