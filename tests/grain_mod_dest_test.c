/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
static unsigned checks;
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"grain mod %u: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 ui_power_on();CHECK(MD_TIME==22&&MD_GA==23&&MD_N==30&&NMSLOT==4);
 static const unsigned ids[]={104,105,118,107,108,109,95};
 static const char *labels[]={"SPREAD","DRIFT","CHAOS","SPARKLE"};
 for(unsigned tr=0;tr<4;tr++)for(unsigned type=0;type<4;type++)for(unsigned d=23;d<30;d++){
  track_t*t=&trk[tr];host_preset(t,ENGI_GRAIN,0);t->p[P_GTYPE]=type;t->mw=127;
  for(unsigned s=0;s<4;s++)t->p[P_M1SRC+3*s]=t->p[P_M1DST+3*s]=t->p[P_M1AMT+3*s]=0;
  CHECK(mod_param(d)==ids[d-23]);CHECK(!strcmp(mod_dst_name(t,MD_GRC),labels[type]));
  unsigned id=mod_param(d);const param_desc_t*pd=mod_block_desc(t,id);
  for(int a=-64;a<=63;a++){
   t->p[id]=(pd->max+pd->min)/2;t->p[P_M1SRC]=MS_MODW;t->p[P_M1DST]=d;t->p[P_M1AMT]=a;
   int16_t base[P_COUNT];memcpy(base,t->p,sizeof base);
   int expected=clamp(base[id]+(int)((((int64_t)32766*a)>>6)*(pd->max-pd->min)>>15),pd->min,pd->max);
   CHECK(mod_begin(t)==(a!=0));CHECK(t->p[id]==expected);
   for(unsigned k=0;k<P_COUNT;k++)if(k!=id)CHECK(t->p[k]==base[k]);
   if(a)mod_end(t);CHECK(!memcmp(base,t->p,sizeof base));
  }
  /* Multiple routes accumulate before one clamp, then restore exactly. */
  t->p[id]=pd->max/2;int base=t->p[id];
  for(unsigned s=0;s<4;s++){t->p[P_M1SRC+3*s]=MS_MODW;t->p[P_M1DST+3*s]=d;t->p[P_M1AMT+3*s]=s<2?63:-63;}
  CHECK(mod_begin(t));CHECK(t->p[id]>=pd->min&&t->p[id]<=pd->max);mod_end(t);CHECK(t->p[id]==base);
  /* Marked project/preset counts and storage geometry remain unchanged. */
  static project_t p,q;static project_store_t st;project_capture(&p);CHECK(proj_pack(&st,&p)&&proj_import(&q,&st,sizeof st));
  CHECK(q.t[tr].p[P_M1DST]==(int)d&&sizeof st==3840&&sizeof(up_rec_t)==192);
 }
 /* Sources of appended destinations use existing scaling, no note RNG draws. */
 track_t*t=&trk[0];host_preset(t,ENGI_GRAIN,0);for(unsigned s=0;s<4;s++)t->p[P_M1SRC+3*s]=t->p[P_M1DST+3*s]=t->p[P_M1AMT+3*s]=0;t->mw=127;t->p[P_M1SRC]=MS_MODW;t->p[P_M1DST]=MD_GRC;t->p[P_M1AMT]=63;
 t->p[P_GRC]=50;int16_t old[4];for(unsigned i=0;i<4;i++)old[i]=trk[i].p[P_GRC];CHECK(mod_begin(t));CHECK(t->p[P_GRC]==100);for(unsigned i=1;i<4;i++)CHECK(trk[i].p[P_GRC]==old[i]);mod_end(t);CHECK(t->p[P_GRC]==50);
 t->p[P_M1SRC]=0;CHECK(!mod_begin(t)&&t->p[P_GRC]==50);
 /* Every cached source, including a released ENV gate and engine changes. */
 for(unsigned d=MD_GA;d<MD_N;d++)for(unsigned source=1;source<MS_N;source++){
  for(unsigned j=0;j<4;j++)t->p[P_M1SRC+3*j]=t->p[P_M1DST+3*j]=t->p[P_M1AMT+3*j]=0;
  t->engine=t->eng_req=ENGI_GRAIN;t->mw=127;t->at=64;t->m_env=32767;t->m_vel=100;t->m_key=48;t->m_rnd=-12345;t->lfo_val=-20000;t->lfo_fade=32767;t->lfo_rnd=0x76543210u;t->lfo_prev=-1000;t->lfo_ph=0x87654321u;
  unsigned id=mod_param(d);const param_desc_t*pd=mod_block_desc(t,id);t->p[id]=pd->max/2;
  t->p[P_M1SRC]=source;t->p[P_M1DST]=d;t->p[P_M1AMT]=31;int base=t->p[id];uint32_t seed=mod_seed;
  int32_t x=mod_tsrc(t,source,mulq15(t->lfo_val,t->lfo_fade));
  CHECK(mod_begin(t));CHECK(t->p[id]==clamp(base+(int)((((int64_t)x*31)>>6)*(pd->max-pd->min)>>15),pd->min,pd->max));mod_end(t);CHECK(t->p[id]==base&&mod_seed==seed);
  t->p[P_M1SRC]=MS_ENV;t->m_env=0;CHECK(mod_begin(t));CHECK(t->p[id]==base);mod_end(t);
  t->engine=t->eng_req=ENGI_PHYS;CHECK(!mod_begin(t)&&t->p[id]==base);t->engine=t->eng_req=ENGI_GRAIN;
 }
 ui_power_on();press(B_SCL);CHECK(matrix_visuals_page());
 CHECK(!strcmp(mod_dst_name(TSEL,17),"SPRD")&&!strcmp(mod_dst_name(TSEL,29),"V-SPRD"));
 for(unsigned slot=0;slot<4;slot++){
  mod_ui_slot=slot;TSEL->p[P_M1DST+3*slot]=17;ui.force=1;draw_matrix_visuals();
  TSEL->p[P_M1DST+3*slot]=29;ui.force=0;draw_matrix_visuals();
  CHECK(grain_grid.sig[3*slot+1]==29+64&&grain_grid.row==slot);
  CHECK(text_w(&AF_S,mod_dst_name(TSEL,17))<=65&&text_w(&AF_S,mod_dst_name(TSEL,29))<=65);
 }
 mod_ui_slot=0;
 for(unsigned type=0;type<4;type++){
  TSEL->p[P_GTYPE]=type;
  for(unsigned d=MD_GA;d<MD_N;d++){
   const char*label=mod_dst_name(TSEL,d);char half[16];unsigned n=(strlen(label)+1)/2;str_cpy(half,label,n+1);CHECK(text_w(&AF_S,half)<=51&&text_w(&AF_S,label+n)<=51);CHECK(text_w(&AF_S,label)>0);
   TSEL->p[P_M1DST]=d;ui.force=0;draw_matrix_visuals();CHECK(grain_grid.channel==((song.sel&3u)|(type<<2)));
  }
 }
 printf("GRAIN destinations: %u strict checks passed; append-only IDs, signed depths, clamp/restore, four slots/types/tracks and projects\n",checks);return 0;
}
