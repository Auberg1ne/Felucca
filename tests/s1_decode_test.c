/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
#include <assert.h>
int main(int argc,char**argv)
{
 assert(argc==2);ui_power_on();assert(SMP_USER_SLOTS==8&&SMP_NALL==15&&P_COUNT==119);
 const unsigned ids[]={0,2,3,13,14};const char*names[]={"CELLO","GTR","HIT","ORCH","PIANO"};unsigned total=0;
 for(unsigned k=0;k<5;k++){
  assert(!strcmp(SMP_ALL_NAMES[ids[k]],names[k]));unsigned f=smp_factory_from_source(ids[k]);assert(f<SMP_NFACTORY);const smp_zone_t*z=&SMP_ZONES[SMP_SETS[f].z0];
  assert(z->n&&z->off+((z->n+1)/2)<=sizeof SMP_DATA&&z->rate==32768&&z->ls==z->n&&z->le==z->n&&!z->looped);
  char path[512];snprintf(path,sizeof path,"%s/%s.raw",argv[1],names[k]);FILE*out=fopen(path,"wb");assert(out);int32_t pred=0,idx=0;voice_t v={0};
  for(unsigned n=0;n<z->n;n++){
   int32_t x=gr_dec(z,n,&pred,&idx);assert(x==sample_next(z,&v,0)&&idx>=0&&idx<=88&&x>=-32768&&x<=32767);assert(v.ph[0]==n+1);fputc(x&255,out);fputc((uint32_t)x>>8&255,out);total++;
  }
  assert(!fclose(out));
 }
 assert(smp_source_orig(1)==0&&smp_source_orig(4)==0);
 for(unsigned k=0;k<8;k++){assert(smp_user_from_source(k+5)==k);char name[8];snprintf(name,sizeof name,"USR%u",k+1);assert(!strcmp(SMP_ALL_NAMES[k+5],name));}
 printf("S1 actual gr_dec/sample_next: %u complete decoded frames, 5 zones; aliases and eight user IDs unchanged\n",total);return 0;
}
