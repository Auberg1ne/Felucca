# GRAINSTORM P4.6 — SPACE

Parent: `f6debe5984a3270ddfdcfe5e1ae2ec8584702427`.
Branch: `feat/grainstorm-performance-p46-space`.
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.

## Musical contract

SPACE is a runtime-only CONDUCTOR macro, 0–127, default0. It attenuates the
probability of responding on a recently successful **destination**. It is not
stereo width, an effect send, a granular patch parameter, a new modulation route,
a new sequencer or a routing algorithm. The configured target, pitch relationship,
CHAOS pitch rule, velocity, duration and gesture are unchanged.

The probability order is precisely:

1. Existing raw eligibility: participating source/target, LINK, mute/domain and
   gesture/rate checks remain at their established boundaries.
2. FOCUS: `floor(raw_LINK * target_FOCUS / 127)`.
3. MOTION: the existing source-offset triangle and rounding, unchanged.
4. SPACE: attenuate that already effective integer ceiling using destination
   recency. ENERGY remains the existing separate probability test.
5. The existing gesture's probability comparison/draw; counterpoint, CHAOS and
   the single allocator/admission kernel remain downstream.

SPACE never boosts a threshold or redirects a response. It may lower total
activity; balanced destination counts, fewer repeats and a conserved total are
**not** promised. If every source points to one destination, all responses still
point there. Finite phrases can be unchanged at a small nonzero depth.

## Fixed-point arithmetic and recovery

`grainstorm_space.h` owns four uint16 recency values `gs.recent[0..3]`, each in
0..16384, and a uint8 same-block success mask `gs.hit`. There are no voice pointers,
request identities, borrowed modulation states, time-dependent seeds or new RNG.
One common `GS_LINK` helper wraps the prior `GM_LINK` for PRESS, RELEASE and HOLD.

Let C be the pre-SPACE integer threshold, d the SPACE depth, and r destination
recency. There is one final floor and one **constant** division:

```
R = 16384
D = 4 * 127 * R = 8323072
threshold = floor(C * (D - 3*d*r) / D)
```

Depth zero returns C directly. Zero ceiling/recency also returns directly.
For valid inputs C,d≤127 and r≤16384, `3*d*r≤6242304`; the subtraction stays
nonnegative and the largest complete numerator is1057030144, below2^30.
All production operations use bounded uint32 arithmetic; no 64-bit, float or
variable division is introduced. Threshold is0..C, monotonic in depth/recency.
The depth controls attenuation only, never recovery speed.

At d127/r16384, the conceptual gain is exactly¼ (75% attenuation), but the final
integer floor matters: C127→31 (75.59055% numeric threshold reduction), C4→1,
C1/2/3→0 (100% threshold reduction). Even a small nonzero attenuation can take
C1 to zero. Recency zero restores C **exactly**. The unchanged legacy comparison
also quantizes probability bytes: threshold31 passes63/256 bytes, versus all
bytes at threshold127, so that full-ceiling example is75.390625% probability
attenuation. No extra random draw or alternate comparison is introduced.

Recovery uses the audio/control timebase, not milliseconds or source-sample rate:

```
GS_DECAY = floor((R*CTL + FS/2) / FS) = 12 at FS44100, CTL32
recover(r) = r > 12 ? r-12 : 0
```

Full recovery takes ceil(16384/12)=**1366 valid following control blocks**, or
**43712 frames /44100 = 0.991201814 seconds**. The last decrement saturates4→0.
Short/invalid blocks and suspended runtime produce no catch-up work.

### Update ordering and bounded work

A fully successful admission refreshes the actual destination to R immediately,
after the required transaction and existing accepted-note accounting. It marks
that destination in `gs.hit`. No probability miss, rate/capacity refusal, allocator
refusal or failed transaction refreshes recency. A fault may clear all history as
an authoritative lifecycle action; that is a reset, not a successful refresh.

After PRESS/RELEASE/HOLD event processing, before `ga.window` closes and before
CPU2 dispatch, `ga_end_events()` recovers counters only in a valid CTL-sized
PLAYING/OWNED domain with SPACE>0. It skips destinations already refreshed in
that block, then clears the success mask. Thus each counter has at most one
**normal** update per block: at most four recovery writes when there is no success,
or one success refresh plus at most three recovery writes. A later same-block
probability check observes the immediate refresh, but the existing one-accounted-
attempt flag still prevents another admission.

