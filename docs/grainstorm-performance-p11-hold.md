# GRAINSTORM PERFORMANCE P1.1 — minimal HOLD runtime

Parent: `0f067b41cf734780d2ba568c24cecc04fd4798f1` (A4.2).
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Isolated branch: `feat/grainstorm-performance-p11-hold`.
Implementation basis: completed P1.0 report in
`/workspace/artifacts/grainstorm-p1-hold-audit/architecture.md`.

This checkpoint is a **default-off, host-qualified development runtime**. It has
no hardware control, editor command, automatic activation, new musical parameter
or persistent field. An actual JieLi link is required before graphical controls.
It does not establish FM1 flash fit, stack safety, deadlines or listening quality.

## Runtime and source boundaries

`FELUCCA_GRAINSTORM_HOLD` defaults to 0; build.py rejects anything except 0/1
and rejects HOLD=1 without ALPHA=1. Existing ALPHA foundation prerequisites stay
unchanged. `grainstorm_hold.h` owns all cached values on serialized CPU0.

`ga_live()` retains the original bounded selection of the first eligible,
actually bound, nonpending admitted LIVE chord component. Only IO_LOCAL and
IO_MIDI can enter it. With HOLD enabled, the corresponding source-track seed is
replaced, even if its current target is excluded; excluded sources and muted
sources cannot replace a seed. A failed LIVE admission cannot replace it.
Velocity remains A1's source-track `m_vel ?: 96`, sampled before generated
admission. It is **not exact per-chord-component velocity provenance**.

Each seed contains a provenance ticket (never looked up as acoustic liveness),
pitch, response velocity, producer, originating MIDI channel and input key.
There are no retained LIVE gates, envelope references, pointers or allocations.
Four seeds do not reserve four requests. Normal LIVE ownership ends normally.

`ga_block()` calls `gh_begin()` after the previous C1 job has joined, before input
processing. `ga_end_events()` calls `gh_end_events()` after keyboard/MIDI/SEQ
processing, before closing the original event window and dispatching C1.
Continuing responses use the existing `ga_admit()` and timed releases unchanged.
The old shared 12-attempt/sec frame ceiling **and** 84 ms gate, one attempt/block,
four concurrent STORM requests, allocation refusal and depth-one LINK remain.

An eligible direct LIVE event sets `gh.live`, including probability misses, so
HOLD cannot consume its block. Direct processing always runs first. HOLD scans
at most four cache slots starting at a round-robin cursor, selects at most one
currently eligible source/target, then returns whether probability/admission
succeeds or fails. It never queues, retries, catches up or recursively seeds.
Continuous direct LIVE activity can starve HOLD, by design.

HOLD probabilities have their own xorshift32 stream, reset to `0x484f4c44` on
an acknowledged disabled-to-enabled transition. Repeated ON while already ON is
idempotent. ENERGY and LINK probability calculations match A1. HOLD probability
misses consume a private 84 ms/frame opportunity, preventing per-block rerolls;
actual admission attempts still use A1's shared limiter. Neither direct-response
nor synthesis RNG is borrowed. Configuration is read at each continuing response.

## Acknowledged command protocol

`grainstorm_hold_mailbox.h` is a single-foreground-producer / serialized-C0-consumer
mailbox, not a cross-core transport. It follows A2's aligned volatile 32-bit flags
and compiler publication barriers on the same core. Thread tests substitute C11
atomics; no locks, IRQ disable, busy wait or allocation is added.

Controlled development callers use `gh_request_on()` / `gh_request_off()`:

- ON returns 1 for publication, **not confirmation**; 0 means BUSY/refused and the
  caller must retry if still desired. It cannot publish over an outstanding
  packet, OFF, project fence, unacknowledged STORM STOP or exhausted generation.
- ON copies an immutable generation/OFF/project token before publishing ready=1.
  CPU0 validates all three epochs and the current PLAYING/OWNED/all-GRAIN domain.
  CPU0 writes GH_ON, GH_ALREADY, GH_BLOCKED, GH_STALE or GH_EXHAUSTED before clearing
  ready. Read the result after consumption, never infer success from publication.
- OFF has a separate acknowledged toggle lane. Repeated pending OFF coalesces;
  it cannot be overwritten by ON/configuration. CPU0 clears all seeds/disables
  first, then acknowledges. ON cannot overtake that acknowledgment.
- STORM STOP retains the existing A2 STOP request/acknowledgment protocol and
  calls the HOLD generation fence. Old ON tokens cannot survive cancellation.
- Panic/domain retirement uses the same fence. The generation saturates at
  UINT32_MAX rather than wrapping into ABA; subsequent ON fails closed until
  reboot. OFF and clearing remain available. No unrelated ownership is released
  by the HOLD fence itself.

Foreground never writes runtime seeds or ownership. This API has **no physical
control binding** in P1.1, and must not be called from C1 or multiple producers.

## Lifecycle

