/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef SAMPLE_LEASE_H
#define SAMPLE_LEASE_H
#if FELUCCA_OWNERSHIP_LIFECYCLE_TEST
/* READY is a software scheduling/exclusion receipt, NEVER NOR permission.
 * Real XIP-off execution and timeout recovery remain separately unqualified. */
enum {SML_OFF,SML_CLOSING,SML_READY,SML_FAULT};
static struct {uint32_t job;volatile uint8_t phase,window;} sm_lease;
_Static_assert(sizeof sm_lease==8,"lease budget including padding");
#define SM_C1_BLOCKED() (sm_lease.phase!=SML_OFF)
#ifndef C1_MAINTENANCE_IDLE
/* Unsupported HAL/host profiles may not fabricate an idle acknowledgement. */
#define C1_MAINTENANCE_IDLE(job) 0
#endif
#else
#define SM_C1_BLOCKED() 0
#endif
#endif
