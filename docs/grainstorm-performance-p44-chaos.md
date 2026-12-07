# GRAINSTORM P4.4 — CHAOS

Parent: `a5a566a8a2f11d2c61ba3634939dbe01f75e48b2`.
Branch: `feat/grainstorm-performance-p44-chaos`.
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.

## Musical contract and counterpoint audit

CHAOS is a runtime-only conducting macro, 0–127, default0. It is independent of
STUTTER's existing granular CHAOS parameter. It changes only newly proposed
STORM pitches, after gesture/ENERGY/LINK/FOCUS/MOTION tests and the shared rate,
state and four-request-capacity checks, before pitch-dependent allocator
preflight. Destination, duration, velocity and gesture remain unchanged. No
ordinary keyboard/SEQ pitch, synthesis parameter, generated sounding note,
storage field, editor protocol, modulation source or destination is edited.

One private draw selects an optional offset from `{-12,-7,+7,+12}`. With depth d:

```
selected = (draw >> 24) < d;          // exact d/256 selection probability
slot = (draw >> 16) & 3;
proposed = normal_counterpoint_pitch + offsets[slot];
result = vary_allowed && selected && 0 <= proposed && proposed <= 127
       ? proposed : normal_counterpoint_pitch;
```

At depths32/64/127 selection probability is12.5%/25%/49.609375%. Each offset has
an equal conditional 1/4 probability in the integer selection model. This is
not scale quantization or a guarantee of in-key harmony. An invalid outward
pitch keeps the original valid pitch; it never wraps, clamps to a different
replacement, selects again or retries admission.

**CONTRAST restriction:** P3 defines an exact reflected interval based on the
last admitted source/response, including repeated identical source notes giving
identical responses. An arbitrary later offset would break that existing
contract. Therefore an uninitialized CONTRAST source may receive a varied first
anchor; once its history is valid, all subsequent offsets are suppressed until
an existing authoritative scope/relationship invalidation clears it. Subsequent
reflections use the actual admitted first anchor and retain the established
clamping/repetition rules. No weaker direction-only contract is substituted.
FOLLOW and ANSWER permit the bounded offset on each eligible proposal. Their
normal relationship pitch selection still occurs first.

Counterpoint history commits only after successful admission. The kernel returns
the actual admitted pitch through a stack-local output pointer; CONTRAST stores
that value, not the pre-CHAOS proposal. Suppression, capacity/rate/state refusal,
allocator refusal or transactional failure cannot commit history. The existing
P3 `{0}` initializer is unchanged, with its inherited warning retained.

## RNG, admission and ownership boundary

`grainstorm_chaos.h` owns one uint32 C0 stream. Seed is
`GC_INITIAL=0x4348414f` ("CHAO"). Each draw is unsigned xorshift32:
`x ^= x<<13; x ^= x>>17; x ^= x<<5`. Boot storage is zero; the existing inactive
C0 lifecycle reset establishes the seed, as does authoritative PLAY. A defensive
zero state uses this same constant before its next draw, never clock entropy.
No PRESS/HOLD/RELEASE, event modulation, synthesis, allocator or global RNG is
borrowed, reseeded or directly advanced to make a CHAOS decision. Normal
legacy event processing still advances its existing streams when it admits or
renders the resulting note. A nonneutral pitch can change fresh/shared voice
selection and subsequent musical histories; counterfactual full-state identity
is promised only at CHAOS0, not for intentionally different admitted music.

- At CHAOS0, return the original pitch without advancing the private stream.
- At positive CHAOS, draw once after shared state, rate and capacity checks and
  STORM key-collision checks, immediately before `ga_allocation()`.
- Probability/participation suppression and rate/capacity refusal draw nothing.
- The new draw also occurs for CONTRAST-locked candidates (then ignored), and
  candidates refused by subsequent allocator preflight, including target mute,
  voice mode/capacity and later admission-resource refusal. There is no retry.
