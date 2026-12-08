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
#if FELUCCA_GRAINSTORM_SEQUENCE
#include "grainstorm_sequence_format.h"
#endif
#define G2_BARRIER() __asm__ volatile("" ::: "memory")
enum {GB_CAPTURE=1,GB_RECALL,GB_CLEAR,GB_MORPH_START,GB_MORPH_CANCEL,GB_MORPH_EDIT,GB_SCORE_EDIT,GB_SCORE_MODE,GB_SCORE_START,GB_SCORE_STOP};
enum {GB_NONE,GB_OK,GB_EMPTY,GB_INVALID,GB_BLOCKED,GB_STALE,GB_BUSY,GB_EXHAUSTED};
typedef struct {ga_config_t config;uint32_t play,epoch;
#if FELUCCA_GRAINSTORM_MEMORY
 uint32_t memory_seq,memory_generation;uint8_t memory_command,memory_slot;
#if FELUCCA_GRAINSTORM_MORPH
 uint32_t morph_argument;
#endif
#endif
} g2_packet_t;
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
#if FELUCCA_GRAINSTORM_MEMORY
 uint32_t memory_seq,memory_generation,memory; /* ack/result/validity, no slot contents */
#endif
#if FELUCCA_GRAINSTORM_MORPH
 uint32_t morph; /* active and latched endpoints/duration, never control-rate progress */
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
 gy_step_t score[8];uint32_t sequence,sequence_step;
#endif
} g2_status_t;
typedef struct {
 g2_flag_t ready,stop_req,stop_ack,request,status_ready;
#if FELUCCA_GRAINSTORM_MEMORY
 g2_flag_t memory_generation;
#endif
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
#if FELUCCA_GRAINSTORM_MEMORY
 uint32_t memory_next,memory_pending,memory_generation,memory_edits;
 uint8_t memory_selection,memory_notice,memory_clear;
#endif
#if FELUCCA_GRAINSTORM_MORPH
 uint8_t morph_from,morph_to,morph_duration,morph_context,morph_stop,morph_stop_wait;
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
 uint8_t sequence_selection,sequence_transaction;
#endif
} g2_foreground_t;
enum {G2_NONE,G2_CONFIG,G2_PLAY,G2_STOP,G2_MEMORY};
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
#if FELUCCA_GRAINSTORM_MORPH
 u->morph_to=1;u->morph_duration=3; /* eight seconds */
#endif
}
static void g2_stop(g2_mailbox_t*m,g2_foreground_t*u)
{
#if FELUCCA_GRAINSTORM_MEMORY
 u->memory_clear=0;
#endif
 g2_init(u);u->play=0;u->dirty=1; /* resend complete desired config after STOP */
 uint32_t req=m->stop_req,ack=m->stop_ack;
 if(req==ack){G2_BARRIER();m->stop_req=req^1u;}
#if FELUCCA_GRAINSTORM_MORPH
 if(u->morph_context){u->morph_stop=(uint8_t)(2u|m->stop_req);u->morph_stop_wait=2;u->dirty=0;}
#endif
}
static void g2_play(g2_foreground_t*u)
{g2_init(u);u->play=1;u->dirty=1;}
static void g2_send(g2_mailbox_t*m,g2_foreground_t*u)
{
#if FELUCCA_GRAINSTORM_MEMORY
 if(u->memory_pending)return;
#if FELUCCA_GRAINSTORM_MORPH
 if(u->morph_stop)return;
#endif
#endif
 if(m->ready||m->stop_req!=m->stop_ack||(!u->dirty&&!u->play))return;
 G2_BARRIER();m->packet=(g2_packet_t){u->desired,u->play,m->stop_req
#if FELUCCA_GRAINSTORM_MEMORY
 ,0,0,0,0
#if FELUCCA_GRAINSTORM_MORPH
 ,0
#endif
#endif
 };
#if FELUCCA_GRAINSTORM_MORPH
 if(u->play&&u->morph_context)m->packet.morph_argument=UINT32_C(0x80000000); /* C0 current-base PLAY */
#endif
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
#if FELUCCA_GRAINSTORM_MEMORY
 if(p->memory_command)return G2_MEMORY;
#endif
 return p->play?G2_PLAY:G2_CONFIG;
}
static void g2_status_publish(g2_mailbox_t*m,const g2_status_t*s)
{
 if(m->request!=1||m->status_ready)return;
 G2_BARRIER();m->status=*s;G2_BARRIER();m->request=0;m->status_ready=1;
}
#if FELUCCA_GRAINSTORM_MEMORY
/* Foreground only: preserve every explicitly changed byte, with duration atomic.
 * Padding is never an edit. Includes edit-and-return-to-original actions. */
