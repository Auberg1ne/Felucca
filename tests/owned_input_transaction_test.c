/* SPDX-License-Identifier: GPL-3.0-only */
#define OWNERSHIP_TEST_MAIN transaction_legacy_scenarios
#include "ownership_shadow_test.c"
#undef OWNERSHIP_TEST_MAIN
#if !FELUCCA_OWNED_INPUT_TEST
#error "qualification requires test-controlled transaction"
#endif
static uint64_t physical(void)
{
 uint64_t h=14695981039346656037ull;
#define H(x) h=hash(h,&(x),sizeof(x))
 H(trk);H(vage);H(mod_seed);H(gr_rng);H(midi_notes);H(midi_ch);H(midi_owners);H(mchord);H(chord_last);
 H(kb_note);H(kb_trk);H(kb_chord);H(kb_chn);H(midi_bend_target);H(midi_seen);H(midi_hint);
 H(vl_tracks);H(io_state);H(last_note);
 /* Preflight may count work. Exclude only that diagnostic counter, never any
  * identity, allocation, gap/fault, controller or acoustic state. Test-only copy. */
 uint8_t ledger[sizeof ol_state];memcpy(ledger,&ol_state,sizeof ledger);
 memset(ledger+((uint8_t*)&ol_state.loops-(uint8_t*)&ol_state),0,sizeof ol_state.loops);
 h=hash(h,ledger,sizeof ledger);
#undef H
 return h;
}
static void start(void){ot_enabled=0;fresh();ot_enabled=1;}
static void full_components(void)
{
 uint8_t four[4]={60,64,67,71},three[3]={60,64,67};
 while(OL_COMPONENTS-ol_state.used_components>=4){unsigned i=reqs();Q(candidate(IO_STORM,i%4,255,i,4,four));}
 unsigned left=OL_COMPONENTS-ol_state.used_components;
 if(left)Q(candidate(IO_STORM,0,255,120,left,three));
 Q(comps()==OL_COMPONENTS);valid();
}
static void midi(unsigned ch,unsigned note,unsigned vel){midi_event(0x90,ch,note,vel);}
static uint64_t rejection_audio(unsigned rejected)
{
 start();midi(4,60,100);render(2);full_components();trk[0].p[P_CHRD]=CH_MAJ7;
 uint64_t before=physical();if(rejected)midi(4,60,100);Q(physical()==before);
 if(rejected)Q(ad_state.status==AD_CAPACITY&&!ad_state.active&&!ad_state.legacy_started&&!ad_state.tainted);
 uint64_t h=14695981039346656037ull;
 for(unsigned b=0;b<8;b++){int32_t out[CTL*2];mix_block(out,CTL);h=hash(h,out,sizeof out);valid();}
 return h;
}
static void refusal_cases(void)
{
 for(unsigned mode=0;mode<4;mode++)for(unsigned priority=0;priority<3;priority++)for(unsigned t=0;t<4;t++){
  start();song.sel=t;trk[t].p[P_VOICE]=mode;trk[t].p[P_PRIO]=priority;
  midi(4,60,100);midi(5,60,100);render(1);
  unsigned id=rid(IO_MIDI,t,4,60);Q(id);uint64_t ticket=ol_state.request[id-1].ticket;
  /* Metadata fault is a legitimate failed preflight even when replacement can
   * reclaim a same-sized chord. No OFF, chord mutation or controller init. */
  ol_state.fault=1;uint64_t before=physical();midi(4,60,100);
  Q(physical()==before&&ad_state.status==AD_FAULT&&!ad_state.active);Q(ol_state.request[id-1].ticket==ticket);
  ol_state.fault=0;midi(4,60,0);Q(!rid(IO_MIDI,t,4,60)&&rid(IO_MIDI,t,5,60));midi(5,60,0);render(1);
  start();song.sel=t;trk[t].p[P_VOICE]=mode;trk[t].p[P_PRIO]=priority;
  Q(ot_key_press(0,&trk[t],60));render(1);ol_state.fault=1;before=physical();
  Q(!ot_key_press(0,&trk[(t+1)%4],67));Q(physical()==before&&kb_note[0]==60&&kb_trk[0]==t);ol_state.fault=0;key_off(0,&trk[t]);render(1);
 }
 /* True component capacity, before repeated MIDI release and kb chord overwrite. */
 start();midi(4,60,100);full_components();trk[0].p[P_CHRD]=CH_MAJ7;uint64_t before=physical();midi(4,60,100);Q(physical()==before&&ad_state.status==AD_CAPACITY);
 start();Q(ot_key_press(0,&trk[0],60));full_components();trk[0].p[P_CHRD]=CH_MAJ7;before=physical();Q(!ot_key_press(0,&trk[0],64));Q(physical()==before&&ad_state.old_n==1&&ad_state.old_notes[0]==60);
 /* Exhausted request pool, genuinely new input: channel remains uninitialized. */
 start();uint8_t note=60;for(unsigned i=0;i<OL_REQUESTS;i++)Q(candidate(IO_STORM,i%4,255,i,1,&note));before=physical();midi(6,72,100);Q(physical()==before&&ad_state.status==AD_CAPACITY&&!midi_ch[6].ready);
 /* Stale reservation is rejected before dispatch, and old ticket stays valid. */
 start();midi(4,60,100);ad_midi_begin(&trk[0],4,60,1);ol_state.serial++;before=physical();Q(!ot_ready());Q(physical()==before&&ad_state.status==AD_STALE);
 start();midi(4,60,100);ad_midi_begin(&trk[0],4,60,1);ad_abort();before=physical();Q(!ad_state.active&&physical()==before);
 /* Metadata serial exhaustion / incomplete history cannot authorize mutation. */
 start();midi(4,60,100);io_state.serial=UINT64_MAX;before=physical();midi(4,60,100);Q(physical()==before&&ad_state.status==AD_FAULT);
 start();midi(4,60,100);ol_gap(0);before=physical();midi(4,60,100);Q(physical()==before&&ad_state.status==AD_FAULT);
}
static void accepted_cases(void)
{
 for(unsigned mode=0;mode<4;mode++)for(unsigned priority=0;priority<3;priority++){
  start();trk[0].p[P_VOICE]=mode;trk[0].p[P_PRIO]=priority;trk[0].p[P_CHRD]=CH_MAJ7;
  midi(4,60,100);Q(ad_state.status==AD_COMMITTED);unsigned id=rid(IO_MIDI,0,4,60);Q(id&&ol_state.request[id-1].n==(mode==V_POLY?4:1));uint64_t old=ol_state.request[id-1].ticket;
  midi(5,60,100);midi_control(4,64,127);midi(4,60,0);midi(4,60,100);Q(ad_state.status==AD_COMMITTED&&ad_state.new_ticket>old);Q(!(ol_state.request[rid(IO_MIDI,0,4,60)-1].state&OL_PEDAL));
  song.sel=2;midi(4,60,100);Q(ad_state.status==AD_COMMITTED&&ad_state.old_track==0&&ad_state.track==2);Q(!rid(IO_MIDI,0,4,60)&&rid(IO_MIDI,2,4,60)&&rid(IO_MIDI,0,5,60));
  midi_control(4,64,0);midi(4,60,0);midi(5,60,0);render(2);
  start();trk[0].p[P_VOICE]=mode;trk[0].p[P_PRIO]=priority;Q(ot_key_press(0,&trk[0],60));trk[1].p[P_CHRD]=CH_MAJ7;
  Q(ot_key_press(0,&trk[1],64));Q(ad_state.status==AD_COMMITTED&&ad_state.old_notes[0]==60&&kb_trk[0]==1);Q(!rid(IO_LOCAL,0,255,0)&&rid(IO_LOCAL,1,255,0));key_off(0,&trk[1]);render(2);
 }
 /* Real scanned keyboard: rejection preserves the previous track/root/chord,
  * then release still targets the old input. No layer or ARP UI is changed. */
 start();kb_boot_hold=kb_asleep=kb_lock=0;fm1_in.buttons=0;song.grid=0;
 fm1_in.notes=1;keyboard_block();Q(kb_chn[0]&&ad_state.status==AD_COMMITTED);unsigned oldroot=kb_note[0];
 kb_prev=0;full_components();trk[0].p[P_CHRD]=CH_MAJ7;uint64_t before=physical();keyboard_block();Q(physical()==before&&kb_note[0]==oldroot&&ad_state.status==AD_CAPACITY);fm1_in.notes=0;keyboard_block();Q(!kb_chn[0]);
 /* Chord-table reclaim and legacy bounded fallback. */
 start();trk[0].p[P_CHRD]=CH_MAJ7;for(unsigned i=24;i<48;i++)midi(4,i,100);midi(4,24,100);Q(ad_state.status==AD_COMMITTED&&ad_state.n==4);midi_control(4,120,0);render(2);
 start();midi(5,70,100);trk[0].p[P_CHRD]=CH_MAJ7;for(unsigned i=24;i<48;i++)midi(4,i,100);midi(5,70,100);Q(ad_state.status==AD_COMMITTED&&ad_state.n==1);midi_control(4,120,0);render(2);
 /* Real partial UNISON and bounded pending queue/replay, no rollback of accepted
  * acoustic policy. A logical chord may outlive missing acoustic components. */
 start();trk[0].p[P_VOICE]=V_UNISON;
 for(unsigned t=1;t<4;t++)for(unsigned j=0;j<(t==3?2:3);j++)Q(ot_key_press(t*3+j,&trk[t],40+t*8+j));Q(ot_key_press(12,&trk[0],60));
 unsigned id=rid(IO_LOCAL,0,255,12);Q(component(id,0)->flags&OL_PARTIAL);render(2);
 start();Q(ot_key_press(0,&trk[0],60));trk[0].xf_on=1;trk[0].xf=XF_BLOCKS;
 for(unsigned i=0;i<6;i++){midi(4,70+i,100);Q(ad_state.status==AD_COMMITTED);}Q(trk[0].xp_n==4);midi(4,71,0);render(8);Q(!ol_state.orphan_replay);
 /* Root-input ARP ownership does not turn into generated-output ownership. */
 start();trk[0].p[P_AMODE]=1;Q(ot_key_press(0,&trk[0],60));id=rid(IO_LOCAL,0,255,0);Q(ol_state.request[id-1].state&OL_RARP);key_off(0,&trk[0]);arp_off(&trk[0]);render(2);
}
static void edge_cases(void)
{
 /* Pending old ownership and the actual queued pitches/tokens survive refusal. */
 start();trk[0].xf_on=1;trk[0].xf=XF_BLOCKS;midi(4,60,100);Q(trk[0].xp_n==1);full_components();trk[0].p[P_CHRD]=CH_MAJ7;
 uint64_t before=physical();midi(4,60,100);Q(physical()==before&&ad_state.status==AD_CAPACITY);render(8);Q(!ol_state.orphan_replay);
 /* A physical input without its ledger ticket is not safe to replace. */
 start();midi(4,60,100);ol_release(ol_state.request[rid(IO_MIDI,0,4,60)-1].ticket);before=physical();midi(4,60,100);Q(physical()==before&&ad_state.status==AD_FAULT);
 start();Q(ot_key_press(0,&trk[0],60));ol_release(ol_state.request[rid(IO_LOCAL,0,255,0)-1].ticket);before=physical();Q(!ot_key_press(0,&trk[0],67));Q(physical()==before&&ad_state.status==AD_FAULT);
 /* Exhaustion of revisions or allocator identities is rejected before OFF. */
 start();midi(4,60,100);ol_state.revision=UINT64_MAX;before=physical();midi(4,60,100);Q(physical()==before&&ad_state.status==AD_FAULT);
 start();midi(4,60,100);vl_tracks[0].serial=UINT64_MAX;before=physical();midi(4,60,100);Q(physical()==before&&ad_state.status==AD_FAULT);
 /* Reused logical slot cannot validate a stale old-ticket reservation. */
 start();midi(4,60,100);ad_midi_begin(&trk[0],4,60,1);uint64_t old=ad_state.old_ticket;ad_state.active=0;ol_release(old);uint8_t note=60;Q(candidate(IO_MIDI,0,4,60,1,&note)>old);ad_state.active=1;
 before=physical();Q(!ot_ready());Q(physical()==before&&ad_state.status==AD_STALE);
 /* Nested attempts refuse, retain the bounded outer context, and can abort. */
 start();midi(4,60,100);ad_midi_begin(&trk[0],4,60,1);before=physical();Q(!ot_midi_begin(&trk[0],4,60,1));Q(physical()==before&&ad_state.status==AD_BUSY&&ad_state.active&&ad_state.depth==1);ad_abort();Q(!ad_state.active);
}
int main(int argc,char**argv)
{
 if(argc>1){/* Strict rejection path: no audio callback arithmetic is executed. */start();uint8_t n=60;candidate(IO_MIDI,0,4,60,1,&n);midi_notes[4][60]=1;ol_state.fault=1;uint64_t before=physical();midi(4,60,100);Q(physical()==before&&ad_state.status==AD_FAULT);printf("strict owned rejection: %u checks\n",checks);return 0;}
 (void)argv;refusal_cases();accepted_cases();edge_cases();uint64_t a=rejection_audio(0),b=rejection_audio(1);Q(a==b);
 printf("owned transaction: %u checks; refused-event audio=%016llx; logical/physical snapshots exact before release\n",checks,(unsigned long long)a);return 0;
}
