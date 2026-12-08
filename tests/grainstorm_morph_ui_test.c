/* SPDX-License-Identifier: GPL-3.0-only */
#include "memory_ui_no_main.h"
static void morph_page(void){ui.home=0;ui.page=storm_page(GR_STORM_MORPH);ui.force=1;}
int main(int argc,char**argv)
{
 Q(argc==2);memset(&gb,0,sizeof gb);gx_cancel();play();sync_status();morph_page();Q(g2_ui.morph_from==0&&g2_ui.morph_to==1&&g2_ui.morph_duration==3);shot(argv[1],"morph-empty");
 turn(EN_K4,1);Q(!gx.active&&g2_ui.memory_pending);render(1);sync_status();Q(!gx.active&&g2_ui.memory_notice==GB_EMPTY);shot(argv[1],"morph-empty-refused");
 ui.page=storm_page(GR_STORM_CONDUCTOR);turn(EN_K1,64);turn(EN_K2,20);flush_controls();sync_status();memory_page();turn(EN_K2,1);render(1);sync_status();Q(gb.valid==1);
 ui.page=storm_page(GR_STORM_CONDUCTOR);turn(EN_K1,63);turn(EN_K2,80);turn(EN_K3,96);turn(EN_K4,127);flush_controls();sync_status();memory_page();turn(EN_K1,1);turn(EN_K2,1);render(1);sync_status();Q(gb.valid==3);ga_config_t a=gb.slot[0],b=gb.slot[1];
 morph_page();turn(EN_K4,1);Q(!gx.active&&g2_ui.morph_context&&g2_ui.memory_pending);shot(argv[1],"morph-pending");render(1);Q(gx.active&&g2_config_equal(&ga.config,&a));sync_status();Q(g2_ui.view.morph&1u);shot(argv[1],"morph-active");
 turn(EN_K1,1);turn(EN_K3,2);Q(g2_ui.morph_from==1&&g2_ui.morph_duration==5&&gx.from==0&&gx.duration==3&&g2_config_equal(&gx.b,&b));shot(argv[1],"morph-next-selection");turn(EN_K4,1);render(1);sync_status();Q(gb.result==GB_BUSY&&gx.active);shot(argv[1],"morph-busy");
 press(B_EDIT);Q(!g2_page(cur_page()));turn(EN_K2,1);render(8);Q(gx.active);morph_page();
 /* Exclude the legitimate transient engine-edit header notice from the idle
  * cache probe; the actual navigation/edit above remains exercised. */
 ui.msg_t=ui.layer=0;ui.msg2[0]=0;ui.bpm_t=ui.hot_t=0;memset(ui.roll,0,sizeof ui.roll);
 /* No redraw solely for new base/time/serial snapshots on this metadata page. */
 ui.force=1;ui_draw_page(0);for(unsigned n=0;n<1000;n++){render(1);sync_status();ui.force=0;counts();ui_draw_page(0);Q(!a41_blits&&!a41_fills&&!a41_syncs);}Q(gx.active);
 render(500);ga_config_t current=ga.config;g2_ui.desired.energy=5; /* deliberately stale foreground */
 ui.page=storm_page(GR_STORM_CONDUCTOR);turn(EN_K1,7);Q(g2_ui.memory_pending&&gx.active);turn(EN_K2,10);Q(g2_ui.memory_notice==GB_BUSY&&g2_mailbox.packet.morph_argument==7);g2_ui.desired=g2_ui.view.config;shot(argv[1],"morph-edit-busy");Q(g2_graph.edit_feedback);render(1);Q(!gx.active&&ga.config.energy==clamp(current.energy+7,0,127)&&ga.config.motion==current.motion&&ga.config.duration==current.duration);sync_status();Q(!g2_ui.morph_context&&g2_config_equal(&g2_ui.desired,&ga.config));
 turn(EN_K2,1);flush_controls();sync_status();Q(ga.config.motion==clamp(current.motion+1,0,127));
 /* Every base encoder field: old P5.1 edit semantics, but applied to the
  * authoritative current base. Both extremes and stale snapshots are covered. */
 for(unsigned field=0;field<26;field++)for(unsigned sign=0;sign<2;sign++){
  morph_page();g2_ui.morph_from=0;g2_ui.morph_to=1;g2_ui.morph_duration=0;turn(EN_K4,1);render(1);sync_status();render(40);Q(gx.active);
  unsigned graph,slot;
  if(field<4){graph=GR_STORM_CONDUCTOR;slot=field;}
  else if(field<8){graph=GR_STORM_FOCUS;slot=field-4;}
  else if(field<16){unsigned source=(field<12?field-8:field-12);graph=source<2?GR_STORM_L1:GR_STORM_L2;slot=(source&1)*2+(field>=12);}
  else if(field<24){graph=GR_STORM_REL;g2_ui.relation_source=(uint8_t)(field<20?field-16:field-20);slot=field<20?1:2;}
  else {graph=GR_STORM;slot=field==24?2:3;}
  ui.page=storm_page(graph);g2_foreground_t saved_ui=g2_ui;g2_ui.desired=ga.config;int steps=sign?4000:-4000;g2_edit_inner(cur_page(),slot,steps);ga_config_t expected=g2_ui.desired;g2_ui=saved_ui;
  turn(EN_K1+slot,steps);Q(g2_ui.memory_pending);render(1);Q(!gx.active&&g2_config_equal(&ga.config,&expected));sync_status();Q(g2_config_equal(&g2_ui.desired,&ga.config));
 }
 /* Completion + refused second START + queued PLAY cannot publish old base. */
 morph_page();g2_ui.morph_from=0;g2_ui.morph_to=1;g2_ui.morph_duration=0;turn(EN_K4,1);render(1);sync_status();render(gx.left-1);Q(gx.active&&gx.left==1);
 turn(EN_K4,1);ui.page=storm_page(GR_STORM);g2_ui.desired.energy=5;turn(EN_K1,1);Q(g2_ui.play&&g2_ui.memory_pending);render(1);Q(!gx.active&&gb.result==GB_BUSY);sync_status();Q(g2_config_equal(&ga.config,&b)&&!g2_ui.play&&!g2_ui.memory_pending);
 morph_page();g2_ui.morph_from=0;g2_ui.morph_to=1;g2_ui.morph_duration=0;turn(EN_K4,1);render(1);sync_status();Q(gx.active);memory_page();turn(EN_K2,1);render(1);sync_status();Q(gx.active&&g2_config_equal(&gx.b,&b));turn(EN_K4,1);turn(EN_K4,-1);render(1);sync_status();Q(gx.active&&gb.valid==1);morph_page();shot(argv[1],"morph-latched-cleared-slot");
 current=ga.config;turn(EN_K4,-1);render(1);Q(!gx.active&&g2_config_equal(&ga.config,&current));sync_status();shot(argv[1],"morph-cancelled");
 /* Explicit PLAY during an evolving base must not apply stale desired. */
 memory_page();turn(EN_K2,1);render(1);sync_status();Q(gb.valid==3);morph_page();turn(EN_K4,1);render(1);sync_status();render(400);current=ga.config;g2_ui.desired.energy=5;ui.page=storm_page(GR_STORM);turn(EN_K1,1);flush_controls();sync_status();Q(!gx.active&&g2_config_equal(&ga.config,&current));
 /* STOP with no pending transaction freezes C0, not the last foreground view. */
 morph_page();turn(EN_K4,1);render(1);sync_status();render(500);current=ga.config;g2_ui.desired.energy=5;ui.page=storm_page(GR_STORM);turn(EN_K1,-1);Q(g2_ui.morph_stop);render(1);sync_status();Q(!gx.active&&!g2_ui.morph_stop&&g2_config_equal(&ga.config,&current));close_all();sync_status();
 /* New explicit PLAY, then an unconsumed START immediately defeated by STOP. */
 ui.page=storm_page(GR_STORM);turn(EN_K1,1);flush_controls();sync_status();
 memory_page();turn(EN_K2,1);render(1);sync_status();Q(gb.valid==3);morph_page();turn(EN_K4,1);ui.page=storm_page(GR_STORM);turn(EN_K1,-1);render(1);sync_status();close_all();sync_status();Q(!gx.active&&!g2_ui.memory_pending&&!g2_ui.morph_context);morph_page();shot(argv[1],"morph-idle");
 g2_ui.view.ms=fm1_ms-1001;shot(argv[1],"morph-stale");
 printf("MORPH actual UI checks=%u endpoints/selections, acknowledged start/refusal,1000 cached evolving-base frames, current-base encoder deltas/BUSY, MEMORY and STOP PASS\n",checks);return 0;
}
