/* SPDX-License-Identifier: GPL-3.0-only */
#define FELUCCA_GRAINSTORM_MEMORY 1
#define FELUCCA_GRAINSTORM_MORPH 1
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
 (void)x;unsigned seq=0,serial=0,active=0;ga_config_t c={.duration=FS,.mask=15};
 for(;;){g2_packet_t p;unsigned cmd=g2_take(&m,&p);
  if(cmd==G2_MEMORY){assert(p.memory_seq);unsigned v=p.memory_seq;assert(p.memory_command==GB_MORPH_START+v%3);assert(p.memory_slot==(p.memory_command==GB_MORPH_EDIT?v%26:v&3));
   assert(p.morph_argument==(p.memory_command==GB_MORPH_START?((v+1)&3)|((v%6)<<2):p.memory_command==GB_MORPH_EDIT?(uint16_t)(v&1?7:-7):0));seq=p.memory_seq;active=p.memory_command==GB_MORPH_START;c.energy=(uint8_t)(seq&127);c.space=(uint8_t)((seq*7)&127);}
  if(cmd==G2_CONFIG)c=p.config;
  if(cmd==G2_STOP){active=0;if(m.memory_generation!=UINT32_MAX)m.memory_generation++;}
  g2_status_t s={0};s.config=c;s.serial=++serial;s.memory_seq=seq;s.memory_generation=m.memory_generation;s.memory=15|(GB_OK<<4);s.stop_ack=m.stop_ack;s.attempts=seq;s.accepted=seq^0x55aa55aau;s.morph=active|((seq&3u)<<1);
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
 /* A pre-STOP status with a reused toggle cannot restore stale base. */
 memset(&m,0,sizeof m);memset(&u,0,sizeof u);g2_init(&u);u.morph_context=1;u.desired.energy=5;g2_stop(&m,&u);g2_packet_t drop;assert(g2_take(&m,&drop)==G2_STOP);
 m.status_ready=1;m.status.stop_ack=m.stop_ack;m.status.morph=1;m.status.config=u.desired;g2_poll(&m,&u,0);assert(u.morph_stop&&u.morph_stop_wait==1&&!m.ready);
 m.status_ready=1;m.request=0;m.status.morph=0;m.status.config.energy=81;g2_poll(&m,&u,100);assert(!u.morph_stop&&!u.morph_context&&!u.dirty&&u.desired.energy==81&&!m.ready);
 u.morph_context=1;g2_play(&u);g2_send(&m,&u);assert(m.packet.morph_argument==UINT32_C(0x80000000));assert(g2_take(&m,&drop)==G2_PLAY);u.morph_context=0;
 memset(&m,0,sizeof m);memset(&u,0,sizeof u);g2_init(&u);
 /* A refused command may be acknowledged on MORPH's completion frame. */
 u.morph_context=1;u.memory_pending=1;u.memory_generation=0;u.desired.energy=5;g2_play(&u);m.status_ready=1;m.status.memory_seq=1;m.status.memory=GB_BUSY<<4;m.status.morph=0;m.status.config=u.desired;m.status.config.energy=81;g2_poll(&m,&u,0);assert(!u.memory_pending&&!u.morph_context&&m.ready&&m.packet.config.energy==81);assert(g2_take(&m,&drop)==G2_PLAY);
 memset(&m,0,sizeof m);memset(&u,0,sizeof u);g2_init(&u);
 pthread_t t;assert(!pthread_create(&t,0,consume,0));unsigned accepted=0;
 for(unsigned n=0;n<100000;n++){
  if(!u.memory_pending&&!u.morph_stop&&!m.ready&&!u.dirty&&m.stop_req==m.stop_ack){unsigned v=u.memory_next+1,command=GB_MORPH_START+v%3,slot=command==GB_MORPH_EDIT?v%26:v&3,arg=command==GB_MORPH_START?((v+1)&3)|((v%6)<<2):command==GB_MORPH_EDIT?(uint16_t)(v&1?7:-7):0;
   unsigned result=gx_send(&m,&u,command,slot,arg);assert(result==GB_NONE);accepted++;if(!(n%7)){ga_config_t before=u.desired;u.desired.energy=117;gb_edits(&u,&before);u.dirty=1;}}
  if(!(n%113))g2_stop(&m,&u);
  g2_poll(&m,&u,n*100u);if(u.available)assert(u.view.accepted==(u.view.attempts^0x55aa55aau));sched_yield();
 }
 for(unsigned n=100000;u.memory_pending||m.ready||u.dirty||u.morph_stop||m.stop_req!=m.stop_ack;n++){g2_poll(&m,&u,n*100u);if(u.available)assert(u.view.accepted==(u.view.attempts^0x55aa55aau));sched_yield();}
 done=1;assert(!pthread_join(t,0));assert(accepted);printf("MORPH SPSC100000 concurrent actions, coherent acknowledgment/reconciliation, STOP, edits, BUSY, saturation PASS accepted=%u\n",accepted);return 0;
}
