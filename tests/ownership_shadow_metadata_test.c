/* SPDX-License-Identifier: GPL-3.0-only */
/* Strict unit qualification of ACTUAL headers, not a replacement allocator.
 * Real allocator/input conformance is in ownership_shadow_test.c. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NTRK 4
#define NVOICE 8
#define P_AMODE 0
typedef struct {uint8_t active,gate,note;} voice_t;
typedef struct {voice_t v[NVOICE];uint8_t mono_note,nmono,mono_stack[8],xp_n,xp_note[4];int16_t p[2];} track_t;
static track_t trk[NTRK];
static uint32_t trk_vmode(const track_t*t){return t->p[1];}
#define FELUCCA_VOICE_LIFECYCLE 1
#define FELUCCA_OWNERSHIP_SHADOW 1
#include "voice_lifecycle.h"
#include "input_observer.h"
#include "ownership_shadow.h"
static unsigned checks,max_pool_visits;

#ifndef OL_PENDING_TOKEN
#define OL_PENDING_TOKEN(c) ((c)->pending)
#endif
#ifndef OL_RETIRED_TOKEN
#define OL_RETIRED_TOKEN(t,i) ol_state.retired_pending[t][i]
#endif
#define Q(x) do{checks++;if(!(x)){fprintf(stderr,"strict shadow %u: %s\n",__LINE__,#x);abort();}}while(0)
static uint64_t admit(unsigned producer,unsigned track,unsigned ch,unsigned key,unsigned n,const uint8_t*notes,int start)
{
 unsigned before=ol_state.loops;io_begin(producer,&trk[track],ch,key,IO_ON,key);int accepted=ol_prepare(n,notes);
 if(accepted)for(unsigned i=0;i<n;i++){
  io_component(notes[i],start?IO_DISPATCH:IO_SHARED);
  if(start){vl_result_t r;vl_begin(&r,&trk[track],VL_ON,notes[i]);voice_t*v=&trk[track].v[i];v->active=v->gate=1;v->note=notes[i];vl_start(&trk[track],v);vl_end(&r,&trk[track]);}
 }
 unsigned idx=accepted?ol_state.context[io_state.depth-1].request:0;uint64_t ticket=idx?ol_state.request[idx-1].ticket:0;io_end();unsigned visits=ol_state.loops-before;if(visits>max_pool_visits)max_pool_visits=visits;return ticket;
}
static void clear(void){memset(&ol_state,0,sizeof ol_state);memset(&io_state,0,sizeof io_state);memset(vl_tracks,0,sizeof vl_tracks);memset(trk,0,sizeof trk);vl_tx=0;vl_replay_token=0;}
static unsigned used(void){unsigned n=0;for(unsigned i=0;i<OL_REQUESTS;i++)n+=!!ol_state.request[i].ticket;return n;}
int main(void)
{
 for(unsigned round=0;round<1000;round++){
  clear();unsigned ti=round%4;uint8_t note=60;uint64_t live=admit(IO_MIDI,ti,4,60,1,&note,1);Q(live);
  uint64_t seq=admit(IO_SEQ,ti,255,60,1,&note,0),storm=admit(IO_STORM,ti,255,60,1,&note,0);Q(seq&&storm&&used()==3);
  unsigned g=ol_state.slot_group[ti*NVOICE];Q(g&&ol_owners(g)==3);
  Q(!ol_cancel(IO_STORM,ti).mask&&ol_owners(g)==2);Q(!ol_release(seq).mask&&ol_owners(g)==1);
  ol_decision_t d=ol_release(live);Q(d.mask==(1u<<(ti*NVOICE))&&ol_decision_current(d));
  uint64_t next=admit(IO_SEQ,ti,255,61,1,&note,0);Q(next>storm&&!ol_decision_current(d));Q(used()==1);ol_release(storm);Q(used()==1);
  /* New same-pitch generation binds to the existing shared group. A stale
   * completion must leave its current owner eligible and bound. */
  voice_t*v=&trk[ti].v[0];vl_slot_t*b=&vl_tracks[ti].slot[0];uint64_t old=b->generation;
  io_begin(IO_MIDI,&trk[ti],4,60,IO_ON,60);Q(ol_prepare(1,&note));io_component(note,IO_DISPATCH);
  vl_result_t rr;vl_begin(&rr,&trk[ti],VL_ON,60);vl_start(&trk[ti],v);vl_end(&rr,&trk[ti]);io_end();
  Q(b->generation>old);b->completed=old;b->published=1;vl_reconcile();ol_reconcile();Q(b->bound&&ol_state.slot_group[ti*NVOICE]);
  /* Natural completion retains physical/logical input but removes eligibility. */
  v->active=v->gate=0;vl_finish(&trk[ti],v);vl_reconcile();ol_reconcile();Q(!ol_state.slot_group[ti*NVOICE]&&used()==2);
  unsigned found=0;for(unsigned i=0;i<OL_COMPONENTS;i++)if(ol_state.component[i].request){Q(ol_state.component[i].reason==OL_NATURAL&&ol_state.component[i].flags&OL_LOST);found++;}Q(found==2);
  clear();live=admit(IO_MIDI,ti,4,60,1,&note,1);unsigned owner=ol_find(IO_MIDI,ti,4,60);Q(owner);
  vl_kill(&trk[ti].v[0]);trk[ti].v[0].gate=0;ol_reconcile();Q(used()==1&&ol_state.component[0].flags&OL_LOST&&ol_state.component[0].reason==OL_STEAL);
  /* Restarting another producer does not respawn the stolen logical owner. */
  uint64_t new_owner=admit(IO_SEQ,ti,255,60,1,&note,1);Q(new_owner);Q(ol_state.component[0].flags&OL_LOST&&!ol_state.component[0].group);
  vl_invalidate(&trk[ti],&trk[ti].v[0]);Q(used()==2&&!ol_state.slot_group[ti*NVOICE]);
  /* Payload replay is rejected instead of releasing a replacement request. */
  io_begin(IO_MIDI,&trk[ti],4,60,IO_OFF,60);io_event_t obsolete=io_state.stack[0].e;io_end();Q(used()==1);
  uint64_t replacement=admit(IO_MIDI,ti,4,60,1,&note,0);Q(replacement>live&&used()==2);
  obsolete.kind=IO_END;ol_event(&obsolete,0);Q(used()==2&&ol_state.gap_tracks>>ti&1);
  io_begin(IO_MIDI,&trk[ti],4,60,IO_OFF,60);obsolete.kind=IO_END;ol_event(&obsolete,0);Q(used()==2);io_end();Q(used()==1);
  clear();uint8_t chord[4]={60,64,67,71};for(unsigned i=0;i<72;i++)Q(admit(IO_STORM,i%4,255,i,4,chord,0));Q(used()==72);
  uint64_t serial=ol_state.serial;ol_request_t requests[OL_REQUESTS];ol_component_t components[OL_COMPONENTS];memcpy(requests,ol_state.request,sizeof requests);memcpy(components,ol_state.component,sizeof components);
  Q(!admit(IO_STORM,0,255,100,4,chord,0));Q(used()==72&&ol_state.serial==serial&&!memcmp(requests,ol_state.request,sizeof requests)&&!memcmp(components,ol_state.component,sizeof components));
  /* Replacing an existing one-tone press with four when only its one cell is
   * available must fail atomically, keeping that accepted owner intact. */
  clear();Q(admit(IO_STORM,0,255,0,1,&note,0));for(unsigned i=1;i<=71;i++)Q(admit(IO_STORM,0,255,i,4,chord,0));uint8_t three[3]={60,64,67};Q(admit(IO_STORM,0,255,72,3,three,0));
  serial=ol_state.serial;unsigned idx=ol_find(IO_STORM,0,255,0);uint64_t ticket=ol_state.request[idx-1].ticket;
  Q(!admit(IO_STORM,0,255,0,4,chord,0));Q(ol_state.request[idx-1].ticket==ticket&&ol_state.serial==serial);
  Q(ol_release(ticket).mask==0);Q(admit(IO_STORM,0,255,0,1,&note,0));Q(ol_state.gap_tracks==1);
  clear();for(unsigned i=0;i<96;i++)Q(admit(IO_STORM,i%4,255,i,1,&note,0));Q(!admit(IO_STORM,0,255,127,1,&note,0));Q(used()==96);ol_cancel(IO_STORM,0);Q(used()==72);Q(admit(IO_STORM,0,255,127,1,&note,0));
  /* Invalid input, exhausted identities and nesting gaps fail closed; release
   * needs no new entry even when admission or metadata has faulted. */
  clear();Q(!admit(IO_STORM,0,255,0,0,0,0));Q(!admit(IO_STORM,0,255,0,5,chord,0));uint8_t bad=255;Q(!admit(IO_STORM,0,255,0,1,&bad,0));Q(!used()&&ol_state.malformed==3);
  clear();live=admit(IO_MIDI,0,4,60,1,&note,1);ol_state.serial=UINT64_MAX;Q(!admit(IO_STORM,0,255,0,1,&note,0)&&ol_state.fault);ol_release(live);Q(!used()&&!ol_state.decision.mask);
  clear();for(unsigned i=0;i<IO_DEPTH+2;i++)io_begin(IO_SEQ,&trk[0],255,60,IO_ON,60);Q(ol_state.gap_tracks);for(unsigned i=0;i<IO_DEPTH+2;i++)io_end();Q(!io_state.depth);
 }
 /* Full32 metadata groups: 96 logical owners, all3 producers sharing every
  * physical slot. This is metadata geometry, not a GRAIN budget assertion. */
 clear();
 for(unsigned t=0;t<NTRK;t++)for(unsigned k=0;k<NVOICE;k++){
  uint8_t note=48+k;io_begin(IO_STORM,&trk[t],255,note,IO_ON,note);Q(ol_prepare(1,&note));io_component(note,IO_DISPATCH);
  vl_result_t r;vl_begin(&r,&trk[t],VL_ON,note);voice_t*v=&trk[t].v[k];v->active=v->gate=1;v->note=note;vl_start(&trk[t],v);vl_end(&r,&trk[t]);io_end();
 }
 for(unsigned t=0;t<NTRK;t++)for(unsigned k=0;k<NVOICE;k++){uint8_t note=48+k;Q(admit(IO_SEQ,t,255,note,1,&note,0));Q(admit(IO_MIDI,t,4,note,1,&note,0));}
 Q(used()==96);for(unsigned g=0;g<OL_GROUPS;g++)Q(ol_state.group[g].used&&ol_owners(g+1)==3);
 for(unsigned t=0;t<NTRK;t++){Q(!ol_cancel(IO_STORM,t).mask);Q(!ol_cancel(IO_SEQ,t).mask);}
 for(unsigned t=0;t<NTRK;t++){unsigned before=ol_state.loops;ol_decision_t d=ol_cancel(IO_MIDI,t);Q(ol_decision_current(d));unsigned visits=ol_state.loops-before;if(visits>max_pool_visits)max_pool_visits=visits;}
 Q(!used()&&ol_state.decision.mask==UINT32_MAX);
 /* Required release is derived from persistent ownerless groups, not a
  * lossy last-event receipt. Unrelated new activity invalidates a snapshot,
  * but a fresh query recovers the release without allocating anything. */
 clear();uint8_t release_note=60;uint64_t owner=admit(IO_MIDI,0,4,60,1,&release_note,1);
 ol_decision_t old_decision=ol_release(owner);Q(old_decision.mask==1&&ol_decision_current(old_decision));
 Q(admit(IO_STORM,1,255,60,1,&release_note,0));Q(!ol_decision_current(old_decision));ol_decide();Q(ol_state.decision.mask==1&&ol_decision_current(ol_state.decision));
 /* Cancelled required releases retain only the four physical pending tokens.
  * Consume the real mirror replay protocol, including a refusal outcome. */
 clear();
 for(unsigned i=0;i<4;i++){
  uint8_t note=60+i;io_begin(IO_MIDI,&trk[0],4,note,IO_ON,note);Q(ol_prepare(1,&note));io_component(note,IO_DISPATCH);
  vl_result_t r;vl_begin(&r,&trk[0],VL_ON,note);vl_pending(&trk[0],i);trk[0].xp_n=i+1;trk[0].xp_note[i]=note;vl_end(&r,&trk[0]);io_end();
 }
 ol_cancel(IO_MIDI,0);for(unsigned i=0;i<4;i++)Q(OL_RETIRED_TOKEN(0,i));Q(!used());
 VL_REPLAY_PREPARE(&trk[0],4);trk[0].xp_n=0;
 for(unsigned i=0;i<4;i++){
  VL_REPLAY(&trk[0],i);vl_result_t r;vl_begin(&r,&trk[0],VL_ON,60+i);voice_t*v=&trk[0].v[i];v->active=v->gate=1;v->note=60+i;vl_start(&trk[0],v);vl_end(&r,&trk[0]);
 }
 VL_REPLAY_END(&trk[0]);Q(!ol_state.gap_tracks&&!ol_state.orphan_replay&&ol_state.decision.mask==15);for(unsigned i=0;i<4;i++)Q(!OL_RETIRED_TOKEN(0,i));
 clear();uint8_t refused=60;io_begin(IO_MIDI,&trk[0],4,60,IO_ON,60);Q(ol_prepare(1,&refused));io_component(60,IO_DISPATCH);
 vl_result_t qr;vl_begin(&qr,&trk[0],VL_ON,60);vl_pending(&trk[0],0);trk[0].xp_n=1;trk[0].xp_note[0]=60;vl_end(&qr,&trk[0]);io_end();
 VL_REPLAY_PREPARE(&trk[0],1);trk[0].xp_n=0;VL_REPLAY(&trk[0],0);vl_begin(&qr,&trk[0],VL_ON,60);VL_REFUSE();vl_end(&qr,&trk[0]);VL_REPLAY_END(&trk[0]);Q(ol_state.component[0].flags&OL_REFUSED);Q(!ol_state.component[0].pending&&!ol_state.gap_tracks);
 /* Impossible under the current four-entry physical queue: fail closed without
  * overwriting a retirement if a future producer violates that bound. */
 clear();for(unsigned i=0;i<4;i++){vl_tracks[0].pending[i]=i+1;ol_retire_pending(0,i+1);}vl_tracks[0].replay[0]=5;ol_retire_pending(0,5);Q(ol_state.gap_tracks==1);for(unsigned i=0;i<4;i++)Q(OL_RETIRED_TOKEN(0,i)==i+1);
 printf("max instrumented pool visits/operation=%u (not cycles; fixed slot scans additional)\n",max_pool_visits);
 printf("strict shadow: %u checks, 1000 lifecycle/capacity replays; request=%zu component=%zu group=%zu binding=%zu state=%zu adapter=%zu; no sanitizer exclusions\n",checks,sizeof(ol_request_t),sizeof(ol_component_t),sizeof(ol_group_t),sizeof(ol_binding_t),sizeof ol_state,sizeof io_state);return 0;
}
