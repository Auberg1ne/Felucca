/* SPDX-License-Identifier: GPL-3.0-only */
#define main reused_metadata_cases
#include "ownership_shadow_metadata_test.c"
#undef main
int main(void)
{
 for(unsigned pending=0;pending<2;pending++){
  clear();uint8_t note=60,dup[4]={60,60,60,60};uint64_t live;
  if(!pending)live=admit(IO_MIDI,0,4,60,1,&note,1);
  else{
   io_begin(IO_MIDI,&trk[0],4,60,IO_ON,60);Q(ol_prepare(1,&note));io_component(60,IO_DISPATCH);vl_result_t r;vl_begin(&r,&trk[0],VL_ON,60);vl_pending(&trk[0],0);trk[0].xp_n=1;trk[0].xp_note[0]=60;vl_end(&r,&trk[0]);io_end();live=ol_state.request[0].ticket;
  }
  for(unsigned i=0;i<95;i++)Q(admit(IO_STORM,0,255,i,i<2?4:3,dup,0));Q(used()==96);
  if(pending){
   /* Shared suppression in actual input_on links the existing queue token. */
   for(unsigned i=0;i<OL_COMPONENTS;i++)if(ol_state.component[i].request>1){
#ifdef OL_INDEXED_COMPONENTS
    ol_set_pending(&ol_state.component[i],vl_tracks[0].pending[0]);
#else
    ol_state.component[i].pending=vl_tracks[0].pending[0];
#endif
    ol_state.component[i].flags|=OL_PENDING;
   }
#ifdef OL_INDEXED_COMPONENTS
   Q(ol_state.pending_refs[0][0]==288&&ol_state.pending_count[0]==288);
#endif
   Q(!ol_cancel(IO_STORM,0).mask);Q(!OL_RETIRED_TOKEN(0,0));ol_release(live);Q(OL_RETIRED_TOKEN(0,0));
  }else{unsigned group=ol_state.slot_group[0];Q(group&&ol_owners(group)==288);Q(!ol_cancel(IO_STORM,0).mask&&ol_owners(group)==1);Q(ol_release(live).mask==1);}
#ifdef OL_INDEXED_COMPONENTS
  Q(!ol_state.used_components&&!ol_state.used_requests);for(unsigned i=0;i<OL_COMPONENTS/32;i++)Q(!ol_state.component_bits[i]);
#endif
 }
 printf("index/alias pressure: %u checks; 96 requests/288 shared references; no overflow or ownership loss\n",checks);return 0;
}
