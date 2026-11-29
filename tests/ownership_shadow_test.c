/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#ifndef SHADOW_UI_SOURCE
#define SHADOW_UI_SOURCE "ui_test.c"
#endif
#include SHADOW_UI_SOURCE
_Static_assert(P_COUNT==119&&MS_N==11&&MD_N==30&&NMSLOT==4,"frozen firmware contract");

#ifndef OL_PENDING_TOKEN
#define OL_PENDING_TOKEN(c) ((c)->pending)
#endif
#ifndef OL_RETIRED_TOKEN
#define OL_RETIRED_TOKEN(t,i) ol_state.retired_pending[t][i]
#endif
static unsigned checks;
#define Q(x) do{checks++;if(!(x)){fprintf(stderr,"shadow %u: %s\n",__LINE__,#x);exit(2);}}while(0)
static uint64_t signature=14695981039346656037ull;
static uint64_t hash(uint64_t x,const void*p,size_t n){const uint8_t*b=p;while(n--)x=(x^*b++)*1099511628211ull;return x;}
#if FELUCCA_OWNERSHIP_SHADOW
static unsigned reqs(void){unsigned n=0;for(unsigned i=0;i<OL_REQUESTS;i++)n+=!!ol_state.request[i].ticket;return n;}
static unsigned comps(void){unsigned n=0;for(unsigned i=0;i<OL_COMPONENTS;i++)n+=!!ol_state.component[i].request;return n;}
static unsigned rid(unsigned p,unsigned t,unsigned ch,unsigned key){return ol_find(p,t,ch,key);}
static ol_component_t *component(unsigned id,unsigned ordinal){for(unsigned i=0;i<OL_COMPONENTS;i++)if(ol_state.component[i].request==id&&ol_state.component[i].ordinal==ordinal)return &ol_state.component[i];return 0;}
static void valid(void)
{
 unsigned counts[OL_REQUESTS]={0};
#ifdef OL_INDEXED_COMPONENTS
 unsigned indexed=0,requests=0,refs[NTRK][4]={{0}},owners[OL_GROUPS]={0};uint8_t visited[OL_COMPONENTS]={0};
 for(unsigned i=0;i<OL_REQUESTS;i++){
  unsigned node=ol_state.head[i],n=0;Q(!!ol_state.request[i].ticket==!!(ol_state.request_bits[i/32]>>(i%32)&1));requests+=!!ol_state.request[i].ticket;
  while(node&&n<4){Q(node<=OL_COMPONENTS);ol_component_t*c=&ol_state.component[node-1];Q(!visited[node-1]&&c->request==i+1);visited[node-1]=1;indexed++;node=c->next;n++;}Q(!node);
 }
 for(unsigned i=0;i<OL_COMPONENTS;i++){ol_component_t*c=&ol_state.component[i];Q(!!c->request==!!visited[i]);Q(!!c->request==!!(ol_state.component_bits[i/32]>>(i%32)&1));if(c->request){if(c->group)owners[c->group-1]++;if(c->pending){Q(c->pending<=4);refs[ol_state.request[c->request-1].track][c->pending-1]++;}}}
 Q(indexed==ol_state.used_components&&requests==ol_state.used_requests);
 for(unsigned g=0;g<OL_GROUPS;g++)Q(owners[g]==ol_state.owners[g]);
 for(unsigned t=0;t<NTRK;t++){unsigned sum=0;for(unsigned i=0;i<4;i++){Q(refs[t][i]==ol_state.pending_refs[t][i]);sum+=refs[t][i];}Q(sum==ol_state.pending_count[t]);}
#endif
 for(unsigned i=0;i<OL_COMPONENTS;i++){
  ol_component_t*c=&ol_state.component[i];if(!c->request)continue;Q(c->request<=OL_REQUESTS);
  ol_request_t*r=&ol_state.request[c->request-1];Q(r->ticket&&c->ordinal<r->n);counts[c->request-1]++;
  if(c->group){Q(c->group<=OL_GROUPS);ol_group_t*g=&ol_state.group[c->group-1];Q(g->used&&g->mask&&g->track==r->track&&g->pitch==c->pitch);Q(!(c->flags&(OL_LOST|OL_ARP|OL_FULL)));}
  if(c->pending){unsigned found=0;for(unsigned j=0;j<4;j++)found|=vl_tracks[r->track].pending[j]==OL_PENDING_TOKEN(c);Q(found&&c->flags&OL_PENDING);}
 }
 for(unsigned i=0;i<OL_REQUESTS;i++){ol_request_t*r=&ol_state.request[i];Q(counts[i]==(r->ticket?r->n:0));if(!r->ticket)continue;Q(r->n>=1&&r->n<=4&&r->track<NTRK);for(unsigned j=i+1;j<OL_REQUESTS;j++)Q(!ol_state.request[j].ticket||ol_state.request[j].ticket!=r->ticket);}
 for(unsigned g=0;g<OL_GROUPS;g++)if(ol_state.group[g].used){ol_group_t*x=&ol_state.group[g];Q(x->mask);for(unsigned k=0;k<OL_GROUPS;k++)if(x->mask>>k&1){Q(ol_state.slot_group[k]==g+1);Q(vl_tracks[k/NVOICE].slot[k%NVOICE].bound==VL_BOUND);Q(ol_state.binding[k].generation==vl_tracks[k/NVOICE].slot[k%NVOICE].generation);Q(ol_state.binding[k].revision==vl_tracks[k/NVOICE].slot[k%NVOICE].revision);}}
 for(unsigned k=0;k<OL_GROUPS;k++)if(ol_state.slot_group[k])Q(ol_state.group[ol_state.slot_group[k]-1].mask>>k&1);
}
/* Test-only shadow admission. Never calls an acoustic note-on. */
static uint64_t candidate(unsigned p,unsigned t,unsigned ch,unsigned key,unsigned n,const uint8_t *notes)
{
 io_begin(p,&trk[t],ch,key,IO_ON,key);int admitted=ol_prepare(n,notes);for(unsigned k=0;k<n;k++)io_component(notes[k],IO_SHARED);io_end();
 unsigned id=admitted?rid(p,t,ch,key):0;return id?ol_state.request[id-1].ticket:0;
}
#else
static void valid(void){}
#endif
static void fresh(void)
{
 ui_power_on();MOD_W_CLEAR();memset(midi_ch,0,sizeof midi_ch);memset(midi_notes,0,sizeof midi_notes);memset(midi_owners,0,sizeof midi_owners);memset(mchord,0,sizeof mchord);
 memset(kb_chn,0,sizeof kb_chn);memset(kb_trk,0,sizeof kb_trk);memset(kb_note,0,sizeof kb_note);fm1_in.notes=kb_prev=0;panic_req=0;in_key=0;
 song.sel=0;song.g[G_ROUTE]=1;memset(song.mch,0,sizeof song.mch);
 for(unsigned t=0;t<4;t++){host_preset(&trk[t],ENGI_GRAIN,0);trk[t].p[P_VOICE]=V_POLY;trk[t].p[P_CHRD]=CH_OFF;trk[t].p[P_REL]=0;trk[t].p[P_GTYPE]=t;trk[t].p[P_GRC]=t?50:0;}
#if FELUCCA_VOICE_LIFECYCLE
 memset(vl_tracks,0,sizeof vl_tracks);vl_tx=0;vl_replay_token=0;
#endif
#if FELUCCA_INPUT_OBSERVER || FELUCCA_OWNERSHIP_SHADOW
 memset(&io_state,0,sizeof io_state);
#endif
#if FELUCCA_OWNERSHIP_SHADOW
 memset(&ol_state,0,sizeof ol_state);
#if FELUCCA_STAGED_INPUT
 memset(&ad_state,0,sizeof ad_state);
#endif
#endif
}
static void render(unsigned n)
{
 while(n--){int32_t out[CTL*2];mix_block(out,CTL);signature=hash(signature,out,sizeof out);valid();}
 signature=hash(signature,trk,sizeof trk);signature=hash(signature,&vage,sizeof vage);signature=hash(signature,&mod_seed,sizeof mod_seed);signature=hash(signature,gr_rng,sizeof gr_rng);signature=hash(signature,midi_notes,sizeof midi_notes);signature=hash(signature,kb_chn,sizeof kb_chn);
}
static void key(unsigned k,unsigned note,int down)
{if(down){kb_note[k]=note;kb_trk[k]=song.sel;key_on(k,&trk[song.sel]);}else key_off(k,&trk[kb_trk[k]]);valid();}
#ifndef OWNERSHIP_TEST_MAIN
#define OWNERSHIP_TEST_MAIN main
#endif
int OWNERSHIP_TEST_MAIN(void)
{
 for(unsigned mode=0;mode<4;mode++)for(unsigned priority=0;priority<3;priority++){
  fresh();track_t*t=&trk[0];t->p[P_VOICE]=mode;t->p[P_PRIO]=priority;t->p[P_CHRD]=CH_MAJ7;
  key(0,60,1);render(2);
#if FELUCCA_OWNERSHIP_SHADOW
  unsigned id=rid(IO_LOCAL,0,255,0);Q(id&&ol_state.request[id-1].n==(mode==V_POLY?4:1));Q(reqs()==1);Q(comps()==(mode==V_POLY?4:1));
#endif
  key(1,64,1);midi_note_event(4,60,100);midi_note_event(5,60,100);valid();render(2);
  midi_note_event(4,60,100);midi_control(4,64,127);midi_note_event(4,60,0);valid();
#if FELUCCA_OWNERSHIP_SHADOW
  id=rid(IO_MIDI,0,4,60);Q(id&&ol_state.request[id-1].state&OL_PEDAL);
#endif
  midi_control(4,64,0);midi_note_event(5,60,0);song.sel=2;key(0,0,0);key(1,0,0);render(4);
#if FELUCCA_OWNERSHIP_SHADOW
  Q(!reqs());
#endif
  song.sel=0;t->p[P_MUTE]=1;key(2,72,1);valid();t->p[P_MUTE]=0;key(2,0,0);
  midi_note_event(4,65,100);midi_control(4,123,0);midi_control(4,120,0);render(2);
  /* Live mode transitions retain input identity but do not invent new pitches. */
  key(3,48,1);t->p[P_VOICE]=(mode+1)%4;key(4,72,1);render(2);key(3,0,0);key(4,0,0);
  panic_req=15;render(16);
#if FELUCCA_OWNERSHIP_SHADOW
  Q(!reqs());
#endif
 }
 /* Shared-budget pressure produces a real partial UNISON group. */
 fresh();trk[0].p[P_VOICE]=V_UNISON;
 for(unsigned t=1;t<4;t++)for(unsigned j=0;j<(t==3?2:3);j++){song.sel=t;key(t*3+j,40+t*8+j,1);}song.sel=0;key(12,60,1);
#if FELUCCA_OWNERSHIP_SHADOW
 unsigned partial_owner=rid(IO_LOCAL,0,255,12);Q(partial_owner);ol_component_t *partial=component(partial_owner,0);Q(partial&&partial->group&&(partial->flags&OL_PARTIAL));
#endif
 render(4);
 /* Real pending queue, replacement/cancellation and engine retirement. */
 fresh();key(0,60,1);trk[0].xf_on=1;trk[0].xf=XF_BLOCKS;
 for(unsigned i=0;i<6;i++)midi_note_event(4,70+i,100);valid();Q(trk[0].xp_n==4&&trk[0].xp_note[3]==75);
#if FELUCCA_OWNERSHIP_SHADOW
 Q(component(rid(IO_MIDI,0,4,73),0)->flags&OL_LOST);
#endif
 midi_note_event(4,71,0);valid();render(8);
#if FELUCCA_OWNERSHIP_SHADOW
 for(unsigned i=0;i<OL_COMPONENTS;i++)Q(!ol_state.component[i].pending);
 Q(!ol_state.orphan_replay);
#endif
 midi_control(4,120,0);render(4);
 /* Independent LIVE/SEQ/STORM ownership of an existing actual MIDI voice. */
 fresh();midi_note_event(4,60,100);render(2);
#if FELUCCA_OWNERSHIP_SHADOW
 uint8_t note=60;unsigned live=rid(IO_MIDI,0,4,60);uint64_t a=ol_state.request[live-1].ticket;
 uint64_t b=candidate(IO_SEQ,0,255,60,1,&note),c=candidate(IO_STORM,0,255,60,1,&note);Q(b&&c);valid();
 unsigned gid=component(live,0)->group;Q(gid&&ol_owners(gid)==3);
 ol_decision_t d=ol_cancel(IO_STORM,0);Q(!d.mask&&ol_owners(gid)==2);
 d=ol_release(b);Q(!d.mask&&ol_owners(gid)==1);
 d=ol_release(a);Q(d.mask&&ol_decision_current(d));unsigned remaining=reqs();ol_release(c);Q(reqs()==remaining); /* stale removed ticket */
 uint64_t next=candidate(IO_STORM,0,255,61,1,&note);Q(next>a&&!ol_decision_current(d));ol_release(next);valid();
#endif
 /* Acoustic output is deliberately unchanged by all shadow-only cancellations. */
 render(4);midi_note_event(4,60,0);render(4);
 /* Actual SEQ dispatch and ARP input/output roles. */
 fresh();track_t*t=&trk[0];t->step[0].n=1;t->step[0].note[0]=60;t->step[0].time=ST_NOTE;
 seq_step(t,&t->step[0],0,div_samples(2),0);render(2);seq_release(t);
 t->p[P_AMODE]=1;t->p[P_CHRD]=CH_MAJ;key(0,60,1);arp_tick(t,CTL);render(4);
#if FELUCCA_OWNERSHIP_SHADOW
 unsigned arp=rid(IO_LOCAL,0,255,0);Q(arp&&(ol_state.request[arp-1].state&OL_RARP));
 for(unsigned i=0;i<ol_state.request[arp-1].n;i++)Q(!component(arp,i)->group&&component(arp,i)->flags&OL_ARP);
#endif
 key(0,0,0);arp_off(t);render(4);
 /* Observation cache saturation must NOT cap the reliable ledger at64. */
 fresh();for(unsigned i=0;i<80;i++)midi_note_event(4,i,100);render(2);
#if FELUCCA_OWNERSHIP_SHADOW
 Q(reqs()==80&&!ol_state.capacity&&!ol_state.gap_tracks);
#endif
 midi_control(4,120,0);render(2);
#if FELUCCA_OWNERSHIP_SHADOW
 Q(!reqs());
 /* Component pool atomicity and deterministic recovery (no acoustic calls). */
 fresh();uint8_t chord[4]={60,64,67,71};uint64_t tickets[OL_REQUESTS];
 for(unsigned i=0;i<OL_COMPONENTS/4;i++){tickets[i]=candidate(IO_STORM,i%4,255,i,4,chord);Q(tickets[i]);}
 Q(comps()==OL_COMPONENTS);unsigned before=reqs();uint64_t serial=ol_state.serial;
 Q(!candidate(IO_STORM,0,255,100,4,chord));Q(reqs()==before&&comps()==OL_COMPONENTS&&ol_state.serial==serial&&ol_state.gap_tracks);
 ol_release(tickets[0]);Q(comps()==OL_COMPONENTS-4);Q(candidate(IO_STORM,0,255,100,4,chord));valid();
 fresh();note=60;for(unsigned i=0;i<OL_REQUESTS;i++)Q(candidate(IO_STORM,i%4,255,i,1,&note));
 Q(!candidate(IO_STORM,0,255,127,1,&note)&&reqs()==OL_REQUESTS);ol_cancel(IO_STORM,0);Q(reqs()==72);Q(candidate(IO_STORM,0,255,127,1,&note));valid();
 printf("ledger bytes request=%zu component=%zu group=%zu binding=%zu state=%zu adapter=%zu; capacities=%u/%u/%u\n",sizeof(ol_request_t),sizeof(ol_component_t),sizeof(ol_group_t),sizeof(ol_binding_t),sizeof ol_state,sizeof io_state,OL_REQUESTS,OL_COMPONENTS,OL_GROUPS);
 fprintf(stderr,"shadow qualification: %u checks; final capacity=%u gap_tracks=%u; no acoustic dispatch\n",checks,ol_state.capacity,ol_state.gap_tracks);
#endif
 printf("PCM/state=%016llx\n",(unsigned long long)signature);return 0;
}