- Selection, permitted candidate variation and successful admitted variation
  are different quantities. Boundaries, CONTRAST and preflight can reduce the
  latter two; raw d/256 must not be presented as the audible variation rate.

`ga_admit_pitch()` is the one authoritative admission kernel when compiled in.
The old three-argument `ga_admit()` adapter remains for direct/legacy test
callers and forwards to that kernel; it does not allocate separately. In normal
production all gestures reach the same `gcp_admit()` and kernel. The existing
noinline admission boundary remains expressed in target source. No capacity,
request identity, revision/generation check, ownership action, victim ranking,
CPU2 dispatch or scheduler policy changed.

The first accounted attempt sets existing `ga.attempted` before any CHAOS draw.
Thus **at most one private draw per control block**, even if that candidate is
refused or multiple LIVE events occur. Four concurrent STORM requests, PRESS >
RELEASE > HOLD, frame/84ms limits, no stealing, no recursion/backlog/catch-up,
required releases and scoped STOP/drain remain authoritative. Ordinary LIVE and
SEQ ownership is independent, including shared acoustic groups.

## Configuration and lifecycle

`FELUCCA_GRAINSTORM_CHAOS` defaults0. Enabling requires MOTION, CONDUCTOR,
COUNTERPOINT, RELEASE, HOLD and ALPHA. Build-script and C preprocessor checks
reject an inconsistent profile. The runtime config member is validated <=127
before `gcp_configure()` or any configuration/history mutation. Existing complete
coherent config/status transport and STOP acknowledgement ordering are reused.
There is no asynchronous UI write to this RNG, history or ownership state.

| Transition | Private RNG policy |
|---|---|
| Boot/inactive lifecycle | Zero-initialized storage, then seed reset at existing serialized C0 inactive reconciliation; no automatic PLAY |
| Authoritative PLAY | Reset to GC_INITIAL, before subsequent candidate draws |
| STOP, panic, overflow | Reset; existing cancellation/drain unchanged |
| Project restoration fence | Reset at existing serialized RELEASE fence consumer; stale-input protection unchanged |
| Invalid ownership/domain, unsupported engine/mode | Reset beside existing MOTION/counterpoint reset |
| MIDI route cleanup | Reset when existing midi_route_block runs (a transition to a non-SEL route); route-to-SEL alone retains it, matching existing relationship cleanup boundaries |
| Active CHAOS0 | Freeze; no draw |
| Active re-enable | Resume private stream without catch-up or implicit reset |
| ENERGY/FOCUS/LINK/MOTION suppresses an opportunity | No candidate, no draw |
| Ordinary CHAOS/MOTION/FOCUS/ENERGY edit, page switch, HOLD/RELEASE toggle | Preserve stream, seeds, counterpoint history and MOTION phase |
| Scoped CC120/123 | Existing scoped cleanup; no unrelated global-stream reset |

CHAOS configuration value survives STOP/project fences like existing runtime
macro settings; boot defaults0. Nothing is persisted. An active edit affects
future candidates only; it cannot retune or cancel an admitted generated note.
New RNG state is not part of the UI snapshot, so randomness cannot cause redraws.

## UI and exact source inventory

CONDUCTOR K1 ENERGY / K2 MOTION / K3 CHAOS, K4 inactive. Existing pending/applied
status reflects coherent confirmed config; desired value is not confirmation.
All existing page IDs, FOCUS/LINK/RELATION controls, header and navigation remain.
The three compact bars and knob controls reuse existing canvas/fonts; no new
framebuffer, artwork or phase/random animation. `grainstorm-p44-screens/` contains
actual firmware 240×240 RGB565 canvas captures converted to PNG, not a mock UI.
They do not qualify physical LCD/DMA behavior.

Production changes:

