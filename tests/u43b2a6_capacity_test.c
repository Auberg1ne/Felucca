/* SPDX-License-Identifier: GPL-3.0-only */
/* Test-only authoritative allocator inspection, not a new capacity protocol. */
#define EDITOR_TEST_NO_MAIN 1
#include "editor_test.c"
static unsigned checks;
#define Q(x) do { ++checks; if (!(x)) { fprintf(stderr,"capacity line%u: %s\n",__LINE__,#x); return 1; } } while (0)
static void fresh(void)
{
    memset(smp_user_occupied,0,sizeof smp_user_occupied);
    memset(smp_stage_start,0,sizeof smp_stage_start);
    memset(smp_stage_count,0,sizeof smp_stage_count);
    memset(smp_user_unresolved,0,sizeof smp_user_unresolved);
    smp_user_io_blocked=0;smp_journal_state=SMP_JOURNAL_READY;
    smp_journal_next=SMP_ALLOC_SIZE;smp_alloc_mark(0);
}
int main(void)
{
    reset();fresh();
    Q(SMP_USER_LOGICAL_SLOTS==8 && SMP_USER_SECTOR_COUNT==60);
    uint32_t first=0,largest=0,phys=0,sectors=0,cap=0;
    Q(!smp_alloc_find_largest(&first,&largest) && first==1 && largest==59);
    Q(largest*SMP_USER_SECTOR_SIZE==241664 && 8u*81920u>241664u);
    Q(!smp_user_stage_begin(0,81408,&phys,&sectors,&cap) && sectors==20 && cap==81920);
    Q(!smp_user_stage_begin(1,81408,&phys,&sectors,&cap) && sectors==20);
    Q(smp_user_stage_begin(2,81408,&phys,&sectors,&cap)!=0);
    uint8_t before[sizeof smp_user_occupied];memcpy(before,smp_user_occupied,sizeof before);
    smp_user_stage_abort(0);Q(!smp_stage_count[0]);
    Q(!memcmp(before,smp_user_occupied,sizeof before)); /* abandoned claim not free */
    Q(!smp_alloc_find_largest(&first,&largest) && largest==19);
    /* Fragmented free bytes must not be reported as one allocatable extent. */
    fresh();for(unsigned i=2;i<60;i+=2)smp_alloc_mark(i);
    Q(!smp_alloc_find_largest(&first,&largest) && largest==1 && first==1);
    Q(smp_alloc_find(2)<0);
    /* Independent first-fit reference, deterministic bounded bitmap histories. */
    uint32_t rng=0x5a17u;
    for(unsigned scene=0;scene<256;++scene){
        fresh();unsigned used[60]={1};
        for(unsigned i=1;i<60;++i){rng=rng*1664525u+1013904223u;used[i]=(rng>>30)&1u;if(used[i])smp_alloc_mark(i);}
        memcpy(before,smp_user_occupied,sizeof before);
        for(unsigned count=0;count<=61;++count){
            int expect=-1;
            if(count)for(unsigned start=1;start+count<=60;++start){
                unsigned k=0;while(k<count&&!used[start+k])++k;
                if(k==count){expect=(int)start;break;}
            }
            Q(smp_alloc_find(count)==expect);
        }
        Q(!memcmp(before,smp_user_occupied,sizeof before));
    }
    /* Journal space is distinct from payload capacity. Existing native deny
     * must remain in force regardless of either resource being available. */
    fresh();smp_journal_next=4096;
    Q(!smp_alloc_find_largest(&first,&largest) && largest==59);
    Q((4096u-smp_journal_next)/SMP_ALLOC_SIZE==0);
    Q(!ed_smp_maintenance_permitted());
    Q(ed_smp_begin(0,256)==1 && host_writes==0 && host_erases==0);
    fresh();Q(!smp_user_stage_begin(0,256,&phys,&sectors,&cap));
    memcpy(before,smp_user_occupied,sizeof before);
    smp_user_unresolved[0]=1;smp_user_stage_abort(0);
    Q(smp_stage_count[0]!=0 && !memcmp(before,smp_user_occupied,sizeof before));
    Q(host_writes==0 && host_erases==0);
    printf("Capacity contract: %u checks; bitmap/journal resources distinct; no NOR mutations\n",checks);
    return 0;
}
