# G2a owner-aware release finalization and controlled activation/drain

## Recovered state and Part A

Worktree `/workspace/work/grainstorm-g2a-observers`, branch
`audit/grainstorm-g2a-observers`, recovered HEAD
`355deb0e6d2f87b519002ce10bae8ab6e0c77a1b`, empty index, exactly the ten expected
uncommitted release files. All ten hashes matched the accepted review manifest;
no valid newer/unrelated work needed merging. All24 protected fingerprints matched.

Reviewed the complete release diff and saved qualification: shared owners survive,
final release uses the existing allocator, full-ticket/generation/revision checks
protect reuse, keyboard/MIDI/SEQ/STORM/sustain/CC123 are qualified, panic/CC120 are
explicitly destructive and unsupported cases cannot fall through to pitch-only
off. Default-off deltas are zero. No substantive defect invalidated the evidence.

Committed only those ten files locally as
**af462cb6ff338b364dab4137bc86d5ea0e6f5693**, parent355deb0, message
`G2a: qualify gated owner-aware release routing`.
This is the Part B functional reference. Part B below remains uncommitted.
Engine remains `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
No completed earlier investigation or optimization was restarted.

## Lifecycle contract

`FELUCCA_OWNERSHIP_LIFECYCLE_TEST` defaults to0 and requires the qualified
owned-release/input/shadow/reliable-mirror test configuration. No device UI,
editor, MIDI command or production caller activates it. Option A and existing
allocator policy remain authoritative.

```mermaid
stateDiagram-v2
    OFF --> OWNED: queued ACTIVATE, joined quiet/healthy predicate
    OWNED --> OWNED: scoped STORM STOP
    OWNED --> DRAIN: DEACTIVATE or controlled fault/config shutdown
    DRAIN --> DRAIN: accepted owners, voices, pending or transport remain
    DRAIN --> OFF: joined safe-exit predicate