| File | Symbols/change |
|---|---|
| `grainstorm_chaos.h` | new gc_reset/gc_next/gc_select/gc_candidate and C0 RNG; default no-op test trace |
| `ownership_shadow.h` | compile gate and dependency check/forward declaration |
| `grainstorm_alpha.h` | ga_config_t field/default/validation; single admission kernel; actual-pitch return; reset beside gm_reset |
| `grainstorm_counterpoint.h` | gcp_admit optional kernel call and CONTRAST lock; successful actual-pitch history; initializer unchanged |
| `grainstorm_mailbox.h` | zero config default only; protocol ordering unchanged |
| `grainstorm_release.h`, `seq.c`, `midi_control.c` | private reset at existing project/panic/overflow/route lifecycle points |
| `ui_grainstorm.c` | K3 bounded edit, coherent config equality |
| `ui_grainstorm_draw.c` | gated three-control layout, no K4 function |
| `tools/build.py` | boolean gate/dependencies and define |

No change to `eng_grain.c`, engine submodule, factory/user samples, project/preset
formats, source/destination IDs, modulation/ENV, partitions, voice/grain limits,
CPU2 code or hardware register access. No SPACE or advanced creative feature.

## Host evidence and native resources

See the adjacent machine-readable `grainstorm-performance-p44-results.json` for
final fresh suite outputs, full comparison/signature/distribution records,
source hashes, exact inventory, screenshots, resource data and raw-evidence SHA.
The final gate table is recorded after completion; no historical lost-session
counts are reused as fresh results.

Fresh host gates passed:

| Gate | Result |
|---|---|
| Actual admission/gesture/lifecycle/eligibility | 5,850,272 checks plus exact replay |
| LOCAL/MIDI/SEQ/shared ownership | 20,645 checks plus replay; generated variation cannot rewrite LIVE pitch; scoped STOP preserves surviving owners |
| Strict math and stream | 18,777,216 exhaustive/soak iterations/check groups; two-million-draw stream; all depths/pitches/selection bytes/offsets |
| Config/status and command concurrency | 100,000 STOP-toggle cycles +100,000 concurrent edits; ASan/UBSan and TSan |
| Compiled-out production code/data | Three exact native compiler-assembly comparisons, including CONDUCTOR/MOTION+T2+T3; no date masking |
| Compiled-out native host-HAL UI | Complete ELF byte identity, recorded separately from target evidence |
| Frozen audio/state | 96 exact parent PCM/state pairs |
| CHAOS0 with active MOTION | 540 exact P4.2 PCM/probability RNG/event RNG/MOTION/grain/decoder/allocator/ledger/ownership/gesture/counterpoint pairs; replay |
| Audio and variation bookkeeping | 720 histories at0/32/64/127, 3 relationships ×3 gestures ×5 samples ×4 personalities; replay and separate candidate/admitted counters |
| CPU2 | 576 histories +replay; four modes/fault cases, three splits, three relationships, four CHAOS amounts |
| Actual UI/rendering | 14,615,480 checks; K3 clamps, K4 inactive, pending/applied, navigation, 1000 stable/phase-only frames with zero body redraws |
| T1/T2/T3 / lifecycle | T1 18,412,832; T2 math16,258,904; strict HAL/IRQ/snapshot/capture; lifecycle738,596 |
| Envelope / STUTTER gate | 306→0 silent Hann cases /7,232; all128 windows; gate42,069,041 checks |
| Filter matrix / transitions / response | 496,437 /3,553,312 /612 checks; strict, passed |
| Register validator and asset profile | Actual validator PASS; all seven generated headers match parent |

No new production regression was found. The initial target-mute test expectation
was corrected to the specified preflight boundary: target mute is an allocator
refusal after one private draw, not a bypass or a retry. The final gate retains
explicit no-note/no-history assertions. No production behavior was changed to
satisfy that mistaken assumption.

One additional attempt to assemble the full hardware production translation unit
with x86 GAS was unavailable: the **parent** contains existing pi32v2 `csync`,
`ssync` and register instructions. This is not a new candidate failure and no HAL
opcode was removed or rewritten. Exact production compiler assembly/data and
matched host-HAL ELF identity are reported at their actual respective scopes;
actual FM1 object/image identity still requires the target toolchain.

