# GRAINSTORM ALPHA A2 — foreground control and FM1 pages

Host-qualified on 2026-12-06. Parent: `d37be71892a4a3ff7f36244d25ed688dce45533e`.
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Branch: `feat/grainstorm-alpha-a2`. The containing commit is the A2 checkpoint.
FM1 compilation, flash fit, physical readability, stack high-water and audio
deadline qualification are **not established by this report**.

## Scope and compatibility

A2 makes the existing A1 event runtime accessible; it does not change A1's
musical generation, allocator policy, ownership, DSP or lifecycle algorithms.
The existing `FELUCCA_GRAINSTORM_ALPHA` compile gate controls the entire addition
and still defaults to zero. No automatic PLAY, seed change, persistent field,
parameter ID, editor command, modulation route or flash geometry was added.
Configuration is volatile performance state and is not saved with a project.

The original 24-file manifest is unavailable. Verification is limited to the
accessible separate worktrees and the saved H13 HEAD/index fingerprint; no
claim is made about those original 24 fingerprints. The result JSON records
the clean, unchanged A1, T1/T2/T3, PB-M1/PB-O1 and F1 worktrees. No files in
those trees or `/workspace/Felucca` were edited.

## Command protocol and memory ownership

`grainstorm_mailbox.h` implements a single-foreground-producer/single-CPU0-
consumer mailbox. Neither the mailbox nor A1 control state is accessed by C1.
Foreground owns the complete desired configuration and pending PLAY intent.
CPU0 owns the runtime. Only `g2_consume()` calls `ga_configure`, `ga_play` and
`ga_stop`; A2 never calls `ga_seed`.

In `mix_block`, consumption precedes `GA_BLOCK`/events, after the previous
block's successful completion or existing fallback reconciliation. Current
render completion and the existing join precede `OW_POLL`, `GA_AFTER`, then
`g2_publish`. The existing CPU2 scheduling and barrier code is unchanged.
Foreground reads only an immutable published status packet, never live `ga`
or ownership structures.

### Configuration and PLAY slot

The 24-byte packet contains the entire 16-byte A1 configuration, PLAY intent
and a STOP epoch. Producer writes the payload, compiler barrier, then sets
`ready`. Consumer observes `ready`, barrier, copies the entire packet locally,
barrier, then clears `ready`. Until clear, foreground cannot overwrite it.
Only one packet is consumed per event boundary. Full configuration validation
is the existing A1 validator; invalid packets do not partially configure or
PLAY. Invalid PLAY values and mismatched epochs are discarded.

While a slot is occupied, newer knob changes coalesce in foreground-owned
desired state; a later foreground pass publishes the newest complete version.
No queue grows, no retries spin, and no allocation occurs. Configuration-only
edits do not imply PLAY. Boot only initializes foreground defaults when first
polled; it does not publish a command.

### Reliable STOP and ordering

STOP has an independent `stop_req`/`stop_ack` toggle handshake. Foreground
clears its pending PLAY, retains its desired configuration for later resend,
and toggles the request only if the previous STOP is acknowledged. Repeated
STOPs while outstanding coalesce. Configuration publication is forbidden
until acknowledgement.

Consumer prioritizes an outstanding STOP: discard the old slot, barrier,
acknowledge its epoch, then return STOP to the runtime. Acknowledgement cannot
precede discarding the old packet, so epoch reuse cannot resurrect old PLAY.
The toggle does not use a wrapping sequence-number comparison. Later explicit
PLAY is a new intent and may be sent after STOP acknowledgement; an earlier
unconsumed PLAY is cancelled. Config traffic cannot overwrite STOP.

Linearization occurs at packet publication/claim and STOP consumption. STOP is
asynchronous: a command already claimed before STOP publication may complete
first. It is not a promise of stopping at the foreground store instruction.
On target, foreground cannot execute concurrently inside its own CPU0 audio
interrupt. The host two-thread proof also exercises the stronger overlapping
publication case. STOP acknowledgement means consumed, **not drain complete**.

### Read-only status

An independent request/ready handshake transfers one immutable 48-byte status:
applied configuration, exact A1 state, ownership lifecycle state, cumulative
failure/attempt/admission counts, timestamp, saturating snapshot serial and
STOP acknowledgement. Publication occurs only on request with no unread
packet. Foreground polls on all pages at at most 10 Hz. Unsigned time
subtraction handles normal 32-bit timer wrap; no serial ordering is required.
Serial saturation does not invalidate packet coherence.

