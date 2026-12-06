/* SPDX-License-Identifier: GPL-3.0-only */
#include "release_no_main.h"
static void configure(unsigned source,unsigned mode,int interval)
{ga_config_t c=ga.config;c.relation[source]=(uint8_t)mode;c.interval[source]=(int8_t)interval;Q(ga_configure(&c));}
static unsigned actual(unsigned source,unsigned pitch)
{
 opportunity();unsigned count=ga.accepted;Q(gcp_admit(source,ga.config.target[source],pitch,100));Q(ga.accepted==count+1);
 unsigned response=128;
 for(unsigned i=0;i<4;i++)if(ga.note[i].ticket){unsigned id=ga_request(ga.note[i].ticket);Q(id);response=ol_state.request[id-1].root;}
 Q(response<128);render(256);return response;
}
int main(void)
{
 release_start(V_POLY);Q(!gcp.valid);configure(0,GCP_ANSWER,7);Q(gcp_pitch(0,60)==67&&gcp_pitch(0,127)==127);
 ga_config_t c=ga.config,old=ga.config;gcp_state_t history=gcp;c.relation[3]=3;Q(!ga_configure(&c)&&!memcmp(&old,&ga.config,sizeof old)&&!memcmp(&history,&gcp,sizeof gcp));
 c=ga.config;c.interval[2]=-25;Q(!ga_configure(&c)&&!memcmp(&old,&ga.config,sizeof old));close_all();
 /* Actual relationships use the real allocator, ownership ledger and renderer. */
 Q(release_main()==0);
 for(unsigned mode=0;mode<4;mode++)for(unsigned source=0;source<4;source++)for(unsigned target=0;target<4;target++){
  release_start(mode);c=ga.config;c.target[source]=target;c.duration=CTL;Q(ga_configure(&c));configure(source,GCP_ANSWER,7);
  Q(actual(source,60)==67&&!gcp.valid);configure(source,GCP_ANSWER,-24);Q(actual(source,5)==0);close_all();
 }
 release_start(V_POLY);c=ga.config;c.duration=CTL;Q(ga_configure(&c));configure(0,GCP_CONTRAST,7);
 unsigned melody[]={60,64,67,65,65},expected[]={60,56,53,55,55};
 for(unsigned i=0;i<5;i++){Q(actual(0,melody[i])==expected[i]);Q(gcp.source[0]==melody[i]&&gcp.response[0]==expected[i]);}
 history=gcp;ga.window=0;Q(!gcp_admit(0,1,80,100)&&!memcmp(&history,&gcp,sizeof gcp));
 opportunity();ga.config.energy=0;midi_event(0x90,0,72,100);Q(!memcmp(&history,&gcp,sizeof gcp));midi_event(0x80,0,72,0);gp_end();Q(!memcmp(&history,&gcp,sizeof gcp));
 /* Suspend edits retain history; structural edits reset only affected links. */
 c=ga.config;c.energy=0;Q(ga_configure(&c));Q(!memcmp(&history,&gcp,sizeof gcp));trk[0].p[P_MUTE]=1;render(1);Q(!memcmp(&history,&gcp,sizeof gcp));trk[0].p[P_MUTE]=0;
 gp_request_off();gh_request_off();render(1);Q(!memcmp(&history,&gcp,sizeof gcp));
 c.target[0]=2;Q(ga_configure(&c)&&!(gcp.valid&1));configure(0,GCP_CONTRAST,7);Q(actual(0,100)==100);
 c=ga.config;c.mask=14;Q(ga_configure(&c)&&!(gcp.valid&1));c.mask=15;Q(ga_configure(&c));Q(actual(0,100)==100);
 midi_control(0,123,0);Q(!(gcp.valid&1));Q(actual(0,60)==60);ga_stop();Q(!gcp.valid);close_all();
 /* Source histories are independent, including self links and scoped CC cleanup. */
 release_start(V_POLY);c=ga.config;c.duration=CTL;for(unsigned i=0;i<4;i++){c.target[i]=i;c.relation[i]=GCP_CONTRAST;}Q(ga_configure(&c));
 for(unsigned i=0;i<4;i++){Q(actual(i,60+i)==60+i);}Q(gcp.valid==15);gcp_scope(1);Q(gcp.valid==14);close_all();

 /* Actual full STORM capacity refuses without committing melodic history. */
 release_start(V_POLY);c=ga.config;c.duration=4*FS;
 for(unsigned i=0;i<4;i++){c.target[i]=i;c.relation[i]=GCP_CONTRAST;}Q(ga_configure(&c));
 for(unsigned i=0;i<4;i++){opportunity();Q(gcp_admit(i,i,60+i,100));}
 Q(count_storm()==4&&gcp.valid==15);history=gcp;uint64_t before=physical_state();opportunity();Q(!gcp_admit(0,0,72,100)&&!memcmp(&history,&gcp,sizeof gcp)&&physical_state()==before);close_all();
 /* Real project, panic, overflow and domain paths reset committed history. */
 for(unsigned reset=0;reset<4;reset++){
  release_start(V_POLY);c=ga.config;c.duration=CTL;Q(ga_configure(&c));configure(0,GCP_CONTRAST,7);Q(actual(0,60)==60&&gcp.valid);
  if(reset==0){static project_t project;project_capture(&project);Q(!project_restore_runtime(&project));render(1);}
  if(reset==1){panic_req=15;render(1);}
  if(reset==2){midi_in_overflow=1;render(1);}
  if(reset==3){trk[1].p[P_VOICE]=V_MONO;render(1);trk[1].p[P_VOICE]=V_POLY;}
  Q(!gcp.valid);close_all();
 }
 printf("P3 actual counterpoint checks=%u history=%zu config=%zu GA=%zu PASS\n",checks,sizeof gcp,sizeof(ga_config_t),sizeof ga);return 0;
}
