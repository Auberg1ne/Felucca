# G2a shadow-ledger optimization and staged input admission

## Checkpoint and disposition

Reviewed the recovered 15-file qualified ledger against its saved evidence; no
substantive defect was found. Part A is committed locally as
`1ac20c8216f8d8f43166973e38e6b586bb933204`, parent
`5c07de7e50cfcce4e5336a66d167ce3b0d22d77c`, on
`audit/grainstorm-g2a-observers` in `/workspace/work/grainstorm-g2a-observers`.
That commit is the functional reference. Parts B/C described here remain
uncommitted for review. No active ownership dispatch or STORM playback is enabled.

The Part A inventory is `docs/grainstorm-g2a-shadow-ledger.md`,
`firmware/src/{fx.c,input_observer.h,midi_control.c,ownership_shadow.h,seq.c,voice.c,voice_lifecycle.h}`,
and `tests/{ownership_shadow_bench.c,ownership_shadow_cpu2_test.c,ownership_shadow_metadata_test.c,ownership_shadow_overlap_test.c,ownership_shadow_pending_test.c,ownership_shadow_test.c,run_ownership_shadow.py}`.

The original ledger keeps logical requests independent of acoustic groups,
validates full generation/binding revisions, retains cancelled pending provenance,
and calculates release candidates without calling production release functions.
LIVE/SEQ/STORM scopes remain independent. Lossy diagnostics are not an ownership
channel. ENV cache is not used for ownership/liveness. Original ARP behavior remains.

## Part B: measured bottlenecks and changes

`firmware/src/ownership_shadow.h` retains capacities of 96 logical requests,
288 components and 32 shared groups. No identity, generation or revision width is
reduced; tickets and pending tokens remain 64-bit.

Previously, cancellation searched all 288 components per request and could
search them again to discover pending-token sharing. Release decisions repeatedly
recounted all components per group. Each component also carried a full pending
token despite only four physical queue tokens per track.

Changes:

- `ol_free`: bounded free bitmaps (3 request words, 9 component words), preserving
  lowest-free placement. `__builtin_ctz` is called only on nonzero unsigned words;
  the existing sequencer already uses this compiler facility.
- `ol_remove` / `ol_component`: per-request heads and component links, at most four
  components per request, with bounded traversal. No heap or packed accesses.
- `ol_set_group` / `ol_owners`: 16-bit cached group-reference counts, maximum288.
- `ol_set_pending` / `ol_pending_token`: four full-token registry entries per
  track, with 16-bit reference counts. Components store registry indices.
  A referenced token cannot be recycled. A zero-reference token still physically
  present represents a cancelled pending request and survives through replay.
  A fifth simultaneously required token fails closed with a coverage gap.
- `ol_result`: skip the full component pending scan when that track has no pending
  component references. Replay refusal and cancellation semantics are preserved.

Tests independently recount linked components, free bitmaps, used counts, group
references and token references; caches are not their own correctness oracle.
The canonical reference comparison includes all logical identities, component
outcomes, groups, full tokens, generations, revisions and decision/gap/fault state.
It excludes padding, layout, work counters and irrelevant registry ordering.

## Part C: exclusive C0 staged candidate

`FELUCCA_STAGED_INPUT` defaults to0 and requires the shadow ledger (which requires
the reliable lifecycle mirror). No flag is enabled in normal builds.

`firmware/src/input_admission.h` owns one 72-byte native transaction. Integration:

- `seq.c::key_on` calls `AD_KEY_BEGIN` before `chord_build` overwrites keyboard
  chord data; `AD_END` closes the packet.
- `midi_control.c::midi_note_event` calls `AD_MIDI_BEGIN` before repeated-note
  `midi_release`; closes after the original input/accounting operations.
- `ownership_shadow.h::ol_prepare` uses `ad_precheck`, `ad_old`, `ad_committed`.
  `ol_event` calls `ad_suppress` to retain logical ownership on refused candidates.

`ad_begin` snapshots original notes, root, track, producer, channel, physical key
and full old ticket, then computes expansion with pure `chord_make`. It accounts
for MIDI chord-table capacity, including reclaiming a repeated chord's own slot
and preserving the existing unchorded fallback when the table is full.

