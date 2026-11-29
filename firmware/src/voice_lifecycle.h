/* SPDX-License-Identifier: GPL-3.0-only */
/* Reliable mirror only; no ownership decisions. Control mutates on C0, renderer
 * publishes per-slot completion, C0 reconciles AFTER join. Never read concurrently.
 * Exhaustion faults metadata, never allocator policy. No diagnostic-ring dependency. */
#ifndef FELUCCA_VOICE_LIFECYCLE
#define FELUCCA_VOICE_LIFECYCLE 0
#endif
#if FELUCCA_VOICE_LIFECYCLE
_Static_assert(NTRK*NVOICE<=32,"lifecycle masks");
enum {VL_ON,VL_OFF,VL_ALL_OFF};
enum {VL_REFUSED=1,VL_COALESCED=2,VL_PARTIAL=4,VL_QUEUED=8,VL_REPLAYED=16,VL_FAULT=32};
enum {VL_BOUND=1,VL_STOLEN=2};
typedef struct {
 uint64_t generation,revision,completed,acknowledged;
 uint8_t bound,note,published,pad[5];
} vl_slot_t;
typedef struct {
 uint64_t serial,pending[4],replay[4];
 vl_slot_t slot[NVOICE];
 uint32_t completions,stale,invalidations,panics,fault,fallbacks;
} vl_track_t;
/* Masks include cross-track victims. Pending snapshots retain identity through
 * queue compaction; before/after arrays are pitch entries, never request owners. */
