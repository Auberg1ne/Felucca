/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
static unsigned checks;
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"filter mod %u: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 ui_power_on();track_t*t=&trk[0];host_preset(t,ENGI_GRAIN,0);CHECK(MD_CUT==2&&MD_GRES==26&&mod_param(26)==107);
 CHECK(!strcmp(mod_dst_name(t,2),"CUTOFF")&&!strcmp(mod_dst_name(t,26),"RESONANCE"));
 CHECK(!strcmp(N_MDST[2],"CUT")&&!strcmp(N_MDST[26],"RESON"));
 for(unsigned j=0;j<4;j++)t->p[P_M1SRC+3*j]=t->p[P_M1DST+3*j]=t->p[P_M1AMT+3*j]=0;
 t->mw=127;t->p[P_M1SRC]=MS_MODW;
 for(unsigned type=0;type<4;type++)for(int base=-50;base<=50;base++)for(int amt=-64;amt<=63;amt++){
  t->p[P_GTYPE]=type;t->p[P_GCUT]=base;t->p[P_M1DST]=MD_CUT;t->p[P_M1AMT]=amt;
  CHECK(mod_begin(t)==(amt!=0));vmod_t m={0};m.pitch16=960;m.amp0=m.amp1=32767;if(amt)mod_voice(t,&t->v[0],&m,0);
  int offset=(int)(((int64_t)32766*amt)>>7);CHECK(m.cutoff==offset);int effective=clamp(base+m.cutoff/256,-50,50);
  CHECK(effective>=-50&&effective<=50&&t->p[P_GCUT]==base);
  for(unsigned res=0;res<=127;res+=127){
   voice_t v={0};v.s[7]=-1;int32_t acc[CTL],out[CTL+2],ref[CTL+2];
   for(unsigned i=0;i<CTL;i++)acc[i]=(i&1)?-65000:65000;
   for(unsigned i=0;i<CTL+2;i++)out[i]=ref[i]=12345;
   gr_filter(&v,acc,out+1,CTL,&m,effective,res);CHECK(out[0]==12345&&out[CTL+1]==12345);CHECK(abs(v.s[3])<=150000&&abs(v.s[4])<=150000);
   if(!effective){for(unsigned i=0;i<CTL;i++)ref[i+1]=gr_output(ref[i+1],acc[i],&m,i);CHECK(!memcmp(out,ref,sizeof out));}
  }
  if(amt)mod_end(t);CHECK(t->p[P_GCUT]==base);
 }
 for(int base=0;base<=127;base++)for(int amt=-64;amt<=63;amt++){
  t->p[P_GRES]=base;t->p[P_M1DST]=MD_GRES;t->p[P_M1AMT]=amt;CHECK(mod_begin(t)==(amt!=0));
  int want=clamp(base+(int)(((((int64_t)32766*amt)>>6)*127)>>15),0,127);CHECK(t->p[P_GRES]==want);
  if(amt)mod_end(t);CHECK(t->p[P_GRES]==base);
 }
 /* Matrix LFO crossings with simultaneous extreme resonance modulation. */
 t->p[P_GCUT]=0;t->p[P_GRES]=64;t->p[P_M1SRC]=MS_LFO;t->p[P_M1DST]=MD_CUT;t->p[P_M1AMT]=63;
 t->p[P_M2SRC]=MS_MODW;t->p[P_M2DST]=MD_GRES;t->lfo_fade=32767;
 voice_t v={0};v.s[7]=-1;unsigned low=0,high=0,zero=0;
 for(unsigned b=0;b<8192;b++){
  unsigned ph=b%1024;t->lfo_val=ph<512?-32767+(int)ph*128:32767-(int)(ph-512)*128;
  t->p[P_M2AMT]=(b/256)&1?63:-64;CHECK(mod_begin(t));vmod_t m={0};m.amp0=m.amp1=32767;mod_voice(t,&t->v[0],&m,0);
  int cut=clamp(m.cutoff/256,-50,50);low+=cut<0;high+=cut>0;zero+=cut==0;
  int32_t a[CTL],out[CTL+2];for(unsigned i=0;i<CTL;i++)a[i]=(i&1)?-65000:65000;
  for(unsigned i=0;i<CTL+2;i++)out[i]=789;gr_filter(&v,a,out+1,CTL,&m,cut,t->p[P_GRES]);
  CHECK(out[0]==789&&out[CTL+1]==789);CHECK(abs(v.s[3])<=150000&&abs(v.s[4])<=150000);mod_end(t);CHECK(t->p[P_GCUT]==0&&t->p[P_GRES]==64);
 }
 CHECK(low&&high&&zero);
 for(unsigned b=0;b<9;b++){vmod_t m={0};m.amp0=m.amp1=32767;int32_t a[CTL],out[CTL]={0},ref[CTL]={0};for(unsigned i=0;i<CTL;i++)a[i]=16000;gr_filter(&v,a,out,CTL,&m,0,127);if(b==8){for(unsigned i=0;i<CTL;i++)ref[i]=gr_output(0,a[i],&m,i);CHECK(!memcmp(out,ref,sizeof out)&&!v.s[3]&&!v.s[4]);}}
 printf("Filter matrix: %u strict checks passed; destination IDs2/26, full bipolar base/depth sweep, dry-zero identity, resonant state/canaries and base restore\n",checks);return 0;
}