A soft reservation records the lowest free request slot, up to four component
cells and current serial using a local nine-word bitmap copy. C0 exclusively owns
this candidate; it is not a concurrent reservation service. Before commit,
`ad_precheck` validates planned notes, serial, old-ticket generation and reserved
cells. `ol_prepare` atomically admits the whole logical chord before acoustic
component dispatch under these invariants. Acoustic partial admission, queuing,
sharing, refusal and stealing remain represented by existing actual allocator
results; logical acceptance does not promise an acoustic voice for every component.

Explicit results: `AD_NONE`, `AD_ACCEPT`, `AD_CAPACITY`, `AD_INVALID`, `AD_FAULT`,
`AD_STALE`, `AD_COMMITTED`, `AD_BUSY`, `AD_ABORT`. ACCEPT means candidate capacity,
COMMITTED means logical admission, not authorization to release acoustic voices.
`ad_abort` abandons the plan without mutating the ledger. Nested use is detected
as BUSY; there is no unbounded queue. Exhaustion is deterministic. Freeing ordinary
requests permits subsequent retries; identity overflow/fault requires a qualified
quiescent reset, not counter wrapping or destructive automatic repair.

A pure failed preflight leaves old logical ownership, chord storage, ledger
revision and gap state unchanged. In this diagnostic candidate the real legacy
packet **still runs**. If it proceeds after refusal, logical removal/replacement
is suppressed, while physical allocator results are reconciled and relevant
tracks are marked coverage-incomplete. The old ticket/expansion remain identifiable;
physical voices can still change because legacy playback is authoritative.
A coverage gap disables candidate release authorization. Never confuse this with
an implemented production refusal. Accepted repeated MIDI still executes its
legacy OFF before logical replacement. A future owned transaction must preflight
and reject **before** that physical mutation, then specify commit/release ordering.

ARP input/root ownership remains distinct from generated ARP output. Staging does
not replace ARP output attribution or alter its timing. Pending late replay and
shared-group policy come from the reference ledger. No activation/drain state
machine or owner-aware production note-off is introduced.

## Fresh qualification and evidence

Artifacts are external in `/tmp/g2a-opt`; the focused runner is committed-source
reference aware and accepts only a new external output directory:

```sh
python3 tests/run_ownership_optimized.py \
  --reference-tree /tmp/g2a-opt/reference --out /tmp/g2a-next-run
```

The reference directory is `git archive 1ac20c8` plus the exact engine submodule
and matching generated headers. The runner validates key reference source bytes
against that commit. Engine pin: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.

| Gate | Result |
|---|---|
| Strict actual metadata, ASan/UBSan, repeated |287168 checks;1000 lifecycle/capacity replays |
| Full shared-group/pending index pressure, strict |220 checks;96 requests/288 references |
| Pure staged preflight, strict without arithmetic exclusions |91 checks |
| Actual staged input/refusal tests |114064 checks |
| Canonical functional reference comparison |2486 event snapshots exact; repeated |
| Actual / pending / overlap PCM/state |`3335b26cd9cd9ad3` / `28e9b1c3c7a3819c` / `1d597ff936959760`, exact reference/off/optimized/staged/all diagnostics |
| Refused-repeat/channel/chord-full PCM/state |`7b54131d24dd81ee`, reference/optimized/staged/all exact |
| CPU2 split/fallback |28 reference/optimized/staged triplets exact:4 failure modes ×7 split policies |
| Frozen granular quality |24 frozen cases and independent process repeat; positive-C effects checked |
| Matrix smoothing |96 exact baseline PCM/state pairs;8738 strict smoothing checks; active smoothing/admission/RNG/load checks passed |
| Filter / short envelope / gate |3553312 /152924099 /42069041 checks passed; frequency response retained |
| WIN persistence/NOR |5804 checks passed |
| Bank ownership / C persistence |26299 /109035 strict checks passed |
| Stable editor / C editor |2909 /2663 strict checks passed |
| Observer/ENV compatibility |8 observer gates pass;12/12 ENV-history PCM exact |
| MIDI drift |Pass |

`focused/results.json` records the complete initial pass. After the final
refinement that pure preflight refusal must not taint ledger coverage,
`final-stage/results.json` records fresh repeated staged/all allocator, pending,
overlap, canonical, refusal and28 CPU2 comparisons, plus the91-check strict pure
probe. Broader valid-path results in `broad/`, `storage/`, `legacy/` predate that
last refusal-only refinement; they are reused because DSP, storage and ordinary
accepted paths were unchanged. This distinction is intentional, not a claim that
every broad executable was rebuilt after the final refinement.

