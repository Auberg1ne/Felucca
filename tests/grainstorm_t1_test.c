/* SPDX-License-Identifier: GPL-3.0-only */
#define T1_START_BLOCKS 0
#define OWNERSHIP_LIFECYCLE_MAIN t1_existing_lifecycle_main
#include "ownership_lifecycle_test.c"
static void reset_t1(unsigned mode)
{boot(mode);memset((void*)&t1,0,sizeof t1);}
static void finish_t1(void)
{for(unsigned n=0;n<100000&&!t1.done;n++)render(1);Q(t1.done);}
static uint64_t effects(void)
{
 uint64_t h=hash(0,&fx,sizeof fx);h=hash(h,dly_buf,sizeof dly_buf);
 h=hash(h,cho_buf,sizeof cho_buf);h=hash(h,rev_comb,sizeof rev_comb);
 return hash(h,&rev_u,sizeof rev_u);
}
int main(int argc,char**argv)
{
 if(argc==2){
  (void)argv;reset_t1(V_POLY);fm1_in.notes=1;uint64_t h=snapshot();
  t1_before();ow_poll();t1_after();Q(t1.done&&t1.failures&&snapshot()==h&&ow_state.state==OW_OFF);
  reset_t1(V_POLY);fm1_in.notes=0;t1_before();io_state.depth=1;ow_poll();t1_after();
  Q(!t1.done&&t1.phase==T1_ACTIVATE&&ow_state.command==OW_ACTIVATE&&ow_state.state==OW_OFF);
  io_state.depth=0;ow_poll();t1_after();Q(ow_state.state==OW_OWNED);
  io_state.depth=1;t1_before();Q(!reqs());io_state.depth=0;
  t1_abort();ow_poll();t1_before();Q(t1.done&&ow_state.state==OW_OFF);
  printf("T1 strict: %u checks, activation refusal snapshot and idle abort, no render\n",checks);return 0;
 }
 for(unsigned mode=0;mode<4;mode++){
  reset_t1(mode);song.master_q12=4096;song.g[G_RTYPE]=0;trk[0].p[P_REV]=100;
  trk[0].p[P_E3]=127;trk[0].p[P_ATK]=trk[0].p[P_DEC]=trk[0].p[P_REL]=0;trk[0].p[P_SUS]=127;
  finish_t1();Q(!t1.failures&&t1.seen==7&&ow_state.state==OW_OFF&&t1.checks==12);
  Q(!reqs()&&!comps());
  unsigned wet=0;for(unsigned i=0;i<NELEM(rev_comb);i++)wet|=rev_comb[i]!=0;Q(wet);
  uint64_t h=effects();t1_before();t1_after();Q(h==effects());
 }
 /* Activation over held real MIDI is refused; no adoption or note-off. */
 reset_t1(V_POLY);midi_event(0x90,4,72,100);render(1);
 Q(t1.done&&t1.failures&&ow_state.state==OW_OFF&&sounding(0,72));
 midi_event(0x80,4,72,0);
 /* Scoped STORM STOP preserves a STORM owner on another track. */
 reset_t1(V_POLY);while(t1.phase!=T1_PLAY)render(1);
 Q(storm(1,99,67,0));while(t1.phase!=T1_LIVE_OFF)render(1);
 Q(rid(IO_STORM,1,255,99)&&sounding(1,67));
 /* Intentional session deactivation later cancels all remaining STORM. */
 finish_t1();Q(!t1.failures&&!rid(IO_STORM,1,255,99));
 /* A real accepted LIVE owner keeps DRAIN alive without blocking rendering. */
 reset_t1(V_POLY);while(t1.phase!=T1_DRAIN_START)render(1);
 midi_event(0x90,4,75,100);Q(rid(IO_MIDI,0,4,75));
 while(t1.phase!=T1_EXIT)render(1);
 for(unsigned i=0;i<64;i++)render(1);
 Q(!t1.done&&ow_state.state==OW_DRAIN&&sounding(0,75));
 midi_event(0x90,4,76,100);Q(ad_state.status==AD_DRAIN);
 midi_event(0x80,4,75,0);finish_t1();Q(!t1.failures&&ow_state.state==OW_OFF);
 /* Independent same-pitch live ownership must survive the script's last off.
  * The final-owner assertion fails closed rather than muting that owner. */
 reset_t1(V_POLY);while(t1.phase!=T1_PLAY)render(1);
 midi_event(0x90,4,60,100);Q(rid(IO_MIDI,0,4,60));finish_t1();
 Q(t1.failures&&ow_state.state==OW_DRAIN&&sounding(0,60)&&rid(IO_MIDI,0,4,60));
 midi_event(0x80,4,60,0);
 for(unsigned i=0;i<8192&&ow_state.state!=OW_OFF;i++)render(1);Q(ow_state.state==OW_OFF);
 /* A replacement identity cannot be released by a stale script ticket. */
 reset_t1(V_POLY);while(t1.phase!=T1_PLAY)render(1);
 uint64_t old=t1.ticket[0];Q(t1_off(0,IO_MIDI));
 uint8_t note=60;io_begin(IO_MIDI,&trk[0],0,60,IO_ON,60);Q(ol_prepare(1,&note));
 io_component(60,IO_DISPATCH);trk_note_on(&trk[0],60,96);io_end();
 Q(ol_state.request[t1_find(IO_MIDI)-1].ticket>old);
 Q(!t1_off(0,IO_MIDI)&&sounding(0,60));
 /* Abort fences admission, but retains that replacement until its valid off. */
 t1_abort();render(1);Q(ow_state.state==OW_DRAIN&&sounding(0,60));
 io_begin(IO_MIDI,&trk[0],0,60,IO_OFF,60);io_component(60,IO_DISPATCH);trk_note_off(&trk[0],60);io_end();
 for(unsigned i=0;i<8192&&ow_state.state!=OW_OFF;i++)render(1);Q(ow_state.state==OW_OFF);
 printf("T1: %u checks, four modes, scoped cancellation, wet tails, unrelated owner, stale ticket; state=%zu\n",checks,sizeof t1);
 return 0;
}
