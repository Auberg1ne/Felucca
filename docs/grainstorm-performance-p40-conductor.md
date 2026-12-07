# GRAINSTORM P4.0 — CONDUCTOR / FOCUS

Parent: `64417cf10a58612e28429541d13cd71d9ff3142f` (P3.0).
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Branch: `feat/grainstorm-performance-p40-conductor`.

## Musical semantics

`FELUCCA_GRAINSTORM_CONDUCTOR` defaults OFF and requires ALPHA, HOLD, RELEASE and
COUNTERPOINT. It adds four runtime target-receptivity values, initially 127.
These are influence over **new generated STORM responses**, not gain, mute, an
exclusive operating mode or another synthesis engine.

```
effective_link = floor(raw_link * focus[destination] / 127)
```

The shared `gf_link()` helper is used at the three existing PRESS, RELEASE and
HOLD probability comparisons. Both operands are validated 0–127, the unsigned
product is at most 16,129 and the result is 0–127. FOCUS127 returns the original
LINK probability exactly; FOCUS0 makes success impossible. Intermediate values
are monotonic but quantized: sufficiently small raw LINK × FOCUS products round
to zero. This is not a continuous audio fader or a promise of an exact observed
admission percentage under changing capacity or musical histories.

FOCUS acts on the **destination**, including self-links. It never attenuates audio,
changes existing notes' pitch/due times, clears HOLD seeds or resets counterpoint
history. Ordinary LIVE and SEQ notes are not filtered by FOCUS. Existing generated
notes and downstream effects finish normally. Generated responses retain P3's
FOLLOW/ANSWER/CONTRAST transform and success-only history commits.

No new RNG draw or synthesis RNG algorithm is introduced. Neutral FOCUS preserves
all existing probability draws, admission behavior and DSP state. At nonneutral
settings the intentionally changed generated-event stream naturally changes the
voices/grains rendered; this does not add a separate synthesis-random operation.

## Priority and zero FOCUS

FOCUS is a **probability threshold**, not a new hard eligibility gate. Raw LINK,
participation mask, mute, ENERGY, timing and existing gesture checks keep their
original locations.

| Opportunity | FOCUS0 with otherwise eligible raw LINK > 0 |
|---|---|
| PRESS | Existing direct probability RNG advances; no admission; its existing direct priority suppresses lower gestures |
| RELEASE | Existing private RNG advances; the eligible release opportunity still blocks HOLD even though it misses |
| HOLD | Existing private RNG, round-robin cursor and opportunity timestamp advance; no admission and no search/retry for a second seed in that opportunity |

Raw LINK0 and the existing hard eligibility gates retain their previous no-draw /
skip behavior where applicable. FOCUS127 is precisely neutral for these rules.
Thus FOCUS0 and disabling a raw LINK are intentionally different operations at the
probability/eligibility boundary. Four retained HOLD seeds continue fair traversal
even when one destination has zero receptivity. No contrast history advances on
a suppressed or refused response.

The existing four-request maximum, one **accounted admission attempt** per block,
frame spacing and >=84 ms spacing remain in `ga_admit()`. Probability decisions
are not accounted admissions: RELEASE misses can occur in consecutive blocks as
before. PRESS > RELEASE > HOLD, no forced stealing, depth-one propagation, no
retry, catch-up or deferred queue remain unchanged.

## Configuration and lifecycle

Four bytes are appended to private `ga_config_t` only under the gate. The existing
complete A2 configuration packet and coherent status snapshot carry them. No new
mailbox, musical parameter ID, persistence field or editor message exists.

Foreground encoders edit `g2_ui.desired`. C0 consumes the immutable packet at the
existing joined event boundary and validates all FOCUS values before any config
or counterpoint-history mutation. C1 never reads or writes FOCUS configuration.
The existing STOP epochs, coalescing, acknowledgement, barriers and publication
ownership remain unchanged; patterned concurrent status tests cover the added
bytes. Foreground renderers do not read mutable audio-owned configuration.

FOCUS lifetime follows existing runtime ENERGY/LINK configuration:

- Boot/explicit runtime initialization defaults all four to 127.
- Edits apply at the next successful complete-config consumption.
- PLAY, STOP, panic, project restoration and ownership drain retain the configured
  FOCUS values; they retain their existing authoritative note/seed/history cleanup.
