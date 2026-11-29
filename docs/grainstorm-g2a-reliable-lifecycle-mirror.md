# G2a reliable allocator lifecycle mirror

Review implementation, deliberately UNCOMMITTED. Isolated worktree
`/workspace/work/grainstorm-g2a-observers`, branch `audit/grainstorm-g2a-observers`,
parent `36d36fa65c341d1eca129ce97105b50673149530`. Option A retained. There
is no logical request ledger, accepted-input/chord adapter, owner-aware dispatch,
activation/drain, new STORM event, LFO2 or parameter/storage/protocol/UI change.
Production playback activation remains NO-GO.

## Contract and integration

`FELUCCA_VOICE_LIFECYCLE` defaults to0 in `firmware/src/voice_lifecycle.h`.
It is independent of FELUCCA_VOICE_OBSERVER and never reads the diagnostic ring.
Off macros do not evaluate arguments. Off note-function names are preprocessing
aliases to their original bodies; internal static symbol spellings change, not
the engine ABI or acoustic operations. No mirror objects or processing remain.

The enabled internal trk_note_on/trk_note_off/trk_all_off wrappers return a fixed
`vl_result_t` by value. Original callers ignore it. An optional `VL_RESULT`
consumer may inspect it synchronously without retaining the stack pointer or
changing playback. There is no outcome queue, overwrite-on-full result store or
asynchronous delivery promise. Future callers must consume each returned result
before issuing another operation. The current test sink copies results only.

Results contain a transaction serial, operation/track/note, start/retarget/steal/
release masks across all32 slots, refusal/coalescence/partial/pending/replay/fault
flags, selected pitch before/after, bounded candidate and pending snapshots,
previous pending identities and replaced/new/replayed pending tokens. Combining
selected pitch and the unchanged candidate snapshots distinguishes an accepted
but not selected pitch from a repeat of the selected pitch. This reports the
real allocator's decisions; it does NOT prove input/chord acceptance upstream.
No private source owner or request ticket is connected to production.

Each physical slot has allocation generation, binding revision, completion
payload, last reconciled generation, bound/stolen status and captured pitch.
Transactions identify compound UNISON/group-selection outcomes with masks and
selection snapshots; no independent logical group ledger is introduced. Slot
binding revision changes on legato retarget even when allocation generation does
not. Common logical group identity/eligibility remains for subsequent integration.

Hooks in voice.c surround original note entry/exit, voice_start, mono_play's
non-retrigger branch, voice_kill, engine_block clearing/replay and track_render
retirement. All victim ranking, shared budget, age, RNG, mod_note, pending policy,
voice DSP and envelope decisions remain in the original implementation. seq.c
records the existing panic boundary. fx.c reconciles after the render join and
handles failed-job publication before the existing fallback render.

Pending state follows the actual four-entry pitch-deduplicated queue. Replacing
the last full entry or a repeated pitch returns the old/new pending token.
Cancellation preserves tokens through physical queue compaction. Engine commit
synchronously reports each replay's original pending token before retiring its
pending representation. This is physical queue provenance, not multiple logical
owners of one pitch. The host ownership model's eight-request policy is NOT used.

## Reliability, reset and synchronization

C0 owns transaction state, generations, revisions, invalidation and reconciliation.
A part's assigned renderer writes only its completion payload/publication marker.
No allocator reuse occurs concurrently with that renderer. C0 reads payload only
following the existing C1_WAIT/job barrier. A uint64 field is NOT assumed atomic.
The FM1 implementation's csync/compiler memory clobber remains authoritative;
no volatile-only or host-mutex substitute is claimed for target operation.

Completion persists until reconciled. Repeated publication of an outstanding
completion is idempotent. Reobserving an acknowledged generation cannot retire a
replacement. A mismatched generation is counted as stale, not applied to the new
binding. Invalidation clears binding eligibility but does not rewind serials.
Engine reset issues fresh revisions; panic is observable and preserves the
existing all-off/release-tail behavior. Cold BSS initialization is the only normal
counter restart. Host tests explicitly reconstruct the mirror between independent
boot simulations, not during a live production reset.

At UINT64_MAX serial exhaustion, the track faults, new identities return0 and
new/revised bindings become untracked. Audio, admission, RNG and release service
continue unchanged. Fault is explicit in subsequent outcomes; a future ownership
consumer MUST NOT activate/use faulted metadata. This is failure containment for
an inactive mirror, not a qualified recovery policy for active ownership.

