/* SPDX-License-Identifier: GPL-3.0-only */
#include "a2_no_main.h"
_Static_assert(P_COUNT==119 && P_AMODE==17 && P_AHOLD==23,"stable legacy IDs");
_Static_assert(sizeof(project_store_t)==3840 && sizeof(up_rec_t)==192,"unchanged storage");
static unsigned legacy(unsigned root){for(unsigned n=0;n<NPAGES;n++)if(PAGES[n].fam==FAM_ARP&&PAGES[n].id[0]==root)return n;Q(0);return 0;}
static void capture(const char*dir,const char*name)
{char p[512];snprintf(p,sizeof p,"%s/%s.rgb565",dir,name);FILE*f=fopen(p,"wb");Q(f);Q(fwrite(host_screen,sizeof host_screen,1,f)==1);fclose(f);}
int main(int argc,char**argv)
{
 Q(argc==2);Q(a2_main(1,argv)==0);ui_setup();
 unsigned arp=legacy(P_AMODE),arp2=legacy(P_ASWING),storm=storm_page(GR_STORM);
 Q(!page_visible(arp)&&!page_visible(arp2)&&page_first(FAM_ARP)==storm);
 for(unsigned mode=0;mode<2;mode++){
  trk[2].p[P_AMODE]=mode?AM_UP:0;trk[2].p[P_AHOLD]=mode;
  ui.home=1;ui.fam_last[FAM_ARP]=0;press(B_ARP);Q(ui.page==storm);
  for(unsigned k=0;k<32;k++){page_turn(1);Q(cur_page()->graph==GR_STORM+(k+1)%4);}
  for(unsigned k=0;k<32;k++){page_turn(-1);Q(cur_page()->graph==GR_STORM+(3-k%4));}
  for(unsigned k=0;k<16;k++){open_family(FAM_ARP);Q(cur_page()->graph==GR_STORM+(k+1)%4);}
  for(unsigned k=0;k<2;k++){
   ui.home=1;ui.fam_last[FAM_ARP]=k?arp2:arp;press(B_ARP);Q(ui.page==storm);
   ui.home=0;ui.page=k?arp2:arp;ui_draw_page(0);Q(ui.page==storm&&g2_graph.page==GR_STORM);
  }
  ui.home=1;ui.fam_last[FAM_ARP]=storm_page(GR_STORM_L1);open_family(FAM_ARP);Q(cur_page()->graph==GR_STORM_L1);
 }
 /* Idle's initial mismatch is intentional: no configuration or PLAY at boot. */
 ui_setup();Q(!ga.config.duration&&!ga.command&&!g2_mailbox.ready&&!g2_ui.dirty);
 poll_status();Q(g2_initial_ready()&&g2_ui.view.state==GA_IDLE&&!ga.config.duration&&!ga.command&&!g2_mailbox.ready);
 char l[24],v[24];g2_line(cur_page(),3,fm1_ms,l,v);Q(!strcmp(v,"CONFIG ON PLAY"));ui.force=1;a41_check=1;ui_draw();a41_check=0;capture(argv[1],"idle-ready");
 turn(EN_K2,1);Q(g2_ui.dirty||g2_mailbox.ready);Q(!g2_initial_ready());flush_controls();poll_status();Q(ga.config.energy==65&&g2_config_equal(&ga.config,&g2_ui.desired));g2_line(cur_page(),3,fm1_ms,l,v);Q(!strcmp(v,"APPLIED"));
 /* Explicit old projects retain ARP/HOLD, and are recoverable entirely on FM1. */
 ui_setup();static project_t p,q;static project_store_t saved;project_capture(&p);
 for(unsigned k=0;k<4;k++){p.t[k].p[P_AMODE]=AM_UP+k;p.t[k].p[P_AHOLD]=1;}
 p.sum=proj_sum(&p);Q(proj_pack(&saved,&p)&&proj_import(&q,&saved,sizeof saved));
 for(unsigned k=0;k<4;k++)Q((unsigned)q.t[k].p[P_AMODE]==AM_UP+k&&q.t[k].p[P_AHOLD]==1);
 Q(!project_restore_runtime(&q));render(3);Q(g2_legacy_mask()==15);
 ui.home=0;ui.page=storm;turn(EN_K1,1);flush_controls();poll_status();Q(ga.state==GA_BLOCKED&&ow_state.state==OW_OFF);ui.force=1;a41_check=1;ui_draw();a41_check=0;capture(argv[1],"legacy-blocked");
 ui.page=storm_page(GR_STORM_INFO);song.sel=0;ui.force=1;a41_check=1;ui_draw();a41_check=0;capture(argv[1],"legacy-info");
 for(unsigned k=0;k<4;k++){
  song.sel=k;int16_t before[P_COUNT];memcpy(before,TSEL->p,sizeof before);uint32_t count=motion.count;
  turn(EN_K1,1);turn(EN_K2,1);Q(TSEL->p[P_AMODE]==before[P_AMODE]&&TSEL->p[P_AHOLD]==1);
  turn(EN_K1,-1);Q(!TSEL->p[P_AMODE]&&TSEL->p[P_AHOLD]==1);turn(EN_K2,-1);Q(!TSEL->p[P_AHOLD]&&motion.count==count);
  before[P_AMODE]=before[P_AHOLD]=0;Q(!memcmp(before,TSEL->p,sizeof before));
 }
 Q(!g2_legacy_mask());render(3);ui.page=storm;turn(EN_K1,1);flush_controls();poll_status();Q(ga.state==GA_PLAYING);
 turn(EN_K1,-1);flush_controls();Q(ga.state==GA_IDLE||ga.state==GA_DRAINING);close_all();
 /* HOLD alone is still incompatible; no bypass of the all-GRAIN/quiet check. */
 ui_setup();TSEL->p[P_AHOLD]=1;g2_play(&g2_ui);flush_controls();Q(ga.state==GA_BLOCKED);ui.page=storm_page(GR_STORM_INFO);turn(EN_K2,-1);render(1);g2_play(&g2_ui);flush_controls();Q(ga.state==GA_PLAYING);g2_stop(&g2_mailbox,&g2_ui);flush_controls();close_all();
 /* Existing latched ARP cleanup occurs only when CPU0 processes the edit. */
 ui_setup();TSEL->p[P_AMODE]=AM_UP;TSEL->p[P_AHOLD]=1;render(1);
 midi_event(0x90,0,60,100);render(FS/4/CTL);midi_event(0x80,0,60,0);Q(TSEL->nheld>0);unsigned latched=TSEL->arp_note;
 ui.page=storm_page(GR_STORM_INFO);turn(EN_K1,-1);turn(EN_K2,-1);Q(TSEL->arp_note==latched);render(2);Q(!TSEL->nheld&&!TSEL->arp_phys&&!TSEL->arp_note);close_all();
 /* Sound loads preserve track settings, rather than silently clearing ARP. */
 ui_setup();TSEL->p[P_AMODE]=AM_DN;TSEL->p[P_AHOLD]=1;apply_preset_to(TSEL,0);Q(TSEL->p[P_AMODE]==AM_DN&&TSEL->p[P_AHOLD]==1);
 unsigned rc=up_store(0,"LEGACY ARP");Q(rc==0||rc==3);Q(up_value(up_rec(0),P_AMODE)==AM_DN&&up_value(up_rec(0),P_AHOLD)==1);
 TSEL->p[P_AMODE]=AM_UP;Q(!up_load(0));Q(TSEL->p[P_AMODE]==AM_UP&&TSEL->p[P_AHOLD]==1);
 Q(!motion_param(P_AMODE)&&!motion_param(P_AHOLD));Q(ml_id(P_AMODE+1)==P_AMODE&&ml_id(P_AHOLD+1)==P_AHOLD);
 Q(g2_legacy_mask()&1);ui.page=storm_page(GR_STORM_INFO);turn(EN_K1,-1);turn(EN_K2,-1);Q(!g2_legacy_mask());
 /* Existing learned CCs remain effective and are not silently erased by recovery. */
 ui_setup();ui.ml.io[0]=0;uint32_t old0=ml_get(0),old1=ml_get(1);
 uint32_t map0=16u|(P_AMODE+1u)<<9,map1=17u|(P_AHOLD+1u)<<9;ml_put(0,map0);ml_put(1,map1);
 midi_event(0xB0,0,16,127);midi_event(0xB0,0,17,127);Q(TSEL->p[P_AMODE]&&TSEL->p[P_AHOLD]&&g2_legacy_mask()==1);
 ui.page=storm_page(GR_STORM_INFO);turn(EN_K1,-1);turn(EN_K2,-1);Q(!g2_legacy_mask()&&ml_get(0)==map0&&ml_get(1)==map1);ml_put(0,old0);ml_put(1,old1);
 printf("A4.2 navigation/recovery/project/preset/initial-state checks=%u; legacy pages=%u,%u STORM=%u; capacities=%u/%u/%u\n",checks,arp,arp2,storm,OL_REQUESTS,OL_COMPONENTS,OL_GROUPS);
 return 0;
}
