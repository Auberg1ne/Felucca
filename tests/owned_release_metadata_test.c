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
typedef struct {voice_t v[NVOICE];uint8_t mono_note,nmono,mono_stack[8],xp_n,xp_note[4];int16_t p[4];uint8_t engine,eng_req,xf_on;} track_t;
static track_t trk[NTRK];
static uint32_t trk_vmode(const track_t*t){return t->p[1];}
#define FELUCCA_VOICE_LIFECYCLE 1
#define FELUCCA_OWNERSHIP_SHADOW 1
#include "voice_lifecycle.h"
#include "input_observer.h"
#include "ownership_shadow.h"

#define P_AHOLD 2
#define ENGI_GRAIN 0
#define V_POLY 0
#define FELUCCA_OWNED_INPUT_TEST 1
#define FELUCCA_OWNED_RELEASE_TEST 1
static unsigned eng_idx(unsigned i){return i;}
#include "owned_release.h"
static void or_keys_forget(unsigned t){(void)t;}
static unsigned checks;
#define Q(x) do{checks++;if(!(x)){fprintf(stderr,"release unit %u: %s\n",__LINE__,#x);abort();}}while(0)
static uint64_t admit(unsigned producer,unsigned track,unsigned ch,unsigned key,unsigned n,const uint8_t*notes,int start)
{
 io_begin(producer,&trk[track],ch,key,IO_ON,key);int accepted=ol_prepare(n,notes);
 if(accepted)for(unsigned i=0;i<n;i++){
  io_component(notes[i],start?IO_DISPATCH:IO_SHARED);
  if(start){vl_result_t r;vl_begin(&r,&trk[track],VL_ON,notes[i]);voice_t*v=&trk[track].v[i];v->active=v->gate=1;v->note=notes[i];vl_start(&trk[track],v);vl_end(&r,&trk[track]);}
 }
 unsigned idx=accepted?ol_state.context[io_state.depth-1].request:0;uint64_t ticket=idx?ol_state.request[idx-1].ticket:0;io_end();return ticket;
}
static void clear(void){memset(&ol_state,0,sizeof ol_state);memset(&io_state,0,sizeof io_state);memset(vl_tracks,0,sizeof vl_tracks);memset(trk,0,sizeof trk);vl_tx=0;vl_replay_token=0;}
static unsigned used(void){unsigned n=0;for(unsigned i=0;i<OL_REQUESTS;i++)n+=!!ol_state.request[i].ticket;return n;}

int main(void)
{
 for(unsigned round=0;round<1000;round++){
  clear();unsigned ti=round%4;trk[ti].p[1]=round%4;or_enabled=1;uint8_t note=60;
  Q(admit(IO_MIDI,ti,4,60,1,&note,1));Q(admit(IO_SEQ,ti,255,60,1,&note,0));Q(admit(IO_STORM,ti,255,60,1,&note,0));
  io_begin(IO_SEQ,&trk[ti],255,60,IO_OFF,60);io_component(60,IO_DISPATCH);Q(!or_before_off(&trk[ti],60)&&or_status==OR_SHARED);io_end();
  io_begin(IO_MIDI,&trk[ti],4,60,IO_OFF,60);io_component(60,IO_DISPATCH);Q(!or_before_off(&trk[ti],60)&&or_status==OR_SHARED);io_end();
  io_begin(IO_STORM,&trk[ti],255,60,IO_OFF,60);io_component(60,IO_DISPATCH);Q(or_before_off(&trk[ti],60)&&or_status==OR_RELEASE);io_end();Q(!used());
  Q(!or_before_off(&trk[ti],60));
  clear();Q(admit(IO_STORM,ti,255,60,1,&note,1));trk[ti].v[0].active=trk[ti].v[0].gate=0;vl_finish(&trk[ti],&trk[ti].v[0]);vl_reconcile();ol_reconcile();
  io_begin(IO_STORM,&trk[ti],255,60,IO_OFF,60);io_component(60,IO_DISPATCH);Q(!or_before_off(&trk[ti],60));io_end();Q(!used());
  clear();trk[ti].p[P_AHOLD]=1;Q(!or_scope(&trk[ti])&&or_status==OR_UNSUPPORTED);
 }
 printf("strict owned release: %u checks; actual headers, no arithmetic exclusions\n",checks);return 0;
}
