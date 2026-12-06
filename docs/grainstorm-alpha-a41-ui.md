# GRAINSTORM ALPHA A4.1 — graphical FM1 performance UI

Parent: `e6bb743ab531d6b0b20aa76834c3667a362884a0`.
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Branch: `feat/grainstorm-alpha-a41-ui`. Qualified on 2026-12-06.
The containing commit is the UI checkpoint. No target build or physical LCD
qualification was performed here.

## Flicker cause and correction

A2's `ui_draw_page()` called `lcd_fill(0,24,240,216,T_BG)` on each 100 ms body
refresh, then prepared thirteen text rows, blitted them individually, and
explicitly called `lcd_sync()` after every row. `lcd_fill()` writes to the
physical panel, not a backbuffer. In `lcd.c`, its window/data transactions wait
for previous transfers; therefore the blank body is visible before the rows
are progressively restored. The header had its own separate cached lifecycle.
The 100 ms gate limited how often this clear/repaint flash happened; it did not
make the updates atomic or prevent the flash.

Existing `draw_graph()` and `glo_card()` compose a complete canvas region before
`cv_blit()`, with signatures/content caches suppressing unchanged transfers.
The grain grid similarly caches cells, although its forced-entry fill is not
needed for these self-contained STORM regions. A4.1 follows the composed-canvas
pattern: the body is completely covered by two finished regions, 240×124 at
(0,24) and 240×92 at (0,148), reusing the existing 240×124 canvas and its DMA
buffer synchronization. No new framebuffer, bitmap or display driver is added.
There is no physical pre-clear and no explicit per-row synchronization.

The performance cache compares complete desired configuration fields, page,
confirmed state/freshness, command state and applied/pending status. Snapshot
serial/age alone never animates the performance diagram. INFO additionally
tracks serial and 100 ms age increments because it displays diagnostic age and
counters. Normal `ui.force` repaint requests (entry, overlays, theme changes and
edits) remain honored. Edits render immediately without a new refresh-rate gate.
The shared header retains its independent signature/update lifecycle.

Measured actual-host LCD stubs, in the same changed-configuration scene:

