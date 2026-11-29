/* SPDX-License-Identifier: GPL-3.0-only */
/* Actual headers, minimal acoustic records; ALL arithmetic sanitizers enabled. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NTRK 4
#define NVOICE 8
typedef struct {uint8_t active,gate,note;} voice_t;
typedef struct {voice_t v[NVOICE];uint8_t mono_note,nmono,mono_stack[8],xp_n,xp_note[4];} track_t;
static track_t trk[NTRK];
#define FELUCCA_VOICE_LIFECYCLE 1
#define FELUCCA_INPUT_OBSERVER 1
static void sink(const void *,const void *);
#define IO_EVENT(e,r) sink(e,r)
#include "voice_lifecycle.h"
#include "input_observer.h"
static unsigned checks,events;
#define Q(x) do{checks++;if(!(x)){fprintf(stderr,"metadata line %u: %s\n",__LINE__,#x);abort();}}while(0)
static io_event_t last;static vl_result_t result;
static void sink(const void *p,const void *r){last=*(const io_event_t*)p;if(r)result=*(const vl_result_t*)r;events++;}
static void on(unsigned ch,unsigned note){io_begin(IO_MIDI,&trk[0],ch,note,IO_ON,note);io_component(note,IO_DISPATCH);io_end();}
int main(void)
{
 for(unsigned round=0;round<1000;round++){
  memset(&io_state,0,sizeof io_state);
  for(unsigned n=0;n<64;n++){on(n%16,n);Q(last.id.press&&!(last.flags&IO_OVERFLOW));}
  io_identity_t frozen[IO_CAP];memcpy(frozen,io_state.held,sizeof frozen);
  for(unsigned n=64;n<128;n++){on(n%16,n);Q(last.flags&IO_OVERFLOW);Q(!last.id.press);}
  Q(io_state.exhausted==64&&!memcmp(frozen,io_state.held,sizeof frozen));
  uint64_t first=io_state.held[0].press;
  io_begin(IO_MIDI,&trk[0],0,0,IO_DEFER,0);Q(last.id.press==first);io_end();
  io_begin(IO_MIDI,&trk[0],0,0,IO_OFF,0);Q(last.id.press==first);io_end();
  on(0,0);Q(last.id.press>first);uint64_t second=last.id.press;
  on(0,0);Q(last.id.press>second);Q(io_state.held[0].press==last.id.press);
  /* Old saved snapshots are immutable, not authoritative release handles. */
  Q(frozen[0].press==first);on(1,0);Q(last.flags&IO_OVERFLOW);
  io_forget(&trk[0],IO_MIDI,120);for(unsigned n=0;n<64;n++)Q(!io_state.held[n].press);
  io_begin(IO_LOCAL,&trk[3],255,26,IO_ON,127);io_component(127,IO_DISPATCH);
  vl_result_t a;vl_begin(&a,&trk[3],VL_ON,127);trk[3].v[7].active=1;trk[3].v[7].note=127;vl_start(&trk[3],&trk[3].v[7]);vl_end(&a,&trk[3]);
  Q(result.started==(1u<<31)&&last.id.producer==IO_LOCAL&&last.root==127);
  io_end();Q(last.count==1&&!io_state.depth);
  /* Diagnostic nesting failure suppresses only observations; outer contexts
   * restore exactly and never point to expired allocator outcomes. */
  for(unsigned d=0;d<IO_DEPTH+2;d++)io_begin(IO_SEQ,&trk[0],255,60,IO_ON,60);
  unsigned prior=events;io_component(60,IO_DISPATCH);io_allocator(&a);Q(events==prior&&io_state.nested_overflow==2);
  for(unsigned d=0;d<IO_DEPTH+2;d++)io_end();Q(!io_state.depth);
  io_state.serial=UINT64_MAX;on(0,12);Q(last.flags&IO_SERIAL_FAULT);Q(!last.transaction&&!last.id.press);
  io_begin(IO_MIDI,&trk[0],0,12,IO_OFF,12);Q(last.flags&IO_NO_ID);io_end();Q(!io_state.depth);
 }
 printf("strict input metadata: %u checks, %u events; state=%zu identity=%zu event=%zu; no sanitizer exclusions\n",checks,events,sizeof io_state,sizeof(io_identity_t),sizeof(io_event_t));
 return 0;
}
