/* SPDX-License-Identifier: GPL-3.0-only */
/* C0-only test commands. Applied only at the existing joined control boundary. */
#if FELUCCA_OWNERSHIP_LIFECYCLE_TEST
_Static_assert(NTRK==4&&V_POLY==0&&V_UNISON==3,"four-track mode snapshot");
enum {OW_OFF,OW_OWNED,OW_DRAIN};
enum {OW_IDLE,OW_PENDING,OW_OK,OW_ALREADY,OW_BUSY,OW_REJECTED,OW_STOPPED,OW_DRAINING,OW_BLOCKED,OW_FAULT,OW_RESET_REQUIRED};
enum {OW_ACTIVATE=1,OW_STOP,OW_DEACTIVATE};
static struct {uint8_t state,storm_open,status,modes,command,mask;} ow_state;
static int ow_packet_idle(void)
{return !io_state.depth&&!ad_state.active&&!ad_state.depth&&!vl_tx&&!vl_replay_token&&!or_destroy_mask;}
static int ow_health(void)
{
 if(ol_state.fault||ol_state.gap_tracks||ol_state.serial==UINT64_MAX||ol_state.revision>UINT64_MAX-4096||io_state.serial>UINT64_MAX-64||io_state.serial<ol_state.last_event)return 0;
 if(ol_state.used_requests>OL_REQUESTS||ol_state.used_components>OL_COMPONENTS)return 0;
 for(unsigned t=0;t<NTRK;t++){
  if(vl_tracks[t].fault||vl_tracks[t].serial>UINT64_MAX-64)return 0;
  for(unsigned k=0;k<NVOICE;k++){
   vl_slot_t*b=&vl_tracks[t].slot[k];voice_t*v=&trk[t].v[k];
   if(v->active&&(!b->bound||!b->generation||!b->revision||b->note!=v->note))return 0;
  }
 }
 return 1;
}
static int ow_configuration(int snapshot)
{
 if(cin_left||cin_flush||chain.armed||chain.running)return 0;
 for(unsigned t=0;t<NTRK;t++){
  track_t*p=&trk[t];unsigned mode=trk_vmode(p);
  if(p->engine!=ENGI_GRAIN||eng_idx(p->eng_req)!=ENGI_GRAIN||p->p[P_AMODE]||p->p[P_AHOLD]||mode>3)return 0;
  if(snapshot&&mode!=((ow_state.modes>>(2*t))&3u))return 0;
  if(mode!=V_POLY&&(p->xf_on||p->xp_n))return 0;
 }return 1;
}
/* Pure evidence inspection. Do not reconcile, clear history, touch FX, or rewind
 * identities here. Counts plus physical/index arrays must independently agree. */
static int ow_quiet(int activation)
{
 if(!ow_packet_idle()||song.playing||transport_req||cin_left||cin_flush||chain.armed||chain.running||fm1_in.notes||kb_prev||kb_layer||in_key||panic_req||midi_in_overflow||mi_r!=mi_w)return 0;
 if(ol_state.used_requests||ol_state.used_components)return 0;
 if(activation&&(!ow_health()||!ow_configuration(0)))return 0;
 for(unsigned t=0;t<NTRK;t++){
  track_t*p=&trk[t];
  if(p->xf_on||p->eng_req!=p->engine||p->xp_n||p->seq_n||p->seq_hold||p->rat_left||p->nd_late||p->nd_early||p->rh_n||p->nheld||p->arp_phys||p->arp_note||cin_n[t]||midi_owners[t])return 0;
  for(unsigned k=0;k<3;k++)if(p->arp_ch[k])return 0;
  if(activation&&(p->nmono||p->mono_note))return 0;
  for(unsigned k=0;k<NVOICE;k++)if(p->v[k].active||(activation&&p->v[k].gate)||vl_tracks[t].slot[k].bound||vl_tracks[t].slot[k].published)return 0;
  if(ol_state.pending_count[t])return 0;
  for(unsigned k=0;k<4;k++)if(vl_tracks[t].pending[k]||vl_tracks[t].replay[k]||ol_state.pending_refs[t][k])return 0;
 }
 for(unsigned k=0;k<27;k++)if(kb_chn[k])return 0;
 for(unsigned k=0;k<MCHORD_N;k++)if(mchord[k].id)return 0;
 for(unsigned ch=0;ch<16;ch++){
  if(midi_ch[ch].pedal||midi_ch[ch].targets)return 0;
  for(unsigned t=0;t<NTRK;t++)if(midi_ch[ch].owned[t])return 0;
  for(unsigned n=0;n<128;n++)if(midi_notes[ch][n])return 0;
 }
 for(unsigned k=0;k<OL_REQUESTS;k++)if(ol_state.request[k].ticket||ol_state.head[k])return 0;
 for(unsigned k=0;k<OL_COMPONENTS;k++)if(ol_state.component[k].request)return 0;
 for(unsigned k=0;k<OL_GROUPS;k++)if(ol_state.group[k].used||ol_state.group[k].mask||ol_state.slot_group[k]||ol_state.owners[k])return 0;
 for(unsigned k=0;k<OL_REQUESTS/32;k++)if(ol_state.request_bits[k])return 0;
 for(unsigned k=0;k<OL_COMPONENTS/32;k++)if(ol_state.component_bits[k])return 0;
 return 1;
}
static int ow_live_allowed(void)
{return !SM_BLOCKED()&&ow_state.state!=OW_DRAIN&&ow_state.command!=OW_DEACTIVATE;}
static int ow_prepare_allowed(unsigned producer,unsigned ti)
{
 if(producer==IO_STORM)return ti<NTRK&&ow_state.state==OW_OWNED&&(ow_state.storm_open>>ti&1);
 if(!ow_live_allowed())return 0;
 if(ow_state.state==OW_OFF)return 1; /* observe ordinary legacy input, never adopt it */
 return producer==IO_LOCAL||producer==IO_MIDI||producer==IO_SEQ;
}
static int ow_replay_allowed(unsigned ti,uint64_t token)
{
 if(SM_BLOCKED())return 0;
 for(unsigned i=0;i<OL_COMPONENTS;i++){
  ol_component_t*c=&ol_state.component[i];
  if(or_eligible(c)&&ol_state.request[c->request-1].track==ti&&ol_pending_token(c)==token){
   unsigned p=ol_state.request[c->request-1].producer;
   if(p==IO_LOCAL||p==IO_MIDI||p==IO_SEQ||(p==IO_STORM&&(ow_state.storm_open>>ti&1)))return 1;
  }
 }return 0;
}
/* A one-command bounded queue; conflicting requests fail explicitly, never
 * overwrite required work. An accepted stop/deactivate fences STORM immediately. */
