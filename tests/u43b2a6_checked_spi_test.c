/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../firmware/hal/fm1_nor_containment.h"

/* No MMIO or real device. Explicit adapter contracts are simulated, including
 * proven-idle/fresh completion. This is NOT a model of undocumented SFR bits. */
enum { GOOD, CS_ASSERT_FAIL, TX_START_FAIL, RX_START_FAIL, TX_TIMEOUT,
       RX_TIMEOUT, TX_INVALID, RX_INVALID, TX_FINISH_FAIL, RX_FINISH_FAIL,
       CS_END_FAIL, STALE_TX, STALE_RX, PARTIAL_RX, BAD_START_CODE };
static struct {
    unsigned fault, calls, done_calls, starts, finishes, asserts, ends, rx;
    unsigned waits, observed, active;
    uint32_t now;
    uint8_t sr1;
} bus;
static unsigned long checks;
#define CHECK(x) do { ++checks; assert(x); } while (0)
#define INLINE static inline __attribute__((always_inline))

INLINE int cs(unsigned asserted)
{
    ++bus.calls;
    if (asserted) { ++bus.asserts; return bus.fault != CS_ASSERT_FAIL; }
    ++bus.ends; return bus.fault != CS_END_FAIL;
}
INLINE int start(unsigned rx, uint8_t value)
{
    ++bus.calls; ++bus.starts; bus.rx = rx; bus.observed = 0;
    if (bus.active || value != (rx ? 0xff : 0x05)) return 0;
    if (bus.fault == BAD_START_CODE) return -1;
    if (bus.fault == (rx ? RX_START_FAIL : TX_START_FAIL) ||
        bus.fault == (rx ? STALE_RX : STALE_TX)) return 0;
    bus.active = 1;
    return 1;
}
INLINE int done(void)
{
    ++bus.calls; ++bus.done_calls;
    if (!bus.active || bus.fault == (bus.rx ? RX_INVALID : TX_INVALID)) return -1;
    if (bus.fault == (bus.rx ? RX_TIMEOUT : TX_TIMEOUT)) return 0;
    return ++bus.observed > bus.waits ? 1 : 0;
}
INLINE int finish(uint8_t *out)
{
    ++bus.calls; ++bus.finishes;
    if (!bus.active || bus.fault == (bus.rx ? RX_FINISH_FAIL : TX_FINISH_FAIL)) return 0;
    /* A partial RX can leave an apparent zero, but is still invalid. */
    if (bus.rx && bus.fault == PARTIAL_RX) { *out = 0; return 0; }
    *out = bus.rx ? bus.sr1 : 0;
    bus.active = 0;
    return 1;
}
INLINE uint32_t ticks(void) { ++bus.calls; return bus.now; }
#define FNS_CS(x) cs(x)
#define FNS_START(rx, b) start(rx, b)
#define FNS_DONE() done()
#define FNS_FINISH(out) finish(out)
#define FNS_NOW() ticks()
#include "../firmware/hal/fm1_nor_checked_spi.h"

__attribute__((section(".ram_text"), noinline))
unsigned checked_status_ram(fnc_state_t *s, uint32_t limit, uint32_t budget, unsigned clock)
{
    return fns_poll(s, limit, budget, clock);
}

static void reset(unsigned fault, unsigned sr, unsigned waits, uint32_t now)
{
    bus = (__typeof__(bus)){0};
    bus.fault = fault; bus.sr1 = (uint8_t)sr; bus.waits = waits; bus.now = now;
}

int main(void)
{
    for (unsigned fault = GOOD; fault <= BAD_START_CODE; ++fault)
        for (unsigned sr = 0; sr < 256; ++sr)
            for (unsigned waits = 0; waits < 4; ++waits) {
                fnc_state_t s = {0};
                CHECK(fnc_begin(&s, UINT32_MAX - 5));
                reset(fault, sr, waits, 2); /* wrap; elapsed eight ticks */
                unsigned got = checked_status_ram(&s, 100, 4, 1);
                unsigned expect = fault ? FNC_HOLD : (sr & 1u) ? FNC_PENDING : FNC_EXIT_OK;
                CHECK(got == expect);
                CHECK(bus.done_calls <= 8 && bus.starts <= 2 && bus.finishes <= 2);
                if (fault) {
                    CHECK(s.phase == FNC_FAULT && (s.faults & FNC_IO));
                    unsigned calls = bus.calls;
                    bus.fault = GOOD; bus.sr1 = 0; /* no stale/late READY escape */
                    CHECK(checked_status_ram(&s, 100, 4, 1) == FNC_HOLD);
                    CHECK(bus.calls == calls);
                    CHECK(!fnc_begin(&s, 2) && !fnc_finish(&s));
                } else {
                    CHECK(bus.asserts == 1 && bus.ends == 1 && bus.starts == 2 && bus.finishes == 2);
                    if (!(sr & 1u)) CHECK(fnc_finish(&s));
                }
            }
    /* Previously valid busy observation followed by an invalid apparent ready. */
    for (unsigned fault = CS_ASSERT_FAIL; fault <= BAD_START_CODE; ++fault) {
        fnc_state_t s = {0}; CHECK(fnc_begin(&s, 0));
        reset(GOOD, 1, 0, 1); CHECK(checked_status_ram(&s, 20, 4, 1) == FNC_PENDING);
        reset(fault, 0, 0, 2); CHECK(checked_status_ram(&s, 20, 4, 1) == FNC_HOLD);
        CHECK(s.phase == FNC_FAULT);
    }
    /* Deadline uses timestamp AFTER the transaction; successful transport alone
     * cannot authorize a late result. Completion at budget edge is valid. */
    fnc_state_t s = {0}; CHECK(fnc_begin(&s, 0));
    reset(GOOD, 0, 3, 10); CHECK(checked_status_ram(&s, 10, 4, 1) == FNC_HOLD);
    CHECK(s.faults == FNC_TIME && bus.done_calls == 8);
    for (unsigned case_id = 0; case_id < 4; ++case_id) {
        s = (fnc_state_t){0}; CHECK(fnc_begin(&s, 0)); reset(GOOD, 0, 0, 1);
        uint32_t limit = case_id == 0 ? 0 : case_id == 1 ? 0x80000000u : 10;
        CHECK(checked_status_ram(&s, limit, case_id == 2 ? 0 : 4, case_id != 3) == FNC_HOLD);
        CHECK(bus.calls == 0);
    }
    s = (fnc_state_t){0}; reset(GOOD, 0, 0, 0);
    CHECK(checked_status_ram(&s, 10, 4, 1) == FNC_HOLD && bus.calls == 0);
    printf("Checked SPI boundary: %lu checks; simulated transport only; no physical adapter\n", checks);
    return 0;
}
