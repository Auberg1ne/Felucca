# GRAINSTORM PERFORMANCE P1.2 — graphical HOLD integration

Parent `acf7bcf1585a06c2dd87d04f8f0814c5f0de0828`; branch
`feat/grainstorm-performance-p12-hold-ui`; engine
`c46e0086f69bdc26df1cd144dca9e683cc4531dd`.

This is the existing P1.1 runtime exposed through INFO K3, under the existing
**default-off `FELUCCA_GRAINSTORM_HOLD` gate**. No second runtime, hardware timer,
transport, persistent field, musical parameter, framebuffer or firmware image
asset was introduced. HOLD's cache, RNG, rate limits, admission and cancellation
implementation are byte-identical to P1.1.

## Controls and confirmation

| Control | Action |
|---|---|
| INFO K1 left | Existing legacy ARP OFF recovery, unchanged |
| INFO K2 left | Existing legacy ARP HOLD OFF recovery, unchanged; label disambiguates ARP HOLD |
| INFO K3 right | Explicit `gh_request_on()` publication attempt |
| INFO K3 left | Explicit `gh_request_off()` |
| INFO K4 | Reserved, no HOLD/configuration action |
| STORM and LINKS encoders | Original mappings unchanged |

ON is never inferred from an encoder gesture. It still requires the acknowledged
P1.1 command and valid PLAYING/OWNED/all-GRAIN domain. There is no activation on
boot, PLAY or page entry. Repeated pending gestures in the same direction do
nothing; acknowledged repeated ON is P1.1's idempotent ALREADY result, without
reseeding. OFF remains the separate acknowledged seed-clear lane.

If ON returns BUSY, show **HOLD BUSY**, discard that activation intent and do not
retry it. The user must turn right again if still desired. In particular,
OFF → ON before OFF acknowledgment produces BUSY, not a delayed activation.
STOP/panic/project restore cannot revive a deferred foreground intent because
there is no deferred intent or retry mechanism. Existing STOP ordering and
runtime generation validation are unchanged.

Transient ON/OFF/BUSY notices last until two coherent status deliveries, or are
replaced by another explicit gesture. A status packet already waiting when the
gesture occurs may predate it. There can be at most one such unread packet: after
it is consumed, the foreground requests the next immutable C0 publication. That
second packet necessarily follows the gesture's serialized consumer boundary.
This provides a bounded confirmation fence without a new counter, nonce or
transport. At the existing poll cadence it normally takes about 200 ms; audio
or publication stalls leave pending/WAIT/STALE visible rather than guessing.
If the second snapshot still reports a pending command, pending remains visible.
No busy-wait, retry loop, IRQ masking or foreground runtime mutation is added.

## Snapshot and rendering

`g2_publish()` adds one packed 32-bit HOLD word to the existing coherent snapshot
**only when HOLD is compiled in**:

| Bits | Authoritative C0 value |
|---|---|
| 0 | confirmed enabled |
| 1–4 | valid seed mask |
| 5–7 | existing GH result |
| 8 | ON packet pending |
| 9 | OFF request not acknowledged |

Publication remains after existing C1 join/reconciliation, ownership polling and
`ga_after()`. Only CPU0 reads the runtime cache; C1 never owns these fields.
The foreground consumes the existing immutable status packet using its existing
flag/barrier protocol. Renderer functions read only `g2_ui.view` and foreground
notice state, never mutable `gh` runtime state or C1 state. The extension is an
internal snapshot, not an editor/preset/project protocol change.

Main STORM and LINKS show a compact `HOLD n/4` indicator beneath the existing
cloud motif, or OFF / ON... / OFF... / BUSY / REFUSED / STALE / WAIT / LIMIT.
The original top runtime state and STOP/fault priorities remain intact.

INFO distinguishes **STORM HOLD** (confirmed snapshot enabled/count) from
**K3 COMMAND** (pending/result/BUSY). Thus BUSY never silently claims the runtime
is OFF or ON. WAIT/STALE override outdated confirmation. Existing attempts,
accepted, owner and fault diagnostics remain. AGE/SNAPSHOT rows are replaced by
HOLD instructions/state; age still determines freshness and serial stays in the
snapshot. K4 -- documents the reserved control. No simulated engine activity or
per-node seed animation was added.

The persistent shared STORM header is unchanged. HOLD continues independently
of page lifetime; leaving for engine editing neither cancels nor restarts it.
Existing engine/mode/domain restrictions still cause refusal or drain. No
ownership exception or automatic transition bypass was added.

