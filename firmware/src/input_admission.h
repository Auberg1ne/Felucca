/* SPDX-License-Identifier: GPL-3.0-only */
/* Default-off exclusive C0 candidate transaction. No production refusal,
 * allocation policy, owner-aware release or activation/drain is implemented. */
#ifndef FELUCCA_STAGED_INPUT
#define FELUCCA_STAGED_INPUT 0
#endif
#ifndef FELUCCA_OWNED_INPUT_TEST
#define FELUCCA_OWNED_INPUT_TEST 0
#endif
#if FELUCCA_OWNED_INPUT_TEST && !FELUCCA_STAGED_INPUT
#error "owned input qualification requires staged input"
#endif
#if FELUCCA_STAGED_INPUT
#if !FELUCCA_OWNERSHIP_SHADOW
#error "staged input requires shadow ledger"
#endif
enum {AD_NONE,AD_ACCEPT,AD_CAPACITY,AD_INVALID,AD_FAULT,AD_STALE,AD_COMMITTED,AD_BUSY,AD_ABORT,AD_DRAIN};
typedef struct {
 uint64_t old_ticket,new_ticket,reserved_serial;
 uint32_t started,retargeted,released;
 uint16_t cells[4];
 uint8_t status,active,depth,producer,channel,key,track,old_track,old_idx,slot,n,old_n,root,old_root,flags,legacy_started,tainted;
 uint8_t notes[4],old_notes[4];
} ad_state_t;
static ad_state_t ad_state;
static void ad_taint(void)
{
 if(ad_state.tainted)return;
 ad_state.tainted=1;ol_gap(ad_state.track);if(ad_state.old_ticket&&ad_state.old_track!=ad_state.track)ol_gap(ad_state.old_track);
}
static void ad_refuse(unsigned status)
{ad_state.status=status;if(ad_state.legacy_started)ad_taint();}
static int ad_matches(const io_event_t*e)
{return ad_state.active&&e->id.producer==ad_state.producer&&e->id.channel==ad_state.channel&&e->id.key==ad_state.key;}
static void ad_begin(track_t*t,unsigned producer,unsigned channel,unsigned key,unsigned root,const uint8_t*notes,unsigned n,const uint8_t*old_notes,unsigned old_n,unsigned old_track)
{
 if(ad_state.active){if(ad_state.depth<255)ad_state.depth++;ad_refuse(AD_BUSY);return;}
 ad_state=(ad_state_t){0};ad_state.active=ad_state.depth=1;
 ad_state.producer=producer;ad_state.channel=channel;ad_state.key=key;ad_state.track=(unsigned)(t-trk);ad_state.root=root;ad_state.old_track=old_track;
 ad_state.n=n;ad_state.old_n=old_n>4?4:old_n;
 if(SM_BLOCKED()){ad_refuse(AD_DRAIN);return;}
 for(unsigned i=0;i<ad_state.old_n;i++)ad_state.old_notes[i]=old_notes[i];
 unsigned found=0;
 for(unsigned i=0;i<OL_REQUESTS;i++){
  ol_request_t*r=&ol_state.request[i];if(r->ticket&&r->producer==producer&&r->channel==channel&&r->key==key){if(found){ad_refuse(AD_INVALID);return;}found=i+1;}
 }
 if(found){ol_request_t*r=&ol_state.request[found-1];ad_state.old_idx=found;ad_state.old_ticket=r->ticket;ad_state.old_track=r->track;ad_state.old_root=r->root;}
 unsigned valid=n>=1&&n<=4&&notes;for(unsigned i=0;valid&&i<n;i++){ad_state.notes[i]=notes[i];valid&=notes[i]<128;}
 if(!valid){ad_refuse(AD_INVALID);return;}
 if(ol_state.fault||ol_state.serial==UINT64_MAX){ad_refuse(AD_FAULT);return;}
 unsigned free_comp=OL_COMPONENTS-ol_state.used_components+(found?ol_state.request[found-1].n:0);
 ad_state.slot=ol_free(ol_state.request_bits,OL_REQUESTS/32,found);
 if(!ad_state.slot||free_comp<n){ad_refuse(AD_CAPACITY);return;}
 uint32_t bits[OL_COMPONENTS/32];for(unsigned i=0;i<OL_COMPONENTS/32;i++)bits[i]=ol_state.component_bits[i];
 unsigned node=found?ol_state.head[found-1]:0;
 for(unsigned i=0;i<4&&node;i++){unsigned index=node-1;bits[index/32]&=~(1u<<(index%32));node=ol_state.component[index].next;}
 if(node){ad_refuse(AD_FAULT);return;}
 for(unsigned i=0;i<n;i++){unsigned cell=ol_free(bits,OL_COMPONENTS/32,0);if(!cell){ad_refuse(AD_FAULT);return;}ad_state.cells[i]=cell;bits[(cell-1)/32]|=1u<<((cell-1)%32);}
 ad_state.reserved_serial=ol_state.serial;ad_state.status=AD_ACCEPT;
}
/* No mutation or input dispatch: usable before repeated-note release. During
 * normal legacy OFF->ON replay the old ticket may already have been retired. */
