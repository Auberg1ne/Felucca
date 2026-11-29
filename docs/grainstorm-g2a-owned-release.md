# G2a owned-input finalization and gated owner-aware releases

## Recovered checkpoint and Part A review

Recovered exactly six modified/untracked owned-input files on
`audit/grainstorm-g2a-observers`, HEAD
`0d711bf3c3489991aa6e4d16aba38c2f613a70a3`, empty index. Their hashes matched
`/workspace/artifacts/grainstorm-owned-input-review/manifest.json`; no newer work
or unrelated changes were present. Original24 protected hashes matched before work.

Reviewed the six-file diff and valid saved evidence: preflight precedes MIDI old
release and keyboard metadata changes, rejected physical/logical snapshots and
omitted-event PCM match, accepted allocation remains legacy, acoustic partial
admission is not rollback-safe, default-off deltas are zero. No substantive defect
invalidated that qualification. Committed only those six files locally as
**355deb0e6d2f87b519002ce10bae8ab6e0c77a1b**, parent0d711bf, message
`G2a: qualify test-controlled owned input transactions`.

Part B below is uncommitted for review, based on that exact commit. Engine stays
`c46e0086f69bdc26df1cd144dca9e683cc4531dd`. No earlier investigation was recreated.

## Release architecture and invariants

Option A, existing allocator, shared acoustic groups. No replacement allocator,
new envelope, event bank or production activation. `FELUCCA_OWNED_RELEASE_TEST`
defaults to0 and requires the existing owned-input/shadow/lifecycle configuration.
The private `or_enabled` and `ot_enabled` switches are set only by isolated host
tests, after fresh initialization. No device/editor/protocol operation enables them.

`firmware/src/owned_release.h` supplies:

- `or_scope_fast` / `or_scope`: bounded configuration, counter, mode and coverage
  validation. No new owner-aware behavior is allowed on an unsupported path.
- `or_before_on`: requires a prepared attributable request or a valid full pending
  replay token. Raw/unadapted ON is refused. A retired cancelled token cannot
  allocate an orphan voice. Unknown replay also fails closed.
- `or_before_off`: requires the current IO_OFF identity and request/component,
  fixed voice mode, healthy history and current generation/binding association.
  Other valid owners protect the group; final-owner release uses the existing
  `trk_note_off_impl` semantics. It never consumes a cached ENV value.
- `or_binding`: validates every group member against reliable mirror generation,
  binding revision, slot/group association, actual active voice and pitch.
- `or_pitch_set`: one bounded288-component pass builds a16-byte **stack** bitset
  of surviving eligible pitches. Mono stack pruning preserves existing order and
  `mono_pick` priority, removing only candidates with no eligible surviving owner.
- `or_destroy_begin/end`: explicitly scoped destructive cleanup; this is distinct
  from logical cancellation and normal envelope release.

Normal off sequence:

1. Actual keyboard/MIDI/SEQ dispatch opens its original identity's IO_OFF context.
2. Before touching acoustic state, validate context, component and current binding.
   Cached group references subtract all components of this departing request;
   pending sharing compares full64-bit tokens and reference counts.
3. If another valid owner survives, do not call the acoustic off implementation.
4. If final and eligible, reject any unvalidated same-pitch physical incarnation;
   then call the existing allocator off implementation. For mono modes, its own
   candidate ordering, priority and legato fallback remain authoritative.
5. IO_END removes the logical request and components. Physical release, logical
   removal and destructive invalidation are separate operations.

`seq.c::or_release_index` validates a full ticket at a bounded index;
`or_release_ticket` rejects stale tickets; `or_cancel_storm` scans96 slots and
cancels only STORM on the requested track. Bulk cancellation validates scope once
and rechecks each full ticket, avoiding repeated ticket searches. No ownership
record is allocated while releasing. Existing allocator fallback may still start
an acoustic voice, subject to the unchanged voice budget; test output's “no
ownership allocations” must not be read as a new acoustic allocation policy.

