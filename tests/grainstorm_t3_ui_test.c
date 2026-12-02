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
#include <assert.h>
static uint64_t image_hash(void)
{uint64_t h=0;for(unsigned i=0;i<240*240;i++)h=h*33+host_screen[i];return h;}
int main(int argc,char **argv)
{
    (void)argc;(void)argv;ui_power_on();ui.home=1;ui.menu=0;ui.force=1;
#if FELUCCA_TARGET_T3
    memset(&fm1_t3_view,0,sizeof fm1_t3_view);
    for(unsigned scenario=0;scenario<5;scenario++) {
        t3_view_t *v=&fm1_t3_view;
        if(scenario==1){
            v->available=1;memset(&v->packet,255,sizeof v->packet);v->packet.ms=0;
            v->packet.t1_available=1;v->packet.phase=12;v->packet.done=1;v->packet.seen=7;
            v->packet.c1_available=1;v->packet.c1_on=1;v->packet.c1_gave_up=2;
            v->packet.timing.receipt_valid=1;v->packet.timing.calibration_valid=0;
        }
        if(scenario==2){v->packet.t1_available=1;v->packet.phase=13;v->packet.done=1;v->packet.failures=0;v->packet.owner=1;}
        if(scenario==3){v->packet.phase=10;v->packet.done=0;v->packet.owner=2;}
        for(unsigned page=0;page<3;page++) {
            uint32_t now=page*6000;char label[24],value[24];
            v->packet.ms=scenario==4?now-2000:now;
            for(unsigned row=0;row<14;row++) {
                t3_line(v,now,page,row,label,value);
                assert(text_w(&AF_S,label)+8+text_w(&AF_S,value)<=224);
                assert(1+16*row+AF_S.h<=240);
            }
            t3_home_visible=0;draw_t3_home(now);
            uint64_t h=image_hash();draw_t3_home(now+1);assert(image_hash()==h);
            printf("T3 UI %u/%u %016llx\n",scenario,page,(unsigned long long)h);
            if(argc>1){char path[512];snprintf(path,sizeof path,"%s/t3-%u-%u.rgb565",argv[1],scenario,page);FILE*f=fopen(path,"wb");assert(f);assert(fwrite(host_screen,sizeof host_screen,1,f)==1);fclose(f);}
        }
    }
    /* Real HOME dispatch and normal menu priority. No new input assignments. */
    ui.home=1;ui.menu=0;ui.layer=0;ui.confirm=0;ui.uboot=0;ui.force=1;
    ui.hot_t=ui.bpm_t=ui.help_t=ui.msg_t=2;
    t3_home_visible=0;ui_draw_page(0);assert(t3_home_visible);
    assert(ui.hot_t==1&&ui.bpm_t==1&&ui.help_t==1&&ui.msg_t==1);
    str_cpy(ui.msg2,"QUEUED",sizeof ui.msg2);ui_draw_page(0);
    assert(ui.msg_t==60&&!ui.msg2[0]&&str_eq(ui.msg,"QUEUED"));
    ui.home=0;ui.page=page_first(FAM_EDIT);ui.force=1;ui_draw_page(0);assert(!t3_home_visible);
    printf("T3 UI PASS state=%zu\n",sizeof(t3_home_visible)+sizeof(t3_draw_ms));
#else
    ui_draw();printf("HOME off %016llx\n",(unsigned long long)image_hash());
#endif
}