| Event | HOLD behavior |
|---|---|
| Eligible admitted LIVE input | Replace its one source seed with selected component values |
| Physical release / sustain release | Retain cache; ordinary LIVE release unchanged |
| ENERGY=0 | Suspend generation; retain seeds and private RNG position |
| Source mute | Suspend its continuing responses; retain seed; muted admissions do not replace |
| Target mute / target exclusion / LINK=0 | Suspend affected responses; retain source seed |
| Source removed from participation | Permanently clear its valid bit; re-inclusion does not restore it |
| Explicit OFF | Disable, clear cache, acknowledge; existing generated due records finish normally |
| STORM STOP | Disable/clear; original scoped STORM cancellation and bounded drain |
| Sequencer transport STOP | Does not disable HOLD; ordinary SEQ cancellation remains independent |
| CC123 | Clear MIDI-origin cached seeds matching original channel, even after LIVE release |
| CC120 | Clear matching MIDI origin plus source/current-target tracks in existing affected mask |
| MIDI routing invalidation | Remove cached MIDI origins no longer accepted by current routing |
| Panic / input overflow | Clear all seeds and disable; preserve original panic behavior |
| Project restore | Publish reset lane; CPU0 clears/disables before queued input, then acknowledges after events |
| Engine or unsupported mode transition | Preserve global foundation refusal/drain; disable/clear HOLD |

Project restore publishes only inside the **existing** project exclusion window.
No queue flush is added. A pending project lane prevents new ON publication.
At the next CPU0 boundary HOLD is disabled and any old ON token invalidated;
normal keyboard/MIDI event processing then consumes pre-load input while HOLD is
OFF. Only `gh_end_events()` acknowledges the project fence. A new explicit ON
therefore cannot pass it early or retroactively capture the ledger. The test
proves a queued pre-load MIDI note still becomes an ordinary accepted LIVE note,
without becoming a seed. All successful slot/editor-backup restores use
`project_restore_runtime()`. Existing project panic/invalidation retires old
pending allocator requests; no new pending-input policy is introduced.

HOLD OFF does not clear downstream effects, end generated timers early, or call
production release functions. Final-owner release, shared acoustic binding,
independent LIVE/SEQ/STORM cancellation and warm effect tails remain foundation
responsibilities. Existing all-GRAIN/voice-mode restrictions are not bypassed.

## Fresh host qualification

Machine-readable records: `grainstorm-performance-p11-results.json`.

- Final actual UI/allocator/chord/MIDI/HOLD lifecycle: **16,320,979 checks**;
  includes unchanged A2 **479,467** checks. Final warning-only test brace change
  was rebuilt and rerun with identical full output.
- Audible deterministic 262,144-block four-seed soak, frame wrap, round-robin,
  rate/capacity checks: PCM FNV64 `b6ee59729e931cdf`, 2,265 admission attempts;
  nonzero output required. Exact replay passed.
- Strict new control/allocator sanitizer gate: **1,964 checks**, no numeric exclusions.
- 100,000 OFF/ON epochs plus 100,000 concurrent actions/autonomous fences:
  strict ASan/UBSan and ThreadSanitizer passed; saturation, pending project,
  stale token and STOP backpressure cases included.
- 48 actual CPU2 histories (four modes × four failure cases × three splits),
  all with HOLD ON/capture/OFF/STOP and nonzero audio, plus exact replay passed.
- **96/96 exact-parent PCM/RNG/grain/admission/decoder signature pairs**, including
  the 24 C0 cases and all existing positive-C personalities. No DSP edits.
- Exact default-off complete production-TU assembly/data identity in ordinary,
  ALPHA, and ALPHA+T2+T3 profiles; linked native text/rodata/data bytes and BSS
  sizes identical with HOLD compiled out.
- Active LIVE/STORM playback with HOLD compiled in but OFF: exact-parent audio
  `d0cfe09d0bf43d1f`, legacy state `f91e1aca610fcee3`; direct RNG, grain RNG,
  ledger and complete A1 state match. Nonzero audio required.
- T1 **18,412,832** checks; lifecycle **738,596**; T2 **16,258,904** plus actual
  HAL thread/IRQ gates; T3 100,000 concurrent snapshots and 100,000 actual captures.
- Short envelope **152,924,099** checks; gate **42,069,041**; filter matrix
  **496,437**; filter transitions **3,553,312**; frequency response **612**.
  Browser 30-destination parity and actual register-access validator passed.
- Build configuration preflight: HOLD0 ordinary/ALPHA and HOLD1 ALPHA accepted;
  HOLD1 without ALPHA and invalid HOLD values rejected.

No new runtime failure was found. Initial test-driver attempts omitted the T2
HAL overlay/enable flag; those compile errors were corrected in the new runner,
without changing the historical tests. A misleading-indentation warning in the
new test was fixed; inherited monolithic test warnings remain in raw logs.
The initial allocator fixtures allowed silent output; final audible gates set
master gain/sample indices explicitly and require nonzero PCM.
Historical golden-input/sample-header mismatch remains inherited: exact-parent
comparisons use identical existing generated headers, not regenerated goldens.
The whole legacy DSP tests retain their existing signed-overflow/shift exclusions;
standalone mailbox/new control/numerical gates have strict ASan/UBSan without
those exclusions. No target compiler was installed or substituted.

