/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#if FELUCCA_GRAINSTORM_CONDUCTING
#ifdef GE_HOST_ATOMICS
#include <stdatomic.h>
typedef _Atomic uint32_t ge_flag_t;
#else
typedef volatile uint32_t ge_flag_t;
#endif
#define GE_BARRIER() __asm__ volatile("" ::: "memory")
enum {GE_NONE,GE_ACCEPTED,GE_CANCELLED,GE_BLOCKED,GE_STALE,GE_FENCED,GE_BUSY,GE_EXHAUSTED};
enum {GE_NO_COMMAND,GE_TRIGGER_COMMAND,GE_CANCEL_COMMAND};
typedef struct {uint32_t generation,stop,cancel,id;} ge_packet_t;
typedef struct {
 ge_flag_t ready,cancel_req,cancel_ack,generation,result;
 uint32_t cancel_generation;ge_packet_t packet;
} ge_mailbox_t;
/* Foreground producer, C0 consumer. One immutable trigger slot, independent
 * acknowledged cancellation lane. Capture tokens once; never retry/renew. */
static unsigned ge_mail_trigger(ge_mailbox_t*m,unsigned id,uint32_t stop,uint32_t ack)
{
 uint32_t g=m->generation,c=m->cancel_req;
 if(!id||id>6)return GE_BLOCKED;
 if(g==UINT32_MAX)return GE_EXHAUSTED;
 if(m->ready||c!=m->cancel_ack||stop!=ack)return GE_BUSY;
 GE_BARRIER();if(g!=m->generation)return GE_STALE;
 m->packet=(ge_packet_t){g,stop,c,id};GE_BARRIER();m->ready=1;return GE_ACCEPTED;
}
static unsigned ge_mail_cancel(ge_mailbox_t*m)
{
 uint32_t g=m->generation,c=m->cancel_req;
 if(c!=m->cancel_ack)return GE_ACCEPTED; /* idempotent while pending */
 m->cancel_generation=g;GE_BARRIER();m->cancel_req=c^1u;return GE_ACCEPTED;
}
static void ge_mail_fence(ge_mailbox_t*m)
{
 if(m->generation!=UINT32_MAX)m->generation++;
 m->ready=0;GE_BARRIER();m->cancel_ack=m->cancel_req;m->result=GE_FENCED;
}
static unsigned ge_mail_take(ge_mailbox_t*m,ge_packet_t*p,uint32_t stop,uint32_t ack)
{
 uint32_t c=m->cancel_req;
 if(c!=m->cancel_ack){
  GE_BARRIER();uint32_t g=m->cancel_generation;m->ready=0;GE_BARRIER();m->cancel_ack=c;
  if(g!=m->generation){m->result=GE_STALE;return GE_NO_COMMAND;}
  if(stop!=ack){m->result=GE_STALE;return GE_NO_COMMAND;}return GE_CANCEL_COMMAND;
 }
 if(m->ready!=1)return GE_NO_COMMAND;
 GE_BARRIER();*p=m->packet;GE_BARRIER();m->ready=0;
 if(m->generation==UINT32_MAX){m->result=GE_EXHAUSTED;return GE_NO_COMMAND;}
 if(p->generation!=m->generation||p->cancel!=c||p->stop!=stop||stop!=ack||!p->id||p->id>6){m->result=GE_STALE;return GE_NO_COMMAND;}
 return GE_TRIGGER_COMMAND;
}
#endif