- Project and preset files neither save nor restore FOCUS. Reboot starts neutral.
- FOCUS edits alone preserve all counterpoint history and HOLD seed data. Mask,
  relationship and other existing structural changes keep their P3 reset policy.
- FOCUS0 suspends new responses to that destination. Raising it resumes using the
  retained musical memory, subject to normal probability and admission limits.
- No automatic PLAY/HOLD/RELEASE is introduced, including page entry or config edits.

## Exact integration inventory

- `grainstorm_focus.h`: shared bounded integer `gf_link()` helper.
- `grainstorm_alpha.h`: gated configuration tail, validation/defaults and PRESS
  threshold. `grainstorm_hold.h` / `grainstorm_release.h`: threshold substitutions
  only; no moved RNG, eligibility, scheduling or release handling.
- `ownership_shadow.h`: default-off macro, dependency check and disabled threshold
  expansion. `tools/build.py`: explicit 0/1 build option and prerequisite checks.
- `grainstorm_mailbox.h`: neutral foreground defaults in the existing configuration.
- `params.c`: append FOCUS page and graph ID after existing entries. Existing page,
  parameter and serialized IDs remain unchanged.
- `ui_grainstorm.c`: recognize the page, edit four bounded values and include FOCUS
  in confirmed-configuration equality. `ui_grainstorm_draw.c`: four static influence
  bars/numbers and existing knobs, cache and canvas lifecycle.
- `grainstorm_counterpoint.h`: explicitly spell the two zero-initialized arrays and
  valid byte in `gcp_clear()`, correcting the reported missing-braces initializer.
  The old `{0}` and new `{{0},{0},0}` recursively zero identical members. Strict
  counterpoint tests and disabled production assembly identity confirm equivalence.
  No unrelated warning is changed; actual JieLi warning output needs a new build.

All relevant runtime reads/writes are C0-only. The cleanup helper is not moved to
foreground. No DSP, allocator, engine submodule, samples, user slots, grain/voice
capacity, project/preset layouts or editor protocol changes. Parameter count119,
modulation sources0–10 and destinations0–29 remain unchanged.

## FOCUS page

FOCUS is appended to the existing STORM navigation family after RELATION. All old
STORM, LINKS1/2, INFO and RELATION controls remain. K1–K4 directly edit G1–G4 FOCUS
0–127, with ordinary encoder clamping. Bars and numbers show configured influence,
not audio levels or simulated engine activity.

The existing confirmed runtime status appears in the header. CONFIG APPLIED /
EDIT PENDING / CONFIG ON PLAY distinguishes desired values from confirmed or
not-yet-active configuration. WAIT/STALE/FAULT/BLOCKED semantics remain unchanged.
Navigation, playing and ordinary permitted engine editing remain available.

Rendering reuses the 240×240 LCD/canvas, fonts, theme and knobs. No framebuffer,
bitmap or font data is added. Configuration changes invalidate the visible cache;
snapshot serial alone does not. Captures in `grainstorm-p40-screens/` decode actual
host firmware RGB565 rendering (big-endian wire order), not mockups. They do not
qualify the physical LCD.

## Fresh host evidence

Machine-readable outputs, commands, native symbols/sections/frames, signatures,
full inventory and source hashes are in `grainstorm-performance-p40-results.json`.

- 96 frozen exact-parent PCM/state comparisons with CONDUCTOR compiled in but the
  event runtime inactive; exact compiled-out production TU native assembly/data
  identity in ordinary, ALPHA+HOLD+RELEASE+COUNTERPOINT and T2/T3 profiles. The
  brace cleanup is included in this identity comparison.
- 16,384 strict scaling combinations, independent repeated-add/subtract reference,
  exhaustive endpoints, monotonicity and result bounds.
- 71,213,640 actual C0 lifecycle/gesture checks: PRESS, RELEASE and continuing HOLD
  across all 16 source/target combinations, including self-links,
  invalid-config atomicity, zero/maximum receptivity, retained CONTRAST history,
  required release and existing-note retirement, retained HOLD seeds, direct and
  RELEASE priority, raw LINK/ENERGY/mask/mute interactions, four-seed HOLD fairness,
  ordinary SEQ ownership, sustain, CC120/123, panic, STOP and successful project
  restoration with runtime FOCUS retention.
