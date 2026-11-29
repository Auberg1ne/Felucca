/* SPDX-License-Identifier: GPL-3.0-only */
/* Actual mirror implementation with minimal acoustic structs: full UBSan,
 * independent of inherited signed arithmetic in the legacy audio/UI corpus. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define NTRK 4
#define NVOICE 8
typedef struct {uint8_t active,gate,note;} voice_t;
typedef struct {voice_t v[NVOICE];uint8_t mono_note,nmono,mono_stack[8],xp_n,xp_note[4];} track_t;
static track_t trk[NTRK];
#define FELUCCA_VOICE_LIFECYCLE 1
#include "voice_lifecycle.h"
static unsigned checks;
#define Q(x) do{checks++;if(!(x))abort();}while(0)
int main(void)
{
 for(unsigned round=0;round<1000;round++)for(unsigned ti=0;ti<NTRK;ti++)for(unsigned k=0;k<NVOICE;k++){
  track_t*t=&trk[ti];voice_t*v=&t->v[k];vl_slot_t*b=&vl_tracks[ti].slot[k];vl_result_t r;
  vl_begin(&r,t,VL_ON,60);uint64_t old=b->generation;
  v->active=v->gate=1;v->note=60;vl_start(t,v);vl_end(&r,t);Q(b->generation>old&&r.started==(1u<<(ti*NVOICE+k)));
  uint64_t g=b->generation;vl_begin(&r,t,VL_ON,72);vl_retarget(t,v,72);v->note=72;vl_end(&r,t);Q(b->generation==g&&b->revision>g&&r.retargeted);
  vl_kill(v);Q(b->bound&VL_STOLEN);
  v->active=v->gate=0;vl_finish(t,v);vl_finish(t,v);Q(b->published&&b->completed==g);
  vl_reconcile();uint32_t n=vl_tracks[ti].completions;Q(!b->bound&&!b->published);vl_reconcile();Q(vl_tracks[ti].completions==n);
  v->active=v->gate=1;vl_start(t,v);uint64_t replacement=b->generation;
  b->completed=g;b->published=1;vl_reconcile();Q(b->bound&&b->generation==replacement);
  vl_invalidate(t,v);Q(!b->bound&&b->revision>replacement);v->active=v->gate=0;
  vl_begin(&r,t,VL_ON,60);vl_pending(t,0);t->xp_n=1;t->xp_note[0]=60;vl_end(&r,t);Q(r.pending_new&&r.flags&VL_QUEUED);
  vl_begin(&r,t,VL_OFF,60);t->xp_n=0;vl_end(&r,t);Q(!vl_tracks[ti].pending[0]);
 }
 for(unsigned ti=0;ti<NTRK;ti++){
  vl_tracks[ti].serial=UINT64_MAX;voice_t*v=&trk[ti].v[0];v->active=1;vl_start(&trk[ti],v);Q(vl_tracks[ti].fault&&!vl_tracks[ti].slot[0].bound&&v->active);
 }
 printf("strict mirror implementation: %u checks; 32000 slot lifecycles; no audio arithmetic exclusions\n",checks);return 0;
}
