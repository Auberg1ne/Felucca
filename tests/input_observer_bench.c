/* SPDX-License-Identifier: GPL-3.0-only */
/* Discarding synchronous sink: measure observer overhead, not trace I/O. */
#define UI_TEST_NO_MAIN 1
#ifndef INPUT_UI_SOURCE
#define INPUT_UI_SOURCE "ui_test.c"
#endif
#include INPUT_UI_SOURCE
int main(void)
{
 ui_power_on();song.g[G_ROUTE]=1;song.sel=0;
 for(unsigned t=0;t<4;t++){host_preset(&trk[t],ENGI_GRAIN,0);trk[t].p[P_VOICE]=V_POLY;}
 uint64_t start=now_ns();
 for(unsigned i=0;i<20000;i++){
  song.sel=i%4;midi_note_event(4,48+i%24,100);midi_note_event(4,48+i%24,0);
 }
 uint64_t elapsed=now_ns()-start,h=14695981039346656037ull;
 const unsigned char*p=(const unsigned char*)trk;for(unsigned i=0;i<sizeof trk;i++)h=(h^p[i])*1099511628211ull;
 printf("%.3f %016llx\n",(double)elapsed/40000,(unsigned long long)h);return 0;
}
