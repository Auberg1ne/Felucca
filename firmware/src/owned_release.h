/* SPDX-License-Identifier: GPL-3.0-only */
/* Qualification-only Option A adapter. No activation API or event generator. */
#ifndef FELUCCA_OWNED_RELEASE_TEST
#define FELUCCA_OWNED_RELEASE_TEST 0
#endif
#if FELUCCA_OWNED_RELEASE_TEST
#if !FELUCCA_OWNERSHIP_SHADOW || !FELUCCA_OWNED_INPUT_TEST
#error "owned release qualification requires owned input and reliable ledger"
#endif
enum {OR_IDLE,OR_RELEASE,OR_SHARED,OR_STALE,OR_UNSUPPORTED,OR_FAULT};
static uint8_t or_enabled,or_status,or_destroy_mask;
static void or_keys_forget(unsigned);
static int or_scope_fast(track_t*t)
{
 unsigned ti=(unsigned)(t-trk);
 if(ti>=NTRK||t->engine!=ENGI_GRAIN||eng_idx(t->eng_req)!=ENGI_GRAIN||t->p[P_AMODE]||t->p[P_AHOLD]){or_status=OR_UNSUPPORTED;return 0;}
 if(trk_vmode(t)!=V_POLY&&(t->xf_on||t->xp_n)){or_status=OR_UNSUPPORTED;return 0;}
 unsigned bad=ol_state.fault||(ol_state.gap_tracks>>ti&1)||io_state.depth>IO_DEPTH||io_state.serial>UINT64_MAX-64||io_state.serial<ol_state.last_event||ol_state.revision>UINT64_MAX-4096;
 for(unsigned t0=0;t0<NTRK;t0++)bad|=vl_tracks[t0].fault||vl_tracks[t0].serial>UINT64_MAX-64;
 if(bad){or_status=OR_FAULT;return 0;}
 return 1;
}
static int or_scope(track_t*t)
{
 if(!or_scope_fast(t))return 0;
 unsigned ti=(unsigned)(t-trk);
 for(unsigned i=0;i<OL_REQUESTS;i++)if(ol_state.request[i].ticket&&ol_state.request[i].track==ti&&ol_state.request[i].mode!=trk_vmode(t)){or_status=OR_UNSUPPORTED;return 0;}
 return 1;
}
static int or_eligible(const ol_component_t*c)
{return c->request&&!(c->flags&(OL_LOST|OL_REFUSED|OL_FULL|OL_ARP));}
static void or_pitch_set(unsigned t,unsigned exclude,uint32_t held[4])
{
 for(unsigned k=0;k<4;k++)held[k]=0;
 for(unsigned i=0;i<OL_COMPONENTS;i++){
  ol_loop();ol_component_t*c=&ol_state.component[i];
  if(c->request!=exclude&&or_eligible(c)&&ol_state.request[c->request-1].track==t)held[c->pitch/32]|=1u<<(c->pitch%32);
 }
}
static unsigned or_self(unsigned id,unsigned group,uint64_t token)
{
 unsigned node=ol_state.head[id-1],n=0;
 for(unsigned i=0;i<4&&node;i++){
  ol_component_t*c=&ol_state.component[node-1];node=c->next;
  n+=group?c->group==group:ol_pending_token(c)==token;
 }return n;
}
static int or_binding(unsigned gid)
{
 ol_group_t*g=&ol_state.group[gid-1];
 if(!g->used||!g->mask)return 0;
 for(unsigned k=0;k<OL_GROUPS;k++)if(g->mask>>k&1){
  vl_slot_t*v=&vl_tracks[k/NVOICE].slot[k%NVOICE];voice_t*a=&trk[k/NVOICE].v[k%NVOICE];ol_binding_t*b=&ol_state.binding[k];
  if(ol_state.slot_group[k]!=gid||v->bound!=VL_BOUND||!a->active||a->note!=g->pitch||v->generation!=b->generation||v->revision!=b->revision)return 0;
 }return 1;
}
static int or_before_off(track_t*t,unsigned note)
{
 or_status=OR_STALE;
 if(!or_scope_fast(t)||!io_state.depth||io_state.depth>IO_DEPTH)return 0;
 io_event_t*e=&io_state.stack[io_state.depth-1].e;ol_context_t*x=&ol_state.context[io_state.depth-1];
 unsigned id=x->request,ti=(unsigned)(t-trk);
 if(e->operation!=IO_OFF||e->id.track!=ti||x->transaction!=e->transaction||!id||id>OL_REQUESTS)return 0;
 ol_request_t*r=&ol_state.request[id-1];
 if(r->mode!=trk_vmode(t)){or_status=OR_UNSUPPORTED;return 0;}
 if(!r->ticket||r->producer!=e->id.producer||r->channel!=e->id.channel||r->key!=e->id.key)return 0;
 ol_component_t*c=ol_component(x,e->component);
 if(!c||c->pitch!=note)return 0;
 ol_reconcile(); /* C0 only, after the existing join; never reads live C1 state. */
 unsigned gid=c->group,built=0;uint32_t held[4];uint64_t token=ol_pending_token(c);
 if(gid){
  if(!or_binding(gid)){or_status=OR_STALE;return 0;}
  if(ol_owners(gid)>or_self(id,gid,0)){or_status=OR_SHARED;return 0;}
 }
 if(token){
  unsigned slot=c->pending-1;
  if(ol_state.pending_refs[ti][slot]>or_self(id,0,token)){or_status=OR_SHARED;return 0;}
 }
 /* A newer same-pitch queue entry must not be cancelled by an old identity. */
 for(unsigned i=0;i<t->xp_n;i++)if(t->xp_note[i]==note&&(!token||vl_tracks[ti].pending[i]!=token)){or_status=OR_STALE;return 0;}
 if(!or_eligible(c)){or_status=OR_STALE;return 0;}
 if(!gid&&!token){
  if(trk_vmode(t)==V_POLY)return 0;
  unsigned candidate=0;for(unsigned i=0;i<t->nmono;i++)candidate|=t->mono_stack[i]==note;
  if(!candidate)return 0;
  or_pitch_set(ti,id,held);built=1;
  if(held[note/32]>>(note%32)&1){or_status=OR_SHARED;return 0;}
 }
 /* Do not let a pitch-only release touch an unvalidated replacement voice. */
 for(unsigned k=0;k<NVOICE;k++)if(t->v[k].gate&&t->v[k].note==note&&(!gid||!(ol_state.group[gid-1].mask>>(ti*NVOICE+k)&1))){or_status=OR_STALE;return 0;}
 if(trk_vmode(t)!=V_POLY){
  /* Retain the existing eight-note ordering and mono_pick priority. Drop only
   * candidates with no surviving eligible logical owner: never respawn a steal. */
  if(!built)or_pitch_set(ti,id,held);
  unsigned n=0;
  for(unsigned i=0;i<t->nmono;i++){unsigned p=t->mono_stack[i];if(p==note||(held[p/32]>>(p%32)&1))t->mono_stack[n++]=p;}
  t->nmono=(uint8_t)n;
 }
 or_status=OR_RELEASE;return 1;
}
static int or_before_on(track_t*t)
{
 if(!or_scope(t))return 0;
 /* Pending replay uses the reliable full token, never a diagnostic trace. */
 if(vl_replay_token){
  unsigned ti=(unsigned)(t-trk);
  for(unsigned i=0;i<4;i++)if(ol_state.pending_token[ti][i]==vl_replay_token&&ol_state.pending_refs[ti][i]){
#if FELUCCA_OWNERSHIP_LIFECYCLE_TEST
   if(!ow_replay_allowed(ti,vl_replay_token)){or_status=OR_UNSUPPORTED;return 0;}
#endif
   return 1;
  }
  or_status=OR_STALE;return 0;
 }
 if(!io_state.depth||io_state.depth>IO_DEPTH){or_status=OR_UNSUPPORTED;return 0;}
 io_event_t*e=&io_state.stack[io_state.depth-1].e;ol_context_t*x=&ol_state.context[io_state.depth-1];
 if(e->operation!=IO_ON||e->id.track!=(unsigned)(t-trk)||!x->prepared||!x->request||e->id.producer==IO_ARP_IN||e->id.producer==IO_ARP_OUT){or_status=OR_UNSUPPORTED;return 0;}
 /* Do not create a newer pending incarnation beside a gated same-pitch group.
  * The allocator's pitch-only OFF cannot independently address those histories. */
 if(t->xf_on)for(unsigned k=0;k<NVOICE;k++)if(t->v[k].gate&&t->v[k].note==e->pitch){or_status=OR_UNSUPPORTED;return 0;}
 return 1;
}
static void or_destroy_begin(track_t*t)
{
 unsigned ti=(unsigned)(t-trk);or_destroy_mask|=1u<<ti;
 /* Explicit destructive intent can discard logical identities even when the
  * observation serial is exhausted; fault latches still require quiescent reset. */
 if(ol_state.fault||io_state.serial>UINT64_MAX-64||io_state.serial<ol_state.last_event)
  for(unsigned i=0;i<OL_REQUESTS;i++)if(ol_state.request[i].ticket&&ol_state.request[i].track==ti)ol_remove(i+1);
 IO_FORGET(t,IO_INTERNAL,120);or_keys_forget(ti);
}
static void or_destroy_end(track_t*t){or_destroy_mask&=~(1u<<(unsigned)(t-trk));}
#define OR_DESTROY_BEGIN(t) do{if(or_enabled)or_destroy_begin(t);}while(0)
#define OR_DESTROY_END(t) do{if(or_enabled)or_destroy_end(t);}while(0)
#else
#define OR_DESTROY_BEGIN(...) ((void)0)
#define OR_DESTROY_END(...) ((void)0)
#endif