Statistics: the independent two-million-draw stream selected991,893 variations
(49.59465%), with offsets247,959 /247,822 /249,042 /247,070; exact selection model
is127/256. In the actual FOLLOW depth127 fixture,15 candidates produced8 selected,
permitted and admitted variations, with offsets1/3/1/3. Full records include
preflight refusals and CONTRAST-suppressed selections, rather than treating
selection as admission. The finite fixtures reuse controlled RNG seeds across
samples/types and are not independent statistical trials.

Against matching depth0 phrases, nonzero-depth FOLLOW and ANSWER PCM differs in
all60 cases per depth. CONTRAST differs in40/60 at32 and60/60 at64/127; the other
short depth32 CONTRAST phrases contain no varied successful anchor and therefore
remain unchanged as required by the preserved relationship contract. A finite
phrase is not guaranteed to vary. No old golden is rebaselined.

Matched native GCC `-Os` full-UI harness sections:
text286654→286846 (+192); rodata178520→178488 (−32);
data.rel.ro26968→27000 (+32); data520→520; BSS808288→808288.
These include host display/test objects and are not FM1 allocations. Explicit
new stream is4 bytes despite unchanged aggregate native BSS (alignment absorbs
it). One added config byte fills the last native padding byte in each of six
stored copies: config28, GA176, packet36, status68, mailbox124, foreground120,
graph cache64 all remain unchanged. Target ABI/layout still requires measurement.
Offset table is4 logical readonly bytes; linked section deltas include removed
text/layout constants and alignment and must not be added again to those totals.

Native stack reports: old gcp_admit48 + ga_admit256 appear as a combined
272-byte gcp_admit frame in the candidate; g2_draw288→304, g2_edit8 unchanged,
ga_block64, ga_live80, events_block272 unchanged. The inherited hostsim header
strips `__attribute__`, so native inlining/combining is not evidence that JieLi
will outline identically or that the target noinline marker was ignored.
These are individual compiler frames, not physical stack high-water marks.
The target must verify a single admission implementation and its call/stack cost.

No new per-block work when there is no candidate, apart from existing config/
lifecycle handling. An accepted candidate adds a depth branch; at positive depth,
at most one xorshift (3 unsigned shifts +3 XORs), byte extraction/comparison,
permission check, two-bit selector extraction, one readonly offset lookup,
signed addition and two bounds tests. No division, float, per-sample processing,
loop, allocation, sample read, new lock or CPU2 communication is added. Each
existing lifecycle reset adds one constant seed store. A conservative bound is
seven such stores per control block (one command, project fence, route cleanup,
panic, overflow, one candidate failure, post-join invalidation; several are
mutually exclusive). This is per mix_block, not a complete interrupt bound. No
new scan is introduced by a reset. Successful
actual-pitch publication is a stack-local output store. Existing bounded
allocator/preflight scans remain unchanged; this is not a new unbounded path.

Native five-trial process CPU kernel measurements record 4M proposals per trial;
median1.655ns at zero depth and10.248ns at127 (increment8.593ns), checksums and
private states included raw. This isolates gc_candidate, not complete rendering,
IRQ latency or target cycles. FM1 link, physical stack and full IRQ timing remain
unqualified by this host task.

## Host reproduction

In distinct clean parent and candidate worktrees, initialize the pinned engine
and normal compact generated assets (existing BUILDING.md Python dependencies):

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

Run from the candidate with new nonexistent output folders outside its tree:

```sh
python tests/run_grainstorm_chaos.py --out /tmp/p44-control
python tests/run_grainstorm_chaos_ui.py --out /tmp/p44-ui
python tests/run_grainstorm_chaos_cpu2.py --out /tmp/p44-cpu2
python tests/run_grainstorm_chaos_audio.py --parent-tree /path/to/clean-P4.2 --out /tmp/p44-neutral
python tests/run_grainstorm_chaos_variation.py --out /tmp/p44-variation
python tests/run_grainstorm_chaos_compat.py --parent-tree /path/to/clean-P4.2 --out /tmp/p44-compat
python tests/run_grainstorm_chaos_resources.py --parent-tree /path/to/clean-P4.2 --out /tmp/p44-resources
PYTHONDONTWRITEBYTECODE=1 python tests/run_grainstorm_hold_regressions.py --out /tmp/p44-regressions
cc -Os -Wall -Wextra -Werror -fstack-usage tests/grainstorm_chaos_cost_test.c -o /tmp/p44-cost
/tmp/p44-cost
```

