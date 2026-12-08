/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#if FELUCCA_GRAINSTORM_SEQUENCE
enum {GY_EMPTY,GY_WAIT,GY_RECALL,GY_MORPH,GY_GESTURE};
typedef struct {uint8_t action,a,b,duration;} gy_step_t;
_Static_assert(sizeof(gy_step_t)==4,"bounded score representation");
static uint32_t gy_pack(gy_step_t s)
{return s.action|((uint32_t)s.a<<8)|((uint32_t)s.b<<16)|((uint32_t)s.duration<<24);}
static gy_step_t gy_unpack(uint32_t s)
{return (gy_step_t){(uint8_t)s,(uint8_t)(s>>8),(uint8_t)(s>>16),(uint8_t)(s>>24)};}
/* Drafts may reference empty slots or equal MORPH endpoints; START validates
 * those semantic dependencies atomically, before cancelling any manual MORPH. */
static unsigned gy_shape(gy_step_t s)
{
 if(s.action>GY_GESTURE||s.duration>5)return 0;
 if(s.action==GY_EMPTY||s.action==GY_WAIT)return !s.a&&!s.b;
 if(s.action==GY_RECALL)return s.a<4&&!s.b;
 if(s.action==GY_MORPH)return s.a<4&&s.b<4;
 return s.a>=1&&s.a<=6&&!s.b;
}
#endif
