/* SPDX-License-Identifier: GPL-3.0-only */
#define FELUCCA_GRAINSTORM_MEMORY 1
#define FELUCCA_GRAINSTORM_HOLD 1
#define FELUCCA_GRAINSTORM_RELEASE 1
#define FELUCCA_GRAINSTORM_CONDUCTING 1
#define FELUCCA_GRAINSTORM_COUNTERPOINT 1
#define FELUCCA_GRAINSTORM_CONDUCTOR 1
#define FELUCCA_GRAINSTORM_MOTION 1
#define FELUCCA_GRAINSTORM_CHAOS 1
#define FELUCCA_GRAINSTORM_SPACE 1
#define G2_HELPER_TEST 1
#define G2_HOST_ATOMICS 1
#define FS 44100u
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <sched.h>
typedef struct {uint32_t duration;uint8_t mask,energy,target[4],link[4],relation[4];int8_t interval[4];uint8_t focus[4],motion,chaos,space;} ga_config_t;
#include "../firmware/src/grainstorm_mailbox.h"
static g2_mailbox_t m;static g2_foreground_t u;static _Atomic unsigned done;
static void*consume(void*x)
{
 (void)x;unsigned seq=0,serial=0;ga_config_t c={.duration=FS,.mask=15};
 for(;;){g2_packet_t p;unsigned cmd=g2_take(&m,&p);
  if(cmd==G2_MEMORY){assert(p.memory_seq&&p.memory_slot<4&&p.memory_command<=3);seq=p.memory_seq;c.energy=(uint8_t)(seq&127);c.space=(uint8_t)((seq*7)&127);}
  if(cmd==G2_CONFIG)c=p.config;
  if(cmd==G2_STOP&&m.memory_generation!=UINT32_MAX)m.memory_generation++;
  g2_status_t s={0};s.config=c;s.serial=++serial;s.memory_seq=seq;s.memory_generation=m.memory_generation;s.memory=15|(GB_OK<<4);s.stop_ack=m.stop_ack;
  g2_status_publish(&m,&s);if(done&&!m.ready&&m.stop_req==m.stop_ack)break;sched_yield();
 }return 0;
}
int main(void)
{
 g2_init(&u);g2_play(&u);assert(u.play);u.play=0;u.dirty=1;assert(gb_send(&m,&u,1,0)==GB_BUSY);u.dirty=0;
 assert(gb_send(&m,&u,1,4)==GB_INVALID);u.memory_next=UINT32_MAX;assert(gb_send(&m,&u,1,0)==GB_EXHAUSTED);u.memory_next=0;
 /* A buffered snapshot older than publication is not a cancellation receipt. */
 m.memory_generation=9;assert(gb_send(&m,&u,1,0)==GB_NONE);u.view.memory_generation=8;u.view.memory_seq=0;gb_reconcile(&u);assert(u.memory_pending);
 u.view.memory_generation=10;gb_reconcile(&u);assert(!u.memory_pending&&u.memory_notice==GB_STALE);m.ready=0;u.dirty=0;m.memory_generation=10;
 pthread_t t;assert(!pthread_create(&t,0,consume,0));unsigned accepted=0;
 for(unsigned n=0;n<100000;n++){
  if(!u.memory_pending&&!m.ready&&!u.dirty&&m.stop_req==m.stop_ack){unsigned result=gb_send(&m,&u,1+n%3,n&3);assert(result==GB_NONE);accepted++;if(!(n%7)){ga_config_t before=u.desired;u.desired.energy=117;gb_edits(&u,&before);u.dirty=1;}}
  if(!(n%113))g2_stop(&m,&u);
  g2_poll(&m,&u,n*100u);sched_yield();
 }
 for(unsigned n=100000;u.memory_pending||m.ready||u.dirty||m.stop_req!=m.stop_ack;n++){g2_poll(&m,&u,n*100u);sched_yield();}
 done=1;assert(!pthread_join(t,0));assert(accepted);printf("MEMORY SPSC100000 concurrent actions, coherent acknowledgment/reconciliation, STOP, edits, BUSY, saturation PASS accepted=%u\n",accepted);return 0;
}