New isolated metadata/index/pure tests use strict ASan/UBSan without exclusions.
Whole-render tests retain historic signed-overflow/shift exclusions in unrelated
DSP. No golden or unrelated assertion was weakened. Original G1's21087781 checks
and unchanged refined G2a.3's1606303 checks/1656-byte model evidence are reused.
No repeated implementation of those investigations was needed.

Inherited failures freshly reproduced: ratchet5, SEQ1552, motion30, diagnostic
MIDI15. Historical shipping-test compile blockers `ANALOG_PRESETS` / `PM_COUNT`
remain; diagnostic configurations are not substitutes for those unavailable gates.
The LP-closing smoothing probe can increase a measured jump; smoothing is not a
universal click-elimination guarantee. None was repaired here. No unresolved new
functional or applicable sanitizer regression was found. A preliminary benchmark
invocation omitted the established graph implicit-declaration warning suppression;
it was corrected without changing UI code.

## Resource and computational evidence

Native x86-64 `cc -O2 -g -ffp-contract=off`, same fixtures, no sanitizers for timing.
GNU `size` text below includes constants and read-only ELF overhead; it is not a
JieLi instruction/flash measurement. All five variants have `.data=16604`.

| Profile | Text aggregate | Linked BSS | Explicit candidate state |
|---|---:|---:|---:|
| All new flags off |551087|306472|0 |
| Committed functional reference, mirror+shadow |563990|315656|9112 |
| B optimized mirror+shadow |565234|314280|7736 |
| B+C staged candidate |569458|314376|7808 |
| B+C plus both diagnostic observers |571686|317096|10528 |

Default-off text/data/BSS are identical to the previously qualified off build;
`nm` shows no ledger/adapter/mirror/stage state. B saves1376 linked/explicit bytes
while adding1244 aggregate text bytes. C adds4224 text and96 linked BSS bytes over
B (72 explicit; alignment accounts for the rest). Optional diagnostics add2228
text and2720 linked BSS over B+C (2720 explicit). They are not required for ownership.

Ledger7240→5864 bytes (19.0% reduction). Request16/group8/binding16 unchanged;
component16→10 with natural alignment2. Adapter192 and mirror1680 remain unchanged.
A compile-only x86 `-m32 -ffreestanding` layout probe reports ledger5840,
adapter156, staged72 bytes. This is ABI evidence, **not** JieLi layout proof.
No existing grain/track/audio-buffer state grows; all additions are flag-gated
control state outside DSP reservations.

Median host timings: five sequential full-render runs per profile/track count;
nine input runs (40000 on/off events each), and nine separate96-note CC123 runs.
Track-state signatures match across all variants. Layout-dependent ledger hashes
are not required to match; canonical functional projections are.

| Profile | Note event ns |96-note CC123 ns |1-track ns/frame |4-track ns/frame |
|---|---:|---:|---:|---:|
| Reference |1873.495|187353|83.123|210.826 |
| Off |67.363|3596|79.362|207.079 |
| B |456.131|26831|81.970|216.050 |
| B+C |500.796|26870|80.663|212.005 |
| B+C diagnostics |495.891|28633|82.248|215.685 |

B reduces input-event time75.7% and bulk cleanup85.7% in these probes. C adds
about45ns/event over B. Render differences are small/noisy and do not establish a
speedup or target deadline. No extra decoding/sample reads/RNG draws were added.

Observed maximum instrumented metadata pool visits20736→388 in the same stress
fixture. These count selected loops only, not all operations or CPU cycles. Per
request removal is bounded by4 components, group owner lookup O(1), free lookup
at most3/9 words. CC cleanup still examines96 requests and32 groups; pending
reconciliation and invalidation can scan288 components. Worst-case multi-slot
reconciliation remains O(32×288), with additional bounded mirror/decision scans.
Admission scans96 identities and copies9 bitmap words; no hash-table or allocation
worst case is hidden. C adds no audio-sample loop.

Compiler frame evidence: `ol_remove`56→80 bytes; `ol_prepare`112 bytes in reference
and B,128 with C; `ad_begin`40; MIDI event160 (C classified dynamic,bounded because
of outgoing argument setup; no VLA); `mix_block`208 with reference/B/C.
These are individual host frames, not call-chain high-water measurements.
Target stack watermark, CPU1/C1 timing and memory/cache behavior remain unqualified.

## Exact later target preparation

