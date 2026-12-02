/* SPDX-License-Identifier: GPL-3.0-only */
#define FELUCCA_TARGET_T2 1
#ifndef FELUCCA_TARGET_T3
#define FELUCCA_TARGET_T3 1
#endif
#define FELUCCA_CPU2 1
#define FELUCCA_GRAINSTORM_T1 1
#define FELUCCA_OWNERSHIP_LIFECYCLE_TEST 1
#include "../firmware/hal/fm1_t3.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>
#if FELUCCA_TARGET_T3
static struct {uint32_t phase,done,failures,checks,blocks,seen;} t1;
enum{T1_DONE=13,T1_ABORT=12};
static struct{uint32_t state;}ow_state;
static uint32_t fm1_c1_marked,fm1_c1_on,fm1_c1_gave_up;
static struct{t2_stack_t user,super;uint32_t guard_invalid,job;} fm1_t2_c1_last;
#include "../firmware/src/grainstorm_t3.c"
#endif
int main(void)
{
#if FELUCCA_TARGET_T3
    fm1_t3_capture(0);assert(!fm1_t3_mailbox.ready);
    clock_t start=clock();
    const uint32_t loops=100000;
    for(uint32_t n=1;n<=loops;n++){
        uint32_t now=n*1000u;
        fm1_t3_foreground(now); /* requests snapshot, never reads live records */
        t1.phase=n%14;t1.done=n%2;t1.failures=n%3;t1.checks=n;t1.blocks=n*2;t1.seen=n%8;
        ow_state.state=n%3;fm1_t2.jobs=n;fm1_t2.completions=n-1;
        fm1_t2.receipt_valid=n%2;fm1_c1_marked=1;fm1_c1_on=n%2;fm1_c1_gave_up=n%3;
        fm1_t2_c1_last.job=n;fm1_t2_c1_last.user=(t2_stack_t){0,n,1,0};
        fm1_t2_c0_user=(t2_stack_t){0,n*3,1,0};
        fm1_t3_capture(now+1);assert(fm1_t3_mailbox.ready);
        fm1_t3_capture(now+2);assert(fm1_t3_mailbox.packet.ms==now+1);
        fm1_t3_foreground(now+500);
        assert(fm1_t3_view.available&&fm1_t3_view.packet.serial==n);
        assert(fm1_t3_view.packet.timing.jobs==n&&fm1_t3_view.packet.timing.completions==n-1);
        assert(fm1_t3_view.packet.phase==n%14&&fm1_t3_view.packet.owner==n%3&&fm1_t3_view.packet.seen==n%8);
        assert(fm1_t3_view.packet.c1_user.used==n&&fm1_t3_view.c0_user.used==n*3);
    }
    double ns=1e9*(double)(clock()-start)/CLOCKS_PER_SEC/loops;
    fm1_t3_mailbox.packet.serial=UINT32_MAX;t3_request(&fm1_t3_mailbox);
    fm1_t3_capture(UINT32_MAX);assert(fm1_t3_mailbox.packet.serial==UINT32_MAX);
    printf("T3 actual capture: 100000 bounded publications and foreground takes PASS; ns/pair=%.3f state=%zu\n",ns,sizeof(fm1_t3_mailbox)+sizeof(fm1_t3_view));
#else
    puts("T3 capture disabled");
#endif
}
