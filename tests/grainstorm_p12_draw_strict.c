/* SPDX-License-Identifier: GPL-3.0-only */
/* UI-only numerical qualification without legacy audio arithmetic exclusions. */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
int main(void)
{
 ui_power_on();ui.home=0;g2_init(&g2_ui);unsigned scenes=0;
 for(unsigned page=0;page<NPAGES;page++)if(g2_page(&PAGES[page]))
  for(unsigned status=0;status<9;status++)for(unsigned mask=0;mask<16;mask++){
   ui.page=page;ui.force=1;fm1_ms=mask&1?UINT32_MAX-7:1007;
   g2_ui.available=status!=6;g2_ui.view.state=status<6?status:UINT32_MAX;g2_ui.view.ms=status==7?fm1_ms-1001:fm1_ms;
   g2_ui.desired.mask=mask;g2_ui.desired.energy=mask&1?127:0;g2_ui.desired.duration=mask&1?4*FS:CTL;
   g2_ui.view.attempts=g2_ui.view.accepted=g2_ui.view.serial=g2_ui.view.failures=UINT32_MAX;
   g2_ui.view.owner=mask%3;g2_ui.view.hold=1u|(mask<<1)|((mask%6)<<5);g2_ui.hold_notice=mask%4;
   for(unsigned t=0;t<4;t++){g2_ui.desired.target[t]=(t+mask)%4;g2_ui.desired.link[t]=mask&1?127:0;}
   ui_draw_page(0);assert(g2_graph.state==g2_status_code(fm1_ms));scenes++;
  }
 printf("P1.2 HOLD UI-only strict ASan/UBSan %u scenes; all masks/pages/statuses, wrap, extremes; no numerical exclusions\n",scenes);return 0;
}
