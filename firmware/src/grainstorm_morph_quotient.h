/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
/* For 7-bit gesture rebases: exact quotient, no division even as RETURN's
 * denominator changes every tick. Large duration deltas divide at START only. */
#ifndef GX_SETUP_DIV
#define GX_SETUP_DIV(a,b) ((a)/(b))
#endif
static unsigned gx_quotient(unsigned mag,unsigned n)
{
 if(mag>127)return GX_SETUP_DIV(mag,n);
 if(n>127)return 0;
 if(n==1)return mag;
 static const uint16_t reciprocal[128]={0,0,32768,21845,16384,13107,10922,9362,8192,7281,6553,5957,5461,5041,4681,4369,4096,3855,3640,3449,3276,3120,2978,2849,2730,2621,2520,2427,2340,2259,2184,2114,2048,1985,1927,1872,1820,1771,1724,1680,1638,1598,1560,1524,1489,1456,1424,1394,1365,1337,1310,1285,1260,1236,1213,1191,1170,1149,1129,1110,1092,1074,1057,1040,1024,1008,992,978,963,949,936,923,910,897,885,873,862,851,840,829,819,809,799,789,780,771,762,753,744,736,728,720,712,704,697,689,682,675,668,661,655,648,642,636,630,624,618,612,606,601,595,590,585,579,574,569,564,560,555,550,546,541,537,532,528,524,520,516};
 unsigned q=mag*reciprocal[n]>>16;
 return q+((q+1u)*n<=mag);
}
