/* SPDX-License-Identifier: GPL-3.0-only */
#define FELUCCA_GRAINSTORM_HOLD 1
#define FELUCCA_GRAINSTORM_RELEASE 1
#define G2_HELPER_TEST 1
#define FELUCCA_GRAINSTORM_CONDUCTING 1
#define FELUCCA_GRAINSTORM_SPACE 1
#define FELUCCA_GRAINSTORM_CHAOS 1
#define FELUCCA_GRAINSTORM_MOTION 1
#define FELUCCA_GRAINSTORM_CONDUCTOR 1
#define FELUCCA_GRAINSTORM_COUNTERPOINT 1
#define G2_HOST_ATOMICS 1
#define FS 44100u
#include <stdint.h>
#include <assert.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>
typedef struct {uint32_t duration;uint8_t mask,energy,target[4],link[4],relation[4];int8_t interval[4];uint8_t focus[4],motion,chaos,space;} ga_config_t;
#include "../firmware/src/grainstorm_mailbox.h"
static g2_mailbox_t m;
static g2_foreground_t u;
static _Atomic unsigned done,plays,stops,packets;
static ga_config_t pattern(unsigned n)
{ga_config_t c={32+n,0,0,{0},{0},{0},{0},{0},0,0,0};c.mask=c.duration&15;c.motion=(c.duration*13u)%128;c.chaos=(c.duration*29u)%128;c.space=(c.duration*41u)%128;c.energy=c.duration&127;for(unsigned i=0;i<4;i++){c.target[i]=(c.duration+i)&3;c.link[i]=(c.duration+i)&127;c.relation[i]=(c.duration+i)%3;c.interval[i]=(int8_t)((c.duration+i)%49)-24;c.focus[i]=(c.duration+i*7)%128;}return c;}
static void consistent(const ga_config_t*c)
{ga_config_t expected=pattern(c->duration-32);assert(c->mask==expected.mask&&c->energy==expected.energy&&c->motion==expected.motion&&c->chaos==expected.chaos&&c->space==expected.space);for(unsigned i=0;i<4;i++)assert(c->target[i]==expected.target[i]&&c->link[i]==expected.link[i]&&c->relation[i]==expected.relation[i]&&c->interval[i]==expected.interval[i]&&c->focus[i]==expected.focus[i]);}
static void *consumer(void*x)
{
 (void)x;unsigned serial=0;
 for(;;){
  g2_packet_t p;unsigned cmd=g2_take(&m,&p);
  if(cmd==G2_PLAY||cmd==G2_CONFIG){consistent(&p.config);packets++;if(cmd==G2_PLAY)plays++;}
  if(cmd==G2_STOP)stops++;
  g2_status_t s={pattern(serial),serial%6,serial%3,serial,serial*3,serial*7,serial,serial,m.stop_ack,serial^0xa55aa55au,serial^0x5aa55aa5u,serial^0x12345678u};g2_status_publish(&m,&s);serial++;
  if(done&&m.stop_req==m.stop_ack&&!m.ready)break;
  sched_yield();
 }
 return 0;
}
int main(void)
{
 assert(atomic_is_lock_free(&m.ready));g2_packet_t p;
 /* The first unread packet may predate the UI action; only the second delivery
  * is guaranteed to follow its newly requested C0 publication. */
 u.hold_notice=1;u.hold_wait=2;u.release_notice=1;u.release_wait=2;m.status_ready=1;m.status.hold=0;
 g2_poll(&m,&u,0);assert(u.hold_wait==1&&u.hold_notice==1&&u.release_wait==1&&u.release_notice==1);
 m.status_ready=1;m.request=0;m.status.hold=1;g2_poll(&m,&u,100);
 assert(!u.hold_wait&&!u.hold_notice&&u.view.hold==1&&!u.release_wait&&!u.release_notice);
 memset(&m,0,sizeof m);memset(&u,0,sizeof u);
 g2_init(&u);u.desired=pattern(1);g2_play(&u);g2_send(&m,&u);assert(m.ready);
 u.desired=pattern(2);u.dirty=1;g2_send(&m,&u);assert(m.packet.config.duration==33);
 assert(g2_take(&m,&p)==G2_PLAY&&p.config.duration==33);g2_send(&m,&u);assert(g2_take(&m,&p)==G2_CONFIG&&p.config.duration==34);
 g2_play(&u);g2_send(&m,&u);g2_stop(&m,&u);g2_stop(&m,&u);assert(g2_take(&m,&p)==G2_STOP&&!m.ready);g2_send(&m,&u);assert(g2_take(&m,&p)==G2_CONFIG);assert(g2_take(&m,&p)==G2_NONE);
 for(unsigned i=0;i<100000;i++){
  g2_play(&u);g2_send(&m,&u);g2_stop(&m,&u);assert(g2_take(&m,&p)==G2_STOP);assert(!m.ready&&m.stop_req==m.stop_ack);g2_send(&m,&u);assert(g2_take(&m,&p)==G2_CONFIG);assert(!u.play);
 }
 m.packet=(g2_packet_t){pattern(3),2,0};m.ready=1;assert(g2_take(&m,&p)==G2_NONE);
 m.packet=(g2_packet_t){pattern(3),1,m.stop_req^1};m.ready=1;assert(g2_take(&m,&p)==G2_NONE);
 memset(&m,0,sizeof m);memset(&u,0,sizeof u);g2_poll(&m,&u,UINT32_MAX-10);uint32_t last=u.poll_ms;g2_poll(&m,&u,5);assert(u.poll_ms==last);g2_poll(&m,&u,1000);assert(u.poll_ms==1000);
 memset(&m,0,sizeof m);memset(&u,0,sizeof u);pthread_t th;assert(!pthread_create(&th,0,consumer,0));
 for(unsigned n=1;n<=100000;n++){
  g2_init(&u);u.desired=pattern(n);u.dirty=1;
  if(n%7==0)g2_stop(&m,&u);else if(n%5==0)g2_play(&u);
  g2_poll(&m,&u,n*100u);
  if(u.available){consistent(&u.view.config);assert(u.view.owner==u.view.serial%3&&u.view.state==u.view.serial%6&&u.view.failures==u.view.serial&&u.view.attempts==u.view.serial*3&&u.view.accepted==u.view.serial*7&&u.view.hold==(u.view.serial^0xa55aa55au)&&u.view.release==(u.view.serial^0x5aa55aa5u)&&u.view.conduct==(u.view.serial^0x12345678u));}
  sched_yield();
 }
 g2_stop(&m,&u);done=1;assert(!pthread_join(th,0));assert(m.stop_req==m.stop_ack&&!m.ready);
 printf("P5 conducting extended coherent snapshot: 100000 STOP-toggle cycles +100000 concurrent edits; coherent packets/status; bounded coalescing; no stale PLAY; packet=%zu mailbox=%zu foreground=%zu\n",sizeof(g2_packet_t),sizeof m,sizeof u);
}
