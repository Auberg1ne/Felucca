/* SPDX-License-Identifier: GPL-3.0-only */
#define FELUCCA_GRAINSTORM_SEQUENCE 1
#define FELUCCA_GRAINSTORM_MORPH 1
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
static gy_step_t pattern(unsigned v)
{unsigned action=v%5;return (gy_step_t){action,action==GY_GESTURE?1+v%6:action==GY_MORPH||action==GY_RECALL?v&3:0,action==GY_MORPH?(v+1)&3:0,v%6};}
static void*consume(void*x)
{
 (void)x;unsigned seq=0,active=0,mode=0,result=GB_OK;gy_step_t score[8]={{0}};
 for(;;){g2_packet_t p;unsigned cmd=g2_take(&m,&p);
  if(cmd==G2_MEMORY){
   seq=p.memory_seq;assert(p.memory_command==GB_SCORE_EDIT+seq%4);assert(p.memory_slot==(p.memory_command==GB_SCORE_EDIT?seq&7u:0));
   assert(p.morph_argument==(p.memory_command==GB_SCORE_EDIT?gy_pack(pattern(seq)):p.memory_command==GB_SCORE_MODE?seq&1u:0));result=GB_STALE;
   if(p.memory_generation==m.memory_generation){result=GB_OK;if(p.memory_command==GB_SCORE_EDIT)score[p.memory_slot]=gy_unpack(p.morph_argument);if(p.memory_command==GB_SCORE_MODE)mode=p.morph_argument;if(p.memory_command==GB_SCORE_START)active=1;if(p.memory_command==GB_SCORE_STOP)active=0;}
  }
  if(cmd==G2_STOP){active=0;if(m.memory_generation!=UINT32_MAX)m.memory_generation++;}
  g2_status_t s={0};s.config.duration=FS/4;s.config.mask=15;s.config.energy=seq&127;s.memory_seq=seq;s.memory_generation=m.memory_generation;s.memory=15|(result<<4);s.stop_ack=m.stop_ack;s.attempts=seq;s.accepted=seq^0xa55aa55au;s.sequence=active|(mode<<4);for(unsigned i=0;i<8;i++)s.score[i]=score[i];
  g2_status_publish(&m,&s);if(done&&!m.ready&&m.stop_req==m.stop_ack)break;sched_yield();
 }return 0;
}
int main(void)
{
 g2_init(&u);g2_play(&u);assert(u.play);u.play=u.dirty=0;ga_config_t before=u.desired;gb_edits(&u,&before);assert(gb_send(&m,&u,0,0)==GB_INVALID);assert(u.desired.duration==FS/4);u.view.memory_seq=1;u.view.memory=GB_OK<<4;u.memory_pending=1;u.sequence_transaction=1;gb_reconcile(&u);assert(u.desired.duration==FS/4);
 m.memory_generation=2;u.view.memory_generation=1;assert(gx_send(&m,&u,GB_SCORE_EDIT,0,gy_pack(pattern(0)))==GB_STALE&&!m.ready);u.view.memory_generation=2;
 u.memory_next=UINT32_MAX;assert(gx_send(&m,&u,GB_SCORE_START,0,0)==GB_EXHAUSTED);u.memory_next=0;m.memory_generation=UINT32_MAX;assert(gx_send(&m,&u,GB_SCORE_STOP,0,0)==GB_EXHAUSTED);
 memset(&m,0,sizeof m);memset(&u,0,sizeof u);g2_init(&u);pthread_t t;assert(!pthread_create(&t,0,consume,0));unsigned accepted=0,stale=0;
 for(unsigned n=0;n<100000;n++){
  if(!u.memory_pending&&!u.morph_stop&&!m.ready&&!u.dirty&&m.stop_req==m.stop_ack){unsigned v=u.memory_next+1,command=GB_SCORE_EDIT+v%4,slot=command==GB_SCORE_EDIT?v&7u:0,arg=command==GB_SCORE_EDIT?gy_pack(pattern(v)):command==GB_SCORE_MODE?v&1u:0;unsigned result=gx_send(&m,&u,command,slot,arg);assert(result==GB_NONE||result==GB_STALE);accepted+=result==GB_NONE;stale+=result==GB_STALE;}
  if(!(n%113))g2_stop(&m,&u);
  g2_poll(&m,&u,n*100u);if(u.available){assert(u.view.accepted==(u.view.attempts^0xa55aa55au));for(unsigned i=0;i<8;i++)assert(gy_shape(u.view.score[i]));}sched_yield();
 }
 for(unsigned n=100000;u.memory_pending||u.morph_stop||m.ready||u.dirty||m.stop_req!=m.stop_ack;n++){g2_poll(&m,&u,n*100u);sched_yield();}
 done=1;assert(!pthread_join(t,0));assert(accepted);printf("SEQUENCE SPSC100000 concurrent actions, coherent score/receipt, generation-bound edits, cold defaults, BUSY, STOP and saturation PASS accepted=%u stale=%u\n",accepted,stale);return 0;
}
