/* SPDX-License-Identifier: GPL-3.0-only */
#define OWNERSHIP_TEST_MAIN staged_other_scenarios
#include "ownership_shadow_test.c"
#undef OWNERSHIP_TEST_MAIN
static void fill_components(void)
{
 uint8_t chord[4]={60,64,67,71},three[3]={60,64,67};
 for(unsigned i=0;i<71;i++)Q(candidate(IO_STORM,i%4,255,i,4,chord));
 Q(candidate(IO_STORM,0,255,100,3,three));Q(comps()==OL_COMPONENTS);
}
#if FELUCCA_STAGED_INPUT
static void pure_cases(void)
{
 fresh();uint8_t note=60;uint64_t old=candidate(IO_LOCAL,0,255,0,1,&note);Q(old);
 kb_note[0]=64;kb_chord[0][0]=60;kb_chn[0]=1;trk[0].p[P_CHRD]=CH_MAJ7;
 uint8_t before[4];memcpy(before,kb_chord[0],4);unsigned used=ol_state.used_components;
 ad_key_begin(0,&trk[0]);Q(ad_state.status==AD_ACCEPT&&ad_state.n==4&&ad_state.old_ticket==old);Q(ad_state.old_n==1&&ad_state.old_notes[0]==60);Q(!memcmp(before,kb_chord[0],4)&&kb_chn[0]==1&&ol_state.used_components==used);ad_abort();Q(!ad_state.active&&rid(IO_LOCAL,0,255,0));
 fill_components();uint64_t revision=ol_state.revision;ad_key_begin(0,&trk[0]);Q(ol_state.revision==revision&&!ol_state.gap_tracks);Q(ad_state.status==AD_CAPACITY&&ad_state.old_ticket==old);Q(!memcmp(before,kb_chord[0],4)&&ol_state.request[rid(IO_LOCAL,0,255,0)-1].ticket==old);ad_end();Q(!ad_state.active);
 ol_cancel(IO_STORM,0);ad_key_begin(0,&trk[0]);Q(ad_state.status==AD_ACCEPT);ad_abort();
 fresh();old=candidate(IO_LOCAL,0,255,0,1,&note);kb_note[0]=kb_chord[0][0]=60;kb_chn[0]=1;ad_key_begin(0,&trk[0]);Q(ad_state.status==AD_ACCEPT);ol_state.serial++;
 io_begin(IO_LOCAL,&trk[0],255,0,IO_ON,60);Q(!ol_prepare(1,&note));io_end();Q(ad_state.status==AD_STALE&&ol_state.request[rid(IO_LOCAL,0,255,0)-1].ticket==old);Q(!ol_state.context[0].transaction);ad_end();
 ad_key_begin(0,&trk[0]);ad_key_begin(0,&trk[0]);Q(ad_state.status==AD_BUSY&&ad_state.depth==2);ad_end();ad_end();Q(!ad_state.active);
 ol_state.serial=UINT64_MAX;ad_key_begin(0,&trk[0]);Q(ad_state.status==AD_FAULT);ad_end();ol_release(old);Q(!rid(IO_LOCAL,0,255,0));
 printf("pure staged admission: %u strict checks; no DSP arithmetic exclusions\n",checks);
}
#endif
int main(int argc,char**argv)
{
#if FELUCCA_STAGED_INPUT
 if(argc>1){pure_cases();return 0;}
#else
 (void)argc;(void)argv;
#endif
 /* Failed repeated MIDI preflight preserves old LOGICAL owner and original
  * expansion while legacy playback still performs its original replacement. */
 fresh();midi_note_event(4,60,100);
#if FELUCCA_STAGED_INPUT
 unsigned id=rid(IO_MIDI,0,4,60);uint64_t old=ol_state.request[id-1].ticket;
#endif
 fill_components();trk[0].p[P_CHRD]=CH_MAJ7;midi_note_event(4,60,100);render(4);
#if FELUCCA_STAGED_INPUT
 Q(ad_state.status==AD_CAPACITY&&!ad_state.active&&ad_state.old_ticket==old);Q(ad_state.old_n==1&&ad_state.old_notes[0]==60);Q(rid(IO_MIDI,0,4,60)==id&&ol_state.request[id-1].ticket==old&&ol_state.request[id-1].n==1);Q(ol_state.gap_tracks&1);
#endif
 midi_control(4,120,0);render(2);
 /* Keyboard old chord captured before chord_build overwrites kb_chord. */
 fresh();key(0,60,1);fill_components();trk[0].p[P_CHRD]=CH_MAJ7;key(0,64,1);render(4);
#if FELUCCA_STAGED_INPUT
 Q(ad_state.status==AD_CAPACITY&&ad_state.old_notes[0]==60&&ad_state.old_n==1&&ad_state.notes[0]==64);Q(kb_chn[0]==4&&kb_chord[0][0]==64);Q(ol_state.request[rid(IO_LOCAL,0,255,0)-1].root==60);
#endif
 key(0,0,0);render(2);
 /* Accepted repeated press follows its original track/channel before admitting
  * on the newly selected track; another channel remains logically independent. */
 fresh();midi_note_event(4,60,100);midi_note_event(5,60,100);song.sel=2;midi_note_event(4,60,100);render(2);
#if FELUCCA_STAGED_INPUT
 Q(ad_state.status==AD_COMMITTED&&ad_state.old_track==0&&ad_state.track==2&&ad_state.new_ticket>ad_state.old_ticket);Q(rid(IO_MIDI,0,5,60)&&rid(IO_MIDI,2,4,60)&&!rid(IO_MIDI,0,4,60));
#endif
 midi_note_event(4,60,0);midi_note_event(5,60,0);render(2);
 /* Chord storage full: old chord's own slot is reclaimable on repeat; an old
  * unchorded input has no slot, so its repeated expansion still falls back. */
 fresh();trk[0].p[P_CHRD]=CH_MAJ7;for(unsigned i=24;i<48;i++)midi_note_event(4,i,100);midi_note_event(4,24,100);render(2);
#if FELUCCA_STAGED_INPUT
 Q(ad_state.status==AD_COMMITTED&&ad_state.n==4&&ad_state.old_n==4);
#endif
 midi_control(4,120,0);render(2);
 fresh();midi_note_event(5,70,100);trk[0].p[P_CHRD]=CH_MAJ7;for(unsigned i=24;i<48;i++)midi_note_event(4,i,100);midi_note_event(5,70,100);render(2);
#if FELUCCA_STAGED_INPUT
 Q(ad_state.status==AD_COMMITTED&&ad_state.n==1&&ad_state.notes[0]==70);
#endif
 midi_control(4,120,0);render(2);
#if FELUCCA_STAGED_INPUT
 fprintf(stderr,"staged actual paths: %u checks; stage=%zu bytes, refused preflight preserved prior logical ownership; legacy actions unchanged\n",checks,sizeof ad_state);
#endif
 printf("PCM/state=%016llx\n",(unsigned long long)signature);return 0;
}
