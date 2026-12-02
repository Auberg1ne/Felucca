/* SPDX-License-Identifier: GPL-3.0-only */
#define FELUCCA_T2_HELPER_TEST 1
#define FELUCCA_T3_HELPER_TEST 1
#define FELUCCA_T3_HOST_ATOMICS 1
#include "../firmware/hal/fm1_t3.h"
#include "../firmware/src/grainstorm_t3_format.h"
#include <assert.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>
static t3_mailbox_t m;
static _Atomic unsigned produced,finished;
static void *producer(void *arg)
{
    (void)arg;
    for(uint32_t n=1;n<=100000;n++) {
        volatile t3_packet_t *p;
        while(!(p=t3_begin(&m)))sched_yield(); /* host test scheduling only */
        p->serial=n;p->ms=n*13;p->blocks=n*7;
        sched_yield(); /* force reads amid incomplete publication */
        p->failures=n^0x1234;p->c1_job=n*11;
        t3_commit(&m);atomic_store(&produced,n);
    }
    finished=1;return 0;
}
int main(void)
{
    t3_view_t v={0};char a[24],b[24];
    assert(!t3_take(&m,&v,0)&&!v.available);
    t3_line(&v,0,0,3,a,b);assert(!strcmp(b,"N/A"));
    m.request=2;assert(!t3_begin(&m));m.request=0;m.ready=2;assert(!t3_take(&m,&v,0));m.ready=0;
    assert(!t3_begin(&m));t3_request(&m);
    volatile t3_packet_t *p=t3_begin(&m);assert(p);
    p->serial=UINT32_MAX;p->ms=UINT32_MAX-10;
    t3_commit(&m);assert(!t3_begin(&m));
    assert(t3_take(&m,&v,5)&&v.available);
    assert(t3_fresh(&v,5)&&!t3_fresh(&v,2000));
    assert(v.packet.serial==UINT32_MAX);
    t3_number(b,UINT32_MAX);assert(!strcmp(b,"4294967295+"));
    memset(&v,0,sizeof v);m.request=m.ready=0;
    assert(!t3_poll(&m,&v,UINT32_MAX-10)&&m.request);
    assert(!t3_poll(&m,&v,5));
    /* one request can remain outstanding indefinitely with no audio */
    assert(!t3_poll(&m,&v,1000)&&m.request&&!v.available);
    p=t3_begin(&m);assert(p);p->ms=1000;t3_commit(&m);
    assert(t3_poll(&m,&v,1500)&&v.available&&m.request);
    m.request=m.ready=0;memset(&v,0,sizeof v);
    pthread_t th;assert(!pthread_create(&th,0,producer,0));
    unsigned got=0;
    while(got<100000) {
        t3_request(&m);
        if(t3_take(&m,&v,0)) {
            uint32_t n=++got;
            assert(v.packet.serial==n&&v.packet.ms==n*13&&v.packet.blocks==n*7);
            assert(v.packet.failures==(n^0x1234)&&v.packet.c1_job==n*11);
        }else sched_yield();
    }
    assert(!pthread_join(th,0)&&finished&&produced==100000);
    v.available=1;v.packet.ms=10;v.packet.t1_available=1;v.packet.phase=13;v.packet.done=1;v.packet.failures=0;
    assert(!strcmp(t3_test_text(&v.packet),"PASS"));
    v.packet.done=2;assert(!strcmp(t3_test_text(&v.packet),"INVALID"));v.packet.done=1;
    v.packet.t1_available=2;assert(!strcmp(t3_test_text(&v.packet),"INVALID"));v.packet.t1_available=1;
    v.packet.failures=1;assert(!strcmp(t3_test_text(&v.packet),"FAIL"));
    v.packet.failures=0;v.packet.phase=12;assert(!strcmp(t3_test_text(&v.packet),"FAIL"));
    v.packet.phase=10;v.packet.done=0;assert(!strcmp(t3_test_text(&v.packet),"INCOMPLETE"));
    v.packet.owner=2;t3_line(&v,10,0,7,a,b);assert(!strcmp(b,"DRAIN"));
    t3_line(&v,2000,0,3,a,b);assert(!strcmp(b,"STALE"));
    v.packet.c1_available=1;v.packet.timing.receipt_valid=0;v.packet.c1_user=(t2_stack_t){0,100,1,0};
    t3_line(&v,10,0,10,a,b);assert(!strcmp(b,"N/A"));
    v.packet.timing.receipt_valid=2;t3_line(&v,10,1,13,a,b);assert(!strcmp(b,"INVALID"));
    v.packet.timing.receipt_valid=1;v.packet.c1_guard=1;
    t3_line(&v,10,0,10,a,b);assert(!strcmp(b,"INVALID"));
    v.packet.c1_guard=0;v.packet.c1_user.complete=0;
    t3_line(&v,10,0,10,a,b);assert(!strcmp(b,"PENDING"));
    v.packet.c1_user.complete=1;t3_line(&v,10,0,10,a,b);assert(!strcmp(b,"100"));
    v.packet.timing.samples=1;v.packet.timing.deadline_ticks=69632;
    t3_line(&v,10,1,6,a,b);assert(!strcmp(b,"INVALID"));
    t3_line(&v,10,1,8,a,b);assert(!strcmp(b,"UNQUALIFIED"));
    v.packet.timing.inclusive_max=69632;t3_line(&v,10,1,8,a,b);assert(!strcmp(b,"FAIL"));
    /* Formatter tests all 42 rows for bounded buffers at maximum data. */
    memset(&v.packet,255,sizeof v.packet);v.packet.ms=0;v.available=1;
    for(unsigned page=0;page<3;page++)for(unsigned row=0;row<14;row++) {
        struct {char pre,a[24],b[24],post;} q={0};q.pre=11;q.post=22;
        t3_line(&v,0,page,row,q.a,q.b);
        assert(q.pre==11&&q.post==22&&strlen(q.a)<24&&strlen(q.b)<24);
    }
    printf("T3 snapshot: 100000 concurrent coherent packets, boundary/status/formatter PASS; packet=%zu mailbox=%zu view=%zu\n",sizeof(t3_packet_t),sizeof(t3_mailbox_t),sizeof(t3_view_t));
}