```

`ownership_lifecycle.h::ow_state` is six byte fields: state, STORM-open track mask,
last status, packed2-bit-per-track mode snapshot, pending command and command mask.
One bounded command is retained; it is not an event bank or a diagnostic ring.

- `ow_activate`, `ow_storm_stop(mask)`, `ow_deactivate` enqueue commands.
- A repeated identical queued command is idempotent. A conflicting request returns
  BUSY and cannot overwrite accepted work. Bad opcodes/masks are rejected.
- An accepted STOP immediately closes the selected STORM admission bits;
  DEACTIVATE immediately closes all STORM and new LIVE/SEQ admission.
- State transitions/cancellation execute in `ow_poll` only at the existing joined
  C0 boundary. A request can therefore be pending until that boundary; input
  accepted before activation is evaluated as legacy state, never silently adopted.
- Repeated ACTIVATE in OWNED does not reopen a stopped STORM mask. Activation in
  DRAIN is BUSY. STOP/deactivate in OFF are no-ops.
- STORM masks reopen only on a new successful OFF→OWNED session.

**Caller discipline:** request functions and polling are serialized C0 control
operations. This is not a concurrent main-thread/UI/interrupt mailbox API. No such
bridge was added. The production poll is called by `fx.c::mix_block` immediately
after `VL_RECONCILE` and `OL_RECONCILE`, following C1 join or held-core fallback.
Strict unit tests invoke it directly only at a known no-job boundary. Target test
callers must use the same serialized audio/control schedule.

No locks, waits, timeout, busy-wait drain or identity rewinding exists. The normal
OFF fast path returns without scanning ownership. No active STORM generation is
implemented; all STORM admissions here are deterministic test requests.

## Safe activation predicate

`ow_quiet(1)` is pure evidence inspection; it does not clear/reconcile state,
reset effects, allocate/adopt requests or mutate playback. It checks independently:

- No active input packet, stage/depth, allocator transaction, replay or destructive
  scope; no queued transport, panic, MIDI overflow or unread MIDI packets.
- No raw/remembered FM1 keys/layer presses, keyboard chord counts, active MIDI note
  bytes, MIDI ownership counters/channel targets, pedal holds or live chord IDs.
- Stopped sequencer, no count-in/flush, active/armed chain, accepted SEQ notes,
  ties/ratchets/nudges, recorded holds or ARP held/output state.
- Four settled GRAIN tracks, ARP/HOLD off, fixed valid voice modes; no engine fade
  or pending note queue. No MONO candidate/selected-note ambiguity.
- No active/gated voices, bound/unacknowledged completion publications, physical
  pending/replay tokens, pending references or logical groups/slot associations.
- Request/component counts and the actual tables, links, cached group counts and
  free-bitmaps all independently indicate empty ownership.
- Healthy full ticket/revision counters, coverage and reliable mirror metadata.

Cached `m_env` is not inspected for liveness. Chord display history, inactive
chord storage bytes, acknowledged generation history, unused pending-token history,
record-skip annotations and downstream effect buffers are not ownership. They are
not cleared. Tests explicitly retain cached ENV/display history and wet residues.
External MIDI provides only received accepted note state; a rejected MIDI press is
not silently adopted later. A player must send a new press after admission reopens.

Raw input arriving before a queued activation is processed can cause rejection;
its existing legacy sound remains untouched. Rejected activation equals omission
of the request in PCM/state, not merely a status assertion.

## STORM STOP versus deactivation

| Operation | Contract |
|---|---|
| STORM STOP(mask) |Close matching STORM admissions immediately; joined cancellation removes only matching STORM tickets/pending references; LIVE, SEQ and other STORM tracks survive |
| Repeated STORM STOP |Bounded idempotent cancellation/retry; infrastructure remains OWNED even when empty |
| Ownership deactivation |Fence all new admissions, enter DRAIN, cancel STORM only, retain all unrelated accepted owners |
| LIVE during DRAIN |New/repeated note-ons reject before physical old release or keyboard metadata mutation; matching offs, pedal/controller handling continue |
| SEQ during DRAIN |New NOTE admissions are refused before seq_step mutates old notes or rolls its own chance; earlier clock scheduling can continue; ties/rests/releases and STOP remain available; transport must eventually stop for safe OFF |
| Existing LIVE/SEQ pending |May replay with its captured full token; no new logical entry is allocated |
| Stopped STORM replay |Cannot allocate unless a surviving eligible LIVE/SEQ owner references that token; a closed STORM-only token has no authority |
| Unrelated effects/parameters |Continue unchanged; no effect-history clearing, base-parameter writes or modulation-route consumption |

`ow_prepare_allowed` gates logical admission in `ol_prepare` before old request
removal. A policy refusal marks the packet prepared/failed without creating a
coverage gap or allocating a ticket. `ot_ready` reports private `AD_DRAIN` (or an independent existing fault) before
old physical replacement. `seq_step` blocks new note steps. Existing owned release
routing remains enabled throughout DRAIN. No untracked legacy input can join an
owned group by falling back around those gates.

`ow_replay_allowed` scans bounded existing components for the full token and an
eligible permitted producer; it is called only on pending replay, not per sample.
STORM STOP does not automatically deactivate ownership. If already DRAIN, a later
STOP can help finish cancellation, but OFF still requires the independent predicate.

## Safe exit and restrictions

`ow_quiet(0)` requires the same real inputs, logical tables, pending state, settled
tracks, transport and joined acoustic/completion state to be empty. It permits
unsupported *idle* engine/mode configurations so control can return safely to
legacy OFF after cleanup. Fault latches need not be erased to return to OFF;
a later activation still requires healthy metadata.

Only after every logical/input/pending/acoustic owner is absent may DRAIN retire
orphan MONO count/selected-note metadata and inactive gate bits. A completed or
stolen engine can leave those fields behind after its logical request is released.
The existing candidate byte history, ENV cache, voice age, phases, generation,
ticket counters and effect histories remain. No active voice is killed to obtain
this condition. Ordinary rejected activation never performs this retirement.

All prior restrictions remain:

- GRAIN only; ARP/HOLD means `P_AMODE/P_AHOLD`, **not** FROZEN's grain HOLD.
- Fixed allocation modes for a session; any mode-snapshot mismatch, even on an
  idle track, requests controlled DRAIN. Personality TYPE changes and continuous
  GRAIN/matrix edits are not voice-mode changes.
- Ambiguous same-pitch sounding/pending incarnations are refused; non-POLY
  pending/fade combinations remain unqualified and refused.
- GRAIN SEQ notes/rests/ties only, no lane hits; conservative four-request/component
  headroom before new SEQ NOTE mutation remains.
- Count-in and armed/running chains are excluded; configuration changes trigger
  DRAIN. Engine/project changes require explicit cleanup, not live ownership adoption.

These restrict intended ALPHA use: initial activation cannot start over held
legacy notes/running transport; legacy ARP/HOLD, allocation-mode switching and
chains are not supported while owned. DRAIN is maintenance shutdown, not a musical
STOP: it blocks new LIVE/SEQ notes and can wait indefinitely for releases, pedal-up,
transport STOP or explicit cleanup. Performance STORM STOP preserves continued
LIVE/SEQ operation. An eventual ARP-page UI needs explicit mutual-exclusion policy,
not silent removal of the existing arpeggiator.

A blocked STORM cancellation is reported; no automatic per-frame cancellation
retry or timeout destroys valid owners. Restore the supported configuration and
request STOP again, or use an explicitly destructive controller/panic. This does
not silently resume OWNED from DRAIN.

## Fault handling and identity preservation

`ow_health` checks capacity bounds, coverage, counter headroom and joined active
voice/mirror note-generation consistency. A fault or unsupported configuration in
OWNED closes STORM and enters DRAIN once. New admissions are fenced; accepted
owners are not erased as general recovery.

- Capacity exhaustion: ordinary admission refuses; existing notes remain; release
  needs no new logical capacity. STORM-only cancellation frees its own entries.
- Stale completion: existing joined generation reconciliation ignores it; it
  cannot settle a newer accepted voice or authorize stale release.
- Missing binding: controlled DRAIN retains the note until valid release or
  explicit scoped cleanup. A restored healthy empty state can return to OFF.
- Unexpected pending outcome: refused/orphan replay latches existing coverage
  evidence, leads to DRAIN, and requires scoped cleanup/reset as appropriate.
- Ticket/generation exhaustion: never wrap/rewind. Explicit CC120/panic may clear
  owned sound; OFF retains exhausted identities and reports RESET_REQUIRED.
  Reactivation fails until a proper cold/application reset with old queues gone.
- Inconsistent still-live tables/bitmaps: the safe-exit predicate cannot pass by
  trusting a zero count. No metadata rewrite or repair command was introduced.

CC120/panic remain **explicitly** destructive for their existing target track mask,
including all producers there. Deactivation does not invoke them. No unrelated
LIVE/SEQ owner is force-released to finish DRAIN. Standard wire MIDI's latest
channel/pitch press semantics remain; strong asynchronous STORM release requires
full internal tickets, as qualified previously.

## Fresh and reused qualification

Reference archive: commitaf462cb plus exact engine/generated inputs, excluding all
protected dirty/LFO2 files. Reproduce into a new external directory:

```sh
python3 tests/run_ownership_lifecycle.py \
  --reference-tree /tmp/g2a-lifecycle/reference --out /tmp/g2a-lifecycle-next