static int ad_reserved(unsigned n,const uint8_t*notes,unsigned require_old)
{
 unsigned valid=ad_state.active&&ad_state.status==AD_ACCEPT&&n==ad_state.n&&notes&&ol_state.serial==ad_state.reserved_serial&&!ol_state.fault;
 if(!valid)return 0;
 for(unsigned i=0;i<n;i++)valid&=notes[i]==ad_state.notes[i];
 unsigned old=ad_state.old_idx;
 if(old&&ol_state.request[old-1].ticket!=ad_state.old_ticket){if(require_old)return 0;old=0;}
 unsigned slot=ad_state.slot;valid&=slot&&slot<=OL_REQUESTS;
 if(!valid)return 0;
 valid&=!ol_state.request[slot-1].ticket||slot==old;
 for(unsigned i=0;i<n;i++){unsigned cell=ad_state.cells[i];if(!cell||cell>OL_COMPONENTS)return 0;valid&=!ol_state.component[cell-1].request||ol_state.component[cell-1].request==old;}
 return valid;
}
static int ad_precheck(unsigned n,const uint8_t*notes)
{
 if(!ad_state.active||!io_state.depth)return 1;
 const io_event_t*e=&io_state.stack[io_state.depth-1].e;if(!ad_matches(e)){ad_refuse(AD_BUSY);return 0;}
 if(ad_state.status!=AD_ACCEPT)return 0;
 if(!ad_reserved(n,notes,0)){ad_refuse(AD_STALE);return 0;}return 1;
}
static unsigned ad_old(unsigned ordinary)
{
 if(!ad_state.active||ad_state.status!=AD_ACCEPT)return ordinary;
 unsigned old=ad_state.old_idx;return old&&ol_state.request[old-1].ticket==ad_state.old_ticket?old:ordinary;
}
static void ad_committed(uint64_t ticket)
{
 if(ad_state.active&&ad_state.status==AD_ACCEPT){ad_state.new_ticket=ticket;ad_state.status=AD_COMMITTED;}
}
static int ad_suppress(const io_event_t*e,const vl_result_t*r)
{
 if(!ad_matches(e))return 0;
 ad_state.legacy_started=1;
 if(r){if(r->operation==VL_ON&&e->id.track==ad_state.track){ad_state.started|=r->started;ad_state.retargeted|=r->retargeted;ad_state.flags|=r->flags;}else ad_state.released|=r->released;}
 unsigned refused=ad_state.status!=AD_ACCEPT&&ad_state.status!=AD_COMMITTED;
 if(refused)ad_taint();return refused;
}
static void ad_end(void)
{
 if(!ad_state.active)return;
 if(ad_state.depth>1){ad_state.depth--;return;}
 if(ad_state.status==AD_ACCEPT)ad_refuse(AD_STALE);
 ad_state.active=ad_state.depth=0;
}
static void ad_abort(void)
{ad_state.status=AD_ABORT;ad_state.active=ad_state.depth=0;}
static unsigned ad_key_plan(unsigned key,track_t*t,unsigned note)
{
 uint8_t notes[4];int32_t root;uint16_t mask;unsigned n=chord_make(t,note,notes,&root,&mask);
 ad_begin(t,IO_LOCAL,255,key,note,notes,n,kb_chord[key],kb_chn[key],kb_trk[key]);return ad_state.status;
}
static unsigned ad_key_begin(unsigned key,track_t*t)
{return ad_key_plan(key,t,kb_note[key]);}
static unsigned ad_midi_begin(track_t*t,unsigned channel,unsigned note,unsigned old_id)
{
 uint8_t notes[4],old[4]={(uint8_t)note};int32_t root;uint16_t mask;unsigned n=chord_make(t,note,notes,&root,&mask),old_n=old_id?1:0;
 mchord_t*previous=old_id?mchord_of(channel,note,old_id):0;
 if(previous){old_n=previous->n>4?4:previous->n;for(unsigned i=0;i<old_n;i++)old[i]=previous->note[i];}
 if(n>1||notes[0]!=note){unsigned free=0;for(unsigned i=0;i<MCHORD_N;i++)free|=!mchord[i].id||&mchord[i]==previous;if(!free){n=1;notes[0]=note;}}
 ad_begin(t,IO_MIDI,channel,note,note,notes,n,old,old_n,old_id?old_id-1:(unsigned)(t-trk));return ad_state.status;
}
#if FELUCCA_OWNED_INPUT_TEST
/* Qualification only. No persistent control, no STORM dispatch, no owner-aware
 * acoustic release. C0 excludes concurrent allocator/input mutation here. */