Status is the **last confirmed** state. WAIT means no snapshot, STALE means
its timestamp is older than one second, INVALID means an invalid state code.
A transient FAULT may fall between samples; the cumulative FAULTS count
remains visible. UI desired values never get overwritten by old status.
CONFIG APPLIED requires fieldwise equality with confirmed configuration and no
local or published pending update. STOP PENDING uses the current handshake,
not an old snapshot's epoch, avoiding a misleading display after toggle reuse.

Target flags use aligned volatile 32-bit SRAM access and compiler memory
barriers, following the existing same-CPU0 interrupt/foreground architecture.
They are not a portable multicore C API. Host concurrency tests substitute
lock-free C11 atomics on handshake fields and exercise real non-atomic payload
handoffs under ASan/UBSan and ThreadSanitizer. Target disassembly and platform
ordering remain target qualification items. No locks, IRQ masking, busy waits
or additional cross-core synchronization were introduced.

## FM1 controls and persistent performance

The existing ARP-family navigation now cycles ARP, ARP2, STORM, STORM LINKS 1,
STORM LINKS 2. Pages are appended to the page table, preserving old indices.
Existing SELECT navigation, remembered positions, keyboard, menu, modifiers,
track selection and tempo priority remain in their normal handlers.

| Page | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| STORM | right PLAY / left STOP | ENERGY 0–127 | participation mask 0–15 | generated-note duration |
| STORM LINKS 1 | G1 target | G1 probability 0–127 | G2 target | G2 probability 0–127 |
| STORM LINKS 2 | G3 target | G3 probability 0–127 | G4 target | G4 probability 0–127 |

Targets display 1–4, corresponding to A1's internal 0–3. Links are directional,
not reciprocal switches. Participation is displayed as four track digits or
dashes; e.g. `-2-4` selects tracks 2 and 4, `----` selects none. Duration uses
10 ms encoder steps and is bounded to one control block through 4000 ms;
its display rounds the stored frame duration up to milliseconds. Defaults
match A1: mask 15, ENERGY 64, quarter-second duration, targets 2/3/4/1 and
probabilities 64. The physical PLAY button still operates the existing
sequencer transport; it was not reassigned to STORM.

The page displays IDLE, STARTING, PLAYING, DRAINING, BLOCKED or FAULT from
confirmed runtime status. A PLAY request is never displayed as PLAYING by
itself. The normal header remains live (transport, selected track, tempo and
safety messages). Thirteen compact rows below the 24-pixel header finish at
y220 within 240×240. Body refresh is at most 10 Hz, or immediately after an
edit; the normal header and message expiry continue every UI draw. Drawing,
formatting and LCD synchronization occur only in foreground.

Leaving the page does not stop/reset/reseed the runtime, clear accepted
ownership, or pause generated-note timers. The foreground status poll runs on
every page. Real encoder parameter editing and live MIDI remain available
while PLAYING, as do track selection and all four GRAIN tracks.

### Unchanged A1 restrictions

* PLAY requires quiescence, all four tracks configured/requested as GRAIN,
  ARP and ARP HOLD off, valid voice modes and no pending input/sequence/chain.
  A participation mask does not relax the all-GRAIN requirement.
* Continuous GRAIN parameter edits are supported. Engine reassignment and
  voice-mode changes during OWNED are not newly authorized. Existing lifecycle
  validation initiates/requires drain; the page warns STOP BEFORE CHANGE.
* STOP closes STORM and releases its logical owners only. LIVE/SEQ ownership,
  sustain and downstream effect tails are preserved. DRAIN may persist while
  unrelated owners remain. Restore an incompatible voice mode or use existing
  panic/reset recovery if the established lifecycle requires it; no forced
  unsafe release was added.
* STOP acknowledgement is not IDLE. Wait for confirmed IDLE before changing
  restricted configuration or retrying activation. A failed PLAY can report
  BLOCKED; there is no automatic retry/restart when the domain becomes valid.

## Fresh host qualification

Machine-readable evidence: `grainstorm-alpha-a2-results.json`, including source
hashes, generated-header hashes, complete paired PCM/state records, CPU2 case
outputs, executable section identities, native stack frames and raw log
archive hash. The archive is also retained under
`/workspace/artifacts/grainstorm-alpha-a2/host-evidence.tar.gz`.

