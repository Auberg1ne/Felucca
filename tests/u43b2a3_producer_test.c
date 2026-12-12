/* SPDX-License-Identifier: GPL-3.0-only */
static void nested_midi(void);
#define SM_PRODUCER_CLOSING_OBSERVE() nested_midi()
#define EDITOR_TEST_NO_MAIN 1
#include "editor_test.c"
static unsigned checks,inject_midi;
static void nested_midi(void){if(inject_midi){inject_midi=0;midi_enqueue(0x09u|(0x90u<<8)|(60u<<16)|(100u<<24),1);}}
#define Q(x) do{++checks;if(!(x)){fprintf(stderr,"U43b2a3 line%u %s\n",__LINE__,#x);return 2;}}while(0)
static int take(unsigned want){unsigned r=0;Q(sm_take_result(&sm_mail,&r));if(r!=want)fprintf(stderr,"result=%u expected=%u quiet=%u cmdquiet=%u mode=%u depth=%u fault=%u\n",r,want,sm_music_quiet(),sm_commands_quiet(),fsr.mode,fsr.depth,fsr.fault);Q(r==want);return 0;}
static void fresh(void)
{
 memset(&fsr,0,sizeof fsr);memset(&sm_mail,0,sizeof sm_mail);memset(&ga,0,sizeof ga);memset(&g2_mailbox,0,sizeof g2_mailbox);memset(&g2_ui,0,sizeof g2_ui);
 memset(&ow_state,0,sizeof ow_state);or_enabled=ot_enabled=0;memset(&ol_state,0,sizeof ol_state);memset(vl_tracks,0,sizeof vl_tracks);memset(&ad_state,0,sizeof ad_state);memset(&io_state,0,sizeof io_state);
 memset(midi_notes,0,sizeof midi_sel_on);memset(midi_ch,0,sizeof midi_ch);memset(midi_owners,0,sizeof midi_owners);memset(kb_chn,0,sizeof kb_chn);memset(mchord,0,sizeof mchord);kb_prev=kb_layer=in_key=0;fm1_in.notes=0;sm_key_quarantine=0;sm_producer_fenced=0;aud_req=0;reset();
#if FELUCCA_GRAINSTORM_HOLD
 memset(&gh,0,sizeof gh);memset(&gh_mail,0,sizeof gh_mail);
#endif
#if FELUCCA_GRAINSTORM_RELEASE
 memset(&gp,0,sizeof gp);memset(&gp_mail,0,sizeof gp_mail);
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
 memset(&ge,0,sizeof ge);memset(&ge_mail,0,sizeof ge_mail);
#endif
#if FELUCCA_GRAINSTORM_MORPH
 memset(&gx,0,sizeof gx);
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
 memset(&gy,0,sizeof gy);ge_c0_pending=0;
#endif
 for(unsigned t=0;t<4;t++){set_engine_of(&trk[t],ENGI_GRAIN);trk[t].engine=ENGI_GRAIN;trk[t].p[P_VOICE]=V_POLY;trk[t].p[P_AMODE]=trk[t].p[P_AHOLD]=0;}
 {int32_t out[CTL*2];mix_block(out,CTL);}
 fsr_arm();
}
static unsigned active(void){unsigned n=0;for(unsigned t=0;t<4;t++)for(unsigned k=0;k<NVOICE;k++)n+=!!trk[t].v[k].active;return n;}
int main(void)
{
 for(unsigned mode=0;mode<4;mode++)for(unsigned kind=0;kind<4;kind++){
  fresh();for(unsigned t=0;t<4;t++){trk[t].p[P_VOICE]=mode;trk[t].p[P_GTYPE]=kind;}
  Q(sm_submit(&sm_mail,SM_PRODUCER_ACQUIRE));sm_joined_poll(1);Q(!take(SM_PRODUCER_RESERVED));Q(SM_BLOCKED());Q(ow_activate()==OW_REJECTED&&!ow_state.command);
  uint32_t rng[4];memcpy(rng,gr_rng,sizeof rng);unsigned age=vage;
  for(unsigned t=0;t<4;t++){
   trk_note_on(&trk[t],60+t,100);midi_note_event(t,60+t,100);input_on(&trk[t],60+t,100);
   IO_ON_(IO_SEQ,&trk[t],60+t,100);arp_add(&trk[t],60+t);
   step_t s={0};s.time=ST_NOTE;s.n=1;s.note[0]=60+t;seq_step(&trk[t],&s,0,div_samples(2),0);
   Q(!trk[t].xp_n&&!trk[t].nmono&&!trk[t].seq_n&&!trk[t].nheld&&!midi_notes[t][60+t]);
   midi_in_event(0x09u|((0x90u|t)<<8)|((60+t)<<16)|(100u<<24));
   Q(!midi_enqueue(0x09u|((0x90u|t)<<8)|((60+t)<<16)|(100u<<24),1));
   um_byte(0x90u|t);um_byte(60+t);um_byte(100); /* actual UART producer */
  }
  Q(mi_r==mi_w&&!midi_in_overflow&&!active()&&!ol_state.used_requests&&!ol_state.used_components);
  Q(vage==age&&!memcmp(rng,gr_rng,sizeof rng));
  ga_play();Q(!ga.command);ga_config_t c={0};Q(!ga_configure(&c));Q(!ga_seed(3));
  fm1_in.notes=1;keyboard_block();Q(!kb_chn[0]&&!active());
  Q(sm_submit(&sm_mail,SM_RELEASE));sm_joined_poll(1);Q(!take(SM_STORAGE_RELEASED));Q(!SM_BLOCKED());
  keyboard_block();Q(!kb_chn[0]&&!active()); /* held across release never replays */
  fm1_in.notes=0;keyboard_block();Q(!sm_key_quarantine);
  fm1_in.notes=1;keyboard_block();Q(kb_chn[0]&&active());fm1_in.notes=0;keyboard_block();
 }
 fresh();inject_midi=1;Q(sm_submit(&sm_mail,SM_PRODUCER_ACQUIRE));sm_joined_poll(1);Q(!take(SM_MUSIC_BUSY));Q(SM_BLOCKED()&&mi_w!=mi_r&&!active());
 Q(sm_submit(&sm_mail,SM_RELEASE));sm_joined_poll(1);Q(!take(SM_MUSIC_BUSY));Q(SM_BLOCKED()&&mi_w!=mi_r);
 {int32_t b[CTL*2];mix_block(b,CTL);}Q(mi_r==mi_w&&!active()&&!midi_notes[0][60]);
 Q(sm_submit(&sm_mail,SM_RELEASE));sm_joined_poll(1);Q(!take(SM_STORAGE_RELEASED));Q(!SM_BLOCKED());
 /* Accepted identity and sustain releases must remain coherent, even when
  * exercising the backstop on an already-busy test domain (not a grant). */
 fresh();midi_note_event(0,60,100);Q(midi_notes[0][60]);midi_control(0,64,127);
 Q(sm_submit(&sm_mail,SM_PRODUCER_ACQUIRE));sm_joined_poll(1);Q(!take(SM_MUSIC_BUSY));Q(!SM_BLOCKED());
 sm_producer_fenced=1;midi_note_event(0,60,100);Q(midi_notes[0][60]);midi_note_event(0,60,0);Q(midi_notes[0][60]&MIDI_PEDAL_NOTE);
 midi_control(0,64,0);Q(!midi_notes[0][60]&&!midi_owners[0]);Q(!ow_state.command);sm_producer_fenced=0;
 fresh();Q(sm_submit(&sm_mail,SM_PRODUCER_ACQUIRE));Q(fsr_enter());sm_joined_poll(1);Q(!SM_BLOCKED()&&sm_mail.phase==SM_REQUEST);fsr_leave(0);sm_joined_poll(1);Q(!take(SM_PRODUCER_RESERVED));
 Q(midi_enqueue(0x08u|(0x80u<<8)|(60u<<16),1));Q(midi_enqueue(0x0bu|(0xb0u<<8)|(64u<<16),2));
 uint32_t w=mi_w;Q(!midi_enqueue(0x0bu|(0xb0u<<8)|(64u<<16)|(127u<<24),2));Q(mi_w==w);
 midi_event(0xc0,0,12,0);if(mpc_io)Q(!mpc_io[0]);transport_req=1;int32_t out[CTL*2];mix_block(out,CTL);Q(!song.playing&&!transport_req&&mi_r==mi_w);
 /* Full foreground publication is frozen once reserved; injected ready work
  * is consumed as refusal, never replayed into PLAY. */
 g2_mailbox.packet.play=1;g2_mailbox.ready=1;g2_consume();Q(!g2_mailbox.ready&&!ga.command&&ga.state==GA_IDLE);
#if FELUCCA_GRAINSTORM_HOLD
 gh_mail.ready=1;Q(!sm_commands_quiet());gh_begin();Q(!gh_mail.ready&&!gh.enabled);
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
 gy.active=1;Q(!sm_commands_quiet());gy.active=0;
#endif
 fresh();step_t st={0};st.time=ST_NOTE;st.n=1;st.note[0]=60;seq_step(&trk[0],&st,0,div_samples(2),0);
 Q(trk[0].seq_n);Q(sm_submit(&sm_mail,SM_PRODUCER_ACQUIRE));sm_joined_poll(1);Q(!take(SM_MUSIC_BUSY));Q(trk[0].seq_n&&!SM_BLOCKED());seq_release(&trk[0]);
 fresh();arp_add(&trk[0],60);Q(trk[0].nheld);Q(sm_submit(&sm_mail,SM_PRODUCER_ACQUIRE));sm_joined_poll(1);Q(!take(SM_MUSIC_BUSY));Q(trk[0].nheld&&!SM_BLOCKED());
 fresh();ga_play();Q(ga.command);Q(sm_submit(&sm_mail,SM_PRODUCER_ACQUIRE));sm_joined_poll(1);Q(!take(SM_MUSIC_BUSY));Q(ga.command&&!SM_BLOCKED());
 {int32_t b[CTL*2];mix_block(b,CTL);mix_block(b,CTL);}Q(ga.state==GA_PLAYING&&ow_state.state==OW_OWNED);
 Q(sm_submit(&sm_mail,SM_PRODUCER_ACQUIRE));sm_joined_poll(1);Q(!take(SM_MUSIC_BUSY));Q(ga.state==GA_PLAYING&&!SM_BLOCKED());
#if FELUCCA_GRAINSTORM_HOLD
 Q(gh_request_on());{int32_t b[CTL*2];mix_block(b,CTL);}Q(gh.enabled);
 Q(sm_submit(&sm_mail,SM_PRODUCER_ACQUIRE));sm_joined_poll(1);Q(!take(SM_MUSIC_BUSY));Q(gh.enabled&&!SM_BLOCKED());
#endif
 fresh();trk[0].xp_n=1;Q(sm_submit(&sm_mail,SM_PRODUCER_ACQUIRE));sm_joined_poll(1);Q(!take(SM_MUSIC_BUSY));Q(trk[0].xp_n&&!SM_BLOCKED());
 fresh();aud_req=1;Q(sm_submit(&sm_mail,SM_PRODUCER_ACQUIRE));sm_joined_poll(1);Q(!take(SM_MUSIC_BUSY));Q(aud_req&&!SM_BLOCKED());
#if FELUCCA_GRAINSTORM_HOLD
 fresh();gh.enabled=gh.valid=1;Q(sm_submit(&sm_mail,SM_PRODUCER_ACQUIRE));sm_joined_poll(1);Q(!take(SM_MUSIC_BUSY));Q(gh.enabled&&gh.valid&&!SM_BLOCKED());
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
 fresh();gy.active=1;Q(sm_submit(&sm_mail,SM_PRODUCER_ACQUIRE));sm_joined_poll(1);Q(!take(SM_MUSIC_BUSY));Q(gy.active&&!SM_BLOCKED());
#endif
 fresh();Q(sm_submit(&sm_mail,SM_PRODUCER_ACQUIRE));sm_joined_poll(1);Q(!take(SM_PRODUCER_RESERVED));
 Q(sm_submit(&sm_mail,SM_RELEASE));sm_joined_poll(0);Q(!take(SM_JOIN_FAILED));Q(SM_BLOCKED()&&fsr.mode==FSR_RESERVED);
 io_state.depth=1;Q(sm_submit(&sm_mail,SM_RELEASE));sm_joined_poll(1);Q(!take(SM_MUSIC_BUSY));Q(SM_BLOCKED()&&io_state.depth==1);io_state.depth=0;
 Q(!ed_smp_maintenance_permitted());Q(!host_writes&&!host_erases);
 for(unsigned i=0;i<10000;i++){Q(!midi_enqueue(0x09u|(0x90u<<8)|(60u<<16)|(100u<<24),i&1?1:2));Q(!ga.command&&!active());}
 printf("U43b2a3 checks=%u producer fencing; no sample-flash permission\n",checks);return 0;
}
