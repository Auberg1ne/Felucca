/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_TARGET_T3
#include "../firmware/hal/fm1_t3.h"
static void fm1_t3_capture(uint32_t now){(void)now;}
#endif
#define UI_TEST_NO_MAIN 1
#ifndef T3_UI_SOURCE
#define T3_UI_SOURCE "ui_test.c"
#endif
#include T3_UI_SOURCE
#include <time.h>
int main(void)
{
    ui_power_on();ui.home=1;ui.force=1;
#if FELUCCA_TARGET_T3
    fm1_t3_view.available=1;fm1_t3_view.packet.t1_available=1;
#endif
    clock_t start=clock();
    for(unsigned i=0;i<1000;i++){
        fm1_ms=i*500;
#if FELUCCA_TARGET_T3
        fm1_t3_view.packet.ms=fm1_ms;
#endif
        ui_draw();
    }
    printf("native 1000 HOME frames %.3f us/frame\n",1e6*(clock()-start)/CLOCKS_PER_SEC/1000);
}
