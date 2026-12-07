# GRAINSTORM P4.2 — MOTION

Parent: `212c503b62a8e794093b2b46c78b2faed703b6eb` (P4.0a).
Branch: `feat/grainstorm-performance-p42-motion`.
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.

## Musical contract

MOTION is a runtime-only global depth, 0–127, default 0. It evolves the probability
of existing PRESS, RELEASE and HOLD responses; it never creates opportunities,
changes patches or starts notes independently. ENERGY is the unchanged separate
probability test. Raw LINK, participation, mute and existing eligibility checks
remain authoritative. Target FOCUS first determines the LINK ceiling. The new
source-dependent modulation only attenuates that ceiling. Zero FOCUS stays zero;
zero raw LINK stays disabled. FOLLOW, ANSWER and CONTRAST pitch/history semantics
are unchanged; a suppressed response does not advance CONTRAST history.

`grainstorm_motion.h` owns one serialized CPU0 sample-frame phase. At FS=44100,
period P=352800 frames (8 seconds), half H=176400, quarter Q=88200. The integer
triangle uses nearest rounding, making both zero and 127 reachable on the actual
32-frame control grid:

```
p = phase + source * Q; if (p >= P) p -= P;
height = p <= H ? p : P-p;
wave = floor((height * 127 + H/2) / H);
ceiling = floor(raw_LINK * target_FOCUS / 127);
effective_LINK = floor(ceiling * (16129 - MOTION * (127-wave)) / 16129);
```

Depth zero returns the ceiling directly, without triangle or division work.
At depth 127 the threshold spans zero to the ceiling. At every fixed phase,
increasing depth cannot boost probability. Thresholds, not observed admission
counts, are monotonic: private RNG, eligibility, priority, rate and capacity still
control musical admissions. The small endpoint plateaus are explicit rounding,
not extra events. The wave is continuous across wrap to within one 0–127 unit.

PRESS > RELEASE > HOLD remains unchanged, including eligible zero-threshold
probability misses consuming their established private draw/priority opportunity.
No RNG call was added. Nonneutral motion can intentionally change admission and
therefore subsequent event histories; it does not promise counterfactual RNG or
PCM equality with an unmodulated session. At neutral depth the exact-parent
histories are compared directly.

The shared four-request limit, one admission attempt per block, sample-frame and
84-ms throttles, one shared admission implementation, no forced stealing,
depth-one propagation and required timed releases remain unchanged.

## Phase and lifecycle

`ga_block()` advances phase **before** the current block's gesture events, after
the existing ownership/joined CPU0 boundary, only when n==CTL, PLAYING/OWNED,
`ow_configuration(1)` is valid and MOTION is nonzero. A fresh activation therefore
uses phase 32 for the first valid block, not phase zero. At 44100/CTL32 exactly
11025 valid blocks complete one cycle. Invalid/short blocks do not accumulate
catch-up time. `gm_step` performs one add and at most one subtract.

| Event | Policy |
|---|---|
| Explicit PLAY | Reset phase to zero; then first valid nonneutral block advances 32 |
| STOP / panic / input overflow | Reset; existing cancellation/drain remains authoritative |
| Project restoration fence | Reset at existing serialized RELEASE fence consumer; existing stale-input handling unchanged |
| Ownership/domain invalidation, engine/unsupported mode change | Reset using the existing `ga_after` validity decision |
| MIDI routing change | Reset beside existing counterpoint invalidation |
| MOTION becomes zero | Freeze phase; return exact existing FOCUS threshold |
| MOTION becomes nonzero | Resume frozen phase; no catch-up |
| ENERGY/FOCUS zero, mask/link zero, source/target mute | Suspend applicable responses; phase continues while the domain is valid |
| HOLD/RELEASE toggle; ordinary config/page edit | Retain phase, HOLD seeds and counterpoint history |
| Scoped CC120/123 | Existing scoped cleanup; no unrelated global phase reset |

Configuration depth is retained across STOP/project fences like existing runtime
ENERGY/FOCUS settings; it is not saved to projects/presets. Boot defaults zero.
No synthesis/LFO phase, cached ENV, sample state or RNG state is borrowed. No
phase is sent through the mailbox or exposed to the renderer.

## Integration and controls

