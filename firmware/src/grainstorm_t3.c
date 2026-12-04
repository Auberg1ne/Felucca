/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_TARGET_T3
/* Called at the audio ISR tail, after all mixer joins and the T2 update.
 * C1 live memory is never read. Single writer, at most one fixed-size copy
 * per foreground request. No rendering, formatting, retry or allocation. */
static void fm1_t3_capture(uint32_t now)
{
    volatile t3_packet_t *p=t3_begin(&fm1_t3_mailbox);
    if(!p)return;
    p->serial=t2_add(p->serial,1);p->ms=now;
#if FELUCCA_GRAINSTORM_T1
    _Static_assert(T1_DONE==13 && T1_ABORT==12,"T3 phase display contract");
    p->t1_available=1;p->phase=t1.phase;p->done=t1.done;
    p->failures=t1.failures;p->checks=t1.checks;p->blocks=t1.blocks;p->seen=t1.seen;
#else
    p->t1_available=0;
#endif
#if FELUCCA_OWNERSHIP_LIFECYCLE_TEST
    p->owner=ow_state.state;
#else
    p->owner=UINT32_MAX;
#endif
    p->timing=fm1_t2;
#if FELUCCA_PB_M1
    p->profile=pbm_profile;
#endif
#if FELUCCA_CPU2
    p->c1_available=fm1_c1_marked;
    p->c1_on=fm1_c1_on;p->c1_gave_up=fm1_c1_gave_up;
    p->c1_user=fm1_t2_c1_last.user;p->c1_super=fm1_t2_c1_last.super;
    p->c1_guard=fm1_t2_c1_last.guard_invalid;p->c1_job=fm1_t2_c1_last.job;
#else
    p->c1_available=0;
#endif
    t3_commit(&fm1_t3_mailbox);
}
static void fm1_t3_foreground(uint32_t now)
{
    if(t3_poll(&fm1_t3_mailbox,&fm1_t3_view,now)) {
        /* Same foreground context that owns both C0 scan states. An IRQ can
         * preempt here but cannot write them or the view being rendered. */
        fm1_t3_view.c0_user=fm1_t2_c0_user;
        fm1_t3_view.c0_super=fm1_t2_c0_super;
    }
}
#endif