The threshold for a new block uses the recency left by the preceding block;
recovery is at the **end**, not an extra beginning-of-block decay. This deliberate
ordering avoids writing a destination once for decay and again for refresh.
It does not add an admission path or second attempt. At SPACE0 there is no
recovery loop/domain scan; configuration clears recency and admissions do not
track it. The small mask is cleared at the existing end-of-events boundary.

Worst normal work: one existing four-track `ow_configuration(1)` check (not an
allocator/voice-pool scan), four bounded counter checks and at most four counter
updates, plus mask housekeeping. A nonneutral evaluated threshold adds at most
three bounded multiplies (one by3), one subtraction and one constant division,
with guard branches/read; no RNG, scan or loop. A successful refresh adds one
counter store and mask OR, already counted in the four normal updates.

Lifecycle and scoped cleanup are separate from normal recovery: each existing
reset adds four zero stores and mask clearing; each scoped CC or participation
change adds a four-entry bounded mask check/clear. Multiple existing reset/CC
messages can occur in one block. These cleanup operations are **not** falsely
included in a four-total-stores claim. The existing MIDI ingress drain and its
concurrent producer are unchanged; queue capacity64 alone is not a new whole-
callback timing bound. No new unbounded loop, lock, allocation, sample decoding,
per-sample processing or CPU2 communication is added.

## Lifecycle and configuration

`FELUCCA_GRAINSTORM_SPACE` defaults0 and requires CHAOS, MOTION, CONDUCTOR and all
previous dependencies. Build-script and C checks enforce this chain. The new
runtime field must be≤127 before configuration/history mutation. It is copied
through the existing complete coherent command/status mechanism; no direct
foreground mutation, external editor protocol or persistence change occurs.

| Event | Policy |
|---|---|
| Boot / authoritative PLAY | Counters/mask zero; no automatic PLAY |
| STOP, panic, overflow, invalid ownership/engine/mode domain | Clear recency beside existing authoritative MOTION/CHAOS cleanup; existing drain/releases untouched |
| Project restoration fence | Clear at existing serialized RELEASE fence consumer; existing stale-input prevention retained |
| Existing non-SEL MIDI route cleanup | Clear beside existing global relationship reset; route-to-SEL alone retains it unless another invalidation applies |
| SPACE becomes zero | Clear all counters/mask immediately at C0 config acceptance; skip recovery/tracking |
| Reactivation | Start neutral, no catch-up |
| Nonzero SPACE edits | Preserve recency, HOLD seeds, counterpoint history, MOTION phase and CHAOS stream |
| ENERGY/FOCUS/LINK/MOTION/CHAOS edits | Preserve destination recency; existing independent macro semantics unchanged |
| Target/topology edit | Preserve destination history; the newly configured target uses its existing recency, never a SPACE-chosen target |
| Participation bit changes | Clear recency only for destinations whose own participation bit changes, on removal and re-addition; unrelated targets retain history |
| HOLD/RELEASE toggles; ordinary releases/sustain | Retain recency, which continues normal recovery |
| ENERGY0, mute, no eligible links | No autonomous event; counters continue recovery in a valid running domain |
| Scoped CC120/123 | Clear destinations selected by the existing midi_targets(channel) mask; unrelated destination history survives unless a separate global domain invalidation requires clearing it |

Counters have destination history, not producer/channel provenance. Removing a
source does not clear a different destination merely because the source once
sent a response there. Same-destination successes from multiple sources share
one recovery value. Scoped cleanup is intentionally the existing track mask,
not an invented attribution model. Shared acoustic admission is still a successful
logical STORM admission and refreshes the destination.

SPACE's config value is runtime-only and survives fences like existing macro
settings; no project/preset parameter or saved knob value is introduced. Ordinary
SPACE edits do not reset another macro/RNG/history. SPACE itself makes no random
draw. Nonneutral SPACE can suppress later candidates/admissions, so subsequent
normal CHAOS/event/DSP streams can intentionally differ; counterfactual full-state
identity is required at SPACE0, not for intentionally different generated music.

## Admission and UI

PRESS > RELEASE > HOLD, four concurrent STORM requests, one accounted attempt per
block, frame/84ms limits, no stealing/recursion/queue/retry/catch-up and existing
required releases remain unchanged. A zero quantized SPACE threshold preserves
the established eligible-opportunity semantics: its existing probability draw
and priority miss remain, without CP history, CHAOS draw, admission or retry.
The exact CONTRAST reflection and CHAOS first-anchor rule are untouched.
Ordinary LIVE/SEQ gates, pitches and shared-group ownership remain independent.