static void gb_edits(g2_foreground_t*u,const ga_config_t*before)
{
 if(!u->memory_pending)return;
 if(before->duration!=u->desired.duration)u->memory_edits|=15u;
 const uint8_t*a=(const uint8_t*)before,*b=(const uint8_t*)&u->desired;
 for(unsigned k=4;k<=__builtin_offsetof(ga_config_t,space);k++)if(a[k]!=b[k])u->memory_edits|=1u<<k;
}
#if FELUCCA_GRAINSTORM_MORPH
static unsigned gx_send(g2_mailbox_t*m,g2_foreground_t*u,unsigned command,unsigned slot,uint32_t argument)
#else
static unsigned gb_send(g2_mailbox_t*m,g2_foreground_t*u,unsigned command,unsigned slot)
#endif
{
#if FELUCCA_GRAINSTORM_MORPH
#if FELUCCA_GRAINSTORM_SEQUENCE
 g2_init(u);if(command<GB_CAPTURE||command>GB_SCORE_STOP||slot>(command==GB_MORPH_EDIT?25u:command==GB_SCORE_EDIT?7u:3u))return GB_INVALID;
#else
 g2_init(u);if(command<GB_CAPTURE||command>GB_MORPH_EDIT||slot>(command==GB_MORPH_EDIT?25u:3u))return GB_INVALID;
#endif
#else
 g2_init(u);if(slot>3||command<GB_CAPTURE||command>GB_CLEAR)return GB_INVALID;
#endif
 if(u->memory_next==UINT32_MAX||m->memory_generation==UINT32_MAX)return GB_EXHAUSTED;
#if FELUCCA_GRAINSTORM_MORPH
 if(u->morph_stop)return GB_BUSY;
#endif
 if(u->memory_pending||m->ready||u->dirty||u->play||m->stop_req!=m->stop_ack)return GB_BUSY;
 uint32_t generation=m->memory_generation;G2_BARRIER();
#if FELUCCA_GRAINSTORM_SEQUENCE
 if(command>=GB_SCORE_EDIT&&command!=GB_SCORE_STOP){
  generation=u->view.memory_generation;if(generation!=m->memory_generation)return GB_STALE;
 }
#endif
 g2_packet_t p={0};p.epoch=m->stop_req;p.memory_generation=generation;
 p.memory_seq=++u->memory_next;p.memory_command=(uint8_t)command;p.memory_slot=(uint8_t)slot;
#if FELUCCA_GRAINSTORM_MORPH
 p.morph_argument=argument;
#endif
 u->memory_pending=p.memory_seq;u->memory_generation=generation;u->memory_edits=0;
#if FELUCCA_GRAINSTORM_SEQUENCE
 u->sequence_transaction=(uint8_t)(command>=GB_SCORE_EDIT);
 if(command==GB_SCORE_START)u->morph_context=1; /* possible automatic base writer */
#endif
 m->packet=p;G2_BARRIER();m->ready=1;return GB_NONE; /* publication, not confirmation */
}
#if FELUCCA_GRAINSTORM_MORPH
static unsigned gb_send(g2_mailbox_t*m,g2_foreground_t*u,unsigned command,unsigned slot)
{return gx_send(m,u,command,slot,0);}
#endif
static void gb_reconcile(g2_foreground_t*u)
{
 if(!u->memory_pending)return;
 if(u->view.memory_seq!=u->memory_pending&&u->view.memory_generation<=u->memory_generation)return;
 unsigned result=u->view.memory_seq==u->memory_pending?(u->view.memory>>4&15u):GB_STALE;
 if((result==GB_OK||u->view.memory_generation!=u->memory_generation)
#if FELUCCA_GRAINSTORM_SEQUENCE
    &&(!u->sequence_transaction||u->view.config.duration)
#endif
 ){
  ga_config_t next=u->view.config;uint8_t*a=(uint8_t*)&next,*b=(uint8_t*)&u->desired;
  for(unsigned k=0;k<=__builtin_offsetof(ga_config_t,space);k++)if(u->memory_edits>>k&1u)a[k]=b[k];
  u->desired=next;u->dirty=u->memory_edits!=0;
 }
#if FELUCCA_GRAINSTORM_SEQUENCE
 u->sequence_transaction=0;
#endif
 u->memory_pending=0;u->memory_notice=(uint8_t)result;u->memory_clear=0;
}
#endif
static void g2_poll(g2_mailbox_t*m,g2_foreground_t*u,uint32_t now)
{
 g2_init(u);
 if(!u->started||now-u->poll_ms>=100u){
  u->started=1;u->poll_ms=now;
  if(m->status_ready==1){
   G2_BARRIER();u->view=m->status;G2_BARRIER();m->status_ready=0;u->available=1;
#if FELUCCA_GRAINSTORM_MEMORY
   gb_reconcile(u);
#if FELUCCA_GRAINSTORM_MORPH
#if FELUCCA_GRAINSTORM_SEQUENCE
   unsigned automatic=(u->view.morph|u->view.sequence)&1u;
#else
#define automatic (u->view.morph&1u)
#endif
   if(u->morph_stop){
    /* One buffered packet can predate STOP, including toggle reuse. A second
     * matching publication must follow the joined consumer and a fresh request. */
    if(m->stop_req==m->stop_ack&&u->view.stop_ack==(u->morph_stop&1u)&&u->morph_stop_wait)--u->morph_stop_wait;
    if(!u->morph_stop_wait&&!u->memory_pending&&!automatic){
     u->desired=u->view.config;u->dirty=u->play;u->morph_stop=0;u->morph_context=0;
    }
   }else if(!u->memory_pending){
    /* During possible MORPH, dirty+PLAY contains no accepted absolute
     * base edits: those use acknowledged deltas. Keep a queued explicit PLAY
     * current even if MORPH completed while another command was refused. */
    if((u->morph_context||automatic)&&(!u->dirty||u->play))u->desired=u->view.config;
    u->morph_context=(uint8_t)automatic;
   }
#endif
#endif
#if !FELUCCA_GRAINSTORM_SEQUENCE
#undef automatic
#endif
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
