/* SPDX-License-Identifier: GPL-3.0-only */
/* Explicit engineering build only: one boot-time script, not a production
 * event generator. Synthetic LIVE/SEQ/STORM identities use the actual ledger
 * and allocator; no keyboard/MIDI state or user parameters are fabricated. */
#if FELUCCA_GRAINSTORM_T1
#ifndef T1_START_BLOCKS
#define T1_START_BLOCKS 8192u
#endif
#ifndef T1_HOLD_BLOCKS
#define T1_HOLD_BLOCKS 2048u
#endif
enum {T1_WAIT,T1_ACTIVATE,T1_SHARED,T1_PLAY,T1_STOP,T1_LIVE_OFF,
      T1_LAST_OFF,T1_FIRST_EXIT,T1_REACTIVATE,T1_DRAIN_START,T1_DRAIN_HOLD,
      T1_EXIT,T1_ABORT,T1_DONE};
/* C0 owns all writes; volatile permits external read-only debugger inspection.
 * This is a result record, not a mailbox, protocol or persistent object. */
static volatile struct {
 uint64_t ticket[3];
 uint32_t blocks,phase_blocks,checks,failures,seen,done;
 uint8_t phase;
} t1;
static unsigned t1_find(unsigned producer)
{
 for(unsigned i=0;i<OL_REQUESTS;i++){
  ol_request_t*r=&ol_state.request[i];
  if(r->ticket&&r->producer==producer&&r->track==0&&
     r->channel==(producer==IO_MIDI?0:255)&&r->key==(producer==IO_STORM?1:60))return i+1;
 }return 0;
}
static int t1_check(int condition)
{t1.checks++;if(!condition)t1.failures++;return condition;}
static void t1_phase(unsigned phase){t1.phase=phase;t1.phase_blocks=0;}
static int t1_on(unsigned slot,unsigned producer)
{
 /* Never replace an unrelated input with the same producer identity. */
 if(t1_find(producer))return 0;
 uint8_t note=60;
 io_begin(producer,&trk[0],producer==IO_MIDI?0:255,producer==IO_STORM?1:60,IO_ON,note);
 int admitted=ol_prepare(1,&note);
 if(admitted){
  unsigned id=ol_state.context[io_state.depth-1].request;
  t1.ticket[slot]=ol_state.request[id-1].ticket;
  io_component(note,IO_DISPATCH);trk_note_on(&trk[0],note,96);
 }
 io_end();return admitted;
}
static int t1_off(unsigned slot,unsigned producer)
{
 unsigned id=t1_find(producer);
 if(!id||ol_state.request[id-1].ticket!=t1.ticket[slot])return 0;
 io_begin(producer,&trk[0],producer==IO_MIDI?0:255,producer==IO_STORM?1:60,IO_OFF,60);
 io_component(60,IO_DISPATCH);trk_note_off(&trk[0],60);io_end();
 return !t1_find(producer);
}
static int t1_sounding(void)
{for(unsigned k=0;k<NVOICE;k++)if(trk[0].v[k].active&&trk[0].v[k].note==60)return 1;return 0;}
static int t1_gated(void)
{for(unsigned k=0;k<NVOICE;k++)if(trk[0].v[k].gate&&trk[0].v[k].note==60)return 1;return 0;}
static void t1_abort(void)
{
 /* Old tickets cannot release replacement notes. Normal lifecycle drain keeps
  * unrelated accepted LIVE/SEQ owners and downstream effect histories intact. */
 t1_off(0,IO_MIDI);t1_off(1,IO_SEQ);t1_off(2,IO_STORM);
 ow_deactivate();t1_phase(T1_ABORT);
}
static void t1_before(void)
{
 if(t1.done||!ow_packet_idle())return;
 t1.blocks++;t1.phase_blocks++;t1.seen|=1u<<ow_state.state;
 if(t1.phase!=T1_WAIT&&t1.phase!=T1_ABORT&&t1.phase_blocks>32768u){
  t1.failures++;t1_abort();return;
 }
 switch(t1.phase){
 case T1_WAIT:
  if(t1.blocks>=T1_START_BLOCKS){
   if(t1_check(ow_activate()==OW_PENDING))t1_phase(T1_ACTIVATE);else t1.done=1;
  }break;
 case T1_SHARED: {
  int ok=t1_on(0,IO_MIDI)&&t1_on(1,IO_SEQ)&&t1_on(2,IO_STORM);
  unsigned id=t1_find(IO_MIDI);ol_context_t x={0};x.request=id;
  ol_component_t*c=id?ol_component(&x,0):0;
  ok=ok&&c&&c->group&&ol_owners(c->group)==3;
  if(t1_check(ok))t1_phase(T1_PLAY);else t1_abort();break;
 }
 case T1_PLAY:
  if(t1.phase_blocks>=T1_HOLD_BLOCKS){
   int ok=t1_off(1,IO_SEQ)&&t1_find(IO_MIDI)&&t1_find(IO_STORM)&&t1_gated();
   ok=ok&&t1_on(1,IO_SEQ)&&ow_storm_stop(1)==OW_PENDING;
   if(t1_check(ok))t1_phase(T1_STOP);else t1_abort();
  }break;
 case T1_LIVE_OFF:
  if(t1_check(t1_off(0,IO_MIDI)&&t1_find(IO_SEQ)&&t1_gated()))t1_phase(T1_LAST_OFF);else t1_abort();break;
 case T1_LAST_OFF:
  if(t1_check(t1_off(1,IO_SEQ)&&!t1_gated()))t1_phase(T1_FIRST_EXIT);else t1_abort();break;
 case T1_FIRST_EXIT:
  if(ow_state.state==OW_OWNED&&!ow_state.command&&!t1_sounding())ow_deactivate();break;
 case T1_REACTIVATE:
  if(t1_check(ow_activate()==OW_PENDING))t1_phase(T1_DRAIN_START);else t1_abort();break;
 case T1_DRAIN_START:
  if(ow_state.state==OW_OWNED){
   if(t1_check(t1_on(0,IO_MIDI)&&t1_on(2,IO_STORM)&&ow_deactivate()==OW_PENDING))t1_phase(T1_DRAIN_HOLD);else t1_abort();
  }break;
 case T1_DRAIN_HOLD:
  if(t1.phase_blocks==32){
   int ok=ow_state.state==OW_DRAIN&&!ow_live_allowed()&&t1_find(IO_MIDI)&&!t1_find(IO_STORM)&&t1_gated();
   if(t1_check(ok)&&t1_check(t1_off(0,IO_MIDI)))t1_phase(T1_EXIT);else t1_abort();
  }break;
 case T1_ABORT:
  if(ow_state.state!=OW_DRAIN&&ow_state.state!=OW_OFF)ow_deactivate();
  if(ow_state.state==OW_OFF||ow_state.state==OW_DRAIN||t1.phase_blocks>=64)t1.done=1;
  break;
 default:break;
 }
}
static void t1_after(void)
{
 if(t1.done||!ow_packet_idle()||ow_state.command)return;
 t1.seen|=1u<<ow_state.state;
 switch(t1.phase){
 case T1_ACTIVATE:
  if(t1_check(ow_state.state==OW_OWNED))t1_phase(T1_SHARED);
  else {t1.done=1;t1_phase(T1_DONE);}break;
 case T1_STOP:
  if(t1_check(ow_state.state==OW_OWNED&&!t1_find(IO_STORM)&&t1_find(IO_MIDI)&&t1_find(IO_SEQ)))t1_phase(T1_LIVE_OFF);else t1_abort();break;
 case T1_FIRST_EXIT:
  if(ow_state.state==OW_OFF)t1_phase(T1_REACTIVATE);break;
 case T1_EXIT:
  if(ow_state.state==OW_OFF){t1_check((t1.seen&7u)==7u);t1_phase(T1_DONE);t1.done=1;}break;
 default:break;
 }
}
#endif