```

| Gate | Result |
|---|---|
| Final actual lifecycle suite |738596 checks, repeated exact; PCM signature `aaaeb9ec1a8bb7b5`; state6 bytes |
| Final strict no-DSP control/predicate suite |51 checks; ASan/UBSan without arithmetic exclusions |
| Rejected activation versus omitted event |Exact `772e7cb8186efa35` |
| Continuing OWNED versus safe OFF wet tail |Exact audio `a4de25836cee7cd8`,326 nonzero samples, ROOM state `f84450ec035894c9` |
| Parent/current compiled-out/current compiled-but-OFF |Exact legacy PCM/state `758235bfd95153c1` across4 modes/3 priorities |
| CPU2 lifecycle |112 configurations repeated:4 modes ×4 failure models ×7 split policies |
| Frozen granular quality |24 cases/repeat and positive-C effects pass |
| Matrix |96 exact baseline pairs,8738 strict smoothing checks and active admission/RNG/load comparisons pass |
| Filter/short envelope/gate |3553312 /152924099 /42069041 checks pass |
| WIN persistence/NOR |5804 checks pass |
| Observer/ENV-history |All8 gates pass;12/12 ENV PCM exact |
| MIDI drift |Pass |

Actual tests cover activation/rejection, queue conflicts, repeated commands,
scoped STORM and shared groups, accepted pending LIVE replay, pending STORM stop,
continued sequencing, held/sustained DRAIN, rejected replacement, natural release,
completed/stolen orphan metadata, stale receipt/release, multiple cycles with
monotonic IDs, mode/ARP shutdown, capacity96/288, ticket/generation exhaustion,
missing binding, unexpected replay and explicit CC120/panic.

CPU2 requests are made before `mix_block`; state changes occur only after its
existing join/reconciliation. Assertions cover OWNED/DRAIN/OFF epochs, new input
refusal, surviving SEQ/LIVE, final STORM off and repeated cycles. Full/prefix error
fallback retains its inherited re-executed-DSP behavior: no claim of PCM equality
to a successful job. Each configured failure/split is deterministic, with lifecycle
and generation invariants checked. Host tests do not prove target cache/timing.

`focused/results.json` records the initial738579/38-check run, both paired audio
checks, exact legacy comparisons and112 CPU2 cases. Final added pure control and
stale-ticket checks were rebuilt/repeated separately (`final*.log`,
`strict-final.log`):738596/51 supersede earlier counts. The only final production
refinement rejects invalid private command/mask combinations; valid CPU2 scenarios
remain applicable. No qualification assertion/golden was weakened.

Whole-render ASan/UBSan retains existing signed-overflow/shift exclusions in old
DSP; no new exclusions. The first wet-tail probe seeded ROOM while HALL was active;
its nonzero assertion correctly failed. The fixture now selects ROOM and an
explicit master level, with identical settings in both independent processes.
An external timing probe's local variable initially shadowed `exit`; that harness
compile error was fixed without firmware changes.

Fresh inherited failures remain ratchet5, SEQ1552, motion30, diagnostic MIDI15.
Historical shipping-test `ANALOG_PRESETS/PM_COUNT` build blockers and LP-closing
smoothing limitation remain. Accepted bank/C persistence/stable editor/C editor
26299/109035/2909/2663 evidence is reused: those formats/implementations did not
change. G1, G2a.3, strict release12000 and broad release887680/112-case evidence
are reused rather than recreated. No unresolved new regression remains.

## Resources and computation

Identical native x86-64 `cc -O2 -g -ffp-contract=off` fixtures; setup executes one
identical empty block before notes in all profiles. Managed setup processes the
real activation request there. Default-off renderer/transport ABI is unchanged.
GNU size aggregate text is not target flash.

| Profile | Text aggregate | Data aggregate | BSS |
|---|---:|---:|---:|
| Parent/current all flags off |551087|16604|306472 |
| Infrastructure, private release switch unused |571278|16604|314376 |
| Parent exercised owner-aware release |575794|16604|314376 |
| Lifecycle compiled, OFF |578978|16604|314376 |
| Managed OWNED |579194|16612|314376 |
| Managed OWNED plus optional diagnostics |581594|16612|317096 |

Increment over exercised release reference: aggregate text3400 bytes; actual ELF
`.text` +3008, `.rodata` unchanged. Actual `.data`428 bytes is unchanged; the8-byte
aggregate data increase is a host `.got.plt` entry for the benchmark's new `abort`
assertion. It is not initialized lifecycle state. BSS is unchanged through host
alignment. The lifecycle explicitly declares6 bytes (alignment1), not a free target
RAM assumption. Combined explicit normal candidate state is7818 native bytes;
ledger5864/stage72/adapter192/mirror1680 and capacities96/288/32 are unchanged.
No grain/track records, audio buffers, heap, engine reservation or pool arrays grow.
Target ABI/link/map and actual allocation margins remain unmeasured.

Median host measurements:5 sequential render runs,9 event/cleanup runs, no
concurrent compilation. Render signatures match across profiles.

| Profile | Note ns/event |96-note CC123 ns |1-track ns/frame |4-track ns/frame |
|---|---:|---:|---:|---:|
| Parent owned release |608.728|30356|81.913|211.315 |
| Lifecycle compiled, OFF |520.812|27101|82.745|211.422 |
| Managed OWNED |640.518|30196|84.053|218.667 |
| Managed plus diagnostics |642.257|32259|83.763|220.563 |

Managed note cost adds about32ns (5.2%); full render adds about2.6%/3.5% in these
one/four-track probes. Cleanup remains within host noise: modes/priorities30.0–49.3us
versus parent30.1–49.3us. No target CPU conclusion follows.

Separate host-only no-C1-boundary probe,10000 cycles, median5 runs, including clock
call overhead: activation request+predicate729ns; empty STOP253ns; steady OWNED
poll30ns; held-owner DRAIN poll21ns; empty deactivate+exit933ns. A compiler memory
barrier prevents hoisting; it adds no firmware code. These are not target cycles.

Bounds: one queued command; at most one explicit command plus one automatic
OWNED→DRAIN transition and one exit check per poll. OWNED health checks32 joined
slots plus4 configurations. Held DRAIN exits early on owners/inputs; it does not
rescan or repeatedly cancel all requests. Activation/final exit can inspect2048
MIDI note bytes plus fixed request/component/group/control arrays. STOP has at
most96 requests/288 stored components through existing bounded release routing.
Pending replay checks at most288 components per token,≤4 queue entries per track.
There is no per-sample ownership scan or busy-wait, and no automatic timeout.

Host frame evidence: `ow_health/configuration`8 bytes each, `ow_quiet`24,
`ow_cancel`144 (contains release work); off wrapper256 unchanged from Part A;
`mix_block`192 versus parent208 due compiler layout. These are individual host
frames, not call-chain high-water or FM1 stack qualification.

## Target qualification preparation

Review snapshot is commitaf462cb plus the11-file Part B patch/manifest in
`/workspace/artifacts/grainstorm-activation-drain-review/`, engine pin above.
No JieLi build, alternative toolchain provisioning or Actions work was attempted.
Previously checked supported compiler/SDK markers are unavailable locally at
`/home/agent/.jieli/toolchain/pi32v2/bin/clang` and
`/home/agent/fw-AC79_AIoT_SDK/cpu/wl82/tools/uboot.boot`.

Default-off baseline: `FELUCCA_SIZE=1 ./build_coffee_grains.sh`.
Other compile profiles preserve all compact flags. The builder does not forward
arbitrary environment feature names; explicitly extend its unchanged CFLAGS:

```sh
export JIELI_TOOLCHAIN=/actual/existing/toolchain AC79_SDK=/actual/existing/sdk
export FELUCCA_SIZE=1 FELUCCA_SLICE=0 FELUCCA_ICONS=0 FELUCCA_CDC=0
export FELUCCA_UAC=0 FELUCCA_CPU2=1 FELUCCA_OTA=0 FELUCCA_FLASH=1
export FELUCCA_FACTORY_22K=1 FELUCCA_BOOT_ART=1 FELUCCA_HOME_ART=1
export FOUNDATION_PROFILE=lifecycle  # infrastructure, owned-release, lifecycle, diagnostics
python3 - <<'PY'
import importlib.util, os
p=os.environ['FOUNDATION_PROFILE']
assert p in ('infrastructure','owned-release','lifecycle','diagnostics')
s=importlib.util.spec_from_file_location('foundation_build','tools/build.py')
b=importlib.util.module_from_spec(s);s.loader.exec_module(b)
flags={'FELUCCA_VOICE_LIFECYCLE':1,'FELUCCA_OWNERSHIP_SHADOW':1,
 'FELUCCA_STAGED_INPUT':1,'FELUCCA_OWNED_INPUT_TEST':1,
 'FELUCCA_OWNED_RELEASE_TEST':int(p!='infrastructure'),
 'FELUCCA_OWNERSHIP_LIFECYCLE_TEST':int(p in ('lifecycle','diagnostics')),
 'FELUCCA_INPUT_OBSERVER':int(p=='diagnostics'),
 'FELUCCA_VOICE_OBSERVER':int(p=='diagnostics')}
