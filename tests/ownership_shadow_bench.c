/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#ifndef SHADOW_UI_SOURCE
#define SHADOW_UI_SOURCE "ui_test.c"
#endif
#include SHADOW_UI_SOURCE
int main(int argc,char**argv)
{
 unsigned cleanup=argc>1?atoi(argv[1]):0;ui_power_on();song.g[G_ROUTE]=1;song.sel=0;
 for(unsigned t=0;t<4;t++){host_preset(&trk[t],ENGI_GRAIN,0);trk[t].p[P_VOICE]=V_POLY;}
 uint64_t start;
 if(cleanup){
  for(unsigned i=0;i<96;i++){song.sel=i%4;midi_note_event(4,i,100);}start=now_ns();midi_control(4,123,0);
 }else{
  start=now_ns();for(unsigned i=0;i<20000;i++){song.sel=i%4;midi_note_event(4,48+i%24,100);midi_note_event(4,48+i%24,0);}
 }
 uint64_t elapsed=now_ns()-start,h=14695981039346656037ull;
 const uint8_t*p=(const uint8_t*)trk;for(unsigned i=0;i<sizeof trk;i++)h=(h^p[i])*1099511628211ull;
#if FELUCCA_OWNERSHIP_SHADOW
 /* Consume the shadow state OUTSIDE the timed region. Keep the compiler from
  * deleting an unobserved state machine; not measuring trace serialization. */
 uint64_t ledger=14695981039346656037ull;p=(const uint8_t*)&ol_state;for(unsigned i=0;i<sizeof ol_state;i++)ledger=(ledger^p[i])*1099511628211ull;
 fprintf(stderr,"ledger=%016llx gap=%u capacity=%u\n",(unsigned long long)ledger,ol_state.gap_tracks,ol_state.capacity);
#endif
 printf("%.3f %016llx\n",(double)elapsed/(cleanup?1:40000),(unsigned long long)h);return 0;
}
