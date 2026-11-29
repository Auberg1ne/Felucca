/* SPDX-License-Identifier: GPL-3.0-only */
#define OWNERSHIP_TEST_MAIN release_legacy_scenarios
#include "ownership_shadow_test.c"
#undef OWNERSHIP_TEST_MAIN
#if !FELUCCA_OWNED_RELEASE_TEST
#error "requires explicit test gate"
#endif
static void start(unsigned mode,unsigned priority)
{or_enabled=ot_enabled=0;fresh();or_destroy_mask=or_status=0;trk[0].p[P_VOICE]=mode;trk[0].p[P_PRIO]=priority;or_enabled=ot_enabled=1;}
static uint64_t storm(unsigned ti,unsigned key,unsigned note)
{
 track_t*t=&trk[ti];io_begin(IO_STORM,t,255,key,IO_ON,note);uint8_t p=note;Q(ol_prepare(1,&p));io_component(note,IO_DISPATCH);trk_note_on(t,note,100);io_end();unsigned id=rid(IO_STORM,ti,255,key);Q(id);valid();return ol_state.request[id-1].ticket;
}
static unsigned release_gates(unsigned ti,unsigned note)
{unsigned n=0;for(unsigned i=0;i<NVOICE;i++)n+=trk[ti].v[i].gate&&trk[ti].v[i].note==note;return n;}
static void seqnote(unsigned ti,unsigned note)
{track_t*t=&trk[ti];step_t *s=&t->step[0];memset(s,0,sizeof *s);s->n=1;s->note[0]=note;s->time=ST_NOTE;seq_step(t,s,0,div_samples(2),0);valid();}
static void musical(void)
{
 for(unsigned mode=0;mode<4;mode++)for(unsigned pr=0;pr<3;pr++){
  start(mode,pr);midi_event(0x90,4,60,100);uint64_t a=storm(0,1,60);Q(release_gates(0,60));
  midi_event(0x80,4,60,0);Q(release_gates(0,60)&&rid(IO_STORM,0,255,1));Q(or_release_ticket(a));Q(!release_gates(0,60));Q(!or_release_ticket(a));render(2);
  start(mode,pr);seqnote(0,60);a=storm(0,1,60);seq_release(&trk[0]);Q(release_gates(0,60));Q(or_release_ticket(a));Q(!release_gates(0,60));render(2);
  start(mode,pr);midi_event(0x90,4,60,100);midi_event(0x90,5,60,100);seqnote(0,60);a=storm(0,1,60);
  Q(ot_key_press(0,&trk[0],60));Q(or_cancel_storm(0)==1);Q(release_gates(0,60));seq_stop();Q(release_gates(0,60));midi_event(0x80,4,60,0);Q(release_gates(0,60));key_off(0,&trk[0]);Q(release_gates(0,60));midi_event(0x80,5,60,0);Q(!release_gates(0,60));render(2);
  /* Root/chord release on original track, regardless of current selection. */
  start(mode,pr);trk[0].p[P_CHRD]=CH_MAJ7;Q(ot_key_press(0,&trk[0],60));a=storm(0,1,64);song.sel=2;key_off(0,&trk[0]);Q(release_gates(0,64));Q(or_release_ticket(a));Q(!release_gates(0,64));render(2);
  /* Live repeated MIDI replacement cannot cut the independent STORM group. */
  start(mode,pr);midi_event(0x90,4,60,100);a=storm(0,1,60);midi_event(0x90,4,60,100);Q(release_gates(0,60)&&ad_state.status==AD_COMMITTED);Q(or_release_ticket(a));Q(release_gates(0,60));midi_event(0x80,4,60,0);Q(!release_gates(0,60));render(2);
  /* Pedal and CC123 retain independent ownership. CC120 is explicit track panic. */
  start(mode,pr);midi_event(0x90,4,60,100);a=storm(0,1,60);midi_control(4,64,127);midi_control(4,123,0);Q(release_gates(0,60)&&rid(IO_MIDI,0,4,60));midi_control(4,64,0);Q(release_gates(0,60)&&!rid(IO_MIDI,0,4,60));Q(or_cancel_storm(0)==1&&!release_gates(0,60));render(2);
  start(mode,pr);a=storm(0,1,60);uint64_t b=storm(1,2,67);Q(ot_key_press(0,&trk[0],60));midi_event(0x90,4,60,100);midi_control(4,120,0);Q(!release_gates(0,60)&&!rid(IO_STORM,0,255,1)&&!kb_chn[0]&&release_gates(1,67));Q(!or_release_ticket(a));Q(or_release_ticket(b));render(2);
  /* Existing mono/legato priorities and re-selection, never a new allocator. */
  if(mode!=V_POLY){
   start(mode,pr);a=storm(0,1,60);b=storm(0,2,67);unsigned selected=pr==1?60:67,other=selected==60?67:60;
   Q(trk[0].mono_note==selected);Q(or_release_ticket(selected==60?a:b));Q(trk[0].mono_note==other&&release_gates(0,other));Q(or_release_ticket(selected==60?b:a));Q(!release_gates(0,other));render(2);
  }
 }
}
static void lifecycle(void)
{
 start(V_POLY,0);trk[0].xf_on=1;trk[0].xf=XF_BLOCKS;uint64_t a=storm(0,1,60),b=candidate(IO_SEQ,0,255,60,1,(uint8_t[]){60});Q(b); /* link actual pending suppression */
 io_begin(IO_SEQ,&trk[0],255,60,IO_ON,60);uint8_t p=60;Q(ol_prepare(1,&p));io_component(60,IO_SHARED);io_end();
 Q(or_release_ticket(a)&&trk[0].xp_n==1);IO_OFF_(IO_SEQ,&trk[0],60);Q(trk[0].xp_n==0);render(8);Q(!release_gates(0,60)&&!ol_state.orphan_replay);
 /* Replacing a queued same-pitch incarnation must not let an old full-token
  * release cancel the newer queue entry. */
 start(V_POLY,0);trk[0].xf_on=1;trk[0].xf=XF_BLOCKS;a=storm(0,1,60);b=storm(0,2,60);Q(component(rid(IO_STORM,0,255,1),0)->flags&OL_LOST);Q(or_release_ticket(a)&&trk[0].xp_n==1);Q(or_release_ticket(b)&&!trk[0].xp_n);render(8);Q(!release_gates(0,60));
 /* Final pending cancellation, no orphan acoustic replay. */
 start(V_POLY,0);trk[0].xf_on=1;trk[0].xf=XF_BLOCKS;a=storm(0,1,60);Q(or_release_ticket(a)&&!trk[0].xp_n);render(8);Q(!release_gates(0,60));
 /* Unsupported mixed incarnation is refused acoustically, not sent through
  * pitch-only release. Non-POLY pending transitions are outside this slice. */
 start(V_POLY,0);a=storm(0,1,60);trk[0].xf_on=1;trk[0].xf=XF_BLOCKS;b=storm(0,2,60);Q(!trk[0].xp_n&&component(rid(IO_STORM,0,255,2),0)->flags&OL_REFUSED);Q(or_release_ticket(b)&&release_gates(0,60));Q(or_release_ticket(a)&&!release_gates(0,60));render(8);
 start(V_MONO,0);a=storm(0,1,60);trk[0].xf_on=1;Q(!or_release_ticket(a)&&release_gates(0,60)&&or_status==OR_UNSUPPORTED);trk[0].xf_on=0;Q(or_release_ticket(a));
 /* Natural completion: stale logical release may not touch later generation. */
 start(V_POLY,0);a=storm(0,1,60);unsigned slot=0;while(!trk[0].v[slot].gate)slot++;trk[0].v[slot].active=trk[0].v[slot].gate=0;VL_FINISH(&trk[0],&trk[0].v[slot]);VL_RECONCILE();OL_RECONCILE();b=storm(0,2,64);Q(or_release_ticket(a)&&release_gates(0,64));Q(or_release_ticket(b));render(2);
 /* Steal/reuse, retained old ticket, no automatic respawn. */
 start(V_POLY,0);a=storm(0,1,100);unsigned oldid=rid(IO_STORM,0,255,1);uint64_t oldgen=0;for(unsigned k=0;k<NVOICE;k++)if(trk[0].v[k].gate)oldgen=vl_tracks[0].slot[k].generation;
 for(unsigned i=0;i<24;i++)storm(i%4,10+i,40+i);Q(component(oldid,0)->flags&OL_LOST);b=storm(0,90,100);Q(release_gates(0,100));
 unsigned newslot=0;while(!trk[0].v[newslot].gate||trk[0].v[newslot].note!=100)newslot++;vl_tracks[0].slot[newslot].completed=oldgen;vl_tracks[0].slot[newslot].published=1;VL_RECONCILE();OL_RECONCILE();Q(vl_tracks[0].stale);
 Q(or_release_ticket(a)&&release_gates(0,100));Q(!or_release_ticket(a)&&release_gates(0,100));Q(or_release_ticket(b)&&!release_gates(0,100));render(2);
 /* Partial UNISON remains one shared group with its surviving logical owners. */
 start(V_UNISON,0);for(unsigned t=1;t<4;t++)for(unsigned j=0;j<(t==3?2:3);j++)storm(t,t*8+j,40+t*8+j);a=storm(0,1,60);unsigned id=rid(IO_STORM,0,255,1);Q(component(id,0)->flags&OL_PARTIAL);midi_event(0x90,4,60,100);Q(or_release_ticket(a)&&release_gates(0,60));midi_event(0x80,4,60,0);Q(!release_gates(0,60));render(2);
 /* Acoustically refused admission has no physical release authority. */
 start(V_POLY,0);trk[0].p[P_MUTE]=1;a=storm(0,1,60);Q(!release_gates(0,60));Q(or_release_ticket(a)&&!release_gates(0,60));trk[0].p[P_MUTE]=0;render(2);
 /* Unknown direct releases fail closed; mode/ARP changes are not supported. */
 start(V_POLY,0);a=storm(0,1,60);trk_note_off(&trk[0],60);Q(release_gates(0,60)&&or_status==OR_STALE);trk[0].p[P_AMODE]=1;Q(!or_release_ticket(a)&&release_gates(0,60));trk[0].p[P_AMODE]=0;trk[0].p[P_VOICE]=V_MONO;Q(!or_release_ticket(a)&&release_gates(0,60));trk[0].p[P_VOICE]=V_POLY;Q(or_release_ticket(a));
 /* Explicit panic destroys only the requested track and discards old identities. */
 start(V_POLY,0);a=storm(0,1,60);b=storm(1,2,67);panic_req=1;render(1);Q(!release_gates(0,60)&&!or_release_ticket(a)&&release_gates(1,67));Q(or_release_ticket(b));
}
static void pressure(void)
{
 start(V_POLY,0);uint64_t first=0;for(unsigned i=0;i<96;i++){uint64_t t=storm(0,i,60);if(!i)first=t;}Q(reqs()==96);uint64_t serial=ol_state.serial;Q(or_cancel_storm(0)==96&&ol_state.serial==serial&&!reqs()&&!release_gates(0,60));Q(!or_release_ticket(first));
 start(V_POLY,0);midi_event(0x90,4,60,100);uint8_t notes[4]={65,67,69,71};for(unsigned i=0;i<71;i++)Q(candidate(IO_STORM,i%4,255,i,4,notes));Q(candidate(IO_STORM,0,255,100,3,notes));Q(comps()==288);
 trk[0].p[P_CHRD]=CH_MAJ7;unsigned id=rid(IO_MIDI,0,4,60);uint64_t ticket=ol_state.request[id-1].ticket;voice_t before[NVOICE];memcpy(before,trk[0].v,sizeof before);midi_event(0x90,4,60,100);Q(ad_state.status==AD_CAPACITY&&ol_state.request[id-1].ticket==ticket&&!memcmp(before,trk[0].v,sizeof before)&&midi_notes[4][60]);
 /* Full capacity must not block producer cancellation or release allocation. */
 serial=ol_state.serial;Q(or_cancel_storm(0)>0&&ol_state.serial==serial&&release_gates(0,60));midi_event(0x80,4,60,0);Q(!release_gates(0,60));render(2);
 start(V_POLY,0);first=storm(0,1,60);ol_state.fault=1;Q(!or_release_ticket(first)&&release_gates(0,60));or_destroy_begin(&trk[0]);trk_all_off(&trk[0]);or_destroy_end(&trk[0]);Q(!reqs()&&!release_gates(0,60));
}
int main(void)
{musical();lifecycle();pressure();printf("owned release: %u checks; PCM=%016llx; no ownership allocations on release\n",checks,(unsigned long long)signature);return 0;}