## Native resources and limits

GCC 14.2 x86-64, -Os, same actual allocator/renderer benchmark with a reachable
controlled development caller:

| Section | Parent | HOLD0 | HOLD compiled in | Added |
|---|---:|---:|---:|---:|
| .text |111162|111162|113072|1910|
| .rodata |431416|431416|431448|32|
| .data |428|428|428|0|
| .bss |314696|314696|314856|160|

Explicit state: 4 × 16-byte seeds, 88-byte runtime, 40-byte mailbox = **128 bytes**;
linked BSS additionally reflects host alignment. `ga` stays 160 bytes, ledger,
track, grain and pool structures are unchanged. No target ABI assumption.
An unchanged A2 UI workload without the new controlled producer retained +1712
text, +0 rodata, +160 BSS; the fully reachable figure above is the safer estimate.

Seven alternating audible 32,768-block CPU-time runs: parent median 0.312999 s,
compiled-HOLD/OFF median 0.323935 s (+3.49%, approximately 0.334 us/block).
Individual ranges overlap; earlier simultaneous-build runs were noisier. These
are native observations, not a reliable target cost/deadline bound. Active HOLD
runs include additional musical work and have different audio/admission counts.

The native binary has one `ga_admit.isra.0` implementation (1591 bytes), with two
tail-jump caller sites, not two copies. HOLD-enabled target code marks ga_admit
noinline explicitly to prevent duplication at the second call site; the hostsim
attribute shim strips target attributes, so native assembly alone does not prove
JieLi behavior. Inspect actual target symbols/disassembly after the early link.

Native -fstack-usage: events_block 272 and mix_block 288 bytes unchanged;
new gh_end_events 64, gh_cc/gh_fence/gh_request_on 8 each; outlined ga_admit 256
(dynamic, bounded). Maximum individual fixture frame stays 1296. These are
**frames, not total call-chain stack high-water measurements**. New admission
call/tail-call and compiler spill costs require target inspection.

New housekeeping is constant-bounded: O(1) capture, four-entry invalidation,
at most four eligibility checks plus one private RNG draw/opportunity, and at
most one call to the existing bounded admission routine. There is no new decoder
traversal, audio-thread allocation, timer, logging, flash write or scheduler loop.
Existing total musical decoding can increase because continuing notes now exist.

A4.2's measured 2992-byte target margin cannot be reduced by native byte deltas.
FM1 HOLD text/RAM/stack/timing and OTA1 remain **UNQUALIFIED**. This branch is for
an early actual JieLi link, not hardware installation. No production HOLD caller
is retained by this slice; link-time elimination of unused development entry
points is possible and must be distinguished from a fully reachable build.

## Reproduction

Use a clean exact-parent source tree with the same generated headers and engine:

```sh
python tests/run_grainstorm_hold.py --out /tmp/p11-functional
python tests/run_grainstorm_hold_compat.py --parent-tree /path/to/clean-a42 --out /tmp/p11-compat
python tests/run_grainstorm_hold_cpu2.py --out /tmp/p11-cpu2
python tests/run_grainstorm_hold_regressions.py --out /tmp/p11-regressions
python tests/run_grainstorm_hold_resources.py --parent-tree /path/to/clean-a42 --out /tmp/p11-resources
```

Early FM1 C OTA0 links in the existing supported JieLi environment, using
**separate clean worktrees** for each flag value (wrapper preserves compact flags):

```sh
git fetch origin feat/grainstorm-performance-p11-hold
P11=$(git rev-parse FETCH_HEAD)
for H in 0 1; do
  git worktree add --detach "/workspaces/p11-hold-$H" "$P11"
  (
    cd "/workspaces/p11-hold-$H"
    git submodule update --init --recursive
    test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
    set -o pipefail
    FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD="$H" \
      FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 FELUCCA_SIZE=1 \
      ./build_coffee_grains.sh 2>&1 | tee target-build.log
  )
done
```

Compare actual app images, section/symbol reports, static RAM/pool, map and all
post-link validation. Confirm a single ga_admit implementation and inspect its
callers/stack before controls are authorized. Do not remove features, change
partitions or infer target timing from this report.

## Preservation and next boundary

P1.0's 12 existing worktree HEAD/status snapshots match, including unchanged H13
index SHA256. The original 24-file manifest remains unavailable; no claim of its
fingerprint verification is made. A4.2 navigation/UI, ownership identities and
capacities, modulation/ENV, storage formats, editor and engine pin are unchanged.

GO: isolated default-off development runtime and an early FM1 link.
NO-GO: graphical HOLD controls, hardware activation or performance/flash-fit
claims until target resource evidence is reviewed. No unrelated optimization,
ALPHA expansion, merge, flashing or release was performed.
