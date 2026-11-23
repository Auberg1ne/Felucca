/* SPDX-License-Identifier: GPL-3.0-only */
#define EDITOR_TEST_NO_MAIN 1
#include "editor_test.c"
static unsigned checks;
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"mod editor %u: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 reset();set_engine_of(TSEL,ENGI_GRAIN);TSEL->engine=ENGI_GRAIN;
 for(unsigned d=0;d<MD_N;d++){
  for(unsigned slot=0;slot<4;slot++){uint8_t set[]={0,P_M1DST+3*slot,d,64};CHECK(request(ED_SET,set,sizeof set)>5);CHECK(TSEL->p[P_M1DST+3*slot]==(int)d);}
  CHECK(up_store(0,"MOD")==3);for(unsigned slot=0;slot<4;slot++)CHECK(up_value(up_rec(0),P_M1DST+3*slot)==(int)d);
  for(unsigned slot=0;slot<4;slot++)TSEL->p[P_M1DST+3*slot]=0;
  CHECK(!up_load(0));for(unsigned slot=0;slot<4;slot++)CHECK(TSEL->p[P_M1DST+3*slot]==(int)d);
 }
 uint8_t desc[]={0,P_M1DST};CHECK(request(ED_DESC,desc,2)>5);CHECK(ed_rv(host_wire+10)==29);
 for(unsigned d=0;d<MD_N;d++){unsigned found=0;for(unsigned i=0;i+strlen(N_MDST[d])<host_wire_n;i++)found|=!memcmp(host_wire+i,N_MDST[d],strlen(N_MDST[d]));CHECK(found);}
 CHECK(P_COUNT==119&&sizeof(up_rec_t)==192&&sizeof(project_store_t)==3840);
 printf("Matrix editor/presets: %u strict checks passed; all30 IDs/four slots, scalar, complete enum metadata and preset reload\n",checks);return 0;
}
