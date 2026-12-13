/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
/* DISCONNECTED SFR transport contract, NOT a physical register adapter.
 * SELECT(rtc), START(byte), FINISH(out), CLOSE() return exactly 1 on success.
 * START proves idle, clears and observes old completion clear, and excludes
 * late completion from an earlier operation. POLL() returns 0 pending, 1 fresh
 * completion, otherwise invalid. FINISH proves response/ack validity. CLOSE
 * proves transaction closure. Adapters must be immediate/RAM/SFR-only, not
 * arbitrary callbacks. Hardware freshness semantics are NOT established here.
 * Interrupted calls require the adapter to return failure; no cleanup, retry,
 * reset, CS release or XIP escape is authorized after uncertainty.
 * Caller-owned sticky record: no storage allocated by this header. Calls are
 * serialized by the caller; this is not a concurrency/interrupt exclusion lock. */
#if !defined(FCP_SELECT) || !defined(FCP_START) || !defined(FCP_POLL) || !defined(FCP_FINISH) || !defined(FCP_CLOSE)
#error "Disconnected checked P33 requires a reviewed compile-time adapter"
#endif
#define FCP_INLINE static inline __attribute__((always_inline))
typedef struct { uint8_t fault, active; } fcp_state_t;
enum { FCP_ORDER=1, FCP_IO=2, FCP_TIMEOUT=4 };
FCP_INLINE int fcp_fail(fcp_state_t *s, unsigned fault)
{ s->fault |= (uint8_t)fault; return 0; }
/* Bounded checked SFR byte. Scratch is private until entire transaction closes. */
FCP_INLINE int fcp_byte(fcp_state_t *s, uint8_t value, uint32_t budget, uint8_t *scratch)
{
    if (s->fault || !s->active) return fcp_fail(s,FCP_ORDER);
    if (FCP_START(value)!=1) return fcp_fail(s,FCP_IO);
    for (uint32_t i=0;i<budget;++i) {
        int completion=FCP_POLL();
        if (completion==1) {
            if (FCP_FINISH(scratch)!=1) return fcp_fail(s,FCP_IO);
            return 1;
        }
        if (completion!=0) return fcp_fail(s,FCP_IO);
    }
    return fcp_fail(s,FCP_TIMEOUT);
}
/* op 0 write,1 OR,2 AND,3 XOR,4 read. Address format mirrors existing source,
 * not a claim that every address is a safe/valid manufacturer register.
 * Success proves transport closure only, NOT watchdog state or NOR readiness.
 * Validity is the return value; *response is untouched on every failure. */
FCP_INLINE int fcp_transaction(fcp_state_t *s, unsigned op, uint32_t address,
                               uint8_t value, uint32_t budget, uint8_t *response)
{
    uint8_t scratch=0, result=0;
    if (s->fault) return 0;
    if (s->active || op>4 || (address & ~0x83ffu) || !budget || !response)
        return fcp_fail(s,FCP_ORDER);
    s->active=1;
    if (FCP_SELECT((address>>15)&1u)!=1) return fcp_fail(s,FCP_IO);
    if (s->fault) return 0;
    uint8_t command=(uint8_t)((op<<5)|((address>>8)&3u));
    if (!fcp_byte(s,command,budget,&scratch) ||
        !fcp_byte(s,(uint8_t)address,budget,&scratch) ||
        !fcp_byte(s,op==4?0x5e:value,budget,&result)) return 0;
    if (FCP_CLOSE()!=1) return fcp_fail(s,FCP_IO);
    /* A reentrant adapter could have latched a fault. Never publish over it. */
    if (s->fault) return 0;
    s->active=0;
    *response=result;
    return 1;
}
#undef FCP_INLINE
