/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_GRAINSTORM_ALPHA
#include "grainstorm_mailbox.h"
static g2_mailbox_t g2_mailbox;
static g2_foreground_t g2_ui;
static uint32_t g2_serial;
#if FELUCCA_GRAINSTORM_HOLD
/* Single foreground producer; publication is never activation confirmation. */
static int gh_request_on(void){return gh_send_on(&gh_mail,g2_mailbox.stop_req,g2_mailbox.stop_ack);}
static void gh_request_off(void){gh_send_off(&gh_mail);}
#endif
#if FELUCCA_GRAINSTORM_RELEASE
static int gp_request_on(void){return gh_send_on(&gp_mail,g2_mailbox.stop_req,g2_mailbox.stop_ack);}
static void gp_request_off(void){gh_send_off(&gp_mail);}
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
static unsigned ge_request_trigger(unsigned id){return ge_mail_trigger(&ge_mail,id,g2_mailbox.stop_req,g2_mailbox.stop_ack);}
static unsigned ge_request_cancel(void){return ge_mail_cancel(&ge_mail);}
static void ge_control(unsigned valid,unsigned tick){ge_block(valid,tick,g2_mailbox.stop_req,g2_mailbox.stop_ack);}
#endif
#if FELUCCA_GRAINSTORM_MEMORY
#include "grainstorm_memory.h"
#endif
static void g2_consume(void)
{
 g2_packet_t p;unsigned command=g2_take(&g2_mailbox,&p);
 if(SM_BLOCKED()&&command!=G2_STOP)return; /* consume refused packets, never retain stale PLAY */
 if(command==G2_STOP)ga_stop();
#if FELUCCA_GRAINSTORM_MEMORY
 else if(command==G2_MEMORY)gb_consume(&p);
#endif
#if FELUCCA_GRAINSTORM_MORPH
 else if(command==G2_PLAY&&p.morph_argument==UINT32_C(0x80000000))ga_play();
#endif
 else if(command==G2_CONFIG||command==G2_PLAY){if(ga_configure(&p.config)&&command==G2_PLAY)ga_play();}
}
static void g2_publish(void)
{
 if(g2_mailbox.request!=1||g2_mailbox.status_ready)return;
 ga_count(&g2_serial);
 g2_status_t s={ga.config,ga.state,ow_state.state,ga.failures,ga.attempts,ga.accepted,fm1_ms,g2_serial,g2_mailbox.stop_ack
#if FELUCCA_GRAINSTORM_HOLD
 ,0
#endif
#if FELUCCA_GRAINSTORM_RELEASE
 ,0
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
 ,0
#endif
#if FELUCCA_GRAINSTORM_MEMORY
 ,0,0,0
#endif
#if FELUCCA_GRAINSTORM_MORPH
 ,0
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
 ,{{0,0,0,0}},0,0
#endif
 };
#if FELUCCA_GRAINSTORM_HOLD
 s.hold=gh.enabled|((uint32_t)gh.valid<<1)|(gh_mail.result<<5)|(gh_mail.ready<<8)|((uint32_t)(gh_mail.off_req!=gh_mail.off_ack)<<9);
#endif
#if FELUCCA_GRAINSTORM_RELEASE
 s.release=gp.enabled|(gp_mail.result<<5)|(gp_mail.ready<<8)|((uint32_t)(gp_mail.off_req!=gp_mail.off_ack)<<9);
#endif
#if FELUCCA_GRAINSTORM_CONDUCTING
 s.conduct=ge_status();
#endif
#if FELUCCA_GRAINSTORM_MEMORY
 s.memory_seq=gb.seq;s.memory_generation=g2_mailbox.memory_generation;s.memory=gb.valid|((uint32_t)gb.result<<4);
#endif
#if FELUCCA_GRAINSTORM_MORPH
 s.morph=gx.active|((uint32_t)gx.from<<1)|((uint32_t)gx.to<<3)|((uint32_t)gx.duration<<5);
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
 for(unsigned i=0;i<8;i++)s.score[i]=gy.edit[i];
 s.sequence=gy.active|((uint32_t)gy.cursor<<1)|((uint32_t)gy.mode<<4)|((uint32_t)gy.loop<<5)|((uint32_t)gy.fault<<6);
 s.sequence_step=gy.active?gy_pack(gy.run[gy.cursor]):0;
#endif
 g2_status_publish(&g2_mailbox,&s);
}
#endif
