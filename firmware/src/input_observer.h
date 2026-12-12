/* SPDX-License-Identifier: GPL-3.0-only */
/* C0-only synchronous observation, NOT an ownership/release ledger. No consumer
 * pointer escapes a callback. Completion stays in the reliable lifecycle mirror.
 * Trace consumers may be lossy; no acoustic decision reads this state. */
#ifndef FELUCCA_INPUT_OBSERVER
#define FELUCCA_INPUT_OBSERVER 0
#endif
#ifndef FELUCCA_OWNERSHIP_SHADOW
#define FELUCCA_OWNERSHIP_SHADOW 0
#endif
#if FELUCCA_INPUT_OBSERVER || FELUCCA_OWNERSHIP_SHADOW
#if !FELUCCA_VOICE_LIFECYCLE
#error "input observation requires reliable lifecycle mirror"
#endif
enum { IO_LOCAL,IO_MIDI,IO_SEQ,IO_STORM,IO_ARP_IN,IO_ARP_OUT,IO_INTERNAL };
enum { IO_BEGIN,IO_END,IO_COMPONENT,IO_ALLOCATOR,IO_CONTROL,IO_REPLACED,IO_ROUTING };
enum { IO_ON,IO_OFF,IO_DEFER,IO_CLEANUP };
enum { IO_DISPATCH,IO_SHARED,IO_HELD,IO_ARP,IO_ARP_FULL,IO_CHORD_FALLBACK };
enum { IO_CAP=64,IO_DEPTH=4,IO_NO_ID=1,IO_OVERFLOW=2,IO_SERIAL_FAULT=4 };
typedef struct { uint64_t press; uint8_t producer,channel,key,track; } io_identity_t;
typedef struct {
 io_identity_t id;
 uint64_t transaction;
 uint8_t kind,operation,producer,component,pitch,count,detail,flags,root;
} io_event_t;
typedef struct { io_event_t e; } io_context_t;
static struct {
#if FELUCCA_INPUT_OBSERVER
 io_identity_t held[IO_CAP];
#endif
 io_context_t stack[IO_DEPTH];
 uint64_t serial;
 uint32_t exhausted,unmatched,nested_overflow,events;
 uint8_t depth;
} io_state;
#ifndef IO_EVENT
#define IO_EVENT(e,r) ((void)0)
#endif
#if FELUCCA_OWNERSHIP_SHADOW
static void ol_event(const io_event_t *,const vl_result_t *);
static int ol_prepare(unsigned,const uint8_t *);
static void ol_input_gap(unsigned);
#endif
static uint64_t io_serial(void)
{
 if(io_state.serial==UINT64_MAX)return 0;
 return ++io_state.serial;
}
static void io_count(uint32_t *p){if(*p!=UINT32_MAX)++*p;}
static void io_emit(io_event_t *e,unsigned kind,const vl_result_t *r)
{
 e->kind=kind;
#if FELUCCA_OWNERSHIP_SHADOW
 ol_event(e,r); /* reliable shadow consumes before any diagnostic sink */
#endif
 io_count(&io_state.events);IO_EVENT(e,r);
}
static void io_begin(unsigned producer,track_t *t,unsigned channel,unsigned key,unsigned operation,unsigned root)
{
 /* Depth overflow suppresses observations only. Balanced begin/end and no
  * allocator-policy dependency; even faulted metadata cannot suppress release. */
 if(io_state.depth>=IO_DEPTH){
#if FELUCCA_OWNERSHIP_SHADOW
  ol_input_gap((unsigned)(t-trk));
#endif
  io_count(&io_state.nested_overflow);if(io_state.depth<255)io_state.depth++;return;
 }
 io_event_t *e=&io_state.stack[io_state.depth++].e;*e=(io_event_t){0};
 e->transaction=io_serial();e->operation=operation;e->producer=producer;
 e->id=(io_identity_t){0,producer,channel,key,(unsigned)(t-trk)};e->root=root;
 if(!e->transaction)e->flags|=IO_SERIAL_FAULT;
#if FELUCCA_INPUT_OBSERVER
 if(producer==IO_LOCAL||producer==IO_MIDI){
  unsigned found=IO_CAP,free=IO_CAP;
  for(unsigned i=0;i<IO_CAP;i++){
   io_identity_t *h=&io_state.held[i];
   if(!h->press){if(free==IO_CAP)free=i;continue;}
   if(h->producer==producer&&h->channel==channel&&h->key==key&&h->track==(unsigned)(t-trk)){found=i;break;}
  }
  if(found<IO_CAP){
   e->id=io_state.held[found];
   if(operation==IO_ON)io_emit(e,IO_REPLACED,0);
   if(operation==IO_OFF||operation==IO_ON)io_state.held[found].press=0;
  }else if(operation!=IO_ON){e->flags|=IO_NO_ID;io_count(&io_state.unmatched);}
  if(operation==IO_ON){
   unsigned slot=found<IO_CAP?found:free;e->id.press=e->transaction;
   if(slot<IO_CAP&&e->id.press)io_state.held[slot]=e->id;
   else {e->id.press=0;e->flags|=IO_OVERFLOW;io_count(&io_state.exhausted);}
  }
 }else e->id.press=e->transaction;
#else
 e->id.press=0; /* shadow owns input identities independently */
#endif
 io_emit(e,IO_BEGIN,0);
}
static void io_component(unsigned pitch,unsigned detail)
{
 if(!io_state.depth||io_state.depth>IO_DEPTH)return;
 io_event_t *e=&io_state.stack[io_state.depth-1].e;
 e->component=e->count;e->pitch=pitch;e->detail=detail;
 if(e->count<255)e->count++;io_emit(e,IO_COMPONENT,0);
}
static void io_route(unsigned pitch,unsigned detail,unsigned producer)
{
 if(!io_state.depth||io_state.depth>IO_DEPTH)return;
 io_event_t *e=&io_state.stack[io_state.depth-1].e;
 unsigned prior=e->producer;e->producer=producer;e->pitch=pitch;e->detail=detail;
 io_emit(e,IO_ROUTING,0);e->producer=prior;
}
static void io_end(void)
{
 if(!io_state.depth)return;
 if(io_state.depth<=IO_DEPTH)io_emit(&io_state.stack[io_state.depth-1].e,IO_END,0);
 io_state.depth--;
}
static void io_allocator(const vl_result_t *r)
{
 if(io_state.depth>IO_DEPTH)return;
 if(io_state.depth){io_emit(&io_state.stack[io_state.depth-1].e,IO_ALLOCATOR,r);return;}
 /* Replay links to its original input via r->replay, not an invented owner.
  * Unadapted direct allocator callers remain explicitly INTERNAL. */
 io_event_t e={0};e.transaction=io_serial();e.id.track=r->track;
 e.producer=e.id.producer=IO_INTERNAL;e.pitch=r->note;e.operation=r->operation==VL_ALL_OFF?IO_CLEANUP:r->operation;
 io_emit(&e,IO_ALLOCATOR,r);
}
static void io_notice(track_t *t,unsigned producer,unsigned channel,unsigned key,unsigned detail)
{
 io_event_t e={0};e.transaction=io_serial();e.id=(io_identity_t){0,producer,channel,key,(unsigned)(t-trk)};
 e.producer=producer;e.operation=IO_CLEANUP;e.detail=detail;io_emit(&e,IO_CONTROL,0);
}
static void io_forget(track_t *t,unsigned producer,unsigned detail)
{
 io_notice(t,producer,255,255,detail);
#if FELUCCA_INPUT_OBSERVER
 for(unsigned i=0;i<IO_CAP;i++)if(io_state.held[i].track==(unsigned)(t-trk)&&
   (producer==IO_INTERNAL||io_state.held[i].producer==producer))io_state.held[i].press=0;
#endif
}
#if FELUCCA_OWNERSHIP_SHADOW
#define IO_PREPARE(n,p) ol_prepare(n,p)
#else
#define IO_PREPARE(...) ((void)0)
#endif
#define IO_BEGIN_(p,t,c,k,o) io_begin(p,t,c,k,o,k)
#define IO_COMPONENT_(p,d) io_component(p,d)
#define IO_END_() io_end()
#define IO_ROUTE(p,d,s) io_route(p,d,s)
#define IO_LOCAL_BEGIN(t,k,n,o) io_begin(IO_LOCAL,t,255,k,o,n)
#define IO_NOTICE(t,p,c,k,d) io_notice(t,p,c,k,d)
#define IO_FORGET(t,p,d) io_forget(t,p,d)
#define IO_ON_(p,t,n,v) do{if(SM_BLOCKED())break;io_begin(p,t,255,n,IO_ON,n);uint8_t io_pitch=(uint8_t)(n);IO_PREPARE(1,&io_pitch);io_component(n,IO_DISPATCH);trk_note_on(t,n,v);io_end();}while(0)
#define IO_OFF_(p,t,n) do{io_begin(p,t,255,n,IO_OFF,n);io_component(n,IO_DISPATCH);trk_note_off(t,n);io_end();}while(0)
#else
#define IO_PREPARE(...) ((void)0)
#define IO_BEGIN_(...) ((void)0)
#define IO_COMPONENT_(...) ((void)0)
#define IO_END_(...) ((void)0)
#define IO_ROUTE(...) ((void)0)
#define IO_LOCAL_BEGIN(...) ((void)0)
#define IO_NOTICE(...) ((void)0)
#define IO_FORGET(...) ((void)0)
#define IO_ON_(p,t,n,v) trk_note_on(t,n,v)
#define IO_OFF_(p,t,n) trk_note_off(t,n)
#endif
