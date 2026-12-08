# GRAINSTORM P5.2 — bounded behavioral MORPH

Parent `a5f309db19ed6a47f7687459604a85f79c61e131`, branch
`feat/grainstorm-performance-p52-morph`, engine
`c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
The commit containing this report is the checkpoint. Full signatures, commands,
source hashes and raw-evidence checksum are in
[grainstorm-performance-p52-results.json](grainstorm-performance-p52-results.json).
No actual P5.2 FM1 link, physical stack, audio deadline or musical audition is claimed.

## Authority and endpoints

`FELUCCA_GRAINSTORM_MORPH` defaults0 and requires MEMORY and its complete existing
CONDUCTING/SPACE/CHAOS/MOTION/CONDUCTOR/COUNTERPOINT/RELEASE/HOLD/ALPHA chain.
Only one C0-owned MORPH executes. No new parameter IDs, saved formats, editor
protocol, engine reservation, DSP, samples, RNG or event generator. MORPH is runtime
behavior, not SEQUENCE, persistence, DNA or crossbreeding.

FROM and TO are two distinct valid MEMORY slots. The complete32-byte configurations
are checked with pure `gx_valid()` before **any** base mutation; its legal domain
matches `ga_configure()`, including duration, mask, targets, relations and intervals.
START requires the existing valid PLAYING/OWNED all-GRAIN domain, no pending STOP,
panic, overflow, project fence or ownership transition. Empty, corrupt, identical
and malformed endpoints refuse atomically. Another START while active returns BUSY.
No automatic PLAY, replacement, restart, retry or command queue.

An accepted START applies FROM through `ga_configure()` and latches two immutable
copies. **This may immediately change the base to FROM.** It does not retime accepted
notes. Subsequent slot capture, overwrite or clear cannot alter latched endpoints.
Completion leaves the exact latched TO base; there is no automatic return.
CANCEL freezes the current base. Successful MEMORY RECALL cancels and applies its
validated configuration; empty/invalid recall does not cancel. CAPTURE stores the
current authoritative interpolated base, excluding conducting overlays. CLEAR
only changes slot validity. STOP/panic/overflow/domain loss terminate without
restoring FROM/TO. Project restoration retains existing MEMORY reset semantics.

## Clock, interpolation and midpoint

| Selected seconds | Control blocks | Frames | First discrete midpoint block |
|---:|---:|---:|---:|
| 1 | 1379 | 44128 | 690 |
| 2 | 2757 | 88224 | 1379 |
| 4 | 5513 | 176416 | 2757 |
| 8 (default) | 11025 | 352800 | 5513 |
| 16 | 22050 | 705600 | 11025 |
| 32 | 44100 | 1411200 | 22050 |

N=`ceil(seconds*44100/32)`. START is k=0 and does not advance on its acceptance
block. Each subsequent full control block advances once. Partial blocks freeze the
timebase; there is no wall clock or catch-up. Duration selection changes only the
next transition. At k=N all continuous fields equal TO exactly.

Reuse P5.0's DDA for twelve7-bit lanes: ENERGY/MOTION/CHAOS/SPACE, four FOCUS and
four LINK probabilities. For each endpoint pair the value is exactly
`a + sign(b-a)*floor(abs(b-a)*k/N)`, rounded toward the start. Duration has a separately
owned32-bit accumulator using the **same DDA carry/error**, with a signed step
bounded to128 frames at the shortest transition. It does not interpolate floating
point or use a new resampler. Bounds and exact endpoints are exhaustively checked.

Interval edits are structural in existing `gcp_configure()` and clear counterpoint
history. Therefore intervals switch discretely, together with all four targets,
relationships and participation, at the first k satisfying2*k>=N. Exactly one
midpoint call to `ga_configure()` retains existing mask/seed/history cleanup.
Continuous ticks copy only proven-legal interpolated fields into the one `ga.config`
base and invoke existing conducting base-rebase/SPACE-edge handling. No full
configuration acceptance or structural cleanup runs on every tick. There is no
second copy of authoritative base state.

A destination switch uses its currently interpolated probability. It does not
promise acoustic continuity, equal destination activity or routing of old notes.
The structural transaction changes future behavior; accepted pitch, velocity,
ownership bindings and release deadlines are untouched.

## Conducting composition and division bound

Joined C0 order is: ordinary command/MEMORY/MORPH acceptance → MORPH base tick →
conducting command/tick → existing MOTION advancement → events/RELEASE/HOLD → CPU2
render dispatch. STOP and pending project/panic/overflow fences outrank mutation.
Both systems use the same validated base and the existing effective macro getters.

All six overlays coexist: ATTACK/HOLD absolute targets mask their lanes, BREAK
masks ENERGY only, and RETURN/CANCEL rebases to the evolving base using the original
remaining deadline. Every tick still reduces that deadline; MORPH cannot postpone
completion. At overlay retirement, effective values equal the then-current base.
The inherited last-block edit can cause a bounded larger step; no universal
click-elimination claim is made. Existing macro-zero behavior is retained:
MOTION0 freezes phase, CHAOS0 freezes its private stream, effective SPACE positive→0
clears recency, ENERGY0 suppresses generated responses without muting LIVE or
cancelling accepted notes or HOLD seeds.

Repeated RETURN rebases would otherwise divide by a changing remaining count.
With MORPH compiled in, the shared DDA setup computes the **identical quotient**
for7-bit deltas using a256-byte reciprocal table for N2..127, one multiply/shift
and at most one correction; N1 is exact directly, N>127 gives quotient0. Thus no
variable division occurs on a transition tick, including RETURN rebases. Larger
response-duration deltas use a division **only at START setup**. Pure math and
instrumented actual runtime tests verify this distinction. MORPH0 retains the
original P5.0 setup source/arithmetic; no unrelated warning cleanup was made.

## Commands, foreground and manual edits

Reuse the single immutable P5.1 `g2_packet_t` slot, lifecycle generation and
nonwrapping acknowledged sequence. Append internal START/CANCEL/EDIT commands and
one32-bit argument, not an external protocol. C0 alone mutates runtime/base.
Publication is not confirmation. BUSY/refused actions are not queued or retried.
Counter exhaustion remains explicit. Immutable packet/receipt publication uses the
existing C0/foreground barrier discipline; CPU2 has no new channel or state writer.

During possible/confirmed MORPH, base encoders send a field ID and signed raw delta.
C0 applies original P5.1 knob scaling/clamping to the **current** base, cancels MORPH
and accepts that complete result. It never uses an old foreground full config as
an edit. All26 editable base fields are mapped, including signed intervals and
10ms duration steps; selectors are not edits. A START pending acknowledgment counts
as possibly active. No whole configuration is continuously republished.

**Backpressure policy:** at most one accepted command awaits acknowledgment. Further
base edits during that interval are explicitly refused BUSY, visible on the actual
base-edit page; they are not silently accepted, accumulated or retried. Typical
acknowledgment uses the existing100ms status cadence (possibly two packets). After
acknowledged cancellation, ordinary editing resumes. Engine/sample/effect/modulation
editing and navigation stay on their original independent paths.

The coherent status adds only active/latched FROM/TO/duration bits, not control-rate
progress. Existing100ms configuration snapshots refresh foreground desired values
while MORPH runs and at completion. Pending transactions defer refresh until their
acknowledgment, preserving P5.1 reconciliation. Manual delta transactions do not
locally calculate a stale absolute value. Tests inject stale foreground state and
compare every field at both clamping extremes with P5.1's own editor applied to
the actual C0 base.

Two additional bridge cases are qualified:

- Explicit PLAY during possible MORPH carries an internal current-base marker.
  C0 preserves its actual base and invokes the original explicit PLAY lifecycle,
  which terminates MORPH. If MORPH completes while a refused command and PLAY are pending, the acknowledged TO snapshot replaces old desired values before PLAY publication. No stale full snapshot is applied. This is a musician's
  PLAY action, never an automatic restart.
- P5.1 normally resends desired config after STOP. During possible MORPH this
  resend is suppressed until **two distinct matching post-ack status deliveries**
  establish the frozen base. One buffered packet can predate STOP, even after a
  reused toggle. The second follows a fresh foreground request and the serialized
  consumer. This works without wrapping counters or an arbitrary timestamp test.
  New explicit PLAY waits for that base; old PLAY remains cancelled. No busy wait,
  audio lock or extra transport is introduced. If audio/status stalls, no speculative
  base write occurs; status remains unavailable and base commands return BUSY.

## UI and render lifecycle

Append MORPH; existing IDs remain stable. K1 FROM, K2 TO, K3 seconds1/2/4/8/16/32,
K4 right START/left CANCEL. Selection alone changes nothing. NEXT endpoints and
confirmed ACTIVE endpoints are separate, so new selections/duration never relatch
an existing transition. BOTH STORED describes selected slot validity; selecting
the same slot still refuses START. Empty/stale endpoints, pending/BUSY/refused,
confirmed idle/active and command acknowledgment are explicit.

No progress animation or control-rate telemetry. The MORPH cache ignores evolving
base values it does not display, serial and age alone. Base pages keep their real
configuration updates and bounded command/refusal feedback. Normal headers and
navigation remain. The cache probe excludes the legitimate temporary engine-edit
header notice, then checks1000 evolving snapshots without a redraw; it does not
reduce display frequency to hide flicker.

[Screen captures](grainstorm-p52-screens) come from actual240×240 firmware RGB565
drawing, with clipping assertions and deterministic replay. They are host LCD
captures, not physical LCD evidence. No new embedded assets, font table or buffer.

## Host evidence

| Gate | Fresh result |
|---|---|
| Actual MORPH runtime | 21,094,989 checks,72 pair/duration combinations, immutable endpoints, midpoint/history,26 edit fields, all6 overlays/RETURN/CANCEL, fences, zero consumers and10000 cycles |
| Strict arithmetic | 33,526,784 checks; all7-bit quotient inputs N1..44100, all128 endpoints, six spans, full-width duration and no tick division |
| Actual UI | 11,732,455 checks + exact replay: current-base deltas, all26 fields at both extremes, navigation, PLAY/STOP, status, bounds and1000 cached frames; exact replay |
| Strict transport | ASan/UBSan and TSan,100000 concurrent actions, sequence/generation saturation, coherent arguments/status, stale snapshots, STOP toggle reuse and bounded barrier |
| Compiled-out | Three production native assembly/data profiles; matched complete UI ELF byte-identical to P5.1 |
| Frozen PCM/state | 96 exact parent pairs |
| Enabled unused | 540 exact P5.1 PCM/state pairs + replay, including positive macros |
| Active audio | 540 short source/personality histories +9 complete32-second histories; exact PCM/state replay |
| CPU2 | 864 joined/fault/fallback lifecycle histories +144 longer midpoint histories; exact replay |
| Shared ownership | 11,350 checks; LIVE/SEQ/STORM sharing, unchanged accepted pitch/deadline, no added RNG/admission and scoped STOP |
| Existing suites | MEMORY, conducting runtime/zero/ownership, T1/T2/T3, filter matrix/transition/response, envelope, gate, browser and actual MMIO validator PASS |
| Assets | All7 generated headers exactly match P5.1 |

Full machine records retain individual PCM/state hashes and admission counts. Active
MORPH intentionally changes macro eligibility and subsequent generated output;
these hashes are not substituted for historical goldens. Accepted-note and renderer
behavior with identical values stays unchanged. Performance fixtures cover PRESS,
RELEASE, HOLD and FOLLOW/ANSWER/CONTRAST, all four personalities and five existing
factory sources. Zero-energy blocks admit no generated request; per-block/request
bounds remain enforced. Descriptive peaks/counts are stimulus-specific, not musical
balance or acoustic quality guarantees. Across the nine complete32-second histories,
the observed maximum absolute PCM was 11155 and accepted PRESS/RELEASE/HOLD totals
were 603/162/174, respectively; see individual records for relationships and sources.

Pure helpers/publication use strict sanitizers. Whole-DSP suites retain inherited
signed-overflow/shift exclusions; unrelated legacy arithmetic is not repaired.
Thread interleavings/accepted counts are nondeterministic; invariants are checked.
Development test fixture/header-notice failures and the barrier-test producer's
BUSY precondition were corrected, not waived. No historical golden was rewritten.

## Native resources and work bounds

Matched GCC -Os ALPHA-chain UI harness (T2/T3 off; separate identity checks include T2/T3): text292206→295982 (+3776B),
rodata178968→179416 (+448B), data.rel.ro27224→27288 (+64B),
data520 unchanged; BSS808736→808928 (+192B). These are **native**, not FM1 bytes.

Explicit state: gx184B (two32-byte endpoints, twelve8-byte lanes, one8-byte duration
carry,32-bit duration value and bounded counters/flags). Packet52→56B,
status88→92B, mailbox164→172B, foreground168→180B, graph84→92B. Named growth212B;
aggregate linked BSS differs because of alignment. Do not double-count nested status
copies. Engine memory reservation and pool allocation code are unchanged.

Native frames: gx_cancel/gx_valid/gx_ui_field8B, gx_send72B;
g2_poll48B unchanged; mix_block304B dynamic bounded unchanged in this harness.
Full `.su` reports are evidence, not physical high-water or summed call-chain bounds.
The host UI harness strips attributes; target inlining/outlining and ABI require
JieLi disassembly. No FM1 timing inference from host execution.

An active tick performs12 bounded7-bit DDA steps, one bounded duration carry, fixed
configuration copies, a midpoint comparison and existing four-lane conducting
rebase/SPACE handling. No new sample reads, decoder work or RNG. Midpoint adds one
existing bounded full validator/mask/history cleanup. START validates two endpoints,
copies64 bytes, initializes13 lanes and performs at most one large duration quotient.
Field delta/CANCEL/MEMORY work occurs only at command admission. No new allocation,
locks, retries, scanning of unbounded state or CPU2 synchronization.

## Target status and reproduction

Supplied P5.1 OTA0: app511096/581564, margin70468; RAM52776/73728,
pool333096/368640; enabled SHA256
`e587f9109fd2d5d7ea8f9c442a7e970d6f687f0b701d242d156b523919331470`.
Disabled SHA256 `d08e952d17185c5dc34710de96dcbb010e2ad3bd2b054776b753e4e2b1f5375a`;
user independently identified the P5.1/P5.0 Dec7→Dec8 byte at0x7973a, with identical
ELF sections/symbols and other instructions. That historical offset is **not** a
mask for new P5.2 differences. Retain the seven inherited warnings, including
`g2_packet_t p={0}`. No reproducible-build infrastructure changes.
P4.2/P4.4/P4.6/P5.0/P5.1 physical acceptance remains pending as supplied.

Run from the candidate with the pinned engine and normal BUILDING.md dependencies;
outputs must be new external directories. Generate compact assets with
`FELUCCA_SLICE=0 FELUCCA_FACTORY_22K=1` first.

```sh
python tests/run_grainstorm_morph.py --out /tmp/p52-control-new
python tests/run_grainstorm_morph_ui.py --out /tmp/p52-ui-new
python tests/run_grainstorm_morph_cpu2.py --out /tmp/p52-cpu2-new
python tests/run_grainstorm_morph_cpu2.py --midpoint --out /tmp/p52-midpoint-new
python tests/run_grainstorm_morph_performance.py --out /tmp/p52-performance-new
python tests/run_grainstorm_morph_audio.py --parent-tree /path/to/clean-P5.1 --out /tmp/p52-unused-new
python tests/run_grainstorm_morph_compat.py --parent-tree /path/to/clean-P5.1 --out /tmp/p52-compat-new
python tests/run_grainstorm_morph_resources.py --parent-tree /path/to/clean-P5.1 --out /tmp/p52-resources-new
PYTHONDONTWRITEBYTECODE=1 python tests/run_grainstorm_hold_regressions.py --out /tmp/p52-existing-new
```

## Sequential FM1 OTA0 instructions

Use one existing **clean target-build checkout**, not a protected development tree.
Keep rollback artifacts backed up separately. No duplicate toolchain or automatic
installation. In the actual JieLi/SDK environment:

```sh
set -euo pipefail
test -z "$(git status --porcelain)"
git fetch origin feat/grainstorm-performance-p52-morph
git switch --detach origin/feat/grainstorm-performance-p52-morph
test "$(git rev-parse HEAD^)" = a5f309db19ed6a47f7687459604a85f79c61e131
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
export FELUCCA_SIZE=1 FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1
export FELUCCA_GRAINSTORM_RELEASE=1 FELUCCA_GRAINSTORM_COUNTERPOINT=1
export FELUCCA_GRAINSTORM_CONDUCTOR=1 FELUCCA_GRAINSTORM_MOTION=1
export FELUCCA_GRAINSTORM_CHAOS=1 FELUCCA_GRAINSTORM_SPACE=1
export FELUCCA_GRAINSTORM_CONDUCTING=1 FELUCCA_GRAINSTORM_MEMORY=1
export FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1
results=$(mktemp -d ../p52-target-results.XXXXXX)
git rev-parse HEAD > "$results/SOURCE-COMMIT"
for morph in 0 1; do
  export FELUCCA_GRAINSTORM_MORPH="$morph"
  out="$results/morph-$morph"
  mkdir -p "$out"
  ./build_coffee_grains.sh 2>&1 | tee "$out/build.log"
  cp build/felucca.bin build/felucca.fwsc build/felucca.elf "$out/"
  sha256sum "$out"/felucca.{bin,fwsc,elf} > "$out/SHA256SUMS"
