/* SPDX-License-Identifier: GPL-3.0-only */
#define GH_HELPER_TEST 1
#define GH_HOST_ATOMICS 1
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <pthread.h>
#include <sched.h>
#include "../firmware/src/grainstorm_hold_mailbox.h"
static gh_mailbox_t m;
static _Atomic unsigned done;
static unsigned clears,ons;
static void step(void)
{
 if(m.project_req!=m.project_ack){uint32_t r=m.project_req;gh_mail_fence(&m);clears++;GH_BARRIER();m.project_ack=r;return;}
 if(m.off_req!=m.off_ack){uint32_t r=m.off_req;gh_mail_fence(&m);clears++;GH_BARRIER();m.off_ack=r;return;}
 if(m.ready==1){GH_BARRIER();gh_token_t t=m.token;m.result=gh_token_valid(&m,&t)?GH_ON:GH_STALE;ons+=m.result==GH_ON;GH_BARRIER();m.ready=0;}
}
static void*consume(void*p)
{
 (void)p;unsigned n=0;
 while(!done||m.ready||m.off_req!=m.off_ack||m.project_req!=m.project_ack){if(++n%61==0)gh_mail_fence(&m);step();sched_yield();}return 0;
}
int main(void)
{
 assert(atomic_is_lock_free(&m.ready));assert(gh_send_on(&m,0,0));gh_send_off(&m);assert(!gh_send_on(&m,0,0));step();assert(m.result==GH_OFF&&!m.ready&&m.off_req==m.off_ack);
 for(unsigned k=0;k<100000;k++){
  assert(gh_send_on(&m,0,0));gh_send_off(&m);gh_send_off(&m);step();assert(m.result==GH_OFF&&!m.ready&&m.off_req==m.off_ack);
 }
 assert(gh_send_on(&m,0,0));gh_send_project(&m);assert(!gh_send_on(&m,0,0));step();assert(!m.ready&&m.project_req==m.project_ack);
 m.token=(gh_token_t){m.generation,m.off_req,m.project_req};gh_mail_fence(&m);m.ready=1;step();assert(m.result==GH_STALE);
 assert(!gh_send_on(&m,1,0));m.generation=UINT32_MAX-1;gh_mail_fence(&m);assert(m.generation==UINT32_MAX&&!gh_send_on(&m,0,0));gh_mail_fence(&m);assert(m.generation==UINT32_MAX);
 m=(gh_mailbox_t){0};pthread_t t;assert(!pthread_create(&t,0,consume,0));
 for(unsigned k=0;k<100000;k++){if(k%11==0)gh_send_project(&m);else if(k%3==0)gh_send_off(&m);else (void)gh_send_on(&m,0,0);sched_yield();}
 gh_send_off(&m);done=1;assert(!pthread_join(t,0));assert(m.off_req==m.off_ack&&m.project_req==m.project_ack&&!m.ready);
 printf("P1.1 mailbox 100000 OFF/ON epochs +100000 concurrent actions, autonomous fences, stale/saturated generation PASS; bytes=%zu\n",sizeof m);return 0;
}
