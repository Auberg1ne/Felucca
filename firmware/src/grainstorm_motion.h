/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_GRAINSTORM_MOTION
/* Serialized C0 owns this sample-frame phase. No synthesis/modulation state is borrowed. */
#define GM_PERIOD (8u*FS)
#define GM_HALF (GM_PERIOD/2u)
#define GM_QUARTER (GM_PERIOD/4u)
static uint32_t gm_phase;
static void gm_reset(void){gm_phase=0;}
static void gm_step(unsigned frames)
{
 if(frames!=CTL)return;
 uint32_t p=gm_phase+frames;gm_phase=p>=GM_PERIOD?p-GM_PERIOD:p;
}
/* Valid source 0..3 and canonical phase < GM_PERIOD. Round the triangle to
 * nearest 0..127, retaining reachable zero/ceiling plateaus on the block grid. */
static unsigned gm_wave(unsigned source,uint32_t phase)
{
 uint32_t p=phase+source*GM_QUARTER;if(p>=GM_PERIOD)p-=GM_PERIOD;
 uint32_t height=p<=GM_HALF?p:GM_PERIOD-p;
 return (height*127u+GM_HALF/2u)/GM_HALF;
}
/* Ceilings/depth/wave are 0..127. One final floor, never any boost. */
static unsigned gm_scale(unsigned ceiling,unsigned depth,unsigned wave)
{return ceiling*(16129u-depth*(127u-wave))/16129u;}
static unsigned gm_link(unsigned source,unsigned ceiling,unsigned depth)
{
 if(!depth||!ceiling)return ceiling;
 return gm_scale(ceiling,depth,gm_wave(source,gm_phase));
}
#endif
