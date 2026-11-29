# G2a default-off allocator and completion observers

Review implementation only, UNCOMMITTED. Isolated branch
`audit/grainstorm-g2a-observers`, worktree
`/workspace/work/grainstorm-g2a-observers`, parent a8098663a86c91024969160e08d7f7f633edb3e6.
Original granular-quality worktree and all24 protected files are preserved.
No LFO2, audio ownership dispatch, creative events, parameter/storage/protocol/UI
changes. Option A remains selected; production activation remains NO-GO.

## Boundary and ownership

`FELUCCA_VOICE_OBSERVER` defaults0 in new voice_observer.h, included by voice.c.
Disabled calls are no-op macros without argument evaluation. No sidecar state
is compiled. Enabled instrumentation never writes voice age, allocator inputs,
RNG, decoder state, parameters or ENV caches. It observes real decisions, not
the ownership model's victim-selection test double.

voice.c observes: trk_note_on request/mute refusal, voice_room soft refusal,
voice_start actual start/reuse, mono same-selection coalescence, voice_kill
steal, pending queue slot/cancel, trk_all_off, engine_block reset/invalidation,
and track_render completion (including own-envelope early completion).
seq.c observes the existing panic boundary. fx.c reconciles completion mailboxes
after all per-part jobs and C1_WAIT, before downstream processing. Other audible
logic and engine_t ABI stay unchanged.

Each track owns eight uint64 slot generations, eight completion mailboxes,
per-slot bound/captured-note bytes, a16-entry diagnostic ring and counters.
Start/reuse increments private generation, never vage. Engine clearing emits
invalidation before clearing slots. Rendering only publishes a matching-generation
completion; C0 emits COMPLETE or STALE after join. A stale receipt retains its
old generation AND captured note and never changes a replacement voice.
No registry is installed: completion reconciliation emits observations only.

C0 produces ingress/control events. The owning renderer (C0 or C1) writes only
that part's bound/completed mailbox fields during rendering. C0 reads mailboxes
and writes traces after the existing barrier. No concurrent global sequence
counter, no atomics-as-barrier substitute, no per-sample operation. Internal
hook pointers must name the instrument's trk[].v arrays. Consumer drain is only
safe at these quiescent boundaries; the tests drain after each action/block.

## Bounds and overflow contract

Per-track ring cap16, total64 receipts, each16 bytes. Ring-full increments a
visible drop counter; it never blocks, overwrites unread records or changes audio.
This is a lossy diagnostic stream, NOT an ownership release queue. Maximum event
bursts without consumer service are not guaranteed lossless; queue replay/reset
can exceed16. Consumers must check drops/fault and reject incomplete traces.
The deliberate full-ring test proves bounded reporting, not lossless delivery.

Each render slot can publish once per admitted generation. Under normal control /
render / join ordering there is no allocator reuse while C1 is active. Conflicting
unconsumed mailbox generations set fault rather than silently overwriting. A late
old mailbox reconciles STALE; current binding stays intact. Near generation or
sequence wrap sets fault; no diagnostic serial wraps into a valid old identity.
Those faults do not refuse musical admission or panic playback.

Reconciliation visits exactly4x8=32 mailboxes/block. At most32 mailbox receipts
are processed per pass. A completion check runs per rendered voice/block, not per
sample. voice_kill pointer lookup is bounded32 comparisons. Emission and generation
advancement are O(1). One GRAIN request can start at most3 members; other engines
retain the existing8 cap. Pending replay can process the unchanged4 entries,
causing multiple starts/steals; no new event-processing loop or retry is added.
Trace draining is bounded by16 per part. These are operation bounds, not cycles.

## Test-only producer refinement

OM_GEN retains its existing numeric value and is explicitly aliased OM_SEQ.
OM_STORM is a new private model owner, not a modulation source or persistent ID.
om_stop_storm cancels only STORM requests, including queued ones. Existing
om_stop cancels SEQ and optionally ARP; om_disable drains all generated classes.
The model remains disconnected from firmware. LIVE+SEQ+STORM at one pitch share
an acoustic group in all four modes. Tests cover independent stopping, stale
replaced STORM tickets, capacity exhaustion/recovery and queued cancellation.
Off/cancellation does not allocate or require a spare request/queue slot.
ARP remains separate: its held input chord is not an acoustic lease. The existing
include_arp flag is a model caller policy, not a decision about INT/EXT ARP Stop,
future seed observation or simultaneous ARP/SEQ/STORM scheduling. Input/chord
acceptance, producer keys and that arbitration remain future integration gates.

## Qualification and evidence

New voice_observer_test compares emitted start-slot masks with independently
snapshotted actual v.age changes, and completions with active transitions. It
exercises all four modes, repeats/coalescence, mute refusal, real shared-budget
steals, normal releases, all-off/panic, legacy pending cancel/replay/reset and
stale generations. It does not change victim ranking to fit the model. The
pending fixture enters the existing four-block transition state directly; it
is not a new UI or ownership policy. Lossless caller-aware admission receipts
are NOT inferred from current pitch-only pending records.

Initial measured conformance:46976 assertions,168 receipts, deterministic trace
4914732db2907caf. Baseline, observer-off and observer-on semantic track/age/RNG
and PCM hash:95efa51a14f3b3eb. Strict metadata harness99 checks includes late
completion with replacement note, bounds/overflow and wrap fault behavior.
Whole-mixer tests keep historical signed-overflow/shift exclusions; strict new
metadata and model tests retain full signed-overflow checking.

