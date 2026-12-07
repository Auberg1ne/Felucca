/* SPDX-License-Identifier: GPL-3.0-only */
#if FELUCCA_GRAINSTORM_CONDUCTOR
/* Target receptivity is a probability threshold, never an eligibility gate.
 * Raw LINK checks, RNG draws, priority and scheduling remain authoritative. */
static unsigned gf_link(unsigned probability,unsigned focus)
{return probability*focus/127u;}
#endif
