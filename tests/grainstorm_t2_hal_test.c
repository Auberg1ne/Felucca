/* SPDX-License-Identifier: GPL-3.0-only */
/* Compile against a generated register/atomic host overlay of the actual HAL.
 * It runs the actual C1 job loop, run/wait/fallback and publication functions.
 * MMIO, halt, timer and csync are substituted, never the tested control flow. */
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <pthread.h>
#include <stdatomic.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#define FM1_CPU1_USED 1
static _Atomic uint32_t regs[64], ticks, held=1, job_calls, block_job;
static pthread_t worker;
static int launched;
static _Thread_local int on_worker;
static void sync_mock(void);
static uint32_t ticks_mock(void);
static void halt_mock(void);
void fm1_c1_entry(void) {}
#include "fm1_cpu1_host.h"
static void *worker_main(void *p)
{(void)p;on_worker=1;fm1_c1_main();return 0;}
static void sync_mock(void)
{
    atomic_thread_fence(memory_order_seq_cst);
    if(on_worker) pthread_testcancel();
    sched_yield();
}
static uint32_t ticks_mock(void)
{
    if(!on_worker && !launched && (regs[1]&8) && !(regs[1]&2)) {
        held=0;assert(!pthread_create(&worker,0,worker_main,0));launched=1;
    }
    sync_mock();return atomic_fetch_add(&ticks,100);
}
static void halt_mock(void)
{
    if(launched){assert(!pthread_cancel(worker));assert(!pthread_join(worker,0));launched=0;}
    held=1;regs[1]=2;
}
static void job(uint32_t arg)
{
    (void)arg;atomic_fetch_add(&job_calls,1);
    _c1_ustack[1023-100]=0; /* simulated touched stack, not host ABI stack */
    _c1_ustack[1087-4]=0;
    while(block_job) sync_mock();
}
int main(void)
{
    assert(!fm1_t2_c0_user.used && !fm1_t2_c0_super.used);
    assert(sizeof(fm1_t2_c1_t)==64);
    assert(_Alignof(fm1_t2_c1_t)==4);
    assert(!fm1_cpu1_run(job,32<<8));assert(fm1_t2.refused==1);
    assert(!fm1_cpu1_start());assert(fm1_c1_on && fm1_c1_marked);
    /* Multiple sweeps, matching receipt, generation/job wrap. */
    fm1_cpu1_hold();
    fm1_c1_mb.done=fm1_c1_mb.job=UINT32_MAX-1;
    /* Restart to set C1's local done from this generation before jobs. */
    assert(!fm1_cpu1_start());
    for(unsigned i=0;i<80;i++) {
        assert(fm1_cpu1_run(job,32<<8));assert(!fm1_cpu1_wait());
        assert(fm1_t2_c1_last.job==fm1_c1_mb.job);
        assert(!fm1_t2_c1_last.guard_invalid && fm1_t2.receipt_valid);
    }
    assert(fm1_t2.jobs==80 && fm1_t2.completions==80 && job_calls==80);
    assert(fm1_t2_c1_last.user.complete && fm1_t2_c1_last.user.used==404);
    assert(fm1_t2_c1_last.super.complete && fm1_t2_c1_last.super.used==20);
    assert(fm1_t2.waits==80 && fm1_t2.polls>=80);
    /* Timeout holds C1 before fallback; snapshot remains the last matched job. */
    uint32_t snapshot=fm1_t2_c1_last.job;
    block_job=1;assert(fm1_cpu1_run(job,32<<8));assert(fm1_cpu1_wait()==-1);
    assert(!fm1_t2.receipt_valid);
    assert(held && !fm1_c1_on && fm1_t2.timeout==1 && fm1_t2.fallback==1);
    assert(fm1_t2_c1_last.job==snapshot);assert(!fm1_cpu1_run(job,32<<8));
    block_job=0;assert(!fm1_cpu1_start());
    fm1_c1_mb.bad=1;assert(fm1_cpu1_wait()==-1);
    assert(held && fm1_t2.bad_job==1 && fm1_t2.fallback==2);
    /* No target clock/cycle claims: elapsed ticks are synthetic. */
    puts("T2 actual HAL: receipt, stack sweeps, wrap, refusal, timeout, hold and bad-job PASS");
}
