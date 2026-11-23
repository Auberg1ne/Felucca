# GRAINSTORM G1 — existing scheduler qualification

Baseline: `aeddb4b48a6be2c06f1bc37e7e7c0a85cf0c0627`.
Reference: `grainstorm-architecture.md`. This is **test-only**: no new production
scheduler, event format, parameter, source, editor control or GRAINSTORM mode.
LFO2 remains postponed. This commit must contain only this report and the three
new `grainstorm_g1*` / `run_grainstorm_g1.py` test files.

## Isolation and reproduction

```sh
python3 tests/run_grainstorm_g1.py --out /tmp/grainstorm-g1-new --regressions
```

Use a fresh output directory. The runner archives the exact baseline and its
pinned engine submodule into that directory, without checking out/resetting,
stashing, cleaning or editing the user's worktree. It checks generated DSP
headers against the baseline's frozen fixture hashes. It records dependency and
source SHA256 manifests. This always tests the **named baseline**, not whatever
uncommitted firmware happens to be present. It remains reproducible after the
G1 test-only commit; baseline ancestry is checked, not equality with current HEAD.

Inside the disposable copy only, the runner adds transparent observers around
SEQ note-on/off calls and a counter at GRAIN's ADPCM decoder entry. Each observer
calls the original voice function once. The real `events_block()` and sequencer
run; no substitute scheduler or simulated voice allocator supplies results.
An uninstrumented binary and an observed binary must produce the same frozen
runtime digest over lane positions, sequence note counts, voice ages/gates and
shared RNG over5,000 blocks:

```
state=95f05fb2ae1195fb rng=2cc55555 decodes=0 allocations=0
```

That digest is intentionally a named subset, not a claim of hashing every byte
of runtime memory. Event trace ordering and timing have separate assertions.
Source files in the disposable copy are restored before running old regression
suites and their source manifest is checked again afterward. Only the copy is
restored; none of the user's interrupted work is touched.

G1, filter and numerical kernels use ASan+UBSan with signed overflow enabled.
Existing whole-UI/mixer suites retain their historical signed-overflow/shift
exclusions, recorded in the runner; they are not strict qualification of every
legacy mixer expression. No sanitizer check is disabled on the new G1 code.

## Coverage and passed results

**21,087,781 G1 assertions pass**, including:

- Four real lanes, all lengths1..32 across BPM40/80/120/160/200/240. Independent
  elapsed-sample reference checks position, wrapping and dispatched notes over
 34 steps.32-step support uses existing64-step storage, not a new allocation.
- Simultaneous first events and deterministic ascending track dispatch order
  at equal control timestamps. The production order is per-track release/on,
  not a new globally sorted queue of all note-offs before all note-ons.
- All percentage values0..100 with independent xorshift reference; exact shared
  RNG advancement.100% consumes no probability draw;0% consumes a draw but never
  triggers. Two probabilistic lanes consume the existing shared stream in order.
- Ratchets1..4 across four tracks, scheduled within one CTL32 quantum of the
  reference positions; one chance decision per ratcheted step, not per hit.
- Every condition including all nine ratio conditions, FILL and !FILL over
 12 loop phases. Conditions do not consume a probability draw. In the baseline,
  a step can have a percentage **or** a condition, not both independently.
- Swing0/25/50/75/100, simultaneous four-lane playback and live tempo changes
 120→240→80; independent odd-length3/5/7/16 swing models.
- Actual `events_block()` USB/TRS-source clock dispatch (sources1 and2), Start,
 97 clock pulses, fractional conversion, independent3/5/7/16 lane positions,
 Stop, Continue and500ms missing-clock shutdown. This tests shared wire clock
 routing; the separate MIDI-drift suite covers byte parser/long-run details.
- Repeated seeds give identical position/voice/RNG digest; a different seed
 changes it. Track selection/UI redraw does not supply a clock in this harness.
- Distinct live MIDI and sequencer notes coexist and release independently.
  Same-pitch counterexamples in both directions are verified below.
- **Zero malloc/calloc/realloc/free calls during tested `events_block()` calls**
  using link wrappers, and zero observed `gr_dec()` entries. Scheduler-only G1
 does not render audio; this is not a claim that ordinary audio rendering needs
 no sample decoding.

These are note **dispatch** observations, not a guarantee every request admits
an audible voice under the global voice budget. Existing allocator/steal policy
is still authoritative. State-independent hard limits, engine-change fades and
actual decoder loads remain the existing regression/target qualification domain.

## Confirmed limitations, not fixes

1. **Same-pitch SEQ/live-MIDI ownership is unsafe.** A SEQ gate-off can release
   the same-pitch MIDI voice even while `midi_note_held()` remains true. Conversely,
   MIDI-off can release a same-pitch sequencer voice while `seq_n` still owns it.
   These are explicit passing *counterexample* assertions, not tests claiming
   safe ownership. G2 must not promise concurrent same-pitch safety yet.
   Relevant baseline: `seq.c:895–903`, `voice.c:444–474`,
   `midi_control.c:55–64`, `seq.c:685–698`.
