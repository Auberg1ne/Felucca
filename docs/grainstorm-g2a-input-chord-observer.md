# G2a default-off accepted-input/chord outcome observer

## Recovery and scope

Original protected worktree: `/workspace/work/coffee-grains-filter-transition`,
`feat/coffee-grains-granular-quality`, a8098663a86c91024969160e08d7f7f633edb3e6.
Its 24 fingerprints, empty index and suspended LFO2 work were preserved. The
independent clean FM1 matrix branch at a809866 was not used for implementation.

Active isolated worktree: `/workspace/work/grainstorm-g2a-observers`,
`audit/grainstorm-g2a-observers`. Recovery found HEAD36d36fa and exactly the nine
mirror files recorded by `/tmp/g2a-mirror/final-review.json`; no subsequent Part A
or Part B changes existed. All nine matched their saved SHA256 values. Review
accepted the independent mirror, generation/revision behavior, post-barrier and
held-core fallback reconciliation, identity-exhaustion containment and default-off
elimination. Saved focused, strict metadata, allocator, CPU2, compatibility and
resource evidence was reused, not recreated.

Part A was committed separately as
`e7e69929ef93d9d46fc428ef3cc2a56b2b6279d9` (nine files). Statements that the mirror
was uncommitted in its historical qualification document describe that earlier
review checkpoint. Part B is deliberately UNCOMMITTED for review.

Option A remains selected. This is observation, NOT production ownership,
owner-aware release dispatch, activation/drain or STORM playback. No persistence,
parameter, modulation, editor, UI, engine reservation or acoustic policy changes.

## Actual production integration

- `firmware/src/voice.c`: includes `input_observer.h` after `voice_lifecycle.h`.
- `voice_lifecycle.h::vl_end`: optional synchronous `io_allocator` call after the
  real allocator completes and releases its transaction pointer. It does not
  replace or consume the existing `VL_RESULT` callback.
- `seq.c::key_on/key_off`: original physical key index, mapped root, original
  track, exact expanded/stored component list, dispatch versus local sharing.
- `seq.c::input_on`, `arp_add`: ARP input routing, duplicate held pitch, full16
  held-note list. `input_off` observes the existing MIDI-held release guard.
- `seq.c::arp_chord/arp_chord_off/arp_silence/arp_off/arp_fire`: ARP output
  allocator calls separately labeled through IO_ON_/IO_OFF_.
- `seq.c::seq_step/seq_release`: independently labels SEQ output; no STORM source
  is generated. Existing ratchet/tie/slide behavior and dispatch order remain.
- `seq.c::events_block`: observes panic cleanup at the existing panic boundary.
- `midi_control.c::midi_play/midi_release`: channel, original incoming note,
  original assigned track, exact chord component list, input sharing and actual
  allocator outcomes. `midi_note_event` observes pedal-deferred release;
  `midi_forget_track` observes existing cleanup; `midi_control` observes controller
  channel/CC/value without changing the controller handler.

The adapter does NOT intercept a generic MIDI encoding or replace note functions.
It does not borrow ENV, DSP phase, RNG or an engine buffer. `chord.c`, allocator
ranking and existing input acceptance/held arrays are unchanged.

## Observation contract

`FELUCCA_INPUT_OBSERVER=0` by default. Enabling it requires
`FELUCCA_VOICE_LIFECYCLE=1` (compile-time error otherwise). Disabled macros do not
evaluate arguments; SEQ/ARP macros expand to the original allocator call. No
input observer storage or processing remains in the disabled binary.

`IO_EVENT(event, result)` is a synchronous, read-only consumer hook. Both pointers
expire on return. A consumer must copy required fields, must not reenter dispatch,
allocate, block, mutate audio/allocator state or retain pointers. The shipping
sink discards observations. Test sinks copy bounded records. No new event queue
is introduced and no queue is an authoritative lifecycle channel.

