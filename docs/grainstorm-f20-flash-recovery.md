# GRAINSTORM F2.0 — flash recovery architecture audit

Audit parent `599488606f540caab6d3605894f5c4021aeea62a`, branch
`audit/grainstorm-f20-flash-recovery`, engine gitlink
`c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Read-only source investigation; only this report and its evidence index are new.
No firmware, generator, asset, linker, parameter, protocol or test was changed.
No compilation, host qualification replay, toolchain installation or hardware
operation was performed. P1.3's reported 14/14 acceptance is user-supplied physical
functional evidence, not stack, full-IRQ, shedding or OTA1 qualification.

## Decision

**16–32 KiB is a goal, not a demonstrated recovery budget.** Current P1.2 OTA0
has only 364 B of measured headroom. There is no evidence for a safe single
16 KiB deletion, and no evidence that simply removing legacy ARP can recover
that amount. Preserve the musical product, samples, artwork, editor/OTA ambition,
all ownership safeguards and storage geometry.

The safest next slice is **F2.1: capture current target symbols and establish
matched build profiles**, then a single measured foreground-only size-policy or
outlining experiment. No optimization is authorized by this audit. Legacy ARP
exclusion requires an explicit behavior/compatibility decision first.

## Evidence provenance and limits

Current P1.2 target ELF/map/disassembly are unavailable. The reported P1.2 OTA0
application is **581200 / 581564 B**, static RAM **52232 / 73728 B**, pool
**333096 / 368640 B**; RAM code 916 instructions/no calls, C1 119 instructions/
job-only call, register validator PASS. HOLD0 application identity and shared
1152-byte ga_admit/two callers are user-supplied target evidence, not newly
measured here. Instruction counts are not section byte sizes.

The earlier attached `COFFEE-GRAINS-EVIDENCE.zip` was recovered read-only. It
contains real JieLi ELF32-pi32v2 ELFs, symbols, disassembly, object and LLVM IR
for **288b87edb42bbe76c9af4da0219318c21a118d01**:
A=default-off OTA1, B=ownership OTA0, C=lifecycle OTA0. This predates F1, T1–T3,
ALPHA and HOLD. It is useful historical target evidence, **not P1.2 sizes**.
No map is supplied. The JSON index records archive/member/ELF hashes and symbols.
Extraction used explicit member allowlists into `/tmp/f20-evidence`, not an
unchecked archive extraction. Nothing from the archive was executed.

### Historical target sections (bytes, independently read from ELF)

| Section | A OTA1 | B OTA0 | C OTA0 | Flash significance |
|---|---:|---:|---:|---|
| .text (code **and** rodata) |570224|556964|562772|XIP payload|
| .ram_text |2924|2924|2924|RAM execution, still has flash load image|
| .c1_text |160|160|160|RAM execution, still has flash load image|
| .data |428|432|432|Initialized RAM, still flash payload|
| .bss |45288|50488|50504|NOLOAD, no application flash payload|
| .pool |337552|333096|333096|NOLOAD, not recoverable XIP|
| .noinit |15568|15568|15568|NOLOAD, not recoverable XIP|
| packaged application |573736|560480|566288|Text + load images, with builder alignment|

Static RAM reports also include address-alignment gaps: historical A has 20 B
between .data and .bss, B/C have 16 B. Do not equate the raw section-size sum
with `_bss_end - ORIGIN(RAM)` or mistake RAM padding for recovered XIP.

`firmware/app.ld:21–46` merges `*(.text*)` and `*(.rodata*)` into .text. Thus
section .text is **not executable-code-only**. Symbols must be classified by
FUNC/OBJECT, addresses and retained ranges, and reconciled with unnamed constants
and padding. Removing ELF symbol/string/debug tables does not reduce app.bin.
The fixed 610090-byte package is padded/container-sized; it does not demonstrate
application fit. Loader, package and application must be measured separately.

### Largest historical C retained functions

| Symbol | Target B | Source/integration |
|---|---:|---|
| ui_draw_page |26104|ui_draw.c:1727; contains inlined rendering dispatch|
| ui_input |20530|ui_input.c; all normal input must remain|
| draw_graph |18024|ui_graph.c:2314 onward|
| fm1_main |10866|main.c; foreground services and stores|
| fm1_alnk0_irq |7206|audio.c; real-time, do not size-tune blindly|
| draw_columns |6786|ui_draw.c; shared cards/layout|
| fm1_timer5_irq |3706|HAL/input/USB scan; real-time|
| draw_column |3174|ui_draw.c; shared formatting/rendering|
| edit_param |2990|ui_input.c:941; shared edit semantics|
| grain_render |2892|eng_grain.c; DSP excluded from quality-reducing recovery|
| mix_part |2718|fx.c; preserve routing and CPU2|
| perf_block |2626|perform.c; musical performance functionality|

Historical A additionally retains **ed_handle 15126 B** (OTA1). It is required
editor functionality, not a removal candidate. The three largest C UI functions
occupy disjoint function ranges totaling 64658 B. Inlined routines inside them
must not be counted again. Historical C–B's 5808-byte increase includes IRQ
+1820, trk_note_off +1078, trk_note_on +500 and other ownership paths; it is not
one removable lifecycle function. F1 already reduced the subsequent B/C images
by 128/256 B, so the old expansion is not a new savings entitlement.

### Largest historical C readonly objects

| Symbol | Target B | Policy |
|---|---:|---|
| SMP_DATA |195310|Preserve sample content/ADPCM; not a compression candidate here|
| BOOT_ART_DATA |37761|Preserve exact artwork pixels|
| HOME_SPRITE_DATA |29571|Preserve exact poses, timing and appearance|
| AF_L_DATA |5700|Preserve fonts and metrics|
| KC_DATA |4948|Shared keycaps, preserve appearance|
| AI12_DATA |3694|Not all icons disappear with parameter icons disabled|
| AF_M_DATA |3576|Preserve typography|
| AF_S_DATA |2840|Preserve typography|
| TP |2380|Parameter descriptors; preserve IDs/ranges/semantics|
| AI16_DATA |2311|Shared icons|
| SINE |2050|DSP table, preserve exact values|
| AF_M_KERN / AF_S_KERN |1984 / 1838|Actual target object sizes, not generator-log estimates|

Symbol extraction handles readelf's **hexadecimal large-size notation**; otherwise
SMP_DATA would be accidentally omitted. Historical boot/home payload bytes equal
the current tracked headers exactly (hashes in JSON). This proves payload
identity, not current symbol placement/retention. Local host-fixture generated
SMP_DATA is 412668 B and **is not the 22k FM1 target inventory**. Do not copy native
or cached-header sizes into a target resource report.

## Ranked recovery candidates

Ranges below are **planning hypotheses**, not measured net savings. Zero is
included because compiler elimination, call overhead, constants and metadata may
consume the entire gain. KiB=1024 B. Current-target confidence is low until F2.1.

| Order / candidate | Source / symbols | Actual target evidence | Possible net recovery / confidence | Dependencies, risks and tests |
|---|---|---|---|---|
| 1. Extend existing foreground minsize coverage |tools/size_fns.py:19–30, ui_grainstorm.c, ui_grainstorm_draw.c, home_scientists.c, startup_splash.h |Current functions absent from SIZE_FILES; historical shared UI functions above |0–3 KiB, low; no P1.2 function sizes |Use existing minsize mechanism only for proven foreground-only definitions; preserve transitive ISR exclusion. Exact pixels, cache/LCD counts, input ordering, PCM/state, target stack/disassembly/timing. Do not add runtime ownership headers to size tuning. |
| 2. Target-proven cold outlining / shared validation |ui_draw_page, draw_columns, ui_input, fm1_main; ownership only after new evidence |Historical UI 64658 B top-three; F1's modest measured result cautions against optimistic percentages |0–8 KiB, low |Inspect repeated machine-code/IR paths first; one reversible helper at a time. Avoid modifying ISR victim selection, identity checks, releases or arithmetic. Test all UI/menu/error paths and exact-parent PCM/state; measure new calls/stack. |
| 3. Lossless artwork representation study |assets/startup-splash/boot_splash.h, assets/home-scientists/home_sprites.h; ui_draw.c:1411, home_scientists.c:35 |Payload 67332 B, current bytes match historical ELF; compression probe below |0–8 KiB, low; gross probe is not net recovery |No pixel, palette, timing or pose changes. Requires separately approved representation/decoder design, bounded scratch/decoding and bit-exact RGB565 across all frames. No new framebuffer; benchmark foreground interruption/DMA behavior. |
| 4. Dedicated performance diagnostic profile |fm1_t2.h, fm1_t3.h, grainstorm_t3.c, grainstorm_t3_view.h, main.c:218/340, crt0.S |No matched P1.2 disabled target build; native estimates deliberately excluded |0–6 KiB combined, low |Keep current development checkpoint intact. T3=0/T2=1 first, then optional both0 only after physical qualification. Preserve CPU2 guard, fallback, shedding and timing-independent safety. Lost observability must be acknowledged. |
| 5. SAMPLE callback retention isolation |engines.c:44, eng_sample.c:475/498/532/581 |C sample_next 198, sample_note_on 274, sample_render 750 =1222 B standalone |0–2 KiB, low |GRAIN needs shared sample metadata, zones, user loading, missing-source sine and ADPCM, which must remain. Keep old engine IDs and read-only legacy objects, descriptors and migrations. Prove non-GRAIN callback unreachable in all import/editor paths before stubbing; no musical SAMPLE support may silently disappear. |
| 6. Unsigned formatting consolidation |libc.c:59/77, ui_grainstorm.c:g2_number, grainstorm_t3_format.h:8 |No current target helper sizes; inlining can place copies in large callers |0–0.75 KiB, low |fmt_int is signed and cannot directly replace full uint32 formatting. Test UINT32_MAX, wrap, N/A, INVALID, counts, pixel/text identity and truncation. Overlaps diagnostics/UI rows. |
| 7. App section-retention experiment |tools/build.py:46/237/255; app.ld:29 |-ffunction-sections is enabled; app link lacks --gc-sections; loader already uses it |0–2 KiB, low |Same supported linker option as loader; not a promise. Static unused functions may already be eliminated. Address-taken tables and combined constant sections remain roots. Verify assembly-only/ROM/vector references, KEEP RAM/C1 code and exact allocated/load bytes. No linker geometry change. |
| 8. Legacy ARP profile exclusion, **design decision required** |seq.c:206–535,705/721/1527/1577; midi_clock.c:83; params.c:118/565 |Historical dedicated arp_* functions total1610 B, excluding inlined/shared code |0–4 KiB, low; **not counted as behavior-preserving savings yet** |Hidden pages do not deactivate ARP. Requires complete compatibility/input/recording policy and explicit approval; see below. Keep all parameter/serialized IDs and recovery. |
| 9. Padding / exact duplicate constants / unused glyphs |app.ld, generated fonts/icons/keycaps, params.c:PAGES/TP |Historical ELF alignments and raw sizes known; current padding/map absent |0–0.5 KiB padding; other savings unknown |Do not pack ABI structures or assume file offsets consume flash. Only prove identical semantics and references; user names require dynamically used glyphs. Preserve enum indices, text metrics and every screenshot. |

**Do not add upper bounds.** Rows 1/2/6 overlap the same UI bodies; row4 removes
some formatting/cache code counted elsewhere; row7 can subsume row5 or constants;
row8 overlaps IRQ/input code in row2. Row3 net accounting must subtract decoder,
index, alignment and any reused/removed old decoder. Establish a waterfall of
individually linked commits and report each delta against its immediate parent.
No currently demonstrated nonoverlapping total reaches 16 KiB or 32 KiB.

### Artwork probe, not an implementation

Read-only zlib level9 on the **existing historical target RLE payloads**:
boot 37761→31613 B (6148 gross), home 29571→26921 B (2650 gross), total gross
8798 B. This is a content-compressibility probe, not a proposed dependency or
measured FM1 saving. A target decoder/dictionary, row/random access, tables and
runtime cost are not included. Do not add a 32 KiB dictionary or full RGB frame
on the assumption that pool headroom is free. Existing decoders are already
palette/literal/run streams (`ui_draw.c:1415`, `home_scientists.c:35`); preserving
artwork does not mean there is a free 67 KiB deletion. Samples are excluded from
this compression proposal entirely.

## Legacy ARP dependency and compatibility closure

- `seq.c:206 arp_add`, `:234 arp_remove` maintain press order, physical counts,
  held_key/held_dt, repeated-note routing and latched chords. `input_on:705`
  branches to ARP instead of the voice allocator; `input_off:721` runs held-MIDI,
  recording, ARP removal and voice release together. Deleting these calls blindly
  can lose releases or break ordinary keyboard behavior after a mode change.
- `arp_list:430`, pick/chord/fire/off/external_due/step (`:305–535`) handle scale
  mapping, RNG/probability, octave, swing, multi-note chords, scheduled releases
  and recording of emitted notes. Record/count-in helpers and chord_build are
  shared, not ARP-only deletion candidates.
- `events_block:1527–1535` reconciles AMODE/AHOLD changes; `:1577` advances ARP
  grids. `midi_clock.c:83–86/102` rescales ARP phase/gate and handles external
  clock firing. Keep shared MIDI clock, sequencer grids, beat/click/count-in,
  swing and transport services even if ARP-specific branches are eventually gated.
- `midi_control.c:196/346/355` and `seq.c:1491–1533` handle forgetting, sustain,
  CC120/123, panic and engine switching. Ownership uses distinct IO_ARP_IN /
  IO_ARP_OUT routing. ARP logical retention is not GRAINSTORM's four-value cache.
  Preserve LIVE/SEQ/STORM identities, pending generations and independent release.
- `ownership_lifecycle.h:29/43` and `owned_release.h:16` reject nonzero legacy
  AMODE/AHOLD and inspect ARP state during quiescence. These guards are safety
  contracts, not dead ARP UI code. Keep them and a recovery route.
- `core.h:51–52` preserves IDs17–24: MODE, RATE, OCT, GATE, SWING, PROB,
  legacy HOLD and ORDER. `params.c:118–125` descriptors/defaults/ranges and
  `:565–566` hidden page records must not be deleted or renumbered. A4.2
  `ui.c:page_visible/page_normalize` hides pages only in ALPHA; it does not disable
  their stored/scalar values. INFO recovery remains `ui_input.c:950`.
- `project.c:1306 project_restore_runtime`, upreset value/load paths, retained
  state/undo and editor backup keep historical fields. `midi_control.c:288
  ml_id` can still decode learned legacy CC parameter codes; do not silently
  erase them. Editor scalar ED_TRACK_PARAM and bulk/stable import paths still
  represent these IDs (editor.c:727/928/960 and command82). OTA0 removes editor
  transport, not local legacy restoration or learned CC activation.
- `ui_input.c:207/236/249/409` ARP LEDs/note highlights still observe ARP state.
  No separate graph_arp renderer exists: removing GR_ARP's scope fallback does
  not recover the whole shared graph renderer.

Consequently **no complete ARP removal is proven behavior-preserving**. A future
COFFEE-only effective-ARP gate could preserve stored bytes and show explicit
unsupported/legacy recovery while leaving the underlying implementation in
multi-engine builds. But ignoring stored AMODE changes legacy sound and recording;
blocking input risks trapping users; mutating stored values violates restoration.
Choose that policy before implementing any profile. Central effective-mode checks
would have to cover recording/count-in, input/release, MIDI clock, learn/editor,
project restore, panic and ownership activation. Never bypass OWNED restrictions
merely because scheduling is gated. Full project/preset/migration/NOR/editor,
learned-CC, chord/sustain, four-mode, STOP/panic/clock/recording regressions are
required in addition to default-off identity. Existing legacy ARP behavior remains
intact in this audit and is not included in guaranteed recovery.

## Engineering and visual profiles

Current development must retain T2 stack guards/marking, inclusive timing with
INVALID full-IRQ bound until calibration, overrun visibility, C1 completion and
fallback evidence, and T3 coherent accessible readout. T3 requires T2. Proposed
matched profiles use existing flags only:

1. Q: ALPHA1/HOLD1/T2=1/T3=1, current qualified engineering source.
2. Q-lite: identical, T3=0/T2=1; counters remain but accessible readout needs a
   qualified debugger/other existing workflow. Not a substitute for Q testing.
3. Performance candidate: identical, T3=0/T2=0, only after physical stack/deadline/
   overload evidence and rollback policy. Keep ordinary fm1_guard, CPU2 barrier,
   fallback, ownership, required releases and the STORM command status UI.

VOICE_OBSERVER, INPUT_OBSERVER and T1 default off; do not claim their source text
is current flash consumption. PB-M1 is not part of this source checkpoint.
Crucially ALPHA build flags set VOICE_LIFECYCLE, OWNERSHIP_SHADOW, STAGED_INPUT,
OWNED_INPUT_TEST, OWNED_RELEASE_TEST and OWNERSHIP_LIFECYCLE_TEST. Despite historical
"TEST/SHADOW" names, these are **live ownership infrastructure** required by
ALPHA. Removing them as diagnostics would break safety. `ol_decide` recommendations
and diagnostic counters may be separable later, but their callers and required
release decisions must first be proven distinct in current target disassembly.

Core product already defaults GRAIN_ONLY=1 (`core.h:33`): ANALOG/PHASE/LOFI/
FORMANT/TRIO/WHEEL/PHYS/NOISE are already stubs/excluded; DRUM is also stubbed
(`eng_drum.c:355`), and FM6 note/render/block/done are guarded out
(`eng_fm6.c:333/437`). **Do not count these engines again as savings.** FM6
metadata/conversion and SAMPLE shared code remain for serialization and samples.
The ENGINES table preserves historical IDs, including SAMPLE's real callbacks;
address-taking can retain code even though ENGINE_ORDER exposes only GRAIN.

Fonts/keycaps live in gfx.c:25–27. Icons are still used in shared headers/dialogs
when FELUCCA_ICONS=0; gen_aa_icons.py:111 already omits some legacy raster cells
while preserving enum IDs. User names, project/preset labels, errors and editor
strings use dynamic text: a grep of literal strings cannot prove glyphs unused.
Kerning, phases, Huffman/alpha tables, keycap pills and knob arcs need exact pixel
and metric identity, all themes/strings and clipping tests. Function tables and
PAGES/TP rows must be analyzed by reference, not removed merely because navigation
hides a page. Artwork content and factory samples remain unchanged.

## Compiler/linker boundaries

`tools/build.py:46/237–258`: -Os, -ffunction-sections, -fno-builtin; default
FELUCCA_SIZE uses unoptimized LLVM IR, then existing minsize marking for selected
foreground functions and -Os codegen. `size_fns.py:19–30/61` excludes transitively
ISR-reachable functions, including address-taken references. New separate STORM
UI source files are not explicitly in SIZE_FILES; adding proven cold definitions
is an existing-policy experiment, not a new compiler switch. UI draw/input shared
code is already in the list, so do not promise wholesale -Oz savings there.

The application link does **not** pass --gc-sections (build.py:255), whereas the
same toolchain loader link does (:188), establishing this option's existing use.
Any experiment must protect crt0, interrupt/vector/ROM roots and KEEP(.ram_text,
.c1_text); inspect external/assembly references, not only C call graphs. Combined
rodata and retained pointer tables constrain recovery. No LTO, ICF, ABI packing,
new optimization flag, RAM relocation or flash-partition change is proposed.
Historical output alignment alone is not proof of wasted application bytes:
ELF file offsets include headers and symbol data not loaded into the package.

## OTA1 recovery is a separate, larger requirement

OTA1 in felucca.c:120 includes updater **and editor**, with USB SysEx routes
(usb.c:753/817/870); it is not merely the 6934-byte loader. Preserve editor,
backup/provenance, storage ownership protection and upgrade/recovery semantics.
Historical MOD119 user measurements 549680 B OTA0 and 573736 B OTA1 differ by
24056 B. This is not a measured P1.2 OTA1 delta. If that difference happened to
remain unchanged, 364 B current margin would imply **23692 B reduction just to
link**, or 40076/56460 B reduction to also leave 16/32 KiB headroom. Those are
conditional budget examples, **not target predictions**. Obtain the actual
P1.2 OTA1 failed link/map/object first. A 16 KiB OTA0 recovery alone may not
restore OTA1. Do not delete the editor or alter partitions to claim success.

## F2 slices and acceptance gates

- **F2.1 evidence/profile baseline:** current P1.2 Q OTA0 ELF/object/IR/disassembly,
  exact flags, dependency hashes; OTA1 object/failed-link evidence; optionally
  Q-lite matched link. No source optimization. Publish inventories and identify
  two or three actual duplicated/retained targets.
- **F2.2 one foreground size-coverage experiment:** existing minsize machinery,
  ISR exclusion proof, actual linked delta; rollback on any changed pixel/input,
  PCM/RNG/admission/decoder/ownership or target stack/deadline regression.
- **F2.3 one demonstrated outlining/deduplication:** exact-parent machine-code
  before/after, bounded call/stack cost, full source-surface regressions. Stop if
  no net target gain. Do not repeat F1's already measured experiment blindly.
- **F2.4 separately approved profile/asset proposal:** diagnostic profile only
  after physical qualification, or bounded lossless visual representation after
  bit-exact decoder proof. Keep diagnostic checkpoint and rollback artifacts.
- **F2.5 ARP compatibility design only if still needed:** approve effective-mode
  and loaded/learned/editor behavior before any exclusion. No feature removal
  under the label of an equivalence optimization.

Each implementation is independently reversible. Required gates: exact-parent
96 PCM/state and positive-C captures, RNG/grain/admission/load signatures,
filter/envelope/gate/width/matrix, ownership/T1/T2/T3/CPU2, A1/A2/A4.2/P1.1/P1.2
commands/navigation/HOLD, strict applicable sanitizers, persistence/NOR/legacy
migration/editor provenance, pixel captures and idle DMA counts; actual target
link, all RAM/C1/register validators, stack/callback/overload qualification and
warning comparison. No new tests were run in this read-only audit.

## Exact target evidence collection (manual, not executed here)

Use the existing supported Codespaces toolchain/SDK. Do not download a different
compiler or reuse a dirty build directory. These commands create two new detached
worktrees of the exact **firmware parent**, not an optimized source tree:

```bash
cd /workspaces/coffee-grains-preview
git fetch origin feat/grainstorm-performance-p12-hold-ui
F20_SOURCE=599488606f540caab6d3605894f5c4021aeea62a
test "$(git rev-parse FETCH_HEAD)" = "$F20_SOURCE" || exit 1
for OTA in 0 1; do
  git worktree add --detach "/workspaces/f20-p12-ota$OTA" "$F20_SOURCE" || exit 1
  (
    cd "/workspaces/f20-p12-ota$OTA" || exit 1
    git submodule update --init --recursive || exit 1
    test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd || exit 1
    E=$(mktemp -d "/workspaces/f20-evidence-ota$OTA.XXXXXX")
    TC=${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}
    test -x "$TC/pi32v2/bin/clang" || exit 1
    set +e  # retain failure evidence even if the calling shell enabled errexit
    set -o pipefail
    FELUCCA_SLICE=0 FELUCCA_ICONS=0 FELUCCA_CDC=0 FELUCCA_UAC=0 \
      FELUCCA_CPU2=1 FELUCCA_OTA="$OTA" FELUCCA_FLASH=1 \
      FELUCCA_FACTORY_22K=1 FELUCCA_BOOT_ART=1 FELUCCA_HOME_ART=1 \
      FELUCCA_SIZE=1 FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1 \
      FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 \
      ./build.sh 2>&1 | tee "$E/build.log"
    rc=${PIPESTATUS[0]}; printf '%s\n' "$rc" > "$E/build-exit.txt"
    git rev-parse HEAD > "$E/commit.txt"
    git -C firmware/engines rev-parse HEAD > "$E/engine.txt"
    git status --porcelain > "$E/status.txt"
    "$TC/pi32v2/bin/clang" --version > "$E/compiler.txt" 2>&1
    "$TC/pi32v2/bin/ld" --help > "$E/ld-help.txt" 2>&1
    sha256sum "$TC/pi32v2/bin/clang" "$TC/pi32v2/bin/ld" > "$E/tools.sha256"
    sha256sum tools/build.py tools/size_fns.py firmware/app.ld > "$E/build-inputs.sha256"
    sha256sum build/gen/*.h > "$E/generated.sha256"
    for f in felucca.elf felucca.o felucca.ll felucca_size.ll felucca.dis; do
      test ! -f "build/$f" || cp "build/$f" "$E/"
    done
    if test -f build/felucca.o; then
      "$TC/common/bin/objdump" -h -t build/felucca.o > "$E/object-symbols.txt"
    fi
    if test "$rc" = 0 && test -f build/felucca.elf; then
      "$TC/common/bin/objdump" -h -t build/felucca.elf > "$E/elf-symbols.txt"
      "$TC/common/bin/objdump" -d build/felucca.elf > "$E/disassembly.txt"
      sha256sum build/felucca.elf build/felucca.bin build/felucca.fwsc > "$E/output.sha256"
    fi
    # Only use a map option after this installed linker's help confirms it.
    # Identical objects/order/linker script; add reporting, not garbage collection.
    if grep -q -- '-Map' "$E/ld-help.txt" && test -f build/felucca.o; then
      "$TC/pi32v2/bin/ld" -T firmware/app.ld build/crt0.o build/fm1_vec.o \
        build/fm1_isr.o build/fm1_cpu1.o build/felucca.o \
        -o "$E/map-only.elf" -Map "$E/felucca.map" > "$E/map-link.log" 2>&1
      mr=$?; printf '%s\n' "$mr" > "$E/map-link-exit.txt"
      if test "$rc" = 0 && test "$mr" = 0; then
        for S in .text .ram_text .c1_text .data; do
          "$TC/common/bin/objcopy" -O binary -j "$S" build/felucca.elf "$E/original$S.bin"
          "$TC/common/bin/objcopy" -O binary -j "$S" "$E/map-only.elf" "$E/mapped$S.bin"
          cmp "$E/original$S.bin" "$E/mapped$S.bin" || exit 1
        done
      fi
    fi
    printf 'Evidence: %s; build exit: %s\n' "$E" "$rc"
  )
done
```

If the installed toolchain lives under the dated JieLi directory, export
JIELI_TOOLCHAIN to that existing root first. `common/bin/objdump` is the actual
repository tool convention (`tools/build.py:107/263`); do not substitute a native
architecture disassembler. If map syntax is not documented by that installed
linker, omit the map and report its absence. Collect failed OTA1 objects/IR/logs
even without a linked ELF; do not treat an incomplete ELF as successful firmware.
Upload these **target evidence directories**, not compiler/SDK archives. Preserve
rollback firmware; do not install or package a release as part of this audit.

For matched diagnostic cost, repeat in new clean directories with OTA0 and
T3=0/T2=1, then optionally T3=0/T2=0. Change nothing else and record each flag set.
This measures costs; it does not authorize hardware use of reduced diagnostics.

## Preservation and publication

All accessible prior worktree HEAD/status snapshots and existing artifact hashes
are checked before publication; the accompanying index records the results. H13
is untouched, including its available index fingerprint. The original 24-file
manifest remains unavailable; no verification claim is made for that missing
manifest. No existing firmware artifact was overwritten. Only documentation and
the audit evidence index are published on the audit branch.

GO: current-target evidence collection and review of one bounded, reversible F2
candidate. NO-GO: claiming 16–32 KiB savings, OTA1 fit, legacy ARP removal,
production diagnostic removal or optimization implementation without the new
target inventory and the relevant compatibility decision.
