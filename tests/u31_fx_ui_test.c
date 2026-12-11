/* SPDX-License-Identifier: GPL-3.0-only */
#include "morph_ui_no_main.h"
static unsigned fx_page(unsigned graph,unsigned id)
{for(unsigned i=0;i<NPAGES;i++)if(PAGES[i].fam==FAM_FX&&PAGES[i].graph==graph&&(id==255u||PAGES[i].id[0]==id))return i;Q(0);return 0;}
static void fx_defaults(void)
{
 TSEL->p[P_DIST]=64;TSEL->p[P_CHOR]=32;TSEL->p[P_DLY]=48;TSEL->p[P_REV]=56;
 TSEL->p[P_ITYPE]=IT_SOFT;TSEL->p[P_IMIX]=80;TSEL->p[P_SLCR]=SL_GATE;TSEL->p[P_SLPAT]=0;TSEL->p[P_SLRATE]=2;TSEL->p[P_SLDEPTH]=96;
 for(unsigned k=0;k<3;k++)TSEL->p[P_IA+k]=ins_desc(TSEL->p[P_ITYPE],k)->def;
 for(unsigned k=0;k<G_COUNT;k++)song.g[k]=GP[k].def;
 TSEL->p[P_GCUT]=-25;TSEL->p[P_GRES]=64;ui_prefs&=~PREF_LARGE;
 ui.home=ui.menu=ui.confirm=ui.layer=0;ui.msg_t=ui.hot_t=ui.bpm_t=0;memset(ui.roll,0,sizeof ui.roll);
}
static void fx_capture(const char *dir,const char *name,int save,FILE *pixels,int lint)
{
 ui.force=1;counts();a41_check=lint;ui_draw_page(0);a41_check=0;
 printf("DRAW %s %u %u %u %u\n",name,a41_blits,a41_fills,a41_syncs,a41_pixels);
 if(save){char path[512];snprintf(path,sizeof path,"%s/%s.rgb565",dir,name);FILE*f=fopen(path,"wb");Q(f);Q(fwrite(host_screen,sizeof host_screen,1,f)==1);fclose(f);}
 if(pixels)Q(fwrite(host_screen,sizeof host_screen,1,pixels)==1);
 ui.force=0;counts();ui_draw_page(0);Q(!a41_blits&&!a41_fills&&!a41_syncs);
}
int main(int argc,char **argv)
{
 Q(argc==2);ui_setup();sync_status();palette_choose(10);fx_defaults();char name[80];
 ui.page=fx_page(GR_FX,255);fx_capture(argv[1],"track-overview",1,0,1);
 TSEL->p[P_DIST]=TSEL->p[P_CHOR]=TSEL->p[P_DLY]=TSEL->p[P_REV]=0;fx_capture(argv[1],"track-zero-sends",1,0,1);
 for(unsigned type=0;type<IT_N;type++){
  fx_defaults();TSEL->p[P_ITYPE]=type;
  for(unsigned k=0;k<3;k++)TSEL->p[P_IA+k]=ins_desc(type,k)->def;
  ui.page=fx_page(GR_INS,P_ITYPE);snprintf(name,sizeof name,"insert-%u",type);fx_capture(argv[1],name,1,0,1);
  for(unsigned edge=0;edge<2;edge++)for(unsigned page=0;page<2;page++){
   ui.page=fx_page(GR_INS,page?P_IMIX:P_ITYPE);TSEL->p[P_IMIX]=edge?127:0;
   for(unsigned k=0;k<3;k++)TSEL->p[P_IA+k]=edge?127:0;
   ui.hot_col=page?0:2;ui.hot_t=20;snprintf(name,sizeof name,"insert-%u-p%u-e%u",type,page,edge);fx_capture(argv[1],name,type==IT_CRUSH&&page==1,0,1);
  }
 }
 for(unsigned mode=0;mode<3;mode++){
  fx_defaults();ui.page=fx_page(GR_SLCR,255);TSEL->p[P_SLCR]=mode;sl[0].idx=7;
  snprintf(name,sizeof name,"slicer-%u",mode);fx_capture(argv[1],name,1,0,1);
 }
 for(unsigned type=0;type<3;type++){
  fx_defaults();ui.page=fx_page(GR_NONE,G_RTYPE);song.g[G_RTYPE]=type;
  snprintf(name,sizeof name,"reverb-%u",type);fx_capture(argv[1],name,1,0,1);
 }
 for(unsigned effect=0;effect<3;effect++)for(unsigned edge=0;edge<3;edge++){
  fx_defaults();unsigned id=effect==0?G_DTIME:effect==1?G_RTYPE:G_CRATE;ui.page=fx_page(GR_NONE,id);
  if(edge!=1)for(unsigned k=0;k<4;k++){unsigned g=PAGES[ui.page].id[k];if(g<G_COUNT)song.g[g]=edge?GP[g].max:GP[g].min;}
  snprintf(name,sizeof name,"global-%u-%u",effect,edge);fx_capture(argv[1],name,effect!=1||edge!=1,0,1);
 }
 /* Actual encoder dispatch must leave the independent GRAIN bipolar filter intact. */
 for(unsigned type=0;type<IT_N;type++)for(unsigned cutoff=0;cutoff<3;cutoff++){
  fx_defaults();TSEL->p[P_GCUT]=(int)cutoff*50-50;TSEL->p[P_GRES]=127;TSEL->p[P_ITYPE]=type;ui.page=fx_page(GR_INS,P_IMIX);
  int before=TSEL->p[P_GCUT];turn(EN_K1,-1);Q(TSEL->p[P_GCUT]==before&&TSEL->p[P_GRES]==127);
 }
 /* Preserved native GRAIN bipolar filter control, no new FILTER page. */
 fx_defaults();for(unsigned i=0;i<NPAGES;i++)if(grain_grid_page(&PAGES[i])==2){ui.page=i;break;}
 fx_capture(argv[1],"grain-filter-independent",1,0,1);
 /* Large presentation keeps the original title strip and control layout. */
 ui_prefs|=PREF_LARGE;ui.page=fx_page(GR_INS,P_ITYPE);fx_capture(argv[1],"large-insert",1,0,1);ui_prefs&=~PREF_LARGE;
 if(!getenv("U31_LAB_ONLY")) {
  char path[512];snprintf(path,sizeof path,"%s/noncoffee.bin",argv[1]);FILE*f=fopen(path,"wb");Q(f);
  for(unsigned palette=0;palette<NPALETTES;palette++)if(palette!=10){
   palette_choose(palette);
   for(unsigned type=0;type<IT_N;type++){fx_defaults();TSEL->p[P_ITYPE]=type;ui.page=fx_page(GR_INS,P_ITYPE);snprintf(name,sizeof name,"pal%u-type%u",palette,type);fx_capture(argv[1],name,0,f,0);}
  }
  uint16_t colors[5]={RGB(0x21,0x1c,0x18),RGB(0x28,0x31,0x2a),RGB(0xf4,0xea,0xd8),RGB(0x83,0xb6,0xa3),RGB(0xe5,0xb7,0x5d)};cpal_store(colors);palette_choose(NPALETTES);
  for(unsigned type=0;type<IT_N;type++){fx_defaults();TSEL->p[P_ITYPE]=type;ui.page=fx_page(GR_INS,P_ITYPE);snprintf(name,sizeof name,"custom-%u",type);fx_capture(argv[1],name,0,f,0);}
  fclose(f);
 }
 close_all();printf("U31 FX scopes/types/limits/focus/bypass/navigation/filter-independence PASS checks=%u\n",checks);return 0;
}
