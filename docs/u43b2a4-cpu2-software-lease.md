# U4.3b.2a.4 — CPU2 software lease and no-I/O RAM boundary

Parent `1583764289272b34797f6475d05db47f6aecdf97`; engine `c46e0086f69bdc26df1cd144dca9e683cc4531dd`; same local feature branch.

## Decision and preservation

**Software acquisition/refusal/release/recovery is host-qualified. Operational XIP-off/NOR maintenance is INCOMPLETE and NO-GO.** Sample writes remain unconditionally disabled. The new READY receipt is scheduling/exclusion evidence only; it is not permission to disconnect XIP or program NOR. No new external adapter, protocol command/capability, UI, parameter, storage format, DSP, ownership capacity or musical behavior is introduced. No target build/flash/release. The separate Alpha1A worktree/candidate is not used or modified.

Before implementation, published the exact .2a.3 commit to `checkpoint/coffee-grains-u43b2a3-producer-fence` and independently verified `git ls-remote` returned `1583764289272b34797f6475d05db47f6aecdf97`. No feature-branch history was rewritten. New .2a.4 work is local only.

## Source changes

| File / symbols | Change |
|---|---|
| `src/sample_lease.h`, `core.h` |8-byte C0 lease object: job token, phase, window flag, padding. Existing lifecycle compile gate; unsupported idle hooks refuse |
| `src/fx.c:mix_block` | Suppress C1 split/submission while closing/ready/faulted. Capture suppression at frame start; reconcile/ack after existing C1 wait, ownership and GA processing |
| `hal/fm1_cpu1.h:fm1_cpu1_maintenance_idle` | Joined C0 read-only synchronized idle receipt. Requires enabled/live C1, no bad/gave_up, matching DONE/JOB. No start, hold, reset or C1-owned-field write |
| `src/felucca.c` | Bind the target idle hook; include the no-I/O HAL boundary after the existing flash driver |
| `src/sample_maintenance.h/.mailbox.h` | Internal LEASE_ACQUIRE/RECOVER commands/results; bounded state machine, explicit refusal/recovery, safe release ordering |
| `hal/fm1_sample_maintenance.h:sm_xip_probe_ram/sm_xip_probe` | Whitelisted no-I/O RAM witness and foreground IRQ-mask wrapper. Never calls SPI, fl_enter, program, erase, arbitrary callbacks or formatting |

Paths above are under `firmware/`. Renderer, sample assets, editor/sample handlers, allocator policy, CPU2 job implementation and existing RAM flash driver bodies are unchanged. Only the CPU2 HAL gets a new read-only helper; its C1 main/wait/start/hold implementations are untouched.

## Software lease lifecycle

Prerequisites remain the acknowledged foreground exclusion and producer fence from .2a.2/.3. Storage-only `SM_STORAGE_RESERVED` and producer-only `SM_PRODUCER_RESERVED` retain their meanings. Neither is upgraded implicitly.

- **OFF → CLOSING:** explicit internal LEASE_ACQUIRE at joined C0. First obtain a synchronized valid C1 idle/job receipt, **before reading renderer/ownership arrays**. Then require existing foreground/producer exclusion, healthy storage and clean ownership/queues. Save the job token and close dispatch. Request remains pending; publication is not acknowledgement.
- **CLOSING → READY:** one subsequent frame must actually observe dispatch suppression. At its joined boundary, require the same idle job token and intact foreground/producer invariants. Only then publish `SM_LEASE_READY`. No retry/spin loop is added to the IRQ.
- **READY:** ordinary control frames render on C0; no new C1 job is submitted. The same receipt/invariants are checked at each joined boundary. Audio/FX tails and valid releases continue; foreground stays excluded. No automatic PLAY/restart or owner cancellation.
- **Explicit RELEASE → OFF:** refuse any open probe window, fault, invalid idle token, outstanding required releases/queues or storage uncertainty. On success rearm physical keys, release the existing foreground fence, clear producer fencing and finally reopen dispatch. Next normal frame uses the existing scheduler. No C1 restart command is issued.
- **FAULT:** keep dispatch and prior fences closed. Mismatching job, invalid/failed/off C1, failed join, missing suppression, changed foreground state or storage uncertainty cannot become READY/releasable.
- **Explicit RECOVER:** only an unchanged job, newly proven idle C1, clean owner/foreground/storage state can move FAULT → CLOSING. Another suppressed frame is required before READY. No job rebinding, hardware fault clear, reset, forced stop or automatic release. Actual bad/gave_up/off hardware remains refused/RESET_REQUIRED; real sticky fields are never cleared by maintenance.

