# GRAINSTORM P5.3 — bounded conducting SEQUENCE

## Checkpoint and scope

Parent `13da3e5e3be454c25f1981eb1ded90386bcefe64`, branch
`feat/grainstorm-performance-p53-sequence`, engine
`c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
`FELUCCA_GRAINSTORM_SEQUENCE` defaults **0** and requires MORPH and its existing
complete dependency chain. This is a runtime conducting score, not a note
sequencer. No changes to note sequencing, DSP, synthesis RNG, admission,
polyphony, engine dependency, modulation, storage, external protocols or assets.
No automatic STORM PLAY, HOLD, transport or score START.

## State and validation

`grainstorm_sequence_format.h`: eight four-byte `gy_step_t` values
(action, reference A, reference B, duration index). EMPTY, WAIT, RECALL A–D,
MORPH between distinct memories, and the six existing GESTUREs are supported.
All durations are 1/2/4/8/16/32 seconds; EMPTY is skipped. ONCE/LOOP is editable.
Draft editing permits missing memories and equal MORPH endpoints; START refuses
them without changing the base or cancelling an existing manual MORPH.

`grainstorm_sequence.h`: C0 alone owns `gy` (204 native bytes): editable score32,
immutable execution score32, four referenced configurations128, countdown2 and
seven flag/index bytes plus alignment. Each required memory is copied once, not
once per referring step. Unreferenced slots need not be copied. START first checks
the entire score, PLAYING/OWNED domain, all memory validity bits and every required
configuration. Only after all validation succeeds does it copy snapshots, cancel
manual MORPH at its current base and arm the first action. A second START is BUSY.
Subsequent memory capture/clear/overwrite, draft edits and mode edits affect only
the next START. No dynamic allocation or additional request pool.

The existing immutable foreground packet gains no bytes: its existing argument
word packs one step, and opcodes7–10 append EDIT, MODE, START and STOP. Existing
opcodes, result codes and parameter/page IDs remain stable. Only new UI page IDs
are appended. No serialized contract is changed.

## Serialized ordering and timebase

Existing successful CPU2 join/barrier precedes C0 commands and event processing.
Within `ga_block`, `gx_block(full)` precedes `gy_block(full)`, which precedes
`ge_control` and the existing gesture tick. Score entry at k=0 executes once.
The next N full control blocks elapse before the next action. Partial blocks do
not advance either the score or MORPH. At 44100 Hz / CTL32, N is
1379/2757/5513/11025/22050/44100. These are control-block-quantized spans, not wall
clock timers. The existing MORPH endpoint is reached before the next step can
mutate the base. A mismatch stops the score and exposes a local FAULT; no catch-up
or recursive dispatch is attempted. At most one new action executes per full block.

`gb_apply` reuses MEMORY's configure/cancel path. `gx_begin` reuses MORPH validation,
13-lane interpolation and midpoint policy; manual starts retain their existing
fresh-frame delay, whereas score entry starts at k0 after that frame's MORPH tick.
`ge_c0_start` reuses gesture setup and effective SPACE edge handling. One explicitly
owned byte preserves the same k0 behavior as a manual gesture. A pending manual
GESTURE at the same boundary runs afterward and wins through the original
replacement rule. No second gesture/MORPH implementation or mailbox-from-C0.

WAIT and RECALL hold for N blocks. GESTURE's score duration controls the next step,
not its existing internal attack/hold/return; it may continue beyond that step.
ONCE leaves the final base and any overlay intact. LOOP seeks the first nonempty
latched step without restarting GRAINSTORM or the musical sequencer.

## Manual performance, STOP and lifecycle

- Successful manual base deltas stop the score and apply to the authoritative
  current base using P5.2 reconciliation. Saved instrument knobs are unaffected.
- Successful manual MEMORY recall stops it; invalid/empty recall does not.
- Manual MORPH START while a score runs is BUSY. Manual MORPH CANCEL stops it.
- Manual gestures and cancellation remain available; subsequent score gestures
  use existing replacement semantics. CAPTURE records the current interpolated
  base, never temporary effective gesture values.
- Score STOP freezes the current base and cancels its MORPH. **All conducting
  overlays are retained**, including score-triggered ones. No gesture attribution
  state is added. Inactive score STOP cannot cancel a later unrelated manual MORPH.
- Score STOP does not stop GRAINSTORM/HOLD or release musical notes. Global STORM
  STOP instead uses existing scoped cancellation/drain and stops automatic score
  writing. Ordinary note transport is independent; it is not the score clock,
  pause/resume mechanism or automatic START source.
- Panic, overflow, project restoration and invalid domain use the existing fences;
  no automatic restart. Ordinary global STOP retains editable score/mode. Project
  restoration clears all score state, including draft, execution and memory cache.
  Existing engine/mode activation restrictions remain enforced.

The accepted-note pitch, velocity, ownership and timed release stay untouched.
PRESS > RELEASE > HOLD, rate/capacity limits, depth-one links and independent
LIVE/SEQ cancellation retain existing semantics.

## Mailbox, stale commands and foreground reconciliation

One existing packet remains outstanding at a time; no retries, silent overwrite
or unbounded queue. START/edit/mode require a coherent view no older than1000 ms.
Their packet is sealed to that view's lifecycle generation; the publisher rejects
an already obsolete generation and C0 rejects a packet invalidated after
publication. Thus pre-project score commands cannot resurrect old drafts.
STOP does not require a fresh view, but still reports BUSY/backpressure or exhausted
nonwrapping counters. Global STORM STOP retains its independent priority fence.

The existing base-writer context now includes any running score, even WAIT or
RECALL. Current-base delta edits, queued explicit PLAY and STOP reconciliation
therefore cannot restore an old snapshot merely because MORPH is currently idle.
Metadata-only cold score acknowledgements do not replace foreground initial
configuration defaults with the unconfigured zero-duration C0 base. This exception
is restricted to new score transactions. Old MEMORY/MORPH behavior remains intact.

Coherent status adds editable score32 plus two words (40 bytes): active/cursor,
editable mode, latched loop and fault, and the latched active step. Existing status
cadence remains unchanged; no timers, progress or control-rate telemetry. Renderer
and publisher never read mutable C0 score data directly.

## UI and screenshots

SEQUENCE and STEP EDIT are appended to the existing ARP-family navigation.

| Page | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| SEQUENCE | Select step1–8 | Left STOP / right START | Left ONCE / right LOOP for next START | Right opens STEP EDIT |
| STEP EDIT | Action type | Memory / FROM / gesture | MORPH TO | Duration |

Selection and page navigation do not execute actions. STEP EDIT states that edits
apply to the next START. Eight cells show draft actions; selection is bordered,
active step underlined. RUN text reports latched step/mode/action independently
of editable cells and the next-mode knob. Pending, acknowledged, BUSY, stale,
invalid and score-fault indications are confirmed/status-driven. Normal global
STOP, fault and stale priorities remain available. No redraw solely because the
base interpolates or snapshot serial/age changes; actual displayed state changes
still redraw through the existing DMA/canvas lifecycle.

Actual host firmware canvas captures (240×240, not UI mockups or physical LCD evidence):

![Draft score](grainstorm-p53-screens/sequence-edited.png)
![Latched execution versus edited next score](grainstorm-p53-screens/sequence-latched-versus-edit.png)
![MORPH editing](grainstorm-p53-screens/step-morph.png)
![Gesture editing](grainstorm-p53-screens/step-gesture.png)

The screenshot directory also includes cold/WAIT, pending, stale, refused manual
MORPH, retained-overlay STOP, RECALL, GESTURE, LOOP and project-cleared states.
RGB565 and PNG hashes are recorded in the results. Repeated rendered replay is
byte-identical. Physical readability, encoders and LCD remain to be tested on FM1.

## Qualification results

Fresh host results and raw evidence are indexed in
`grainstorm-performance-p53-results.json`.

| Gate | Result |
|---|---|
| Runtime actions, refs, six durations, ONCE/LOOP/partial, immutable caches, fences,10000 cycles | 4,112,434 checks PASS, exact replay |
| Actual UI commands, draft/run distinctions,100 cached evolving snapshots, navigation/project | 2,930,933 checks PASS, identical screenshots/replay |
| Existing positive MORPH UI with SEQUENCE present | 11,732,455 checks PASS |
| Frozen exact-parent PCM/state | 96/96 pairs identical |
| Enabled-unused PCM/state vs P5.2 | 540/540 histories identical |
| Positive legacy MORPH vs P5.2 | 540 short +9 full-length histories identical |
| New complete scores, all5 factory IDs/four personalities/all6 gestures | 540 short +9 long looping histories, deterministic replay PASS |
| CPU2 actual joined/fault/fallback | 864 histories +144 long midpoint/endpoint histories, replay PASS |
| LIVE+SEQ+STORM sharing and scoped STOP | 11,351 checks PASS |
| Existing MORPH / MEMORY / gestures / effective-zero lifecycle | 21,094,989 /194,780,380 /52,758,073 /20,216,520 checks PASS |
| Concurrent SPSC publication | 100000 actions under strict ASan/UBSan and TSan PASS |
| Disabled production identity | Three complete native production asm/data profiles identical; matched UI ELF identical |
| T1/T2/T3, lifecycle, filter matrix/transition/response, envelope, STUTTER gate, provenance/browser, persistence/NOR, MMIO | PASS (individual outputs indexed) |
| Seven generated headers | Exactly P5.2, including factory sample header |
| Build gates | Default0/enabled1 accepted; invalid2/missing MORPH refused |

Whole legacy DSP harnesses retain the documented signed-overflow/shift sanitizer
exclusions; all other ASan/UBSan findings are fatal. The standalone new mailbox
helper runs **without** these exclusions, including TSan. Historical golden input
files are not rewritten; the frozen suite compares actual exact-parent assets,
not pre-replacement factory hashes. No new regression or unrelated repair.
A development midpoint test-generator assertion expected a manual edit that the
long-case generator deliberately disables; it was corrected in the test only and
the full long matrix passed. Compile-only unused-helper warnings in the new strict
mailbox test were resolved by exercising the helpers, not suppressing Werror.

## Native resource and bounded-work evidence

Matched GCC -Os actual UI harness, not JieLi:

| Section | P5.2 | P5.3 | Delta bytes |
|---|---:|---:|---:|
| .text |295982|299934|+3952|
| .rodata |179416|179608|+192|
| .data.rel.ro |27288|27416|+128|
| .data |520|520|0|
| .bss |808928|809280|+352|

Explicit state: gy204, new gesture flag1, mailbox172→212, foreground180→220,
graph cache92→136, existing gx184 unchanged. These account for329 additional
named bytes; aggregate BSS delta352 includes layout/alignment. Native ABI is not
target ABI. No framebuffer, artwork, persistent allocation or engine-pool change.

GCC `.su` frames: gy_shape8, gy_stop8, gy_enter32, gx_begin80, gy_ui_send8 bytes.
Inlined `ga_block` frame80 unchanged; foreground `ev_knob` frame880 unchanged.
These are individual compiler frames, **not** dynamic call-chain stack high-water
or FM1 stack evidence. Full `.su`, symbol and section listings are archived.

Maximum new work is statically bounded:
- Inactive score: one active test and return; no new per-sample work.
- Active ordinary frame: existing domain check over4 tracks, tick test, countdown.
- Step boundary: scan at most8 candidates, enter at most1 action.
- START: validate8 steps, validate at most4 distinct memory configurations, copy32
  score bytes and at most128 memory bytes. Validation precedes all base mutation.
- MORPH entry: existing two-endpoint validation/configure,64-byte endpoint cache
  and13 lane setups; at most one duration quotient setup, no per-frame division.
- RECALL: one existing configure/cancel. GESTURE: existing setup of at most4 lanes
  plus effective-SPACE edge handling, one k0 flag. No loops over note capacities.
- A START and its first action may occur in the same full frame; existing manual
  gesture work can follow. No claim that these bounded operations meet FM1 timing.
- Status publication adds8 step copies and2 words at the existing request cadence.

No new RNG, sample reads, decoder passes, CPU2 jobs, synchronization or note
admission. Native audio histories are deterministic functional evidence, not
hardware deadline evidence. No new target cycles, link size or stack measurement
is available.

## Target status and sequential OTA0 reproduction

User-supplied P5.2 OTA0: app514444/581564, margin67120; RAM52984/73728;
pool333096/368640; RAM916/no calls; C1 119/job-only; HAL PASS. Enabled SHA256
`be680f15f1a59b8ae0e34f9a78a46e910183fca8e9504f11199c3662f86185cc`.
Seven inherited warnings are retained, including the original `gcp_clear` and
`g2_packet_t p={0}` initializers. Host generated headers all match P5.2, sample
header `9643f0d8d1ed7c5d0b07dafa1013634ec172120393804858561b201bc0c755c4`;
actual target factory comparison remains pending. Physical acceptance of
P4.2/P4.4/P4.6/P5/P5.1/P5.2 and this slice is not established by these tests.

Use ONE existing clean Codespaces build checkout with the installed pinned
JieLi SDK/toolchain. Do not copy toolchains or create duplicate source worktrees.
Substitute its actual path for the first cd:

```bash
cd /workspaces/coffee-grains-preview
set -euo pipefail
test -z "$(git status --porcelain)"
git fetch origin feat/grainstorm-performance-p53-sequence
git switch --detach origin/feat/grainstorm-performance-p53-sequence
test "$(git rev-parse HEAD^)" = 13da3e5e3be454c25f1981eb1ded90386bcefe64
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
export FELUCCA_SIZE=1 FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1
export FELUCCA_GRAINSTORM_RELEASE=1 FELUCCA_GRAINSTORM_COUNTERPOINT=1
export FELUCCA_GRAINSTORM_CONDUCTOR=1 FELUCCA_GRAINSTORM_MOTION=1
export FELUCCA_GRAINSTORM_CHAOS=1 FELUCCA_GRAINSTORM_SPACE=1
export FELUCCA_GRAINSTORM_CONDUCTING=1 FELUCCA_GRAINSTORM_MEMORY=1
export FELUCCA_GRAINSTORM_MORPH=1 FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1
results=$(mktemp -d ../p53-target-results.XXXXXX)
git rev-parse HEAD > "$results/SOURCE-COMMIT"
for sequence in 0 1; do
  export FELUCCA_GRAINSTORM_SEQUENCE="$sequence"
  out="$results/sequence-$sequence"
  mkdir -p "$out"
  ./build_coffee_grains.sh 2>&1 | tee "$out/build.log"
  cp build/felucca.bin build/felucca.fwsc build/felucca.elf "$out/"
  sha256sum "$out"/felucca.{bin,fwsc,elf} > "$out/SHA256SUMS"