- `ownership_shadow.h`: default-zero gate, dependency validation, `GM_LINK`.
- `grainstorm_alpha.h`: bounded config validation/default, phase step/reset,
  PRESS threshold. `grainstorm_hold.h` and `grainstorm_release.h`: same shared
  source-indexed threshold at existing opportunity checks.
- `seq.c`, `midi_control.c`, RELEASE project fence: C0 lifecycle resets only.
- `grainstorm_mailbox.h`: runtime config default zero, unchanged acknowledged
  complete-config publication and STOP precedence.
- `params.c`: append a runtime CONDUCTOR graph/page, no musical parameter IDs.
- `ui_grainstorm.c`: K1 ENERGY, K2 MOTION, K3/K4 inactive; config comparison includes
  depth for confirmed/pending status.
- `ui_grainstorm_draw.c`: existing canvas/fonts/cache, no animation, new assets or
  framebuffer. Existing FOCUS/RELATION/LINK/STORM/INFO controls remain accessible.
- `tools/build.py`: boolean opt-in, requires CONDUCTOR and all dependencies.

Values are desired UI values with existing EDIT PENDING / CONFIG APPLIED status;
PLAY requested is never represented as confirmed PLAYING. Rendering reads only
existing coherent configuration/status. Navigation does not restart runtime.
The screenshots in `grainstorm-p42-screens/` are actual 240×240 firmware canvas
RGB565 output converted to PNG, without redrawing or post-layout edits. They are
host rendering evidence, not physical LCD qualification.

## Qualification and resources

The adjacent machine-readable `grainstorm-performance-p42-results.json` records
fresh suite outputs, exact source hashes, comparisons, native sections/stack
frames, screens and raw-evidence identity. It is the authoritative count inventory.
Fresh final gates all passed:

| Gate | Fresh result |
|---|---|
| Actual gesture/lifecycle/eligibility runtime | 25,106,907 checks, replay identical |
| Strict control prefix | 111,898 checks |
| Exhaustive scale/reference/monotonicity, all phase/source samples, wrap/soak | 8,508,352 iterations/check groups; 5M-step soak |
| HOLD command + extended config/status concurrency | 100,000 OFF/ON epochs and 100,000 concurrent actions per helper; ASan/UBSan and TSan |
| Neutral active gestures | 540 exact P4.0a PCM/RNG/grain/decoder/allocator/ledger/gesture/counterpoint comparisons; replay identical |
| Frozen GRC/personality/four-track histories | 96 exact parent PCM/state pairs |
| Compiled-out production TU | Exact native assembly/data identity in ordinary, CONDUCTOR, CONDUCTOR+T2+T3 profiles; no date masking |
| Active motion audio | 360 histories, each two complete cycles (16 s), plus exact replay; depths64/127, 3 relationships ×3 gestures ×5 samples ×4 personalities |
| CPU2 | 432 histories + replay; 4 voice modes ×4 fault cases ×3 splits ×3 relationships ×3 motion amounts |
| Actual firmware UI | 8,135,845 checks; pending/confirmed, bounds, inactive K3/K4, page editing; 1000 phase-only frames without redraw |
| T1/T2/T3 and ownership | T1 18,412,832; T2 math16,258,904; strict HAL/actual IRQ/snapshot/capture; lifecycle738,596 checks |
| Short envelope / STUTTER gate | 306→0 silent Hann cases /7,232; all128 windows; gate42,069,041 checks |
| Filter matrix / transitions / response | 496,437 /3,553,312 /612 checks; strict, passed |
| Matrix/editor/browser/CPU2 | 1,735,962 destination checks; 573 editor/preset checks; 30-label parity; 140 audio records; dualcore0/29 scenes differ |
| HAL register access | Actual repository validator PASS |
| Generated assets | All seven headers exact parent hashes under compact SLICE0/factory22k profile |

No new production regression or inherited failure was found in the selected fresh
gates. Historical pre-S1/earlier-audio golden and whole-DSP sanitizer limitations
were not repaired or rebaselined. Early development test setup errors were fixed
in tests (strict formatting and explicit ENERGY setup); final fresh gates are
recorded separately. An asset preflight initially omitted SLICE0 and correctly
failed its exact-header assertion; the corrected compact command reproduced all
seven parent headers without source changes.

