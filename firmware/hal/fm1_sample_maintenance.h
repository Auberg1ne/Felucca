/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#if FELUCCA_OWNERSHIP_LIFECYCLE_TEST && FELUCCA_FLASH && FELUCCA_CPU2
/* A bounded, NO-I/O witness for the future flash window. No arbitrary callback,
 * no XIP disconnect, no SPI access. Must remain leaf RAM code in target review.
 * Actual sample mutations stay denied independently in editor.c. */
static RAMFN int sm_xip_probe_ram(void)
{
    FM1_C1_SYNC();
    if (sm_lease.phase != SML_READY || !sm_lease.window || !SM_BLOCKED() ||
        fsr.mode != FSR_RESERVED || fsr.depth || fsr.fault || fsr.pins)
        return 1;
    if (!fm1_c1_on || !fm1_c1_mb.alive || fm1_c1_gave_up || fm1_c1_mb.bad ||
        fm1_c1_mb.job != sm_lease.job || fm1_c1_mb.done != sm_lease.job)
        return 1;
    FM1_C1_SYNC();
    return 0;
}
/* Internal FOREGROUND-only, IRQs initially enabled, outside the excluded
 * foreground operation envelope. No production caller/transport exists yet.
 * Existing irq_save/restore are not nested-mask APIs. Never call from an ISR.
 * C0 handlers cannot run during the RAM witness; C1 dispatch remains fenced.
 * XIP is ON throughout this probe, including every failure return. */
static int sm_xip_probe(void)
{
    if (sm_lease.phase != SML_READY || sm_lease.window || fsr.mode != FSR_RESERVED ||
        fsr.depth || fsr.fault || fsr.pins || !SM_BLOCKED()) return 1;
    sm_lease.window = 1;
    RING_PUBLISH();
    uint32_t f = irq_save();
    int rc = FL_FAR(sm_xip_probe_ram)();
    if (rc) sm_lease.phase = SML_FAULT;
    sm_lease.window = 0;
    RING_PUBLISH();
    irq_restore(f);
    return rc;
}
#endif
