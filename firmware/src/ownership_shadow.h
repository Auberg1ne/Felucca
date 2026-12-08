/* SPDX-License-Identifier: GPL-3.0-only */
/* Default-off C0-only logical shadow. NO acoustic dispatch. See qualification
 * document: bounded candidate admission is not legacy acceptance policy. */
#ifndef FELUCCA_GRAINSTORM_ALPHA
#define FELUCCA_GRAINSTORM_ALPHA 0
#endif
#ifndef FELUCCA_GRAINSTORM_HOLD
#define FELUCCA_GRAINSTORM_HOLD 0
#endif
#ifndef FELUCCA_GRAINSTORM_RELEASE
#define FELUCCA_GRAINSTORM_RELEASE 0
#endif
#if FELUCCA_GRAINSTORM_RELEASE
#if !FELUCCA_GRAINSTORM_ALPHA || !FELUCCA_GRAINSTORM_HOLD
#error "RELEASE requires ALPHA and HOLD infrastructure"
#endif
static void gp_fence(void);
static void gp_project(void);
static void gp_suppress(void);
static uint64_t gp_prepare(unsigned,unsigned,unsigned,unsigned);
static void gp_commit(uint64_t,int);
#define GP_FENCE() gp_fence()
#define GP_PROJECT() gp_project()
#define GP_SUPPRESS() gp_suppress()
#else
#define GP_FENCE() ((void)0)
#define GP_PROJECT() ((void)0)
#define GP_SUPPRESS() ((void)0)
#endif
#ifndef FELUCCA_GRAINSTORM_COUNTERPOINT
#define FELUCCA_GRAINSTORM_COUNTERPOINT 0
#endif
#if FELUCCA_GRAINSTORM_COUNTERPOINT
#if !FELUCCA_GRAINSTORM_ALPHA || !FELUCCA_GRAINSTORM_HOLD || !FELUCCA_GRAINSTORM_RELEASE
#error "COUNTERPOINT requires ALPHA, HOLD and RELEASE"
#endif
static void gcp_clear(void);
static void gcp_scope(unsigned);
#define GCP_CLEAR() gcp_clear()
#define GCP_SCOPE(m) gcp_scope(m)
#define GCP_ADMIT(s,t,p,v) gcp_admit(s,t,p,v)
#else
#define GCP_CLEAR() ((void)0)
#define GCP_SCOPE(m) ((void)0)
#define GCP_ADMIT(s,t,p,v) ga_admit(t,p,v)
#endif
#ifndef FELUCCA_GRAINSTORM_CONDUCTOR
#define FELUCCA_GRAINSTORM_CONDUCTOR 0
#endif
#if FELUCCA_GRAINSTORM_CONDUCTOR
#if !FELUCCA_GRAINSTORM_ALPHA || !FELUCCA_GRAINSTORM_HOLD || !FELUCCA_GRAINSTORM_RELEASE || !FELUCCA_GRAINSTORM_COUNTERPOINT
#error "CONDUCTOR requires ALPHA, HOLD, RELEASE and COUNTERPOINT"
#endif
#define GF_LINK(t,p) gf_link(p,ga.config.focus[t])
#else
#define GF_LINK(t,p) (p)
#endif
#ifndef FELUCCA_GRAINSTORM_MOTION
#define FELUCCA_GRAINSTORM_MOTION 0
#endif
#if FELUCCA_GRAINSTORM_MOTION
#if !FELUCCA_GRAINSTORM_ALPHA || !FELUCCA_GRAINSTORM_HOLD || !FELUCCA_GRAINSTORM_RELEASE || !FELUCCA_GRAINSTORM_COUNTERPOINT || !FELUCCA_GRAINSTORM_CONDUCTOR
#error "MOTION requires CONDUCTOR and all its dependencies"
#endif
static void gm_reset(void);
#define GM_LINK(s,t,p) gm_link(s,GF_LINK(t,p),GE_MOTION)
#else
#define GM_LINK(s,t,p) GF_LINK(t,p)
#endif
#ifndef FELUCCA_GRAINSTORM_CHAOS
#define FELUCCA_GRAINSTORM_CHAOS 0
#endif
#if FELUCCA_GRAINSTORM_CHAOS
#if !FELUCCA_GRAINSTORM_MOTION
#error "CHAOS requires MOTION and all its dependencies"
#endif
static void gc_reset(void);
#endif
#ifndef FELUCCA_GRAINSTORM_SPACE
#define FELUCCA_GRAINSTORM_SPACE 0
#endif
#if FELUCCA_GRAINSTORM_SPACE
#if !FELUCCA_GRAINSTORM_CHAOS
#error "SPACE requires CHAOS and all its dependencies"
#endif
static void gs_reset(void);
static void gs_scope(unsigned);
#define GS_LINK(s,t,p) gs_link(t,GM_LINK(s,t,p),GE_SPACE)
#else
#define GS_LINK(s,t,p) GM_LINK(s,t,p)
#endif
#ifndef FELUCCA_GRAINSTORM_SEQUENCE
#define FELUCCA_GRAINSTORM_SEQUENCE 0
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
#if !FELUCCA_GRAINSTORM_MORPH
#error "SEQUENCE requires MORPH and all its dependencies"
#endif
static unsigned gy_running(void);
static void gy_stop(void);
static void gy_reset(unsigned);
static void gy_block(unsigned);
#endif
#ifndef FELUCCA_GRAINSTORM_MORPH
#define FELUCCA_GRAINSTORM_MORPH 0
#endif
#if FELUCCA_GRAINSTORM_MORPH
#if !FELUCCA_GRAINSTORM_MEMORY
#error "MORPH requires MEMORY and all its dependencies"
#endif
static void gx_cancel(void);
static void gx_block(unsigned,unsigned);
#endif
#ifndef FELUCCA_GRAINSTORM_MEMORY
#define FELUCCA_GRAINSTORM_MEMORY 0
#endif
#if FELUCCA_GRAINSTORM_MEMORY
#if !FELUCCA_GRAINSTORM_CONDUCTING
#error "MEMORY requires CONDUCTING and all its dependencies"
#endif
static void gb_fence(unsigned project);
#endif
#ifndef FELUCCA_GRAINSTORM_CONDUCTING
#define FELUCCA_GRAINSTORM_CONDUCTING 0
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
#if !FELUCCA_GRAINSTORM_SPACE
#error "CONDUCTING requires SPACE and all its dependencies"
#endif
static unsigned ge_value(unsigned);
static void ge_fence(void);
static void ge_domain_lost(void);
static void ge_control(unsigned,unsigned);
#define GE_ENERGY ge_value(0)
#define GE_MOTION ge_value(1)
#define GE_CHAOS ge_value(2)
#define GE_SPACE ge_value(3)
#else
#define GE_ENERGY ga.config.energy
#define GE_MOTION ga.config.motion
#define GE_CHAOS ga.config.chaos
#define GE_SPACE ga.config.space
#endif
#if FELUCCA_GRAINSTORM_HOLD && !FELUCCA_GRAINSTORM_ALPHA
#error "HOLD requires ALPHA"
#endif
#if FELUCCA_GRAINSTORM_HOLD
static void gh_fence(void);
static void gh_cc(unsigned,unsigned,int);
static void gh_route(void);
static void gh_project_publish(void);
#define GH_PANIC() gh_fence()
#define GH_CC(m,c,a) gh_cc(m,c,a)
#define GH_ROUTE() gh_route()
#define GH_PROJECT() gh_project_publish()
#else
#define GH_PANIC() ((void)0)
#define GH_CC(...) ((void)0)
#define GH_ROUTE() ((void)0)
#define GH_PROJECT() ((void)0)
#endif
#if FELUCCA_GRAINSTORM_ALPHA
#if !FELUCCA_OWNERSHIP_LIFECYCLE_TEST || FELUCCA_GRAINSTORM_T1
#error "ALPHA requires explicit FOUNDATION lifecycle flags and T1 disabled"
#endif
static void ga_block(uint32_t);
static void ga_after(void);
static void ga_end_events(void);
static void ga_live(uint64_t);
static void g2_consume(void);
static void g2_publish(void);
#define G2_CONSUME() g2_consume()
#define G2_PUBLISH() g2_publish()
#define GA_BLOCK(n) ga_block(n)
#define GA_END_EVENTS() ga_end_events()
#define GA_AFTER() ga_after()
#define GA_LIVE(t) ga_live(t)
#else
#define G2_CONSUME() ((void)0)
#define G2_PUBLISH() ((void)0)
#define GA_BLOCK(...) ((void)0)
#define GA_END_EVENTS() ((void)0)
#define GA_AFTER() ((void)0)
#define GA_LIVE(...) ((void)0)
#endif
#ifndef FELUCCA_OWNERSHIP_SHADOW
#define FELUCCA_OWNERSHIP_SHADOW 0
#endif
#ifndef FELUCCA_STAGED_INPUT
#define FELUCCA_STAGED_INPUT 0
#endif
#ifndef FELUCCA_OWNERSHIP_LIFECYCLE_TEST
#define FELUCCA_OWNERSHIP_LIFECYCLE_TEST 0
#endif
#if FELUCCA_OWNERSHIP_LIFECYCLE_TEST
#if !FELUCCA_OWNED_RELEASE_TEST
#error "controlled lifecycle requires owned release test configuration"
#endif
static int ow_prepare_allowed(unsigned,unsigned);
static int ow_live_allowed(void);
static int ow_replay_allowed(unsigned,uint64_t);
static void ow_poll(void);
#define OW_POLL() ow_poll()
#else
#define OW_POLL() ((void)0)
#endif
#ifndef FELUCCA_GRAINSTORM_T1
#define FELUCCA_GRAINSTORM_T1 0
#endif
#if FELUCCA_GRAINSTORM_T1
#if !FELUCCA_OWNERSHIP_LIFECYCLE_TEST
#error "T1 requires the controlled FOUNDATION lifecycle configuration"
#endif
static void t1_before(void);
static void t1_after(void);
#define T1_BEFORE() t1_before()
#define T1_AFTER() t1_after()
#else
#define T1_BEFORE() ((void)0)
#define T1_AFTER() ((void)0)
#endif
#if FELUCCA_OWNERSHIP_SHADOW
#if !FELUCCA_VOICE_LIFECYCLE
#error "ownership shadow requires reliable lifecycle"
#endif
enum {OL_REQUESTS=96,OL_COMPONENTS=288,OL_GROUPS=NTRK*NVOICE};
_Static_assert(OL_REQUESTS<256&&OL_GROUPS<=32&&NTRK<=8,"bounded shadow indexes/masks");
enum {OL_HELD=1,OL_PEDAL=2,OL_RARP=4};
enum {OL_SILENT=1,OL_PENDING=2,OL_REFUSED=4,OL_LOST=8,OL_ARP=16,OL_FULL=32,OL_PARTIAL=64,OL_COALESCED=128};
enum {OL_STEAL=1,OL_NATURAL=2,OL_INVALIDATE=3,OL_RETARGET=4,OL_PENDING_END=5};
typedef struct { uint64_t ticket; uint8_t producer,channel,key,track,root,n,state,mode; } ol_request_t;
#define OL_INDEXED_COMPONENTS 1
typedef struct { uint16_t next; uint8_t request,ordinal,pitch,flags,group,reason,pending,pad; } ol_component_t;
typedef struct { uint32_t mask; uint8_t used,track,pitch,released; } ol_group_t;
typedef struct {uint64_t generation,revision;} ol_binding_t;
typedef struct {uint64_t transaction;uint8_t request,operation,prepared,failed;} ol_context_t;
typedef struct {uint64_t revision;uint32_t mask;} ol_decision_t;
static struct {
 ol_request_t request[OL_REQUESTS];ol_component_t component[OL_COMPONENTS];
 ol_group_t group[OL_GROUPS];ol_binding_t binding[OL_GROUPS];ol_context_t context[IO_DEPTH];uint8_t slot_group[OL_GROUPS];
 uint64_t pending_token[NTRK][4];
 uint16_t pending_refs[NTRK][4],pending_count[NTRK];
 uint16_t head[OL_REQUESTS],owners[OL_GROUPS],used_components,used_requests;
 uint32_t request_bits[OL_REQUESTS/32],component_bits[OL_COMPONENTS/32];
 uint64_t serial,revision,last_event;ol_decision_t decision;
 uint32_t capacity,malformed,stale_events,gaps,logical_releases,refused,stolen,natural,invalidated,retargeted,acoustic_off,mode_changes,orphan_replay,loops;
 uint8_t gap_tracks,fault,mode_seen[NTRK];
} ol_state;
#if FELUCCA_STAGED_INPUT
static int ad_suppress(const io_event_t*,const vl_result_t*);
static int ad_precheck(unsigned,const uint8_t*);
static unsigned ad_old(unsigned);
static void ad_committed(uint64_t);
#endif
static void ol_tick(void)
{
 if(ol_state.revision==UINT64_MAX)ol_state.fault=1;else ol_state.revision++;
}
/* Work-visit accounting is diagnostic only: no admission/release/health path
 * reads it. Retain the field/layout, and exact counts with observers enabled. */