Stolen/naturally completed/invalidated components have no authority over a later
allocation. They are not automatically respawned. Same-pitch retrigger transfers
already-qualified shared eligibility according to the existing ledger contract;
a deleted ticket cannot subsequently release that allocation.

## Qualified scope and explicit restrictions

| Path | Enabled test contract |
|---|---|
| Keyboard LIVE off |Original key/track/chord; shared components protected; final eligible owner follows allocator off |
| MIDI LIVE off |Original channel/note/track; distinct channels/chords; repeated replacement uses committed preflight before old off |
| STORM |Deterministic test requests only; full-ticket release and track-scoped cancellation; no generator |
| SEQ release / stop |Actual existing IO_SEQ dispatch; unrelated LIVE/STORM preserved |
| SEQ admission |GRAIN notes/rests/ties only; no lane hits; conservatively require4 free requests/components before a new NOTE step can mutate old SEQ state/RNG |
| Sustain / pedal-up |Per-channel deferred logical owner retained; pedal-up uses the same qualified release path |
| CC123 |Per-channel note releases, honoring pedal; skip legacy blanket all-off tail, which would destroy independent producers |
| CC120 |Explicit existing MIDI target-track mask; destroys **all producers on those tracks**, clears input/chord/sequence identity and uses existing voice-kill/declick semantics |
| Panic/reset |Explicit requested-track all-owner destruction; other tracks preserved; later stale tickets cannot release replacements |
| POLY pending queue |Existing4 entries/full tokens; shared pending survives one cancellation; last owner cancels only its matching token |
| MONO / LEGATO / UNISON |Fixed modes, all3 priorities; existing reselection and partial group semantics; non-POLY fade/pending transitions explicitly refused |
| ARP input / output |Identities remain distinct in the ledger, but active ARP/HOLD is excluded from this test configuration |
| Engine/mode changes |Non-GRAIN and held mode changes refused; use explicit cleanup and a fresh/quiescent test configuration |
| Raw ON/OFF/all-off |No uncontextualized pitch-only fallback; raw all-off requires explicit destructive scope |

A newer POLY pending incarnation beside a gated same-pitch group is refused
acoustically: pitch-only allocator off cannot independently address those two
histories. The test suite proves this restriction and preservation of the existing
owner. Non-POLY pending/fade combinations are excluded to prevent a mono fallback
from creating that ambiguity indirectly. These are programmatic restrictions,
not undocumented assumptions about callers.

Accepted logical preflight still does **not** promise acoustic admission or
rollback after dispatch starts. Acoustically refused requests remain identifiable
but do not gain release authority. Failed logical preflight retains the old
request, physical note, chord, queue and controller state before repeated release.

Wire MIDI supplies channel/pitch, not an old-press ticket: an indistinguishable
late wire off still applies to that channel's current press, as before. The strong
stale-release guarantee concerns generation-bound internal bindings and explicit
full-ticket requests. Future asynchronous STORM events must retain those tickets.
The existing mono allocator's pitch-zero sentinel semantics are unchanged; this
adapter is not a replacement note-selection policy.

Unsupported/faulted input is held/refused rather than sent to legacy pitch-only
release. Destructive intent can discard logical identities even if observation
serials are exhausted; fault latches still require qualified quiescent reset before
resuming. No generic activation/drain or automatic fault repair was introduced.

## Integration points and CPU2 ordering

- `voice.c::trk_note_on`: gate before `vl_begin` consumes a replay token; refusal
  still reports the actual allocator outcome through the reliable infrastructure.
- `voice.c::trk_note_off`: qualified decision before existing off wrapper/body.
- `voice.c::trk_all_off`: guarded except explicitly scoped destruction.
- `input_admission.h::ot_ready`: validate new **and original** tracks for accepted
  cross-track replacement before any old physical release.
- `seq.c::key_off`, `seq_release`, `seq_step`: scope checks before mutations.
- `seq.c::or_keys_forget`: track-scoped keyboard identity and current SEQ cleanup.
- `midi_control.c::midi_release`, deferred branch of `midi_note_event`, CC123 and
  `midi_silence_track`: proper original ownership and controller semantics.
