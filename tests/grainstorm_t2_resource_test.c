/* SPDX-License-Identifier: GPL-3.0-only */
/* Native HAL footprint and hot helper latency probe; never target evidence. */
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#define FM1_CPU1_USED 1
static _Atomic uint32_t regs[64], ticks;
static void sync_mock(void) { atomic_thread_fence(memory_order_seq_cst); }
static uint32_t ticks_mock(void) {return atomic_fetch_add(&ticks,100);}
static void halt_mock(void) {regs[1]=2;}
void fm1_c1_entry(void) {}
#include "fm1_cpu1_host.h"
static void job(uint32_t arg) {(void)arg;}
int main(int argc, char **argv)
{
    (void)argv;
    /* Keep HAL run/wait/start in matched native binaries, don't execute MMIO. */
    if(argc==999) {fm1_cpu1_start();fm1_cpu1_run(job,32<<8);fm1_cpu1_wait();}
#if FELUCCA_TARGET_T2
    for(unsigned i=0;i<1088;i++)_c1_ustack[i]=T2_MARK;
    fm1_t2.deadline_ticks=128*544;
    const unsigned loops=1000000;
    clock_t start=clock();
    for(unsigned i=0;i<loops;i++) {
        t2_irq(&fm1_t2,i%10000,100);
        t2_scan(&fm1_t2_c0_user,_c1_ustack,1024,32);
        t2_scan(&fm1_t2_c0_super,_c1_ustack+1024,64,32);
    }
    double ns=1e9*(double)(clock()-start)/CLOCKS_PER_SEC/loops;
    printf("native helpers irq+two32wordscans ns=%.3f; explicit=%zu\n",ns,
        sizeof(fm1_t2)+sizeof(fm1_t2_c0_user)+sizeof(fm1_t2_c0_super)+sizeof(fm1_t2_c1)+sizeof(fm1_t2_c1_last));
#else
    puts("native HAL probe off");
#endif
}