Each invocation carries a monotonic transaction serial, producer, original input
identity, press serial, original track, operation and component index/pitch.
Local identity is physical key0..26 plus original track; mapped input root is
separate. MIDI identity is channel0..15, original note0..127 and original track.
USB/TRS share that identity exactly as existing firmware does; no fabricated port
ownership is introduced. Repeated MIDI notes execute the existing old release,
then a new press serial. Repeated direct keyboard presses emit replacement
observation and a new serial. Actual hardware scan repeats remain unchanged.
Pedal deferral retains the press tag until real `midi_release` or cleanup.

Component records distinguish dispatch, shared upstream suppression, MIDI-held
release suppression, ARP input routing/capacity and MIDI chord fallback. ARP input
has a distinct producer label while retaining the original LOCAL/MIDI identity.
ARP output and SEQ have distinct producer labels; STORM is reserved privately but
never dispatched. An ARP output does NOT claim a unique originating held key:
held-list sorting, chord aggregation, HOLD and generated octave notes prevent that
inference. Their ancestry and future owner/group rules remain explicit gates.

The real `vl_result_t` reports start/retarget/steal/release masks, candidates,
selected pitch, refusal/coalescence/partial flags and pending snapshots/tokens.
A synchronous consumer may inspect the mirror's C0-owned slot generations and
binding revisions while processing these masks. These are allocation observations,
not accepted owner handles. Pending replacement/cancellation and engine replay
use the existing four-entry queue and mirror tokens. Replay without an enclosing
input is INTERNAL with the original `result.replay` link; no redundant pending
owner table is added. An offline trace can correlate that token to the input
transaction. Direct unadapted allocator calls are explicitly INTERNAL.

A snapshot or press tag is never authority to release a voice. Saved observations
cannot mutate newer generations. Mirror completion publication/reconciliation
remains independent and authoritative for implemented physical lifecycle state.
A dropped diagnostic record, tag overflow or consumer absence cannot damage it.

## Existing admission policy observed, not redesigned

- POLY expands up to4 chord components and submits them individually. All4 may
  be retained by a key/MIDI chord even though GRAIN's acoustic cap is3; a later
  component may reuse a voice admitted for an earlier one. This is whole expanded
  input retention with partial simultaneous acoustic representation, not an
  atomic all-or-nothing chord allocation. A started mask is not a sustained
  four-voice acceptance promise.
- MONO/LEGATO/UNISON chord construction returns only the root. Omitted tones are
  intentionally not components, not three allocator refusals. LOW/HIGH priority
  candidates can be retained but not selected acoustically; LEGATO retargets a
  binding without allocating a new generation. UNISON can admit a partial group
  under shared budget pressure; flags and masks report the actual allocation.
- Keyboard sharing and MIDI sharing are not symmetric: keyboard `key_on` checks
  other local keys; MIDI checks local and MIDI holds. Existing pitch-only release
  and same-pitch allocator reuse remain unchanged, including the previously
  documented sequencer/live ownership conflict.
- ARP stores at most16 unique held pitches. An input chord partially fitting this
  list can retain4 expanded key components while only1 fits. There is no invented
  whole-chord rejection/rollback. Duplicate and full-list cases are visible.
- MIDI has24 chord-history entries; when full it falls back to the original root.
  The test qualifies both fallback and exact release of stored components.
- Engine-transition pending queue remains4, pitch-deduplicated, replacing its last
  entry on overflow. Existing cancellation compaction/replay and tokens remain.

There is not yet a production definition of whole-chord logical owner acceptance,
partial owner acceptance or future admission rollback. Observation does not choose
one. Accepted but currently silent candidates, pending, refused, upstream-shared
and acoustically admitted components are intentionally distinct evidence.

## Capacity, failure and threading

State is explicitly owned by the observer, exclusively on C0. It contains64 sparse
press tags and4 transaction contexts, not a complete request ledger or a2048-note
MIDI table. A tag stores no acoustic bindings, ownership count or expanded chord.
When all tags are occupied, existing tags are preserved and new inputs have
press0 plus IO_OVERFLOW; the saturating exhaustion counter increments. Unknown
later releases have IO_NO_ID. Playback and release continue normally. Clear/forget
frees matching tags only; it does not alter original input arrays or release notes.
Serial exhaustion produces an explicit fault flag and no new press identity.
No serial reset is performed during live cleanup. Cold BSS initializes state.