done
```

The existing wrapper preserves compact OTA0, CPU2, factory22k, boot/home artwork and
all other flags. Sequential builds regenerate/recompile in the same build folder;
unique report directories preserve both outputs. Collect actual sections, symbols,
disassembly, warnings, RAM/POOL, package identity and validators. Require disabled
identity against P5.1 with the same toolchain/assets/date; independently explain any
actual embedded-date difference and require agreement elsewhere. No arbitrary
binary difference is ignored. No target fit, stack or complete IRQ qualification
is established by this host checkpoint. T2 full-IRQ bounds remain invalid until
independently calibrated under their existing contract. No OTA1 qualification.

## File boundaries and preservation

`grainstorm_morph.h`: C0 authority, endpoint validation, start/cancel/delta/tick.
`grainstorm_morph_math.h` and `grainstorm_morph_quotient.h`: shared DDA adapter and
exact bounded quotient. `grainstorm_conduct_math.h`: gated exact arithmetic choice.
`grainstorm_memory/control/mailbox.h`: serialized dispatch, receipts, publication,
STOP/PLAY reconciliation and coherent metadata. `grainstorm_alpha.h`: pre-gesture
tick; `ownership_shadow.h`: gate/prototypes. `params.c`, `ui_grainstorm.c` and
`ui_grainstorm_draw.c`: appended page, delta routing and cached graphics.
`tools/build.py`: boolean/dependency gate. Remaining changes are focused tests,
reports and captures; exact inventory is in machine results.

Prior24 accessible worktrees retain their recorded HEAD/status/index fingerprints;
prior15 qualification archives retain SHA256 identity. This is **not** verification
of the unavailable historical24-file manifest. No prior worktree/artifact, DSP,
engine pin, project/preset layout, modulation matrix or external protocol changed.
Host GO; actual target link, runtime/stack measurement and physical audition remain
separate gates. No merge, flash, release or future feature implementation.
