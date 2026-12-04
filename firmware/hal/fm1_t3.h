/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "fm1_t2.h"
#include "fm1_pbm1.h"
#ifndef FELUCCA_TARGET_T3
#define FELUCCA_TARGET_T3 0
#endif
#if FELUCCA_TARGET_T3 || defined(FELUCCA_T3_HELPER_TEST)
#if FELUCCA_TARGET_T3 && !FELUCCA_TARGET_T2
#error "T3 requires T2 measurements; enable both gates explicitly"
#endif
/* Single C0 IRQ producer / single C0 foreground consumer. Payload ownership
 * transfers through aligned word flags, never through an unbounded seqlock.
 * Host threads replace the flags with C11 atomics for a race-free memory model. */
#ifdef FELUCCA_T3_HOST_ATOMICS
#include <stdatomic.h>
typedef _Atomic uint32_t t3_flag_t;
#define T3_BARRIER() atomic_thread_fence(memory_order_seq_cst)
#else
typedef volatile uint32_t t3_flag_t;
#define T3_BARRIER() __asm__ volatile("" ::: "memory")
#endif
typedef struct {
    uint32_t serial, ms, t1_available, phase, done, failures, checks, blocks, owner, seen;
    t2_stats_t timing;
#if FELUCCA_PB_M1
    pbm_profile_t profile;
#endif
    t2_stack_t c1_user, c1_super;
    uint32_t c1_available, c1_on, c1_gave_up, c1_guard, c1_job;
} t3_packet_t;
typedef struct { t3_flag_t request, ready; volatile t3_packet_t packet; } t3_mailbox_t;
typedef struct {
    t3_packet_t packet;
    t2_stack_t c0_user, c0_super;
    uint32_t available, taken_ms, poll_ms, started;
} t3_view_t;
T2_INLINE volatile t3_packet_t *t3_begin(t3_mailbox_t *m)
{
    if(m->request!=1 || m->ready!=0) return 0;
    T3_BARRIER();
    return &m->packet;
}
T2_INLINE void t3_commit(t3_mailbox_t *m)
{
    T3_BARRIER(); m->request=0; T3_BARRIER(); m->ready=1;
}
T2_INLINE void t3_request(t3_mailbox_t *m)
{ if(m->ready==0 && m->request==0) { T3_BARRIER();m->request=1; } }
T2_INLINE uint32_t t3_take(t3_mailbox_t *m, t3_view_t *v, uint32_t now)
{
    if(m->ready!=1)return 0;
    T3_BARRIER();v->packet=m->packet;T3_BARRIER();
    m->ready=0;v->available=1;v->taken_ms=now;return 1;
}
T2_INLINE uint32_t t3_fresh(const t3_view_t *v,uint32_t now)
{ return v->available && now-v->packet.ms<=1000u; }
/* At most one outstanding request. No audio activity => stale/WAIT, never a
 * fabricated zero result. Two foreground reads/requests per second at most. */
T2_INLINE uint32_t t3_poll(t3_mailbox_t *m,t3_view_t *v,uint32_t now)
{
    if(v->started && now-v->poll_ms<500u)return 0;
    v->started=1;v->poll_ms=now;
    uint32_t took=t3_take(m,v,now);t3_request(m);return took;
}
#if FELUCCA_TARGET_T3
static t3_mailbox_t fm1_t3_mailbox;
static t3_view_t fm1_t3_view;
static void fm1_t3_capture(uint32_t now);
#endif
#endif