- `seq.c::events_block` panic path: explicitly brackets all-off destruction.

C0 exclusively owns the ledger, staging and release routing. `fx.c::mix_block`
calls `events_block` before C1 dispatch; after `C1_WAIT`/held-core fallback it calls
`VL_RECONCILE` then `OL_RECONCILE` (currently lines1150–1181). Release validation
reads the prior joined snapshot or immediate synchronous C0 allocator outcomes.
No C1 ledger mutation, new locks, waits, completion channel or torn64-bit polling
was introduced. Existing per-slot completion and generation protection remain.

## Qualification evidence

External evidence: `/tmp/g2a-release`; reproducible pinned-parent runner:

```sh
python3 tests/run_owned_release.py \
  --reference-tree /tmp/g2a-release/reference --out /tmp/g2a-release-next
```

Reference is `git archive 355deb0` plus its exact engine and generated inputs.
The runner verifies relevant archived source bytes before comparison.

| Gate | Result |
|---|---|
| Final actual keyboard/MIDI/chord/SEQ/allocator release suite |887680 checks, repeated exact; PCM/state signature `e21fb37b9d193b33` |
| Strict actual-header decision suite |12000 checks, repeated lifecycle decisions; no sanitizer arithmetic exclusions |
| Existing owned-input transaction |457370 checks; rejected-event/omitted-event PCM `28c31cf8df2ec325` preserved |
| Disabled release parent/current actual / pending / overlap |Exact `3335b26cd9cd9ad3` / `28e9b1c3c7a3819c` / `1d597ff936959760` |
| Disabled canonical ownership |2486 snapshots exact, repeated |
| Previous staged admission |Exact `7b54131d24dd81ee` |
| Standard CPU2 |28 parent / test-compiled-disabled / enabled triplets; final enabled/reference28 pairs exact |
| Shared-owner CPU2 |112 configurations repeated:4 modes ×4 failure modes ×7 splits; actual LIVE removal preserves STORM, final STORM cancellation ends gates |
| Frozen granular quality |24 captures/repeat and positive-C checks passed |
| Matrix |96 exact baseline pairs;8738 strict smoothing checks and active admission/RNG/load gates passed |
| Filter / short envelope / gate |3553312 /152924099 /42069041 checks passed |
| WIN persistence/NOR |5804 checks passed |
| Observers / ENV-history |All8 gates pass;12/12 ENV PCM exact |

The enabled suite covers all4 fixed voice modes and3 priorities, LIVE/SEQ/STORM
sharing, MIDI channel separation, overlapping chords, original track, repeated
replacement, silence/refusal, pending sharing/replacement with full tokens,
stealing/reuse, natural completion, stale receipts/tickets, partial UNISON,
MONO/LEGATO reselection, sustain, CC123, CC120, panic, capacity and fault behavior.
At full96-request and288-component pressure, releases require no new logical
admission; cancellation preserves unrelated ownership. Failed admission preserves
previous audio. Metadata units use minimal types with the **actual headers**;
they do not substitute an invented allocator for the real-path tests.

Whole-render ASan/UBSan retains existing signed-overflow/shift exclusions for
unrelated DSP; the new strict header test has no exclusions. No golden/assertion
was weakened. Initial test harness issues (helper name collision, obsolete macro
name and accidental staged flags on a standalone header test) were corrected;
no production behavior was changed to bypass them.

`focused-final/results.json` records an earlier867675-check enabled suite and the
full disabled/CPU2 comparisons. Final affected code and added pending-incarnation
case were rebuilt/repeated separately (`final.log`, `strict-final.log`,
`cpu-final.log`, `cpu-sharing.json`):887680 checks and112 repeated shared-owner CPU2
cases supersede the earlier count. Final timing and resource probes use final code.
Broader disabled results remain valid: final refinements are gated off there.

