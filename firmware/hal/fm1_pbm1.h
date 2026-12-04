/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "fm1_t2.h"
#ifndef FELUCCA_PB_M1
#define FELUCCA_PB_M1 0
#endif
#if FELUCCA_PB_M1 || defined(FELUCCA_PB_M1_HELPER_TEST)
#if FELUCCA_PB_M1 && !FELUCCA_TARGET_T2
#error "PB-M1 requires T2; profiling does not enable it implicitly"
#endif
/* All durations are elapsed TIMER4 ticks, not exclusive execution time. C0's
 * nested field is the existing partial TIMER5 C-body accumulator, not a basis
 * for subtracting complete nested IRQ overhead. Never sum parallel lanes. */
typedef struct {uint32_t max,total,count,nested;} pbm_metric_t;
enum{PBM_EVENTS,PBM_DISPATCH,PBM_WAIT,PBM_JOB,PBM_RECON,PBM_FX,PBM_MASTER,PBM_STAGES};
typedef struct {
    pbm_metric_t track[2][4],stage[PBM_STAGES];
    uint32_t c1_valid,rejected,nested_skew,shed;
} pbm_profile_t;
typedef struct {
    uint32_t job,mask,complete,elapsed,track[4],padding[8];
} pbm_receipt_t;
_Static_assert(sizeof(pbm_receipt_t)==64,"C1 staging owns one cache line");
typedef struct {uint32_t ticks,nested;} pbm_stamp_t;
static __attribute__((noinline)) void pbm_record(pbm_metric_t *m,uint32_t elapsed,uint32_t nested)
{
    if(elapsed>m->max)m->max=elapsed;
    m->total=t2_add(m->total,elapsed);m->count=t2_add(m->count,1);
    m->nested=t2_add(m->nested,nested);
}
/* C0 only, AFTER existing successful join/csync; source stays immutable until
 * next dispatch. Validate the entire receipt before touching aggregates. */
static __attribute__((noinline)) void pbm_accept(pbm_profile_t *s,const volatile pbm_receipt_t *p,uint32_t job,uint32_t mask)
{
    s->c1_valid=0;
    if(!p||!mask||(mask&~15u)||p->complete!=1||p->job!=job||p->mask!=mask){s->rejected=t2_add(s->rejected,1);return;}
    for(unsigned i=0;i<4;i++)if(mask>>i&1u)pbm_record(&s->track[1][i],p->track[i],0);
    pbm_record(&s->stage[PBM_JOB],p->elapsed,0);s->c1_valid=1;
}
#if FELUCCA_PB_M1
#ifndef PBM_TICKS
#include "fm1_time.h"
#define PBM_TICKS() FM1_T4_CNT
#endif
/* Same tentative definition as audio.c, not new state. C1 never reads it. */
static volatile uint32_t t5_nested_ticks;
static pbm_profile_t pbm_profile; /* C0-only writer and T3 IRQ snapshot source */
static volatile pbm_receipt_t pbm_receipt __attribute__((aligned(64))); /* C1 only */
T2_INLINE pbm_stamp_t pbm_begin(unsigned lane)
{
    pbm_stamp_t s;s.ticks=PBM_TICKS();s.nested=lane?0:t5_nested_ticks;return s;
}
static __attribute__((noinline)) void pbm_end(unsigned stage,pbm_stamp_t s)
{
    uint32_t dt=PBM_TICKS()-s.ticks,nd=t5_nested_ticks-s.nested;
    if(nd>dt)pbm_profile.nested_skew=t2_add(pbm_profile.nested_skew,1);
    pbm_record(&pbm_profile.stage[stage],dt,nd);
}
static __attribute__((noinline)) void pbm_track_end(unsigned lane,unsigned track,pbm_stamp_t s)
{
    uint32_t dt=PBM_TICKS()-s.ticks;
    if(lane){pbm_receipt.track[track]=dt;pbm_receipt.mask|=1u<<track;}
    else{
        uint32_t nd=t5_nested_ticks-s.nested;
        if(nd>dt)pbm_profile.nested_skew=t2_add(pbm_profile.nested_skew,1);
        pbm_record(&pbm_profile.track[0][track],dt,nd);
    }
}
T2_INLINE void pbm_job_begin(uint32_t job)
{pbm_receipt.complete=0;pbm_receipt.mask=0;pbm_receipt.job=job;}
T2_INLINE void pbm_job_end(uint32_t start)
{pbm_receipt.elapsed=PBM_TICKS()-start;pbm_receipt.complete=1;}
#endif
#endif
