/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_GRAINSTORM_SPACE
/* Serialized C0 owns destination recency. No voice/owner references. */
#define GS_RECENT 16384u
#define GS_DECAY ((GS_RECENT*CTL+FS/2u)/FS)
#define GS_DENOM (4u*127u*GS_RECENT)
static struct {uint16_t recent[4];uint8_t hit;} gs;
static void gs_reset(void){for(unsigned t=0;t<4;t++)gs.recent[t]=0;gs.hit=0;}
static void gs_scope(unsigned mask)
{for(unsigned t=0;t<4;t++)if(mask>>t&1u){gs.recent[t]=0;gs.hit&=(uint8_t)~(1u<<t);}}
static unsigned gs_recover(unsigned recent){return recent>GS_DECAY?recent-GS_DECAY:0;}
/* Recovery follows events; a fresh success already wrote its counter this
 * block. At most four normal counter writes, including the successful target. */
static void gs_step(void)
{for(unsigned t=0;t<4;t++)if(!(gs.hit>>t&1u)&&gs.recent[t])gs.recent[t]=(uint16_t)gs_recover(gs.recent[t]);gs.hit=0;}
static void gs_hit(unsigned target)
{if(target<4){gs.recent[target]=GS_RECENT;gs.hit|=(uint8_t)(1u<<target);}}
/* Inputs 0..127, 0..GS_RECENT. Product <= 1,057,030,144 < 2^30. */
static unsigned gs_scale(unsigned ceiling,unsigned depth,unsigned recent)
{return ceiling*(GS_DENOM-3u*depth*recent)/GS_DENOM;}
static unsigned gs_link(unsigned target,unsigned ceiling,unsigned depth)
{
 if(!depth||!ceiling||target>=4||!gs.recent[target])return ceiling;
 return gs_scale(ceiling,depth,gs.recent[target]);
}
#endif
