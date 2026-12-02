/* SPDX-License-Identifier: GPL-3.0-only */
#define FELUCCA_T2_HELPER_TEST 1
#include "../firmware/hal/fm1_t2.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
static uint64_t checks;
#define CHECK(x) do { ++checks; assert(x); } while(0)
int main(void)
{
    CHECK(sizeof(t2_stack_t)==16); CHECK(sizeof(t2_stats_t)==112);
    for(uint32_t i=0;i<100000;i++) {
        uint32_t a=i*UINT32_C(2654435761), b=i*UINT32_C(13);
        uint64_t sum=(uint64_t)a+b;
        CHECK(t2_add(a,b)==(sum>UINT32_MAX?UINT32_MAX:(uint32_t)sum));
        CHECK(t2_elapsed(a,a+b)==b);
    }
    CHECK(t2_elapsed(UINT32_MAX-10,15)==26);
    CHECK(t2_add(UINT32_MAX,1)==UINT32_MAX);
    uint32_t d=128*544;
    for(uint32_t i=0;i<=d+1;i++) {
        CHECK(t2_classify(i,d,0,UINT32_MAX)==(i>=d?T2_FAIL:T2_UNQUALIFIED));
        CHECK(t2_classify(i,d,1,100)==(i>=d?T2_FAIL:i+100<d?T2_PASS:T2_INCONCLUSIVE));
        CHECK(t2_classify(i,d,2,0)==(i>=d?T2_FAIL:T2_UNQUALIFIED));
    }
    CHECK(t2_classify(0,0,1,0)==T2_UNQUALIFIED);
    CHECK(t2_classify(1,d,1,UINT32_MAX)==T2_INCONCLUSIVE);
    volatile t2_stats_t s={0}; s.deadline_ticks=d;
    t2_irq(&s,200,75); CHECK(s.inclusive_last==200 && s.inclusive_max==200);
    CHECK(s.nested_max==75 && s.nested_samples==1 && s.unqualified==1);
    /* Inclusive interval is 200, not 125: nested time is never subtracted. */
    t2_irq(&s,d,0); CHECK(s.measured_overruns==1 && s.unqualified==1);
    s.calibration_valid=1; s.omitted_ticks=20;
    t2_irq(&s,d-10,0); CHECK(s.inconclusive==1 && s.bound_max==d+10);
    t2_irq(&s,100,0); CHECK(s.pass==1);
    s.samples=s.measured_overruns=UINT32_MAX;
    t2_irq(&s,UINT32_MAX,UINT32_MAX);
    CHECK(s.samples==UINT32_MAX && s.measured_overruns==UINT32_MAX && s.bound_max==UINT32_MAX);
    /* Fixed budget, every alignment/depth, canaries, lag and monotonic high-water. */
    uint32_t memory[1090]; memory[0]=0x1234; memory[1089]=0x5678;
    for(uint32_t words=1;words<=1088;words++) {
        for(uint32_t depth=0;depth<=words;depth++) {
            for(uint32_t i=1;i<=words;i++) memory[i]=T2_MARK;
            if(depth) memory[words-depth+1]=0;
            t2_stack_t w={0}, via_hal={0};
            uint32_t calls=0;
            do {
                t2_scan(&w,memory+1,words,32);
                fm1_t2_scan_stack(&via_hal,(const void *)(memory+1),words,32);
                CHECK(!memcmp(&w,&via_hal,sizeof w));
                CHECK(++calls <= (words+31)/32);
            } while(!w.complete);
            CHECK(w.used==depth*4 && w.invalid==(depth==words));
            CHECK(memory[0]==0x1234 && memory[1089]==0x5678);
            if(depth) { memory[words-depth+1]=T2_MARK; for(uint32_t i=0;i<35;i++) t2_scan(&w,memory+1,words,32); CHECK(w.used==depth*4); }
        }
    }
    t2_stack_t w={0};t2_scan(&w,0,1,32);CHECK(w.invalid);
    memset(&w,0,sizeof w);t2_scan(&w,memory,1,33);CHECK(w.invalid);
    memset(&w,0,sizeof w);w.cursor=1;t2_scan(&w,memory,1,32);CHECK(w.invalid);
    memset(&w,0,sizeof w);t2_scan(&w,memory,0,32);CHECK(w.invalid);
    memset(&w,0,sizeof w);t2_scan(&w,memory,UINT32_MAX,32);CHECK(w.invalid);
    memset(&w,0,sizeof w);fm1_t2_scan_stack(&w,0,1,32);CHECK(w.invalid);
    printf("T2 strict checks=%llu stats=%zu stack=%zu\n",(unsigned long long)checks,sizeof(t2_stats_t),sizeof(t2_stack_t));
}
