# Owner-approved scientist HOME — isolated prototype

Date: 2026-12-13. Parent .7 `9a969c19ff8f369a27bfc7fb068651c59f62f57e`.
Branch: `experiment/coffee-grains-scientist-home`. Independent of the ongoing
.8 editor-size experiment at d0b09f08fa675b4aa54207e008d7b767e39cee74.
No merge, push, flashing, release or Alpha1A operation. Default gate OFF.

## Approved behavior and source findings

Keep startup illustration unchanged. After the existing splash, normal HOME
shows the original four scientist sprites,2×2, each driven independently from
its channel's existing audio publication. Reuse original12 frames (idle/active/
energetic per scientist), palette, glyphs, coordinates, cached redraw and50ms
HOME_LEVEL_FRAME_MS mechanism. Preserve tempo/transport/selected-channel/battery,
16-step footer and HOME input/navigation. No new artwork or audio analysis.

Two overrides exist:
- ui_draw.c:1798: FELUCCA_TARGET_T3 replaces normal HOME with rotating diagnostics.
- home_scientists.c:39: native laboratory palette10 substitutes parameter-model
  graphics for scientist_sprite. Those models are not actual grain activity.

Prototype gate FELUCCA_SCIENTIST_HOME defaults0 and requires HOME_ART1 in the
builder when explicitly enabled. Enabled mode bypasses both overrides on HOME.
Disabled mode preserves existing target input flags and native rendering/code.
main.c:126 starts ui.home=1 and the existing splash completion releases drawing;
startup timing, illustration and boot/calibration safety paths are untouched.

Diagnostics remain compiled and measured through the existing T2/T3 machinery.
Dedicated prototype path: HOME held -> SYSTEM -> INFO -> OCT+ DIAGNOSTICS.
OCT− returns to the original INFO; HOME closes the menu normally. Existing
INFO content is preserved. Diagnostic mode reuses internal ui.menu value4;
no new musical parameter, setting or persistent field is introduced. T3 keeps
its existing 500ms display pacing/three auto-rotating pages and unavailable/
stale/invalid formatting. It is not replaced by fabricated successful values.
The header/foot and ordinary keys on normal HOME retain their previous handlers.
The original neutral K1–K4 rings/-- presentation is intentionally unchanged.

No change to home_levels.h, fx.c, audio.c, CPU2, timing instrumentation, ownership,
DSP, presets, samples, modulation, storage, editor or transport. Existing level
measurement calls in fx.c:898,935,1041 accumulate per-part output; publication
fx.c:1209 remains C0 after join. No new ISR processing or new hardware timer.
Renderer continues consuming independent per-channel words in foreground.
Existing ANIM OFF preference still produces static intensity poses; enabled
animation uses the existing per-channel phase logic. Leaving HOME invalidates
the visual cache, not the sound or runtime. Shared effects' residual output is
not falsely assigned to a source channel by a new meter.

## Host evidence

Reproduce with existing count119 generated headers/engine:

```sh
python3 tools/home/qualify_prototype.py --out /tmp/CG-scientist-home-NEW
python3 tools/home/captures.py --evidence /tmp/CG-scientist-home-NEW \
  --out /tmp/CG-scientist-home-visuals-NEW
python3 tools/home/analyze_sprite_storage.py
```

59 enabled checks and5 parent/off checks pass with ASan/UBSan and no sanitizer
exclusions. Cases include individual CH1–CH4 energetic states, all three poses,
active animation cycling,49ms no-update and50ms acceptance, unchanged footer
while poses change, selected-channel/transport state, MIXER navigation/return,
INFO diagnostic entry, unavailable telemetry, OCT−return and normal HOME return.
Activity values are injected into existing publications: captures use actual
renderer code, but they are NOT physical audio/LCD/stack/deadline evidence.
The harness uses the existing UI stub/include prefix rather than executing the
unrelated historical full UI test suite. No DSP suite is claimed run here.

Strict implicit-declaration preflight fails on parent and candidate with the
same two inherited symbols graph_wheel/graph_fm6. They are recorded for each
profile before the native build permits those warnings. This does not disable
ASan/UBSan or classify unrelated warnings as safe. No graph warning fix is mixed
into the prototype. Two early harness-development runs were superseded: one
failed this inherited warning gate, another failed a Python Path/string filter.
Only the final reviewed run supplies the results below.

