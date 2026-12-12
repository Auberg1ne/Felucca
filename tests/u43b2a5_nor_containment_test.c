/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include "../firmware/hal/fm1_nor_containment.h"

static unsigned long checks;
#define CHECK(x) do { ++checks; assert(x); } while (0)
_Static_assert(sizeof(fnc_state_t) == 8, "containment reservation budget");

/* Actual policy, emitted as one RAM-section leaf for native disassembly.
 * It reads injected RAM evidence, never actual MMIO or a NOR device. */
__attribute__((section(".ram_text"), noinline))
unsigned containment_step_ram(fnc_state_t *s, uint32_t now, uint32_t limit,
                              unsigned io, unsigned clock, uint8_t sr1)
{
    return fnc_observe(s, now, limit, io, clock, sr1);
}

static void fault_stays(fnc_state_t *s)
{
    unsigned reason = s->faults;
    CHECK(s->phase == FNC_FAULT);
    CHECK(!fnc_finish(s));
    CHECK(!fnc_begin(s, 0));
    /* A later ready bit, different deadline, or apparent clock recovery cannot
     * authorize XIP return or reuse after the fault. No recovery API exists. */
    CHECK(containment_step_ram(s, 0, 100, 1, 1, 0) == FNC_HOLD);
    CHECK(s->faults == reason);
}

int main(void)
{
    fnc_state_t s = {0};
    CHECK(fnc_begin(&s, 100));
    CHECK(!fnc_begin(&s, 101));
    CHECK(!fnc_finish(&s));
    CHECK(containment_step_ram(&s, 100, 240, 1, 1, 0) == FNC_EXIT_OK);
    CHECK(fnc_finish(&s));
    CHECK(!fnc_finish(&s));

    /* Delayed readiness, single timer wrap, exact timeout and late READY. */
    const uint32_t starts[] = {0, 100, UINT32_MAX - 100, UINT32_MAX};
    for (unsigned j = 0; j < 4; ++j) {
        s = (fnc_state_t){0}; CHECK(fnc_begin(&s, starts[j]));
        for (uint32_t t = 0; t < 239; ++t)
            CHECK(containment_step_ram(&s, starts[j] + t, 240, 1, 1, 1) == FNC_PENDING);
        CHECK(containment_step_ram(&s, starts[j] + 239, 240, 1, 1, 0) == FNC_EXIT_OK);
        CHECK(fnc_finish(&s));
        for (unsigned ready = 0; ready < 2; ++ready) {
            s = (fnc_state_t){0}; CHECK(fnc_begin(&s, starts[j]));
            CHECK(containment_step_ram(&s, starts[j] + 240, 240, 1, 1, ready) == FNC_HOLD);
            CHECK(s.faults == FNC_TIME); fault_stays(&s);
        }
    }
    /* Permanent busy: bounded simulated observations, not a spin on hardware. */
    s = (fnc_state_t){0}; CHECK(fnc_begin(&s, 0));
    for (uint32_t t = 0; t < 100000; ++t)
        CHECK(containment_step_ram(&s, t, 12000, 1, 1, 1) ==
              (t < 12000 ? FNC_PENDING : FNC_HOLD));
    fault_stays(&s);

    /* Full SR1 space: WEL/other bits must never disguise WIP. Exhaust valid /
     * invalid SPI completion and clock evidence; READY requires both. */
    for (unsigned sr = 0; sr < 256; ++sr)
        for (unsigned io = 0; io < 2; ++io)
            for (unsigned clock = 0; clock < 2; ++clock)
                for (uint32_t t = 0; t < 4; ++t) {
                    s = (fnc_state_t){0}; CHECK(fnc_begin(&s, UINT32_MAX - 1));
                    unsigned got = containment_step_ram(&s, UINT32_MAX - 1 + t, 3, io, clock, (uint8_t)sr);
                    unsigned expect = (!io || !clock || t >= 3) ? FNC_HOLD :
                                      (sr & 1u) ? FNC_PENDING : FNC_EXIT_OK;
                    CHECK(got == expect);
                    if (got == FNC_HOLD) fault_stays(&s);
                    else if (got == FNC_EXIT_OK) CHECK(fnc_finish(&s));
                    else CHECK(!fnc_finish(&s));
                }
    const uint32_t invalid[] = {0, 0x80000000u, UINT32_MAX};
    for (unsigned j = 0; j < 3; ++j) {
        s = (fnc_state_t){0}; CHECK(fnc_begin(&s, 0));
        CHECK(containment_step_ram(&s, 0, invalid[j], 1, 1, 0) == FNC_HOLD);
        CHECK(s.faults == FNC_DEADLINE); fault_stays(&s);
    }
    /* Corruption / ordering and duplicate completion are refused. */
    for (unsigned phase = 0; phase < 256; ++phase) {
        if (phase == FNC_WAIT) continue;
        s = (fnc_state_t){0}; s.phase = (uint8_t)phase;
        CHECK(containment_step_ram(&s, 0, 10, 1, 1, 0) == FNC_HOLD);
        fault_stays(&s);
    }
    s = (fnc_state_t){0}; s.reserved = 1; CHECK(!fnc_begin(&s, 0));
    CHECK(containment_step_ram(&s, 0, 10, 1, 1, 0) == FNC_HOLD); fault_stays(&s);
    s = (fnc_state_t){0}; s.faults = FNC_IO; CHECK(!fnc_begin(&s, 0));
    s.phase = FNC_WAIT;
    CHECK(containment_step_ram(&s, 0, 10, 1, 1, 0) == FNC_HOLD); fault_stays(&s);
    printf("NOR containment policy: %lu checks; no device I/O; no recovery permission\n", checks);
    return 0;
}
