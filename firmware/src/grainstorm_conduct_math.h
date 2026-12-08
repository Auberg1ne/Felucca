/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#if FELUCCA_GRAINSTORM_CONDUCTING
#define GE_BLOCKS(ms) (((ms)*FS+CTL*1000u-1u)/(CTL*1000u))
enum {GE_IDLE,GE_ATTACK,GE_HOLD,GE_RETURN};
typedef struct {uint16_t rem,err;uint8_t q,value,target;int8_t sign;} ge_ramp_t;
typedef struct {uint8_t target[4];uint16_t attack,hold,ret;uint8_t mask;} ge_spec_t;
static const ge_spec_t GE_SPEC[6]={
 {{96,16,0,0},GE_BLOCKS(1000),GE_BLOCKS(2000),GE_BLOCKS(1000),15},
 {{96,96,96,127},GE_BLOCKS(500),GE_BLOCKS(2000),GE_BLOCKS(1000),15},
 {{127,96,32,16},GE_BLOCKS(4000),GE_BLOCKS(1000),GE_BLOCKS(2000),15},
 {{16,32,0,64},GE_BLOCKS(500),GE_BLOCKS(3000),GE_BLOCKS(1000),15},
 {{0,0,0,0},0,GE_BLOCKS(500),GE_BLOCKS(250),1},
 {{0,64,16,127},GE_BLOCKS(4000),GE_BLOCKS(2000),GE_BLOCKS(2000),15}
};
#if FELUCCA_GRAINSTORM_MORPH
#include "grainstorm_morph_quotient.h"
#endif
/* Setup only: one variable quotient per influenced lane; no division in step. */
static void ge_ramp_set(ge_ramp_t*r,unsigned from,unsigned to,unsigned n)
{
 int delta=(int)to-(int)from;unsigned mag=delta<0?(unsigned)-delta:(unsigned)delta;
 r->value=(uint8_t)(n?from:to);r->target=(uint8_t)to;r->sign=(int8_t)(delta<0?-1:1);r->err=0;
#if FELUCCA_GRAINSTORM_MORPH
 r->q=(uint8_t)(n?gx_quotient(mag,n):0);
#else
 r->q=(uint8_t)(n?mag/n:0);
#endif
 r->rem=(uint16_t)(n?mag-r->q*n:0);
}
static void ge_ramp_step(ge_ramp_t*r,unsigned n)
{
 if(!n)return;
 unsigned e=r->err+r->rem;int v=(int)r->value+r->sign*(int)r->q;
 if(e>=n){e-=n;v+=r->sign;}r->err=(uint16_t)e;r->value=(uint8_t)v;
}
#endif