2. Probability RNG is shared with other legacy consumers; enabling an additional
   probabilistic lane changes subsequent draws. No independently owned storm RNG
   has been implemented. Preserve this legacy behavior unless an opt-in new
   contract is approved (`seq.c:957–963`, `libc.c:79–85`).
3. Swing parity follows the **local modulo step index**. An odd-length loop
   repeats its long step at wrap; it need not align every nominal subdivision
   with an even-length lane. The harness qualifies that behavior, rather than
   silently imposing a global alternating swing phase (`core.h:386–399`).
4. Scheduling is CTL32/block quantized, about0.726ms at44.1kHz. Internal BPM
   changes reinterpret current sample positions against the new duration;
   this is not a guarantee of musically phase-continuous rescaling. Existing
   external-clock tempo handling has its own fractional-rescale policy.
5. G1 does not add a bounded catch-up queue for extreme stalls or external bursts;
   existing `seq_tick()` still has its legacy catch-up loop. There is no new
   single-grain trigger API, parameter-lock domain, matrix AMT event type,
   independent chance+condition field or separately persisted storm bank.
6. No engine render, CPU2 job, device UI or storage call is inserted into the
   G1 scheduler. No extra per-sample work has been introduced. Direct note
   retriggering remains voice-level, not a promise of exactly one new grain.

## Existing regression classification

All old regressions below are compiled from the exact archived baseline, after
observers are removed. Therefore their failures are inherited baseline findings,
not introduced by the new tests. Logs remain in the output directory; no existing
assertions, fixtures, goldens or production tests were edited to make them pass.

| Suite | Result |
|---|---|
| New G1 strict scheduling/ownership evidence |21,087,781 assertions pass |
| MIDI long-run phase |Pass |
| Original filter transitions |3,553,312 strict checks pass |
| Short envelopes |152,924,099 strict checks pass; known306 endpoint-silent cases remain fixed |
| STUTTER gate |42,069,041 strict checks pass |
| Existing ratchet whole UI/storage suite |5 baseline assertion failures; core playback/ratchet checks pass |
| Existing SEQ1.5.5 whole UI/storage suite |2 baseline assertion failures |
| Existing motion whole UI/storage suite |30 baseline assertion failures |
| Existing MIDI-control suite, shipping profile |Cannot compile: retired `ANALOG_PRESETS` referenced by the test |
| Same MIDI-control suite, diagnostic multi-engine profile |15 baseline assertion failures; not a shipping-mode qualification |
| Existing CPU2 test, shipping profile |Cannot compile: retired `PM_COUNT` referenced by the test |
| CPU2 diagnostic multi-engine profile, GRAIN filter |All four selected GRAIN/mixed scenes match single-core output at every tested split; ASan/UBSan with inherited exclusions, not TSan |
| Frozen granular PCM/state |24/24 exact golden matches, each rendered twice identically |

The CPU2 harness prints “0 of29 scenes differ” even when SCENE=GRAIN selects
only four; this report counts the four actually exercised scenes.
The runner's success requires G1 and its frozen digest to pass. Optional legacy
suite statuses are printed and saved individually, including build failures;
a zero G1 runner exit is **not** shorthand for a completely passing legacy suite.

## CPU, memory and safety implications

Production deltas attributable to G1: **text0, data0, BSS0, engine-memory0,
persistent storage0, target stack0 and audio-callback work0**, because no linked
firmware source/build inputs are changed by G1. The interrupted LFO2 differences
are excluded from those statements. No target executable was built or measured;
zero source impact is not an FM1 deadline/flash qualification.

The bounded32768-entry trace is host-test storage only (16-byte events,512KiB
on the tested host), plus counters and the ordinary host simulator. It is never
added to firmware. Link wrapping and observer overhead are test overhead, not
an estimate of a future storm scheduler. Four existing lanes remain inside the
same control-boundary event pass before CPU2 render dispatch; rendering and
sample admission are untouched. Dedicated target timing/stack/load measurement
is still required for any future audible implementation.

## Recommended G2 slice and stop gates

Start with an explicit test-only opt-in using the existing four step banks:
monophonic NOTE/OFF/RETRIGGER, lengths1..16, original clock, bounded event work.
Keep legacy ARP and a second note producer mutually exclusive per enabled track.
Before permitting live/SEQ same-pitch concurrency, add and test an explicitly
owned note-origin ledger/refcount policy (or enforce a clearly documented exclusive
performance mode). A new off must not kill another owner's held note. Preserve
legacy disabled PCM/RNG bit-for-bit.

Qualify deterministic, independently owned event RNG separately before changing
probability semantics. Keep genuine grain triggers, matrix events, new locks,
32-step editing and persistence changes out of that first audible slice. No
parameter IDs, format versions, NOR regions or editor capability tags are
allocated by G1. G2 remains a proposal, not implemented here.
