/* SPDX-License-Identifier: GPL-3.0-only */
#include "grainstorm_a2_test.c"
static void counters(void){a41_blits=a41_fills=a41_syncs=a41_pixels=0;host_blit_rows=0;}
static void save_screen(const char*dir,unsigned page,unsigned state)
{char name[512];snprintf(name,sizeof name,"%s/storm-%u-%u.rgb565",dir,page,state);FILE*f=fopen(name,"wb");Q(f);Q(fwrite(host_screen,sizeof host_screen,1,f)==1);fclose(f);}
int main(int argc,char**argv)
{
#ifndef A41_OLD
 Q(a2_main(1,argv)==0);
#endif
 ui_setup();
#ifndef A41_OLD
 a41_check=1;
#endif
 ui.msg_t=ui.layer=0;ui.msg2[0]=0;ui.bpm_t=ui.hot_t=0;memset(ui.roll,0,sizeof ui.roll);
 g2_ui.available=1;g2_ui.view.state=GA_PLAYING;g2_ui.view.ms=fm1_ms;g2_ui.view.config=g2_ui.desired;
 counters();ui.force=1;ui_draw_page(0);unsigned initial=a41_blits;
 counters();fm1_ms+=101;g2_ui.view.ms=fm1_ms;g2_ui.view.serial++;host_fl_begin();ui_draw_page(0);unsigned idle=a41_blits,flashes=host_fl_end(24,240);
 counters();g2_ui.desired.energy++;ui.force=1;host_fl_begin();ui_draw_page(0);unsigned dirty=a41_blits,dirtyflash=host_fl_end(24,240);
 printf("DRAW initial=%u idle=%u idle_flash=%u dirty=%u dirty_flash=%u fills=%u syncs=%u pixels=%u\n",initial,idle,flashes,dirty,dirtyflash,a41_fills,a41_syncs,a41_pixels);
#ifndef A41_OLD
 Q(initial<=3&&idle==0&&flashes==0&&dirty<=3&&dirtyflash==0&&!a41_fills);
 /* Full-speed redraws, not a rate limiter. No wait for a 100ms display slot. */
 for(unsigned k=0;k<256;k++){
  g2_ui.desired.energy=k%128;ui.force=1;counters();host_fl_begin();ui_draw_page(0);Q(a41_blits<=3&&!a41_fills&&host_fl_end(24,240)==0);
  counters();ui_draw_page(0);Q(!a41_blits);
 }
 /* Status changes redraw immediately even without ui.force; serial/age alone
  * do not animate the performance graph or falsely indicate grain activity. */
 for(unsigned state=0;state<6;state++){
  g2_ui.view.state=state;g2_ui.view.ms=fm1_ms;counters();ui_draw_page(0);Q(g2_graph.state==state&&a41_blits<=3);
 }
 fm1_ms+=1001;counters();ui_draw_page(0);Q(g2_graph.state==7&&a41_blits<=3);g2_ui.available=0;ui_draw_page(0);Q(g2_graph.state==6);
 /* Counter-heavy diagnostics remain accessible but never own transport. */
 ui.page=storm_page(GR_STORM_INFO);ga_config_t before=g2_ui.desired;turn(EN_K1,1);Q(g2_config_equal(&before,&g2_ui.desired));
 Q(argc==2);
 for(unsigned page=GR_STORM;page<=GR_STORM_INFO;page++)for(unsigned state=0;state<9;state++){
  ui.page=storm_page(page);ui.force=1;g2_ui.available=state!=6;g2_ui.view.state=state<6?state:UINT32_MAX;g2_ui.view.ms=state==7?fm1_ms-1001:fm1_ms;g2_ui.view.failures=UINT32_MAX;
  g2_ui.desired.energy=state&1?127:0;g2_ui.desired.mask=state==0?0:state==1?5:15;g2_ui.desired.duration=state&1?4*FS:CTL;
  for(unsigned k=0;k<4;k++){g2_ui.desired.target[k]=(k+state)%4;g2_ui.desired.link[k]=state&1?127:0;}
  counters();host_fl_begin();ui_draw_page(0);Q(!a41_fills&&a41_blits<=3&&host_fl_end(24,240)==0);save_screen(argv[1],page-GR_STORM,state);
 }
 /* Positive-probability reciprocal links demonstrate separated arrow lanes.
  * These are controlled layout snapshots, not fabricated acoustic activity. */
 g2_ui.available=1;g2_ui.view.state=GA_PLAYING;g2_ui.view.owner=OW_OWNED;g2_ui.view.ms=fm1_ms;g2_ui.view.failures=0;
 g2_ui.desired.energy=96;g2_ui.desired.mask=15;g2_ui.desired.duration=FS/4;
 for(unsigned k=0;k<4;k++){g2_ui.desired.target[k]=k^1u;g2_ui.desired.link[k]=64;}
 g2_ui.view.config=g2_ui.desired;g2_ui.dirty=g2_ui.play=0;g2_mailbox.ready=0;g2_mailbox.stop_ack=g2_mailbox.stop_req;
 for(unsigned pg=GR_STORM;pg<=GR_STORM_INFO;pg++){ui.page=storm_page(pg);ui.force=1;counters();host_fl_begin();ui_draw_page(0);Q(a41_blits==3&&!a41_fills&&host_fl_end(24,240)==0);save_screen(argv[1],pg-GR_STORM,9);}
 /* Route-specific encoders stay identical; navigation does not touch runtime. */
 ui_setup();g2_play(&g2_ui);flush_controls();Q(ga.state==GA_PLAYING);uint32_t now=ga.now;
 for(unsigned pg=GR_STORM;pg<=GR_STORM_INFO;pg++){ui.page=storm_page(pg);ui.force=1;ui_draw();render(1);Q(ga.state==GA_PLAYING&&ga.now>now);}
 press(B_EDIT);turn(EN_K2,1);render(1);Q(ga.state==GA_PLAYING);g2_stop(&g2_mailbox,&g2_ui);render(1);Q(ga.state==GA_IDLE||ga.state==GA_DRAINING);
 printf("A4.1 checks=%u cache=%zu coherent scenes=40 no preclear; all controls and A2 lifecycle PASS\n",checks,sizeof g2_graph);
#endif
 return 0;
}