Default-off native .text/.rodata/.data are byte-identical to parent; BSS sizes
and idle renderer captures match. Enabled common resource fixture versus off:

|Native section|Delta|
|---|---:|
|text|−292 B|
|rodata|0 B|
|data|0 B|
|BSS|0 B|
|POOL|0 B|

These are measured native linked sizes using the SAME resource main, not the
larger enabled test main. They are not PI32V2 predictions. Both native links
retain HOME_SPRITE_DATA29571 B, PALETTE512 B, OFFSETS52 B; scientist_home44 B.
The common fixture covers menu/diagnostic flow and scientist draws without
rendering audio. No persistent state is added by source; compiler retention
on the actual target still needs measurement. Native plain frame evidence:
scientist_sprite80->56 B; draw_scientists_home80->80; draw_menu240->256;
ui_draw240->240. Inlining can remove standalone frame records. These are compiler
frames, not call-stack high-water or target safety measurements.

Private actual-renderer screenshots are outside Git at the reviewed evidence
location. Captures are decoded as LCD-bus BIG-ENDIAN RGB565 (as existing tools),
not host uint16 byte order. The early little-endian preview was superseded and
is not the review artifact. No art/capture redistribution approval is inferred.

## Resource assessment BEFORE target integration

Original source asset layout:29571 stream +512 palette +52 offsets =30135 B.
This is not automatically30135 B incremental flash: both native profiles retain
those arrays already. Actual .5a FM1 retention remains UNKNOWN in this workspace.
Do not infer target retention from host, source declarations or missing symbol
names alone. Need existing exact .5a ELF/BIN symbol and byte-pattern evidence,
then matched disabled/enabled full OTA1 links for actual delta and layout.

`tools/home/target_sprite_inventory.py` reads ONLY existing private archiveA,
verifies its checksum and known .5a application hash, extracts ELF/BIN privately,
prints relevant linked symbols and exact sprite/palette/offset byte-pattern
occurrences. It also verifies the source header hash. It does not rebuild or
use a previous /tmp directory. Transfer/run it privately in Codespaces:

```sh
export JIELI_TOOLCHAIN="$HOME/.jieli/toolchain"
python3 /workspaces/target_sprite_inventory.py \
  --repo /workspaces/coffee-grains-preview
```

No target toolchain or private .5a ELF was inspected locally. Therefore the
owner's actual linked-cost gate is NOT YET COMPLETE. Target integration remains
NO-GO until these measurements and a full-profile prototype link are reviewed.
Planning ceiling remains556592 B; measured external current556164 leaves428 B.
Physical application margin25400 B is not an automatic planning allowance.
Do not remove features, samples/art or change partitions to fit the UI.

Lossless compact encoding investigation (not installed):
- Canonicalize identical RGB565 palette entries (256 indices ->175 unique words)
  and use optimal packets in the EXISTING RLE format. All12 decoded RGB565 frames
  compare exactly to originals. Data350+52+26591 =26993 B,3142 B fewer source
  asset bytes. Decoder format/work buffers unchanged; no source art modified.
  This is measured encoded-data reduction, NOT measured target savings.
- Simple idle+pose span deltas total32872 B, worse than original; rejected.
- Generic zlib stream reference26921 B excludes palette/decoder/buffers and
  is not adopted. No speculative decoder or lossy quantization is installed.

For later target A/B ONLY after review: same full .5a/.7 feature flags as existing
OTA1 qualification, plus FELUCCA_SCIENTIST_HOME=0 vs1, HOME_ART=1, NATIVE_LAB=1,
T2=1,T3=1. Build system recognizes the new gate; T3 is retained, not compiled out.
Compare app/RAM/POOL/NOINIT/RAM sections, all asset objects and renderer symbols,
headers, linked feature dispatch, loader/MMIO/RAM/C1 validators, IRQ/CPU2 state,
actual stack and LCD/DMA/foreground traffic. Keep actual target warnings and all
binary differences visible. Existing .8 savings cannot be assumed or silently
merged into the HOME budget. No such target build is run by this checkpoint.

## Decision and open review

GO for private visual review and read-only target-retention evidence collection.
NO-GO for default enablement, integration, physical installation or resource-fit
claims. Preserve Alpha1A and its verified package. The existing saved alternate
HOME-view setting is not overwritten; original scientist rendering takes HOME
precedence. Remaining menu wording/alternate-view exposure is later UI polish,
not permission to erase persisted preferences or remove functions.
