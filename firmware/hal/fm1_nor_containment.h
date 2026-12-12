/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>

/* UNCONNECTED containment policy, not a flash driver or an operational lease.
 * No production include/caller exists. A future RAM-only adapter must supply a
 * CHECKED complete SR1 transaction, not today's unchecked fl_rdsr() result.
 * Returning FNC_HOLD means remain in a separately qualified RAM containment
 * executor: NEVER fl_exit(), restore IRQs, return to XIP, reset, or retry writes.
 * This helper itself returns to its RAM caller; it does not park either CPU.
 * Watchdog, exception vectors and physical C1 exclusion are unresolved gates.
 *
 * One caller-owned record must survive the entire window, including a fault.
 * No stack-local reinitialization may erase a fault. Budget for future static
 * integration: 8 bytes (not allocated or included by this checkpoint).
 * TIMER4 subtraction permits one wrap, provided observations and the entire
 * window span < 2^32 ticks. Stopped/uncertain clock is an invalid observation.
 * A deadline is a failure threshold, NEVER evidence that a command completed.
 */
enum { FNC_OFF, FNC_WAIT, FNC_READY, FNC_FAULT };
enum { FNC_PENDING, FNC_EXIT_OK, FNC_HOLD };
enum { FNC_IO = 1u, FNC_TIME = 2u, FNC_ORDER = 4u, FNC_DEADLINE = 8u };
typedef struct {
    uint32_t start;
    uint8_t phase, faults;
    uint16_t reserved;
} fnc_state_t;

#define FNC_INLINE static inline __attribute__((always_inline))

/* Zero-initialized RAM record; refuse active, terminal or corrupt records.
 * Inline into a RAM-only caller; no libc, division, table or indirect call. */
FNC_INLINE int fnc_begin(fnc_state_t *s, uint32_t now)
{
    if (s->phase != FNC_OFF || s->faults || s->reserved) return 0;
    s->start = now;
    s->phase = FNC_WAIT;
    return 1;
}

FNC_INLINE unsigned fnc_observe(fnc_state_t *s, uint32_t now,
                                 uint32_t limit_ticks, unsigned io_valid,
                                 unsigned clock_valid, uint8_t sr1)
{
    if (s->phase == FNC_FAULT) return FNC_HOLD;
    if (s->phase != FNC_WAIT || s->faults || s->reserved) {
        s->faults |= FNC_ORDER;
        s->phase = FNC_FAULT;
        return FNC_HOLD;
    }
    /* Reject unknown clocks/transport before examining even an apparent READY.
     * limit < 2^31 is an API requirement, not a hardware timing calibration. */
    if (!io_valid || !clock_valid || !limit_ticks || limit_ticks >= 0x80000000u) {
        s->faults |= (!io_valid ? FNC_IO : 0u) |
                     (!clock_valid ? FNC_TIME : 0u) |
                     ((!limit_ticks || limit_ticks >= 0x80000000u) ? FNC_DEADLINE : 0u);
        s->phase = FNC_FAULT;
        return FNC_HOLD;
    }
    /* Timeout is sticky, including READY first seen at/after the deadline.
     * This deliberately refuses recovery rather than inferring chip health. */
    if ((uint32_t)(now - s->start) >= limit_ticks) {
        s->faults |= FNC_TIME;
        s->phase = FNC_FAULT;
        return FNC_HOLD;
    }
    if (sr1 & 1u) return FNC_PENDING;
    s->phase = FNC_READY;
    return FNC_EXIT_OK;
}

/* Bookkeeping only AFTER a separately verified fl_exit/IRQ restore succeeds.
 * No hardware action here. A fault can NEVER be cleared by this interface. */
FNC_INLINE int fnc_finish(fnc_state_t *s)
{
    if (s->phase != FNC_READY || s->faults || s->reserved) return 0;
    s->phase = FNC_OFF;
    return 1;
}

#undef FNC_INLINE
