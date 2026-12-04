/* SPDX-License-Identifier: GPL-3.0-only */
/* Test clock only: per-thread deterministic ticks, or monotonic benchmark ns.
 * It substitutes TIMER4 reads, never production control/scheduling decisions. */
#pragma once
#include <stdint.h>
#ifdef PBM_BENCH_CLOCK
#include <time.h>
static uint32_t pbm_host_clock(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint32_t)((uint64_t)t.tv_sec*1000000000+t.tv_nsec);}
#else
static _Thread_local uint32_t pbm_host_ticks;
static uint32_t pbm_host_clock(void){return ++pbm_host_ticks;}
#endif
#define PBM_TICKS() pbm_host_clock()
#include "../firmware/hal/fm1_pbm1.h"