Fresh inherited failures remain ratchet5, SEQ1552, motion30, diagnostic MIDI15;
MIDI drift passes. Historical shipping-test compile blockers `ANALOG_PRESETS` /
`PM_COUNT` and LP-closing smoothing-probe limitation remain unchanged. Strict bank,
C persistence and stable/C editor26299/109035/2909/2663 evidence from the accepted
checkpoint is reused; no storage/protocol implementation changed. G1/G2a.3 and
prior standalone modeling qualifications are likewise reused.

Successful versus post-work error fallback is not claimed PCM-equivalent: the
existing full/prefix-error model re-executes rendered state and has distinct saved
baseline signatures. Final28 comparisons are against the **same failure/split**
parent, while the new112 cases require deterministic replay and ownership/lifecycle
invariants within each configuration. This inherited fallback property was not
silently repaired or hidden. Host C1 simulation does not prove target visibility,
cache or callback deadlines.

Enabled intentional acoustic changes: removing one owner no longer ends shared
sound; the last eligible owner gets the allocator's normal envelope release;
MONO fallback excludes lost owners; CC123 preserves non-channel producers.
Shared note-on/retrigger still follows existing acoustic envelope policy.

## Resources and bounded cost

Native x86-64, same generated inputs, `cc -O2 -g -ffp-contract=off`. Render probe
uses attributable IO_ON in **all** profiles (raw ON is intentionally unsupported).
GNU size text includes constants/ELF read-only overhead, not target flash.

| Profile | Text aggregate | Data | BSS |
|---|---:|---:|---:|
| Parent/current all infrastructure off |551087|16604|306472 |
| Parent/current owned-input infrastructure, release compiled out |571634|16604|314376 |
| Release compiled, private switch unused |572714|16604|314376 |
| Release exercised by benchmark |575730|16604|314376 |

Default-off and release-compiled-out text/data/BSS match their parent exactly.
Enabled test fixture adds4096 aggregate text bytes over the infrastructure parent;
unused test fixture adds1080. These are fixture-dependent compiler measurements.
Three declared bytes (`or_enabled`, `or_status`, `or_destroy_mask`) are absorbed
by host BSS alignment; unused status may be optimized out of a timing binary.
Ledger5864, stage72, adapter192, mirror1680 and old owned-input flag1 are unchanged.
Combined explicit candidate declarations total7812 native bytes when all3 new
bytes are retained. No grain/track record, audio buffer or engine reservation grew.
Target ABI/linker placement is unmeasured; host padding is not a target budget.

Median sequential host timings:5 render runs,9 input/cleanup runs. No compilation
ran during timing. Full-render signatures match across profiles; enabled cleanup
state differences are intentional and are not compared to old release behavior.

| Profile | Note ns/event |96-note CC123 ns |1-track ns/frame |4-track ns/frame |
|---|---:|---:|---:|---:|
| Infrastructure parent |523.753|26560|81.676|211.146 |
| Current release compiled out |507.893|26870|80.647|211.038 |
| Test compiled, unused |525.478|27752|80.302|209.805 |
| Test enabled |602.259|30035|83.830|213.141 |

Enabled validation adds about79ns/event (15%) and3.5us to the POLY cleanup probe.
Across modes/priorities, enabled96-note cleanup medians30.1–49.2us versus parent
20.4–36.4us. There is a real control-cost increase, especially mono fallback; it
must be budgeted on target rather than called free. Compared with the first
qualification build, eliminating repeated scope/ticket scans reduced the POLY
cleanup from38.8us to30.0us. No per-sample ownership work was added.

One off uses constant context lookup,≤32 binding checks,≤4 component self references
and≤4 pending entries. Mono reselection uses one288-component pass plus≤8 stack
entries, replacing up to8 repeated component scans. Bulk STORM cancel scans96
requests once and at most288 components across their chords, plus existing
bounded mirror/ledger reconciliation. No unbounded hashes, queues or allocation.
Selected-loop instrumentation measured4952 visits for POLY CC123,14192–30320 for
mono-mode cleanup. These exclude other fixed loops and are not cycle/deadline bounds.

Host frames: off wrapper160→256 bytes, on wrapper240 unchanged, fast/scope/bitset
helpers8 each, MIDI144, keyboard112, mix_block208 unchanged. The16-byte bitset is
on the control stack. Compiler frames are not whole-chain high-water or FM1 proof.
The test-only cancellation helper needs separate target stack/call-chain evidence.