typedef struct {
 uint64_t revision,pending_old,pending_new,replay;
 uint32_t started,retargeted,stolen,released;
 uint8_t track,operation,note,flags,selected_before,selected_after;
 uint8_t count_before,count_after,before[4],after[4];
 uint64_t tokens[4];
 uint8_t candidate_before[8],candidate_after[8],candidates_before,candidates_after;
} vl_result_t;
#ifndef FELUCCA_INPUT_OBSERVER
#define FELUCCA_INPUT_OBSERVER 0
#endif
#ifndef FELUCCA_OWNERSHIP_SHADOW
#define FELUCCA_OWNERSHIP_SHADOW 0
#endif
#if FELUCCA_INPUT_OBSERVER || FELUCCA_OWNERSHIP_SHADOW
static void io_allocator(const vl_result_t *r);
#endif
#if FELUCCA_OWNERSHIP_SHADOW
static void ol_slot_stolen(unsigned,unsigned);
static void ol_slot_invalidated(unsigned,unsigned);
#endif
static vl_track_t vl_tracks[NTRK];
static vl_result_t *vl_tx;
static uint64_t vl_replay_token;
#ifndef VL_RESULT
#define VL_RESULT(r) ((void)0) /* synchronous consumer, no retained pointer */
#endif
static uint64_t vl_serial(vl_track_t*s)
{
 if(s->serial==UINT64_MAX){s->fault=1;return 0;}
 return ++s->serial;
}
static void vl_count(uint32_t*x){if(*x!=UINT32_MAX)++*x;}
static void vl_reconcile_slot(unsigned ti,unsigned k)
{
 vl_track_t*s=&vl_tracks[ti];vl_slot_t*b=&s->slot[k];
 /* Recovery scan also covers a voice retired before a C1 timeout, skipped by
  * fallback rendering. C0 can inspect final active only after that core is held. */
 if(!b->published&&b->bound&&!trk[ti].v[k].active){b->completed=b->generation;b->published=1;}
 if(!b->published)return;
 uint64_t g=b->completed;b->published=0;
 if(!g||g==b->acknowledged)return;
 b->acknowledged=g;
 if(g==b->generation&&b->bound&&!trk[ti].v[k].active){b->bound=0;vl_count(&s->completions);}
 else vl_count(&s->stale);
}
static void vl_begin(vl_result_t*r,track_t*t,unsigned op,unsigned note)
{
 unsigned ti=(unsigned)(t-trk);vl_track_t*s=&vl_tracks[ti];
 *r=(vl_result_t){0};r->track=ti;r->operation=op;r->note=note;
 r->revision=vl_serial(s);r->replay=vl_replay_token;vl_replay_token=0;
 if(r->replay)r->flags|=VL_REPLAYED;
 r->selected_before=t->mono_note;r->count_before=t->xp_n;
 r->candidates_before=t->nmono;for(unsigned k=0;k<8;k++)r->candidate_before[k]=t->mono_stack[k];
 for(unsigned k=0;k<4;k++){r->before[k]=t->xp_note[k];r->tokens[k]=s->pending[k];}
 for(unsigned ti2=0;ti2<NTRK;ti2++)for(unsigned k=0;k<NVOICE;k++)
  if(trk[ti2].v[k].gate)r->released|=1u<<(ti2*NVOICE+k);
 vl_tx=r;
}
static void vl_end(vl_result_t*r,track_t*t)
{
 vl_track_t*s=&vl_tracks[r->track];
 r->selected_after=t->mono_note;r->count_after=t->xp_n;
 r->candidates_after=t->nmono;for(unsigned k=0;k<8;k++)r->candidate_after[k]=t->mono_stack[k];
 for(unsigned k=0;k<4;k++)r->after[k]=t->xp_note[k];
 if(r->operation!=VL_ON){
  for(unsigned k=0;k<4;k++)s->pending[k]=0;
  for(unsigned k=0;k<t->xp_n;k++)for(unsigned j=0;j<r->count_before;j++)
   if(t->xp_note[k]==r->before[j]){s->pending[k]=r->tokens[j];break;}
 }
 uint32_t gates=0;for(unsigned ti=0;ti<NTRK;ti++)for(unsigned k=0;k<NVOICE;k++)
  if(trk[ti].v[k].gate)gates|=1u<<(ti*NVOICE+k);
 r->released&=~gates;
 if(s->fault)r->flags|=VL_FAULT;
 vl_tx=0;VL_RESULT(r);
#if FELUCCA_INPUT_OBSERVER || FELUCCA_OWNERSHIP_SHADOW
 io_allocator(r);
#endif
}
static void vl_start(track_t*t,voice_t*v)
{
 unsigned ti=(unsigned)(t-trk),k=(unsigned)(v-t->v);vl_track_t*s=&vl_tracks[ti];vl_slot_t*b=&s->slot[k];
 /* Previous completion was published at a prior joined block. Do not infer
  * liveness from current v (voice_start has already set it active). */
 if(b->published){uint64_t g=b->completed;b->published=0;if(g&&g!=b->acknowledged){b->acknowledged=g;if(g==b->generation)vl_count(&s->completions);else vl_count(&s->stale);}}
 if(b->bound)vl_count(&s->invalidations);
 b->bound=0;b->generation=vl_serial(s);b->revision=b->generation;b->note=v->note;
 if(b->generation)b->bound=VL_BOUND;
 if(vl_tx)vl_tx->started|=1u<<(ti*NVOICE+k);
}
static void vl_retarget(track_t*t,voice_t*v,unsigned note)
{
 unsigned ti=(unsigned)(t-trk),k=(unsigned)(v-t->v);vl_track_t*s=&vl_tracks[ti];vl_slot_t*b=&s->slot[k];
 if(b->note==note)return;
 b->note=note;b->revision=vl_serial(s);
 if(!b->revision)b->bound=0;
 if(vl_tx)vl_tx->retargeted|=1u<<(ti*NVOICE+k);
}
static void vl_kill(voice_t*v)
{
 for(unsigned ti=0;ti<NTRK;ti++)for(unsigned k=0;k<NVOICE;k++)if(v==&trk[ti].v[k]){
  vl_slot_t*b=&vl_tracks[ti].slot[k];if(b->bound)b->bound|=VL_STOLEN;
#if FELUCCA_OWNERSHIP_SHADOW
  ol_slot_stolen(ti,k);
#endif
  if(vl_tx)vl_tx->stolen|=1u<<(ti*NVOICE+k);return;
 }
}
static void vl_invalidate(track_t*t,voice_t*v)
{
 vl_track_t*s=&vl_tracks[(unsigned)(t-trk)];vl_slot_t*b=&s->slot[(unsigned)(v-t->v)];
 if(b->bound)vl_count(&s->invalidations);b->bound=0;b->revision=vl_serial(s);
#if FELUCCA_OWNERSHIP_SHADOW
 ol_slot_invalidated((unsigned)(t-trk),(unsigned)(v-t->v));
#endif
}
static void vl_pending(track_t*t,unsigned k)
{
 vl_track_t*s=&vl_tracks[(unsigned)(t-trk)];
 if(vl_tx){vl_tx->flags|=VL_QUEUED;vl_tx->pending_old=s->pending[k];}
 s->pending[k]=vl_serial(s);if(vl_tx)vl_tx->pending_new=s->pending[k];
}
static void vl_finish(track_t*t,voice_t*v)
{
 if(v->active)return;
 vl_slot_t*b=&vl_tracks[(unsigned)(t-trk)].slot[(unsigned)(v-t->v)];
 if(!b->bound||b->published)return;
 b->completed=b->generation;b->published=1;
 /* Job completion barrier publishes these writes. No C0 read during rendering. */
}
static void vl_reconcile(void)
{
 for(unsigned ti=0;ti<NTRK;ti++)for(unsigned k=0;k<NVOICE;k++)vl_reconcile_slot(ti,k);
}
static void vl_fallback(unsigned mask)
{
 /* Called only after C1_WAIT reports failure AND holds C1. Ignore potentially
  * torn 64-bit payloads. Post-fallback scan rebuilds from final voice state. */
 for(unsigned ti=0;ti<NTRK;ti++)if(mask>>ti&1u){
  vl_count(&vl_tracks[ti].fallbacks);
  for(unsigned k=0;k<NVOICE;k++)vl_tracks[ti].slot[k].published=0;
 }
}
#define VL_START(t,v) vl_start(t,v)
#define VL_RETARGET(t,v,n) vl_retarget(t,v,n)
#define VL_KILL(v) vl_kill(v)
#define VL_INVALIDATE(t,v) vl_invalidate(t,v)
#define VL_PENDING(t,k) vl_pending(t,k)
#define VL_FINISH(t,v) vl_finish(t,v)
#define VL_RECONCILE() vl_reconcile()
#define VL_FALLBACK(m) vl_fallback(m)
#define VL_REFUSE() do{if(vl_tx)vl_tx->flags|=VL_REFUSED;}while(0)
#define VL_PARTIAL() do{if(vl_tx)vl_tx->flags|=VL_PARTIAL;}while(0)
#define VL_COALESCE() do{if(vl_tx)vl_tx->flags|=VL_COALESCED;}while(0)
#define VL_PANIC(t) vl_count(&vl_tracks[(unsigned)((t)-trk)].panics)
#define VL_REPLAY_PREPARE(t,n) do{vl_track_t*s=&vl_tracks[(unsigned)((t)-trk)];for(unsigned k=0;k<4;k++){s->replay[k]=s->pending[k];s->pending[k]=0;}}while(0)
#define VL_REPLAY(t,i) (vl_replay_token=vl_tracks[(unsigned)((t)-trk)].replay[i])
#define VL_REPLAY_END(t) do{for(unsigned k=0;k<4;k++)vl_tracks[(unsigned)((t)-trk)].replay[k]=0;}while(0)
#else
#define VL_START(...) ((void)0)
#define VL_RETARGET(...) ((void)0)
#define VL_KILL(...) ((void)0)
#define VL_INVALIDATE(...) ((void)0)
#define VL_PENDING(...) ((void)0)
#define VL_FINISH(...) ((void)0)
#define VL_RECONCILE(...) ((void)0)
#define VL_FALLBACK(...) ((void)0)
#define VL_REFUSE(...) ((void)0)
#define VL_PARTIAL(...) ((void)0)
#define VL_COALESCE(...) ((void)0)
#define VL_PANIC(...) ((void)0)
#define VL_REPLAY_PREPARE(...) ((void)0)
#define VL_REPLAY(...) ((void)0)
#define VL_REPLAY_END(...) ((void)0)
#endif