CONDUCTOR now has K1 ENERGY / K2 MOTION / K3 CHAOS / K4 SPACE. Existing graph/page
IDs and navigation are unchanged; no wider UI redesign. Four compact rows and
knobs reuse existing canvas/fonts/cache. Desired versus confirmed config still
uses EDIT PENDING / CONFIG APPLIED. No recency/mask is published to the UI and
no animated activity is invented. `grainstorm-p46-screens/` contains actual240×240
firmware RGB565 canvas output converted to PNG, not a drawn mockup. Physical
LCD/DMA/readability qualification remains separate from host capture evidence.

## Source inventory

| File | Changes/symbols |
|---|---|
| `grainstorm_space.h` | new C0 state, gs_scale/link/recover/step/hit/scope/reset |
| `ownership_shadow.h` | default gate, dependency validation, helper declarations, GS_LINK |
| `grainstorm_alpha.h` | runtime field/default/validation, scoped config handling, PRESS threshold, success commit, recovery/lifecycle boundaries |
| `grainstorm_hold.h`, `grainstorm_release.h` | same shared threshold; RELEASE project reset |
| `grainstorm_mailbox.h` | runtime default0 only; STOP/publication semantics unchanged |
| `seq.c`, `midi_control.c` | private reset at existing global fences and mask-scoped CC cleanup |
| `ui_grainstorm.c` | K4 clamped edit and coherent config equality |
| `ui_grainstorm_draw.c` | gated four-macro layout |
| `tools/build.py` | SPACE opt-in and dependency gate |

The complete test/report/screenshot inventory and hashes are in the adjacent
`grainstorm-performance-p46-results.json`. There are no changes to granular DSP,
engine pin, samples/user slots, core parameter IDs, modulation/ENV, storage,
editor protocol, polyphony/grain capacity or partitions. The P3 counterpoint
initializer and entire counterpoint header are unchanged. No warning cleanup,
SPACE effect/panning, advanced gestures/MEMORY/SEQUENCE/MORPH/DNA/GEL, merge,
flashing or public release is included.

## Qualification

Final fresh outputs and per-case signatures/statistics are retained in the JSON
report and raw archive. Host gates include strict ASan/UBSan for integer helpers,
all rounding/recovery states and a 10000-cycle recovery soak; complete-config and
command tests additionally use TSan. Actual render/allocator fixtures retain the
existing whole-DSP signed-overflow/shift exclusions; no broader exclusion or old
golden rebaseline is introduced. Historical pre-S1/earlier-audio fixture limitations
are not repaired. No new production regression was found.

Fresh completed gates:

| Gate | Result |
|---|---|
| Actual success/refusal/lifecycle/recovery | 813,662 checks, exact replay |
| Active composition/eligibility | 1,559,122 checks +replay; all sources, ENERGY/LINK/FOCUS/MOTION/mute/mask suppression, ordinary macro edits and H/R recovery |
| Active SPACE ownership | 20,646 checks +replay; LOCAL/MIDI/SEQ, shared LIVE+SEQ+STORM, independent STOP and unchanged LIVE pitches |
| Strict fixed-point/recovery | 282,128,225 check groups, exhaustive C/depth/recency, all recovery states and10000 recovery cycles |
| Commands/status concurrency | 100000 STOP/OFF cycles and100000 concurrent complete-config/status edits; strict ASan/UBSan and TSan |
| SPACE0 with active macros | 540 exact P4.4 PCM/RNG/MOTION/CHAOS/grain/decoder/allocator/ledger/ownership/gesture/CP pairs +replay |
| Frozen PCM/state | 96 exact parent pairs |
| Compiled out | Three complete production native compiler-assembly/data identities and byte-identical complete matched native UI ELF |
| CPU2 | 576 fault/split/mode/relationship/SPACE histories +replay |
| Audio/topologies | 720 all-source/personality/relationship/gesture/depth histories +48 eight-second topology histories; exact replay and per-block recovery/routing assertions |
| Actual UI | 21,229,127 checks; all four controls/pending/applied/bounds/navigation;1000 recovery-only frames without redraw |
| T1/T2/T3 / lifecycle | T1 18,412,832; T2 math16,258,904; strict HAL/IRQ/snapshot/capture; lifecycle738,596 |
| Envelope / STUTTER gate | 306→0 Hann silent cases/7232; all128 windows; gate42,069,041 |
| Filter matrix / transitions / response | 496,437 /3,553,312 /612 strict checks |
| Register validator / assets | Actual repository validator PASS; all seven generated headers match parent |