static uint8_t ot_enabled;
static int ot_ready(void)
{
 /* Conservative bounded headroom for the <=4-component OFF/ON packet. No
  * metadata exhaustion or incomplete history may authorize a mutation. */
 if(ad_state.status==AD_ACCEPT){
#if FELUCCA_OWNERSHIP_LIFECYCLE_TEST
  if(!ow_live_allowed())ad_refuse(AD_DRAIN);
#endif
#if FELUCCA_OWNED_RELEASE_TEST
  if(or_enabled&&(!or_scope(&trk[ad_state.track])||(ad_state.old_ticket&&ad_state.old_track!=ad_state.track&&!or_scope(&trk[ad_state.old_track])))){ad_refuse(AD_FAULT);}
#endif
  unsigned bad=io_state.depth||ad_state.depth!=1||io_state.serial>UINT64_MAX-64||io_state.serial<ol_state.last_event||ol_state.revision>UINT64_MAX-4096;
  bad|=ol_state.gap_tracks>>ad_state.track&1u;
  if(ad_state.old_ticket)bad|=ol_state.gap_tracks>>ad_state.old_track&1u;
  for(unsigned t=0;t<NTRK;t++)bad|=vl_tracks[t].fault||vl_tracks[t].serial>UINT64_MAX-64;
  if(bad)ad_refuse(AD_FAULT);
 }
 if(ad_state.status==AD_ACCEPT&&!ad_reserved(ad_state.n,ad_state.notes,1))ad_refuse(AD_STALE);
 if(ad_state.status==AD_ACCEPT)return 1;
 ad_end();return 0;
}
static int ot_midi_begin(track_t*t,unsigned ch,unsigned note,unsigned id)
{ad_midi_begin(t,ch,note,id);if(ad_state.status==AD_ACCEPT&&!!id!=!!ad_state.old_ticket)ad_refuse(AD_FAULT);return ot_ready();}
/* Only our already validated outer transaction may reuse the stage. */
#define AD_KEY_BEGIN(k,t) do{if(!ot_enabled)ad_key_begin(k,t);}while(0)
#define AD_MIDI_BEGIN(t,c,n,id) do{if(!ot_enabled)ad_midi_begin(t,c,n,id);}while(0)
#else
#define AD_KEY_BEGIN(k,t) ad_key_begin(k,t)
#define AD_MIDI_BEGIN(t,c,n,id) ad_midi_begin(t,c,n,id)
#endif
#define AD_END() ad_end()
#else
#define AD_KEY_BEGIN(...) ((void)0)
#define AD_MIDI_BEGIN(...) ((void)0)
#define AD_END() ((void)0)
#endif
