/* SPDX-License-Identifier: GPL-3.0-only */
/* Parent unsafe oracle remains unchanged in u43_sample_safety_test.c/U4.3 logs. */
#define EDITOR_TEST_NO_MAIN 1
#include "editor_test.c"
static unsigned count;
#define Q(x) do{count++;if(!(x)){fprintf(stderr,"U43b %u: %s\n",__LINE__,#x);return 2;}}while(0)
static uint8_t before[sizeof host_nor];
static int refusals(void){
 uint8_t a[640]={0},data[256]={0};memcpy(before,host_nor,sizeof before);unsigned writes=host_writes,erases=host_erases,transport=transport_req;
 for(unsigned k=0;k<8;k++){
  a[0]=k;a[1]=0;a[2]=2;a[3]=0;Q(request(11,a,4)==8&&host_wire[6]==1);
  a[1]=0;a[2]=4;a[3]=0;unsigned n=pack7(data,sizeof data,a+4);Q(request(12,a,n+4)==11&&host_wire[9]==1);
  smp_user_hdr_t h={0};h.magic=SMP_USER_MAGIC;h.version=1;h.nz=1;h.data_len=256;h.crc=st_crc32(data,256);h.zone[0].n=512;h.zone[0].le=511;h.zone[0].rate=32768;h.zone[0].hi=127;
  n=pack7((uint8_t*)&h,sizeof h,a+1);Q(request(13,a,n+1)==8&&host_wire[6]==1);Q(request(14,a,1)==8&&host_wire[6]==1);
 }
 Q(writes==host_writes&&erases==host_erases&&!memcmp(before,host_nor,sizeof before)&&transport==transport_req);
 smp_alloc_desc_t d=smp_journal_header();Q(ed_smp_journal_write(0,&d)==1);Q(writes==host_writes&&erases==host_erases);
 uint8_t put[]={0,32};Q(request(67,put,2)==9&&host_wire[7]!=0);Q(writes==host_writes&&erases==host_erases);return 0;
}
int main(void){
 reset();Q(P_COUNT==119&&SMP_USER_SLOTS==8);Q(!refusals());
 for(unsigned t=0;t<4;t++){set_engine_of(&trk[t],ENGI_GRAIN);trk[t].engine=ENGI_GRAIN;trk[t].p[P_VOICE]=V_POLY;trk[t].p[P_AMODE]=trk[t].p[P_AHOLD]=0;}
#if FELUCCA_GRAINSTORM_ALPHA
 ga_play();{int32_t out[CTL*2];mix_block(out,CTL);mix_block(out,CTL);}Q(ga.state==GA_PLAYING&&ow_state.state==OW_OWNED);
 ga.window=1;Q(ot_key_press(0,&trk[0],60));ga.window=0;
#else
 (void)trk_note_on(&trk[0],60,100);
#endif
 unsigned active=0;for(unsigned i=0;i<NVOICE;i++)active+=!!trk[0].v[i].active;Q(active&&!transport_busy());Q(!refusals());
#if FELUCCA_GRAINSTORM_ALPHA
 Q(ga.state==GA_PLAYING&&ow_state.state==OW_OWNED);
#endif
 unsigned after=0;for(unsigned i=0;i<NVOICE;i++)after+=!!trk[0].v[i].active;Q(after==active);
 song.playing=1;transport_req=1;Q(!refusals());Q(song.playing&&transport_req==1);
 flash_ok=0;Q(!ed_smp_maintenance_permitted());Q(ed_smp_begin(0,256)==1);Q(!host_writes&&!host_erases);
 printf("U43b checks=%u sample writes fail closed; no lease acquisition; musical ownership preserved\n",count);return 0;
}