| Observation | A2 parent | A4.1 |
|---|---:|---:|
| Initial/forced edit blits, including header | 14 | 3 |
| Unchanged page after 101 ms, blits | 13 | 0 |
| Changed-body direct `lcd_fill` calls | 1 | 0 |
| Explicit/canvas-prepare sync calls on edit | 27 | 3 |
| Idle clear/repaint flash pixels | 7,974 | 0 |
| Edit clear/repaint flash pixels | 7,881 | 0 |
| Edit blit pixels (excluding A2's pre-clear) | 49,440 | 57,600 |
| Edit total pixel writes, including pre-clear | 101,280 | 57,600 |

The flash detector records a pixel overwritten with an intermediate value and
then restored within one host frame. The hooks count canvas transfers and
explicit/preparation sync calls; they do not model all HAL-internal SPI waits,
panel scanout or DMA time. Two completed strip transfers are not a full-panel
atomic swap or a VSync guarantee. Physical tearing/flicker must still be checked
on FM1. This fixes the demonstrated clear/repaint cause rather than masking it
with a lower refresh rate.

## Performance and LINK pages

The existing STORM, STORM LINKS 1 and STORM LINKS 2 pages keep their navigation
and encoder mapping. A read-only STORM INFO page is appended to the ARP family;
old page indices are preserved. SELECT/page-family navigation remains in the
existing handlers, and physical PLAY still controls the sequencer transport.

* Four circular nodes G1–G4 use the existing track accent colors. Bright fill
  means selected by the desired participation mask; muted fill means excluded.
* Arrowheads identify configured directional targets. Positive probability
  uses a solid connection; zero probability uses a dashed/dim connection.
  Positive links with either endpoint excluded remain dim. Reciprocal links
  use opposite offset lanes. Self-targets use a loop outside the node.
* The central seven-grain motif is static decoration. Neither the nodes nor
  the motif simulate measured grain, note or engine activity.
* The diagram represents the editable configuration. EDIT PENDING versus
  CONFIG APPLIED distinguishes it from the last applied runtime snapshot.
* The upper-right state is confirmed IDLE, STARTING, PLAYING, DRAINING, BLOCKED
  or FAULT. WAIT, STALE and INVALID explicitly represent unavailable evidence.
  Requesting PLAY is never sufficient to display PLAYING.

Bottom controls use existing small-knob arc data, fonts, rounded rectangles and
palette colors. No new firmware image asset is compiled.

| Page | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| STORM | right PLAY / left STOP | ENERGY 0–127 | participation mask 0–15 | generated-note duration |
| LINKS 1 | G1 target | G1 probability | G2 target | G2 probability |
| LINKS 2 | G3 target | G3 probability | G4 target | G4 probability |

Target values display 1–4. Probability displays rounded percent
`(raw*100+63)/127`; the underlying 0–127 value and detent semantics are unchanged.
Duration displays rounded-up milliseconds, preserving A2's frame-based limits
and 10 ms encoder steps. K1's R/L hint means right to request PLAY, left to
request STOP. Its arc reflects confirmed PLAYING, not a requested state.

STORM INFO retains last state, command acknowledgement, configuration status,
age, attempts, accepted count, snapshot serial, ownership lifecycle, restrictions
and cumulative failures. Its knobs do nothing. No new command or diagnostic
transport is introduced.

The shared header adds a compact `S:x` badge only when the gap between the
REC/preset area and transport group is large enough, and no message/layer is
using it. It yields to existing safety messages, REC and tempo layout:
`I` IDLE, `S` STARTING, `P` PLAYING, `D` DRAINING, `B` BLOCKED, `F` FAULT,
`?` WAIT/STALE/INVALID. Detailed availability is on STORM/INFO. The normal header
signature includes this confirmed status so it updates on other pages without
repainting their body. Snapshot cadence and A2's transient-FAULT limitation are
unchanged; cumulative failures remain available on INFO.

Example actual firmware captures (controlled layout snapshots):

![STORM performance](grainstorm-alpha-a41-captures/performance-reciprocal.png)
![Directional LINK page](grainstorm-alpha-a41-captures/links-1-reciprocal.png)
![Second LINK page](grainstorm-alpha-a41-captures/links-2-reciprocal.png)
![Read-only diagnostics](grainstorm-alpha-a41-captures/info-reciprocal.png)

## Musical and concurrency contract

`grainstorm_mailbox.h`, `grainstorm_control.h`, `grainstorm_alpha.h`, `fx.c`,
ownership, allocation, CPU2, DSP, modulation, storage, editor and build logic are
byte-identical to parent. Only foreground UI code and the internal page/graph
list change. The existing ALPHA gate still defaults to zero. No new flag,
parameter ID, persistent field, automatic PLAY or asynchronous runtime call is
introduced.

Page lifetime does not own musical runtime, timers or accepted notes. Leaving
STORM, editing an ordinary GRAIN parameter, selecting another track and returning
do not stop/reseed/restart it. A2's STOP handshake, required releases and drain
are untouched. All four tracks must still be GRAIN for activation, regardless
of participation. Existing quiescence, ARP/HOLD, engine and voice-mode restrictions
remain: STOP and wait for confirmed IDLE before restricted changes. DRAIN must
preserve unrelated LIVE/SEQ owners, sustain and downstream effects; no forced
release or bypass was added.

## Qualification and captures

`grainstorm-alpha-a41-results.json` records final source hashes, raw outputs,
section identities, stack frames, timings and evidence archive checksum.
The reproducing runners write all outputs outside the source tree.

* Actual UI/allocator A2 tests are included unchanged in the new rendering
  harness: 479,467 checks, including mailbox/deferred commands, all directional
  controls, real parameter editing away from STORM, full component capacity,
  STOP/configuration bursts, unrelated owners and unsupported transitions.
* Combined A4.1 harness: 493,882 checks, 256 rapid immediate redraws, coherent
  captures/replay, state changes without forced refresh, page/INFO transitions,
  retained runtime and read-only INFO. These counts are recorded by the final
  executable; they are not historical counts from an interrupted run.
* UI-only strict ASan/UBSan: 576 scenes, all 16 masks × four pages × nine
  status/availability cases, extreme controls/counters and clock wrap. No
  signed-overflow/shift exclusions in this UI-only qualification.
* Actual-parent clear/repaint instrumentation reproduces the A2 problem and
  confirms the new transfer pattern, canvas/text bounds and zero pre-clear.
* Forty actual 240×240 firmware-rendered RGB565 captures, replayed with identical
  hashes. PNGs in `grainstorm-alpha-a41-captures/` decode those bytes with the
  panel's byte order. They are documentation only, not firmware bitmap assets.
  Controlled snapshots exercise all statuses (including invalid/unavailable
  evidence), counter maxima, participation, disabled/self/directional links and
  positive-probability reciprocal links. They are layout fixtures, not physical
  telemetry or proof of acoustic activity.
* Fresh A1: 133,523,925 functional checks, 1,856 strict controls, 48 CPU2
  histories/replay and 96 paired PCM/RNG/grain/admission/state captures pass.
* Fresh A2 CPU2: 48 packet/STOP/status histories across modes, splits and
  successful/failed/fallback joins, with exact deterministic replay.
* Fresh matrix: 1,735,962 strict checks, 573 editor checks, browser 30-ID parity,
  and 29 dualcore scenes with zero differences.
* Fresh A2 mailbox strict/concurrent/TSAN and whole-firmware default-off TU
  identity gates pass. Final matched native default-off code, rodata, data and
  BSS identity against exact A2 parent passes. HAL validation passes.

A1's paired comparisons use identical generated inputs. The known historical
24-golden mismatch remains tied to the unavailable historical sample header;
these goldens were not rewritten. Existing GRAIN-only standalone UI-test main
and target `ui_graph.c` declaration warnings are not repaired. Whole legacy DSP
integration sanitizer runs retain their existing signed-overflow/shift exclusions;
the new UI-only strict gate has neither exclusion. No new regression is known.
T1/T2/T3 sources are unchanged; their earlier qualification is retained, not
misreported as an additional fresh full-suite run in this UI slice.

## Resources and target risk

Matched native `cc -Os`, enabled A4.1 versus enabled A2:

* Text: +2976 B; rodata: +64 B; relocation-readonly data:
  +64 B; data: 0 B; linked BSS: +32 B.
* A 32-byte foreground cache replaces A2's 4-byte refresh timestamp: explicit
  net +28 B. Linked alignment accounts for the BSS difference. No audio,
  grain/voice/track state, engine-pool reservation or canvas allocation grows.
* Native compiler frames: header 232 B unchanged, `ui_draw_page` 240 B
  unchanged, `ui_input` 224 B unchanged, `mix_block` 288 B unchanged. New
  out-of-line `g2_draw` is 288 B on the foreground call path. This adds a
  frame, not an audio-thread frame. Compiler estimates are not stack high-water
  measurements or a complete target stack bound.
* Native foreground benchmark medians: A2 idle 333.097 µs, A4.1 idle 0.763 µs; forced edit A2 362.039 µs, A4.1 339.681 µs (seven interleaved pairs after compilation completed). Raw interleaved samples
  are retained, including the noisier concurrent-build run. Native LCD stubs
  do not measure SPI bandwidth, target UI latency or FM1 callback performance.

At most two body regions, four nodes, four links and four knob cards are drawn
per changed performance frame. A disabled line uses four bounded dashes; a
self-loop is bounded. INFO has fourteen bounded text rows. There is no render
queue, dynamic allocation, unbounded retry, new timer, extra decoder traversal
or audio-thread drawing. The existing canvas synchronization remains mandatory
before buffer reuse.

User-supplied A2 OTA0 target evidence: 577,700 B application, 3,864 B XIP margin,
52,072 B static RAM and 333,096 B engine pool. Those are **parent measurements**.
The native code delta is below that byte margin but is not a target size
prediction: pi32 code generation, inlining and linker retention differ. This is
a deliberately small, asset-free replacement that plausibly warrants a target
link attempt; target fit is still a release/hardware-test blocker. Do not
subtract native bytes to claim remaining FM1 headroom. There is no working
JieLi toolchain locally, and no target fit or performance qualification is
claimed. The separately reported OTA1 overflow of 21,072 B remains untouched.

In an existing supported FM1 SDK/toolchain environment, isolated OTA0 attempt:

```sh
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 FELUCCA_SIZE=1 ./build_coffee_grains.sh
```

Keep the same flags as the parent comparison. Record link/validation/warnings,
application and pool/RAM headroom, actual UI stack, and dense four-track callback
load while editing. Physically check stable idle display, rapid turns, page and
menu transitions, message priority and real LCD tearing/latency. Do not install
without the verified rollback/recovery workflow. No flashing is authorized here.

## Reproduction

Use a clean detached exact A2 parent and its pinned engine, with identical
`build/gen` headers (hashes are retained in A2 evidence). No golden regeneration:

```sh
python tests/run_grainstorm_a41.py --parent-tree /workspace/work/grainstorm-alpha-a2 --out /tmp/repro-a41
python tests/run_grainstorm_a41_strict.py --out /tmp/repro-a41-strict
python tests/run_grainstorm_a41_bench.py --parent-tree /workspace/work/grainstorm-alpha-a2 --out /tmp/repro-a41-bench
python tests/run_grainstorm_a2.py --parent-tree /workspace/work/grainstorm-alpha-a1 --out /tmp/repro-a2
python tests/run_grainstorm_a2_cpu2.py --out /tmp/repro-a2-cpu2
python tests/run_grainstorm_alpha.py --parent-tree /workspace/work/grainstorm-controlled-t3 --out /tmp/repro-a1
python tests/run_grain_mod_dest.py --out /tmp/repro-matrix
```

The standalone mailbox test is unchanged from A2 and can also be compiled with
strict ASan/UBSan or ThreadSanitizer as recorded in its runner. The final A4.1
runner includes the full A2 UI integration test, using its current assertion
count rather than requiring identical counts from an obsolete drawing path.

## Changed files and safety

* `firmware/src/ui_grainstorm_draw.c`: composed graphical regions and cache.
* `firmware/src/ui_grainstorm.c`: foreground status naming and INFO content;
  INFO knobs ignored, other command edits unchanged.
* `firmware/src/ui_draw.c`: graphical dispatch and conditional header badge.
* `firmware/src/params.c`: append-only private INFO graph/page, no musical IDs.
* `tests/grainstorm_a41_test.c`, `run_grainstorm_a41.py`: actual UI capture,
  redraw/LCD instrumentation, A2 lifecycle and exact-parent resource identity.
* `tests/grainstorm_a41_draw_strict.c`, `run_grainstorm_a41_strict.py`: strict
  numerical/bounds scenes without legacy audio exclusions.
* `tests/run_grainstorm_a41_bench.py`: matched foreground timing recipe.
* This report, result JSON and forty documentation PNGs: durable evidence.

Unrelated accessible worktrees, including A1/A2, T3, PB-M1, PB-O1 and H13, are
unchanged; verification is recorded in the result JSON. The original 24-file
manifest remains unavailable and is not claimed verified. No merge, installation,
flash, firmware release, musical feature or unrelated size optimization occurred.