voice_observer_cpu2_test is the existing threaded diagnostic scene harness with
post-join per-track receipt hashing/draining. Four selected GRAIN/mixed scenes
match every split including receipt order within each track; it is not global
cross-core chronological ordering, TSan or target timing. Its inherited printed
29-scene denominator is broader than the actual four selected scenes.

Fresh disabled granular24 and matrix96 gates pass. Accepted MOD ENV.1 diagnostic
traces match exactly with gate off AND on; all12 frozen history-dependent PCM
captures match with gate on (WIN, per-voice PITCH, event-time VEL, factory and
empty-user sine sources). No ENV lifecycle correction is made.

Model refinement:1606303 strict checks,506111 events, max24052 instrumented
loop visits/event, zero modeled allocations. Model size remains1656 bytes;
optimized model object text9563 versus prior9403 (+160), data/BSS0 caller-owned.
Existing G1 baseline gates and all inherited failure counts are rerun separately.
The first model driver hit missing isolated submodule metadata; private external
metadata fixed that setup. An intermediate fingerprint guard detected edits
made during review; it invalidates that combined driver run, not its individual
baseline test results. Final qualification must run with no concurrent edits.
No failed existing assertion or golden is changed.

Reproduction from this clean-derived but uncommitted worktree:

```
python3 tests/run_voice_observer.py --out /tmp/observer-new \
 --baseline-tree /tmp/matrix-requalification-a809/source --env-fixtures /tmp/mod-env1
python3 tests/run_granular_quality.py --sanitize \
 --oracle-tree /tmp/matrix-requalification-a809/preset-base --out /tmp/observer-quality
python3 tests/run_mod_filter_smoothing.py \
 --base-tree /tmp/matrix-requalification-a809/smoothing-base --out /tmp/observer-matrix
python3 tests/run_grainstorm_ownership_lifecycle.py --out /tmp/observer-model --regressions
```

All output paths must be fresh/external. The first driver requires the accepted
external MOD ENV.1 source/evidence hashes and fails if unavailable or changed.
The baseline G1 runner archives immutable production; new conformance and PCM
runners compile the isolated edited production source. These are distinct gates.

## Resources

Explicit observer storage1696 bytes (424/track, uint64 alignment on native host).
No voice_t/track_t/grain/engine-reservation or serialized structure grows.
Native -O2 DSP benchmark: baseline/off text551087 data16604 BSS306472; enabled
text552791 data16604 BSS308200. Thus default-off delta0/0/0; enabled text+1704,
data0, executable BSS+1728 (1696 object bytes plus32 layout/alignment effect).
Disabled binary has no vo_tracks/vo_emit/vo_reconcile symbols. These are host
benchmark numbers, not target flash totals. Compiler stack reports are retained
in /tmp/g2a-observers/resource; no target high-water or CPU deadline measured.
Generation arithmetic cost on JieLi and false sharing between track sidecars
require real profiling before enabling diagnostic hooks on FM1.

## GO / NO-GO

GO for review of default-off diagnostic observers, subject to final fresh gates.
The observer ring is intentionally not a lossless production ownership channel.
GO only to separately authorized production-ownership design/integration work;
not to activating it: require accepted input/chord markers, real allocator
receipt coverage, protected worktree conflict handling, complete controllers /
queues / mode changes and robust required-release delivery. Preserve old off
path and MOD ENV.1 history. No model queue policy may replace legacy behavior
implicitly. Production playback activation remains NO-GO pending those gates
and target map/stack/timing. No target fit claim, commit, push, merge or flashing.

## Final qualification (review checkpoint)

Final hook driver `/tmp/g2a-observers/final-hooks/results.json`: all eight gates
pass, including independently compiled baseline/off/on, repeated trace, strict
metadata, CPU2, ENV off/on and12/12 ENV PCM. Final model driver
`/tmp/g2a-observers/final-model.log` passes its no-concurrent-edits fingerprint
guard AND the full G1/frozen/legacy regression classification. Inherited failures
are exactly ratchet5, SEQ2, motion30, diagnostic MIDI15; shipping MIDI/CPU2 build
failures remain ANALOG_PRESETS/PM_COUNT. No new sanitizer finding or regression.
The earlier review-time driver failure is superseded, not hidden.

Default-off granular quality24 and positive-C gates passed at
`/tmp/g2a-observers/quality.log`;96 baseline pairs, active-smoothing signatures
and filter/CPU2 gates passed at `/tmp/g2a-observers/matrix96.log`.
Native compiler stack frames: voice_start96→112, mix_block192→208 (+16 each);
vo_emit16, vo_finish8. These are compiler frames, not full call-chain or target
high-water measurements. An additional freestanding x86-32 geometry probe gives
receipt16, track420, total1680 bytes versus native1696. Neither is a JieLi ABI
measurement; target link/stack/deadline remains unqualified.

GO for default-off diagnostic-observer review, with the explicit lossy trace
contract. Conditional GO to a separately approved lossless production receipt /
accepted-input integration slice; NO-GO to using diagnostic drops as ownership
semantics or activating production ownership/playback. The STORM/SEQ model
refinement is proof only, not dispatch integration. No commit has been made.
