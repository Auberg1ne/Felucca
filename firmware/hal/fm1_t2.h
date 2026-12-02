/* SPDX-License-Identifier: GPL-3.0-only */
/* Test-only bounded measurement primitives. No device I/O, allocation or logging. */
#pragma once
#include <stdint.h>
#include <stddef.h>
#ifndef FELUCCA_TARGET_T2
#define FELUCCA_TARGET_T2 0
#endif
#if FELUCCA_TARGET_T2 || defined(FELUCCA_T2_HELPER_TEST)
#define T2_INLINE static inline __attribute__((always_inline))
#define T2_MARK UINT32_C(0x54324D4B)
enum { T2_UNQUALIFIED, T2_PASS, T2_FAIL, T2_INCONCLUSIVE };
typedef struct {
    uint32_t cursor, used, complete, invalid;
} t2_stack_t;
typedef struct {
    uint32_t samples, inclusive_max, inclusive_last, bound_max;
    uint32_t measured_overruns, pass, inconclusive, unqualified;
    uint32_t calibration_valid, omitted_ticks, deadline_ticks;
    uint32_t jobs, completions, refused, waits, polls, wait_max;
    uint32_t timeout, bad_job, fallback, job_max, job_overruns;
    uint32_t nested_samples, nested_max, shed_observations;
    uint32_t lateness_available, receipt_valid, receipt_errors;
} t2_stats_t;
T2_INLINE uint32_t t2_add(uint32_t a, uint32_t b)
{ return b > UINT32_MAX-a ? UINT32_MAX : a+b; }
T2_INLINE void t2_inc(volatile uint32_t *p) { *p=t2_add(*p,1); }
/* Unsigned subtraction tolerates one wrap, provided interval < 2^32 ticks.
 * No claim to detect an entire missing wrap (178.957 seconds at 24 MHz). */
T2_INLINE uint32_t t2_elapsed(uint32_t begin, uint32_t end) { return end-begin; }
T2_INLINE uint32_t t2_classify(uint32_t measured, uint32_t deadline,
                             uint32_t valid, uint32_t omitted)
{
    if (!deadline) return T2_UNQUALIFIED;
    if (measured >= deadline) return T2_FAIL;
    if (valid != 1) return T2_UNQUALIFIED;
    return t2_add(measured,omitted) < deadline ? T2_PASS : T2_INCONCLUSIVE;
}
T2_INLINE void t2_irq(volatile t2_stats_t *s, uint32_t elapsed, uint32_t nested)
{
    uint32_t c=t2_classify(elapsed,s->deadline_ticks,s->calibration_valid,s->omitted_ticks);
    s->inclusive_last=elapsed;
    if(elapsed>s->inclusive_max) s->inclusive_max=elapsed;
    t2_inc(&s->samples);
    if(nested) t2_inc(&s->nested_samples);
    if(nested>s->nested_max) s->nested_max=nested;
    if(s->calibration_valid==1) {
        uint32_t b=t2_add(elapsed,s->omitted_ticks);
        if(b>s->bound_max) s->bound_max=b;
    }
    if(c==T2_FAIL) t2_inc(&s->measured_overruns);
    else if(c==T2_PASS) t2_inc(&s->pass);
    else if(c==T2_INCONCLUSIVE) t2_inc(&s->inconclusive);
    else t2_inc(&s->unqualified);
}
/* Caller establishes actual linker bounds and single-writer ownership. At most
 * budget word reads. A watermark is evidence, not proof: coincident marker-valued
 * writes and unused stack holes can under-report. complete means observed sweep.
 * Scanning may lag by ceil(words/budget) calls. No complete result before a sweep. */
T2_INLINE void t2_scan(volatile t2_stack_t *s, const volatile uint32_t *base,
                       uint32_t words, uint32_t budget)
{
    if(!base || !words || words>UINT32_MAX/4u || s->cursor>=words || budget>32u) {
        s->invalid=1; return;
    }
    while(budget--) {
        uint32_t i=s->cursor;
        if(base[i]!=T2_MARK) {
            uint32_t used=(words-i)*4u;
            if(used>s->used) s->used=used;
            s->complete=1; s->cursor=0;
            if(!i) s->invalid=1; /* exhausted lowest instrumented word */
            break;
        }
        if(++s->cursor==words) { s->cursor=0; s->complete=1; break; }
    }
}
/* Linker stack symbols are byte arrays. Keep their low-level volatile word
 * conversion inside HAL; callers retain the verified bounds and scan budget. */
T2_INLINE void fm1_t2_scan_stack(volatile t2_stack_t *s, const void *base,
                                uint32_t words, uint32_t budget)
{
    t2_scan(s, (const volatile uint32_t *)base, words, budget);
}
#if FELUCCA_TARGET_T2
static volatile t2_stats_t fm1_t2;
/* CPU0-only, updated in the foreground. Debugger snapshots require a halted
 * target; no live cross-core debugger-read coherence is promised. */
static t2_stack_t fm1_t2_c0_user, fm1_t2_c0_super;
#endif

#endif /* enabled instrumentation or isolated helper tests */