More than4 nested observations suppress nested diagnostics and count overflow;
normal source paths do not nest a consumer callback, and consumers must not
reenter. Tests exercise6 balanced nested calls. The uint8 nesting counter is not
an arbitrary recursion service; call-stack or hostile consumer recursion is not
supported. There is no realtime heap, wait, per-sample ownership scan, extra RNG
or decoder operation.

Per observed local/MIDI begin: at most64 tag probes. Clear:64 probes. Components
are the actual bounded lists (at most4 per input chord). Begin/end are constant
outside tag lookup. A normal four-tone allocator dispatch emits at most10 records;
ARP duplicate/full detail may add up to8 routing records (a conservative14 total
for four inputs routed without acoustic dispatch). Controller CC123 may invoke
up to128 existing note releases; it can therefore multiply input-observation work.
CC120 may visit4 tracks. Existing MIDI queue is64; `events_block` drains it while
producers may refill it, so no newly proven fixed per-audio-block processing bound
is claimed. No new event propagation or retry loop is added. A future activation
must budget high-rate input and controller cleanup, not just rendering.

C1 never touches input tags, transaction contexts or the consumer. It only writes
mirror slot completion under the existing job ownership. C0 reconciles after
C1_WAIT; a failure holds C1 before discarding publication and fallback. No64-bit
atomic access is assumed. No CPU2 synchronization code was modified for Part B.

## Qualification and resources

Final results and commands are retained under `/tmp/g2a-input`; see final report
below. Whole-render suites retain their explicit historical signed-overflow/shift
exclusions; isolated input metadata uses full ASan/UBSan with no exclusions.
This distinction does not hide any new metadata arithmetic violation.

Reproduction from this isolated tree (artifacts outside checkout):

```
python3 tests/run_input_observer.py --out /tmp/input-observer-new \
  --baseline-tree /tmp/g2a-input/parent
```

The parent archive must be e7e69929 with the pinned engine and generated headers;
the runner checks the parent source files against that exact commit. New test
files are not copied from suspended count126/LFO2 work. `input_observer_test.c`
uses actual UI/input/chord/MIDI/allocator/render sources. The strict minimal test
uses the actual observer/mirror headers with tiny acoustic structs, not a
substitute implementation. `input_observer_cpu2_test.c` exercises actual MIDI
input with the established four failure/split policies. The microbenchmark uses
a discarding sink; it does not measure trace serialization or production ownership.

Measured native geometry: press tag16 bytes, event/context40 bytes, total1216
bytes (alignment8). Available freestanding x86-32 geometry: tag12, event/context32,
state924 bytes. Neither is a JieLi ABI result. No voice/track/grain record, engine
reservation, parameter, project/preset size or audio buffer grows. Final executable
size, compiler frames and timings are reported separately; static object sums do
not silently equal linker BSS due to alignment. Target link, stack high-water and
callback deadline remain unqualified. The unavailable JieLi SDK/toolchain was not
installed and no build-infrastructure work was resumed.

## GO/NO-GO and next slice

GO for review of default-off accepted-input/chord observation, subject to final
qualification evidence. Part B remains uncommitted. GO for the separately
committed mirror as default-off physical lifecycle infrastructure.

NO-GO for owner-aware release, active ownership, activation/drain or STORM playback.
Tags and traces are not a lossless accepted-input ledger. Next smallest slice is
an explicit bounded accepted-input/component ledger design and test-only adapter
using these observed policies and synchronous results, with admission/refusal,
repeated input and chord all-or-partial semantics approved before connecting
releases. It must cover LIVE/SEQ/STORM/ARP separately, pending identity transfer,
shared voice/group eligibility, generation faults and mode changes. Target RAM,
stack and worst-case controller/input timing are additional gates. Do not borrow
cached ENV as liveness or silently impose model queue/allocator policy.