| Gate | Fresh result |
|---|---|
| A2 actual UI/allocator/capacity integration | 479,490 checks; deterministic replay |
| Standalone mailbox, strict ASan/UBSan | 100,000 STOP cycles + 100,000 concurrent edits |
| Mailbox ThreadSanitizer | PASS |
| 240×240 actual UI captures | 12 bounded RGB565 captures, repeated hashes identical |
| A2 actual joined CPU2/fallback | 48 histories across four modes, three splits and four failure paths; exact replay |
| A1 runtime | 133,523,925 checks, 16,384 randomized blocks; replay `b9a7a9fd79f7d8d0` |
| A1 strict controls | 1,856 checks |
| A1 CPU2 | 48 histories and replay |
| Frozen exact-parent compatibility | 96 paired PCM/RNG/grain/admission/state comparisons identical |
| T1 | 18,412,832 caller + 738,596 lifecycle checks; 112 CPU2 histories; wet tails |
| T2 | 16,258,904 strict helper checks; actual HAL ten repetitions; 96 paired captures |
| T3 | 100,000 concurrent coherent snapshots + 100,000 actual capture pairs; TSAN PASS; actual IRQ hook/UI/CPU2 |
| Matrix | 1,735,962 strict checks + 573 editor checks; browser 30-ID parity; 29 dualcore scenes identical |
| Default-off | full firmware TU assembly identical in ordinary and FOUNDATION profiles; matched linked native code/data/BSS identical |
| HAL register-access validator | PASS |

Integration covers actual encoder dispatch and MIDI input, all single-track
mask bits and zero, all four directional target/probability controls, real
parameter editing and timer expiry while away from STORM, return without
ticket/RNG/time restart, 288-component capacity pressure, a 200-edit burst
followed by STOP, retained unrelated LIVE/SEQ ownership, required releases,
unsupported modes/engines, stale/invalid snapshots and all six state labels.
No new regression was found.

The 24 historical golden PCM fixtures still require an unavailable historical
sample header (`8444552c1f812cbceff91fc9b94dac7fdccfced5674eab7275e964cd1da4eea8`).
Available input is `d11d8b94409b3403a9d315063458e9cd83843a9c9c5f5776302043d7db228829`;
the inherited mismatch also exists on exact parent and goldens were not
rewritten. Paired parent/candidate comparisons use identical input and pass.
Standalone GRAIN-only `ui_test.c` main also retains its inherited `fop_op`
profile declaration failure; focused actual-UI inclusions pass. Whole legacy
render sanitizer tests retain the established signed-overflow/shift exclusions;
new standalone mailbox and existing measurement helpers use strict sanitizers
without those numerical exclusions. This is not a claim that all historical
DSP arithmetic is UBSan-clean.

## Native resources and bounds

Matched native `cc -Os` whole-UI executables, A2 enabled versus A1 enabled:
text +2608 B, rodata +416 B, relocation-readonly data +96 B, data +0 B,
linked BSS +192 B. Explicit state is 92-byte mailbox + 84-byte foreground
state + 4-byte serial + 4-byte UI refresh timestamp = 184 B; the difference is
link alignment. No grain/voice/track state or engine reservation grows.

Compiler frame estimates: `mix_block` 272→288 B, `ui_input` 208→224 B,
`ui_draw_page` 240→240 B, `g2_line` 16 B and `g2_number` 8 B. These are native
compiler frames, not target stack high-water or a complete call-chain bound.

Full-render benchmark medians (ns/stereo frame, five interleaved repetitions):

| Tracks / A1 runtime active | A1 | A2 |
|---|---:|---:|
| 1 / no | 132.296 | 132.346 |
| 1 / yes | 260.088 | 258.347 |
| 4 / no | 247.354 | 242.381 |
| 4 / yes | 356.591 | 356.776 |

The benchmark includes foreground polling and a complete configuration
republication every 128 blocks, but not LCD drawing. PCM and runtime
admission/attempt signatures match in every pair. Small negative deltas are
host noise, not evidence of a speedup or an FM1 performance guarantee.

Per block, added consumer work is one bounded slot inspection/copy and at
most one existing configuration validation plus command call. Status adds
one fixed-size copy only when requested. A1's bounded lifecycle/ownership
scans are unchanged; A2 does not duplicate them. UI work is 13 rows of bounded
24-byte strings; number formatting is bounded by ten digits. There is no
queue traversal, capacity-dependent retry, heap allocation, new decoder work
or per-grain work. LCD latency, target frame costs and IRQ deadline remain
hardware qualification items.

