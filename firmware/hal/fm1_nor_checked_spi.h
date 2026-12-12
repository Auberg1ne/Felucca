/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>

/* UNCONNECTED checked transport template. Include the containment policy first.
 * No physical register adapter or production includer is provided here.
 * All FNS_* operations MUST expand to RAM/immediate/SFR-only inline operations;
 * never install arbitrary callback pointers. Their electrical/controller
 * contracts, especially quiescence and fresh completion, need target evidence.
 *
 * CS(level): checked assertion/deassertion (1=asserted), returns 1 on success.
 * START(rx,value): ONLY succeeds on an idle controller after old completion was
 * cleared and observed clear, then starts exactly one new byte. Late completion
 * of a preceding operation must be excluded by that adapter, not guessed here.
 * DONE(): -1 invalid controller evidence, 0 pending, 1 fresh completion.
 * FINISH(&byte): read/stop/ack ONLY after fresh DONE; returns 1 if all succeeded.
 * NOW(): current TIMER4 ticks, trusted only under caller's clock-valid contract.
 *
 * Any failure is sticky FNC_IO. No CS cleanup/retry/reset is attempted after an
 * uncertain partial transaction: a future qualified RAM executor must contain
 * that state. No byte/status is published for reuse. Return HOLD is not an XIP
 * escape path or watchdog-safe physical parking implementation.
 */
#if !defined(FNS_CS) || !defined(FNS_START) || !defined(FNS_DONE) || \
    !defined(FNS_FINISH) || !defined(FNS_NOW)
#error "Checked SPI requires a reviewed compile-time adapter (no production adapter yet)"
#endif

#define FNS_INLINE static inline __attribute__((always_inline))

FNS_INLINE unsigned fns_fault(fnc_state_t *s)
{
    s->faults |= FNC_IO;
    s->phase = FNC_FAULT;
    return FNC_HOLD;
}

/* One bounded byte. Caller supplies a fixed reviewed iteration budget; it is
 * NOT a calibrated microsecond bound. Scratch output is private to this call. */
FNS_INLINE int fns_byte(unsigned rx, uint8_t value, uint32_t budget, uint8_t *out)
{
    if (!budget || FNS_START(rx, value) != 1) return 0;
    for (uint32_t i = 0; i < budget; ++i) {
        int fns_completion = FNS_DONE();
        if (fns_completion == 1) return FNS_FINISH(out) == 1;
        if (fns_completion != 0) return 0;
    }
    return 0;
}

/* SR1 poll: CS assert -> checked TX 0x05 -> checked RX 0xff -> checked CS
 * deassert -> fresh timestamp -> containment policy. No caller-supplied cached
 * status can qualify READY. At most 2*budget DONE observations, no retries.
 * Uses the existing durable containment record; no extra persistent state. */
FNS_INLINE unsigned fns_poll(fnc_state_t *s, uint32_t limit_ticks,
                            uint32_t byte_budget, unsigned clock_valid)
{
    uint8_t scratch = 0xff, status = 0xff;
    if (s->phase != FNC_WAIT || s->faults || s->reserved || !clock_valid ||
        !limit_ticks || limit_ticks >= 0x80000000u)
        return fnc_observe(s, 0, limit_ticks, 1, clock_valid, 1);
    if (!byte_budget) return fns_fault(s);
    if (FNS_CS(1) != 1) return fns_fault(s);
    if (!fns_byte(0, 0x05, byte_budget, &scratch)) return fns_fault(s);
    if (!fns_byte(1, 0xff, byte_budget, &status)) return fns_fault(s);
    if (FNS_CS(0) != 1) return fns_fault(s);
    return fnc_observe(s, FNS_NOW(), limit_ticks, 1, clock_valid, status);
}

#undef FNS_INLINE
