/* SPDX-License-Identifier: GPL-3.0-only */
#define U32_NO_MAIN
#include "u32_storm_ui_test.c"
#undef U32_NO_MAIN
int main(int argc,char**argv)
{
 Q(argc==2);fixture();char name[40];
 for(unsigned k=0;k<4;k++){
  song.sel=k;trk[k].p[P_GTYPE]=k;g2_ui.desired.mask=1u<<k;ui.page=storm_page(GR_STORM);
  snprintf(name,sizeof name,"selected-track-%u",k+1);scene(argv[1],name,1,0);
 }
 puts("PASS selected channel headers and four participation masks");return 0;
}
