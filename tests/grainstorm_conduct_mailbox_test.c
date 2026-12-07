/* SPDX-License-Identifier: GPL-3.0-only */
#define FELUCCA_GRAINSTORM_CONDUCTING 1
#define GE_HOST_ATOMICS 1
#include <stdint.h>
#include <assert.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/src/grainstorm_conduct_mailbox.h"
static ge_mailbox_t m;
static _Atomic unsigned done,stop_req,stop_ack;
static void*consumer(void*x)
{
 (void)x;unsigned turns=0;
 for(;;){
  uint32_t req=stop_req;if(req!=stop_ack){ge_mail_fence(&m);stop_ack=req;}
  ge_packet_t p;unsigned cmd=ge_mail_take(&m,&p,stop_req,stop_ack);
  if(cmd==GE_TRIGGER_COMMAND){assert(p.id>=1&&p.id<=6&&p.generation==m.generation);m.result=GE_ACCEPTED;}
  if(cmd==GE_CANCEL_COMMAND)m.result=GE_CANCELLED;
  if(++turns%1031==0)ge_mail_fence(&m); /* autonomous lifecycle fence */
  if(done&&!m.ready&&m.cancel_req==m.cancel_ack&&stop_req==stop_ack)break;
  sched_yield();
 }
 return 0;
}
int main(void)
{
 assert(atomic_is_lock_free(&m.ready));ge_packet_t p;
 assert(ge_mail_trigger(&m,0,0,0)==GE_BLOCKED&&ge_mail_trigger(&m,7,0,0)==GE_BLOCKED);
 assert(ge_mail_trigger(&m,1,0,0)==GE_ACCEPTED);ge_packet_t old=m.packet;
 assert(ge_mail_trigger(&m,2,0,0)==GE_BUSY&&!memcmp(&old,&m.packet,sizeof old));
 assert(ge_mail_cancel(&m)==GE_ACCEPTED);uint32_t cancel=m.cancel_req;assert(ge_mail_cancel(&m)==GE_ACCEPTED&&m.cancel_req==cancel);
 assert(ge_mail_take(&m,&p,0,0)==GE_CANCEL_COMMAND&&!m.ready&&m.cancel_ack==cancel);
 assert(ge_mail_trigger(&m,3,0,0)==GE_ACCEPTED);ge_mail_fence(&m);assert(!m.ready&&ge_mail_take(&m,&p,0,0)==GE_NO_COMMAND);
 m.packet=old;m.ready=1;assert(ge_mail_take(&m,&p,0,0)==GE_NO_COMMAND&&m.result==GE_STALE);
 assert(ge_mail_trigger(&m,3,0,1)==GE_BUSY);
 assert(ge_mail_trigger(&m,4,0,0)==GE_ACCEPTED);assert(ge_mail_take(&m,&p,1,1)==GE_NO_COMMAND&&m.result==GE_STALE);
 m.generation=UINT32_MAX-1;ge_mail_fence(&m);assert(m.generation==UINT32_MAX);ge_mail_fence(&m);assert(m.generation==UINT32_MAX&&ge_mail_trigger(&m,1,0,0)==GE_EXHAUSTED);
 memset(&m,0,sizeof m);
 for(unsigned n=0;n<100000;n++){
  assert(ge_mail_trigger(&m,1+n%6,0,0)==GE_ACCEPTED);assert(ge_mail_cancel(&m)==GE_ACCEPTED);assert(ge_mail_take(&m,&p,0,0)==GE_CANCEL_COMMAND&&!m.ready);
  assert(ge_mail_trigger(&m,1+n%6,0,0)==GE_ACCEPTED);assert(ge_mail_take(&m,&p,0,0)==GE_TRIGGER_COMMAND&&p.id==1+n%6);
 }
 memset(&m,0,sizeof m);pthread_t th;assert(!pthread_create(&th,0,consumer,0));
 for(unsigned n=0;n<100000;n++){
  if(n%7==0){uint32_t req=stop_req;if(req==stop_ack)stop_req=req^1u;}
  else if(n%5==0)ge_mail_cancel(&m);
  else ge_mail_trigger(&m,1+n%6,stop_req,stop_ack);
  sched_yield();
 }
 done=1;assert(!pthread_join(th,0));assert(!m.ready&&m.cancel_req==m.cancel_ack&&stop_req==stop_ack);
 printf("Conduct mailbox: 100000 ordered trigger/cancel cycles +100000 concurrent actions, fences, saturation, STOP epochs and no retry PASS; bytes=%zu\n",sizeof m);return 0;
}
