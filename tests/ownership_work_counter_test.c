/* SPDX-License-Identifier: GPL-3.0-only */
/* Reuse strict actual-header lifecycle/capacity qualification in every profile. */
#define main ownership_work_metadata_main
#include "ownership_shadow_metadata_test.c"
#undef main

int main(void)
{
    if (ownership_work_metadata_main()) return 1;
    unsigned char before[sizeof ol_state], after[sizeof ol_state];
    ol_state.loops = 0;
    memcpy(before, &ol_state, sizeof before);
    ol_loop();
#if FELUCCA_INPUT_OBSERVER || FELUCCA_VOICE_OBSERVER
    Q(ol_state.loops == 1);
#else
    Q(ol_state.loops == 0);
#endif
    ol_state.loops = 0;
    memcpy(after, &ol_state, sizeof after);
    Q(!memcmp(before, after, sizeof before));
    ol_state.loops = UINT32_MAX - 1;
    ol_loop(); ol_loop();
#if FELUCCA_INPUT_OBSERVER || FELUCCA_VOICE_OBSERVER
    Q(ol_state.loops == UINT32_MAX);
#else
    Q(ol_state.loops == UINT32_MAX - 1);
#endif
    puts("work counter: only diagnostic accounting changes; saturation preserved");
    return 0;
}
