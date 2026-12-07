/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_GRAINSTORM_CHAOS
/* Serialized C0 owns this stream; no other RNG/state is borrowed. */
#define GC_INITIAL UINT32_C(0x4348414f)
static uint32_t gc_rng;
static void gc_reset(void){gc_rng=GC_INITIAL;}
static uint32_t gc_next(void)
{
 uint32_t x=gc_rng?gc_rng:GC_INITIAL;x^=x<<13;x^=x>>17;x^=x<<5;return gc_rng=x;
}
/* One draw, no retry. Out-of-range and CONTRAST-locked offsets keep the pitch. */
static unsigned gc_select(unsigned pitch,unsigned depth,unsigned vary,uint32_t draw)
{
 if(!vary||(draw>>24)>=depth)return pitch;
 static const int8_t offsets[4]={-12,-7,7,12};
 int n=(int)pitch+offsets[(draw>>16)&3u];return n<0||n>127?pitch:(unsigned)n;
}
#ifndef GC_TRACE
#define GC_TRACE(p,d,v,x,n) ((void)0)
#endif
static unsigned gc_candidate(unsigned pitch,unsigned depth,unsigned vary)
{
 if(!depth)return pitch;
 uint32_t draw=gc_next();unsigned result=gc_select(pitch,depth,vary,draw);
 GC_TRACE(pitch,depth,vary,draw,result);return result;
}
#endif