The December1 FM1 matrix build at a809866 excludes all later mirror/observer code;
it cannot qualify their target memory or timing. GRAINSTORM creative ALPHA features
remain deferred until the ownership FOUNDATION is qualified.

## Final qualification evidence

Fresh results (external evidence, not recovered claims):

| Gate | Result |
|---|---|
| Actual input/chord/allocator qualification |34719 checks; deterministic replay|
| Strict actual input metadata headers |272000 checks,416000 events; full ASan/UBSan|
| Parent / both disabled / mirror only / input enabled / diagnostics also enabled |Exact PCM/state `adf6efe7306a0591` in all5 builds|
| Final event trace (enabled and both, repeated) |`5ac07c2294a194b1`|
| Actual MIDI CPU2 |28 off/on exact pairs:4 failure policies ×7 splits|
| Reliable mirror real allocator with input observer enabled |142823 checks; trace7a60b31953f77b24; repeated exact|
| Strict mirror metadata |320004 checks /32000 slot lifecycles; repeated exact|
| Refined G2a.3 model |1606303 checks /506111 events; repeated exact, zero modeled allocations|
| G1 |21087781 checks; passes|
| Frozen granular fixtures |24/24 exact, repeated; positive-C quality gates pass|
| Matrix smoothing |96 exact baseline pairs;4 intended pre-smoothing differences preserve RNG/admission/load;8738 strict smoothing checks|
| Filter/envelope/gate |3553312 /152924099 /42069041 strict checks pass|
| Diagnostic observer + ENV |All8 gates pass; ENV traces and12/12 PCM exact|
| Persistence/NOR and user presets |5804-check suite and preset gate pass|
| Strict physical preset-bank / C persistence / stable editor / C editor |26299 /109035 /2909 /2663 checks pass|

Input fixture observed256 transactions with starts,16 retargets,7 steals,3 pending
replays,1 partial UNISON result,21 refused components,6 queued results and7
accepted-but-not-selected candidates. Detail observations include235 shared,
1 MIDI-held release suppression,17 ARP-full and2 chord-history fallback records.
These are fixture coverage counts, not maximum event rates or capacity promises.
Final explicit scenes prove4 retained POLY components /3 acoustic gates and a
four-tone ARP chord with1 newly retained held-list pitch /3 full-list outcomes.

Evidence paths: `release-focused/{results.json,on.log,metadata.log,cpu-*.log}`,
`additional/{mirror.log,mirror-metadata.log,model-final-1.log,model-final-2.log}`,
`broad-results.json`, `quality.log`, `matrix96.log`, `observers/results.json`,
`g1.log`, `storage/results.json` and `current-legacy/results.json` under
`/tmp/g2a-input`. Final focused qualification includes the added partial-chord
scenes and corrected original-root field at BEGIN. Broad runners had already
started before that event-field-only enrichment; they discard event payloads.
The affected event-field checks and exact PCM/state variants were rerun against
final code; no exhaustive unrelated investigation was repeated.

An initial auxiliary model compile omitted the model's required malloc/calloc/
realloc/free linker-wrap flags. It failed to link, not a firmware/test regression.
Rerunning with its existing documented flags passed twice; original error logs
are preserved. No test or production source was changed to bypass that error.

Current-source inherited failures remain ratchet5, SEQ2, motion30, diagnostic
MIDI15; MIDI drift passes. Saved shipping-profile MIDI/CPU2 compile blockers
ANALOG_PRESETS/PM_COUNT remain outside scope. No new functional or sanitizer
regression was observed. Preserve the matrix LP-closing probe limitation:
smoothing is not a universal click-elimination guarantee. Cached ENV's characterized
history-dependent behavior was not corrected or used for ownership.

### Native resources

All measurements below use the same -O2 host full-render benchmark with discarding
input sink. GNU `size` text aggregates code, read-only data and related sections;
it is not a target flash image measurement.