CPU2 failure is important: C1 may have completed part of its work or stopped
midway through a multiword payload store. Existing fm1_cpu1_wait holds the core
before returning failure. Only then VL_FALLBACK discards publication markers for
the failed part mask WITHOUT READING payloads. Existing c1_parts fallback runs
unchanged. The post-fallback final-active scan reconstructs current-generation
retirements, including a voice that already became inactive and was skipped by
fallback rendering. Duplicate fallback completion is harmless.

The failure test covers job-not-started, full job then failure, and prefix-of-parts
then failure across seven split policies. Strict metadata tests separately cover
four interrupted-payload prefixes. This is host evidence for the existing
hold-before-fallback contract, not a hardware fault-injection proof. It does not
claim legacy partial-job rerendering equals successful one-core PCM: the relevant
comparison is mirror-off versus mirror-on under the SAME failure scenario.

## Fresh qualification

Evidence lives outside checkout in `/tmp/g2a-mirror`.

- `focused/results.json`: parent/off/on/both allocator PCM/state exact; deterministic
  actual-allocator trace;28 CPU2 split/failure pairs exact.
- `focused/strict.log`:19 strict metadata checks, including stale/repeated receipts,
  retarget/reuse/invalidation/exhaustion and interrupted mailbox recovery.
- `metadata.log`:320004 strict checks/32000 slot lifecycles against the actual header
  with minimal acoustic structs; no signed-overflow/shift exclusions.
- `focused/allocator.log`:142823 checks; all four modes and three priorities;
  partial admission1, retarget transactions32, coalescence24, steals7. Pending full
  replacement/cancellation/replay, panic, diagnostic ring overflow and release
  after mirror identity exhaustion pass. These are observed fixture counters,
  not maximum possible event rates or full logical-ownership qualification.
- `observers/results.json`: all eight existing observer gates pass with mirror
  enabled, including repeated traces, CPU2, ENV history traces and12/12 frozen
  ENV PCM captures. Baseline/off/on allocator hash remains95efa51a14f3b3eb.
- `quality.log`: frozen24 exact/repeated; positive-C quality checks; short-envelope,
  strict filter, STUTTER42069041 checks;5804 persistence/NOR checks; user presets.
- `matrix96.log`:96 exact baseline pairs; four expected old-vs-smoothed differences
  preserve RNG/admission/load signatures. Filter and diagnostic CPU2 gates pass.
  Preserve the existing LP-closing probe limitation: smoothing is not a universal
  click-elimination guarantee.
- `model0.log` equals `model1.log`:1606303 strict ownership-model checks,
  506111 events, maximum24052 loop visits/event, zero modeled allocation.
- `storage/results.json`: strict preset-bank ownership, personality-C persistence,
  stable editor negotiation and personality-C editor gates all pass.

Whole-render gates retain their documented pre-existing signed-overflow/shift
sanitizer exclusions. New metadata tests have no arithmetic sanitizer exclusions.
No assertion, frozen fixture or unrelated golden is changed.

Reproduce focused qualification with a parent source archive and matching engine
submodule contents/generated headers (not dirty primary sources):

```
python3 tests/run_voice_lifecycle.py --out /tmp/mirror-new \
 --baseline-tree /tmp/g2a-mirror/parent
cc -O1 -g -Ifirmware/src -fsanitize=address,undefined \
 -fno-sanitize-recover=all tests/voice_lifecycle_metadata_test.c \
 -o /tmp/mirror-metadata
/tmp/mirror-metadata
```

`/tmp/g2a-mirror/broad.py` records original runner invocations. Its external cc
wrapper adds only `-DFELUCCA_VOICE_LIFECYCLE=1`; the committed baseline archives
have no mirror implementation. Broad artifacts record the actual compiler flags.
`resources.py`, `storage.py` and their logs also remain external and reviewable.
No dependency/toolchain was installed.

## Resources and processing bounds

Native: slot40 bytes/alignment8, track416/alignment8, four-track state1664,
transaction120/alignment8; transaction pointer8 and replay token8. Combined with
native diagnostic state1696, explicit static objects total3376 bytes. On the
available freestanding x86-32 ABI: slot40, track416, four-track1664, result116;
pointer4 and replay token8; diagnostic state1680. Neither is a JieLi ABI proof.
No voice_t/track_t/grain/engine reservation or persistent object grows.

Native -O2 benchmark text/data/BSS:

| Build | text | data | BSS | Delta vs parent |
|---|---:|---:|---:|---|
| Parent |551087|16604|306472|—|
| Mirror off |551087|16604|306472|0/0/0|
| Mirror on |553667|16604|308168|+2580/0/+1696|
| Mirror + diagnostics |554959|16604|309864|+3872/0/+3392|

