/* SPDX-License-Identifier: GPL-3.0-only */
#include "morph_ui_no_main.h"
static void scene(const char*dir,const char*name,int save,FILE*stream)
{
 ga_config_t config=ga.config;unsigned rng=ga.rng;g2_status_t view=g2_ui.view;
#if FELUCCA_GRAINSTORM_SEQUENCE
 gy_step_t edit[8],run[8];memcpy(edit,gy.edit,sizeof edit);memcpy(run,gy.run,sizeof run);
#endif
 ui.home=ui.menu=ui.confirm=ui.layer=0;ui.msg_t=ui.hot_t=ui.bpm_t=0;ui.msg2[0]=0;memset(ui.roll,0,sizeof ui.roll);
 ui.force=1;counts();a41_check=1;ui_draw_page(0);a41_check=0;
 printf("DRAW %s %u %u %u %u\n",name,a41_blits,a41_fills,a41_syncs,a41_pixels);
 Q(g2_config_equal(&config,&ga.config)&&rng==ga.rng&&!memcmp(&view,&g2_ui.view,sizeof view));
#if FELUCCA_GRAINSTORM_SEQUENCE
 Q(!memcmp(edit,gy.edit,sizeof edit)&&!memcmp(run,gy.run,sizeof run));
#endif
 if(save){char path[512];snprintf(path,sizeof path,"%s/%s.rgb565",dir,name);FILE*f=fopen(path,"wb");Q(f);Q(fwrite(host_screen,sizeof host_screen,1,f)==1);fclose(f);}
 if(stream)Q(fwrite(host_screen,sizeof host_screen,1,stream)==1);
 ui.force=0;counts();ui_draw_page(0);Q(!a41_blits&&!a41_fills&&!a41_syncs);
}
static void fixture(void)
{
 ui_setup();sync_status();palette_choose(10);g2_init(&g2_ui);
 g2_ui.available=1;g2_ui.view.state=GA_PLAYING;g2_ui.view.ms=fm1_ms;g2_ui.view.config=g2_ui.desired;
 g2_ui.desired.energy=80;g2_ui.desired.mask=15;
 for(unsigned k=0;k<4;k++){g2_ui.desired.target[k]=(k+1)%4;g2_ui.desired.link[k]=32+k*24;}
 g2_ui.view.config=g2_ui.desired;
}

#ifndef U32_NO_MAIN
int main(int argc,char**argv)
{
 Q(argc==2);fixture();char name[80];
 for(unsigned i=0;i<NPAGES;i++)if(g2_page(&PAGES[i])){ui.page=i;snprintf(name,sizeof name,"page-%02u",PAGES[i].graph);scene(argv[1],name,1,0);}
 ui.page=storm_page(GR_STORM);
 for(unsigned state=0;state<9;state++){g2_ui.available=state!=6;g2_ui.view.state=state<6?state:0;g2_ui.view.ms=state==7?fm1_ms-1001:fm1_ms;if(state==8)g2_ui.view.state=99;snprintf(name,sizeof name,"storm-state-%u",state);scene(argv[1],name,1,0);}
 g2_ui.available=1;g2_ui.view.ms=fm1_ms;g2_ui.view.state=GA_PLAYING;
 g2_ui.desired.mask=5;g2_ui.view.hold=1u|(5u<<1);g2_ui.view.release=1;ui.page=storm_page(GR_STORM);scene(argv[1],"storm-hold-two",1,0);
 ui.page=storm_page(GR_STORM_L1);g2_ui.desired.link[0]=0;g2_ui.desired.link[1]=127;scene(argv[1],"links-disabled-max",1,0);
 ui.page=storm_page(GR_STORM_REL);for(unsigned k=0;k<4;k++){g2_ui.desired.relation[k]=k%3;g2_ui.desired.interval[k]=k&1?-24:24;}g2_ui.relation_source=2;scene(argv[1],"relation-selected",1,0);
 ui.page=storm_page(GR_STORM_FOCUS);for(unsigned k=0;k<4;k++)g2_ui.desired.focus[k]=k*42;scene(argv[1],"focus-extremes",1,0);
 ui.page=storm_page(GR_STORM_CONDUCTOR);g2_ui.desired.energy=0;g2_ui.desired.motion=127;g2_ui.desired.chaos=64;g2_ui.desired.space=127;scene(argv[1],"conductor-extremes",1,0);
 ui.page=storm_page(GR_STORM_GESTURES);
 for(unsigned k=0;k<6;k++){g2_ui.gesture_selection=k;g2_ui.view.conduct=(k+1)|32;snprintf(name,sizeof name,"gesture-%u",k+1);scene(argv[1],name,1,0);}
 g2_ui.gesture_wait=1;g2_ui.gesture_notice=GE_BUSY;scene(argv[1],"gesture-busy",1,0);g2_ui.gesture_wait=0;
 ui.page=storm_page(GR_STORM_MEMORY);g2_ui.view.memory=5;g2_ui.memory_selection=2;g2_ui.memory_clear=1;scene(argv[1],"memory-occupied-clear",1,0);
 g2_ui.memory_clear=0;g2_ui.memory_pending=1;scene(argv[1],"memory-pending",1,0);g2_ui.memory_pending=0;g2_ui.memory_notice=GB_BUSY;scene(argv[1],"memory-busy",1,0);g2_ui.memory_notice=GB_OK;
 ui.page=storm_page(GR_STORM_MORPH);g2_ui.morph_from=1;g2_ui.morph_to=3;g2_ui.view.morph=1u|(0u<<1)|(2u<<3);scene(argv[1],"morph-next-vs-run",1,0);
 ui.page=storm_page(GR_STORM_SEQUENCE);for(unsigned k=0;k<8;k++)g2_ui.view.score[k]=(gy_step_t){k%5,k%4,(k+1)%4,k%6};g2_ui.sequence_selection=6;g2_ui.view.sequence=1|(3<<1)|32;g2_ui.view.sequence_step=gy_pack((gy_step_t){GY_MORPH,0,2,3});scene(argv[1],"score-edit-vs-run",1,0);
 ui.page=storm_page(GR_STORM_STEP_EDIT);for(unsigned k=0;k<5;k++){g2_ui.sequence_selection=k;snprintf(name,sizeof name,"step-type-%u",k);scene(argv[1],name,1,0);}
 g2_ui.memory_notice=GB_BUSY;scene(argv[1],"step-busy",1,0);g2_ui.memory_notice=GB_OK;g2_ui.view.sequence=64;ui.page=storm_page(GR_STORM_SEQUENCE);scene(argv[1],"score-fault",1,0);
 if(!getenv("U32_LAB_ONLY")){
  char path[512];snprintf(path,sizeof path,"%s/noncoffee.bin",argv[1]);FILE*f=fopen(path,"wb");Q(f);
  for(unsigned palette=0;palette<=NPALETTES;palette++)if(palette!=10){
   if(palette==NPALETTES){uint16_t colors[5]={RGB(0x21,0x1c,0x18),RGB(0x28,0x31,0x2a),RGB(0xf4,0xea,0xd8),RGB(0x83,0xb6,0xa3),RGB(0xe5,0xb7,0x5d)};cpal_store(colors);}
   palette_choose(palette);
   for(unsigned p=0;p<NPAGES;p++)if(g2_page(&PAGES[p])){ui.page=p;snprintf(name,sizeof name,"p%u-%u",palette,PAGES[p].graph);scene(argv[1],name,0,f);}
  }fclose(f);
 }
 printf("U32 strict bounds/snapshot immutability/cache/pages/states PASS checks=%u\n",checks);return 0;
}

#endif
