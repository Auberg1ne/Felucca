/* SPDX-License-Identifier: GPL-3.0-only */
#include "morph_ui_no_main.h"
static void score_page(void){ui.home=0;ui.page=storm_page(GR_STORM_SEQUENCE);ui.force=1;}
static void edit_step(unsigned index)
{score_page();turn(EN_K1,(int)index-(int)g2_ui.sequence_selection);turn(EN_K4,1);Q(cur_page()->graph==GR_STORM_STEP_EDIT);}
static void accept(void){render(1);sync_status();Q(!g2_ui.memory_pending&&g2_ui.memory_notice==GB_OK);}
int main(int argc,char**argv)
{
 Q(argc==2);ui_setup();gy_reset(1);memset(&gb,0,sizeof gb);sync_status();score_page();shot(argv[1],"sequence-cold-empty");
 edit_step(0);turn(EN_K1,1);Q(g2_ui.memory_pending&&!gy.edit[0].action);accept();Q(gy.edit[0].action==GY_WAIT&&!ga.config.duration&&g2_ui.desired.duration==FS/4&&!ga.command&&!gy.active);shot(argv[1],"step-wait-cold");
 ui.page=storm_page(GR_STORM);turn(EN_K1,1);flush_controls();sync_status();Q(ga.state==GA_PLAYING&&gy.edit[0].action==GY_WAIT);
 memory_page();turn(EN_K2,1);accept();Q(gb.valid==1);ui.page=storm_page(GR_STORM_CONDUCTOR);turn(EN_K1,60);turn(EN_K2,80);turn(EN_K3,96);turn(EN_K4,127);flush_controls();sync_status();memory_page();turn(EN_K1,1);turn(EN_K2,1);accept();Q(gb.valid==3);ga_config_t a=gb.slot[0],b=gb.slot[1];
 edit_step(0);turn(EN_K1,1);accept();Q(gy.edit[0].action==GY_RECALL);edit_step(1);turn(EN_K1,3);accept();Q(gy.edit[1].action==GY_MORPH&&gy.edit[1].a==0&&gy.edit[1].b==1);shot(argv[1],"step-morph");
 edit_step(2);turn(EN_K1,4);accept();turn(EN_K2,1);accept();turn(EN_K4,1);accept();Q(gy.edit[2].action==GY_GESTURE&&gy.edit[2].a==2&&gy.edit[2].duration==1);shot(argv[1],"step-gesture");
 edit_step(4);turn(EN_K1,1);accept();turn(EN_K4,2);accept();Q(gy.edit[4].duration==2);score_page();shot(argv[1],"sequence-edited");
 turn(EN_K2,1);Q(g2_ui.memory_pending&&!gy.active&&g2_ui.morph_context);shot(argv[1],"sequence-pending");accept();Q(gy.active&&gy.cursor==0&&g2_config_equal(&ga.config,&a));shot(argv[1],"sequence-recall");
 render(gy.left);Q(gy.cursor==1&&gx.active&&g2_config_equal(&ga.config,&a));sync_status();edit_step(1);turn(EN_K1,-3);accept();Q(gy.edit[1].action==GY_EMPTY&&gy.run[1].action==GY_MORPH);memory_page();turn(EN_K4,1);turn(EN_K4,-1);accept();Q(gb.valid==1&&gy.active&&g2_config_equal(&gy.memory[1],&b));score_page();shot(argv[1],"sequence-latched-versus-edit");
 ui.msg_t=ui.layer=0;ui.msg2[0]=0;ui.hot_t=ui.bpm_t=0;memset(ui.roll,0,sizeof ui.roll);ui.force=1;ui_draw_page(0);
 for(unsigned n=0;n<100;n++){render(1);sync_status();ui.force=0;counts();ui_draw_page(0);Q(!a41_blits&&!a41_fills&&!a41_syncs);}Q(gy.cursor==1&&gy.active);
 render(gy.left);Q(gy.cursor==2&&!gx.active&&ge.id==2&&g2_config_equal(&ga.config,&b));sync_status();score_page();shot(argv[1],"sequence-gesture");turn(EN_K3,1);accept();Q(gy.mode==1&&!gy.loop);shot(argv[1],"sequence-next-loop");
 ui.page=storm_page(GR_STORM_GESTURES);g2_ui.gesture_selection=2;turn(EN_K2,1);render(1);sync_status();Q(ge.id==3&&gy.active);score_page();turn(EN_K2,-1);accept();Q(!gy.active&&ge.id==3);shot(argv[1],"sequence-stopped-overlay-retained");
 turn(EN_K2,1);accept();Q(gy.active&&gy.loop);morph_page();turn(EN_K4,1);render(1);sync_status();Q(gb.result==GB_BUSY&&gy.active);score_page();shot(argv[1],"sequence-live-morph-refused");
 ga_config_t current=ga.config;ui.page=storm_page(GR_STORM_CONDUCTOR);turn(EN_K1,-7);Q(g2_ui.memory_pending);turn(EN_K2,1);Q(g2_ui.memory_notice==GB_BUSY);render(1);sync_status();Q(!gy.active&&ga.config.energy==clamp(current.energy-7,0,127)&&ga.config.motion==current.motion);
 score_page();turn(EN_K2,1);accept();Q(gy.active);press(B_EDIT);Q(!g2_page(cur_page()));turn(EN_K2,1);render(8);Q(gy.active);score_page();sync_status();
 /* Pending old score edits cannot cross project restoration. */
 edit_step(0);turn(EN_K4,1);Q(g2_ui.memory_pending);static project_t p;project_capture(&p);Q(!project_restore_runtime(&p));render(1);sync_status();Q(!gy.active&&!g2_ui.memory_pending);for(unsigned n=0;n<8;n++)Q(!gy.edit[n].action);render(256);Q(!gy.active);score_page();shot(argv[1],"sequence-project-cleared");
 uint32_t gen=g2_ui.view.memory_generation;g2_ui.view.memory_generation=gen-1;edit_step(0);turn(EN_K1,1);Q(g2_ui.memory_notice==GB_STALE&&!g2_ui.memory_pending);g2_ui.view.memory_generation=gen;sync_status();
 g2_ui.view.ms=fm1_ms-1001;score_page();shot(argv[1],"sequence-stale");close_all();
 printf("SEQUENCE UI checks=%u cold editing/PLAY, cells, action refs, immutable active/edit display,100 cached evolving snapshots, live overrides, BUSY, navigation and project fencing PASS\n",checks);return 0;
}
