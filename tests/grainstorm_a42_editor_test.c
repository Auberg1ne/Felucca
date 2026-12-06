/* SPDX-License-Identifier: GPL-3.0-only */
#define EDITOR_TEST_NO_MAIN 1
#include "editor_test.c"
int main(void)
{
 reset();set_engine_of(TSEL,ENGI_GRAIN);TSEL->engine=ENGI_GRAIN;
 for(unsigned t=0;t<4;t++)for(unsigned k=0;k<2;k++){
  unsigned id=k?P_AHOLD:P_AMODE;uint8_t a[4]={(uint8_t)t,(uint8_t)id,1,64};
  assert(request(ED_TRACK_PARAM,a,4)>5&&trk[t].p[id]==1);
  assert(request(ED_TRACK_PARAM,a,2)>5&&ed_rv(host_wire+7)==1);
  a[2]=0;assert(request(ED_TRACK_PARAM,a,4)>5&&!trk[t].p[id]);
 }
 for(unsigned k=0;k<2;k++){
  unsigned id=k?P_AHOLD:P_AMODE;uint8_t a[4]={0,(uint8_t)id,1,64};
  assert(request(ED_SET,a,4)>5&&TSEL->p[id]==1);assert(request(ED_GET,a,2)>5&&ed_rv(host_wire+7)==1);
  a[2]=0;assert(request(ED_SET,a,4)>5&&!TSEL->p[id]);
 }
 assert(P_COUNT==119&&ED_LEGACY_COUNT==118);puts("A4.2 unchanged actual SET/GET/TRACK_PARAM legacy IDs17/23: 30 wire assertions PASS");return 0;
}
