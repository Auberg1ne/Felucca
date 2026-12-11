/* SPDX-License-Identifier: GPL-3.0-only */
#include "morph_ui_no_main.h"
static unsigned scene_page(unsigned which)
{
 for(unsigned i=0;i<NPAGES;i++)if((which==1&&grain_grid_page(&PAGES[i])==2)||
  (which==2&&env_grid_page(&PAGES[i]))||(which==3&&lfo_grid_page(&PAGES[i]))||(which==4&&PAGES[i].graph==GR_MOD))return i;
 Q(which==0);return 0;
}
static void scene(unsigned which)
{
 ui.home=which==0;ui.page=scene_page(which);ui.menu=ui.confirm=ui.layer=0;ui.msg_t=ui.hot_t=ui.bpm_t=0;ui.msg2[0]=0;memset(ui.roll,0,sizeof ui.roll);ui.force=1;
}
static void capture(const char *dir,const char *name,int save)
{
 counts();a41_check=1;ui_draw_page(0);a41_check=0;
 printf("DRAW %s %u %u %u %u\n",name,a41_blits,a41_fills,a41_syncs,a41_pixels);
 if(save){char path[512];snprintf(path,sizeof path,"%s/%s.rgb565",dir,name);FILE*f=fopen(path,"wb");Q(f);Q(fwrite(host_screen,sizeof host_screen,1,f)==1);fclose(f);}
}
int main(int argc,char **argv)
{
 Q(argc==2);ui_setup();sync_status();palette_choose(10);song.sel=0;
 for(unsigned c=0;c<4;c++){trk[c].p[P_GCUT]=0;trk[c].p[P_GRC]=50;}
 char name[80];static const char*const views[]={"home","grain","env","lfo","mod"};
 for(unsigned type=0;type<4;type++){
  for(unsigned c=0;c<4;c++)trk[c].p[P_GTYPE]=type;
  TSEL->p[P_M1SRC]=MS_LFO;TSEL->p[P_M1DST]=25;TSEL->p[P_M1AMT]=32;
  for(unsigned page=0;page<5;page++){
   scene(page);snprintf(name,sizeof name,"type%u-%s",type,views[page]);capture(argv[1],name,1);
   ui.force=0;counts();ui_draw_page(0);Q(!a41_blits&&!a41_fills&&!a41_syncs);
  }
  /* Current parameter limits and all three existing focus rows. */
  for(unsigned edge=0;edge<2;edge++)for(unsigned page=1;page<5;page++){
   for(unsigned id=0;id<P_COUNT;id++){
    const param_desc_t*d=track_desc(TSEL,id);
    if(id==P_E1||id==P_E2||id==P_E3||id==P_GRC||id==P_ATK||id==P_DEC||id==P_SUS||id==P_REL||id==P_LRATE||id==P_LPHASE||id==P_M1AMT)TSEL->p[id]=edge?d->max:d->min;
   }
   for(unsigned row=0;row<3;row++){
    grain_edit_row=row;mod_ui_slot=row;scene(page);snprintf(name,sizeof name,"extreme-type%u-p%u-r%u-e%u",type,page,row,edge);capture(argv[1],name,edge&&page==1&&row==2);
   }
  }
  grain_edit_row=mod_ui_slot=0;
 }
 /* Test all other palettes without generating hundreds of redundant PNGs. */
 char path[512];snprintf(path,sizeof path,"%s/noncoffee.bin",argv[1]);FILE*other=fopen(path,"wb");Q(other);
 for(unsigned pal=0;pal<NPALETTES;pal++)if(pal!=10){
  palette_choose(pal);
  for(unsigned type=0;type<4;type++){
   for(unsigned c=0;c<4;c++)trk[c].p[P_GTYPE]=type;
   for(unsigned page=0;page<5;page++){scene(page);snprintf(name,sizeof name,"pal%u-type%u-p%u",pal,type,page);capture(argv[1],name,0);Q(fwrite(host_screen,sizeof host_screen,1,other)==1);}
  }
 }
 /* Matching-color CUSTOM also preserves exact U2.1 output, including headers. */
 uint16_t colors[5]={RGB(0x21,0x1c,0x18),RGB(0x28,0x31,0x2a),RGB(0xf4,0xea,0xd8),RGB(0x83,0xb6,0xa3),RGB(0xe5,0xb7,0x5d)};
 cpal_store(colors);palette_choose(NPALETTES);
 for(unsigned type=0;type<4;type++){
  for(unsigned c=0;c<4;c++)trk[c].p[P_GTYPE]=type;
  for(unsigned page=0;page<5;page++){scene(page);snprintf(name,sizeof name,"custom-type%u-p%u",type,page);capture(argv[1],name,0);Q(fwrite(host_screen,sizeof host_screen,1,other)==1);}
 }
 fclose(other);
 palette_choose(10);
#if defined(U22_CANDIDATE) && FELUCCA_NATIVE_LAB
 Q(ui_lab_body());Q(ui_lab_personality(1)==RGB(0x9e,0xc8,0xde));Q(ui_lab_personality(2)==RGB(0xde,0x9c,0x60));
 /* Mimic the COFFEE colors in CUSTOM: identity, not coincidental RGB, gates bodies. */
 cpal_store(colors);palette_choose(NPALETTES);Q(!ui_lab_body());
#endif
 close_all();printf("U22 bounds/limits/focus/idle,20 personality scenes,4 extreme scenes,220 non-COFFEE scenes PASS checks=%u\n",checks);return 0;
}
