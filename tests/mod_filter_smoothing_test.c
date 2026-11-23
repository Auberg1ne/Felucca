/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
static unsigned checks;
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"filter slew %u: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 ui_power_on();track_t*t=&trk[0];host_preset(t,ENGI_GRAIN,0);
 for(unsigned i=0;i<4;i++)t->p[P_M1SRC+3*i]=t->p[P_M1DST+3*i]=t->p[P_M1AMT+3*i]=0;
 voice_t*v=&t->v[0];v->active=1;v->age=123;v->s[7]=(50u+(-25))*512u+256u;t->mw=127;
 for(unsigned type=0;type<4;type++)for(int sign=-1;sign<=1;sign+=2){
  MOD_W_CLEAR();t->p[P_GTYPE]=type;t->p[P_GCUT]=-25;t->p[P_GRES]=64;
  t->p[P_M1SRC]=MS_MODW;t->p[P_M1DST]=MD_CUT;t->p[P_M1AMT]=sign*8;
  t->p[P_M2SRC]=MS_MODW;t->p[P_M2DST]=MD_GRES;t->p[P_M2AMT]=sign*32;
  int targetcut=0,targetres=0,oldcut=-25;
  for(unsigned b=0;b<8;b++){
   CHECK(mod_begin(t));vmod_t m={0};m.pitch16=960;mod_voice(t,v,&m,0);
   int cut=clamp(t->p[P_GCUT]+m.cutoff/256,-50,50),res=t->p[P_GRES];targetcut=cut;targetres=res;
   gr_matrix_filter_targets(t,v,&cut,&res);CHECK(cut>=-50&&cut<=50&&res>=0&&res<=127);CHECK(abs(cut-oldcut)<=8);oldcut=cut;
   if(b==7)CHECK(cut==targetcut&&res==targetres);
   mod_end(t);CHECK(t->p[P_GCUT]==-25&&t->p[P_GRES]==64);
  }
  t->p[P_M1AMT]=t->p[P_M2AMT]=0;
  for(unsigned b=0;b<8;b++){CHECK(mod_begin(t));int cut=-25,res=64;gr_matrix_filter_targets(t,v,&cut,&res);if(b==7)CHECK(cut==-25&&res==64);mod_end(t);}
  CHECK(!MOD_FILTER(t)[0].active&&!mod_begin(t));
 }
 /* Rapid retargeting, fast LFO-equivalent samples, exact8-tick landing and no RNG/state leakage. */
 t->p[P_M1AMT]=32;t->p[P_M2AMT]=32;uint32_t rng=gr_rng[0],seed=mod_seed;
 for(unsigned b=0;b<4096;b++){
  t->p[P_GTYPE]=(b/64)%4;
  CHECK(mod_begin(t));int cut=(int)(b%101)-50,res=b%128;gr_matrix_filter_targets(t,v,&cut,&res);CHECK(cut>=-50&&cut<=50&&res>=0&&res<=127);mod_end(t);
 }
 CHECK(gr_rng[0]==rng&&mod_seed==seed);
 v->age++;CHECK(mod_begin(t));v->s[7]=-1;int cut=35,res=127;gr_matrix_filter_targets(t,v,&cut,&res);CHECK(cut==35&&res==127);mod_end(t);
 v->active=0;mod_begin(t);CHECK(!MOD_FILTER(t)[0].active);mod_end(t);
 v->active=1;v->s[7]=-1;MOD(t).on=MOD_ACTIVE;MOD_FILTER(t)[0].active=1;MOD_FILTER(t)[0].age=v->age;MOD_FILTER(t)[0].cut=10000;
 cut=0;res=64;gr_matrix_filter_targets(t,v,&cut,&res);CHECK(cut==0&&res==64&&!MOD_FILTER(t)[0].active);
 MOD_W_CLEAR();v->s[7]=25u*512u+256u;MOD(t).on=MOD_ACTIVE|MOD_FILTER_RES;MOD(t).nk=1;MOD(t).kid[0]=P_GRES;MOD(t).keep[0]=64;
 cut=10;res=127;gr_matrix_filter_targets(t,v,&cut,&res);CHECK(cut==10&&res<127);
 MOD_W_CLEAR();MOD(t).on=MOD_ACTIVE|MOD_FILTER_CUT;cut=-45;res=100;gr_matrix_filter_targets(t,v,&cut,&res);CHECK(cut>-45&&res==100);
 MOD_W_CLEAR();
 for(unsigned i=0;i<4;i++){
  track_t*q=&trk[i];host_preset(q,ENGI_GRAIN,0);q->v[0].active=1;q->v[0].age=200+i;q->v[0].s[7]=25u*512u+256u;q->mw=127;q->p[P_GRES]=64;
  for(unsigned j=0;j<4;j++)q->p[P_M1SRC+3*j]=q->p[P_M1DST+3*j]=q->p[P_M1AMT+3*j]=0;
  q->p[P_M1SRC]=MS_MODW;q->p[P_M1DST]=MD_GRES;q->p[P_M1AMT]=8+i*8;
 }
 for(unsigned b=0;b<8;b++)for(unsigned i=0;i<4;i++){
  track_t*q=&trk[i];CHECK(mod_begin(q));int cc=-25,rr=q->p[P_GRES],target=rr;gr_matrix_filter_targets(q,&q->v[0],&cc,&rr);if(b==7)CHECK(rr==target);mod_end(q);CHECK(q->p[P_GRES]==64);CHECK(MOD_FILTER(q)[0].age==200+i);
 }
 /* PAN shares one effective value across all existing mixer paths. */
 MOD_W_CLEAR();t=&trk[0];host_preset(t,ENGI_GRAIN,0);t->mw=127;
 for(unsigned j=0;j<4;j++)t->p[P_M1SRC+3*j]=t->p[P_M1DST+3*j]=t->p[P_M1AMT+3*j]=0;
 for(int sign=-1;sign<=1;sign+=2){
  mod_request_reset(t);t->p[P_PAN]=0;t->p[P_M1SRC]=MS_MODW;t->p[P_M1DST]=MD_PAN;t->p[P_M1AMT]=sign*32;
  int prior=0,target=0;
  for(unsigned b=0;b<8;b++){CHECK(mod_begin(t));target=t->p[P_PAN];mod_pan_begin(t);CHECK(abs(t->p[P_PAN]-prior)<=8);prior=t->p[P_PAN];if(b==7)CHECK(prior==target);mod_pan_end(t);mod_end(t);CHECK(!t->p[P_PAN]);}
  t->p[P_M1SRC]=0;
  for(unsigned b=0;b<8;b++){mod_begin(t);mod_pan_begin(t);CHECK(t->p[P_PAN]>=-64&&t->p[P_PAN]<=63);if(b==7)CHECK(!t->p[P_PAN]);mod_pan_end(t);if(MOD(t).on)mod_end(t);CHECK(!t->p[P_PAN]);}
  CHECK(!mod_pan[0].active&&!mod_pan[0].overridden);
 }
 t->p[P_M1SRC]=MS_MODW;t->p[P_M1DST]=MD_PAN;t->p[P_M1AMT]=32;mod_begin(t);mod_pan_begin(t);mod_pan_end(t);mod_end(t);CHECK(mod_pan[0].active);
 mod_request_reset(t);t->p[P_M1SRC]=0;mod_begin(t);CHECK(!mod_pan[0].active);mod_pan_begin(t);CHECK(!t->p[P_PAN]);mod_pan_end(t);
 /* A successful runtime project restore publishes a reset, not a stale pan. */
 static project_t saved;project_capture(&saved);t->p[P_M1SRC]=MS_MODW;t->p[P_M1DST]=MD_PAN;t->p[P_M1AMT]=32;
 mod_begin(t);mod_pan_begin(t);mod_pan_end(t);mod_end(t);CHECK(mod_pan[0].active);
 CHECK(!project_restore_runtime(&saved));mod_begin(t);CHECK(!mod_pan[0].active&&!MOD_FILTER(t)[0].active);mod_pan_begin(t);CHECK(!t->p[P_PAN]);mod_pan_end(t);if(MOD(t).on)mod_end(t);
 CHECK(sizeof(mod_pan_slew_t)==20);
 CHECK(sizeof(mod_filter_slew_t)==24&&sizeof(modw_t)==48&&sizeof(mod_filter)==288);
 printf("Matrix filter slew: %u strict checks passed;8-block endpoints, signed steps, removal drain, fast retargets, ages, inactive reset and unchanged RNG\n",checks);return 0;
}