Actual allocation/render tests retain existing whole-DSP signed-overflow/shift
sanitizer exclusions. New integer/RNG/probability/boundary tests and mailbox/
snapshot tests are strict ASan/UBSan; concurrent publication also uses TSan.
Historical golden files and inherited exclusions are not rewritten. Parent vs
candidate tests use exactly the same qualified S1 samples and injected inputs.

## FM1 target follow-up

User-supplied P4.2 baseline: app505272/581564, margin76292;
RAM52456/73728, pool333096/368640; RAM916instructions/no calls,
C1 119/job-only; register/sample validation PASS. Enabled app SHA256:
`39aa7f84018fa08eba0dd86d80396a7586f1f3694ec01c7c9349abd5a47194bd`.
MOTION compiled out exactly matches P4.0a target. P4.3 physical MOTION acceptance
has **not** been reported; no such qualification is claimed here.

No local FM1 build is claimed for CHAOS. In two separate clean worktrees at the
published candidate, use the actual pinned JieLi/SDK environment:

```sh
set -o pipefail
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
FELUCCA_SIZE=1 FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1 \
FELUCCA_GRAINSTORM_RELEASE=1 FELUCCA_GRAINSTORM_COUNTERPOINT=1 \
FELUCCA_GRAINSTORM_CONDUCTOR=1 FELUCCA_GRAINSTORM_MOTION=1 \
FELUCCA_GRAINSTORM_CHAOS=1 FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 \
./build_coffee_grains.sh 2>&1 | tee p44-chaos-enabled-ota0.log
sha256sum build/felucca.bin build/felucca.fwsc
```

Repeat in the other clean worktree with CHAOS=0 and
`p44-chaos-disabled-ota0.log`. The wrapper keeps OTA0, CPU2, factory22k, artwork
and the other compact flags. Preserve full logs, ELF/section/symbol/disassembly,
POOL and package-integrity results. Verify one shared admission kernel, actual
RAM/CPU2 code-placement and register-access validators. Keep all six inherited
warnings; no warning cleanup or validator bypass is authorized.

Disabled target identity must be checked against the exact P4.2 profile with
matching toolchain/assets/date. A different compilation date requires independent
identification of that build's actual date field and agreement everywhere else;
the old P3/INIT-AUDIT single-byte exception is not a candidate mask. No arbitrary
binary difference may be ignored and no reproducible-build infrastructure changes
are included. Enabled native results do not establish target size or timing.

Physical follow-up must audition all gestures/relationships, pitch boundaries,
CONTRAST first-anchor constraint, macro edits and STOP/drain; verify navigation,
shared LIVE/SEQ owners, panic/project restoration and existing T2/T3 measurements.
Full IRQ bound remains invalid without calibrated omitted-overhead proof.
No installation, flash, merge or public release is done here.

## Preservation

21 prior worktree HEAD/status/index records and312 artifact hashes are
reverified unchanged.
The original24-file manifest remains unavailable; no verification claim is made
for it. Existing firmware artifacts remain unchanged. Only the isolated P4.4
branch is published; prior qualified branches are not moved.

Raw qualification archive: `/workspace/artifacts/grainstorm-performance-p44-chaos/host-evidence.tar.gz` (4,483,852 bytes).
SHA256: `3f77cab6721c19b4ad4ba480b15ade70ac262350b4455269857fe70e3bc00e88`.
The committed JSON retains all comparison/signature/distribution records and
exact source hashes; no FM1 executable or package is represented as built here.
