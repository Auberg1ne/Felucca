/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "grainstorm_conduct_math.h"
#if FELUCCA_GRAINSTORM_MORPH
/* Full-width response duration with the same DDA carry/error as 7-bit lanes.
 * Legal endpoints and a minimum1379-block span bound each signed step to128. */
static void gx_duration_step(ge_ramp_t*r,uint32_t*value,unsigned total)
{
 r->value=0;ge_ramp_step(r,total);
 if(r->sign>0)*value+=r->value;else *value-=(uint8_t)(-r->value);
}
#endif
