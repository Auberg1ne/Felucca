/* SPDX-License-Identifier: GPL-3.0-only */
/* Actual mixer hook + real ownership predicates. No operational lease oracle. */
#include "c1_host.h"
static unsigned failure,ran,waited;
static int sm_test_run(void(*fn)(uint32_t),uint32_t arg)
{
 ++ran;
 if(failure==1)return 0; /* rejected dispatch */
 if(failure==2)return 1; /* accepted, no completion: modeled hold-before-fallback */
 if(!failure)return c1h_run(fn,arg);
 fn(arg);return 1;
}
static int sm_test_wait(void){++waited;if(!failure)return c1h_wait();return failure==2||failure==3?-1:0;}
#undef C1_RUN
#undef C1_WAIT
#define C1_RUN(fn,arg) sm_test_run(fn,arg)
#define C1_WAIT() sm_test_wait()
#define EDITOR_TEST_NO_MAIN 1
#include "editor_test.c"
static unsigned checks;
#define Q(x) do{++checks;if(!(x)){fprintf(stderr,"U43b2a line%u %s\n",__LINE__,#x);return 2;}}while(0)
static int result(unsigned expected)
{
 unsigned r=255;Q(sm_take_result(&sm_mail,&r));Q(r==expected);Q(!sm_take_result(&sm_mail,&r));return 0;
}
#define BUSY(set,undo) do{set;Q(sm_submit(&sm_mail,SM_ACQUIRE));sm_joined_poll(1);Q(!result(SM_MUSIC_BUSY));undo;}while(0)
int main(void)
{
 reset();Q(sizeof sm_mail==3);Q(sm_music_quiet());unsigned r=0;
 Q(!sm_submit(&sm_mail,0));Q(!sm_take_result(&sm_mail,&r));
 Q(sm_submit(&sm_mail,SM_ACQUIRE));Q(sm_mail.phase==SM_REQUEST);
 Q(!sm_submit(&sm_mail,SM_RELEASE));Q(!sm_take_result(&sm_mail,&r));
 int32_t out[CTL*2];setenv("C1_MASK","1",1);
 mix_block(out,CTL);Q(ran==1&&waited==1);Q(!result(SM_FENCE_UNAVAILABLE));
 /* No sequence counter to wrap; every result must be consumed. */
 for(unsigned i=0;i<10000;i++){
  Q(sm_submit(&sm_mail,SM_ACQUIRE));Q(!sm_submit(&sm_mail,SM_ACQUIRE));
  sm_joined_poll(1);Q(!result(SM_FENCE_UNAVAILABLE));
 }
 for(failure=1;failure<=3;failure++){
  Q(sm_submit(&sm_mail,SM_ACQUIRE));mix_block(out,CTL);Q(!result(SM_JOIN_FAILED));
 }
 failure=0;
 Q(sm_submit(&sm_mail,SM_ACQUIRE));sm_joined_poll(0);Q(!result(SM_JOIN_FAILED));
 Q(sm_submit(&sm_mail,SM_RELEASE));mix_block(out,CTL);Q(!result(SM_ALREADY_OFF));
 BUSY(song.playing=1,song.playing=0);BUSY(transport_req=1,transport_req=0);
 BUSY(cin_left=1,cin_left=0);BUSY(ow_state.state=OW_OWNED,ow_state.state=OW_OFF);
 BUSY(ow_state.state=OW_DRAIN,ow_state.state=OW_OFF);
 BUSY(ad_state.active=1,ad_state.active=0);BUSY(io_state.depth=1,io_state.depth=0);
 BUSY(ol_state.used_requests=1,ol_state.used_requests=0);
 BUSY(ol_state.pending_count[0]=1,ol_state.pending_count[0]=0);
 BUSY(vl_tracks[0].pending[0]=1,vl_tracks[0].pending[0]=0);
 BUSY(vl_tracks[0].slot[0].published=1,vl_tracks[0].slot[0].published=0);
 BUSY(ol_state.fault=1,ol_state.fault=0);BUSY(trk[0].v[0].active=1,trk[0].v[0].active=0);
 BUSY(trk[0].p[P_AHOLD]=1,trk[0].p[P_AHOLD]=0);
 BUSY(midi_ch[0].pedal=1,midi_ch[0].pedal=0);
 BUSY(fm1_in.notes=1,fm1_in.notes=0);
 BUSY(ga.command=1,ga.command=0);BUSY(ga.state=GA_PLAYING,ga.state=GA_IDLE);
 BUSY(g2_mailbox.ready=1,g2_mailbox.ready=0);
#if FELUCCA_GRAINSTORM_HOLD
 BUSY(gh.enabled=1,gh.enabled=0);BUSY(gh.valid=1,gh.valid=0);
#endif
 /* Refused requests do not create an input fence: real input stays musical.
  * These checks explicitly do NOT claim entire-lease coverage. */
 host_preset(&trk[0],ENGI_GRAIN,0);trk[0].p[P_VOICE]=V_POLY;
 Q(sm_submit(&sm_mail,SM_ACQUIRE));midi_note_event(0,60,100);
 Q(!sm_music_quiet());mix_block(out,CTL);Q(!result(SM_MUSIC_BUSY));
 midi_note_event(0,60,0); /* ordinary release path, no owner cancellation */
 Q(!ed_smp_maintenance_permitted());Q(ed_smp_begin(0,256)==1);
 Q(!host_writes&&!host_erases);
 printf("U43b2a checks=%u joined refusal mailbox PASS; acquisition/fence INCOMPLETE\n",checks);return 0;
}
