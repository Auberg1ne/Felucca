/* SPDX-License-Identifier: GPL-3.0-only */
#define OWNERSHIP_TEST_MAIN lifecycle_legacy_scenarios
#include "ownership_shadow_test.c"
#undef OWNERSHIP_TEST_MAIN
#if !FELUCCA_OWNERSHIP_LIFECYCLE_TEST
#error "requires controlled lifecycle"
#endif
static void boot(unsigned mode)
{
 or_enabled=ot_enabled=or_destroy_mask=0;fresh();memset(&ow_state,0,sizeof ow_state);kb_layer=0;kb_boot_hold=kb_asleep=kb_lock=0;
 song.playing=0;transport_req=cin_left=cin_flush=0;memset(cin_n,0,sizeof cin_n);chain.armed=chain.running=0;mi_r=mi_w=0;midi_in_overflow=0;
 for(unsigned t=0;t<4;t++){track_t*p=&trk[t];p->p[P_VOICE]=mode;p->p[P_PRIO]=t%3;p->xf_on=p->xp_n=p->seq_n=p->seq_hold=p->rat_left=p->nmono=p->mono_note=p->nheld=p->arp_phys=p->arp_note=p->rh_n=0;p->nd_early=p->nd_late=ND_NONE;memset(p->arp_ch,0,sizeof p->arp_ch);}
}
static void activate(void)
{Q(ow_activate()==OW_PENDING);render(1);Q(ow_state.state==OW_OWNED&&or_enabled&&ot_enabled&&ow_state.status==OW_OK);}
static uint64_t storm(unsigned t,unsigned key,unsigned note,int shared)
{
 uint8_t p=note;io_begin(IO_STORM,&trk[t],255,key,IO_ON,note);int accepted=ol_prepare(1,&p);uint64_t ticket=0;
 if(accepted){unsigned id=ol_state.context[io_state.depth-1].request;ticket=ol_state.request[id-1].ticket;io_component(note,shared?IO_SHARED:IO_DISPATCH);if(!shared)trk_note_on(&trk[t],note,100);}
 io_end();valid();return ticket;
}
static unsigned sounding(unsigned ti,unsigned note)
{unsigned n=0;for(unsigned k=0;k<NVOICE;k++)n+=trk[ti].v[k].gate&&trk[ti].v[k].note==note;return n;}
static void settle(void)
{for(unsigned i=0;i<8192&&ow_state.state!=OW_OFF;i++)render(1);Q(ow_state.state==OW_OFF&&!or_enabled&&!ot_enabled);}
static uint64_t snapshot(void)
{
 uint64_t h=14695981039346656037ull;
#define H(x) h=hash(h,&(x),sizeof(x))
 H(trk);H(vage);H(gr_rng);H(mod_seed);H(vl_tracks);H(io_state);H(midi_notes);H(midi_ch);H(midi_owners);H(mchord);H(chord_last);H(kb_note);H(kb_trk);H(kb_chord);H(kb_chn);H(fx);H(dly_buf);H(cho_buf);H(rev_comb);H(rev_u);
 uint8_t ledger[sizeof ol_state];memcpy(ledger,&ol_state,sizeof ledger);memset(ledger+((uint8_t*)&ol_state.loops-(uint8_t*)&ol_state),0,sizeof ol_state.loops);H(ledger);
#undef H
 return h;
}
static void refusal_cases(void)
{
 for(unsigned c=0;c<14;c++){
  boot(V_POLY);
  switch(c){
   case 0:fm1_in.notes=1;break;case 1:kb_chn[0]=1;break;case 2:midi_notes[4][60]=1;break;case 3:mchord[0].id=1;break;
   case 4:midi_ch[4].pedal=1;break;case 5:trk[0].xp_n=1;break;case 6:trk[0].nmono=1;break;case 7:trk[0].v[0].active=1;break;
   case 8:vl_tracks[0].slot[0].published=1;break;case 9:song.playing=1;break;case 10:trk[0].p[P_AMODE]=1;break;case 11:trk[0].p[P_AHOLD]=1;break;
   case 12:ol_state.gap_tracks=1;break;case 13:transport_req=1;break;
  }
  uint64_t h=snapshot();Q(ow_activate()==OW_PENDING);/* Isolated no-job boundary; no DSP executes in this probe. */ow_poll();
  Q(ow_state.state==OW_OFF&&ow_state.status==OW_REJECTED&&snapshot()==h&&!or_enabled&&!ot_enabled);
 }
 boot(V_POLY);Q(ow_activate()==OW_PENDING);Q(ow_activate()==OW_PENDING);Q(ow_deactivate()==OW_BUSY);Q(ow_state.command==OW_ACTIVATE);ow_poll();Q(ow_state.state==OW_OWNED);Q(ow_activate()==OW_ALREADY);
 /* A completion pending acknowledgement blocks pure evidence inspection. */
 boot(V_POLY);vl_tracks[0].slot[0].published=1;Q(!ow_quiet(1));vl_tracks[0].slot[0].published=0;Q(ow_quiet(1));
 /* Display/ENV histories and downstream residues are not ownership. */
 boot(V_POLY);chord_last[0].n=4;trk[0].m_env=12345;rev_comb[0]=1234;uint64_t h=snapshot();Q(ow_activate()==OW_PENDING);ow_poll();Q(ow_state.state==OW_OWNED&&snapshot()==h&&trk[0].m_env==12345);
 /* Pure command/drain coverage, without invoking any audio DSP arithmetic. */
 Q(ow_storm_stop(16)==OW_REJECTED);Q(ow_request(OW_DEACTIVATE,1)==OW_REJECTED);Q(ow_storm_stop(15)==OW_PENDING);Q(!ow_prepare_allowed(IO_STORM,0));ow_poll();Q(ow_state.state==OW_OWNED&&ow_state.status==OW_STOPPED);
 uint64_t serial=ol_state.serial,gen=vl_tracks[0].serial;trk[0].nmono=1;trk[0].mono_note=60;trk[0].v[0].gate=1;
 Q(ow_deactivate()==OW_PENDING&&!ow_live_allowed());Q(ow_activate()==OW_BUSY);ow_poll();Q(ow_state.state==OW_OFF&&!or_enabled&&!ot_enabled&&!trk[0].nmono&&!trk[0].v[0].gate);Q(serial==ol_state.serial&&gen==vl_tracks[0].serial);
 Q(ow_activate()==OW_PENDING);ow_poll();Q(ow_state.state==OW_OWNED);Q(ow_deactivate()==OW_PENDING);ow_poll();Q(ow_state.state==OW_OFF);
}
static void lifecycle_cases(void)
{
 for(unsigned mode=0;mode<4;mode++){
  boot(mode);activate();midi_event(0x90,4,60,100);uint64_t initial=storm(0,1,60,0);Q(initial);
  trk[0].step[0].n=1;trk[0].step[0].note[0]=60;trk[0].step[0].time=ST_NOTE;seq_start();render(2);Q(rid(IO_SEQ,0,255,60));
  midi_control(4,64,127);midi_event(0x80,4,60,0);Q(rid(IO_MIDI,0,4,60));
  Q(ow_storm_stop(1)==OW_PENDING);Q(!storm(0,2,64,0));Q(ow_storm_stop(1)==OW_PENDING);render(1);
  Q(ow_state.state==OW_OWNED&&ow_state.status==OW_STOPPED&&!rid(IO_STORM,0,255,1));Q(sounding(0,60)&&rid(IO_MIDI,0,4,60)&&rid(IO_SEQ,0,255,60));
  Q(ow_activate()==OW_ALREADY&&!storm(0,3,67,0));Q(ow_storm_stop(1)==OW_PENDING);render(1);Q(ow_state.state==OW_OWNED);
  /* Clock and subsequent SEQ notes continue in OWNED after STORM STOP. */
  step_t s={0};s.n=1;s.note[0]=60;s.time=ST_NOTE;seq_step(&trk[0],&s,0,div_samples(2),0);Q(trk[0].seq_n&&sounding(0,60));
  Q(ow_deactivate()==OW_PENDING);uint64_t old=ol_state.request[rid(IO_MIDI,0,4,60)-1].ticket,h=snapshot();midi_event(0x90,4,60,100);Q(ad_state.status==AD_DRAIN&&snapshot()==h&&ol_state.request[rid(IO_MIDI,0,4,60)-1].ticket==old);
  Q(!ot_key_press(0,&trk[0],67));render(1);Q(ow_state.state==OW_DRAIN&&ow_activate()==OW_BUSY);Q(!storm(0,4,64,0));
  unsigned n=trk[0].seq_n;s.note[0]=67;seq_step(&trk[0],&s,0,div_samples(2),0);Q(trk[0].seq_n==n&&trk[0].seq_notes[0]==60);Q(ow_state.state==OW_DRAIN);
  midi_control(4,123,0);render(2);Q(ow_state.state==OW_DRAIN&&rid(IO_MIDI,0,4,60));midi_control(4,64,0);seq_stop();settle();
  /* Counter/ticket histories persist over lifecycle cycles. */
  uint64_t serial=ol_state.serial,gen=vl_tracks[0].serial;activate();uint64_t next=storm(0,9,60,0);Q(next>serial&&vl_tracks[0].serial>gen);Q(!or_release_ticket(initial)&&sounding(0,60));Q(ow_deactivate()==OW_PENDING);settle();Q(!or_release_ticket(next));
 }
 /* Scoped STOP fences only matching tracks; other STORM and LIVE continue. */
 boot(V_POLY);activate();midi_event(0x90,4,60,100);Q(storm(0,1,60,0)&&storm(1,2,67,0));Q(ow_storm_stop(1)==OW_PENDING);Q(!storm(0,3,64,0)&&storm(1,3,70,0));Q(ow_deactivate()==OW_BUSY);render(1);Q(ow_state.state==OW_OWNED&&sounding(0,60)&&sounding(1,67)&&sounding(1,70));Q(ow_deactivate()==OW_PENDING);render(1);Q(ow_state.state==OW_DRAIN&&!sounding(1,67)&&sounding(0,60));midi_event(0x80,4,60,0);settle();
 /* A stale completion cannot settle a newer accepted voice during drain. */
 boot(V_POLY);activate();uint64_t oldticket=storm(0,1,60,0);uint64_t oldgen=vl_tracks[0].slot[0].generation;Q(ow_storm_stop(1)==OW_PENDING);render(4);midi_event(0x90,4,60,100);unsigned slot=0;while(!trk[0].v[slot].gate)slot++;Q(vl_tracks[0].slot[slot].generation>oldgen);vl_tracks[0].slot[slot].completed=oldgen;vl_tracks[0].slot[slot].published=1;Q(ow_deactivate()==OW_PENDING);render(1);Q(ow_state.state==OW_DRAIN&&sounding(0,60)&&vl_tracks[0].stale&&!or_release_ticket(oldticket));midi_event(0x80,4,60,0);settle();
 /* Pending STORM-only cancellation, and shared LIVE pending retention. */
 boot(V_POLY);activate();trk[0].xf_on=1;trk[0].xf=XF_BLOCKS;Q(storm(0,1,60,0));Q(ow_storm_stop(1)==OW_PENDING);render(1);Q(!trk[0].xp_n&&!rid(IO_STORM,0,255,1)&&ow_state.state==OW_OWNED);
 boot(V_POLY);activate();trk[0].xf_on=1;trk[0].xf=XF_BLOCKS;midi_event(0x90,4,60,100);Q(storm(0,1,60,1));Q(ow_storm_stop(1)==OW_PENDING);render(1);Q(trk[0].xp_n==1&&rid(IO_MIDI,0,4,60));Q(ow_deactivate()==OW_PENDING);render(1);Q(ow_state.state==OW_DRAIN);
 for(unsigned b=0;b<XF_BLOCKS+4;b++)render(1);Q(sounding(0,60)&&ow_state.state==OW_DRAIN);midi_event(0x80,4,60,0);settle();
 /* Release tails, rather than downstream wet buffers, determine acoustic exit. */
 boot(V_POLY);activate();trk[0].p[P_REL]=64;midi_event(0x90,4,60,100);render(4);Q(ow_deactivate()==OW_PENDING);render(1);midi_event(0x80,4,60,0);Q(trk[0].v[0].active&&ow_state.state==OW_DRAIN);settle();
 /* A completed engine may leave an inactive gate bit. Keep it during the
  * held request, then retire only that orphan metadata at safe joined exit. */
 boot(V_POLY);activate();midi_event(0x90,4,60,100);unsigned dead=0;while(!trk[0].v[dead].gate)dead++;trk[0].v[dead].active=0;VL_FINISH(&trk[0],&trk[0].v[dead]);render(1);Q(ow_deactivate()==OW_PENDING);render(1);Q(ow_state.state==OW_DRAIN&&trk[0].v[dead].gate);midi_event(0x80,4,60,0);settle();Q(!trk[0].v[dead].gate);
 /* Stolen last LIVE owner leaves orphan mono candidates: retire only after all
  * logical/physical input and acoustic ownership are gone, never resurrect it. */
 boot(V_MONO);activate();midi_event(0x90,4,100,100);for(unsigned i=0;i<20;i++)Q(storm(1+i%3,i,40+i,0));Q(ow_deactivate()==OW_PENDING);render(2);Q(ow_state.state==OW_DRAIN);midi_event(0x80,4,100,0);settle();Q(!trk[0].nmono&&!trk[0].mono_note);midi_event(0x90,4,64,100);Q(sounding(0,64)&&!sounding(0,100));midi_event(0x80,4,64,0);
}
static void fault_cases(void)
{
 boot(V_POLY);activate();midi_event(0x90,4,60,100);for(unsigned i=0;i<95;i++)Q(storm(1,i,70,0));Q(reqs()==96);uint64_t before=ol_state.serial;Q(ow_deactivate()==OW_PENDING);render(1);Q(reqs()==1&&ow_state.state==OW_DRAIN&&ol_state.serial==before);midi_event(0x80,4,60,0);settle();
 boot(V_POLY);activate();midi_event(0x90,4,60,100);trk[0].p[P_VOICE]=V_MONO;render(1);Q(ow_state.state==OW_DRAIN&&sounding(0,60));Q(!ot_key_press(0,&trk[0],67));trk[0].p[P_VOICE]=V_POLY;midi_event(0x80,4,60,0);settle();
 boot(V_POLY);activate();midi_event(0x90,4,60,100);trk[0].p[P_AMODE]=1;render(1);Q(ow_state.state==OW_DRAIN);trk[0].p[P_AMODE]=0;midi_event(0x80,4,60,0);settle();
 boot(V_POLY);activate();midi_event(0x90,4,60,100);ol_state.serial=UINT64_MAX;render(1);Q(ow_state.state==OW_DRAIN);midi_control(4,120,0);settle();Q(ol_state.serial==UINT64_MAX&&ow_state.status==OW_RESET_REQUIRED);Q(ow_activate()==OW_PENDING);render(1);Q(ow_state.state==OW_OFF&&ow_state.status==OW_REJECTED);
 /* Generation exhaustion preserves identities and requires reset after cleanup. */
 boot(V_POLY);activate();midi_event(0x90,4,60,100);vl_tracks[0].serial=UINT64_MAX;render(1);Q(ow_state.state==OW_DRAIN&&sounding(0,60));midi_control(4,120,0);settle();Q(vl_tracks[0].serial==UINT64_MAX&&ow_state.status==OW_RESET_REQUIRED);
 /* Missing reliable binding is a controlled shutdown, not legacy adoption. */
 boot(V_POLY);activate();midi_event(0x90,4,60,100);for(unsigned k=0;k<NVOICE;k++)if(trk[0].v[k].gate)vl_tracks[0].slot[k].bound=0;render(1);Q(ow_state.state==OW_DRAIN&&sounding(0,60));midi_control(4,120,0);settle();
 boot(V_POLY);activate();midi_event(0x90,4,60,100);vl_replay_token=999;trk_note_on(&trk[0],67,100);render(1);Q(ow_state.state==OW_DRAIN&&sounding(0,60)&&ol_state.gap_tracks);panic_req=1;settle();Q(ow_state.status==OW_RESET_REQUIRED);
}
static void paired_case(int tail,int command)
{
 boot(V_POLY);
 if(!tail){midi_event(0x90,4,60,100);if(command)Q(ow_activate()==OW_PENDING);render(32);Q(ow_state.state==OW_OFF);printf("rejected audio/state=%016llx\n",(unsigned long long)hash(signature,&trk,sizeof trk));return;}
 activate();song.master_q12=4096;song.g[G_RTYPE]=0;trk[0].p[P_REV]=100;trk[0].p[P_DLY]=64;midi_event(0x90,4,60,100);render(128);midi_event(0x80,4,60,0);render(64);
 /* A deliberate integer feedback residue is useful downstream state, not a
  * voice. Commands must not clear it to obtain a quiet ownership predicate. */
 rev_comb[0]=1234;Q(ow_quiet(0));uint64_t f=hash(0,&fx,sizeof fx);f=hash(f,rev_comb,sizeof rev_comb);if(command)Q(ow_deactivate()==OW_PENDING);Q(f==hash(hash(0,&fx,sizeof fx),rev_comb,sizeof rev_comb));
 uint64_t h=0;unsigned nonzero=0;for(unsigned b=0;b<128;b++){int32_t out[CTL*2];mix_block(out,CTL);h=hash(h,out,sizeof out);for(unsigned k=0;k<CTL*2;k++)nonzero+=out[k]!=0;}
 Q(nonzero);Q(ow_state.state==(command?OW_OFF:OW_OWNED));printf("tail audio=%016llx nonzero=%u fx=%016llx\n",(unsigned long long)h,nonzero,(unsigned long long)hash(0,rev_comb,sizeof rev_comb));
}
#ifndef OWNERSHIP_LIFECYCLE_MAIN
#define OWNERSHIP_LIFECYCLE_MAIN main
#endif
int OWNERSHIP_LIFECYCLE_MAIN(int argc,char**argv)
{
 if(argc==3){paired_case(atoi(argv[1]),atoi(argv[2]));return 0;}
 if(argc==2){refusal_cases();printf("strict lifecycle: %u checks; no DSP rendering\n",checks);return 0;}
 refusal_cases();lifecycle_cases();fault_cases();printf("controlled lifecycle: %u checks PCM=%016llx state=%zu\n",checks,(unsigned long long)signature,sizeof ow_state);return 0;
}
