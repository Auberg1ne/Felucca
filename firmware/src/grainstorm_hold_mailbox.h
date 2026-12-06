/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#if FELUCCA_GRAINSTORM_HOLD || defined(GH_HELPER_TEST)
#ifdef GH_HOST_ATOMICS
#include <stdatomic.h>
typedef _Atomic uint32_t gh_flag_t;
#else
typedef volatile uint32_t gh_flag_t;
#endif
#define GH_BARRIER() __asm__ volatile("" ::: "memory")
enum {GH_OFF,GH_ON,GH_ALREADY,GH_BLOCKED,GH_STALE,GH_EXHAUSTED};
typedef struct {uint32_t generation,off,project;} gh_token_t;
typedef struct {
 gh_flag_t ready,off_req,off_ack,project_req,project_ack,generation,result;
 gh_token_t token;
} gh_mailbox_t;
/* One foreground producer, interrupted only by the serialized C0 consumer.
 * Aligned 32-bit flags + compiler barriers follow the existing A2 mailbox
 * contract; this is NOT a new cross-core transport. Host threads use C11 atomics.
 * ON is a one-slot immutable packet until consumed/cancelled. OFF/project use
 * independent acknowledged toggle lanes; ON returns BUSY while either is pending.
 * Publication acceptance is not activation success. Read result only after ready
 * clears. Acknowledged repeated ON is idempotent and never reseeds the RNG. */
static int gh_send_on(gh_mailbox_t*m,uint32_t stop_req,uint32_t stop_ack)
{
 if(m->ready||m->off_req!=m->off_ack||m->project_req!=m->project_ack||stop_req!=stop_ack||m->generation==UINT32_MAX)return 0;
 GH_BARRIER();m->token=(gh_token_t){m->generation,m->off_req,m->project_req};GH_BARRIER();m->ready=1;return 1;
}
static void gh_send_off(gh_mailbox_t*m)
{uint32_t req=m->off_req;if(req==m->off_ack){GH_BARRIER();m->off_req=req^1u;}}
static void gh_send_project(gh_mailbox_t*m)
{uint32_t req=m->project_req;if(req==m->project_ack){GH_BARRIER();m->project_req=req^1u;}}
/* C0 only. Saturating generations prevent ABA even across autonomous panics. */
static void gh_mail_fence(gh_mailbox_t*m)
{if(m->generation!=UINT32_MAX)m->generation++;m->ready=0;GH_BARRIER();m->result=GH_OFF;}
static int gh_token_valid(const gh_mailbox_t*m,const gh_token_t*t)
{return m->generation!=UINT32_MAX&&t->generation==m->generation&&t->off==m->off_req&&m->off_req==m->off_ack&&t->project==m->project_req&&m->project_req==m->project_ack;}
#endif
