/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_TARGET_T3
#include "../firmware/hal/fm1_t3.h"
static void fm1_t3_capture(uint32_t now){(void)now;}
#endif
#include HOME_PROTO_FIXTURE
#include <assert.h>
static unsigned checks;
#define Q(x) do{++checks;assert(x);}while(0)
static void save_screen(const char *dir,const char *name){char path[512];snprintf(path,sizeof path,"%s/%s.rgb565",dir,name);FILE*f=fopen(path,"wb");Q(f);Q(fwrite(host_screen,sizeof host_screen,1,f)==1);fclose(f);}
#ifdef HOME_PROTO_RESOURCE
int main(void){
 ui_power_on();kb_boot_hold=0;scrn.st=SCR_ON;palette_set(10);
 for(unsigned i=0;i<200;i++){
  fm1_ms=1000+i*25;for(unsigned c=0;c<4;c++)home_level_pub[c]=(i*(c+1)*137)%15000;
  if(i==40){ui.menu=3;ui.force=1;}if(i==42)menu_input(2);
  if(i==70)menu_input(1);if(i==72){ui.menu=0;go_home();}
  ui_draw();
 }
 printf("Native UI-only resource fixture; no audio or hardware measurements\n");return 0;
}
#else
int main(int argc,char **argv){
 Q(argc==2);ui_power_on();kb_boot_hold=0;scrn.st=SCR_ON;palette_set(10);
 ui.home=1;ui.menu=ui.layer=ui.confirm=ui.msg_t=0;ui.force=1;fm1_ms=1000;
 for(unsigned c=0;c<4;c++){home_level_pub[c]=0;trk[c].p[P_GTYPE]=c;}
 ui_prefs|=PREF_ANIM_OFF;ui_draw();save_screen(argv[1],"idle");
#if FELUCCA_SCIENTIST_HOME
 Q(scientist_home.valid);for(unsigned c=0;c<4;c++)Q(scientist_home.pose[c]==0);
 uint16_t footer[240*38];memcpy(footer,host_screen+240*202,sizeof footer);
 for(unsigned ch=0;ch<4;ch++){
  for(unsigned c=0;c<4;c++)home_level_pub[c]=c==ch?12000:0;
  fm1_ms+=50;ui_draw();
  for(unsigned c=0;c<4;c++)Q(scientist_home.pose[c]==(c==ch?2:0));
  Q(!memcmp(footer,host_screen+240*202,sizeof footer));
  char name[32];snprintf(name,sizeof name,"channel-%u-energetic",ch+1);save_screen(argv[1],name);
 }
 for(unsigned c=0;c<4;c++)home_level_pub[c]=c==1?3000:c==2?12000:0;
 fm1_ms+=50;ui_draw();Q(scientist_home.pose[0]==0&&scientist_home.pose[1]==1&&scientist_home.pose[2]==2&&scientist_home.pose[3]==0);
 save_screen(argv[1],"independent-three-poses");
 uint32_t last=scientist_home.levels.last_ms;home_level_pub[0]=12000;fm1_ms+=49;ui_draw();Q(scientist_home.levels.last_ms==last&&scientist_home.pose[0]==0);
 fm1_ms++;ui_draw();Q(scientist_home.pose[0]==2);
 ui_prefs&=~PREF_ANIM_OFF;unsigned seen=0;
 for(unsigned i=0;i<24;i++){fm1_ms+=50;ui_draw();seen|=1u<<scientist_home.pose[2];}
 Q((seen&6)==6); /* energetic alternates active/energetic, idle is separate */
 ui_prefs|=PREF_ANIM_OFF;song.sel=2;song.playing=1;trk[2].seq_idx=5;ui.force=1;ui_draw();save_screen(argv[1],"playing-channel-3");
 uint32_t stamp=scientist_home.levels.last_ms;
 home_tap();Q(!ui.home);ui_draw();Q(!scientist_home.valid);fm1_ms+=100;ui_draw();Q(scientist_home.levels.last_ms==stamp);
 go_home();fm1_ms+=50;ui_draw();Q(scientist_home.valid);
#if FELUCCA_TARGET_T3
 ui.menu=3;ui.force=1;ui_draw();save_screen(argv[1],"info-diagnostic-entry");
 menu_input(2);Q(ui.menu==4);ui_draw();Q(t3_home_visible);save_screen(argv[1],"diagnostics-unavailable");
 menu_input(1);Q(ui.menu==3);ui_draw();Q(!t3_home_visible);
 ui.menu=0;go_home();fm1_ms+=50;ui_draw();Q(scientist_home.valid);save_screen(argv[1],"returned-home");
#endif
#else
#if FELUCCA_TARGET_T3
 Q(t3_home_visible);Q(!scientist_home.valid);
#endif
#endif
 printf("HOME visual prototype: %u checks; gate=%u; activity injected into existing publications, not hardware audio evidence\n",checks,FELUCCA_SCIENTIST_HOME);
 return 0;
}

#endif
