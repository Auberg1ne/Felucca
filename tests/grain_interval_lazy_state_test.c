/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#ifndef INTERVAL_UI_SOURCE
#define INTERVAL_UI_SOURCE "ui_test.c"
#endif
#include INTERVAL_UI_SOURCE
#include <assert.h>
static gr_part_t indexed,copy;
static uint64_t hash=14695981039346656037ull;
static void bytes(const void*p,size_t n)
{const unsigned char*s=p;while(n--)hash=(hash^*s++)*1099511628211ull;}
int main(void)
{
 ui_power_on();unsigned cases=0;
 for(unsigned ti=0;ti<4;ti++){
  track_t*t=&trk[ti];host_preset(t,ENGI_GRAIN,0);t->p[P_E0]=13;
  memset(&indexed,0,sizeof indexed);gr_reset(&indexed,13,gr_stamp(13));
  for(unsigned i=0;i<GR_NIDX;i++)gr_build(&indexed,t);
  for(unsigned kind=0;kind<4;kind++)for(unsigned di=0;di<6;di++)for(unsigned ri=0;ri<5;ri++)
  for(unsigned ni=0;ni<6;ni++)for(unsigned expiry=0;expiry<6;expiry++){
   unsigned n=(unsigned[]){1,2,7,16,31,32}[ni];
   gr_part_t*P=gr_of(t);memcpy(P,&indexed,sizeof *P);memset(t->v,0,sizeof t->v);
   voice_t*v=&t->v[0];v->active=1;v->s[0]=0;
   v->s[1]=(int[]){-1,0,(int)n-1,(int)n,(int)n+1,1000000}[expiry];
   t->p[P_GTYPE]=kind;t->p[P_E3]=(int[]){0,1,63,64,126,127}[di];t->p[P_GA]=(int[]){0,1,64,126,127}[ri];
   t->p[P_GRC]=(int[]){0,25,50,100}[ri%4];t->p[P_E2]=ri?80:0;t->p[P_E5]=40;
   t->p[P_E6]=ri%2?127:0;t->p[P_E7]=127;t->p[P_GCUT]=0;
   t->p[P_GWIN]=(int[]){0,32,64,96,127}[ri];P->win_snapshot=t->p[P_GWIN];
   gr_rng[ti]=0x12345678;vmod_t m={0};m.pitch16=gr_zone(13,0)->root16;m.shape=64<<8;m.amp0=m.amp1=32767;
   for(unsigned block=0;block<3;block++){
    struct{int32_t pre,out[CTL],post;}a={.pre=12345,.post=67890};
    grain_render(t,v,a.out,n,&m);assert(a.pre==12345&&a.post==67890);
    memcpy(&copy,P,sizeof copy);for(unsigned j=0;j<GR_NG;j++)copy.g[j].z=0;
    bytes(&copy,sizeof copy);bytes(v,sizeof *v);bytes(&gr_rng[ti],sizeof gr_rng[ti]);bytes(a.out,sizeof a.out);
    if(!block&&expiry>=4){assert(gr_rng[ti]==0x12345678);assert(v->s[1]==(expiry==4?1:1000000-(int)n));}
    t->p[P_E3]=127-t->p[P_E3];t->p[P_GA]=127-t->p[P_GA];
   }
   cases++;
  }
 }
 printf("PB-O1 boundary cases=%u full-state=%016llx grain=%zu part=%zu track=%zu\n",cases,(unsigned long long)hash,sizeof(gr_grain_t),sizeof(gr_part_t),sizeof(track_t));
}
