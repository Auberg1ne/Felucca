/* SPDX-License-Identifier: GPL-3.0-only */
/* Included only in the disposable baseline source copy made by the G1 runner.
 * Each observer calls the original voice function exactly once. No note model
 * replaces the firmware. These large host trace buffers are not target state. */
#ifndef GRAINSTORM_G1_TRACE_H
#define GRAINSTORM_G1_TRACE_H
#define G1_TRACE_MAX 32768u
typedef struct {uint64_t at;uint32_t serial;uint8_t track,note,on,step;} g1_event_t;
static g1_event_t g1_trace[G1_TRACE_MAX];
static uint32_t g1_trace_n,g1_overflow,g1_on_count[4];
static uint64_t g1_now;
static void g1_observe(track_t*t,uint32_t note,uint32_t on)
{
    if(g1_trace_n==G1_TRACE_MAX){g1_overflow++;return;}
    if(on)g1_on_count[(unsigned)(t-trk)]++;
    g1_trace[g1_trace_n]=(g1_event_t){g1_now,g1_trace_n,(uint8_t)(t-trk),(uint8_t)note,(uint8_t)on,(uint8_t)t->seq_idx};
    g1_trace_n++;
}
static void g1_note_on(track_t*t,uint32_t note,uint32_t vel){g1_observe(t,note,1);trk_note_on(t,note,vel);}
static void g1_note_off(track_t*t,uint32_t note){g1_observe(t,note,0);trk_note_off(t,note);}
#endif