For one representative FOLLOW/PRESS depth127 fixture over16seconds, source-local
phase-bin admissions/opportunities were `4/22,9/22,12/21,19/22,18/21,12/22,6/21,1/22`.
At depth64 the same history produced
`14/22,16/22,14/21,19/22,19/21,16/22,13/21,12/22`. The machine report includes all
360 per-fixture distributions and PCM/state signatures. Identical controlled
probability seeds across samples are intentional deterministic comparisons, not
independent statistical trials. No statistical linearity claim is made.

Native matched full-UI GCC `-Os` sections: text 285582→286654 (+1072), rodata
178392→178520 (+128), data 520→520, data.rel.ro 26968→26968, BSS
808288→808288. These executables include large host display/test state; totals
are not FM1 allocations. New explicitly named phase is **4 bytes** despite zero
aggregate BSS change: host alignment absorbs it. Configuration remains 28 bytes
(one new logical byte occupies prior padding in each of six stored config copies), GA 176, packet 36, status 68, mailbox 124,
foreground 120, graph cache 64. Target ABI/layout must still be measured. No new
heap or engine-pool allocation; no new CPU2 communication.

Native individual stack frames: ga_block 80→64, ga_live 96→80, gm_link new 8;
gp_end 32, gh_end_events 80, events_block 272 and g2_draw 288 unchanged. These
compiler-dependent frames are not whole-call-chain high-water marks or FM1 stack
qualification. No scan or growing loop was added to the callback.

Worst new phase work per valid block: bounded existing four-track domain check,
one addition, comparison and optional subtraction; no per-sample work. Per
nonzero/nonneutral eligible threshold: source-offset multiply/add, wrap compare/
subtract, triangle compare/subtract, multiply/add/constant divide, then depth
subtract/multiply/subtract and ceiling multiply/constant divide. At most four
unsigned multiplies, two constant divisions, two additions and four subtractions
per threshold (not counting existing FOCUS calculation), no loop/RNG/sample read.
Up to PRESS checks for existing accepted LIVE inputs plus the existing single
RELEASE or HOLD opportunity can evaluate a threshold; this does not change the
one-admission-attempt bound. Existing bounded input-queue processing remains
unchanged. No claim is made that only one probability evaluation occurs per block.

The isolated native kernel microbenchmark deliberately includes one phase step
plus one varying-ceiling threshold in both modes. Its depth-zero result is not
production idle overhead (production skips the phase step at zero). Process CPU
clock results and checksums are recorded raw (five trials: median1.718ns for the
zero-depth kernel and6.251ns for depth127; incremental4.533ns per kernel call); these are neither target cycle
counts nor complete callback measurements. FM1 link, physical stack, full IRQ
bound and listening checks remain outstanding.

## Reproduction

Use distinct clean source worktrees at the parent and published candidate, with
the pinned engine. Host dependencies are the existing BUILDING.md Python asset
dependencies, native C compiler/sanitizers, Node and Pillow for PNG conversion.
Generate the normal compact sample profile in each tree without target compilation:

```sh
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
FELUCCA_SLICE=0 FELUCCA_FACTORY_22K=1 PYTHONDONTWRITEBYTECODE=1 python - <<'PY'
import runpy
runpy.run_path('tools/build.py')['generate']()
PY
sha256sum build/gen/felucca_samples.h
# Expected: 9643f0d8d1ed7c5d0b07dafa1013634ec172120393804858561b201bc0c755c4
```

From the candidate, use new nonexistent output directories outside its source:

```sh
python tests/run_grainstorm_motion.py --out /tmp/p42-control
python tests/run_grainstorm_motion_ui.py --out /tmp/p42-ui
python tests/run_grainstorm_motion_cpu2.py --out /tmp/p42-cpu2
python tests/run_grainstorm_motion_audio.py --parent-tree /path/to/clean-parent --out /tmp/p42-neutral
python tests/run_grainstorm_motion_cycles.py --out /tmp/p42-cycles
python tests/run_grainstorm_motion_compat.py --parent-tree /path/to/clean-parent --out /tmp/p42-compat
python tests/run_grainstorm_motion_resources.py --parent-tree /path/to/clean-parent --out /tmp/p42-resources
PYTHONDONTWRITEBYTECODE=1 python tests/run_grainstorm_hold_regressions.py --out /tmp/p42-regressions
python tests/run_grain_mod_dest.py --out /tmp/p42-matrix
cc -Os -Wall -Wextra -Werror -fstack-usage tests/grainstorm_motion_cost_test.c -o /tmp/p42-cost
/tmp/p42-cost
```