static unsigned ow_request(unsigned command,unsigned mask)
{
 if(SM_BLOCKED()&&command==OW_ACTIVATE)return ow_state.status=OW_REJECTED;
 if(command<OW_ACTIVATE||command>OW_DEACTIVATE||(mask&~15u)||(command!=OW_STOP&&mask))return ow_state.status=OW_REJECTED;
 if(ow_state.command){
  if(ow_state.command==command&&ow_state.mask==mask)return ow_state.status=OW_PENDING;
  return ow_state.status=OW_BUSY;
 }
 if(command==OW_ACTIVATE){
  if(ow_state.state==OW_DRAIN)return ow_state.status=OW_BUSY;
  if(ow_state.state==OW_OWNED)return ow_state.status=OW_ALREADY;
 }else if(ow_state.state==OW_OFF)return ow_state.status=OW_ALREADY;
 ow_state.command=command;ow_state.mask=mask;
 if(command==OW_STOP)ow_state.storm_open&=~mask;
 if(command==OW_DEACTIVATE)ow_state.storm_open=0;
 return ow_state.status=OW_PENDING;
}
static unsigned ow_activate(void){return ow_request(OW_ACTIVATE,0);}
static unsigned ow_storm_stop(unsigned tracks){return ow_request(OW_STOP,tracks);}
static unsigned ow_deactivate(void){return ow_request(OW_DEACTIVATE,0);}
static int ow_cancel(unsigned mask)
{
 for(unsigned t=0;t<NTRK;t++)if(mask>>t&1)or_cancel_storm(t);
 for(unsigned i=0;i<OL_REQUESTS;i++)if(ol_state.request[i].ticket&&ol_state.request[i].producer==IO_STORM&&(mask>>ol_state.request[i].track&1))return 0;
 return 1;
}
static void ow_poll(void)
{
 if(ow_state.state==OW_OFF&&!ow_state.command)return;
 if(!ow_packet_idle())return; /* no wait; preserve the queued command */
 unsigned command=ow_state.command,mask=ow_state.mask;ow_state.command=ow_state.mask=0;
 if(command==OW_ACTIVATE){
  if(ow_state.state!=OW_OFF||or_enabled||ot_enabled||!ow_quiet(1))ow_state.status=OW_REJECTED;
  else{
   ow_state.modes=0;for(unsigned t=0;t<NTRK;t++)ow_state.modes|=trk_vmode(&trk[t])<<(2*t);
   ow_state.state=OW_OWNED;ow_state.storm_open=15;ot_enabled=or_enabled=1;ow_state.status=OW_OK;
  }
 }else if(command==OW_STOP){
  ow_state.status=ow_cancel(mask)?OW_STOPPED:OW_BLOCKED;
 }else if(command==OW_DEACTIVATE){
  ow_state.state=OW_DRAIN;ow_state.storm_open=0;
  ow_state.status=ow_cancel(15)?OW_DRAINING:OW_BLOCKED;
 }
 if(ow_state.state==OW_OWNED&&(!ow_health()||!ow_configuration(1))){
  ow_state.state=OW_DRAIN;ow_state.storm_open=0;ow_cancel(15);ow_state.status=OW_FAULT;
 }
 if(ow_state.state==OW_DRAIN&&ow_quiet(0)){
  /* No logical/input/queued/acoustic owner exists. Retire only orphan mono
   * candidate metadata (e.g. a naturally completed/stolen last voice). */
  for(unsigned t=0;t<NTRK;t++){
   trk[t].nmono=trk[t].mono_note=0;
   for(unsigned k=0;k<NVOICE;k++)trk[t].v[k].gate=0; /* all voices proven inactive/unbound */
  }
  or_enabled=ot_enabled=0;ow_state.state=OW_OFF;ow_state.storm_open=0;
  ow_state.status=ow_health()?OW_OK:OW_RESET_REQUIRED;
 }
}
#endif