Existing one-request/result mailbox backpressure remains. A stopped audio callback cannot advance acquisition and therefore cannot grant permission. There are no new epochs/timers/unbounded scans; one job token is sufficient under the existing single publisher and suppressed-dispatch invariant. Zero is a valid wrapped token, not an unset sentinel.

Only `mix_block` publishes C1 work in the inspected source. Startup is unarmed, and foreground CPU2 controls are excluded. Target helper uses existing csync; no new cross-core synchronization/locks. New writable state belongs to CPU0, with only a probe fault write while IRQs are masked. C1 completion fields are read, never rewritten. Recovery checks idle before any mutable voice/ownership arrays; no assumption that a failed/held core is physically safe.

## XIP boundary: exactly what is and is not established

The existing C1 job publishes DONE **after** its job/T2 work, then remains in `.c1_text`. Matching DONE plus csync and no new publication is the nominal source contract for C1 RAM idle. Disabled/off/failed C1 is **not** accepted on the strength of `on==0` or a requested halt. Such configurations have maintenance unavailable in this checkpoint.

C0 still executes flash-resident audio/FX code **between** windows. A software READY receipt is not global XIP quiescence. The only new execution boundary is a bounded **no-I/O probe**:

1. Internal foreground caller, IRQs initially enabled, outside the excluded operation envelope. No production caller/transport exists. Existing irq_save/restore are not nested-mask APIs; ISR use is forbidden.
2. Validate READY/fences/window, publish window1, then use the existing IRQ mask primitive. A pre-mask C0 interrupt still cannot dispatch C1 or release the window.
3. Far-call a dedicated RAMFN leaf with no callback and only RAM state/mailbox reads plus csync. Revalidate job/health/gates there. No XIP disconnect or SPI access occurs.
4. On failure retain a FAULT fence. Clear window and restore IRQs only after the leaf returns. **XIP has remained ON on every path.**

Native uninstrumented probe disassembly has no calls; source marks target `.ram_text` and uses the existing far-call idiom. This is not PI32V2 link/disassembly or physical proof. Target compilation must establish section placement, literals/rodata placement, absence of out-of-section calls/outlining, caller IRQ context, C1 idle behavior and stack/timing margins. The native fixture mocks IRQ/RAM primitives and C1 fields; it does not execute SFRs or simulate cache/SPI/physical halt.

### Exact blocker to completing operational flash recovery

`firmware/hal/fm1_flash.h:fl_wait_ready` returns `-4` when its deadline expires even if WIP remains set. Both `fl_erase4k_ram` and `fl_prog_ram` then unconditionally call `fl_exit` and return. Their wrappers restore IRQs/return to flash-resident code. **No source proof establishes chip readiness before that return.** A foreground fault latch, correct C1 gate, or successful no-I/O probe cannot make a busy-NOR XIP return safe.

No destructive operation was used to investigate it, and that existing driver was not changed. Before real sample mutations: design/qualify a bounded RAM-resident fault policy that never resumes flash execution while NOR readiness is unresolved, plus fresh target call-graph/window/hold evidence. Do not mask the gap with a timeout margin, forced reset, automatic erase or arbitrary callback. Session/client binding and abandoned-transfer cleanup remain later work. The native sample permission function and independent journal-writer guard are unchanged and false.

