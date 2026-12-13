/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
static unsigned calls, fail_at, failure, polls, waits, bytes, selected, closed;
static uint8_t sent[3];
static int step(void){ ++calls; return calls==fail_at; }
static unsigned reenter;
static void interrupt_hook(void);
static int select_bus(unsigned rtc){selected=rtc+1;if(reenter)interrupt_hook();return step()?0:1;}
static int start_byte(uint8_t v){if(bytes<3)sent[bytes++]=v;polls=0;return step()?0:1;}
static int poll_byte(void){if(step())return failure==1?0:-1;return ++polls>waits?1:0;}
static int finish_byte(uint8_t *p){*p=0;return step()?0:1;}
static int close_bus(void){closed++;return step()?0:1;}
#define FCP_SELECT(r) select_bus(r)
#define FCP_START(b) start_byte(b)
#define FCP_POLL() poll_byte()
#define FCP_FINISH(p) finish_byte(p)
#define FCP_CLOSE() close_bus()
#include "../firmware/hal/fm1_checked_p33.h"
static fcp_state_t *interrupted_state;
static void interrupt_hook(void){uint8_t ignored=0;reenter=0;
 assert(!fcp_transaction(interrupted_state,4,0x80,0,3,&ignored));}
static unsigned long checks;
#define Q(x) do{++checks;assert(x);}while(0)
__attribute__((noinline,section(".ram_text")))
int checked_p33_leaf(fcp_state_t *s,unsigned op,uint32_t a,uint32_t budget,uint8_t *r)
{return fcp_transaction(s,op,a,0xa5,budget,r);}
static void reset(unsigned at,unsigned delay){calls=0;fail_at=at;waits=delay;polls=bytes=selected=closed=0;}
int main(void){
 for(unsigned op=0;op<5;op++)for(unsigned rtc=0;rtc<2;rtc++)for(unsigned addr=0;addr<1024;addr+=17){
  fcp_state_t s={0};uint8_t out=0x77;reset(0,2);
  Q(checked_p33_leaf(&s,op,addr|(rtc<<15),3,&out));
  Q(!s.fault&&!s.active&&out==0&&closed==1&&bytes==3&&selected==rtc+1);
  Q(sent[0]==(uint8_t)((op<<5)|(addr>>8))&&sent[1]==(uint8_t)addr&&sent[2]==(op==4?0x5e:0xa5));
  unsigned total=calls;
  for(unsigned at=1;at<=total;at++){
   s=(fcp_state_t){0};out=0x77;reset(at,2);failure=0;
   Q(!checked_p33_leaf(&s,op,addr|(rtc<<15),3,&out));Q(s.fault&&out==0x77);
   unsigned before=calls;Q(!checked_p33_leaf(&s,op,addr,3,&out)&&calls==before);
  }
 }
 /* Never completing, invalid/stale completion, partial response and closure
  * are injected at the same checked boundaries; no failure publishes zero. */
 for(unsigned delay=3;delay<20;delay++){
  fcp_state_t s={0};uint8_t out=0x77;reset(0,delay);
  Q(!checked_p33_leaf(&s,4,0x80,3,&out));Q(s.fault==FCP_TIMEOUT&&out==0x77&&calls==5);
 }
 for(unsigned kind=0;kind<5;kind++){
  fcp_state_t s={0};uint8_t out=0x77;reset(0,0);
  if(kind==0)s.active=1;
  Q(!fcp_transaction(&s,kind==1?5:4,kind==2?0x400:0x80,0,kind==3?0:3,kind==4?0:&out));
  Q(s.fault==FCP_ORDER&&calls==0&&out==0x77);
 }
 fcp_state_t interrupted={0};uint8_t unchanged=0x77;reset(0,0);
 interrupted_state=&interrupted;reenter=1;
 Q(!checked_p33_leaf(&interrupted,4,0x80,3,&unchanged));
 Q(interrupted.fault==FCP_ORDER&&unchanged==0x77&&bytes==0&&closed==0);
 Q(sizeof(fcp_state_t)==2);
 printf("Checked P33/SFR: %lu checks; abstract adapter only; no MMIO\n",checks);
}
