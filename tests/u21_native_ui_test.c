/* SPDX-License-Identifier: GPL-3.0-only */
#include "morph_ui_no_main.h"
static void save_native(const char *dir,const char *name)
{
 char path[512];snprintf(path,sizeof path,"%s/%s.rgb565",dir,name);
 FILE *f=fopen(path,"wb");Q(f);Q(fwrite(host_screen,sizeof host_screen,1,f)==1);fclose(f);
}
int main(int argc,char **argv)
{
 Q(argc==2);ui_setup();sync_status();palette_set(10);ui.msg_t=ui.layer=0;ui.hot_t=ui.bpm_t=0;memset(ui.roll,0,sizeof ui.roll);
#if FELUCCA_NATIVE_LAB && !defined(U21_RESOURCE)
 Q(T_BG==LAB_ROAST&&T_TEXT==LAB_CREAM&&T_THEME==LAB_TEAL&&T_ACCENT==LAB_AMBER);
 Q(ui_lab_personality(0)==RGB(0x83,0xb6,0xa3));Q(ui_lab_personality(1)==RGB(0xde,0x9c,0x60));
 Q(ui_lab_personality(2)==RGB(0x9e,0xc8,0xde));Q(ui_lab_personality(3)==RGB(0xc3,0xa4,0xdf));
#endif
 /* Palette identities, custom colors and all non-COFFEE palettes are untouched. */
 for(unsigned k=0;k<NPALETTES;k++){palette_set(k);Q(palette_from_stored(palette_to_stored(k))==k);if(k!=10)Q(T_BG==UI_PALETTES[k].bg&&T_TEXT==UI_PALETTES[k].text);}
 ui_pal_t custom=ux_cust;palette_set(NPALETTES);Q(T_BG==custom.bg&&T_TEXT==custom.text);palette_set(10);
 char path[512];snprintf(path,sizeof path,"%s/coverage.tsv",argv[1]);FILE *coverage=fopen(path,"w");Q(coverage);
 unsigned captured=0;
 for(unsigned i=0;i<NPAGES;i++){
  ui.home=0;ui.menu=0;ui.page=i;if(!page_visible(i))continue;
  ui.force=1;ui_draw_page(0);snprintf(path,sizeof path,"page-%02u",i);save_native(argv[1],path);
  fprintf(coverage,"%u\t%s\t%u\n",i,PAGES[i].title,PAGES[i].graph);captured++;
 }
 for(unsigned ch=0;ch<4;ch++)for(unsigned type=0;type<4;type++){
  song.sel=ch;TSEL->p[P_GTYPE]=type;ui.home=0;ui.page=page_first(FAM_EDIT);ui.force=1;ui_draw_page(0);
  snprintf(path,sizeof path,"grain-ch%u-type%u",ch+1,type);save_native(argv[1],path);
  /* Strict existing text/cell bounds for the modified header, not old body ellipses. */
  a41_check=1;ui.force=1;draw_head();a41_check=0;
  ui.force=0;counts();draw_head();Q(!a41_blits&&!a41_fills&&!a41_syncs);
 }
 song.sel=0;ui.home=1;ui.force=1;ui_draw_page(0);save_native(argv[1],"home");
#if COFFEE_HOME_VISUALS
 a41_check=1;scientist_header(1);a41_check=0;
 counts();scientist_header(0);Q(!a41_blits&&!a41_fills&&!a41_syncs);
#endif
 ui.home=0;ui.menu=1;ui.force=1;ui_draw_page(0);save_native(argv[1],"settings");
 for(unsigned menu=1;menu<=3;menu++){ui.menu=menu;a41_check=1;menu_head();a41_check=0;}
 ui.menu=0;ui.confirm=1;ui.force=1;ui_draw_page(0);save_native(argv[1],"confirmation");ui.confirm=0;
 /* Header redraws never mutate parameters, ownership or accepted runtime state. */
 ga_config_t config=ga.config;unsigned state=ga.state;int32_t rng[NPART];memcpy(rng,gr_rng,sizeof rng);
 for(unsigned i=0;i<1000;i++){ui.force=0;counts();draw_head();Q(!a41_blits);}
 Q(!memcmp(&config,&ga.config,sizeof config)&&ga.state==state&&!memcmp(gr_rng,rng,sizeof rng));
 fclose(coverage);printf("U21 %u visible pages; four channels x four personalities; bounds, palette/custom, cached headers and runtime preservation PASS checks=%u\n",captured,checks);
 return 0;
}
