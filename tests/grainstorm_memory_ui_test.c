/* SPDX-License-Identifier: GPL-3.0-only */
#include "conduct_ui_no_main.h"
static void memory_page(void){ui.home=0;ui.page=storm_page(GR_STORM_MEMORY);ui.force=1;}
int main(int argc,char**argv)
{
 Q(argc==2);ui_setup();memset(&gb,0,sizeof gb);sync_status();memory_page();shot(argv[1],"memory-empty");
 turn(EN_K2,1);Q(g2_ui.memory_pending&&!gb.valid);render(1);sync_status();Q(!gb.valid&&g2_ui.memory_notice==GB_BLOCKED);shot(argv[1],"memory-unconfigured");
 memset(&gb,0,sizeof gb);play();sync_status();memory_page();ga_config_t saved=ga.config;
 turn(EN_K2,1);Q(g2_ui.memory_pending&&!gb.valid);shot(argv[1],"memory-pending");render(1);sync_status();Q(gb.valid==1&&g2_ui.memory_notice==GB_OK);shot(argv[1],"memory-stored");
 turn(EN_K1,1);Q(g2_ui.memory_selection==1&&gb.valid==1);turn(EN_K3,1);render(1);sync_status();Q(g2_ui.memory_notice==GB_EMPTY);shot(argv[1],"memory-empty-refused");turn(EN_K1,-1);
 ui.page=storm_page(GR_STORM_CONDUCTOR);turn(EN_K1,7);flush_controls();sync_status();Q(ga.config.energy==saved.energy+7);memory_page();
 turn(EN_K3,1);Q(g2_ui.memory_pending);ui.page=storm_page(GR_STORM_CONDUCTOR);turn(EN_K2,17);turn(EN_K1,1);turn(EN_K1,-1);Q(g2_ui.memory_edits);render(1);sync_status();Q(ga.config.motion==saved.motion+17&&ga.config.energy==saved.energy+7);Q(g2_ui.desired.motion==ga.config.motion);Q(!g2_ui.memory_pending);
 /* The energy edit back to its pre-recall value is still an explicit edit. */
 memory_page();turn(EN_K3,1);render(1);sync_status();Q(ga.config.energy==saved.energy&&ga.config.motion==saved.motion);shot(argv[1],"memory-recalled");
 turn(EN_K4,-1);Q(gb.valid==1);turn(EN_K4,1);Q(g2_ui.memory_clear&&gb.valid==1);shot(argv[1],"memory-clear-armed");turn(EN_K4,-1);Q(g2_ui.memory_pending);render(1);sync_status();Q(!gb.valid&&g2_ui.memory_notice==GB_OK);
 turn(EN_K2,1);turn(EN_K3,1);Q(g2_ui.memory_notice==GB_BUSY&&!strcmp(gb_result_name(GA_PLAYING),"BUSY - NOT QUEUED"));shot(argv[1],"memory-busy");render(1);sync_status();Q(gb.valid==1);
 ui.page=storm_page(GR_STORM);turn(EN_K1,-1);render(1);sync_status();close_all();sync_status();memory_page();Q(ga.state==GA_IDLE);turn(EN_K3,1);render(1);sync_status();Q(g2_ui.memory_notice==GB_OK&&ga.state==GA_IDLE);
 /* Unrelated page has no redraw from a capture acknowledgment alone. */
 ui.page=storm_page(GR_STORM_CONDUCTOR);ui.force=1;ui_draw_page(0);counts();
 Q(gb_send(&g2_mailbox,&g2_ui,GB_CAPTURE,0)==GB_NONE);ui.force=0;ui_draw_page(0);Q(!a41_blits);render(1);sync_status();counts();ui.force=0;ui_draw_page(0);Q(!a41_blits);
 /* Navigation never captures/clears. Every status-only serial update is cached. */
 for(unsigned k=0;k<NPAGES+2;k++){open_family(FAM_ARP);Q(gb.valid==1);}
 memory_page();shot(argv[1],"memory-idle");counts();for(unsigned k=0;k<1000;k++){g2_ui.view.serial++;g2_ui.view.ms=fm1_ms;ui.force=0;ui_draw_page(0);}Q(!a41_blits&&!a41_fills&&!a41_syncs);
 g2_ui.view.ms=fm1_ms-1001;shot(argv[1],"memory-stale");g2_ui.view.ms=fm1_ms;
 printf("MEMORY actual UI checks=%u pending/confirmed, atomic recall, edit reversal, deliberate clear, navigation and1000 cached frames PASS\n",checks);return 0;
}