A4.1's existing canvas composition, two completed body blits, LCD synchronization,
fonts and primitives are reused. The cache compares visible HOLD state/count and,
on INFO, the visible counters. Snapshot serial and age alone no longer invalidate
INFO's body. INFO K3 bypasses the generic forced redraw; its visible-state cache
handles command changes and acknowledgments. Other existing controls keep their
established redraw conventions. No periodic refresh limiter conceals flicker.

## Qualification

Machine-readable raw results and input hashes:
[grainstorm-performance-p12-results.json](grainstorm-performance-p12-results.json).

- Actual input/renderer test: **993,294 checks**, exact replay; encoder command
  ordering, repeated gestures, rapid OFF/ON, 128 command/configuration bursts,
  STOP, panic, project and unsupported-mode cancellation, no automatic retry,
  no page-entry activation, navigation/engine edits, K1/K2 recovery and reserved K4.
- Fresh extended coherent-snapshot strict ASan/UBSan and ThreadSanitizer:
  **100,000 STOP-toggle cycles plus 100,000 concurrent edits**; new HOLD payload
  correlated with serial; old pre-gesture packet and two-delivery confirmation.
- Strict UI-only ASan/UBSan: **576 scenes**, all pages, masks, states, HOLD
  results/notices, timer wrap and numerical extremes; no legacy numeric exclusions.
- Ten actual **240×240 firmware RGB565 captures**, independent-directory replay
  with identical SHA256s; canvas text/cell bounds checked. PNGs below derive from
  those bytes. Host rendering is not physical LCD/readability qualification.
- Idle main/INFO body transfers **0**; **1,000 serial-only frames: 0 transfers**.
  A genuine STALE → fresh transition is allowed one legitimate redraw, as are
  real header-message expirations. Transient test notices were explicitly cleared
  before measuring stable idle; their legitimate expiry is not a flicker defect.
- P1.1 actual lifecycle: **16,320,979 checks**, unchanged audible 262,144-block
  soak hash `b6ee59729e931cdf`, 2,265 attempts, exact replay. Strict control 1,964
  checks; HOLD mailbox ASan/UBSan and ThreadSanitizer pass.
- **48 actual CPU2 success/failure/fallback histories plus exact replay** pass.
- **96/96 exact-parent PCM/RNG/grain/admission/decoder signature pairs** pass.
  Active compiled-in/HOLD-OFF playback also matches the parent PCM and legacy
  ownership/RNG/A1 state exactly in the native differential benchmark.
- Complete default-off production TU assembly/data identity passes in ordinary,
  ALPHA, and ALPHA+T2+T3 profiles. Linked native default-off text/rodata/data bytes
  and BSS sizes match the parent.
- Focused T1 18,412,832 checks, ownership lifecycle 738,596; T2 measurement,
  actual HAL and IRQ, T3 concurrent capture/snapshot, short envelope, STUTTER gate,
  filter matrix/transition/frequency response, browser destination parity and
  actual register-access validator all pass.

No new runtime regression was found. Test development exposed an `info` name
collision and two fixture assumptions: a real freshness transition and an
expiring header notice are expected redraws. These were fixed in the new test,
not hidden by changing drawing behavior or weakening idle assertions. An initial
default-off assembly mismatch from rewritten equivalent control flow was resolved
by retaining the exact original preprocessor-disabled code path. Historical
golden-input/sample-header mismatch remains inherited; no goldens were rewritten.
Whole-DSP suites retain their existing overflow/shift exclusions; new snapshot
and UI-only gates have strict sanitizers without those exclusions.

## Native resource and cost evidence

GCC 14.2 x86-64 -Os, matched whole-UI executable including actual input dispatch,
ALPHA=1/HOLD=1 on both parent and candidate:

| Section | P1.1 | P1.2 | Delta |
|---|---:|---:|---:|
| .text |283422|284334|+912 B|
| .rodata |477976|478072|+96 B|
| .data |520|520|0|
| .bss |515592|515624|+32 B|

Native explicit structures: status 48→52 B; mailbox 92→96 B; foreground
84→88 B; graphical cache 32→52 B. Aggregate explicit growth 28 B; linked alignment
accounts for the 32 B BSS delta. Runtime seeds/ledger/grains/pool are unchanged.

Native individual stack frames: `g2_draw` 288→288 B, `edit_param` 128→128 B,
`g2_poll` 16→16 B, `g2_publish` **64→112 B**; HOLD text/count helpers 8 B each.
These are compiler frame estimates, not complete call-chain high-water marks.
The publication-frame increase must be inspected on JieLi and physically measured
before timing/stack qualification is claimed.

Matched native drawing benchmark, five alternating runs, LCD stub:

| Draw | P1.1 median | P1.2 median |
|---|---:|---:|
| idle |785 ns|1044 ns|
| forced edit |226528 ns|243269 ns|

