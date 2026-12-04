/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#ifndef INTERVAL_UI_SOURCE
#define INTERVAL_UI_SOURCE "ui_test.c"
#endif
#include INTERVAL_UI_SOURCE
#include <time.h>
int main(int argc,char **argv)
{
 if(argc!=4)return 2;
 unsigned kind=atoi(argv[1]),tracks=atoi(argv[2]),blocks=atoi(argv[3]);
 if(kind>3||(tracks!=1&&tracks!=4)||!blocks||blocks>10000000)return 2;
 ui_power_on();
 vmod_t m={0};m.shape=64<<8;m.amp0=m.amp1=32767;
 for(unsigned k=0;k<tracks;k++){
  track_t*t=&trk[k];host_preset(t,ENGI_GRAIN,0);t->p[P_E0]=13;t->p[P_GTYPE]=kind;
  t->p[P_GRC]=0;t->p[P_GCUT]=0;t->p[P_E7]=127;t->p[P_E4]=0;t->p[108]=0;
  gr_part_t*P=gr_of(t);gr_reset(P,13,gr_stamp(13));for(unsigned i=0;i<GR_NIDX;i++)gr_build(P,t);
  memset(t->v,0,sizeof t->v);t->v[0].active=1;t->v[0].s[0]=0;t->v[0].s[1]=1000000000;
  /* A legitimate empty-pool wait between grains. Include normal moving-head
   * calculations, so this is not just a synthetic interval arithmetic loop. */
  P->head_zl[0]=0;m.pitch16=gr_zone(13,0)->root16;gr_rng[k]=0x12345678+k;
 }
 void(*volatile render)(track_t*,voice_t*,int32_t*,uint32_t,const vmod_t*)=grain_render;
 int32_t out[CTL];clock_t start=clock();uint64_t h=0;
 for(unsigned b=0;b<blocks;b++)for(unsigned k=0;k<tracks;k++){
  track_t*t=&trk[k];t->p[P_E3]=b&127;t->p[P_GA]=(b*17u)&127;
  memset(out,0,sizeof out);render(t,&t->v[0],out,CTL,&m);
  h=h*33+(uint32_t)t->v[0].s[1];
 }
 double ns=1e9*(double)(clock()-start)/CLOCKS_PER_SEC/(blocks*tracks);
 for(unsigned k=0;k<tracks;k++){
  if(trk[k].v[0].s[1]!=(int32_t)(1000000000-blocks*CTL)||gr_rng[k]!=0x12345678+k)return 1;
  for(unsigned j=0;j<GR_NG;j++)if(gr_of(&trk[k])->g[j].owner)return 1;
 }
 printf("%.3f %016llx\n",ns,(unsigned long long)h);return 0;
}
