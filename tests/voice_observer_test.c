/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#ifndef OBSERVER_UI_SOURCE
#define OBSERVER_UI_SOURCE "ui_test.c"
#endif
#include OBSERVER_UI_SOURCE
static unsigned checks,records;
#if FELUCCA_VOICE_OBSERVER
static unsigned seen[VO_INVALIDATE+1];
#endif
static uint64_t trace=14695981039346656037ull,state=14695981039346656037ull;
#define Q(x) do{checks++;if(!(x)){fprintf(stderr,"observer %u: %s\n",__LINE__,#x);exit(2);}}while(0)
static uint64_t hash(uint64_t h,const void*p,size_t n){const uint8_t*b=p;while(n--)h=(h^*b++)*1099511628211ull;return h;}
static uint32_t ages[NTRK][NVOICE];static uint8_t was_active[NTRK][NVOICE];
static void before(void){for(unsigned t=0;t<NTRK;t++)for(unsigned s=0;s<NVOICE;s++){ages[t][s]=trk[t].v[s].age;was_active[t][s]=trk[t].v[s].active;}}
static void after(int rendered){
#if FELUCCA_VOICE_OBSERVER
 unsigned starts[NTRK]={0},ends[NTRK]={0};
 for(unsigned t=0;t<NTRK;t++){vo_track_t*x=&vo_tracks[t];Q(!x->fault&&!x->dropped);while(x->read!=x->written){vo_receipt_t*r=&x->receipt[x->read++%VO_CAP];Q(r->kind<=VO_INVALIDATE);records++;seen[r->kind]++;trace=hash(trace,r,sizeof *r);if(r->kind==VO_START||r->kind==VO_REUSE)starts[t]|=1u<<r->slot;if(r->kind==VO_COMPLETE||r->kind==VO_INVALIDATE)ends[t]|=1u<<r->slot;}}
 for(unsigned t=0;t<NTRK;t++)for(unsigned s=0;s<NVOICE;s++){Q(!!(starts[t]&(1u<<s))==(trk[t].v[s].age!=ages[t][s]));if(rendered&&trk[t].v[s].age==ages[t][s])Q(!!(ends[t]&(1u<<s))==(was_active[t][s]&&!trk[t].v[s].active));}
#endif
 state=hash(state,trk,sizeof trk);state=hash(state,&vage,sizeof vage);state=hash(state,&mod_seed,sizeof mod_seed);state=hash(state,gr_rng,sizeof gr_rng);
}
static void on(unsigned t,unsigned p){before();trk_note_on(&trk[t],p,100);after(0);}
static void observer_blocks(unsigned n){while(n--){int32_t o[CTL*2];before();mix_block(o,CTL);state=hash(state,o,sizeof o);after(1);}}
int main(int argc,char**argv){
#if FELUCCA_VOICE_OBSERVER
 if(argc>1){ui_power_on();memset(vo_tracks,0,sizeof vo_tracks);
  for(unsigned t=0;t<NTRK;t++)for(unsigned k=0;k<NVOICE;k++){
   voice_t*v=&trk[t].v[k];v->note=60;v->active=1;vo_start(&trk[t],v,0);uint64_t old=vo_tracks[t].generation[k];v->active=0;vo_finish(&trk[t],v);v->active=1;v->note=72;vo_start(&trk[t],v,1);vo_reconcile();Q(vo_tracks[t].generation[k]==old+1&&vo_tracks[t].bound[k]);vo_track_t*x=&vo_tracks[t];int stale=0;while(x->read!=x->written){vo_receipt_t*z=&x->receipt[x->read++%VO_CAP];if(z->kind==VO_STALE){Q(z->generation==old&&z->note==60);stale++;}}Q(stale==1&&!x->fault&&!x->dropped);
  }
  vo_track_t*x=&vo_tracks[0];for(unsigned i=0;i<VO_CAP+3;i++)vo_emit(&trk[0],VO_REQUEST,255,60,0);Q(x->dropped==3);x->generation[0]=UINT64_MAX;vo_start(&trk[0],&trk[0].v[0],0);Q(x->generation[0]==UINT64_MAX&&x->fault);x->sequence=UINT32_MAX;vo_emit(&trk[0],VO_REQUEST,255,60,0);Q(x->sequence==UINT32_MAX);printf("strict observer metadata: %u checks passed\n",checks);return 0;}
#endif

 for(unsigned mode=0;mode<4;mode++){
 ui_power_on();MOD_W_CLEAR();
#if FELUCCA_VOICE_OBSERVER
 memset(vo_tracks,0,sizeof vo_tracks);
#endif
 for(unsigned t=0;t<NTRK;t++){host_preset(&trk[t],ENGI_GRAIN,0);trk[t].p[P_VOICE]=mode;trk[t].p[P_REL]=0;trk[t].p[P_GRC]=0;trk[t].p[P_GCUT]=0;trk[t].p[P_ATK]=0;trk[t].p[P_DEC]=0;trk[t].p[P_SUS]=127;}
 on(0,60);observer_blocks(8);on(0,60);on(0,67);observer_blocks(8);
 before();trk_note_off(&trk[0],67);after(0);observer_blocks(8);
 before();trk[0].p[P_MUTE]=1;trk_note_on(&trk[0],72,100);trk[0].p[P_MUTE]=0;after(0);
 for(unsigned t=1;t<4;t++){on(t,48+t);on(t,60+t);}on(3,79);observer_blocks(8);
 before();trk_all_off(&trk[0]);after(0);observer_blocks(64);
 before();panic_req=15;after(0);observer_blocks(64);
 }
/* Observe the unchanged legacy pending dedup/cancel/replay policy. */
 ui_power_on();
#if FELUCCA_VOICE_OBSERVER
 memset(vo_tracks,0,sizeof vo_tracks);
#endif
 host_preset(&trk[0],ENGI_GRAIN,0);on(0,60);observer_blocks(8);
 before();trk[0].xf_on=1;trk[0].xf=XF_BLOCKS;trk_note_on(&trk[0],72,100);after(0);
 before();trk_note_off(&trk[0],72);after(0);
 before();trk_note_on(&trk[0],74,100);after(0);observer_blocks(8);
 uint64_t legacy_state=state;
#if FELUCCA_VOICE_OBSERVER
 Q(seen[VO_REQUEST]&&seen[VO_REFUSED]&&seen[VO_PENDING]&&seen[VO_CANCEL_PENDING]&&seen[VO_START]&&seen[VO_REUSE]&&seen[VO_STEAL]&&seen[VO_ALL_OFF]&&seen[VO_ENGINE_RESET]&&seen[VO_PANIC]&&seen[VO_COMPLETE]);
 /* Generation-tagged late completion cannot name a replacement binding. */
 ui_power_on();memset(vo_tracks,0,sizeof vo_tracks);host_preset(&trk[0],ENGI_GRAIN,0);on(0,60);voice_t*v=&trk[0].v[trk[0].m_vi];unsigned k=(unsigned)(v-trk[0].v);uint64_t old=vo_tracks[0].generation[k];v->active=0;vo_finish(&trk[0],v);v->active=1;vo_start(&trk[0],v,1);vo_reconcile();Q(vo_tracks[0].generation[k]==old+1);int stale=0;vo_track_t*x=&vo_tracks[0];while(x->read!=x->written){vo_receipt_t*r=&x->receipt[x->read++%VO_CAP];if(r->kind==VO_STALE){Q(r->generation==old);stale++;}}Q(stale==1&&v->active);
 for(unsigned i=0;i<VO_CAP+3;i++)vo_emit(&trk[0],VO_REQUEST,255,60,0);Q(x->written-x->read==VO_CAP&&x->dropped==3);
 fprintf(stderr,"observer conformance: %u checks; %u records; trace=%016llx state_bytes=%zu receipt=%zu\n",checks,records,(unsigned long long)trace,sizeof vo_tracks,sizeof(vo_receipt_t));
#endif
 printf("state=%016llx\n",(unsigned long long)legacy_state);return 0;}
