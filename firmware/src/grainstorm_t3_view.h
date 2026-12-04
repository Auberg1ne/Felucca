/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_TARGET_T3
#include "grainstorm_t3_format.h"
static uint32_t t3_home_visible,t3_draw_ms;
static void draw_t3_home(uint32_t now)
{
    if(t3_home_visible && now-t3_draw_ms<500u)return;
    t3_draw_ms=now;t3_home_visible=1;
    /* Auto-rotating numerical pages; no key/encoder assignments are changed. */
#if FELUCCA_PB_M1
    unsigned page=(now/6000u)%5u;
#else
    unsigned page=(now/6000u)%3u;
#endif
    lcd_fill(0,0,240,240,T_BG);
    for(unsigned row=0;row<14;row++) {
        char label[24],value[24];
        t3_line(&fm1_t3_view,now,page,row,label,value);
        cv_begin(224,AF_S.h,T_BG);
        cv_text(0,0,&AF_S,label,T_TEXT);
        cv_text(224-text_w(&AF_S,value),0,&AF_S,value,T_THEME);
        cv_blit(8,1+16*row);lcd_sync();
    }
    ui.force=0;
}
#endif