- 540 rendering cases: FOCUS0/64/127 × FOLLOW/ANSWER/CONTRAST × PRESS/RELEASE/HOLD
  × five S1 sources × four personalities, with exact replay. Every neutral case
  matches P3.0: 180 exact-parent PCM, probability/synthesis RNG, grain/decoder,
  allocator/ownership, gesture and counterpoint-history comparisons. Legacy GA
  fields are serialized explicitly, excluding only the new FOCUS configuration.
  `gp`, `gh` and `gcp` are compared during rendering too.
- 432 actual CPU2/join/refusal/fallback histories: four modes × four failure
  configurations × three tested splits × three relationships × three FOCUS levels,
  each replayed exactly.
- Existing P3 counterpoint/gesture suite passes with CONDUCTOR disabled, including
  its 34,564,320 actual allocator/lifecycle checks and strict counterpoint math.
  New FOCUS UI tests also retain the existing P2/P3 UI cases.
- 1,656,211 UI checks: real encoders, clamping, pending/confirmed configuration,
  navigation and active edits; 1,000 serial-only frames produce zero redraws.
- Extended configuration/status: 100,000 STOP cycles and 100,000 concurrent edits,
  independently patterned FOCUS fields, under strict ASan/UBSan and TSan. Existing
  acknowledged OFF/ON epoch and concurrent-action tests pass under both sanitizers.
- Existing T1, T2 helpers/HAL/audio, T3 snapshots/capture, ownership lifecycle,
  envelope, gate, filter matrix/transition/response, browser matrix and actual
  register-access validator pass. No old golden is rebaselined.

### Admission distribution

Totals across 60 source/personality/relationship cases per gesture, with identical
input histories and deterministic seeds:

| Gesture | FOCUS0 | FOCUS64 | FOCUS127 |
|---|---:|---:|---:|
| PRESS | 0 | 300 | 480 |
| RELEASE | 0 | 240 | 480 |
| HOLD | 0 | 800 | 1360 |

These are measured admissions for this stimulus, not universal probabilities or
perceptual acceptance. HOLD includes legitimate continuing responses. Zero FOCUS
still renders ordinary LIVE input; no gain attenuation is performed. Integer
threshold monotonicity is exhaustive; arbitrary capacity/ownership histories need
not make observed admitted totals a perfectly linear function of FOCUS.

Full rendered/allocator fixtures retain inherited signed-overflow/shift exclusions
for existing DSP. New scaling, transport/snapshot and applicable control tests are
strict with no such exclusions. Existing DSP is not claimed to be wholly
UBSan-clean. Historical S1 fixture limitations remain documented; unrelated
failures were not repaired. No new regression was identified in applicable gates.

### Reproduce

Use this checkout and pinned engine with the S1 22 kHz generated headers. Parent
is a clean P3.0 checkout with identical headers. Output paths must be new paths
outside the repositories.

```sh
python tests/run_grainstorm_focus.py --out /tmp/p40-control
python tests/run_grainstorm_focus_audio.py --parent-tree /path/to/clean-P3 --out /tmp/p40-audio
python tests/run_grainstorm_focus_cpu2.py --out /tmp/p40-cpu2
python tests/run_grainstorm_focus_ui.py --out /tmp/p40-ui
python tests/run_grainstorm_p40_compat.py --parent-tree /path/to/clean-P3 --out /tmp/p40-compat
python tests/run_grainstorm_focus_resources.py --parent-tree /path/to/clean-P3 --out /tmp/p40-native
python tests/run_grainstorm_counterpoint.py --out /tmp/p40-counterpoint
PYTHONDONTWRITEBYTECODE=1 python tests/run_grainstorm_hold_regressions.py --out /tmp/p40-regressions
```

## Native resources and remaining FM1 gates

Matched GCC 14.2 `-Os` native full-UI executables use the same P2 UI harness in each
checkout. Measured deltas: `.text` **+512 B**, `.rodata` **0**, `.data.rel.ro`
(relocated read-only tables) **+32 B**, `.data` **0**, `.bss` **0**. Host ELF
relocation/unwind metadata also grows (`.rela.dyn` +24, `.eh_frame` +96,
`.eh_frame_hdr` +8); these are not FM1 image measurements.

Zero aggregate BSS growth reflects **host alignment padding**, not zero state
cost. Named static runtime/configuration objects grow by 28 B:

| Native object | P3 | P4 |
|---|---:|---:|
| `ga_config_t` | 24 | 28 B |
| C0 `ga` runtime | 168 | 176 B |
| Existing A2 packet | 32 | 36 B |
| Existing A2 status | 64 | 68 B |
| Existing A2 mailbox | 116 | 124 B |
| Foreground | 112 | 120 B |
| Drawing cache | 60 | 64 B |
| Existing PAGES table | 832 | 848 B |