## Qualification

Strict ASan/UBSan, no new exclusions:

- Lease fixture: **1104 checks per fixed split**,1103 rotating (one zero-token assertion is fixed-mask-specific). All14 nonempty four-track subsets plus rotating splits pass **twice**. Each history includes1000 suppressed steady-state blocks with unchanged actual host C1 job counts; at least30,000 suppressed blocks across the repeated matrix.
- Real host pthread C1 jobs/join; pending-publication versus ack; unsupported/off C1; job-counter wrap through zero; successful no-I/O probe; six actual HAL-probe guard vectors (on/gave_up/alive/bad/job/done); missing suppression; explicit release; same-job software recovery; unexpected-token terminal fault; window-busy refusal; bad/uncertain receipt before renderer inspection. Host mocks can restore injected observations between vectors; that is **not** production hardware recovery or clearing sticky target faults.
- Retained strict producer20,557, sample-refusal124, storage101, joined60,152, ownership51 checks pass/repeat. Retained inactive-lease fixtures ran before the final active-lease ordering refinement; those covered branches are unchanged, and the final lease fixture exercises the corrected ordering. No inherited failures repaired or relabeled.
- Fresh final-source **16 exact-parent PCM/state/RNG/admission/decoder pairs** with full features compiled in and maintenance unused: four personalities × C0/C100 × single/four-track histories. Match both1583764 source view and preserved canonical evidence.
- Default-off native `.text/.rodata/.data` bytes identical, BSS size identical. Source contracts independently check dispatch/ack order, C1 DONE publication, read-only helper, no-I/O leaf and unchanged sample deny boundaries.
- All eight sample slots remain refused with zero host NOR writes/erases. No target build, physical trial, SPI transaction, XIP disconnect or sanitizer suppression.

## Resources

Added lease object8B including padding, cumulative **21/32 explicit writable maintenance bytes**. No buffers, heap or persistent POOL. Native symbol/sizeof evidence includes all objects.

Partial native O1 retained fixture vs exact parent: **text+256B**, rodata/data/BSS/POOL size deltas0. Zero linked BSS growth absorbs layout/padding, not zero new state. Historical partial fixture increments sum640+448+1728+256=3072B since35b720b; this is **not a cumulative PI32V2 application measurement**. This generic fixture has an unsupported idle hook and does not include real target HAL/main reachability; the real helper and RAM entry need target size accounting. The separate plain host probe leaf is166B in this build, not target bytes and not summed as target savings/cost.

Native fixture `mix_block`464→464B; separate threaded lease fixture480B. Plain host RAM probe/wrapper frames8B each; host idle model32B, lease boundary16B. Different configurations are not comparable target stack bounds. Far-call cost/target wrapper frames, physical high-water, IRQ deadlines and XIP exclusion remain unqualified. The8192B complete-correction application ceiling remains a target gate, not a result.

## Reproduction and review boundary

```sh
python3 tools/u43b/resources_2a4.py --out /tmp/u43b2a4-resources-NEW
python3 tools/u43b/qualify_2a4.py --out /tmp/u43b2a4-focus-NEW \
  --parent-view /tmp/u43b2a4-resources-NEW/parent-view
python3 tools/u43b/check_2a4_sources.py
```

Fresh external output directories only; no new Git worktree, toolchain installation, large archive or target build. Source/text evidence is committed; executables/source views stay outside Git. Existing target collectors are not silently expanded or claimed valid for the new HAL files. Original24-file manifest remains unavailable; no verification claim.

GO: local independently reviewable CPU2 software lease + no-I/O boundary. NO-GO: completed operational XIP-off lease, NOR-timeout recovery, native/browser sample writes or physical installation. Review the blocker before any real flash-window implementation. No automatic next phase, .2b adapter, publication of this incomplete feature branch, Alpha1A modification, merge, flashing or release.
