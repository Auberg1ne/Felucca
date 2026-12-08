/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_GRAINSTORM_MORPH
#include "grainstorm_morph_math.h"
static const uint16_t GX_BLOCKS[6]={GE_BLOCKS(1000),GE_BLOCKS(2000),GE_BLOCKS(4000),GE_BLOCKS(8000),GE_BLOCKS(16000),GE_BLOCKS(32000)};
static const uint8_t GX_OFF[12]={
 __builtin_offsetof(ga_config_t,energy),__builtin_offsetof(ga_config_t,motion),__builtin_offsetof(ga_config_t,chaos),__builtin_offsetof(ga_config_t,space),
 __builtin_offsetof(ga_config_t,focus),__builtin_offsetof(ga_config_t,focus)+1,__builtin_offsetof(ga_config_t,focus)+2,__builtin_offsetof(ga_config_t,focus)+3,
 __builtin_offsetof(ga_config_t,link),__builtin_offsetof(ga_config_t,link)+1,__builtin_offsetof(ga_config_t,link)+2,__builtin_offsetof(ga_config_t,link)+3};
static struct {
 ga_config_t a,b;ge_ramp_t lane[12],duration_lane;
 uint32_t duration_value;uint16_t total,left;
 uint8_t active,fresh,midpoint,from,to,duration;
} gx;
/* Pure endpoint validation: identical legal domain to ga_configure, no history. */
static unsigned gx_valid(const ga_config_t*c)
{
 if(c->duration<CTL||c->duration>4u*FS||c->mask&~15u||c->energy>127||c->motion>127||c->chaos>127||c->space>127)return 0;
 for(unsigned k=0;k<4;k++)if(c->target[k]>3||c->link[k]>127||c->focus[k]>127||c->relation[k]>GCP_CONTRAST||c->interval[k]<-24||c->interval[k]>24)return 0;
 return 1;
}
static void gx_cancel(void){gx.active=gx.fresh=0;gx.left=0;}
#if FELUCCA_GRAINSTORM_SEQUENCE
/* Shared existing constructor; fresh=0 when invoked after this frame's gx tick. */
static unsigned gx_begin(const ga_config_t*a,const ga_config_t*b,unsigned from,unsigned to,unsigned duration,unsigned fresh)
{
 if(!gx_valid(a)||!gx_valid(b))return GB_INVALID;
 if(!ga_configure(a))return GB_INVALID;
 gx.a=*a;gx.b=*b;gx.from=(uint8_t)from;gx.to=(uint8_t)to;gx.duration=(uint8_t)duration;
 gx.total=gx.left=GX_BLOCKS[duration];gx.midpoint=0;gx.fresh=(uint8_t)fresh;gx.active=1;
 for(unsigned k=0;k<12;k++)ge_ramp_set(&gx.lane[k],((uint8_t*)&gx.a)[GX_OFF[k]],((uint8_t*)&gx.b)[GX_OFF[k]],gx.total);
 /* Reuse the DDA carry/error. Duration's full-width value is owned separately;
  * a step is at most128 frames for the minimum one-second transition. */
 ge_ramp_set(&gx.duration_lane,gx.a.duration,gx.b.duration,gx.total);gx.duration_value=gx.a.duration;
 return GB_OK;
}
#endif
static unsigned gx_command(const g2_packet_t*p)
{
 unsigned field=p->memory_slot;uint32_t arg=p->morph_argument;
 if(p->memory_command==GB_MORPH_CANCEL){gx_cancel();
#if FELUCCA_GRAINSTORM_SEQUENCE
 gy_stop();
#endif
 return GB_OK;}
 if(p->memory_command==GB_MORPH_EDIT){
  if(field>25||arg>65535)return GB_INVALID;
  int32_t delta=(int16_t)arg;if(!delta||delta< -4000||delta>4000)return GB_INVALID;
  ga_config_t c=ga.config;
  if(field<4){uint8_t*v=(uint8_t*)&c+GX_OFF[field];*v=(uint8_t)clamp((int32_t)*v+delta,0,127);}
  else if(field<8)c.focus[field-4]=(uint8_t)clamp((int32_t)c.focus[field-4]+delta,0,127);
  else if(field<12)c.target[field-8]=(uint8_t)clamp((int32_t)c.target[field-8]+(delta>0?1:-1),0,3);
  else if(field<16)c.link[field-12]=(uint8_t)clamp((int32_t)c.link[field-12]+delta,0,127);
  else if(field<20)c.relation[field-16]=(uint8_t)clamp((int32_t)c.relation[field-16]+(delta>0?1:-1),0,GCP_CONTRAST);
  else if(field<24)c.interval[field-20]=(int8_t)clamp((int32_t)c.interval[field-20]+delta,-24,24);
  else if(field==24)c.mask=(uint8_t)clamp((int32_t)c.mask+delta,0,15);
  else {int32_t ms=(int32_t)((c.duration*1000u+FS-1)/FS);ms=clamp(ms+delta*10,1,4000);c.duration=(uint32_t)ms*FS/1000u;if(c.duration<CTL)c.duration=CTL;}
  if(!ga_configure(&c))return GB_INVALID;
  gx_cancel();
#if FELUCCA_GRAINSTORM_SEQUENCE
 gy_stop();
#endif
 return GB_OK;
 }
 if(p->memory_command!=GB_MORPH_START||field>3||arg>31u||(arg>>2)>5)return GB_INVALID;
#if FELUCCA_GRAINSTORM_SEQUENCE
 if(gy_running())return GB_BUSY;
#endif
 if(gx.active)return GB_BUSY;
 unsigned to=arg&3u,duration=arg>>2;
 if(ga.state!=GA_PLAYING||ow_state.state!=OW_OWNED)return GB_BLOCKED;
 if(field==to)return GB_INVALID;
 if(!(gb.valid>>field&1u)||!(gb.valid>>to&1u))return GB_EMPTY;
#if FELUCCA_GRAINSTORM_SEQUENCE
 return gx_begin(&gb.slot[field],&gb.slot[to],field,to,duration,1);
#else
 if(!gx_valid(&gb.slot[field])||!gx_valid(&gb.slot[to]))return GB_INVALID;
 if(!ga_configure(&gb.slot[field]))return GB_INVALID;
 gx.a=gb.slot[field];gx.b=gb.slot[to];gx.from=(uint8_t)field;gx.to=(uint8_t)to;gx.duration=(uint8_t)duration;
 gx.total=gx.left=GX_BLOCKS[duration];gx.midpoint=0;gx.fresh=gx.active=1;
 for(unsigned k=0;k<12;k++)ge_ramp_set(&gx.lane[k],((uint8_t*)&gx.a)[GX_OFF[k]],((uint8_t*)&gx.b)[GX_OFF[k]],gx.total);
 /* Reuse the DDA carry/error. Duration's full-width value is owned separately;
  * a step is at most128 frames for the minimum one-second transition. */
 ge_ramp_set(&gx.duration_lane,gx.a.duration,gx.b.duration,gx.total);gx.duration_value=gx.a.duration;
 return GB_OK;
#endif
}
static void gx_block(unsigned valid,unsigned tick)
{
 if(!gx.active)return;
 if(!valid){gx_cancel();return;}
 if(!tick)return;
 if(gx.fresh){gx.fresh=0;return;}
 ga_config_t c=ga.config;
 for(unsigned k=0;k<12;k++){ge_ramp_step(&gx.lane[k],gx.total);((uint8_t*)&c)[GX_OFF[k]]=gx.lane[k].value;}
 gx_duration_step(&gx.duration_lane,&gx.duration_value,gx.total);
 c.duration=gx.duration_value;--gx.left;
 if(!gx.midpoint&&(unsigned)(gx.total-gx.left)*2u>=gx.total){
  c.mask=gx.b.mask;for(unsigned k=0;k<4;k++){c.target[k]=gx.b.target[k];c.relation[k]=gx.b.relation[k];c.interval[k]=gx.b.interval[k];}
  /* Exactly one structural acceptance, with the original history/mask cleanup. */
  if(!ga_configure(&c)){gx_cancel();return;}gx.midpoint=1;
 }else{
  unsigned old_space=GE_SPACE;ga.config=c;ge_base_edit(old_space);
 }
 if(!gx.left)gx.active=0;
}
#endif