## Reproduction

Use a clean detached exact-parent tree and the pinned engine in each tree.
Populate both `build/gen` directories using the project's supported generation
procedure; record header hashes. To repeat these exact paired runs, use the
same generated headers listed in the result JSON. Do not regenerate historical
goldens from different inputs. Output directories below must not already exist.

```sh
python tests/run_grainstorm_a2.py --parent-tree /workspace/work/grainstorm-alpha-a1 --out /tmp/repro-a2
python tests/run_grainstorm_a2_cpu2.py --out /tmp/repro-a2-cpu2
python tests/run_grainstorm_a2_bench.py --parent-tree /workspace/work/grainstorm-alpha-a1 --out /tmp/repro-a2-bench
python tests/run_grainstorm_alpha.py --parent-tree /workspace/work/grainstorm-controlled-t3 --out /tmp/repro-a1
python tests/run_grainstorm_t1.py --baseline-tree /workspace/work/grainstorm-t1-base --out /tmp/repro-t1
python tests/run_grainstorm_t2.py --parent-tree /workspace/work/grainstorm-controlled-t1 --t1-results /tmp/repro-t1 --out /tmp/repro-t2
python tests/run_grainstorm_t3.py --parent-tree /workspace/work/grainstorm-controlled-t2-fix --t2-results /tmp/repro-t2 --out /tmp/repro-t3
python tests/run_grain_mod_dest.py --out /tmp/repro-matrix
```

## Target follow-up — commands, not completed builds

No JieLi compiler is available in this environment. With the existing supported
SDK/compiler installed, engineering C OTA0 uses the unchanged compact wrapper:

```sh
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 FELUCCA_SIZE=1 ./build_coffee_grains.sh
```

For default-off comparison build in a separate clean tree with
`FELUCCA_GRAINSTORM_ALPHA=0` and otherwise identical settings. ALPHA already
enables its required existing ownership gates through `tools/build.py`; do not
enable the injected T1 test caller concurrently.

An editor/OTA1 attempt must preserve the compact feature settings, using
`build.sh` directly because the compact wrapper hardcodes OTA0:

```sh
FELUCCA_SLICE=0 FELUCCA_ICONS=0 FELUCCA_CDC=0 FELUCCA_UAC=0 \
FELUCCA_CPU2=1 FELUCCA_OTA=1 FELUCCA_FLASH=1 FELUCCA_FACTORY_22K=1 \
FELUCCA_BOOT_ART=1 FELUCCA_HOME_ART=1 FELUCCA_GRAINSTORM_ALPHA=1 \
FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 FELUCCA_SIZE=1 ./build.sh
```

Neither OTA1 fit nor OTA0 fit is claimed. Preserve rollback firmware and
verified installation/recovery prerequisites before any hardware test; this
checkpoint does not authorize or perform installation. Target acceptance still
requires compile/link/HAL checks, warnings and section/pool accounting, physical
stack evidence, CPU2 synchronization validation, and measured callback load
including foreground LCD activity. Existing full-IRQ bounds remain invalid
without the previously required defensible omitted-overhead calibration.

## Changed-file inventory

* `firmware/src/grainstorm_mailbox.h`: bounded command/status handshakes.
* `firmware/src/grainstorm_control.h`: serialized A1 runtime adapter.
* `firmware/src/ui_grainstorm.c`: foreground controls and display fields.
* `firmware/src/fx.c`, `ownership_shadow.h`, `seq.c`: gated boundary hooks/include.
* `firmware/src/params.c`: append-only internal pages/graphs, no musical IDs.
* `firmware/src/ui.c`, `ui_input.c`, `ui_draw.c`: gated UI dispatch/readout.
* `tests/grainstorm_mailbox_test.c`, `grainstorm_a2_test.c`: focused proofs.
* `tests/run_grainstorm_a2.py`, `run_grainstorm_a2_cpu2.py`,
  `run_grainstorm_a2_bench.py`: reproducible qualification and measurement.
* `docs/grainstorm-alpha-a2.md`, `grainstorm-alpha-a2-results.json`: report/evidence.

A1, T3, PB-M1 and PB-O1 remain independent checkpoints. No merge, firmware
release or hardware operation was performed.