static void ol_loop(void)
{
#if FELUCCA_INPUT_OBSERVER || FELUCCA_VOICE_OBSERVER
 if(ol_state.loops!=UINT32_MAX)ol_state.loops++;
#endif
}
static unsigned ol_find(unsigned p,unsigned t,unsigned ch,unsigned key)
{
 for(unsigned i=0;i<OL_REQUESTS;i++){ol_loop();ol_request_t*r=&ol_state.request[i];
  if(r->ticket&&r->producer==p&&r->track==t&&r->channel==ch&&r->key==key)return i+1;
 }return 0;
}
static unsigned ol_owners(unsigned g){return g&&g<=OL_GROUPS?ol_state.owners[g-1]:0;}
static void ol_set_group(ol_component_t*c,unsigned g)
{
 if(c->group==g)return;
 if(c->group){if(!ol_state.owners[c->group-1])ol_state.fault=1;else ol_state.owners[c->group-1]--;}
 c->group=g;if(g)ol_state.owners[g-1]++;
}
static unsigned ol_free(const uint32_t*bits,unsigned words,unsigned extra)
{
 for(unsigned i=0;i<words;i++){ol_loop();uint32_t free=~bits[i];if(extra&&((extra-1)/32)==i)free|=1u<<((extra-1)%32);if(free)return i*32+__builtin_ctz(free)+1;}
 return 0;
}
static void ol_decide(void)
{
 ol_state.decision=(ol_decision_t){ol_state.revision,0};
 if(ol_state.fault)return;
 for(unsigned g=0;g<OL_GROUPS;g++){
  ol_group_t*x=&ol_state.group[g];if(!x->used||!x->mask||(ol_state.gap_tracks>>x->track&1)||ol_owners(g+1))continue;
  for(unsigned k=0;k<OL_GROUPS;k++)if((x->mask>>k&1)&&trk[k/NVOICE].v[k%NVOICE].gate)ol_state.decision.mask|=1u<<k;
 }
}
static void ol_gap(unsigned track);
static int ol_pending_present(unsigned track,uint64_t token)
{
 if(!token)return 0;
 for(unsigned i=0;i<4;i++)if(vl_tracks[track].pending[i]==token||vl_tracks[track].replay[i]==token)return 1;
 return 0;
}
static unsigned ol_pending_slot(unsigned track,uint64_t token)
{
 unsigned free=4;
 for(unsigned i=0;i<4;i++){
  uint64_t *old=&ol_state.pending_token[track][i];
  if(*old==token&&token)return i+1;
  if(*old&&!ol_state.pending_refs[track][i]&&!ol_pending_present(track,*old))*old=0;
  if(!*old&&free==4)free=i;
 }
 if(free<4){ol_state.pending_token[track][free]=token;return free+1;}
 ol_gap(track);return 0;
}
static uint64_t ol_pending_token(const ol_component_t*c)
{
 if(!c->request||!c->pending)return 0;
 return ol_state.pending_token[ol_state.request[c->request-1].track][c->pending-1];
}
#define OL_PENDING_TOKEN(c) ol_pending_token(c)
static uint64_t ol_retired_token(unsigned t,unsigned i)
{return ol_state.pending_refs[t][i]?0:ol_state.pending_token[t][i];}
#define OL_RETIRED_TOKEN(t,i) ol_retired_token(t,i)
static void ol_set_pending(ol_component_t*c,uint64_t token)
{
 unsigned t=ol_state.request[c->request-1].track;
 if(ol_pending_token(c)==token)return;
 if(c->pending){unsigned old=c->pending-1;if(!ol_state.pending_refs[t][old]||!ol_state.pending_count[t])ol_state.fault=1;else{ol_state.pending_refs[t][old]--;ol_state.pending_count[t]--;}c->pending=0;}
 if(token){unsigned slot=ol_pending_slot(t,token);if(slot){c->pending=slot;ol_state.pending_refs[t][slot-1]++;ol_state.pending_count[t]++;}}
}
static void ol_retire_pending(unsigned track,uint64_t token)
{if(ol_pending_present(track,token))ol_pending_slot(track,token);}
/* Never calls trk_note_off/voice_kill or allocates. Stale tickets are harmless. */
static void ol_remove(unsigned idx)
{
 if(!idx||idx>OL_REQUESTS||!ol_state.request[idx-1].ticket)return;
 unsigned node=ol_state.head[idx-1];
 for(unsigned n=0;n<4&&node;n++){
  ol_loop();if(node>OL_COMPONENTS){ol_state.fault=1;return;}unsigned i=node-1;ol_component_t*c=&ol_state.component[i];node=c->next;
  ol_set_pending(c,0);ol_set_group(c,0);*c=(ol_component_t){0};
  ol_state.component_bits[i/32]&=~(1u<<(i%32));ol_state.used_components--;
 }
 if(node)ol_state.fault=1;
 ol_state.head[idx-1]=0;ol_state.request_bits[(idx-1)/32]&=~(1u<<((idx-1)%32));ol_state.used_requests--;
 ol_state.request[idx-1]=(ol_request_t){0};ol_state.logical_releases++;ol_tick();
}
static ol_decision_t ol_cancel(unsigned producer,unsigned track)
{
 for(unsigned i=0;i<OL_REQUESTS;i++){ol_request_t*r=&ol_state.request[i];if(r->ticket&&(r->producer==producer||(producer==IO_ARP_IN&&(r->state&OL_RARP)))&&r->track==track)ol_remove(i+1);}
 ol_decide();return ol_state.decision;
}
static ol_decision_t ol_release(uint64_t ticket)
{
 for(unsigned i=0;i<OL_REQUESTS;i++)if(ticket&&ol_state.request[i].ticket==ticket){ol_remove(i+1);break;}
 ol_decide();return ol_state.decision;
}
static void ol_gap(unsigned track)
{ol_state.gap_tracks|=1u<<track;if(ol_state.gaps!=UINT32_MAX)ol_state.gaps++;ol_tick();}
static void ol_input_gap(unsigned t){if(t<NTRK)ol_gap(t);else ol_state.fault=1;}
static void ol_detach(unsigned slot,unsigned reason)
{
 if(!ol_state.slot_group[slot])return;
 ol_group_t*g=&ol_state.group[ol_state.slot_group[slot]-1];g->mask&=~(1u<<slot);ol_state.slot_group[slot]=0;
 if(reason==OL_STEAL)ol_state.stolen++;if(reason==OL_NATURAL)ol_state.natural++;
 if(reason==OL_INVALIDATE)ol_state.invalidated++;if(reason==OL_RETARGET)ol_state.retargeted++;
 if(!g->mask){
  unsigned gid=(unsigned)(g-ol_state.group)+1;
  for(unsigned i=0;i<OL_COMPONENTS;i++){ol_loop();ol_component_t*c=&ol_state.component[i];if(c->request&&c->group==gid){ol_set_group(c,0);c->reason=reason;c->flags|=OL_SILENT;if(reason!=OL_RETARGET)c->flags|=OL_LOST;}}
  *g=(ol_group_t){0};
 }ol_tick();
}
static unsigned ol_group(unsigned track,unsigned pitch)
{
 for(unsigned g=0;g<OL_GROUPS;g++)if(ol_state.group[g].used&&ol_state.group[g].track==track&&ol_state.group[g].pitch==pitch)return g+1;
 for(unsigned g=0;g<OL_GROUPS;g++)if(!ol_state.group[g].used){ol_state.group[g]=(ol_group_t){0,1,track,pitch,0};return g+1;}
 ol_gap(track);return 0;
}
static void ol_attach(unsigned gid)
{
 if(!gid)return;ol_group_t*g=&ol_state.group[gid-1];
 for(unsigned i=0;i<OL_COMPONENTS;i++){ol_loop();ol_component_t*c=&ol_state.component[i];
  if(!c->request||(c->flags&(OL_LOST|OL_ARP|OL_FULL|OL_REFUSED)))continue;
  ol_request_t*r=&ol_state.request[c->request-1];
  if(r->track==g->track&&c->pitch==g->pitch&&!c->pending){ol_set_group(c,gid);c->reason=0;c->flags&=~OL_SILENT;}
 }
}
/* Snapshot only after synchronization, or C0 synchronous allocator completion.
 * Expected generations/revisions are minimal association metadata, not a second
 * completion channel. Reliable completion remains in vl_tracks. */
