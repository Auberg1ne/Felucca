/* SPDX-License-Identifier: GPL-3.0-only */
/* Diagnostic only. C0 writes ingress events; the part's renderer only publishes
 * its completion mailbox. Reconcile/drain only after C1_WAIT. Never ownership. */
#ifndef FELUCCA_VOICE_OBSERVER
#define FELUCCA_VOICE_OBSERVER 0
#endif
#if FELUCCA_VOICE_OBSERVER
enum {VO_REQUEST,VO_REFUSED,VO_PENDING,VO_CANCEL_PENDING,VO_START,VO_REUSE,VO_STEAL,VO_ALL_OFF,VO_ENGINE_RESET,VO_PANIC,VO_COMPLETE,VO_STALE,VO_COALESCE,VO_INVALIDATE};
#define VO_CAP 16u
typedef struct {uint64_t generation;uint32_t sequence;uint8_t kind,slot,note,detail;} vo_receipt_t;
typedef struct {
 uint64_t generation[NVOICE],completed[NVOICE];
 vo_receipt_t receipt[VO_CAP];
 uint8_t bound[NVOICE],completed_note[NVOICE];
 uint32_t written,read,sequence,dropped,fault;
} vo_track_t;
static vo_track_t vo_tracks[NTRK];
static void vo_emit(track_t*t,unsigned kind,unsigned slot,unsigned note,unsigned detail)
{
 vo_track_t*s=&vo_tracks[(unsigned)(t-trk)];
 if(s->sequence==UINT32_MAX){s->fault=1;return;}
 unsigned seq=++s->sequence;
 if(s->written-s->read==VO_CAP){s->dropped++;return;}
 vo_receipt_t*r=&s->receipt[s->written++%VO_CAP];
 *r=(vo_receipt_t){slot<NVOICE?s->generation[slot]:0,seq,kind,slot,note,detail};
}
static void vo_start(track_t*t,voice_t*v,int reused)
{
 unsigned k=(unsigned)(v-t->v);vo_track_t*s=&vo_tracks[(unsigned)(t-trk)];
 if(s->generation[k]==UINT64_MAX){s->fault=1;return;}
 s->generation[k]++;s->bound[k]=1;vo_emit(t,reused?VO_REUSE:VO_START,k,v->note,0);
}
static void vo_kill(voice_t*v)
{
 /* Allocator control path only; all pointers must belong to trk[].v. */
 for(unsigned t=0;t<NTRK;t++)for(unsigned k=0;k<NVOICE;k++)if(v==&trk[t].v[k]){vo_emit(&trk[t],VO_STEAL,k,v->note,0);return;}
}
static void vo_invalidate(track_t*t,voice_t*v)
{
 unsigned k=(unsigned)(v-t->v);vo_track_t*s=&vo_tracks[(unsigned)(t-trk)];
 if(s->bound[k]){vo_emit(t,VO_INVALIDATE,k,v->note,0);s->bound[k]=0;}
}
static void vo_finish(track_t*t,voice_t*v)
{
 if(v->active)return;
 unsigned k=(unsigned)(v-t->v);vo_track_t*s=&vo_tracks[(unsigned)(t-trk)];
 uint64_t g=s->generation[k];if(!g||!s->bound[k])return;s->bound[k]=0;
 if(s->completed[k]&&s->completed[k]!=g){s->fault=1;return;}
 s->completed_note[k]=v->note;
 s->completed[k]=g; /* single owning renderer; C0 reads after the barrier */
}
static void vo_reconcile(void)
{
 for(unsigned t=0;t<NTRK;t++)for(unsigned k=0;k<NVOICE;k++){
  vo_track_t*s=&vo_tracks[t];uint64_t g=s->completed[k];if(!g)continue;s->completed[k]=0;
  /* Emit the completed generation, not a replacement's generation. */
  uint64_t current=s->generation[k];
  unsigned kind=g==current?VO_COMPLETE:VO_STALE;
  if(s->sequence==UINT32_MAX){s->fault=1;continue;}
  unsigned seq=++s->sequence;if(s->written-s->read==VO_CAP){s->dropped++;continue;}
  s->receipt[s->written++%VO_CAP]=(vo_receipt_t){g,seq,kind,k,s->completed_note[k],0};
 }
}
#define VO_EVENT(t,k,s,n,d) vo_emit(t,k,s,n,d)
#define VO_START(t,v,r) vo_start(t,v,r)
#define VO_KILL(v) vo_kill(v)
#define VO_INVALIDATE(t,v) vo_invalidate(t,v)
#define VO_FINISH(t,v) vo_finish(t,v)
#define VO_RECONCILE() vo_reconcile()
#else
#define VO_EVENT(...) ((void)0)
#define VO_START(...) ((void)0)
#define VO_KILL(...) ((void)0)
#define VO_INVALIDATE(...) ((void)0)
#define VO_FINISH(...) ((void)0)
#define VO_RECONCILE() ((void)0)
#endif
