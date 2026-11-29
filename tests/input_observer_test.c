/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
static void capture_input(const void *,const void *);
#define IO_EVENT(e,r) capture_input(e,r)
#define UI_TEST_NO_MAIN 1
#ifndef INPUT_UI_SOURCE
#define INPUT_UI_SOURCE "ui_test.c"
#endif
#include INPUT_UI_SOURCE
_Static_assert(P_COUNT==119,"frozen parameter namespace");
_Static_assert(MS_N==11 && MD_N==30,"frozen sources");
static unsigned checks;
#define Q(x) do{checks++;if(!(x)){fprintf(stderr,"input %u: %s\n",__LINE__,#x);exit(2);}}while(0)
static uint64_t pcm=14695981039346656037ull,trace=14695981039346656037ull;
static uint64_t h(uint64_t v,const void *p,size_t n){const uint8_t*b=p;while(n--)v=(v^*b++)*1099511628211ull;return v;}
#if FELUCCA_INPUT_OBSERVER
static io_event_t ev[8192];static vl_result_t lr[8192];static unsigned nr;
static unsigned seen[IO_ROUTING+1],producers[IO_INTERNAL+1],detail[IO_CHORD_FALLBACK+1],flags[6];
static unsigned starts,retargets,stolen,unselected,replays,partial,refusal,pending;
static void capture_input(const void *p,const void *q)
{
 const io_event_t *e=p;const vl_result_t *r=q;Q(nr<8192);ev[nr]=*e;if(r)lr[nr]=*r;else lr[nr]=(vl_result_t){0};nr++;
 Q(e->kind<=IO_ROUTING&&e->producer<=IO_INTERNAL);seen[e->kind]++;producers[e->producer]++;
 Q(e->count<=4||e->producer==IO_INTERNAL); /* individual input chord, not a drum step batch */
 trace=h(trace,&e->transaction,sizeof e->transaction);trace=h(trace,&e->id.press,sizeof e->id.press);
 uint8_t fields[]={e->id.producer,e->id.channel,e->id.key,e->id.track,e->kind,e->operation,e->producer,e->component,e->pitch,e->count,e->detail,e->flags,e->root};trace=h(trace,fields,sizeof fields);
 if(e->kind==IO_COMPONENT||e->kind==IO_ROUTING){Q(e->detail<=IO_CHORD_FALLBACK);detail[e->detail]++;}
 if(r){
  Q(e->kind==IO_ALLOCATOR);Q(r->track==e->id.track);Q(r->note==e->pitch||r->operation==VL_ALL_OFF);
  Q(!r->started||r->operation==VL_ON||r->operation==VL_OFF);
  for(unsigned t=0;t<NTRK;t++)for(unsigned k=0;k<NVOICE;k++)if(r->started>>(t*NVOICE+k)&1){Q(vl_tracks[t].slot[k].bound);Q(vl_tracks[t].slot[k].generation);}
  starts+=!!r->started;retargets+=!!r->retargeted;stolen+=!!r->stolen;replays+=!!r->replay;
  partial+=!!(r->flags&VL_PARTIAL);refusal+=!!(r->flags&VL_REFUSED);pending+=!!(r->flags&VL_QUEUED);
  unselected+=r->operation==VL_ON&&r->candidates_after&&r->selected_after!=r->note&&!(r->flags&VL_QUEUED);
  trace=h(trace,r,sizeof *r);
 }
}
static unsigned count(unsigned kind,unsigned producer,unsigned op)
{unsigned n=0;for(unsigned i=0;i<nr;i++)n+=ev[i].kind==kind&&ev[i].id.producer==producer&&ev[i].operation==op;return n;}
#else
static void capture_input(const void *p,const void *q){(void)p;(void)q;}
#endif
static void reset(void)
{
 ui_power_on();MOD_W_CLEAR();
 memset(midi_ch,0,sizeof midi_ch);memset(midi_notes,0,sizeof midi_notes);memset(midi_owners,0,sizeof midi_owners);memset(mchord,0,sizeof mchord);
 memset(kb_chn,0,sizeof kb_chn);memset(kb_trk,0,sizeof kb_trk);memset(kb_note,0,sizeof kb_note);
 fm1_in.notes=kb_prev=0;panic_req=0;song.sel=0;song.g[G_ROUTE]=1;memset(song.mch,0,sizeof song.mch);in_key=0;
 for(unsigned t=0;t<NTRK;t++){host_preset(&trk[t],ENGI_GRAIN,0);trk[t].p[P_VOICE]=V_POLY;trk[t].p[P_CHRD]=CH_OFF;trk[t].p[P_REL]=0;trk[t].p[P_GRC]=t?50:0;trk[t].p[P_GTYPE]=t;}
#if FELUCCA_VOICE_LIFECYCLE
 memset(vl_tracks,0,sizeof vl_tracks);vl_tx=0;vl_replay_token=0;
#endif
#if FELUCCA_INPUT_OBSERVER
 Q(!io_state.depth);memset(&io_state,0,sizeof io_state);nr=0;
#endif
}
static void input_blocks(unsigned n)
{
 while(n--){int32_t out[CTL*2];mix_block(out,CTL);pcm=h(pcm,out,sizeof out);
#if FELUCCA_INPUT_OBSERVER
 Q(!io_state.depth);for(unsigned t=0;t<4;t++)for(unsigned k=0;k<NVOICE;k++)Q(!vl_tracks[t].slot[k].published);
#endif
 }
 pcm=h(pcm,trk,sizeof trk);pcm=h(pcm,&vage,sizeof vage);pcm=h(pcm,&mod_seed,sizeof mod_seed);pcm=h(pcm,gr_rng,sizeof gr_rng);
 pcm=h(pcm,midi_notes,sizeof midi_notes);pcm=h(pcm,kb_chord,sizeof kb_chord);pcm=h(pcm,kb_chn,sizeof kb_chn);
}
static void local(unsigned k,unsigned note,int down)
{if(down){kb_note[k]=note;kb_trk[k]=song.sel;key_on(k,&trk[song.sel]);}else key_off(k,&trk[kb_trk[k]]);}
int main(void)
{
 for(unsigned mode=0;mode<4;mode++)for(unsigned prio=0;prio<3;prio++){
  reset();track_t*t=&trk[0];t->p[P_VOICE]=mode;t->p[P_PRIO]=prio;t->p[P_CHRD]=CH_MAJ7;
  local(0,60,1);input_blocks(2);local(1,64,1);midi_note_event(4,60,100);midi_note_event(5,60,100);input_blocks(2);
#if FELUCCA_INPUT_OBSERVER
  Q(count(IO_BEGIN,IO_LOCAL,IO_ON)==2);Q(count(IO_BEGIN,IO_MIDI,IO_ON)==2);
  for(unsigned i=0;i<nr;i++)if(ev[i].kind==IO_END&&ev[i].id.producer==IO_LOCAL)Q(ev[i].count==(mode==V_POLY?4:1));
#endif
  midi_note_event(4,60,100);input_blocks(1);midi_control(4,64,127);midi_note_event(4,60,0);input_blocks(1);
#if FELUCCA_INPUT_OBSERVER
  Q(count(IO_BEGIN,IO_MIDI,IO_DEFER)==1);
#endif
  midi_control(4,64,0);midi_note_event(5,60,0);song.sel=2;local(0,60,0);local(1,64,0);input_blocks(4);
  /* Existing keyboard-block original-track release routing. */
  song.sel=0;fm1_in.notes=1u;events_block(CTL);song.sel=1;fm1_in.notes=0;events_block(CTL);input_blocks(1);
  song.sel=0;midi_note_event(4,65,100);midi_note_event(4,67,100);midi_control(4,123,0);input_blocks(4);
  midi_note_event(4,69,100);midi_control(4,120,0);input_blocks(4);
  t->p[P_MUTE]=1;local(2,72,1);local(2,72,0);t->p[P_MUTE]=0;
  panic_req=15;input_blocks(32);
 }
 /* Two MIDI owners of an otherwise unheld pitch: first release is suppressed
  * by the actual input_off guard, not by observer metadata. */
 reset();midi_note_event(4,60,100);midi_note_event(5,60,100);midi_note_event(4,60,0);midi_note_event(5,60,0);input_blocks(2);
 /* Repeated keyboard press replaces only its diagnostic tag. */
 reset();local(0,60,1);local(0,60,1);local(0,60,0);input_blocks(2);
 /* Four-entry production pending queue: replace last, dedup same pitch,
  * cancel through a real input release, replay links survive compaction. */
 reset();track_t*t=&trk[0];local(0,60,1);t->xf_on=1;t->xf=XF_BLOCKS;
 for(unsigned i=0;i<6;i++)midi_note_event(4,70+i,100);
 Q(t->xp_n==4&&t->xp_note[3]==75);midi_note_event(4,71,0);Q(t->xp_n==3);input_blocks(8);
 midi_note_event(4,75,0);input_blocks(4);
 /* Root-only non-POLY chord expansion does not masquerade as rejected tones. */
 reset();t=&trk[0];t->p[P_VOICE]=V_LEGATO;t->p[P_PRIO]=1;local(0,60,1);local(1,48,1);local(2,72,1);local(1,48,0);input_blocks(8);
 /* Real UNISON partial allocation with other protected tracks. */
 reset();t=&trk[0];t->p[P_VOICE]=V_UNISON;
 for(unsigned ti=1;ti<4;ti++)for(unsigned j=0;j<(ti==3?2:3);j++){song.sel=ti;local(j,40+ti*8+j,1);}song.sel=0;local(10,60,1);input_blocks(4);
 /* All four expanded tones are retained as logical key components, while
  * the existing GRAIN cap acoustically selects only three at once. */
 reset();t=&trk[0];t->p[P_CHRD]=CH_MAJ7;local(0,60,1);
 unsigned gates=0;for(unsigned k=0;k<NVOICE;k++)gates+=!!trk[0].v[k].gate;
 Q(kb_chn[0]==4&&gates==3);local(0,0,0);input_blocks(2);
 /* Capacity pressure / ordinary POLY chord steals (no new chord policy). */
 reset();t=&trk[0];t->p[P_CHRD]=CH_MAJ7;
 for(unsigned k=0;k<12;k++){song.sel=k%4;local(k,40+k*3,1);}input_blocks(4);
 for(unsigned k=0;k<12;k++)local(k,0,0);input_blocks(8);
 /* MIDI chord storage exhausted: historical fallback to root alone. */
 reset();t=&trk[0];t->p[P_CHRD]=CH_MAJ7;
 for(unsigned n=24;n<50;n++)midi_note_event(4,n,100);input_blocks(2);midi_control(4,120,0);input_blocks(2);
 /* ARP input has no allocation; ARP output is independently labeled. */
 reset();t=&trk[0];t->p[P_AMODE]=1;t->p[P_CHRD]=CH_MAJ;
 local(0,60,1);for(unsigned i=0;i<20;i++)midi_note_event(4,30+i,100);arp_tick(t,CTL);input_blocks(2);local(0,60,0);arp_off(t);
 /* A partially fitting ARP chord is not an atomic acceptance operation. */
 reset();t=&trk[0];t->p[P_AMODE]=1;
 for(unsigned i=0;i<15;i++)midi_note_event(4,30+i,100);
 Q(t->nheld==15);t->p[P_CHRD]=CH_MAJ7;local(0,80,1);Q(t->nheld==16&&kb_chn[0]==4);
#if FELUCCA_INPUT_OBSERVER
 unsigned full=0;for(unsigned i=0;i<nr;i++)full+=ev[i].kind==IO_ROUTING&&ev[i].id.producer==IO_LOCAL&&ev[i].detail==IO_ARP_FULL;Q(full==3);
#endif
 local(0,80,0);input_blocks(2);
 /* Existing sequencer dispatch, not synthetic STORM. */
 t->p[P_AMODE]=0;t->step[0].n=1;t->step[0].note[0]=64;t->step[0].time=ST_NOTE;
 seq_step(t,&t->step[0],0,div_samples(2),0);input_blocks(4);seq_release(t);seq_stop();
 /* Observation cache full: no eviction, audio/release continue unchanged. */
 reset();for(unsigned note=0;note<70;note++)midi_note_event(4,note,100);input_blocks(2);
#if FELUCCA_INPUT_OBSERVER
 Q(io_state.exhausted==6);unsigned active=0;for(unsigned k=0;k<IO_CAP;k++)active+=!!io_state.held[k].press;Q(active==64);
#endif
 midi_control(4,64,127);midi_control(4,123,0);midi_control(4,64,0);input_blocks(8);midi_control(4,120,0);input_blocks(2);
#if FELUCCA_INPUT_OBSERVER
 Q(seen[IO_ALLOCATOR]&&seen[IO_ROUTING]&&seen[IO_CONTROL]&&seen[IO_REPLACED]);Q(producers[IO_LOCAL]&&producers[IO_MIDI]&&producers[IO_SEQ]&&producers[IO_ARP_IN]&&producers[IO_ARP_OUT]);Q(!producers[IO_STORM]);
 Q(starts&&retargets&&stolen&&replays&&partial&&refusal&&pending&&unselected);fprintf(stderr,"details %u %u %u %u %u %u\n",detail[0],detail[1],detail[2],detail[3],detail[4],detail[5]);Q(detail[IO_SHARED]&&detail[IO_HELD]&&detail[IO_ARP_FULL]&&detail[IO_CHORD_FALLBACK]);
 fprintf(stderr,"input qualification checks=%u starts=%u retarget=%u steal=%u replay=%u partial=%u refused=%u pending=%u unselected=%u trace=%016llx\n",checks,starts,retargets,stolen,replays,partial,refusal,pending,unselected,(unsigned long long)trace);
 fprintf(stderr,"sizes identity=%zu event=%zu context=%zu state=%zu alignment=%zu\n",sizeof(io_identity_t),sizeof(io_event_t),sizeof(io_context_t),sizeof io_state,_Alignof(io_event_t));
#endif
 printf("PCM/state=%016llx\n",(unsigned long long)pcm);return 0;
}