static void ol_reconcile(void)
{
 uint32_t changed=0,gates=0;
 for(unsigned k=0;k<OL_GROUPS;k++){
  unsigned t=k/NVOICE,s=k%NVOICE;if(trk[t].v[s].gate)gates|=1u<<k;vl_slot_t*v=&vl_tracks[t].slot[s];ol_binding_t*b=&ol_state.binding[k];
  if(vl_tracks[t].fault&&!(ol_state.gap_tracks>>t&1))ol_gap(t);
  if(ol_state.slot_group[k]){
   ol_group_t*g=&ol_state.group[ol_state.slot_group[k]-1];
   if(!v->bound||!trk[t].v[s].active){
    ol_detach(k,v->acknowledged==b->generation&&v->revision==b->revision?OL_NATURAL:OL_INVALIDATE);continue;
   }
   if(v->bound&VL_STOLEN){ol_detach(k,OL_STEAL);continue;}
   if(v->generation!=b->generation||v->revision!=b->revision){
    if(g->track!=t||g->pitch!=v->note)ol_detach(k,OL_RETARGET);
    else {changed|=1u<<(ol_state.slot_group[k]-1);ol_tick();} /* same-pitch retrigger transfers shared eligibility */
   }
  }
  if(v->bound==VL_BOUND&&trk[t].v[s].active){
   if(!ol_state.slot_group[k]){ol_state.slot_group[k]=ol_group(t,v->note);if(ol_state.slot_group[k]){ol_state.group[ol_state.slot_group[k]-1].mask|=1u<<k;changed|=1u<<(ol_state.slot_group[k]-1);}}
   b->generation=v->generation;b->revision=v->revision;
  }
 }
 for(unsigned g=0;g<OL_GROUPS;g++)if(ol_state.group[g].used){
  ol_group_t*x=&ol_state.group[g];unsigned released=!(x->mask&gates);
  if(x->released!=released){x->released=released;if(released)ol_state.acoustic_off++;ol_tick();}
  if(changed>>g&1)ol_attach(g+1);
 }
}
static void ol_slot_stolen(unsigned t,unsigned k){ol_detach(t*NVOICE+k,OL_STEAL);}
static void ol_slot_invalidated(unsigned t,unsigned k){ol_detach(t*NVOICE+k,OL_INVALIDATE);}
static void ol_share(ol_component_t *c,unsigned track)
{
 if(!c||c->pending||(c->flags&(OL_LOST|OL_ARP|OL_FULL|OL_REFUSED)))return;
 for(unsigned g=0;g<OL_GROUPS;g++)if(ol_state.group[g].used&&ol_state.group[g].track==track&&ol_state.group[g].pitch==c->pitch){ol_set_group(c,g+1);c->reason=0;c->flags&=~OL_SILENT;return;}
}
static int ol_decision_current(ol_decision_t d)
{
 if(ol_state.fault||d.revision!=ol_state.revision)return 0;
 for(unsigned k=0;k<OL_GROUPS;k++)if(d.mask>>k&1){
  ol_binding_t*b=&ol_state.binding[k];vl_slot_t*v=&vl_tracks[k/NVOICE].slot[k%NVOICE];
  if(!ol_state.slot_group[k]||!v->bound||!trk[k/NVOICE].v[k%NVOICE].gate||v->generation!=b->generation||v->revision!=b->revision||ol_owners(ol_state.slot_group[k]))return 0;
  if(ol_state.gap_tracks>>(k/NVOICE)&1)return 0;
 }return 1;
}
/* Called with the FULL actual intended expansion before ANY component dispatch.
 * On shortage, atomically refuses only the shadow candidate, never legacy input. */
