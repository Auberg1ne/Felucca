/* SPDX-License-Identifier: GPL-3.0-only */
#include "release_no_main.h"
int main(void)
{
 for(unsigned source=0;source<4;source++)for(unsigned rule=0;rule<8;rule++){
  release_start(V_POLY);song.sel=source;unsigned target=(source+1)&3u;ga_config_t c=ga.config;c.space=127;c.chaos=127;c.energy=127;c.target[source]=target;
  if(rule==0)c.energy=0;if(rule==1)c.link[source]=0;if(rule==2)c.focus[target]=0;if(rule==3)c.mask&=(uint8_t)~(1u<<source);if(rule==4)c.mask&=(uint8_t)~(1u<<target);if(rule==5)trk[source].p[P_MUTE]=1;if(rule==6)trk[target].p[P_MUTE]=1;
  if(rule==7){c.motion=127;gm_phase=(GM_PERIOD-source*GM_QUARTER)%GM_PERIOD;}
  Q(ga_configure(&c));for(unsigned t=0;t<4;t++)gs.recent[t]=100;gs.hit=0;uint16_t before[4];memcpy(before,gs.recent,sizeof before);uint32_t private_rng=gc_rng;
  opportunity();midi_event(0x90,source,60,100);Q(!ga.accepted&&!gcp.valid&&!gs.hit&&!memcmp(before,gs.recent,sizeof before));if(rule!=5&&rule!=6)Q(gc_rng==private_rng);trk[source].p[P_MUTE]=trk[target].p[P_MUTE]=0;ga.window=0;close_all();
 }
 release_start(V_POLY);ga_config_t c=ga.config;c.space=127;Q(ga_configure(&c));for(unsigned t=0;t<4;t++)gs.recent[t]=6000+t*100;
 for(unsigned edit=0;edit<7;edit++){
  uint16_t before[4];memcpy(before,gs.recent,sizeof before);c=ga.config;
  if(edit==0)c.energy=127;if(edit==1)c.focus[1]=0;if(edit==2)c.link[0]=0;if(edit==3)c.motion=127;if(edit==4)c.chaos=127;if(edit==5)c.target[0]=2;if(edit==6)c.space=32;
  Q(ga_configure(&c)&&!memcmp(before,gs.recent,sizeof before));
 }
 c=ga.config;c.energy=0;Q(ga_configure(&c));uint16_t before[4];memcpy(before,gs.recent,sizeof before);Q(gh_request_on());gp_request_off();render(1);Q(gh.enabled&&!gp.enabled);for(unsigned t=0;t<4;t++)Q(gs.recent[t]==gs_recover(before[t]));uint32_t private_rng=gc_rng;render(1366);for(unsigned t=0;t<4;t++)Q(!gs.recent[t]);Q(gc_rng==private_rng&&!ga.accepted);close_all();
 printf("SPACE composition checks=%u all four sources, mute/mask/ENERGY/LINK/FOCUS/MOTION suppression, macro edits, HOLD/RELEASE recovery and ENERGY0 PASS\n",checks);return 0;
}
