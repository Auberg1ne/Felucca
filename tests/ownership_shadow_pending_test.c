/* SPDX-License-Identifier: GPL-3.0-only */
#define OWNERSHIP_TEST_MAIN ownership_other_scenarios
#include "ownership_shadow_test.c"
#undef OWNERSHIP_TEST_MAIN
static void queued_setup(void){fresh();trk[0].xf_on=1;trk[0].xf=XF_BLOCKS;}
int main(void)
{
 queued_setup();midi_note_event(4,60,100);
#if FELUCCA_OWNERSHIP_SHADOW
 uint8_t note=60;unsigned live=rid(IO_MIDI,0,4,60);Q(live&&component(live,0)->pending);
 uint64_t a=ol_state.request[live-1].ticket,b=candidate(IO_SEQ,0,255,60,1,&note),c=candidate(IO_STORM,0,255,60,1,&note);Q(b&&c);
 ol_release(c);Q(!ol_state.retired_pending[0][0]);ol_release(a);Q(!ol_state.retired_pending[0][0]);ol_release(b);Q(ol_state.retired_pending[0][0]&&!reqs());
#endif
 render(8);
#if FELUCCA_OWNERSHIP_SHADOW
 Q(!ol_state.gap_tracks&&!ol_state.orphan_replay&&!ol_state.retired_pending[0][0]);Q(ol_state.decision.mask&&ol_decision_current(ol_state.decision));
#endif
 midi_control(4,120,0);render(2);
 queued_setup();midi_note_event(4,60,100);trk[0].p[P_MUTE]=1;render(8);
#if FELUCCA_OWNERSHIP_SHADOW
 unsigned id=rid(IO_MIDI,0,4,60);Q(id);ol_component_t*p=component(id,0);Q(!p->pending&&!p->group&&(p->flags&OL_REFUSED));Q(!ol_state.gap_tracks&&!ol_state.orphan_replay);
#endif
 trk[0].p[P_MUTE]=0;midi_note_event(4,60,0);render(2);
 queued_setup();for(unsigned i=0;i<4;i++)midi_note_event(4,60+i,100);
#if FELUCCA_OWNERSHIP_SHADOW
 ol_cancel(IO_MIDI,0);unsigned retired=0;for(unsigned k=0;k<4;k++)retired+=!!ol_state.retired_pending[0][k];Q(retired==4&&!reqs());
#endif
 render(8);
#if FELUCCA_OWNERSHIP_SHADOW
 Q(!ol_state.orphan_replay&&!ol_state.gap_tracks);for(unsigned k=0;k<4;k++)Q(!ol_state.retired_pending[0][k]);Q(ol_state.decision.mask);
#endif
 midi_control(4,120,0);render(2);
#if FELUCCA_OWNERSHIP_SHADOW
 fprintf(stderr,"pending shadow: %u checks; last-owner cancellation, shared pending, four replay tokens and replay refusal passed\n",checks);
#endif
 printf("PCM/state=%016llx\n",(unsigned long long)signature);return 0;
}