static int ol_prepare(unsigned n,const uint8_t *notes)
{
 if(!io_state.depth||io_state.depth>IO_DEPTH)return 0;
#if FELUCCA_STAGED_INPUT
 if(!ad_precheck(n,notes))return 0;
#endif
 unsigned depth=io_state.depth-1;ol_context_t*x=&ol_state.context[depth];io_event_t*e=&io_state.stack[depth].e;
 if(x->prepared||x->operation!=IO_ON)return 0;
 if(x->transaction!=e->transaction){ol_gap(e->id.track);return 0;}
 x->prepared=1;
#if FELUCCA_OWNERSHIP_LIFECYCLE_TEST
 if(!ow_prepare_allowed(e->id.producer,e->id.track)){x->failed=1;return 0;}
#endif
 unsigned old=ol_find(e->id.producer,e->id.track,e->id.channel,e->id.key);
#if FELUCCA_STAGED_INPUT
 old=ad_old(old);
#endif
 unsigned free_req=ol_free(ol_state.request_bits,OL_REQUESTS/32,old);
 unsigned free_comp=OL_COMPONENTS-ol_state.used_components+(old?ol_state.request[old-1].n:0);
 unsigned valid=n>=1&&n<=4&&notes&&e->id.producer<=IO_ARP_OUT&&e->id.track<NTRK;
 if(valid)for(unsigned i=0;i<n;i++)valid&=notes[i]<128;
 if(e->id.producer==IO_LOCAL)valid&=e->id.channel==255&&e->id.key<27;
 if(e->id.producer==IO_MIDI)valid&=e->id.channel<16&&e->id.key<128;
 if(!valid||!free_req||free_comp<n||ol_state.fault||ol_state.serial==UINT64_MAX){
  x->failed=1;
  if(!valid)ol_state.malformed++;
  else if(!free_req||free_comp<n){if(ol_state.capacity!=UINT32_MAX)ol_state.capacity++;}
  if(ol_state.serial==UINT64_MAX)ol_state.fault=1;
  ol_gap(e->id.track);return 0;
 }
 if(old)ol_remove(old);
 ol_request_t*r=&ol_state.request[free_req-1];*r=(ol_request_t){++ol_state.serial,e->id.producer,e->id.channel,e->id.key,e->id.track,e->root,n,OL_HELD,trk_vmode(&trk[e->id.track])};
 if((r->producer==IO_LOCAL||r->producer==IO_MIDI)&&trk[r->track].p[P_AMODE])r->state|=OL_RARP;
 x->request=free_req;ol_state.request_bits[(free_req-1)/32]|=1u<<((free_req-1)%32);ol_state.used_requests++;
 unsigned tail=0;
 for(unsigned ordinal=0;ordinal<n;ordinal++){
  unsigned node=ol_free(ol_state.component_bits,OL_COMPONENTS/32,0),i=node-1;
  if(!node){ol_state.fault=1;ol_gap(e->id.track);return 0;} /* preflight invariant */
  ol_state.component_bits[i/32]|=1u<<(i%32);ol_state.used_components++;
  ol_state.component[i]=(ol_component_t){0,free_req,ordinal,notes[ordinal],OL_SILENT|((r->state&OL_RARP)?OL_ARP:0),0,0,0,0};
  if(tail)ol_state.component[tail-1].next=node;else ol_state.head[free_req-1]=node;tail=node;
 }
 ol_tick();
#if FELUCCA_STAGED_INPUT
 ad_committed(r->ticket);
#endif
 return 1;
}
static ol_component_t *ol_component(ol_context_t *x,unsigned ordinal)
{
 if(!x||!x->request)return 0;
 unsigned node=ol_state.head[x->request-1];
 for(unsigned n=0;n<4&&node;n++){ol_loop();if(node>OL_COMPONENTS){ol_state.fault=1;return 0;}ol_component_t*c=&ol_state.component[node-1];if(c->ordinal==ordinal)return c;node=c->next;}return 0;
}
static void ol_flags(ol_component_t*c,const vl_result_t*r)
{
 if(r->flags&VL_REFUSED){c->flags|=OL_REFUSED;ol_state.refused++;}
 if(r->flags&VL_PARTIAL)c->flags|=OL_PARTIAL;
 if(r->flags&VL_COALESCED)c->flags|=OL_COALESCED;
}
static void ol_result(const io_event_t *e,const vl_result_t *r,ol_context_t *x)
{
 unsigned t=r->track;
 if(t>=NTRK||t!=e->id.track){ol_state.fault=1;return;}
 unsigned linked=0;
 for(unsigned i=0;i<4;i++){
  uint64_t*old=&ol_state.pending_token[t][i];
  if(*old&&*old==r->replay)linked++;
  else if(*old&&!ol_state.pending_refs[t][i]&&!ol_pending_present(t,*old))*old=0;
 }
 if(r->stolen)for(unsigned k=0;k<OL_GROUPS;k++)if(r->stolen>>k&1)ol_detach(k,OL_STEAL);
 /* Mode changes are observed, not given a new allocator or restoration policy. */
 if(ol_state.mode_seen[t]!=trk_vmode(&trk[t])){ol_state.mode_seen[t]=trk_vmode(&trk[t]);ol_state.mode_changes++;ol_tick();}
 if(ol_state.pending_count[t])for(unsigned i=0;i<OL_COMPONENTS;i++){
  ol_loop();ol_component_t*c=&ol_state.component[i];if(!c->request||ol_state.request[c->request-1].track!=t)continue;
  uint64_t token=ol_pending_token(c);
  if(token&&token==r->replay){linked++;ol_set_pending(c,0);c->flags&=~OL_PENDING;ol_flags(c,r);}
  else if(token&&!ol_pending_present(t,token)){ol_set_pending(c,0);c->flags=(c->flags&~OL_PENDING)|OL_LOST|OL_SILENT;c->reason=OL_PENDING_END;}
 }
 if(r->replay)for(unsigned i=0;i<4;i++)if(ol_state.pending_token[t][i]==r->replay){if(ol_state.pending_refs[t][i])ol_state.fault=1;else ol_state.pending_token[t][i]=0;}
 ol_component_t*c=ol_component(x,e->component);
 if(c&&r->operation==VL_ON){
  ol_flags(c,r);
  if(r->flags&VL_QUEUED){ol_set_pending(c,r->pending_new);c->flags|=OL_PENDING;}
 }
 if(r->replay&&!linked){ol_state.orphan_replay++;ol_gap(t);}
 if(!x&&!r->replay&&r->operation==VL_ON)ol_gap(t); /* unadapted source */
 ol_reconcile();if(c&&r->operation==VL_ON)ol_share(c,t);ol_tick();
 if(!x)ol_decide(); /* replay can retire a cancelled pending owner */
}
static void ol_event(const io_event_t *e,const vl_result_t *r)
{
 if(e->id.track>=NTRK){ol_state.fault=1;return;}
#if FELUCCA_STAGED_INPUT
 if(ad_suppress(e,r)){
  if(r)ol_result(e,r,0);
  if(e->kind==IO_END&&io_state.depth&&io_state.depth<=IO_DEPTH)ol_state.context[io_state.depth-1]=(ol_context_t){0};
  return;
 }
#endif
 if(!e->transaction){ol_state.fault=1;if(!(ol_state.gap_tracks>>e->id.track&1))ol_gap(e->id.track);}
 if(e->kind==IO_REPLACED)return; /* diagnostic-only, not a reliable transaction */
 unsigned depth=io_state.depth;ol_context_t*x=depth&&depth<=IO_DEPTH?&ol_state.context[depth-1]:0;
 if(depth>IO_DEPTH){ol_gap(e->id.track);return;}
 if(e->kind==IO_BEGIN||!x){
  if(!e->transaction||e->transaction<=ol_state.last_event){ol_state.stale_events++;ol_gap(e->id.track);return;}
  ol_state.last_event=e->transaction;
 }else if(x->transaction!=e->transaction){ol_state.stale_events++;ol_gap(e->id.track);return;}
 if(e->kind==IO_BEGIN){
  if(!x){ol_gap(e->id.track);return;}
  *x=(ol_context_t){e->transaction,0,e->operation,0,0};
  if(e->operation!=IO_ON)x->request=ol_find(e->id.producer,e->id.track,e->id.channel,e->id.key);
  if(!e->transaction){ol_state.fault=1;ol_gap(e->id.track);}return;
 }
 if(e->kind==IO_COMPONENT||e->kind==IO_ROUTING){
  ol_component_t*c=ol_component(x,e->component);
  if(!c&&x&&x->request&&e->operation==IO_ON){ol_gap(e->id.track);return;}
  if(c&&e->operation==IO_ON){
   if(e->detail==IO_ARP)c->flags|=OL_ARP;
   if(e->detail==IO_ARP_FULL)c->flags|=OL_FULL;
   if(e->detail==IO_SHARED&&!(c->flags&OL_ARP)){
    for(unsigned j=0;j<trk[e->id.track].xp_n;j++)if(trk[e->id.track].xp_note[j]==c->pitch){ol_set_pending(c,vl_tracks[e->id.track].pending[j]);c->flags|=OL_PENDING;}
    ol_reconcile();ol_share(c,e->id.track);
   }
  }return;
 }
 if(e->kind==IO_ALLOCATOR&&r){ol_result(e,r,x);return;}
 if(e->kind==IO_CONTROL&&e->id.channel==255&&e->id.key==255){
  if(e->id.producer==IO_INTERNAL){for(unsigned i=0;i<OL_REQUESTS;i++)if(ol_state.request[i].ticket&&ol_state.request[i].track==e->id.track)ol_remove(i+1);}
  else ol_cancel(e->id.producer,e->id.track);
  ol_decide();return;
 }
 if(e->kind==IO_END&&x){
  if(e->operation==IO_ON&&!x->prepared){ol_gap(e->id.track);x->failed=1;}
  if(x->request&&e->operation==IO_OFF)ol_remove(x->request);
  else if(x->request&&e->operation==IO_DEFER){ol_state.request[x->request-1].state|=OL_PEDAL;ol_tick();}
  *x=(ol_context_t){0};ol_decide();
 }
}
#define OL_RECONCILE() ol_reconcile()
#else
#define OL_RECONCILE() ((void)0)
#endif
