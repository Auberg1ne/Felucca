/* SPDX-License-Identifier: GPL-3.0-only */
#include "a2_no_main.h"
static void sync_status(void)
{for(unsigned i=0;i<6;i++){g2_ui.poll_ms-=100;g2_poll(&g2_mailbox,&g2_ui,fm1_ms);render(1);}}
static void show_info(void){ui.home=0;ui.page=storm_page(GR_STORM_INFO);ui.force=1;}
static void play(void)
{ui_setup();ui.page=storm_page(GR_STORM);turn(EN_K1,1);flush_controls();sync_status();Q(ga.state==GA_PLAYING);show_info();}
static void counts(void){a41_blits=a41_fills=a41_syncs=a41_pixels=0;host_blit_rows=0;}
static void shot(const char*dir,const char*name)
{char p[512];snprintf(p,sizeof p,"%s/%s.rgb565",dir,name);ui.force=1;a41_check=1;ui_draw_page(0);a41_check=0;FILE*f=fopen(p,"wb");Q(f);Q(fwrite(host_screen,sizeof host_screen,1,f)==1);fclose(f);}
int main(int argc,char**argv)
{
 Q(argc==2);ui_setup();sync_status();show_info();Q(!gh.enabled&&!gh.valid);
 turn(EN_K3,1);Q(!gh.enabled&&g2_hold_code()==8);shot(argv[1],"info-pending");render(1);Q(!gh.enabled&&gh_mail.result==GH_BLOCKED);sync_status();Q(g2_hold_code()==11);shot(argv[1],"info-refused");
 play();turn(EN_K3,1);Q(!gh.enabled&&g2_hold_code()==8);turn(EN_K3,1);render(1);Q(gh.enabled);sync_status();Q(g2_hold_code()==1);uint32_t rng=gh.rng;turn(EN_K3,1);render(1);Q(gh.rng==rng&&gh.enabled);sync_status();
 midi_in_q[mi_w++%MQ]=9u|0x90u<<8|60u<<16|100u<<24;render(1);Q(gh.valid==1&&g2_hold_value(g2_ui.view.hold)==1);sync_status();Q(g2_hold_value(g2_ui.view.hold)==2);midi_event(0x80,0,60,0);
 shot(argv[1],"info-confirmed");
 for(unsigned page=GR_STORM;page<=GR_STORM_L2;page++){ui.page=storm_page(page);shot(argv[1],page==GR_STORM?"storm-confirmed":page==GR_STORM_L1?"links1":"links2");}
 press(B_EDIT);Q(!g2_page(cur_page()));turn(EN_K2,1);render(8);Q(gh.enabled&&gh.valid==1);show_info();sync_status();Q(g2_hold_value(g2_ui.view.hold)==2);
 /* OFF is not lost when the next right gesture receives backpressure. */
 turn(EN_K3,-1);Q(g2_hold_code()==9&&gh.enabled);turn(EN_K3,1);Q(g2_hold_code()==10);render(1);Q(!gh.enabled&&!gh.valid);shot(argv[1],"info-busy");sync_status();Q(g2_hold_code()==0&&!(g2_ui.view.hold&1));render(256);Q(!gh.enabled&&!gh_mail.ready);
 turn(EN_K3,1);render(1);sync_status();Q(gh.enabled&&g2_hold_code()==1);
 /* STOP cancels, including a pending ON; no foreground retry follows it. */
 turn(EN_K3,1);ui.page=storm_page(GR_STORM);turn(EN_K1,-1);show_info();turn(EN_K3,1);render(1);Q(!gh.enabled&&!gh.valid);close_all();sync_status();render(512);Q(!gh.enabled&&!gh_mail.ready);
 play();turn(EN_K3,1);panic_req=15;render(1);sync_status();Q(!gh.enabled&&!gh.valid&&g2_hold_code()==0);close_all();
 play();turn(EN_K3,1);static project_t p;project_capture(&p);Q(!project_restore_runtime(&p));render(1);sync_status();Q(!gh.enabled&&!gh.valid&&g2_hold_code()==0);close_all();
 play();turn(EN_K3,1);render(1);sync_status();trk[1].p[P_VOICE]=V_MONO;render(1);sync_status();Q(!gh.enabled);trk[1].p[P_VOICE]=V_POLY;close_all();
 /* Legacy recovery remains off-only; K4 never publishes HOLD or edits config. */
 ui_setup();show_info();TSEL->p[P_AMODE]=AM_UP;TSEL->p[P_AHOLD]=1;turn(EN_K1,1);turn(EN_K2,1);Q(TSEL->p[P_AMODE]&&TSEL->p[P_AHOLD]);turn(EN_K1,-1);turn(EN_K2,-1);Q(!TSEL->p[P_AMODE]&&!TSEL->p[P_AHOLD]);uint32_t gen=gh_mail.generation;turn(EN_K4,10);Q(gh_mail.generation==gen&&!gh_mail.ready);
 /* Burst gestures/config edits never queue an ON behind the mandatory OFF. */
 play();for(unsigned i=0;i<128;i++){show_info();turn(EN_K3,1);turn(EN_K3,-1);turn(EN_K3,1);ui.page=storm_page(GR_STORM);turn(EN_K2,i&1?1:-1);g2_poll(&g2_mailbox,&g2_ui,fm1_ms);render(1);Q(!gh.enabled&&!gh.valid&&!gh_mail.ready);}sync_status();Q(!gh.enabled);close_all();show_info();
 /* Frozen coherent views exercise all seed counts and command states. */
 sync_status();ui.msg_t=ui.layer=0;ui.msg2[0]=0;ui.bpm_t=ui.hot_t=0;memset(ui.roll,0,sizeof ui.roll);for(unsigned mask=0;mask<16;mask++){g2_ui.view.hold=1u|mask<<1;unsigned n=0;for(unsigned k=0;k<4;k++)n+=mask>>k&1;Q(g2_hold_value(g2_ui.view.hold)==n+1);}
 g2_ui.hold_notice=g2_ui.hold_wait=0;g2_ui.view.hold=1u|7u<<1;g2_ui.view.state=GA_PLAYING;g2_ui.view.ms=fm1_ms;
 ui.page=storm_page(GR_STORM);shot(argv[1],"storm-three-seeds");counts();fm1_ms+=101;g2_ui.view.ms=fm1_ms;g2_ui.view.serial++;ui.force=0;host_fl_begin();ui_draw_page(0);Q(!a41_blits&&!a41_fills&&!host_fl_end(24,240));
 show_info();shot(argv[1],"info-three-seeds");counts();fm1_ms+=101;g2_ui.view.ms=fm1_ms;g2_ui.view.serial++;ui.force=0;ui_draw_page(0);Q(!a41_blits&&!a41_fills);
 fm1_ms+=1001;counts();ui_draw_page(0);Q(g2_hold_code()==7&&a41_blits<=3);shot(argv[1],"info-stale");
 /* Rendering must not consume or mutate mutable C0 runtime state. */
 uint8_t before[sizeof gh];memcpy(before,&gh,sizeof gh);uint32_t seed=mod_seed;g2_ui.view.ms=fm1_ms;ui.force=0;ui_draw_page(0);for(unsigned i=0;i<1000;i++){g2_ui.view.serial++;g2_ui.view.ms=fm1_ms;ui.force=0;counts();ui_draw_page(0);Q(!a41_blits);}Q(!memcmp(before,&gh,sizeof gh)&&mod_seed==seed);

 play();show_info();turn(EN_K4,1);Q(!gp.enabled&&g2_release_code()==8);shot(argv[1],"release-pending");render(1);sync_status();Q(gp.enabled&&g2_release_code()==1);shot(argv[1],"release-confirmed");
 turn(EN_K4,-1);Q(gp.enabled&&g2_release_code()==9);turn(EN_K4,1);Q(g2_release_code()==10);render(1);sync_status();Q(!gp.enabled&&g2_release_code()==0);shot(argv[1],"release-off");
 turn(EN_K4,1);render(1);sync_status();Q(gp.enabled);press(B_EDIT);Q(!g2_page(cur_page()));turn(EN_K2,1);render(8);Q(gp.enabled);show_info();
 ui.page=storm_page(GR_STORM);turn(EN_K1,-1);render(1);sync_status();Q(!gp.enabled);close_all();show_info();sync_status();
 g2_ui.release_notice=g2_ui.release_wait=0;g2_ui.view.release=1;g2_ui.view.ms=fm1_ms;ui.msg_t=ui.layer=0;ui.msg2[0]=0;ui.bpm_t=ui.hot_t=0;memset(ui.roll,0,sizeof ui.roll);shot(argv[1],"release-stable");
 for(unsigned k=0;k<1000;k++){g2_ui.view.serial++;g2_ui.view.ms=fm1_ms;ui.force=0;counts();ui_draw_page(0);Q(!a41_blits);}

 play();ui.page=storm_page(GR_STORM_REL);Q(g2_page(cur_page()));
 Q(g2_ui.desired.interval[0]==7&&ga.config.relation[0]==GCP_FOLLOW);turn(EN_K2,1);Q(g2_ui.desired.relation[0]==GCP_ANSWER&&ga.config.relation[0]==GCP_FOLLOW);flush_controls();sync_status();Q(ga.config.relation[0]==GCP_ANSWER);shot(argv[1],"relation-answer");
 turn(EN_K3,-4000);flush_controls();sync_status();Q(ga.config.interval[0]==-24);shot(argv[1],"relation-low");turn(EN_K3,4000);flush_controls();Q(ga.config.interval[0]==24);
 ga_config_t same=g2_ui.desired;turn(EN_K4,1);Q(!memcmp(&same,&g2_ui.desired,sizeof same));
 turn(EN_K2,1);flush_controls();sync_status();Q(ga.config.relation[0]==GCP_CONTRAST);shot(argv[1],"relation-contrast");
 for(unsigned source=1;source<4;source++){turn(EN_K1,1);Q(g2_ui.relation_source==source);turn(EN_K2,1);turn(EN_K3,-3);flush_controls();sync_status();Q(ga.config.relation[source]==GCP_ANSWER&&ga.config.interval[source]==4);}
 shot(argv[1],"relation-four-sources");
 for(unsigned k=0;k<256;k++){turn(EN_K3,k&1?1:-1);g2_poll(&g2_mailbox,&g2_ui,fm1_ms);render(1);Q(ga.state==GA_PLAYING&&!ga.failures);}flush_controls();sync_status();
 press(B_EDIT);Q(!g2_page(cur_page()));turn(EN_K2,1);render(8);Q(ga.state==GA_PLAYING);ui.page=storm_page(GR_STORM_REL);sync_status();
 ui.msg_t=ui.layer=0;ui.msg2[0]=0;ui.bpm_t=ui.hot_t=0;memset(ui.roll,0,sizeof ui.roll);shot(argv[1],"relation-stable");
 for(unsigned k=0;k<1000;k++){g2_ui.view.serial++;g2_ui.view.ms=fm1_ms;ui.force=0;counts();ui_draw_page(0);Q(!a41_blits);}
 ui.page=storm_page(GR_STORM);turn(EN_K1,-1);render(1);Q(!gcp.valid);close_all();

 play();ui.page=storm_page(GR_STORM_FOCUS);Q(g2_page(cur_page()));
 turn(EN_K1,-4000);Q(g2_ui.desired.focus[0]==0&&ga.config.focus[0]==127);shot(argv[1],"focus-pending");flush_controls();sync_status();Q(ga.config.focus[0]==0);shot(argv[1],"focus-zero");
 turn(EN_K2,-63);turn(EN_K3,4000);turn(EN_K4,-28);flush_controls();sync_status();Q(ga.config.focus[1]==64&&ga.config.focus[2]==127&&ga.config.focus[3]==99);shot(argv[1],"focus-mixed");
 for(unsigned k=0;k<256;k++){turn(EN_K1+k%4,k&1?1:-1);g2_poll(&g2_mailbox,&g2_ui,fm1_ms);render(1);Q(ga.state==GA_PLAYING);}flush_controls();sync_status();
 press(B_EDIT);Q(!g2_page(cur_page()));turn(EN_K2,1);render(8);Q(ga.state==GA_PLAYING);ui.page=storm_page(GR_STORM_FOCUS);sync_status();
 ui.msg_t=ui.layer=0;ui.msg2[0]=0;ui.bpm_t=ui.hot_t=0;memset(ui.roll,0,sizeof ui.roll);shot(argv[1],"focus-stable");
 for(unsigned k=0;k<1000;k++){g2_ui.view.serial++;g2_ui.view.ms=fm1_ms;ui.force=0;counts();ui_draw_page(0);Q(!a41_blits);}
 ui.page=storm_page(GR_STORM);turn(EN_K1,-1);render(1);close_all();
 play();ui.page=storm_page(GR_STORM_CONDUCTOR);Q(g2_page(cur_page()));
 Q(!ga.config.motion);turn(EN_K2,64);Q(g2_ui.desired.motion==64&&!ga.config.motion);shot(argv[1],"motion-pending");flush_controls();sync_status();Q(ga.config.motion==64);shot(argv[1],"motion-64");
 turn(EN_K1,-4000);turn(EN_K1,64);flush_controls();sync_status();Q(ga.config.energy==64);ga_config_t unchanged=g2_ui.desired;turn(EN_K4,-100);Q(!memcmp(&unchanged,&g2_ui.desired,sizeof unchanged));
 turn(EN_K2,4000);flush_controls();sync_status();Q(ga.config.motion==127);shot(argv[1],"motion-127");
 press(B_EDIT);Q(!g2_page(cur_page()));turn(EN_K2,1);render(8);Q(ga.state==GA_PLAYING&&ga.config.motion==127);ui.page=storm_page(GR_STORM_CONDUCTOR);sync_status();
 ui.msg_t=ui.layer=0;ui.msg2[0]=0;ui.bpm_t=ui.hot_t=0;memset(ui.roll,0,sizeof ui.roll);shot(argv[1],"motion-stable");
 uint32_t phase=gm_phase;for(unsigned k=0;k<1000;k++){render(1);sync_status();g2_ui.view.ms=fm1_ms;ui.force=0;counts();ui_draw_page(0);Q(!a41_blits);}Q(gm_phase!=phase);
 turn(EN_K2,-4000);flush_controls();sync_status();Q(!ga.config.motion);shot(argv[1],"motion-zero");ui.page=storm_page(GR_STORM);turn(EN_K1,-1);render(1);close_all();
 play();ui.page=storm_page(GR_STORM_CONDUCTOR);Q(!ga.config.chaos);uint32_t private_rng=gc_rng;
 turn(EN_K3,32);Q(g2_ui.desired.chaos==32&&!ga.config.chaos&&gc_rng==private_rng);shot(argv[1],"chaos-pending");flush_controls();sync_status();Q(ga.config.chaos==32);shot(argv[1],"chaos-32");
 turn(EN_K3,32);flush_controls();sync_status();Q(ga.config.chaos==64);shot(argv[1],"chaos-64");turn(EN_K3,4000);flush_controls();sync_status();Q(ga.config.chaos==127);shot(argv[1],"chaos-127");
 ga_config_t exact=g2_ui.desired;turn(EN_K4,-4000);Q(!memcmp(&exact,&g2_ui.desired,sizeof exact));press(B_EDIT);Q(!g2_page(cur_page()));turn(EN_K2,1);render(8);Q(ga.state==GA_PLAYING&&ga.config.chaos==127);ui.page=storm_page(GR_STORM_CONDUCTOR);sync_status();
 ui.msg_t=ui.layer=0;ui.msg2[0]=0;ui.bpm_t=ui.hot_t=0;memset(ui.roll,0,sizeof ui.roll);shot(argv[1],"chaos-stable");
 for(unsigned k=0;k<1000;k++){render(1);sync_status();ui.force=0;counts();ui_draw_page(0);Q(!a41_blits);}Q(gc_rng==private_rng);
 turn(EN_K3,-4000);flush_controls();sync_status();Q(!ga.config.chaos);shot(argv[1],"chaos-zero");ui.page=storm_page(GR_STORM);turn(EN_K1,-1);render(1);close_all();
 play();ui.page=storm_page(GR_STORM_CONDUCTOR);Q(!ga.config.space);
 turn(EN_K4,32);Q(g2_ui.desired.space==32&&!ga.config.space);shot(argv[1],"space-pending");flush_controls();sync_status();Q(ga.config.space==32);shot(argv[1],"space-32");
 turn(EN_K4,32);flush_controls();sync_status();Q(ga.config.space==64);shot(argv[1],"space-64");turn(EN_K4,4000);flush_controls();sync_status();Q(ga.config.space==127);shot(argv[1],"space-127");
 press(B_EDIT);Q(!g2_page(cur_page()));turn(EN_K2,1);render(8);Q(ga.state==GA_PLAYING&&ga.config.space==127);ui.page=storm_page(GR_STORM_CONDUCTOR);sync_status();
 ui.msg_t=ui.layer=0;ui.msg2[0]=0;ui.bpm_t=ui.hot_t=0;memset(ui.roll,0,sizeof ui.roll);shot(argv[1],"space-stable");
 /* Host test injects local history only; renderer never reads or depicts it. */
 gs.recent[0]=GS_RECENT;gs.hit=0;for(unsigned k=0;k<1000;k++){render(1);sync_status();ui.force=0;counts();ui_draw_page(0);Q(!a41_blits);}Q(!gs.recent[0]);
 for(unsigned k=0;k<128;k++){turn(EN_K4,k&1?5:-5);g2_poll(&g2_mailbox,&g2_ui,fm1_ms);render(1);Q(ga.state==GA_PLAYING&&!ga.failures);}flush_controls();sync_status();
 turn(EN_K1,4000);turn(EN_K2,4000);turn(EN_K3,4000);turn(EN_K4,4000);flush_controls();sync_status();shot(argv[1],"space-all-127");Q(ga.config.energy==127&&ga.config.motion==127&&ga.config.chaos==127&&ga.config.space==127);
 turn(EN_K4,-4000);flush_controls();sync_status();Q(!ga.config.space);shot(argv[1],"space-zero");ui.page=storm_page(GR_STORM);turn(EN_K1,-1);render(1);close_all();
 play();ui.page=storm_page(GR_STORM_GESTURES);Q(g2_page(cur_page())&&!ge.id&&!ge_mail.ready);
 turn(EN_K1,2);Q(g2_ui.gesture_selection==2&&!ge.id&&!ge_mail.ready);ga_config_t gesture_config=g2_ui.desired;turn(EN_K3,4000);turn(EN_K4,-4000);Q(!memcmp(&gesture_config,&g2_ui.desired,sizeof gesture_config));
 turn(EN_K2,1);Q(!ge.id&&ge_mail.ready);shot(argv[1],"gesture-pending");render(1);sync_status();Q(ge.id==3&&(g2_ui.view.conduct&7u)==3);shot(argv[1],"gesture-rise-attack");
 unsigned effective=GE_ENERGY;for(unsigned k=0;k<1000;k++){render(1);g2_ui.poll_ms-=100;g2_poll(&g2_mailbox,&g2_ui,fm1_ms);ui.force=0;counts();ui_draw_page(0);Q(!a41_blits);}Q(GE_ENERGY!=effective&&ge.phase==GE_ATTACK);
 press(B_EDIT);Q(!g2_page(cur_page()));turn(EN_K2,1);render(8);Q(ge.id==3);
 unsigned seen_gestures=0;press(B_ARP);for(unsigned n=0;n<NPAGES*2;n++){open_family(FAM_ARP);Q(page_visible(ui.page)&&cur_page()->fam==FAM_ARP&&cur_page()->graph!=GR_ARP);seen_gestures+=cur_page()->graph==GR_STORM_GESTURES;render(1);Q(ge.id==3);}Q(seen_gestures);
 ui.page=storm_page(GR_STORM_CONDUCTOR);turn(EN_K1,-4000);flush_controls();sync_status();Q(!ga.config.energy&&GE_ENERGY>0&&ge.id==3);shot(argv[1],"conductor-base-rise");
 ui.page=storm_page(GR_STORM_GESTURES);turn(EN_K1,4000);Q(g2_ui.gesture_selection==5&&ge.id==3);turn(EN_K2,1);turn(EN_K2,1);Q(g2_ui.gesture_notice==GE_BUSY);shot(argv[1],"gesture-busy");render(1);sync_status();Q(ge.id==6);shot(argv[1],"gesture-dissolve");
 turn(EN_K2,-1);turn(EN_K2,-1);render(1);sync_status();Q(ge.phase==GE_RETURN&&ge.cancelling);shot(argv[1],"gesture-cancel-return");render(GE_BLOCKS(250));sync_status();Q(!ge.id);shot(argv[1],"gesture-idle");
 turn(EN_K1,-4000);turn(EN_K2,1);render(1);sync_status();Q(ge.id==1);render(GE_SPEC[0].attack);sync_status();Q(ge.phase==GE_HOLD);shot(argv[1],"gesture-gather-hold");
 for(unsigned which=0;which<3;which++){unsigned id=which==0?2:which==1?4:5;turn(EN_K1,(int)id-1-(int)g2_ui.gesture_selection);turn(EN_K2,1);render(1);sync_status();Q(ge.id==id);shot(argv[1],id==2?"gesture-scatter":id==4?"gesture-suspend":"gesture-break");}
 ui.page=storm_page(GR_STORM);turn(EN_K1,-1);render(1);close_all();sync_status();ui.page=storm_page(GR_STORM_GESTURES);turn(EN_K2,1);render(1);sync_status();Q(!ge.id&&ge_mail.result==GE_BLOCKED);shot(argv[1],"gesture-refused");
 fm1_ms+=1001;shot(argv[1],"gesture-stale");
 sync_status();g2_ui.gesture_wait=0;uint32_t status_word=g2_ui.view.conduct;g2_ui.view.conduct|=1u<<12;Q(!strcmp(ge_command_name(GA_PLAYING),"COMMAND PENDING"));g2_ui.view.conduct=status_word;
 ge_mail.generation=UINT32_MAX;turn(EN_K2,1);Q(g2_ui.gesture_notice==GE_EXHAUSTED&&!ge_mail.ready);shot(argv[1],"gesture-exhausted");
 printf("P5 actual gesture controls: select-only, TRIGGER/CANCEL/BUSY/refusal, confirmed phase, navigation/base editing, 1000 effective-only updates without redraw PASS\n");
 printf("P4.6 SPACE actual K4, clamps/pending/applied, all four macros, navigation, rapid edits, 1000 recovery-only frames without redraw PASS\n");
 printf("P4.4 CHAOS actual K3/encoder, pending/applied, clamps, legacy controls, navigation, 1000 no-op frames without redraw PASS\n");
 printf("P4.2 MOTION actual controls, pending/confirmed, legacy controls, navigation, 1000 phase-only frames without redraw PASS\n");
 printf("P4 FOCUS actual encoder, confirmed/pending, navigation and idle redraw PASS\n");
 printf("P3 RELATION actual controls, atomic configuration, navigation, 1000 idle serial frames PASS\n");
 printf("P2 RELEASE UI coherent control, STOP, navigation, 1000 idle serial frames PASS\n");
 printf("P1.2 UI checks=%u status=%zu mailbox=%zu foreground=%zu graph=%zu; idle transfers=0, 1000 serial-only frames=0 PASS\n",checks,sizeof(g2_status_t),sizeof(g2_mailbox),sizeof(g2_ui),sizeof(g2_graph));return 0;
}