Review snapshot is HEAD1ac20c8 plus the12-file review patch and file-hash manifest
in `/workspace/artifacts/grainstorm-foundation-review/`. Parts B/C have no commit
SHA. Apply only in a new clean checkout, verify manifest, initialize the pinned
engine, and review changes before target qualification. Do not build from the dirty
LFO2 worktree. Existing compiler/SDK are unavailable here; none was installed.

Ordinary `FELUCCA_SIZE=1 ./build_coffee_grains.sh` qualifies the default-off profile.
The builder's environment whitelist does **not** forward lifecycle/shadow/staging
flags. Merely exporting those names would silently build off. For explicit target
B/C qualification, use this direct invocation of the unchanged builder on Linux
with the project's existing supported compiler/SDK (set their actual paths first):

```sh
export JIELI_TOOLCHAIN=/actual/existing/toolchain
export AC79_SDK=/actual/existing/AC79-SDK
export FELUCCA_SIZE=1 FELUCCA_SLICE=0 FELUCCA_ICONS=0
export FELUCCA_CDC=0 FELUCCA_UAC=0 FELUCCA_CPU2=1 FELUCCA_OTA=0
export FELUCCA_FLASH=1 FELUCCA_FACTORY_22K=1
export FELUCCA_BOOT_ART=1 FELUCCA_HOME_ART=1
# 0 for optimized ledger only;1 for staged candidate:
export G2A_STAGE=1
python3 - <<'PY'
import importlib.util, os
assert os.environ['G2A_STAGE'] in ('0','1')
s = importlib.util.spec_from_file_location('g2a_target_build', 'tools/build.py')
b = importlib.util.module_from_spec(s)
s.loader.exec_module(b)
b.CFLAGS += ['-DFELUCCA_VOICE_LIFECYCLE=1',
             '-DFELUCCA_OWNERSHIP_SHADOW=1',
             '-DFELUCCA_STAGED_INPUT='+os.environ['G2A_STAGE'],
             '-DFELUCCA_INPUT_OBSERVER=0', '-DFELUCCA_VOICE_OBSERVER=0']
raise SystemExit(b.main())
PY
```

Run each profile in its own build directory/checkout; preserve full logs, actual
exit status, ELF, section/symbol reports and map if supported by unchanged linker
semantics. Verify actual target state symbols and compile defines. Measure XIP,
data/BSS/pool headroom, frame/call-chain stack, CPU2 barriers/fallback, callback
worst case plus simultaneous input floods and CC cleanup. Historical FM1 RAM/pool
figures are not proof that this revision fits. No target artifact or hardware
performance claim is made. No Actions/toolchain provisioning work was performed.

## Review inventory and next gates

Part B/C modified existing files:

- `firmware/src/ownership_shadow.h` — bitmap/link/cache/token representation;
  stage precheck/result hooks.
- `firmware/src/seq.c` — pre-chord keyboard stage boundary.
- `firmware/src/midi_control.c` — pre-repeat-release MIDI boundary.
- `tests/ownership_shadow_test.c` — independent optimized-state invariants.
- `tests/ownership_shadow_metadata_test.c`, `tests/ownership_shadow_pending_test.c`
  — representation-independent token access, original semantic assertions retained.

New files:

- `firmware/src/input_admission.h` — exclusive default-off candidate transaction.
- `tests/ownership_equivalence_test.c` — canonical reference projection.
- `tests/ownership_index_test.c` — full-cache sharing/refcount stress.
- `tests/staged_input_test.c` — pure preflight and actual input qualification.
- `tests/run_ownership_optimized.py` — reproducible strict/reference/CPU2 runner.
- `docs/grainstorm-g2a-optimized-admission.md` — this report.

GO: local review of isolated optimized shadow and staged candidate, default-off.
NO-GO: production release dispatch, live STORM playback and FM1 fit/deadline claims.

Smallest next slice is a default-off owned input transaction proof: specify the
accept/abort boundary before physical repeated-input release, then exercise a
single owner-aware release action only against current generation/revision and
complete group ownership. Explicitly qualify partial acoustic admission, pending
cancellation, coverage-gap recovery, producer-scoped sustain/cancel and quiescent
activation/drain before enabling any release. Do not use diagnostic traces or
ENV cache as authority. No creative LAB features are included.

Original worktree HEAD/index and24 protected fingerprints must be checked again
at finalization against canonical manifest
`9d96973b71b713b023114ea98867a65eb9f9252a415a507b8d9e5b2d24078d45`.
The frozen matrix branch stays at a809866; `/workspace/Felucca` is untouched.