No new production regression was found. New-header forward-declaration and
standalone test-helper bring-up errors were fixed before final qualification;
no validator or assertion was removed to accommodate a behavior failure.

Descriptive topology results below pool three eight-second FOLLOW runs
(PRESS/RELEASE/HOLD), ORCH/CLOUD, with active MOTION64/CHAOS64. Same controlled
seeds across settings are intentional comparisons, not independent population
trials. Concentration is sum(destination_count²)/total²; ¼ is equal four-way and1
is a single destination. Repeat frequency is consecutive admitted responses to
the same destination, within each run; pooled denominator is sum(N-1).

| Configured topology | Admissions S0 /32 /64 /127 | Concentration S0→127 | Repeat frequency S0→127 |
|---|---|---|---|
| Cycle | 200 /180 /160 /137 | 0.2504→0.2504 | 1.02%→3.73% |
| All four sources → G2 | 171 /142 /115 /81 | 1→1 | 100%→100% |
| Reciprocal pairs | 200 /180 /160 /137 | 0.2504→0.2504 | 1.02%→3.73% |
| Self links | 95 /87 /79 /70 | 0.2514→0.2502 | 4.35%→8.96% |

The fan-in cases never admitted to G1/G3/G4. SPACE cannot spread activity into
unconfigured destinations. These fixtures lower total activity but demonstrate
that repeat frequency need not improve. Each long case also suspends ENERGY and
verifies full recency retirement after1366 valid blocks. Per-destination minimum
repeat gaps and recovery transitions are retained in the JSON; an unobserved repeat
gap is represented as unavailable, not a measured zero.

Compared with matching SPACE0 short audio, PCM changed in60/180 cases at32,
120/180 at64, and180/180 at127. Unchanged finite phrases at small depths are
expected probability/quantization outcomes, not forced variation. All768 fixture
peaks were164..16479 in native mixer output units; this is sampled host evidence,
not a global clipping or hardware-output qualification.

Native full-UI matched GCC `-Os` sections: text286846→286718 (−128),
rodata178488→178456 (−32), data.rel.ro27000→27000, data520→520,
BSS808288→808352 (+64). These are native test executables including display/test
storage; **no target flash saving or64-byte target RAM prediction is claimed**.
The complete matched disabled native UI ELF is byte-identical to parent; three
full production compiler assembly/data profiles also match with SPACE compiled
out (no date masking). Native assembly containing existing pi32v2 HAL opcodes
is not an FM1 object/image proof.

Explicit state: counters8 bytes +mask1 byte, native struct10 bytes/alignment2.
The new config member is one logical byte; native config28→32, packet36→40,
status68→72, mailbox124→132, foreground120→128, graph cache64→68. GA remains176
because its pre-existing note-array alignment absorbs the config growth. Named
stored config growth is20 bytes plus10-byte recency state; aggregate BSS growth
includes additional alignment. Do not assume target uint64 alignment matches host.
No engine reservation, pool or per-voice/grain state is allocated.

Native frames are compiler/inlining-dependent: ga_configure40→48, ga_live80→96,
g2_draw304→288, mix_block320(dynamic bounded)→208(static); new gs_link/reset/scope
frames8 each. Other functions are combined/inlined, not measured as zero. The
inherited hostsim strips attributes, so native changes do not prove JieLi outlining
or whole-call-chain high-water marks. Complete frame files are retained raw.

The native microbenchmark measures one threshold and, when nonzero, four-counter
recovery plus a synthetic success every128 blocks. It excludes the domain check,
full mixer, interrupt wrapper and concurrent cores. Process CPU-clock trials are
recorded separately (five-trial medians0.880ns at0 and4.661ns at127 per synthetic
block+threshold, increment3.781ns); they do not establish FM1 deadline, stack or interrupt safety.

## Reproduction and FM1 commands

Use distinct clean parent/candidate trees and the pinned engine. Generate assets
with the normal compact profile and existing BUILDING.md Python dependencies:

