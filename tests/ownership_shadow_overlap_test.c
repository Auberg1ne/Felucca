/* SPDX-License-Identifier: GPL-3.0-only */
/* Freeze the known legacy cross-owner acoustic release while verifying the
 * shadow refuses to release an independently held logical owner. */
#define OWNERSHIP_TEST_MAIN ownership_other_scenarios
#include "ownership_shadow_test.c"
#undef OWNERSHIP_TEST_MAIN
int main(void)
{
 fresh();track_t*t=&trk[0];midi_note_event(4,60,100);
 t->step[0].n=1;t->step[0].note[0]=60;t->step[0].time=ST_NOTE;
 seq_step(t,&t->step[0],0,div_samples(2),0);render(2);
#if FELUCCA_OWNERSHIP_SHADOW
 unsigned live=rid(IO_MIDI,0,4,60),seq=rid(IO_SEQ,0,255,60);Q(live&&seq);
 unsigned gid=component(live,0)->group;Q(gid&&ol_owners(gid)==2);
#endif
 seq_release(t);valid();
 unsigned gates=0;for(unsigned k=0;k<NVOICE;k++)gates+=!!t->v[k].gate;
 Q(gates==0&&midi_notes[4][60]); /* preserved legacy counterexample, not a fix */
#if FELUCCA_OWNERSHIP_SHADOW
 Q(rid(IO_MIDI,0,4,60)&&!rid(IO_SEQ,0,255,60));Q(ol_owners(gid)==1&&ol_state.group[gid-1].released);Q(!ol_state.decision.mask);
 uint64_t storm;uint8_t note=60;storm=candidate(IO_STORM,0,255,60,1,&note);Q(storm);Q(!ol_cancel(IO_STORM,0).mask&&rid(IO_MIDI,0,4,60));
#endif
 render(64);midi_note_event(4,60,0);render(2);
#if FELUCCA_OWNERSHIP_SHADOW
 Q(!reqs());fprintf(stderr,"shadow overlap: %u checks; legacy acoustic counterexample retained, logical LIVE preserved\n",checks);
#endif
 /* Routing changes while a MIDI key is held retain its original track. */
 fresh();song.sel=0;midi_note_event(4,65,100);song.sel=2;
#if FELUCCA_OWNERSHIP_SHADOW
 Q(rid(IO_MIDI,0,4,65)&&!rid(IO_MIDI,2,4,65));
#endif
 midi_control(4,64,127);midi_note_event(4,65,0);render(2);midi_control(4,64,0);
#if FELUCCA_OWNERSHIP_SHADOW
 Q(!rid(IO_MIDI,0,4,65));
#endif
 midi_note_event(4,65,100);
#if FELUCCA_OWNERSHIP_SHADOW
 Q(rid(IO_MIDI,2,4,65)&&!rid(IO_MIDI,0,4,65));
#endif
 midi_note_event(4,65,0);render(4);
 printf("PCM/state=%016llx\n",(unsigned long long)signature);return 0;
}