Executable BSS includes linker alignment effects. Off nm has no mirror symbols.
Native compiler frames: note-on96→240, note-off32→160, voice_start96→112,
all-off wrapper144, mix_block192→192; vl_begin8, vl_end16, reconcile_slot8,
finish8. These are compiler frames with ignored outcome returns, not whole-stack
high-water, a future ownership consumer's stack or FM1 stack evidence.

Fixed mirror work: begin44 bounded iterations (32 gate +8 candidate +4 pending);
end44 for on, up to64 for off/all-off (including four-by-four pending remap).
Thus at most108 such bookkeeping iterations per synchronous transaction, plus
existing allocator-triggered hooks. Kill lookup at most32 pointer comparisons;
each start/retarget/invalidate/finish O(1). Reconciliation exactly32 slots/block.
Fallback clears at most32 publication markers. Engine pending replay at most4
transactions; no queue-drain retry loop, sample work or per-sample hook is added.
These are source loop bounds, not target instructions or cycles. The tests stress
all32 metadata slots and all real GRAIN admission caps; no new logical capacity
is claimed from these bounds.

Host full-render CLOUD C50 benchmark medians, ns/frame (three sequential runs):
parent79.350/off78.613/on80.784 with one track; parent215.260/off210.380/on212.930
with four tracks. Mirror-on versus off median difference is2.171ns/+2.8% and
2.550ns/+1.2%; run ranges overlap and shared-host noise is visible. Benchmark
PCM/peak hashes match for all builds. Not an FM1 deadline qualification.

No executable JieLi compiler was found at the configured/default
`/home/agent/.jieli/toolchain/pi32v2/bin/clang` or inspected workspace/opt paths.
No FM1 build/link/map, target layout, stack watermark, cache/fault-injection or
callback deadline measurement is available. No download/install was attempted.

## Next gates and boundaries

GO for review of the default-off mirror, subject to final regression/status and
protected-file verification below. No commit is authorized yet.

Next accepted-input/chord slice should first be default-off observation: record
original keyboard/MIDI identity and expanded components, distinguish ARP chord
input from ARP output, associate explicit admission/coalescence/refusal/partial
results and original pending token, preserve original-track release/sustain and
MIDI repeat-replacement semantics. Define finite logical capacity and chord
all-or-partial acceptance BEFORE routing releases. Do not infer acoustic liveness
from m_env or physical MIDI held bits. Keep LIVE/SEQ/STORM/ARP independently
identified; source enums remain private, not persistent/modulation IDs.

NO-GO for owner-aware dispatch, activation/drain or GRAINSTORM playback. Required
remaining gates include input/chord acceptance, complete producer/controller
adapters, generation-fault recovery, live mode/priority changes, lifecycle-mirror
conformance to actual shared groups, reliable consumer integration, and target
memory/stack/deadline qualification. The test model remains a test double.

## Final review checkpoint

`final-focused/results.json` is the final fresh focused driver run, including the
strict minimal-struct implementation test. Deterministic allocator transaction
hash7a60b31953f77b24; largest tested masks start3/retarget3/steal3, pending pressure4.
The four broad runners returned0. G1 reports21087781 checks. Its archived legacy
failures remain ratchet5, SEQ2, motion30 and diagnostic MIDI15; shipping MIDI and
CPU2 configurations still fail to build on retired ANALOG_PRESETS/PM_COUNT.

These are also checked independently against CURRENT mirror-enabled source:
`current-legacy/results.json` retains exactly5/2/30/15 failures and MIDI drift
passes. No inherited failure was repaired or reclassified as a pass. The archived
G1 gates prove preserved historical behavior; the current-source runs, focused
parent/off/on comparisons and enabled quality/matrix suites qualify this mirror.
All four strict current storage/editor tests passed:26299/109035/2909/2663 checks.
No new sanitizer finding or unexplained PCM/state difference was observed.

Final original-worktree verification passes its accepted24-file SHA256 manifest
`9d96973b71b713b023114ea98867a65eb9f9252a415a507b8d9e5b2d24078d45`;
original HEAD remains a809866 and index remains unchanged. Isolated HEAD remains
36d36fa, index empty; only the nine reported files are modified/untracked. Nothing
was committed, pushed, merged, flashed or released. The separate Felucca worktree
was not used. Fresh review hashes and final diff are retained under
`/tmp/g2a-mirror/final-review.json` and `final.diff`.