b.CFLAGS += [f'-D{k}={v}' for k,v in flags.items()]
raise SystemExit(b.main())
PY
```

Profiles are compile configurations, not user activation. Existing release-only
qualification still needs its approved fresh-state caller; managed lifecycle uses
`ow_activate`/STOP/deactivate requests on the serialized C0 schedule. No caller was
added to shipping firmware. An optimizer may remove unexercised paths; verify actual
retained symbols/defines before claiming enabled target size. Add only an approved
controlled target test entry for measurements, not a UI/debugger live-switch recipe.
Diagnostics are optional/lossy and must never become lifecycle authority.

Link qualification: exact source/engine/SDK/toolchain identity, successful ELF/link,
flash/text/rodata/data/BSS/pool regions/margins, package integrity and warnings.
Runtime qualification separately requires target stack high-water, C0/C1 visibility
and fallback, callback deadlines under dense4-track DSP plus control floods,
activation/final-exit scans, mode-specific cleanup and effects. Host measurements
establish none of those hardware gates. No firmware artifact or flash was produced.

## Inventory, preservation and next scope

Modified: `firmware/src/{ownership_shadow.h,input_admission.h,owned_release.h,seq.c,fx.c}`.
New: `firmware/src/ownership_lifecycle.h`,
`tests/{ownership_lifecycle_test.c,ownership_lifecycle_legacy_test.c,ownership_lifecycle_cpu2_test.c,run_ownership_lifecycle.py}`,
and `docs/grainstorm-g2a-activation-drain.md`.

GO: restricted host FOUNDATION lifecycle review and supported-toolchain target
qualification preparation. NO-GO: unrestricted production activation, hardware
fit/deadline claims or active GRAINSTORM. Remaining host scope limits are deliberate,
not claims of ARP/live-mode/project-migration support.

Next smallest step is an approved target-only controlled caller using this queue,
then actual FM1 link/memory/stack/deadline qualification. After those gates, minimum
G2b ALPHA scope is a bounded ticket-carrying STORM note/probability producer using
the existing four-lane shared clock and the qualified STOP lifecycle. No LINK,
gestures, macros, MEMORY/MORPH/DNA/GEL, new event bank, persistence or UI is authorized
by this assignment.

Original worktree remains a809866 with empty index and24 protected files matching
canonical `9d96973b71b713b023114ea98867a65eb9f9252a415a507b8d9e5b2d24078d45`.
Frozen `test/fm1-mod-matrix-119` remains clean at a809866. LFO2 and `/workspace/Felucca`
are untouched. Part B remains uncommitted. No push, merge, flash or release occurred.