These host results are neither FM1 DMA bandwidth nor audio deadline evidence.
The added C0 work is constant-bounded packing of one word at an existing requested
publication. Foreground does constant notice accounting per delivered packet and
constant four-bit population count; no new audio loops, locks, allocations,
logging, decoder reads, RNG draws or cross-core synchronization are introduced.

Actual supplied P1.1 FM1 HOLD=1 evidence is 579324 B application, 2240 B margin,
52216 B static RAM and 333096 B pool. **P1.2 has not been target-linked here.**
Native bytes cannot be subtracted from that margin. Unlike P1.1's development
build, the K3 foreground command paths are now genuinely reachable. Actual flash,
command retention, g2_publish stack/frame and active HOLD timing require early
JieLi link/disassembly review. OTA1 and physical qualification remain unresolved.
No target toolchain was installed and no features/partitions were removed.

## Captures

![Confirmed STORM](grainstorm-p12-screens/storm-confirmed.png)
![Confirmed INFO](grainstorm-p12-screens/info-confirmed.png)
![Pending](grainstorm-p12-screens/info-pending.png)
![BUSY](grainstorm-p12-screens/info-busy.png)
![Refused](grainstorm-p12-screens/info-refused.png)
![Stale](grainstorm-p12-screens/info-stale.png)

The confirmed 1/4 scene follows actual admitted MIDI input. Three-seed and
stale/extreme scenes use explicit read-only snapshot fixtures fed to the real
firmware renderer; they are not evidence of physical engine activity.

LINKS 1/2 and three-seed captures are in `grainstorm-p12-screens/`; raw RGB565
hashes, source fingerprints and repetition evidence are in the results file.

## Reproduction and target gate

```sh
python tests/run_grainstorm_p12.py --out /tmp/p12-ui
python tests/run_grainstorm_p12_strict.py --out /tmp/p12-strict
python tests/run_grainstorm_p12_compat.py --parent-tree /path/to/clean-p11 --out /tmp/p12-compat
python tests/run_grainstorm_p12_bench.py --parent-tree /path/to/clean-p11 --out /tmp/p12-bench
python tests/run_grainstorm_hold.py --out /tmp/p12-hold
python tests/run_grainstorm_hold_cpu2.py --out /tmp/p12-cpu2
python tests/run_grainstorm_hold_regressions.py --out /tmp/p12-regressions
python tests/run_grainstorm_hold_resources.py --parent-tree /path/to/clean-p11 --out /tmp/p12-resources
```

In the existing supported JieLi environment, use separate clean worktrees for
HOLD=0 and HOLD=1, with the frozen engine pin and the same generated build inputs:

```sh
git fetch origin feat/grainstorm-performance-p12-hold-ui
P12=$(git rev-parse FETCH_HEAD)
for H in 0 1; do
  git worktree add --detach "/workspaces/p12-hold-$H" "$P12"
  (
    cd "/workspaces/p12-hold-$H"
    git submodule update --init --recursive
    test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
    set -o pipefail
    FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD="$H" \
      FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 FELUCCA_SIZE=1 \
      ./build_coffee_grains.sh 2>&1 | tee target-build.log
  )
done
```

The unchanged wrapper supplies compact OTA0, CPU2, factory samples and artwork
flags. Record app/ELF/package hashes, sections, pool, remaining XIP, warnings,
RAM/C1/register validation and disassembly; compare HOLD0 application against the
parent. Verify K3 caller reachability and a single ga_admit, and review target
stack frames. Do not infer fit, stack safety or deadlines from host evidence.
No automatic firmware installation is part of this checkpoint.

## Files and preservation

Firmware changes: `grainstorm_control.h`, `grainstorm_mailbox.h`,
`ui_grainstorm.c`, `ui_grainstorm_draw.c`, `ui_input.c`.
New focused tests/runners: `grainstorm_p12_test.c`,
`grainstorm_p12_snapshot_test.c`, `grainstorm_p12_draw_strict.c`,
`run_grainstorm_p12.py`, `run_grainstorm_p12_compat.py`,
`run_grainstorm_p12_strict.py`, `run_grainstorm_p12_bench.py`.
Documentation: this report, machine-readable results and ten PNG captures.

All 13 available prior-worktree HEAD/status snapshots remain unchanged, including
P1.1 and H13; the available H13 index fingerprint matches. The original 24-file
manifest remains unavailable and is not claimed verified. Existing firmware
artifacts were not overwritten. No DSP, ownership, runtime policy, modulation,
parameter, persistence, editor protocol, partition or UI navigation change.

GO: independently host-qualified P1.2 checkpoint for actual FM1 link/disassembly.
NO-GO: target-fit, stack/deadline or physical display claims before target evidence.
No merge, flashing or firmware release was performed.