## Target preparation and remaining gates

Exact source is commit355deb0 plus the Part B review patch/manifest in
`/workspace/artifacts/grainstorm-owned-release-review/`, pinned engine above.
The supported compiler and SDK markers were absent at
`/home/agent/.jieli/toolchain/pi32v2/bin/clang` and
`/home/agent/fw-AC79_AIoT_SDK/cpu/wl82/tools/uboot.boot`.
No target build, installation or Actions work was attempted.

Default-off: `FELUCCA_SIZE=1 ./build_coffee_grains.sh`.
For explicit infrastructure/test compilation, the existing builder environment
whitelist does not forward these new flags. Use the unchanged builder's CFLAGS
in a separate verified checkout, preserving all compact flags:

```sh
export JIELI_TOOLCHAIN=/actual/existing/toolchain AC79_SDK=/actual/existing/sdk
export FELUCCA_SIZE=1 FELUCCA_SLICE=0 FELUCCA_ICONS=0 FELUCCA_CDC=0
export FELUCCA_UAC=0 FELUCCA_CPU2=1 FELUCCA_OTA=0 FELUCCA_FLASH=1
export FELUCCA_FACTORY_22K=1 FELUCCA_BOOT_ART=1 FELUCCA_HOME_ART=1
export G2A_QUAL_PROFILE=infrastructure  # or release-test
python3 - <<'PY'
import importlib.util, os
profile=os.environ['G2A_QUAL_PROFILE']
assert profile in ('infrastructure','release-test')
s=importlib.util.spec_from_file_location('g2a_build','tools/build.py')
b=importlib.util.module_from_spec(s);s.loader.exec_module(b)
b.CFLAGS += ['-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1',
 '-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1',
 '-DFELUCCA_OWNED_RELEASE_TEST='+str(int(profile=='release-test')),
 '-DFELUCCA_INPUT_OBSERVER=0','-DFELUCCA_VOICE_OBSERVER=0']
raise SystemExit(b.main())
PY
```

This is a compile configuration, **not** a target activation procedure. Static
private switches remain0 and an optimizer may eliminate unexercised paths.
Before claiming enabled-path target size/timing, qualify an explicitly approved
fresh-state target test caller that sets both switches and retains/exercises the
same release paths; verify retained symbols/defines. No debugger/UI activation
recipe or unsafe live transition is authorized here.

Required target gates: successful actual link/map, XIP/constants, data/BSS/pool
headroom, target structure layout, stack high-water under mono cleanup and panic,
C0/C1 visibility/fallback, callback deadlines during dense4-track playback plus
input/CC floods. No target fit or real-time performance qualification is claimed.
Production still requires complete quiescent activation/drain, fault recovery,
closed producer dispatch, unsupported ARP/mode/pending policies and strong async
producer ticket propagation. No creative LAB features are implemented.

## Changed-file inventory and disposition

Modified Part B files: `firmware/src/{voice.c,seq.c,midi_control.c,input_admission.h}`.
New: `firmware/src/owned_release.h`,
`tests/{owned_release_test.c,owned_release_metadata_test.c,owned_release_cpu2_test.c,run_owned_release.py}`,
and `docs/grainstorm-g2a-owned-release.md`.

GO: review this restricted, default-off release qualification. NO-GO: unrestricted
production dispatch, active GRAINSTORM and FM1 fit/deadline claims. Next slice should
qualify quiescent activation/drain and an approved target test entry before wider
producer/input policies or performance UI. Do not infer general ARP or live-mode
support from the fixed-mode host proof.

Original worktree remains a809866, index empty,24 protected files must match
canonical `9d96973b71b713b023114ea98867a65eb9f9252a415a507b8d9e5b2d24078d45`.
Frozen matrix test branch remains clean at a809866. LFO2 and `/workspace/Felucca`
are untouched. Part B remains uncommitted; no push/merge/flash/release occurred.