| Build | size text | size data | BSS |
|---|---:|---:|---:|
| Parent / all disabled |551087|16604|306472|
| Mirror only |553667|16604|308168|
| Mirror + input |556150|16604|309416|
| Mirror + input + diagnostics |557598|16604|311112|

Part B increment versus mirror: +2483 text /0 data /+1248 BSS. Actual .text section
increment2319; .rodata decreases16 due compiler layout; .data unchanged. Combined
mirror/input increment versus disabled: +5063/0/+2944. With diagnostics:
+6511/0/+4640. These are measured linked executable deltas, not sums of standalone
objects. Explicit native state sums are2896 bytes for mirror/input and4592 with
diagnostics. x86-32 explicit mirror/input sum2600 bytes (not a target result).
Disabled binary has no io_state/io_begin/io_allocator symbols and matches parent
text/data/BSS exactly. Engine reservation remains51552 bytes; no grain/track or
audio-buffer growth.

Native compiler frames: io_begin40, io_component8, io_route8; MIDI release64,
trk_note_on240, trk_note_off160, mix_block192, unchanged versus mirror-only for
those latter frames. Inlining varies with consumer/diagnostic configuration;
these are not call-chain high-water or target stack measurements.

Sequential five-run full-render medians, ns/frame (CLOUD C50):

| Tracks | Disabled | Mirror | Mirror/input | With diagnostics |
|---|---:|---:|---:|---:|
|1|77.528|80.403|79.449|81.285|
|4|207.265|208.163|208.941|208.752|

Signatures match across all variants. The input increment is within shared-host
noise for this render workload; no per-sample input work is added. Nine-run input
microbenchmark medians, ns/note event: disabled66.285, mirror100.225,
mirror/input112.866, with diagnostics113.701. Thus the typical empty-cache input
increment versus mirror is12.641ns (+12.6%); the mirror itself is additional cost.
The benchmark performs20000 real MIDI note-on/off pairs across4 tracks and compares
state signatures. It uses a discarding consumer and is neither a worst-case
controller cleanup benchmark nor an FM1 cycle/deadline measurement. Raw runs,
section sizes, x86-32 geometry and .su files remain in `final-resources/`.

Additional frame finding: keyboard_block grows112→128 bytes with input observation;
midi_note_event144, midi_control64 and seq_step144 remain unchanged versus mirror.
Enabling input observation without the mirror is separately verified to fail at
the intended compile-time dependency gate.

### Exact file inventory

Part A commit (9):

- `docs/grainstorm-g2a-reliable-lifecycle-mirror.md`
- `firmware/src/fx.c`
- `firmware/src/seq.c`
- `firmware/src/voice.c`
- `firmware/src/voice_lifecycle.h`
- `tests/run_voice_lifecycle.py`
- `tests/voice_lifecycle_cpu2_test.c`
- `tests/voice_lifecycle_metadata_test.c`
- `tests/voice_lifecycle_test.c`

Part B uncommitted review (11):

- `firmware/src/voice.c` — include only.
- `firmware/src/voice_lifecycle.h` — optional synchronous result bridge.
- `firmware/src/input_observer.h` — owned bounded observation state/contract.
- `firmware/src/seq.c` — keyboard, ARP, SEQ, panic observation points.
- `firmware/src/midi_control.c` — MIDI/chord/sustain/controller observations.
- `tests/input_observer_test.c` — actual-path scenarios and PCM/state comparison.
- `tests/input_observer_metadata_test.c` — strict header/capacity/fault tests.
- `tests/input_observer_cpu2_test.c` — MIDI through render join/fallback.
- `tests/input_observer_bench.c` — input-event timing and state identity.
- `tests/run_input_observer.py` — reproducible pinned-parent comparisons.
- `docs/grainstorm-g2a-input-chord-observer.md` — this report.

Serial0 is invalid: input BEGIN marks IO_SERIAL_FAULT; unscoped INTERNAL/control
records expose transaction0 on serial exhaustion. They are not valid identity
handles. Future production integration must fault/drain explicitly rather than
use observation tags or rely on wraparound. No such production consumer exists.