done
```

The existing wrapper preserves compact OTA0, CPU2, factory22k, boot/home artwork
and the other compact flags. Sequential builds regenerate/recompile in place;
each output is copied before the next. Collect target section/symbol/disassembly,
warning, RAM/POOL, package identity and validators. Require disabled identity
against P5.2 built with the same toolchain/assets/date; separately prove any
specific embedded-date difference and require equality everywhere else. Do not
ignore arbitrary binary differences. No target fit, OTA1, full IRQ or stack
qualification is claimed. No firmware installation or flash is performed here.

## Reproduction and preservation

Generate compact assets per BUILDING.md first (`FELUCCA_SLICE=0`,
`FELUCCA_FACTORY_22K=1`). All output directories below must be fresh and outside
the source tree. Use a clean exact P5.2 tree for comparisons.

```bash
python tests/run_grainstorm_sequence.py --out /tmp/p53-control-new
python tests/run_grainstorm_sequence_ui.py --out /tmp/p53-ui-new
python tests/run_grainstorm_sequence_cpu2.py --out /tmp/p53-cpu2-new
python tests/run_grainstorm_sequence_cpu2.py --midpoint --out /tmp/p53-midpoint-new
python tests/run_grainstorm_sequence_performance.py --out /tmp/p53-performance-new
python tests/run_grainstorm_sequence_audio.py --parent-tree /path/to/clean-P5.2 --out /tmp/p53-unused-new
python tests/run_grainstorm_sequence_morph_compat.py --parent-tree /path/to/clean-P5.2 --out /tmp/p53-positive-morph-new
python tests/run_grainstorm_sequence_compat.py --parent-tree /path/to/clean-P5.2 --out /tmp/p53-compat-new
python tests/run_grainstorm_sequence_resources.py --parent-tree /path/to/clean-P5.2 --out /tmp/p53-resources-new
PYTHONDONTWRITEBYTECODE=1 python tests/run_grainstorm_hold_regressions.py --out /tmp/p53-existing-new
```

Raw logs, commands, generated test wrappers, assembly, stack listings and RGB565
are in the external host-evidence archive identified by the JSON. Tests/runners
are committed alongside the implementation. All25 prior accessible worktrees
retain HEAD/status/index fingerprints and all16 prior evidence archives retain
SHA256. The original historical24 protected-file manifest remains unavailable;
this report does **not** claim it was verified. Prior checkpoints and artifacts
are preserved; no merge, firmware release or hardware operation.

## Changed-file inventory

| Files | Purpose |
|---|---|
| `firmware/src/grainstorm_sequence_format.h`, `grainstorm_sequence.h` | Fixed score format, validation, immutable cache and bounded C0 runtime |
| `grainstorm_morph.h`, `grainstorm_memory.h`, `grainstorm_conduct.h` | Shared validated entry points, overrides and fences |
| `grainstorm_alpha.h`, `ownership_shadow.h` | Full-block ordering, default-off declarations/dependency |
| `grainstorm_mailbox.h`, `grainstorm_control.h` | Appended internal commands, generation sealing, coherent status and current-base reconciliation |
| `params.c`, `ui_grainstorm.c`, `ui_grainstorm_draw.c` | Appended pages, encoder operations, actual-state rendering/cache |
| `tools/build.py` | Boolean/dependency preflight only |
| `tests/grainstorm_sequence_{test,ui_test,owners_test,mailbox_test,performance_test}.c` | Focused deterministic actual-path and strict concurrent tests |
| `tests/run_grainstorm_sequence*.py` | Reproducible runtime/UI/audio/CPU2/parent-identity/resource qualification |
| This document, `grainstorm-performance-p53-results.json`, `grainstorm-p53-screens/*.png` | Report, machine evidence and actual canvas captures |

No production files outside this inventory are changed. Old golden files and
sample assets remain unchanged. The production submodule pin is unchanged.

Supplemental strict storage/editor reproduction (no DSP sanitizer exclusions):

```bash
out=$(mktemp -d /tmp/p53-storage-editor.XXXXXX)
for test in storage grc_persistence grc_editor; do
  cc -O1 -g -w -Ibuild/gen -Ifirmware/src -Itests \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    "tests/${test}_test.c" -lm -o "$out/$test"
  "$out/$test" > "$out/$test.log" 2>&1
done
```

Fresh standalone NOR passed; versioned persistence passed109035 checks and
scalar/bulk editor compatibility passed2663 checks under strict ASan/UBSan.
The consolidated runtime reproduction runner was also executed in full after
assembly of the recipes: runtime/owners/MORPH/MEMORY/gestures/zero replay and both
strict mailbox sanitizers all passed.