```sh
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
FELUCCA_SLICE=0 FELUCCA_FACTORY_22K=1 PYTHONDONTWRITEBYTECODE=1 python - <<'PY'
import runpy
runpy.run_path('tools/build.py')['generate']()
PY
sha256sum build/gen/felucca_samples.h
# 9643f0d8d1ed7c5d0b07dafa1013634ec172120393804858561b201bc0c755c4
```

Run from the candidate into new nonexistent output folders outside its tree:

```sh
python tests/run_grainstorm_space.py --out /tmp/p46-control
python tests/run_grainstorm_space_ui.py --out /tmp/p46-ui
python tests/run_grainstorm_space_cpu2.py --out /tmp/p46-cpu2
python tests/run_grainstorm_space_audio.py --parent-tree /path/to/clean-P4.4 --out /tmp/p46-neutral
python tests/run_grainstorm_space_distribution.py --out /tmp/p46-distribution
python tests/run_grainstorm_space_compat.py --parent-tree /path/to/clean-P4.4 --out /tmp/p46-compat
python tests/run_grainstorm_space_resources.py --parent-tree /path/to/clean-P4.4 --out /tmp/p46-resources
PYTHONDONTWRITEBYTECODE=1 python tests/run_grainstorm_hold_regressions.py --out /tmp/p46-regressions
cc -Os -Wall -Wextra -Werror -fstack-usage tests/grainstorm_space_cost_test.c -o /tmp/p46-cost
/tmp/p46-cost
```

User-supplied P4.4 FM1 OTA0 baseline: app505280/581564, margin76284;
RAM52456/73728, pool333096/368640; RAM916instructions/no calls, C1 119/job-only,
register/sample validation PASS, CHAOS0 exact P4.2 target identity. Enabled SHA256:
`05590570e54d545a3227ed4c25e2ee09c85c680bc95ee245bb00bbae6b2aec6b`.
MOTION/CHAOS physical acceptance is still unreported. This task does not claim it.

No local FM1 SPACE build is claimed. In two separate clean candidate worktrees,
using the actual JieLi/SDK environment, run enabled OTA0:

```sh
set -o pipefail
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
FELUCCA_SIZE=1 FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1 \
FELUCCA_GRAINSTORM_RELEASE=1 FELUCCA_GRAINSTORM_COUNTERPOINT=1 \
FELUCCA_GRAINSTORM_CONDUCTOR=1 FELUCCA_GRAINSTORM_MOTION=1 \
FELUCCA_GRAINSTORM_CHAOS=1 FELUCCA_GRAINSTORM_SPACE=1 \
FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 \
./build_coffee_grains.sh 2>&1 | tee p46-space-enabled-ota0.log
sha256sum build/felucca.bin build/felucca.fwsc
```

Repeat in the other clean worktree with SPACE=0 and
`p46-space-disabled-ota0.log`. Wrapper compact flags, CPU2, factory22k and artwork
remain unchanged. Preserve complete logs, ELF/section/symbol/disassembly, POOL,
package-integrity and checksums; require RAM/C1/register validators. Retain all
six inherited target warnings; a new local target warning count is not asserted.

Disabled target identity must be checked against exact P4.4 flags/toolchain/assets
and matching date. If dates differ, independently identify that actual date field
and require agreement everywhere else. The historical P3/INIT-AUDIT single-byte
exception is not a mask for a new build. No arbitrary difference is ignored.

Physical follow-up must audition all four macros/gestures/relationships and
finite-topology density changes, shared LIVE/SEQ ownership, counter recovery,
page editing, STOP/drain, panic/project cleanup. Monitor existing T2/T3 telemetry;
full IRQ bound remains invalid without calibrated omitted-overhead proof. FM1
link, physical stack/high-water, full timing and physical LCD qualification remain
pending, regardless of native timing or source bounds.

22 prior worktree HEAD/status/index records and313 artifact hashes are
reverified unchanged.
The original24-file manifest remains unavailable; no verification claim is made
for it. Existing firmware artifacts remain untouched; only this isolated branch
is published.

Raw qualification archive: `/workspace/artifacts/grainstorm-performance-p46-space/host-evidence.tar.gz` (4,572,290 bytes).
SHA256: `90351a195afc9d0ca53c0514290a7bf4cf1a63d519d71a481620d0aa0c469d6b`.
The committed JSON retains all comparison/signature/distribution records and
exact source hashes. No FM1 executable/package is represented as built here.
