/* SPDX-License-Identifier: GPL-3.0-only */
/* Native audio-time clock; target uses the existing TIMER5 millisecond clock. */
#define GA_MILLIS() ((uint32_t)(((uint64_t)ga.now*1000u)/FS))
static void event_trace(unsigned,unsigned,unsigned);
#define GA_TRACE(t,n,r) event_trace(t,n,r)
#define OWNERSHIP_TEST_MAIN a1_unused_legacy
#include "ownership_shadow_test.c"
#undef OWNERSHIP_TEST_MAIN
#if !FELUCCA_GRAINSTORM_ALPHA
#error "requires A1 + explicit FOUNDATION flags"
#endif
static uint64_t event_hash;
static void event_trace(unsigned t,unsigned note,unsigned reason)
{event_hash=(event_hash^ga.now)*1099511628211ull;event_hash=(event_hash^t)*1099511628211ull;event_hash=(event_hash^note)*1099511628211ull;event_hash=(event_hash^reason)*1099511628211ull;}
static void start(unsigned mode)
{
 or_enabled=ot_enabled=or_destroy_mask=0;fresh();memset(&ga,0,sizeof ga);memset(&ow_state,0,sizeof ow_state);
 kb_layer=kb_boot_hold=kb_asleep=kb_lock=0;song.playing=0;transport_req=cin_left=cin_flush=0;memset(cin_n,0,sizeof cin_n);chain.armed=chain.running=0;mi_r=mi_w=0;midi_in_overflow=0;
 for(unsigned t=0;t<4;t++){track_t*p=&trk[t];p->p[P_VOICE]=mode;p->p[P_PRIO]=t%3;p->xf_on=p->xp_n=p->seq_n=p->seq_hold=p->rat_left=p->nmono=p->mono_note=p->nheld=p->arp_phys=p->arp_note=p->rh_n=0;p->nd_early=p->nd_late=ND_NONE;memset(p->arp_ch,0,sizeof p->arp_ch);}
 ga_config_t c={FS/4,15,127,{1,2,3,0},{127,127,127,127}};Q(ga_configure(&c));Q(ga_seed(0x12345678));ga_play();render(1);Q(ga.state==GA_PLAYING&&ow_state.state==OW_OWNED);
}
static void input(unsigned track,unsigned pitch)
{
 /* Accepted LOCAL path, same outer owned transaction used by keyboard_block.
  * Synthetic physical key-edge producer, not a standalone ownership model. */
 ga.window=1;Q(ot_key_press(track,&trk[track],pitch));ga.window=0;
}
static unsigned count_storm(void)
{unsigned n=0;for(unsigned i=0;i<OL_REQUESTS;i++)n+=ol_state.request[i].ticket&&ol_state.request[i].producer==IO_STORM;return n;}
static uint64_t physical_state(void)
{
 uint64_t h=14695981039346656037ull;
#define H(x) h=hash(h,&(x),sizeof(x))
 H(trk);H(vage);H(gr_rng);H(mod_seed);H(vl_tracks);H(io_state);H(kb_chn);H(midi_notes);
 uint8_t ledger[sizeof ol_state];memcpy(ledger,&ol_state,sizeof ledger);memset(ledger+((uint8_t*)&ol_state.loops-(uint8_t*)&ol_state),0,sizeof ol_state.loops);H(ledger);
#undef H
 return h;
}
static void close_all(void)
{
 ga_stop();render(1);Q(ow_state.state==OW_DRAIN||ow_state.state==OW_OFF);
 for(unsigned i=0;i<4;i++){key_off(i,&trk[i]);}
 for(unsigned ch=0;ch<16;ch++){midi_control(ch,64,0);midi_control(ch,123,0);}seq_stop();
 for(unsigned i=0;i<8192&&ow_state.state!=OW_OFF;i++)render(1);
 if(ow_state.state!=OW_OFF||ga.state!=GA_IDLE||count_storm())fprintf(stderr,"close: ow=%u status=%u ga=%u command=%u req=%u storm=%u modes=%u eng1=%u req1=%u vmode1=%u\n",ow_state.state,ow_state.status,ga.state,ga.command,reqs(),count_storm(),ow_state.modes,trk[1].engine,trk[1].eng_req,trk[1].p[P_VOICE]);
 Q(ow_state.state==OW_OFF&&ga.state==GA_IDLE&&!count_storm());valid();
}
static void basic(void)
{
 for(unsigned mode=0;mode<4;mode++){
  start(mode);uint32_t seed=mod_seed;input(0,60);Q(ga.accepted==1&&count_storm()==1);Q(mod_seed!=seed); /* LIVE draw only, checked precisely below */
  unsigned id=rid(IO_STORM,1,255,0);Q(id&&ol_state.request[id-1].root==60);
  uint64_t ticket=ol_state.request[id-1].ticket;Q(or_binding(component(id,0)->group));
  ga.config.energy=0;ga.config.mask=0;render(FS/4/CTL+3);Q(!ga_request(ticket)&&!count_storm()&&rid(IO_LOCAL,0,255,0));close_all();
 }
 /* Zero masks, energy/link endpoints, live controls do not restart lifecycle. */
 for(unsigned test=0;test<4;test++){
  start(V_POLY);if(test==0)ga.config.mask=0;if(test==1)ga.config.energy=0;if(test==2)ga.config.link[0]=0;if(test==3)ga.config.mask=1;
  uint64_t serial=ol_state.serial;input(0,60);Q(!ga.attempts&&!count_storm()&&ol_state.serial==serial+1);close_all();
 }
 /* Initial PLAY must fail closed with any live key held. */
 start(V_POLY);close_all();midi_event(0x90,4,60,100);ga_play();render(1);Q(ga.state==GA_BLOCKED&&ow_state.state==OW_OFF);midi_event(0x80,4,60,0);ga_stop();render(100);Q(ga.state==GA_IDLE);
}
static void atomicity(void)
{
 for(unsigned mode=0;mode<4;mode++){
  start(mode);ga.window=1;Q(ga_admit(1,60,100));ga.window=0;
  ga.now+=FS;ga.attempted=0;ga.window=1;
  uint32_t m=mod_seed;int32_t gr[4];memcpy(gr,gr_rng,sizeof gr);Q(ga_admit(1,60,100));Q(mod_seed==m&&!memcmp(gr,gr_rng,sizeof gr)); /* logical sharing never retriggers */
  ga.window=0;Q(ol_owners(component(rid(IO_STORM,1,255,0),0)->group)==2);
  if(mode!=V_POLY){ga.now+=FS;ga.attempted=0;ga.window=1;uint64_t before=physical_state();Q(!ga_admit(1,64,100));Q(physical_state()==before);ga.window=0;}
  close_all();
 }
 start(V_POLY);ga.window=1;uint32_t m=mod_seed;int32_t gr[4];memcpy(gr,gr_rng,sizeof gr);Q(ga_admit(1,67,100));Q(m==mod_seed&&!memcmp(gr,gr_rng,sizeof gr));ga.window=0;close_all();
 /* Full physical cap on target: no stealing/retrigger, even though other tracks
  * and the logical ledger have free capacity. */
 start(V_POLY);ga.config.energy=0;
 for(unsigned k=0;k<3;k++)Q(ot_key_press(k,&trk[1],48+k*7));
 ga.config.energy=127;ga.window=1;uint64_t before=physical_state();Q(!ga_admit(1,72,100));Q(physical_state()==before&&ga.skipped[GA_SKIP_ALLOC]);ga.window=0;
 for(unsigned k=0;k<3;k++)key_off(k,&trk[1]);
 close_all();
 /* Full ledger: preflight must not call ol_prepare's history-gap failure. */
 start(V_POLY);uint8_t p=60;for(unsigned k=0;k<OL_REQUESTS;k++)Q(candidate(IO_SEQ,k%4,255,k,1,&p));Q(reqs()==OL_REQUESTS);ga.window=1;before=physical_state();Q(!ga_admit(1,60,100));Q(before==physical_state()&&!ol_state.fault&&!ol_state.gap_tracks);ga.window=0;
 for(unsigned k=0;k<OL_REQUESTS;k++)if(ol_state.request[k].ticket)ol_remove(k+1);
 close_all();
}
static void integration(void)
{
 /* LIVE + SEQ + STORM share one eligible acoustic group. */
 start(V_POLY);ga.config.target[0]=0;input(0,60);Q(count_storm()==1);IO_ON_(IO_SEQ,&trk[0],60,96);
 unsigned id=rid(IO_LOCAL,0,255,0);Q(id&&ol_owners(component(id,0)->group)==3);
 ga_stop();render(1);Q(!count_storm()&&rid(IO_SEQ,0,255,60)&&rid(IO_LOCAL,0,255,0)&&ow_state.state==OW_DRAIN);
 IO_OFF_(IO_SEQ,&trk[0],60);Q(trk[0].v[0].gate);close_all();
 /* Real MIDI queue -> events_block -> completed owned transaction -> response. */
 start(V_POLY);midi_in_q[mi_w++%MQ]=0x09u|0x94u<<8|60u<<16|100u<<24;render(1);
 Q(ga.accepted==1&&rid(IO_MIDI,0,4,60)&&count_storm()==1);
 midi_control(4,64,127);midi_event(0x80,4,60,0);Q(rid(IO_MIDI,0,4,60));
 midi_control(4,123,0);Q(rid(IO_MIDI,0,4,60));render(FS/4/CTL+3);Q(!count_storm()&&rid(IO_MIDI,0,4,60));
 midi_control(4,64,0);Q(!rid(IO_MIDI,0,4,60));close_all();
 start(V_POLY);ga.config.target[0]=0;input(0,60);midi_control(4,120,0);render(1);Q(!count_storm());close_all();
 start(V_POLY);input(0,60);panic_req=15;render(1);Q(!count_storm()&&!reqs());close_all();
 /* Configuration change is fenced by existing lifecycle, not silently adopted. */
 start(V_POLY);input(0,60);trk[1].p[P_VOICE]=V_MONO;render(2);Q(ow_state.state!=OW_OWNED&&!ga.window);trk[1].p[P_VOICE]=V_POLY;close_all();
 start(V_POLY);input(0,60);trk[1].eng_req=ENGI_SAMPLE;render(8);Q(ow_state.state!=OW_OWNED&&!ga.window);close_all();
 /* Global physical budget is full although target track has unused slots. */
 start(V_POLY);ga.config.energy=0;
 for(unsigned ti=0;ti<3;ti++)for(unsigned k=0;k<(ti==2?2u:3u);k++){IO_ON_(IO_SEQ,&trk[ti],48+k*7,96);}
 Q(voices_busy()==NVOICE);ga.window=1;uint64_t before=physical_state();Q(!ga_admit(3,72,100));Q(before==physical_state());ga.window=0;
 for(unsigned ti=0;ti<3;ti++)for(unsigned k=0;k<3;k++){IO_OFF_(IO_SEQ,&trk[ti],48+k*7);}
 close_all();
 /* All 288 component cells used without exhausting the 96 request slots. */
 start(V_POLY);uint8_t chord[4]={60,64,67,71};for(unsigned k=0;k<OL_COMPONENTS/4;k++)Q(candidate(IO_SEQ,k%4,255,k,4,chord));
 Q(comps()==OL_COMPONENTS&&reqs()<OL_REQUESTS);ga.window=1;before=physical_state();Q(!ga_admit(1,72,100));Q(before==physical_state());ga.window=0;
 for(unsigned k=0;k<OL_REQUESTS;k++)if(ol_state.request[k].ticket)ol_remove(k+1);
 close_all();
}
static void boundaries(void)
{
 start(V_POLY);close_all();ga_play();ad_state.active=1;ga_block(CTL);Q(ga.command==1&&ow_state.state==OW_OFF&&!ga.window);ad_state.active=0;ga_block(CTL);Q(ga.state==GA_STARTING&&ow_state.command==OW_ACTIVATE);ga_after();Q(ga.state==GA_STARTING);ow_poll();ga_after();Q(ga.state==GA_PLAYING);
 ga.window=1;Q(ga_admit(1,60,100));ga.window=0;
 uint32_t events=ga.live_events,random=ga.rng,attempts=ga.attempts;ga.window=1;ga_live(ga.note[0].ticket);ga.window=0;Q(events==ga.live_events&&random==ga.rng&&attempts==ga.attempts); /* no generated propagation */
 uint64_t before=physical_state();ga.window=1;ga.attempted=0;ga.now+=FS;Q(!ga_admit(4,128,0));ga.window=0;Q(before==physical_state());
 ga.have_attempt=1;ga.last_attempt=ga.now;ga.last_ms=UINT32_MAX-40;
 Q(!ga_rate_ready(ga.now+FS,20));Q(ga_rate_ready(ga.now+FS,44));
 Q(!ga_rate_ready(ga.now+1,1000));
 /* Release under zero participation, expired admission budget and saturation. */
 ga.config.energy=ga.config.mask=0;ga.note[0].due=ga.now;ga.attempts=UINT32_MAX;ga_block(CTL);Q(!count_storm());ga_end_events();close_all();
 start(V_POLY);ga.window=1;for(unsigned i=0;i<OL_GROUPS;i++)ol_state.group[i].used=1;
 before=physical_state();Q(!ga_admit(1,72,100));Q(before==physical_state());memset(ol_state.group,0,sizeof ol_state.group);ga.window=0;close_all();
}
static void limits(void)
{
 start(V_POLY);ga.config.duration=4*FS;
 unsigned previous=0;uint32_t times[16]={0};unsigned written=0;
 for(unsigned b=0;b<FS/CTL+8;b++){
  render(1);ga.window=1;unsigned old=ga.attempts;ga_admit(1,60,100);ga_admit(1,60,100);ga.window=0;
  Q(ga.attempts-old<=1&&count_storm()<=4);
  if(ga.attempts!=previous){if(previous)Q((uint32_t)(ga.now-times[(written-1)%16])>=(FS+11u)/12u);times[written++%16]=ga.now;unsigned recent=0;for(unsigned i=0;i<16&&i<written;i++)recent+=(uint32_t)(ga.now-times[(written-1-i)%16])<FS;Q(recent<=12);previous=ga.attempts;}
 }
 Q(ga.accepted==4&&ga.attempts<=13&&ga.skipped[GA_SKIP_FULL]);
 ga.config.energy=0;ga.config.mask=0;ga.now=UINT32_MAX-CTL;ga.note[0].due=ga.now+2*CTL;uint64_t ticket=ga.note[0].ticket;render(3);Q(!ga_request(ticket));close_all();
 /* Saturation and invalid controls are explicit, not integer rollover. */
 start(V_POLY);ga_config_t c=ga.config;c.energy=128;Q(!ga_configure(&c));c=ga.config;c.mask=16;Q(!ga_configure(&c));c=ga.config;c.duration=0;Q(!ga_configure(&c));
 ga.attempts=ga.accepted=UINT32_MAX;ga.window=1;Q(ga_admit(1,60,100));Q(ga.attempts==UINT32_MAX&&ga.accepted==UINT32_MAX);ga.window=0;close_all();
}
static uint64_t replay(void)
{
 start(V_POLY);event_hash=14695981039346656037ull;ga.config.energy=90;ga.config.link[0]=90;uint64_t h=14695981039346656037ull;
 for(unsigned b=0;b<20000;b++){
  if(b%151==0){ga.window=1;Q(ot_key_press(0,&trk[0],48+(b/151)%24));ga.window=0;}
  if(b%151==100)key_off(0,&trk[0]);
  if(b==10000){ga.config.energy=30;ga.config.target[0]=2;}
  render(1);Q(count_storm()<=4&&ga.attempts<=b/100+1&&!ga.failures);h=hash(h,&ga.accepted,sizeof ga.accepted);h=hash(h,&ga.rng,sizeof ga.rng);valid();
 }
 close_all();return hash(h,&event_hash,sizeof event_hash);
}
static void randomized(void)
{
 uint32_t random=0x9a71c43d;unsigned maximum=0;
 for(unsigned cycle=0;cycle<16;cycle++){
  start(cycle%4);song.g[G_ROUTE]=0;
  for(unsigned b=0;b<1024;b++){
   random^=random<<13;random^=random>>17;random^=random<<5;
   unsigned t=random%4,note=48+(random>>8)%8;
   if(!(random&3)){unsigned on=(random>>4)&1;uint32_t status=(on?0x90u:0x80u)|t;midi_in_q[mi_w++%MQ]=(on?9u:8u)|status<<8|note<<16|(on?100u:0)<<24;}
   if(!(random&63))midi_control(t,64,(random>>6&1)?127:0);
   if(!(random&127))midi_control(t,(random>>7&1)?123:120,0);
   if(!(random&255))panic_req=15;
   if(b%31==0){ga_config_t c=ga.config;c.mask=(random>>12)&15;c.energy=(random>>20)&127;c.target[t]=(random>>16)&3;c.link[t]=(random>>24)&127;Q(ga_configure(&c));}
   ui.page=(random>>17)%(sizeof PAGES/sizeof PAGES[0]);song.sel=(random>>19)%4;
   render(1);Q(count_storm()<=4&&!ga.failures);if(count_storm()>maximum)maximum=count_storm();valid();
  }
  close_all();
 }
 printf("A1 randomized: 16384 blocks, modes/sustain/CC120/CC123/panic/track/page/live controls; max=%u\n",maximum);
}
int main(void)
{basic();atomicity();integration();boundaries();limits();randomized();uint64_t a=replay(),b=replay();Q(a==b);printf("A1 checks=%u replay=%016llx state=%zu config=%zu note=%zu\n",checks,(unsigned long long)a,sizeof ga,sizeof(ga_config_t),sizeof(ga_note_t));}