Whole-DSP ASan/UBSan fixtures retain inherited signed-overflow/shift exclusions.
Pure math, control prefix, mailbox and snapshots are strict ASan/UBSan; mailbox
and snapshots additionally use TSan. Historical golden files are unchanged.
Exact-parent fixtures with identical S1 samples replace no historical expectations;
old pre-S1/audio-change golden mismatches remain inherited limitations. There is
no new blanket sanitizer exclusion or binary normalization.

## Actual FM1 OTA0 qualification still required

Supplied P4.0a enabled evidence: app503000/581564, RAM52408/73728,
pool333096/368640, app SHA256
`d93d14168c13c31092e8879f421972e69da33cea8d6ef659472592d60ab18297`;
RAM916 instructions/no calls, C1 119/job-only, register and sample checks PASS.
User reports physical FOCUS acceptance PASS. These are baseline evidence, not
new MOTION target measurements. No target build, installation or flash is done
by this host implementation.

In **two separate clean candidate worktrees** in the existing JieLi environment,
run (the wrapper preserves compact OTA0, CPU2, factory22k and artwork flags):

```sh
set -o pipefail
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
FELUCCA_SIZE=1 FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1 \
FELUCCA_GRAINSTORM_RELEASE=1 FELUCCA_GRAINSTORM_COUNTERPOINT=1 \
FELUCCA_GRAINSTORM_CONDUCTOR=1 FELUCCA_GRAINSTORM_MOTION=1 \
FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 \
./build_coffee_grains.sh 2>&1 | tee p42-motion-enabled-ota0.log
sha256sum build/felucca.bin build/felucca.fwsc
```

In the other candidate worktree repeat with MOTION=0 and the log name
`p42-motion-disabled-ota0.log`. Preserve source/engine/sample hashes, full compiler
logs, ELF, symbols, instructions, section/POOL reports and package checks. Verify
actual output filenames against the build's final packaging line. Keep all six
inherited target warnings, including `gcp_clear` missing-braces, for comparison.
The P3 `{0}` initializer is unchanged; no warning cleanup or reproducible-build
change is included.

Disabled target identity must be checked against the exact P4.0a profile with
matching toolchain/assets/date. For differing compilation dates independently
locate and explain the actual date bytes and require all other instructions,
symbols, sections and bytes to agree. The historical 0x780cc/0x36→0x37 exception
is **only** for the independently audited P3/INIT-AUDIT pair. It is not a mask or
permission to ignore any difference in a new build.

Physical follow-up: compare MOTION0 against P4.0a, audition depths64/127 over
multiple cycles for all gesture modes; verify mask/mute/FOCUS0, page navigation,
STOP/drain, panic and project restoration. Collect existing T2/T3 measurements;
full-IRQ bound remains invalid without calibrated omitted-overhead proof, and
physical stack/real-time qualification is not implied by functional acceptance.

## Preservation and scope

No DSP, engine pin, samples/user slots, polyphony/capacity, modulation matrix,
ENV, project/preset/editor formats, partitions or musical parameter IDs changed.
No CHAOS/SPACE placeholders, gestures, MEMORY/SEQUENCE/MORPH/DNA/GEL, extra
scheduler, new RNG, CPU2 messages or admission path. No merge/flash/release.
20 prior worktree HEAD/status/index records and 311 recorded artifact hashes
are reverified unchanged.
The original 24-file manifest remains unavailable; this task makes no claim to
have verified it.

Raw qualification archive: `/workspace/artifacts/grainstorm-performance-p42-motion/host-evidence.tar.gz`
(4,394,229 bytes). SHA256:
`0440142977fa56de60f6f603504a1f2984585a4cee74cd4f9429582539ec98d7`.
The committed JSON contains source identities, all active-cycle bins/signatures,
neutral comparison records, protection verification and native resource evidence.
