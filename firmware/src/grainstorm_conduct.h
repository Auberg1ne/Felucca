/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_GRAINSTORM_CONDUCTING
#include "grainstorm_conduct_math.h"
#include "grainstorm_conduct_mailbox.h"
static struct {ge_ramp_t lane[4];uint16_t total,left;uint8_t id,phase,cancelling,domain;} ge;
static ge_mailbox_t ge_mail;
#if FELUCCA_GRAINSTORM_SEQUENCE
static uint8_t ge_c0_pending;
#endif
static uint8_t ge_base(unsigned k)
{return k==0?ga.config.energy:k==1?ga.config.motion:k==2?ga.config.chaos:ga.config.space;}
static unsigned ge_mask(void){return ge.id?GE_SPEC[ge.id-1].mask:0;}
static unsigned ge_value(unsigned k)
{return ge.id&&(ge_mask()>>k&1u)?ge.lane[k].value:ge_base(k);}
static void ge_space_edge(unsigned old)
{if(old&&!ge_value(3))gs_reset();}
static void ge_fence(void)
{
 unsigned old=ge_value(3);ge.id=ge.phase=ge.cancelling=ge.domain=0;ge.total=ge.left=0;
#if FELUCCA_GRAINSTORM_SEQUENCE
 ge_c0_pending=0;
#endif
 ge_mail_fence(&ge_mail);ge_space_edge(old);
}
static void ge_domain_lost(void){if(ge.domain||ge.id)ge_fence();}
static void ge_segment(unsigned n,int base)
{
 ge.total=ge.left=(uint16_t)n;unsigned mask=ge_mask();
 for(unsigned k=0;k<4;k++)if(mask>>k&1u)ge_ramp_set(&ge.lane[k],ge.lane[k].value,base?ge_base(k):GE_SPEC[ge.id-1].target[k],n);
}
static void ge_base_edit(unsigned old_space)
{
 if(ge.id&&ge.phase==GE_RETURN){
  unsigned changed=0,mask=ge_mask();for(unsigned k=0;k<4;k++)if((mask>>k&1u)&&ge.lane[k].target!=ge_base(k))changed=1;
  if(changed)ge_segment(ge.left,1); /* preserve the remaining deadline */
 }
 ge_space_edge(old_space);
}
static void ge_start(unsigned id)
{
 unsigned value[4];for(unsigned k=0;k<4;k++)value[k]=ge_value(k);
 ge.id=(uint8_t)id;ge.cancelling=0;for(unsigned k=0;k<4;k++)ge.lane[k].value=(uint8_t)value[k];
 const ge_spec_t*s=&GE_SPEC[id-1];ge.phase=s->attack?GE_ATTACK:GE_HOLD;ge_segment(s->attack,0);
 if(!s->attack)ge.total=ge.left=s->hold; /* immediate ENERGY-only BREAK */
}
#if FELUCCA_GRAINSTORM_SEQUENCE
/* Called only at the joined C0 score boundary, never by foreground. */
static void ge_c0_start(unsigned id)
{unsigned old=GE_SPACE;ge_start(id);ge_space_edge(old);ge_c0_pending=1;}
#endif
static int ge_cancel(void)
{
 if(!ge.id||ge.cancelling)return 0;
 ge.phase=GE_RETURN;ge.cancelling=1;ge_segment(GE_BLOCKS(250),1);return 1;
}
static void ge_tick(void)
{
 if(!ge.id)return;
 if(ge.phase!=GE_HOLD){unsigned mask=ge_mask();for(unsigned k=0;k<4;k++)if(mask>>k&1u)ge_ramp_step(&ge.lane[k],ge.total);}
 if(ge.left)--ge.left;
 if(ge.left)return;
 if(ge.phase==GE_ATTACK){ge.phase=GE_HOLD;ge.total=ge.left=GE_SPEC[ge.id-1].hold;}
 else if(ge.phase==GE_HOLD){ge.phase=GE_RETURN;ge_segment(GE_SPEC[ge.id-1].ret,1);}
 else {ge.id=ge.phase=ge.cancelling=0;ge.total=0;}
}
static void ge_block(unsigned valid,unsigned tick,uint32_t stop,uint32_t ack)
{
 unsigned old=ge_value(3),changed=0;
#if FELUCCA_GRAINSTORM_SEQUENCE
 changed=ge_c0_pending;ge_c0_pending=0;
#endif
 if(!valid)ge_domain_lost();else ge.domain=1;
 ge_packet_t p;unsigned cmd=ge_mail_take(&ge_mail,&p,stop,ack);
 if(cmd){
  if(!valid||!tick)ge_mail.result=GE_BLOCKED;
  else if(cmd==GE_TRIGGER_COMMAND){ge_start(p.id);changed=1;ge_mail.result=GE_ACCEPTED;}
  else {changed=(unsigned)ge_cancel();ge_mail.result=GE_CANCELLED;}
 }
 if(valid&&tick&&!changed)ge_tick();
 ge_space_edge(old);
}
static uint32_t ge_status(void)
{return ge.id|((uint32_t)ge.phase<<4)|((uint32_t)ge.cancelling<<6)|(ge_mail.result<<8)|((uint32_t)(ge_mail.ready||ge_mail.cancel_req!=ge_mail.cancel_ack)<<12);}
#endif
