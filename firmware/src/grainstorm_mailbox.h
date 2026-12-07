/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#if FELUCCA_GRAINSTORM_ALPHA || defined(G2_HELPER_TEST)
/* One foreground producer, one C0 event-boundary consumer. No C1 access. */
#ifdef G2_HOST_ATOMICS
#include <stdatomic.h>
typedef _Atomic uint32_t g2_flag_t;
#else
typedef volatile uint32_t g2_flag_t;
#endif
#define G2_BARRIER() __asm__ volatile("" ::: "memory")
typedef struct {ga_config_t config;uint32_t play,epoch;} g2_packet_t;
typedef struct {ga_config_t config;uint32_t state,owner,failures,attempts,accepted,ms,serial,stop_ack;
#if FELUCCA_GRAINSTORM_HOLD
 uint32_t hold; /* coherent C0 values: enabled, seed mask, result, pending */
#endif
#if FELUCCA_GRAINSTORM_RELEASE
 uint32_t release;
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
 uint32_t conduct; /* phase/id/result only; no control-rate effective values */
#endif
} g2_status_t;
typedef struct {
 g2_flag_t ready,stop_req,stop_ack,request,status_ready;
 g2_packet_t packet;g2_status_t status;
} g2_mailbox_t;
typedef struct {
 ga_config_t desired;g2_status_t view;
 uint32_t available,poll_ms,started,initialized;
 uint8_t dirty,play;
#if FELUCCA_GRAINSTORM_HOLD
 uint8_t hold_notice,hold_wait;
#endif
#if FELUCCA_GRAINSTORM_RELEASE
 uint8_t release_notice,release_wait;
#endif
#if FELUCCA_GRAINSTORM_COUNTERPOINT
 uint8_t relation_source;
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
 uint8_t gesture_selection,gesture_notice,gesture_wait;
#endif
} g2_foreground_t;
enum {G2_NONE,G2_CONFIG,G2_PLAY,G2_STOP};
static void g2_init(g2_foreground_t*u)
{
 if(u->initialized)return;
 u->desired=(ga_config_t){FS/4u,15,64,{1,2,3,0},{64,64,64,64}
#if FELUCCA_GRAINSTORM_COUNTERPOINT
 ,{0},{7,7,7,7}
#endif
#if FELUCCA_GRAINSTORM_CONDUCTOR
 ,{127,127,127,127}
#endif
#if FELUCCA_GRAINSTORM_MOTION
 ,0
#if FELUCCA_GRAINSTORM_CHAOS
 ,0
#if FELUCCA_GRAINSTORM_SPACE
 ,0
#endif
#endif
#endif
 };u->initialized=1;
}
static void g2_stop(g2_mailbox_t*m,g2_foreground_t*u)
{
 g2_init(u);u->play=0;u->dirty=1; /* resend complete desired config after STOP */
 uint32_t req=m->stop_req,ack=m->stop_ack;
 if(req==ack){G2_BARRIER();m->stop_req=req^1u;}
}
static void g2_play(g2_foreground_t*u)
{g2_init(u);u->play=1;u->dirty=1;}
static void g2_send(g2_mailbox_t*m,g2_foreground_t*u)
{
 if(m->ready||m->stop_req!=m->stop_ack||(!u->dirty&&!u->play))return;
 G2_BARRIER();m->packet=(g2_packet_t){u->desired,u->play,m->stop_req};
 u->dirty=u->play=0;G2_BARRIER();m->ready=1;
}
/* STOP acknowledgement follows dropping the old packet. Producer cannot publish
 * again until that acknowledgement, so toggle reuse cannot resurrect old PLAY. */
static unsigned g2_take(g2_mailbox_t*m,g2_packet_t*p)
{
 uint32_t req=m->stop_req;
 if(req!=m->stop_ack){m->ready=0;G2_BARRIER();m->stop_ack=req;return G2_STOP;}
 if(m->ready!=1)return G2_NONE;
 G2_BARRIER();*p=m->packet;G2_BARRIER();m->ready=0;
 if(p->epoch!=req||p->play>1)return G2_NONE;
 return p->play?G2_PLAY:G2_CONFIG;
}
static void g2_status_publish(g2_mailbox_t*m,const g2_status_t*s)
{
 if(m->request!=1||m->status_ready)return;
 G2_BARRIER();m->status=*s;G2_BARRIER();m->request=0;m->status_ready=1;
}
static void g2_poll(g2_mailbox_t*m,g2_foreground_t*u,uint32_t now)
{
 g2_init(u);
 if(!u->started||now-u->poll_ms>=100u){
  u->started=1;u->poll_ms=now;
  if(m->status_ready==1){
   G2_BARRIER();u->view=m->status;G2_BARRIER();m->status_ready=0;u->available=1;
#if FELUCCA_GRAINSTORM_HOLD
   /* At most one packet predates a new action. The next request/publication
    * necessarily crosses the serialized consumer after that action. No retry. */
   if(u->hold_wait && !--u->hold_wait)u->hold_notice=0;
#if FELUCCA_GRAINSTORM_RELEASE
   if(u->release_wait && !--u->release_wait)u->release_notice=0;
#endif
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
   if(u->gesture_wait&&! --u->gesture_wait)u->gesture_notice=0;
#endif
  }
  if(!m->request&&!m->status_ready){G2_BARRIER();m->request=1;}
 }
 g2_send(m,u);
}
#endif
