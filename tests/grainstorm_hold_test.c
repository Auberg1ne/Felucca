/* SPDX-License-Identifier: GPL-3.0-only */
#include "a2_no_main.h"
static void hold_start_mode(unsigned mode)
{
 ui_setup();memset(&gh,0,sizeof gh);memset(&gh_mail,0,sizeof gh_mail);
 for(unsigned t=0;t<4;t++)trk[t].p[P_VOICE]=mode;
 g2_ui.desired.energy=127;g2_ui.desired.duration=FS/8;for(unsigned i=0;i<4;i++)g2_ui.desired.link[i]=127;
 song.master_q12=4096;
 for(unsigned t=0;t<4;t++){track_t*p=&trk[t];p->p[P_LEVEL]=100;p->p[P_ATK]=p->p[P_DEC]=p->p[P_REL]=0;p->p[P_SUS]=127;p->p[P_E0]=13;p->p[P_E0+2]=80;p->p[P_E0+3]=100;gr_part_t*g=gr_of(p);memset(g,0,sizeof *g);gr_reset(g,13,gr_stamp(13));for(unsigned i=0;i<GR_NIDX;i++)gr_build(g,p);}
 g2_play(&g2_ui);flush_controls();Q(ga.state==GA_PLAYING&&gh_request_on());render(1);Q(gh.enabled&&gh.rng==GH_RNG_INITIAL&&!gh.valid);
}
static void hold_start(void){hold_start_mode(V_POLY);}
static void live(unsigned t,unsigned note,unsigned vel)
{song.sel=t;midi_in_q[mi_w%MQ]=9u|(0x90u|t)<<8|note<<16|vel<<24;RING_PUBLISH();mi_w++;}
int main(void)
{
 Q(a2_main(1,0)==0);hold_start();
 uint32_t direct_rng=ga.rng,global=mod_seed;int32_t grains[4];memcpy(grains,gr_rng,sizeof grains);
 /* Four source seeds and direct priority; ENERGY0 still captures. */
 ga_config_t c=ga.config;c.energy=0;Q(ga_configure(&c));
 for(unsigned t=0;t<4;t++){live(t,60+t,90+t);render(1);midi_event(0x80,t,60+t,0);Q(gh.seed[t].pitch==60+t&&gh.seed[t].producer==IO_MIDI&&gh.seed[t].channel==t);}
 Q(gh.valid==15);for(unsigned t=0;t<4;t++)Q(gh.seed[t].velocity==90+t);
 uint32_t h_rng=gh.rng;render(1024);Q(gh.valid==15&&gh.rng==h_rng);
 c.energy=127;Q(ga_configure(&c));unsigned admissions=ga.accepted;render(FS/CTL);Q(ga.accepted>admissions&&gh.valid==15);
 /* Replacement snapshots A1's response velocity before self-target generation. */
 live(0,72,80);render(1);Q(gh.seed[0].pitch==72);midi_event(0x80,0,72,0);
 /* Source mute retains seeds. Mask removal permanently invalidates that seed. */
 trk[0].p[P_MUTE]=1;render(300);Q(gh.valid&1);trk[0].p[P_MUTE]=0;c.mask=14;Q(ga_configure(&c));Q(!(gh.valid&1));c.mask=15;Q(ga_configure(&c));Q(!(gh.valid&1));
 /* CC123 still finds a seed after its originating physical note was released. */
 midi_control(1,123,0);Q(!(gh.valid&2)&&(gh.valid&4));
 /* CC120 clears origins and incoming targets, not unrelated source seeds. */
 c.target[2]=0;c.target[3]=3;Q(ga_configure(&c));song.sel=0;midi_control(0,120,0);Q(!(gh.valid&4)&&(gh.valid&8));
 /* OFF does not cancel already generated tickets. ON cannot overtake OFF. */
 unsigned notes=count_storm();gh_request_off();Q(!gh_request_on());render(1);Q(!gh.enabled&&!gh.valid&&gh_mail.off_req==gh_mail.off_ack);Q(count_storm()<=notes);Q(gh_request_on());render(1);Q(gh.enabled&&gh.rng==GH_RNG_INITIAL&&!gh.valid);
 /* Transport STOP has no HOLD lifetime authority. */
 transport_req=2;render(1);Q(gh.enabled);
 /* Old pending ON cannot reactivate after STOP; no change to g2 STOP ack. */
 Q(gh_request_on());g2_stop(&g2_mailbox,&g2_ui);render(1);Q(!gh.enabled&&!gh.valid&&!gh_mail.ready&&g2_mailbox.stop_req==g2_mailbox.stop_ack);close_all();
 hold_start();live(0,60,100);render(1);midi_event(0x80,0,60,0);Q(gh.valid);panic_req=1;render(1);Q(!gh.enabled&&!gh.valid);close_all();
 /* Real project restore publishes a fence without touching or flushing MIDI. */
 hold_start();static project_t p;project_capture(&p);Q(gh_request_on());
 midi_in_q[mi_w%MQ]=9u|0x90u<<8|65u<<16|100u<<24;mi_w++;unsigned before=mi_r;
 Q(!project_restore_runtime(&p));Q(mi_r==before&&!gh_request_on());render(1);Q(!gh.enabled&&!gh.valid&&mi_r==mi_w&&gh_mail.project_req==gh_mail.project_ack);
 Q(midi_notes[0][65]&&rid(IO_MIDI,0,0,65));
 Q(gh_request_on());render(1);Q(gh.enabled&&!gh.valid); /* no retroactive ledger capture */
 midi_event(0x80,0,65,0);live(0,67,100);render(1);Q(gh.valid&1);midi_event(0x80,0,67,0);
 /* Existing unsupported mode and engine transitions shut the global domain. */
 trk[1].p[P_VOICE]=V_MONO;render(1);Q(!gh.enabled&&!gh.valid);trk[1].p[P_VOICE]=V_POLY;close_all();
 hold_start();trk[1].eng_req=ENGI_SAMPLE;render(1);Q(!gh.enabled&&!gh.valid);close_all();
 /* Actual LOCAL chord admission: retain the first admitted component, not gates. */
 hold_start();c=ga.config;c.energy=0;Q(ga_configure(&c));trk[0].p[P_CHRD]=CH_MAJ7;input(0,60);Q(gh.valid==1&&gh.seed[0].producer==IO_LOCAL&&gh.seed[0].pitch==component(rid(IO_LOCAL,0,255,0),0)->pitch);key_off(0,&trk[0]);Q(gh.valid==1);midi_control(0,123,0);Q(gh.valid==1);close_all();
 /* Sustain release retains MIDI provenance after its logical owner is gone. */
 hold_start();c=ga.config;c.energy=0;Q(ga_configure(&c));live(0,60,100);render(1);midi_control(0,64,127);midi_event(0x80,0,60,0);Q(gh.valid==1);midi_control(0,64,0);Q(gh.valid==1);midi_control(0,123,0);Q(!gh.valid);close_all();
 /* Target mute, target exclusion and zero LINK suspend, without clearing source. */
 hold_start();c=ga.config;c.energy=0;Q(ga_configure(&c));live(0,60,100);render(1);midi_event(0x80,0,60,0);h_rng=gh.rng;
 c.energy=127;Q(ga_configure(&c));trk[1].p[P_MUTE]=1;render(300);Q(gh.valid==1&&gh.rng==h_rng);trk[1].p[P_MUTE]=0;c.mask=13;Q(ga_configure(&c));render(300);Q(gh.valid==1&&gh.rng==h_rng);c.mask=15;c.link[0]=0;Q(ga_configure(&c));render(300);Q(gh.valid==1&&gh.rng==h_rng);close_all();
 /* Rejected LIVE admission cannot replace the last successful seed. */
 hold_start();c=ga.config;c.energy=0;Q(ga_configure(&c));live(0,60,100);render(1);midi_event(0x80,0,60,0);uint8_t chord[3]={60,64,67};unsigned key=0;
 while(OL_COMPONENTS-ol_state.used_components>=3){Q(candidate(IO_SEQ,key%4,255,key,3,chord));key++;}
 Q(comps()==OL_COMPONENTS);live(0,72,100);render(1);Q(gh.valid==1&&gh.seed[0].pitch==60);midi_event(0x80,0,72,0);
 for(unsigned k=0;k<OL_REQUESTS;k++){if(ol_state.request[k].ticket&&ol_state.request[k].producer==IO_SEQ)ol_remove(k+1);}
 close_all();
 /* Dense direct input gets every block's first chance; no HOLD RNG advances. */
 hold_start();live(1,63,100);render(1);midi_event(0x80,1,63,0);h_rng=gh.rng;
 for(unsigned b=0;b<256;b++){live(0,60,100);render(1);midi_event(0x80,0,60,0);Q(gh.rng==h_rng&&gh.live);}
 close_all();
 /* Shared acoustic ownership and OFF preserve the exact finite due record. */
 hold_start();c=ga.config;c.target[0]=0;c.duration=FS;Q(ga_configure(&c));live(0,60,100);render(1);Q(count_storm()==1&&gh.valid==1);
 uint64_t ticket=ga.note[0].ticket;uint32_t due=ga.note[0].due;unsigned request=ga_request(ticket),group=component(request,0)->group;Q(ol_owners(group)>=2);
 gh_request_off();render(1);Q(ga.note[0].ticket==ticket&&ga.note[0].due==due&&rid(IO_MIDI,0,0,60));midi_event(0x80,0,60,0);Q(ga_request(ticket));render(FS/CTL+4);Q(!ga_request(ticket));close_all();
 /* Four voice modes use the same bounded request capacity, without new slots. */
 for(unsigned mode=0;mode<4;mode++){
  hold_start_mode(mode);c=ga.config;c.energy=0;Q(ga_configure(&c));
  for(unsigned t=0;t<4;t++){live(t,60+t,100);render(1);midi_event(0x80,t,60+t,0);render(8);}
  Q(gh.valid==15);c.energy=127;Q(ga_configure(&c));render(2048);Q(count_storm()<=4&&!ga.failures);g2_stop(&g2_mailbox,&g2_ui);render(1);close_all();
 }
 /* Long replayable soak: time wrap, four seeds, bounded attempts/owners. */
 hold_start();c=ga.config;c.energy=0;Q(ga_configure(&c));
 for(unsigned t=0;t<4;t++){live(t,64+t,100);render(1);midi_event(0x80,t,64+t,0);}
 ga.now=UINT32_MAX-FS;c.energy=127;Q(ga_configure(&c));unsigned last=ga.attempts;uint32_t frame=ga.last_attempt,ms=ga.last_ms;int have=ga.have_attempt;uint64_t audio=14695981039346656037ull;
 unsigned expected=0,ticks=0,nonzero=0;uint32_t tick_frame=gh.last_frame;
 for(unsigned b=0;b<262144;b++){
  int32_t out[CTL*2];mix_block(out,CTL);audio=hash(audio,out,sizeof out);for(unsigned j=0;j<CTL*2;j++)nonzero+=out[j]!=0;Q(ga.attempts-last<=1&&count_storm()<=4&&gh.valid==15&&!ga.failures);
  if(ga.attempts!=last){if(have)Q((uint32_t)(ga.last_attempt-frame)>=(FS+11u)/12u&&(uint32_t)(ga.last_ms-ms)>=84u);frame=ga.last_attempt;ms=ga.last_ms;have=1;last=ga.attempts;}
  if(gh.last_frame!=tick_frame){Q(gh.cursor==((expected+1)&3u));expected=(expected+1)&3u;ticks++;tick_frame=gh.last_frame;}
  if(!(b&255))valid();
 }
 Q(ticks>1000&&nonzero>10000);
 printf("P1.1 soak 262144 blocks PCM=%016llx attempts=%u\n",(unsigned long long)audio,ga.attempts);g2_stop(&g2_mailbox,&g2_ui);render(1);close_all();
 /* Saturation never wraps a generation back into a stale ON token. */
 hold_start();gh_mail.generation=UINT32_MAX-1;gh_fence();Q(gh_mail.generation==UINT32_MAX&&!gh_request_on());gh_request_off();render(1);Q(!gh.enabled&&gh_mail.off_req==gh_mail.off_ack);
 (void)direct_rng;(void)global;(void)grains;
 printf("P1.1 actual lifecycle checks=%u runtime=%zu seed=%zu mailbox=%zu state=%zu\n",checks,sizeof gh,sizeof(gh_seed_t),sizeof gh_mail,sizeof ga);return 0;
}
