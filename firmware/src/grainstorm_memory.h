/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_GRAINSTORM_MEMORY
_Static_assert(sizeof(ga_config_t)==32 && __builtin_offsetof(ga_config_t,space)<32,"MEMORY config edit mask bounds");
static struct {ga_config_t slot[4];uint32_t seq;uint8_t valid,result;} gb;
#if FELUCCA_GRAINSTORM_MORPH
#include "grainstorm_morph.h"
#endif
#if FELUCCA_GRAINSTORM_SEQUENCE
static unsigned gb_domain(void);
static unsigned gb_apply(const ga_config_t*c)
{if(!ga_configure(c))return GB_INVALID;gx_cancel();return GB_OK;}
#include "grainstorm_sequence.h"
#endif
/* C0 only, joined boundary. Slots survive STOP/panic; projects clear validity. */
static void gb_fence(unsigned project)
{
 if(g2_mailbox.memory_generation!=UINT32_MAX)g2_mailbox.memory_generation++;
 if(project)gb.valid=0;
#if FELUCCA_GRAINSTORM_SEQUENCE
 gy_reset(project);
#endif
#if FELUCCA_GRAINSTORM_MORPH
 gx_cancel();
#endif
}
static unsigned gb_domain(void)
{
 if(panic_req||midi_in_overflow||ow_state.command||ga.command||g2_mailbox.stop_req!=g2_mailbox.stop_ack||gh_mail.project_req!=gh_mail.project_ack||gp_mail.project_req!=gp_mail.project_ack)return 0;
 return (ga.state==GA_IDLE&&ow_state.state==OW_OFF)||(ga.state==GA_PLAYING&&ow_state.state==OW_OWNED&&ow_configuration(1));
}
static void gb_consume(const g2_packet_t*p)
{
 gb.seq=p->memory_seq;gb.result=GB_INVALID;
#if FELUCCA_GRAINSTORM_SEQUENCE
 if(!p->memory_seq||p->memory_command<GB_CAPTURE||p->memory_command>GB_SCORE_STOP||p->memory_slot>(p->memory_command==GB_MORPH_EDIT?25u:p->memory_command==GB_SCORE_EDIT?7u:3u))return;
#elif FELUCCA_GRAINSTORM_MORPH
 if(!p->memory_seq||p->memory_command<GB_CAPTURE||p->memory_command>GB_MORPH_EDIT||p->memory_slot>(p->memory_command==GB_MORPH_EDIT?25u:3u))return;
#else
 if(!p->memory_seq||p->memory_slot>3||p->memory_command<GB_CAPTURE||p->memory_command>GB_CLEAR)return;
#endif
 if(p->memory_generation!=g2_mailbox.memory_generation||g2_mailbox.memory_generation==UINT32_MAX){gb.result=GB_STALE;return;}
 if(!gb_domain()){gb.result=GB_BLOCKED;return;}
#if FELUCCA_GRAINSTORM_MORPH
#if FELUCCA_GRAINSTORM_SEQUENCE
 if(p->memory_command>=GB_SCORE_EDIT){gb.result=(uint8_t)gy_command(p);return;}
#endif
 if(p->memory_command>=GB_MORPH_START){gb.result=(uint8_t)gx_command(p);return;}
#endif
 unsigned slot=p->memory_slot;
 if(p->memory_command==GB_CLEAR){gb.valid&=(uint8_t)~(1u<<slot);gb.result=GB_OK;return;}
 if(p->memory_command==GB_CAPTURE){
  /* Current base was already accepted; cold, not-yet-configured IDLE is refused. */
  if(!ga.config.duration){gb.result=GB_BLOCKED;return;}
  gb.slot[slot]=ga.config;gb.valid|=(uint8_t)(1u<<slot);gb.result=GB_OK;return;
 }
 if(!(gb.valid>>slot&1u)){gb.result=GB_EMPTY;return;}
#if FELUCCA_GRAINSTORM_SEQUENCE
 if(gb_apply(&gb.slot[slot])!=GB_OK)return;
 gy_stop();
#else
 if(!ga_configure(&gb.slot[slot]))return;
#endif
#if FELUCCA_GRAINSTORM_MORPH
 gx_cancel();
#endif
 gb.result=GB_OK;
}
#endif
