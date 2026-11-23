/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
int main(void){
 ui_power_on();track_t*t=&trk[0];host_preset(t,ENGI_GRAIN,0);t->v[0].active=1;t->v[0].age=1;
 const int cases[][4]={{-45,-5,0,0},{-5,-45,0,0},{5,45,0,0},{45,5,0,0},{-25,-25,0,127},{25,25,0,127}};
 for(unsigned c=0;c<NELEM(cases);c++){
  MOD_W_CLEAR();voice_t raw={0};raw.s[7]=-1;voice_t*v=&t->v[0];memset(v->s,0,sizeof v->s);v->s[7]=-1;
  vmod_t m={0};m.amp0=m.amp1=32767;uint32_t phase=0;int old[2]={0},jump[2]={0},edge[2]={0};
  for(unsigned b=0;b<216;b++){
   int32_t a[CTL],out[2][CTL]={{0}};for(unsigned i=0;i<CTL;i++){phase+=pitch_inc(48*16);a[i]=osc_sine(phase)/3;}
   int cut=cases[c][b<200?0:1],res=cases[c][b<200?2:3];t->p[P_GRES]=cases[c][2];
   if(b>=200){MOD(t).on=MOD_ACTIVE|MOD_FILTER_CUT|MOD_FILTER_RES;MOD(t).nk=1;MOD(t).kid[0]=P_GRES;MOD(t).keep[0]=cases[c][2];gr_matrix_filter_targets(t,v,&cut,&res);}
   gr_filter(v,a,out[0],CTL,&m,cut,res);gr_filter(&raw,a,out[1],CTL,&m,cases[c][b<200?0:1],cases[c][b<200?2:3]);
   for(unsigned i=0;i<CTL;i++)for(unsigned k=0;k<2;k++){int d=abs(out[k][i]-old[k]);if(b==200&&i==0)edge[k]=d;if(b>=200&&d>jump[k])jump[k]=d;old[k]=out[k][i];}
  }
  printf("%d->%d res%d->%d adjacent jump legacy=%d smoothed=%d; first edge legacy=%d smoothed=%d\n",cases[c][0],cases[c][1],cases[c][2],cases[c][3],jump[1],jump[0],edge[1],edge[0]);
 }
 return 0;
}
