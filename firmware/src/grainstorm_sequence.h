/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_GRAINSTORM_SEQUENCE
#ifndef GY_ENTER_TRACE
#define GY_ENTER_TRACE(i,a) ((void)0)
#endif
#ifndef GY_END_TRACE
#define GY_END_TRACE(i,a) ((void)0)
#endif
static struct {
 gy_step_t edit[8],run[8];ga_config_t memory[4];
 uint16_t left;uint8_t mode,loop,active,cursor,entry,refs,fault;
} gy;
static unsigned gy_running(void){return gy.active;}
/* No manual MORPH can start while running. Any active MORPH then belongs to
 * this score; overlays are deliberately all retained, without gesture ownership. */
static void gy_stop(void){if(gy.active)gx_cancel();gy.active=gy.entry=0;gy.left=0;}
static void gy_reset(unsigned project)
{if(project)memset(&gy,0,sizeof gy);else gy_stop();}
static unsigned gy_command(const g2_packet_t*p)
{
 unsigned slot=p->memory_slot;uint32_t arg=p->morph_argument;
 if(p->memory_command==GB_SCORE_EDIT){gy_step_t s=gy_unpack(arg);if(slot>7||!gy_shape(s))return GB_INVALID;gy.edit[slot]=s;return GB_OK;}
 if(slot)return GB_INVALID;
 if(p->memory_command==GB_SCORE_MODE){if(arg>1)return GB_INVALID;gy.mode=(uint8_t)arg;return GB_OK;}
 if(p->memory_command==GB_SCORE_STOP){if(arg)return GB_INVALID;gy_stop();return GB_OK;}
 if(p->memory_command!=GB_SCORE_START||arg)return GB_INVALID;
 if(gy.active)return GB_BUSY;
 if(gy.mode>1)return GB_INVALID;
 if(ga.state!=GA_PLAYING||ow_state.state!=OW_OWNED)return GB_BLOCKED;
 unsigned refs=0,first=8;
 for(unsigned i=0;i<8;i++){
  gy_step_t s=gy.edit[i];if(!gy_shape(s))return GB_INVALID;
  if(s.action&&first==8)first=i;
  if(s.action==GY_RECALL)refs|=1u<<s.a;
  if(s.action==GY_MORPH){if(s.a==s.b)return GB_INVALID;refs|=(1u<<s.a)|(1u<<s.b);}
 }
 if(first==8)return GB_EMPTY;
 if((gb.valid&refs)!=refs)return GB_EMPTY;
 for(unsigned i=0;i<4;i++)if((refs>>i&1u)&&!gx_valid(&gb.slot[i]))return GB_INVALID;
 /* No base or execution mutation until complete score/reference validation. */
 for(unsigned i=0;i<8;i++)gy.run[i]=gy.edit[i];
 for(unsigned i=0;i<4;i++)if(refs>>i&1u)gy.memory[i]=gb.slot[i];
 gx_cancel();gy.refs=(uint8_t)refs;gy.cursor=(uint8_t)first;gy.loop=gy.mode;gy.active=gy.entry=1;gy.left=0;gy.fault=0;return GB_OK;
}
static void gy_enter(void)
{
 gy_step_t s=gy.run[gy.cursor];unsigned result=GB_OK;
 if(s.action==GY_RECALL)result=gb_apply(&gy.memory[s.a]);
 else if(s.action==GY_MORPH)result=gx_begin(&gy.memory[s.a],&gy.memory[s.b],s.a,s.b,s.duration,0);
 else if(s.action==GY_GESTURE)ge_c0_start(s.a);
 else if(s.action!=GY_WAIT)result=GB_INVALID;
 if(result!=GB_OK){gy_stop();gy.fault=1;return;}
 gy.left=GX_BLOCKS[s.duration];GY_ENTER_TRACE(gy.cursor,s.action);
}
static void gy_block(unsigned tick)
{
 if(!gy.active)return;
 if(!gb_domain()||ga.state!=GA_PLAYING||ow_state.state!=OW_OWNED){gy_stop();return;}
 if(!tick)return;
 if(gy.entry){gy.entry=0;gy_enter();return;}
 if(gy.left)--gy.left;
 if(gy.left)return;
 /* gx_block already ran. A MORPH must be at its exact endpoint before any
  * following action; never spin, catch up or enter recursively on a mismatch. */
 if(gy.run[gy.cursor].action==GY_MORPH&&gx.active){gy_stop();gy.fault=1;return;}
 GY_END_TRACE(gy.cursor,gy.run[gy.cursor].action);
 unsigned next=8;
 for(unsigned k=1;k<=8;k++){
  unsigned i=(gy.cursor+k)&7u;if(!gy.loop&&i<=gy.cursor)break;
  if(gy.run[i].action){next=i;break;}
 }
 if(next==8){gy.active=0;return;}
 gy.cursor=(uint8_t)next;gy_enter(); /* exactly one action; no recursive dispatch */
}
#endif