There is no independent FOCUS state/mailbox allocation. Six configuration copies
carry four new bytes each; ABI padding accounts for the remaining named-object
growth. No engine-memory reservation or pool allocation is added. Target ABI,
retention, constant-division lowering and alignment must be measured independently.

Native compiler frames: `ga_live` 80→96 B, `gp_end` 16→32 B, `gh_end_events`
64→80 B, `mix_block` 304→320 B. `ga_configure` remains 40 B, `gcp_admit` 48 B,
`g2_edit` 8 B and `g2_draw` 288 B. These are individual compiler frames, not
physical high-water or complete nested stack bounds.

Per evaluated probability threshold: one bounded unsigned multiply and constant
127 division. ENERGY short-circuiting avoids the calculation on earlier misses.
Configuration validation adds four bounded comparisons. No per-sample processing,
RNG, decoder work, queue, heap allocation, lock or C1 communication is added.
Multiple PRESS candidates can be evaluated in a block; existing admission/rate
limits remain authoritative. These operation counts do not prove an IRQ deadline.

No local JieLi build or physical P4 qualification was performed. Supplied P3
measurements remain parent evidence: 502,736 / 581,564 B application, 78,828 B
headroom, static RAM 52,376 / 73,728 B, pool 333,096 / 368,640 B. User-reported
P3.1 acceptance is not complete numerical stack/timing evidence. P4 link fit,
physical controls/listening, stack, actual shedding, full IRQ bounds and OTA1
remain unqualified.

## Exact FM1 OTA0 commands

Use two separate clean worktrees at the published P4 commit and the actual
supported JieLi SDK/toolchain. Initialize the pinned dependency in each:

```sh
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
set -o pipefail
```

Enabled, from the enabled worktree:

```sh
FELUCCA_SIZE=1 FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1 \
FELUCCA_GRAINSTORM_RELEASE=1 FELUCCA_GRAINSTORM_COUNTERPOINT=1 \
FELUCCA_GRAINSTORM_CONDUCTOR=1 FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 \
./build_coffee_grains.sh 2>&1 | tee p40-enabled-ota0.log
```

Disabled, from the other clean worktree:

```sh
FELUCCA_SIZE=1 FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1 \
FELUCCA_GRAINSTORM_RELEASE=1 FELUCCA_GRAINSTORM_COUNTERPOINT=1 \
FELUCCA_GRAINSTORM_CONDUCTOR=0 FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 \
./build_coffee_grains.sh 2>&1 | tee p40-disabled-ota0.log
```

The compact wrapper preserves OTA0, CPU2, factory 22 kHz samples, boot/home artwork
and the other compact flags. With the identical toolchain/generators, verify the
disabled target app against the supplied P3 enabled-app SHA256:

```sh
printf '%s  %s\n' 8c4143cddb8503062430902f246461fbd448f116814407aa400239204a68638d build/felucca.bin | sha256sum -c -
```

This target identity check has not been run here. On mismatch, inspect flags,
generated assets, compiler/link output and the equivalent initializer spelling
before asserting compatibility. Collect actual sections, symbols, stack/frame
and constant-division disassembly, RAM/pool, all RAM/C1/register validators,
warnings and package checksums. Successful compilation does not establish physical
stack or complete IRQ qualification. No automatic installation or firmware release
is part of this source checkpoint.

## Scope and preservation

Existing worktrees and recorded artifact hashes are checked in the JSON report.
The original 24-file manifest remains unavailable; no verification claim is made.
Engine, factory samples, eight user slots, storage layouts, modulation, allocator,
voice/grain capacities and DSP remain unchanged. No unrelated warning repair,
flash optimization, MOTION, CHAOS, SPACE, conducting gesture, MEMORY, SEQUENCE,
MORPH, DNA, GEL, merge, flashing or public firmware release is included.

Raw qualification archive: `/workspace/artifacts/grainstorm-performance-p40-conductor/host-evidence.tar.gz`.
SHA256: `e424fd14b1eadca050a577b8f7a8c555e5471a30258fe1a00638f6fb6b8bea03`.
The JSON report includes the complete changed-file inventory and implementation
SHA256 fingerprints. No target firmware artifact was created.
