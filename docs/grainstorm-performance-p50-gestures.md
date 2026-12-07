# GRAINSTORM P5.0 — conducting gestures

Host-qualified isolated implementation, parent `e985915787bbd483fa9af93cb2075bea9b268801`,
branch `feat/grainstorm-performance-p50-gestures`, engine
`c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
The commit containing this report is the checkpoint. Machine results, individual
PCM/state hashes, section reports, stack frames and source hashes are in
[grainstorm-performance-p50-results.json](grainstorm-performance-p50-results.json).
No FM1 P5 link, physical audition, deadline or physical stack qualification is claimed.

## Behavior and arithmetic

`FELUCCA_GRAINSTORM_CONDUCTING` defaults **0** and requires SPACE and its existing
ALPHA/HOLD/RELEASE/COUNTERPOINT/CONDUCTOR/MOTION/CHAOS chain. Invalid/nonboolean
profiles fail preflight. Existing parameter, page and destination IDs remain stable;
GESTURES is appended. No persistent fields, sample, decoder, DSP or engine changes.
The P3 `gcp_clear` initializer remains byte-for-byte unchanged.

C0 owns one overlay. `ga.config` always contains the editable **base**. `GE_ENERGY`,
`GE_MOTION`, `GE_CHAOS`, `GE_SPACE` expose effective values to existing response
paths; compiled out, these expand to the original members. Inactive overlays use
base directly. There is no new generator, RNG or admission implementation.

| Gesture | E/M/C/S target | Attack / hold / return, milliseconds |
|---|---|---|
| GATHER | 96/16/0/0 | 1000 / 2000 / 1000 |
| SCATTER | 96/96/96/127 | 500 / 2000 / 1000 |
| RISE | 127/96/32/16 | 4000 / 1000 / 2000 |
| SUSPEND | 16/32/0/64 | 500 / 3000 / 1000 |
| BREAK | ENERGY=0 only | 0 / 500 / 250 |
| DISSOLVE | 0/64/16/127 | 4000 / 2000 / 2000 |

These are engineering audition targets, not physically approved defaults.
Durations are `ceil(ms*44100/(32*1000))` control blocks:
250→345 (11040 frames), 500→690 (22080), 1000→1379 (44128),
2000→2757 (88224), 3000→4135 (132320), 4000→5513 (176416).
Partial blocks do not advance the gesture. Accepted TRIGGER/CANCEL begins at k=0;
the next full block advances it. ATTACK endpoint enters HOLD; HOLD expiry begins
RETURN; the next block advances that stage. RETURN endpoint retires the overlay.

For each selected lane, setup computes sign, quotient and remainder of absolute
delta/N. Per tick uses adds, comparisons and at most one carry: value is exactly
`from + sign*floor(abs(delta)*k/N)`. Rounding is toward the start, monotonic and
bounded, with exact endpoint. No variable division occurs in an ordinary tick.
At segment setup/rebase there are at most four quotient/remainder preparations.
All loops have fixed four-lane or existing bounded event-path limits.

Base configuration is consumed before gesture commands at the same joined C0
boundary. ATTACK/HOLD retain absolute targets. RETURN rebases from the current
value to the newest base using the **remaining** block count, never extending its
deadline. A last-block edit can therefore produce a larger bounded step; this is
not a universal click-elimination or slew-rate guarantee. Ordinary engine edits,
LINK, participation, relationships and FOCUS remain base configuration controls.

Normal replacement starts from current effective values. **BREAK is the explicit
immediate exception:** ENERGY becomes zero immediately; the previous overlay is
removed and MOTION/CHAOS/SPACE follow their base values immediately. BREAK never
kills accepted notes, mutes audio, cancels HOLD seeds or stops transport. DISSOLVE
reduces generated response eligibility, not audio amplitude, then returns to base.
SCATTER does not promise equal destination counts or rerouting.

CANCEL starts a 345-block return. Repeated CANCEL cannot extend that cancellation;
it still permits timer advancement. A first CANCEL during a natural RETURN starts
a new 345-block cancellation return. No queue or automatic retry exists.

Effective M=0 freezes phase; C=0 freezes CHAOS RNG; E=0 suppresses generated
responses without cancelling accepted requests or LIVE. Effective S positive→0
clears recency exactly at that edge. Base S=0 while a positive overlay masks it
does not clear recency prematurely. Existing inactive SPACE0 behavior is preserved.
PRESS > RELEASE > HOLD, four concurrent requests, one accounted attempt/block,
frame/84ms ceilings, no forced stealing, depth-one propagation and timed releases
remain in the existing code. Gesture operation itself draws no RNG.

## Publication, lifecycle and UI

`grainstorm_conduct_mailbox.h` provides one immutable TRIGGER packet and an
independent acknowledged CANCEL toggle. Producer publishes packet then ready;
consumer copies before clearing ready. Tokens include generation, STOP epoch and
cancel epoch. A pending slot/backpressure returns BUSY, never overwrites it.
CANCEL takes priority and discards a pending trigger. Explicit fences advance a
saturating generation, clear pending work and acknowledge cancellation; stale tokens
cannot reactivate after STOP, panic, overflow, project restoration or domain loss.
UINT32_MAX refuses new triggers, requiring initialization rather than wrapping.
Foreground never calls runtime mutation directly. The implementation uses the
existing serialized single-core foreground/interrupt publication discipline;
host concurrency uses atomic flags and was checked under TSan. No new cross-core
channel, lock, IRQ disabling, spin or allocation is introduced.

Consumer runs inside `ga_block`, after base publication and before the original
MOTION step, with PLAYING/OWNED/configuration and project-fence validation.
The original MOTION/GH/GP ordering is retained; moving it would break inactive
project-fence compatibility. `ga_after` fences only upon actual domain loss,
not on every idle block. Existing lifecycle sites in ownership, MIDI, sequence and
parameter paths invalidate gestures alongside their prior macro cleanup. DSP and
downstream effect histories are not cleared by ordinary interpolation/CANCEL.

The coherent status adds one packed 32-bit word: confirmed gesture, phase,
cancellation, acknowledgment result and pending flag. No continuously changing
effective values or progress are published. Existing status cadence is reused.
GESTURES K1 selects only; K2 right TRIGGER/left CANCEL; K3/K4 reserved.
Selection is independent of confirmed active state. BUSY/refused/stale/exhausted
and unavailable snapshots are distinguished; no stale request is silently retried.
CONDUCTOR reads `BASE / <confirmed gesture>` and continues showing/editing base
knobs. Stale snapshots show UNKNOWN/UNAVAILABLE, never successful zero values.
Navigation does not stop runtime. Existing HELP/INFO and ordinary parameters remain.

Rendering caches ignore gesture fields on unrelated pages and ignore effective
control ticks entirely. Native 240×240 captures are in [grainstorm-p50-screens](grainstorm-p50-screens).
These are actual firmware drawing routines with host LCD capture, not physical LCD
evidence. Bounds assertions and idle-transfer instrumentation passed.

## Fresh qualification

| Gate | Result |
|---|---|
| Actual runtime/lifecycle | 52,758,073 checks, deterministic replay |
| Strict fixed-point math | 249,761,152 groups; all128 endpoint values, durations, carries |
| Effective-zero/composition/soak | 20,216,520 checks, including10000 cancel/rebase cycles |
| Shared ownership | 1,704,201 checks; LIVE/SEQ/STORM and normal accepted completion |
| Mailbox/status concurrency | 100000-cycle and100000 concurrent action histories; ASan/UBSan and TSan |
| Exact compiled-out production | Three native translation-unit profiles; complete matched UI ELF identical |
| Frozen parent PCM/state | 96 exact pairs |
| Enabled, inactive P4.6 | 540 exact PCM/state pairs, including positive M/C/S |
| CPU2 | 864 histories + replay; four modes, faults/fallback, split choices and relationships |
| Gesture audio | 1260 short +63 complete-cycle histories, exact replay |
| Actual UI | 23,931,888 checks, navigation, controls, status, bounds, no idle redraw |
| Existing suites | T1, T2 math/HAL/IRQ, T3 snapshot/capture, ownership, filter matrix/transition/response, envelope, gate, browser, actual MMIO validator PASS |
| Generated assets | All seven headers identical to parent |

Pure math/publication tests use strict ASan/UBSan; publication also uses TSan.
Whole-DSP host tests retain inherited signed-overflow/shift exclusions; no unrelated
legacy arithmetic was repaired. Historical golden inputs were not rewritten.
Matched parent differential stimuli are authoritative here; historical changed-input
hashes are not treated as candidate regressions. No unexplained new failure remains.
No arbitrary compilation-date masking is applied. Retain the six inherited target
warnings; no new local target warning count is asserted without an actual build.

Complete-cycle audio totals below sum nine deterministic 9-second ORCH/CLOUD
histories (three relationships × three PRESS/RELEASE/HOLD configurations). Short
histories cover all five factory sources and all four personalities. Base ENERGY
also changes at input edges, deliberately exercising editing under an overlay.
These are descriptive stimulus-dependent counts, not probability/level guarantees.

| Overlay | Accepted | PRESS / RELEASE / HOLD | Maximum absolute PCM |
|---|---:|---|---:|
| Inactive | 540 | 177/177/186 | 7947 |
| GATHER | 573 | 219/162/192 | 7172 |
| SCATTER | 486 | 192/141/153 | 7551 |
| RISE | 522 | 303/72/147 | 7974 |
| SUSPEND | 405 | 174/108/123 | 7438 |
| BREAK | 435 | 162/144/129 | 7163 |
| DISSOLVE | 171 | 96/33/42 | 7321 |

All histories remain within request and per-block admission limits. No admission
occurs during effective E=0 blocks. Some phases legitimately have no admissions;
LIVE audio remains present. Relationships retain their configured destinations.
These measurements do not establish perceived musical quality or target headroom.

## Native resources and remaining target work

Matched GCC -Os UI harness: `.text` +3312B, `.rodata` +384B,
`.data.rel.ro` +128B, `.data` unchanged520B, `.bss` +160B.
Disabled ELF is byte-identical to parent. This is native code, not estimated FM1
savings/cost. Runtime40B + command mailbox40B; logical table72B. Configuration32B
and config packet40B unchanged. Status72→76, existing mailbox132→136,
foreground128→136, render cache68→76; these enclosing structures already contain
status copies, so do not sum them twice. Named persistent growth100B including
runtime/mailbox and enclosing metadata; aggregate BSS growth160B includes alignment.

Native `mix_block` frame208→288 bytes (dynamic,bounded); new `ga_block` frame64B;
small ge helper frames8B. Full `.su` reports are machine evidence, not stack
high-water marks or a proven call-chain bound. The UI harness strips attributes;
target outlining and frame behavior require JieLi disassembly.
A noisy isolated four-lane interpolation microbenchmark (five trials,2M ticks each)
measured median9.805ns active versus0.723ns baseline; trial ranges5.729–15.114ns
and0.509–1.693ns. It excludes full runtime, IRQ, mixer and UI. Do not extrapolate
to FM1 CPU cycles/deadlines. Ordinary tick adds four bounded DDA steps, eligibility
getters and fixed command checks; setup may perform four divisions. No per-sample
work or new decoder reads.

P4.6 supplied target baseline: app505304/581564, margin76260; RAM52472/73728,
pool333096/368640; SHA256
`55048285ce1b6fc7c8265053d648f97a1e710c1746baf9726b52dee87c32fde1`.
P5 target fit, CPU2 and RAM-code validators, stack and full IRQ bounds remain
unqualified. MOTION/CHAOS/SPACE physical acceptance was pending at assignment.

## Reproduction and target commands

Use the pinned engine and normal BUILDING.md dependencies. Generate compact assets:

```sh
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
FELUCCA_SLICE=0 FELUCCA_FACTORY_22K=1 PYTHONDONTWRITEBYTECODE=1 python - <<'PY'
import runpy
runpy.run_path('tools/build.py')['generate']()
PY
```

Run from the candidate into new nonexistent external output folders. Parent-tree
arguments require a separate clean exact P4.6 checkout with generated assets.

```sh
python tests/run_grainstorm_conduct.py --out /tmp/p50-control-new
python tests/run_grainstorm_conduct_ui.py --out /tmp/p50-ui-new
python tests/run_grainstorm_conduct_cpu2.py --out /tmp/p50-cpu2-new
python tests/run_grainstorm_conduct_audio.py --parent-tree /path/to/clean-P4.6 --out /tmp/p50-audio-new
python tests/run_grainstorm_conduct_compat.py --parent-tree /path/to/clean-P4.6 --out /tmp/p50-compat-new
python tests/run_grainstorm_conduct_performance.py --out /tmp/p50-performance-new
python tests/run_grainstorm_conduct_resources.py --parent-tree /path/to/clean-P4.6 --out /tmp/p50-resource-new
PYTHONDONTWRITEBYTECODE=1 python tests/run_grainstorm_hold_regressions.py --out /tmp/p50-regressions-new
cc -Os -Wall -Wextra -Werror -fstack-usage tests/grainstorm_conduct_cost_test.c -o /tmp/p50-cost-new
/tmp/p50-cost-new
```

In two separate clean target worktrees with the actual JieLi toolchain, build
**enabled OTA0** (the wrapper preserves compact flags, CPU2, factory22k and artwork):

```sh
set -o pipefail
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
FELUCCA_SIZE=1 FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1 \
FELUCCA_GRAINSTORM_RELEASE=1 FELUCCA_GRAINSTORM_COUNTERPOINT=1 \
FELUCCA_GRAINSTORM_CONDUCTOR=1 FELUCCA_GRAINSTORM_MOTION=1 \
FELUCCA_GRAINSTORM_CHAOS=1 FELUCCA_GRAINSTORM_SPACE=1 \
FELUCCA_GRAINSTORM_CONDUCTING=1 FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 \
./build_coffee_grains.sh 2>&1 | tee p50-enabled-ota0.log
sha256sum build/felucca.bin build/felucca.fwsc
```

Repeat the same command in the other clean worktree with
`FELUCCA_GRAINSTORM_CONDUCTING=0` and log `p50-disabled-ota0.log`.
Compare disabled to exact P4.6 with matching toolchain/assets/date. If dates differ,
independently locate and explain the actual embedded date field; the historical
P3 single-byte exception is not permission to ignore arbitrary differences.
Keep logs, ELF/section/symbol/disassembly, validation, RAM/POOL and package hashes.
Require target fit before any installation; no installation/flash is authorized here.
Physical follow-up should verify each stage, CANCEL/replacement/BREAK, live base
edits, STOP/project fences, navigation continuity, HOLD/RELEASE and all four tracks,
with stack/IRQ instrumentation interpreted under its existing validity limits.

## Preservation and disposition

23 accessible prior worktrees retain their HEAD/status/index fingerprints and
314 prior artifacts retain SHA256 identity. The original24-file manifest is
unavailable; its verification is **not** claimed. No merge, flash, release or change
to prior worktrees/artifacts. Host checkpoint GO; FM1/physical qualification pending.
Raw logs and exact commands are archived at
`/workspace/artifacts/grainstorm-performance-p50-gestures/host-evidence.tar.gz`;
its checksum is in the committed results. Future MEMORY/MORPH/SEQUENCE is not implemented.
