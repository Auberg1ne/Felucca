# U2.1 — native laboratory foundation

## Identity and status

Branch `feat/coffee-grains-u21-native-laboratory`; firmware implementation base `8ba6137b197d97c6d88ef7e89f243f07eadbe4a3`, P5.3 ancestor `3d4ef1b5067a6444a0bf8f864bb9f620ccb49edb`, engine `c46e0086f69bdc26df1cd144dca9e683cc4531dd`, visual reference `54a915dde4ff737d99a5f45eb80749fe320e293d`. The intermediate evidence-only commit is `366fe48070364b47cd5a2c05ef3946fd50f921b5`.

Phase A has passed for development. Actual native renderer changes are implemented and host qualified. Both U2 target links, OTA1 repeat-build comparison, physical readability, stack high-water and calibrated IRQ/deadline qualification remain pending. No firmware package or private uploaded binary is committed.

## Phase A: actual private packages

`tools/u2/verify_packages.py` verifies original file SHA256/length, identity markers, encrypted outer header and directory CRC16, each payload CRC16, flash header and JLFS entries, chip key, decrypted SFC area and nested configuration CRCs. It checks all three extracted SDK blob hashes against the existing builder pins. It reconstructs the complete package using the unchanged production `flash_image()`/`ufw()` functions and requires byte-for-byte identity, including padding and all generated fields.

Both packages are610090B, identity FM-1_900. Historical SHA256 `e818da4da8c02b338d4407368195efae02c3d9cfdc8ceef657e7d2eda686d04f`; U1 `09cc0db9434aed90e09fbde0195056067a190c27ba0231499e79c4e1bd7b41fa`. Loader bytes match. Both extracted applications are517992B. Exactly offsets506300/506301 differ: the embedded `Dec  8 2026` versus `Dec 10 2026`. No bytes are masked. Header, table, flash payload and application tampering are rejected by actual CRC checks even when the expected outer file hash is adjusted for the negative test.

| FWSC offsets | Verified source-defined fields |
|---|---|
|0–1|Outer header CRC16|
|2–3|Encrypted directory-table CRC16|
|69–70|flash.bin payload CRC16|
|17428–17431|App-area entry header and content CRC16|
|17460–17463|app.bin entry header and padded payload CRC16|
|524016–524017|Application date bytes after identity-marker insertion|

The user supplied independently reviewed ELF/LLVM evidence: historical/U1 ELF differ only at507100/507101; LLVM before/after has only the same date string referenced by cv_text_r. Those ELF/IR files are not independently available here; the actual package verification above is fresh local evidence. Package files remain private attachments.

Source-to-linked dispatch: params.c PAGES contains STORM, MEMORY, MORPH, SEQUENCE and STEP EDIT; ui_input.c calls g2_edit; ui_draw.c tests g2_page then calls g2_draw; ui_grainstorm_draw.c dispatches gf_draw/gm_draw/ge_draw/gb_draw/gx_draw/gy_draw. The supplied linked symbols include PAGES(size0x2c4),g2_edit,g2_page,g2_mailbox,g2_ui,g2_graph,gcp_admit,seq_tick,ge_start,gx_begin,gy_enter,ui_draw_page; renderer names appear in supplied LLVM. Missing standalone renderer symbols are compatible with inlining; source and full-profile host UI tests confirm actual paths. Runtime MEMORY/MORPH/SEQUENCE remains unchanged.

The inherited graph_wheel/graph_fm6 warnings come from #if-excluded helper declarations still named inside constant-false C dispatch conditions in ui_graph.c. No declarations, warning policies or dispatch were changed to suppress these warnings.

## Implementation

Separate default-off gate `FELUCCA_NATIVE_LAB=0`; tools/build.py accepts only0/1 and emits a macro only when enabled. No setting or parameter is added. Only existing COFFEE palette ID10 is adapted; GREY/MONO, all other palette IDs, migration and CUSTOM retain their original values. No forced palette selection. Saved COFFEE selection therefore gains the visual adaptation only in an enabled build.

`ui_laboratory.h` contains compile-time RGB565 tokens and four readonly personality colors. Native contrast adaptation retains Dark Roast #211C18, uses darker green #28312A, brighter cream #F4EAD8 and teal #83B6A3, with amber #E5B75D. All existing palette contrast thresholds pass after RGB565 quantization. The original proposed green/cream/teal missed several thresholds; those exploratory values were rejected, not excused. Personality ordering follows actual GTYPE: CLOUD, STUTTER, FROZEN, SHIMMER.

`palette_set()` substitutes a readonly COFFEE descriptor. `draw_head()` and `menu_head()` reuse AF_S/AF_M, existing geometry and existing status/layout, adding a one-row divider and a short personality-colored identification rule. `scientist_header()` uses the same tokens for brand, tempo, record, octave, channel and battery. Existing semantic states remain unchanged; no fake status/activity is introduced. Generic and scientist header signatures include the selected personality so color cannot remain stale after a TYPE edit. The current preset name remains a preset name, not a fabricated live personality label.

No new LCD blit, canvas, framebuffer, mutable storage, dynamic allocation or audio work is added. Each forced header adds at most two rectangle draws (240+24 pixels) within the existing24-pixel canvas; an unchanged header adds no LCD work. Tempo-roll partial strips keep their original path and the bottom divider. Existing body colors, track colors, graph structure and HOME animation are deliberately preserved in this foundation slice. The full laboratory appearance is not claimed complete.

T3 HOME dispatch and measurement validity semantics are unchanged. Diagnostic HOME still overrides musical HOME under T3=1. The private visual atlas additionally uses HOME_ART with T3 disabled to exercise scientist_header; that visual-only capture profile is explicitly distinct from the limiting complete-feature target profile.

## Host evidence

Machine-readable evidence is in docs/qualification/u21. Raw logs, commands, captures and executables remain under /workspace/artifacts/u21-*; the committed evidence index records their hashes. Actual screenshots are native RGB565 renderer output, converted from LCD bus big-endian byte order, not design concepts. The private contact sheets can include existing scientist artwork; no redistribution clearance is inferred.

-54 actual capture contexts:35 visible native pages,16 track/personality combinations, HOME, settings and confirmation. Invisible legacy ARP/FM engine pages are not falsely presented as active pages. coverage.tsv and header-contexts.json identify exact page IDs/titles/graphs.
-Modified header text/cell bounds pass the existing strict hooks; no new text or encoder function is inserted. Body layouts remain existing firmware.
-Deterministic screenshot replay passes. Default-off screenshot hashes equal the parent. Idle generic/scientist headers perform no fills, syncs or blits, including1000 repeated generic draws. No audio RNG/config/state changes occur from those redraws.
-The new actual UI capture test passes strict ASan/UBSan with no disabled checks. Existing whole-DSP/sequence tests retain their inherited signed-overflow/shift exceptions, explicitly not a universal strict-DSP claim.
-Full enabled P5.3 UI:2,930,933 checks, immutable score display, STOP/BUSY, navigation/project fencing and cached snapshots.
-96 exact U1 PCM/state/RNG/decoder pairs cover four personalities, C0/25/50/100 and six histories including four-track/live changes.
-Default-off complete production native assembly matches U1 in ordinary, full ALPHA and ALPHA+T2/T3 profiles. Matched native text/rodata/data/readonly relocation sections and all section sizes match with source-path macros canonicalized only for host harness reproducibility.
-CPU2:864 actual successful/fault/fallback histories with exact deterministic replay.
-Existing T1/T2/T3, lifecycle, envelope, STUTTER gate, filter modulation/zero bridge/frequency response, browser destination mapping and MMIO gates pass. T3 includes100000 concurrent coherent snapshots. Storage/editor/sample implementations remain byte-identical to U1.

Inherited unresolved U1 broad-suite issues remain open: obsolete count118/storage-version and pre-S1 fixtures; generic persistence/backup/sample-delete/INSERT failures whose causes are not completely resolved; known effects signed-shift limitation; full browser editorSessions unsettled-await failure. Focused passing gates do not establish a globally clean historical suite. No golden, assertion or sanitizer policy was weakened. No LFO2, PB optimization or new presets were imported.

## Resources and target gate

User-reported U1 target baselines (not fresh U2 measurements):

|Profile|Application / margin|Static RAM / margin|POOL / margin|
|---|---:|---:|---:|
|OTA0|517992 / 63572|53336 / 20392|333096 / 35544|
|OTA1|541664 / 39900|55848 / 17880|337552 / 31088|

U2 limits: app+2048B maximum, staticRAM+0, POOL+0. No U2 PI32V2 build is available locally. Native matched harness deltas and frame sizes are recorded in native-resources.json; they are not target measurements. Native readonly relocation storage is reported separately from writable .data. No physical stack bound or real-time timing inference is made.

### Measured native matched-harness deltas

| Section | Enabled minus U1 bytes |
|---|---:|
| .text | +309 |
| .rodata | 0 |
| .data.rel.ro (readonly pointer relocation storage) | +32 |
| writable .data | 0 |
| .bss | 0 |

Resource builds disable only the five additional LAB-specific test assertions using U21_RESOURCE; functional/sanitizer runs retain them. Host-only file-prefix mapping canonicalizes __FILE__ paths so parent and disabled section bytes can be compared exactly; no target compiler flag is changed. These are native harness costs, not predicted PI32V2 savings. Readonly relocation bytes are not silently counted as mutable data or ignored.

Native frames: palette_set72B unchanged; draw_head240B unchanged; menu_head64B unchanged; scientist_header96→112B; ui_lab_header_rule16B new. These are per-function native compiler frames, not target call-chain/high-water measurements. No additional framebuffer/POOL storage is defined.

## Reproduction

Use the unchanged U1 worktree as exact parent; do not modify it. Generate headers through the original builder in the candidate with the actual full profile. These commands create fresh external evidence folders:

```bash
python3 tests/run_grainstorm_sequence_ui.py --out /tmp/u21-fixture-FRESH
python3 tools/u2/qualify_native.py --fixture /tmp/u21-fixture-FRESH \
  --parent-tree /path/to/clean/U1-checkout --out /tmp/u21-native-FRESH
python3 tools/u2/resources.py --evidence /tmp/u21-native-FRESH \
  --parent-tree /path/to/clean/U1-checkout
python3 tools/u2/contact_sheet.py --evidence /tmp/u21-native-FRESH --out /tmp/u21-pictures-FRESH
python3 tools/u2/compat.py --parent-tree /path/to/clean/U1-checkout --out /tmp/u21-compat-FRESH
python3 tests/u21_palette_test.py
python3 tests/run_grainstorm_hold_regressions.py --out /tmp/u21-regressions-FRESH
python3 tests/run_grainstorm_sequence_cpu2.py --out /tmp/u21-cpu2-FRESH
```

The original U1 collector is unchanged and intentionally rejects U2 production changes. `tools/u2/target.py` is a separate reviewed collector with an explicit six-file production allowlist, source hashes and U1 ancestry/engine checks. It uses the exact twelve-feature U1 flags plus native-lab0/1, preserves existing builds, checks compiler/linker/SDK pins and SDK blobs, records complete output, then compares app/RAM/POOL with the above profile-specific baseline. Budget failure returns nonzero and preserves artifacts; it never claims physical qualification.

After an authorized transfer to Codespaces, in a clean reviewed U2 checkout with the existing installed, independently pinned toolchain/SDK:

```bash
set -euo pipefail
: "${JIELI_TOOLCHAIN:?actual installed root required}"
: "${AC79_SDK:?actual installed SDK checkout required}"
: "${U1_CC_SHA:?approved compiler SHA256 required}"
: "${U1_LD_SHA:?approved linker SHA256 required}"
: "${U1_SDK_COMMIT:?approved full SDK commit required}"
for ota in 0 1; do
  out=$(mktemp -d /workspaces/u21-ota${ota}.XXXXXX)
  # Collector requires a fresh, nonexistent directory inside this fresh parent.
  python3 tools/u2/target.py target --ota "$ota" --native-lab 1 --out "$out/result" \
    --compiler-sha256 "$U1_CC_SHA" --linker-sha256 "$U1_LD_SHA" --sdk-commit "$U1_SDK_COMMIT"
done
```

For disabled target identity use the same commands with --native-lab0 and compare with U1, explaining only a proven embedded date difference. For OTA1 reproducibility build twice into separate fresh output folders; compare complete BIN/ELF/FWSC/IR and all generated headers. No arbitrary binary exclusions. Seven inherited warnings, section layout, C1/RAM/MMIO checks, package identity and actual margins must be reviewed on the new target builds.

## Decision and next step

GO for local host-qualified native foundation and actual OTA0/OTA1 target handoff. NO-GO for declaring target budget, physical LCD, stack or deadline qualification complete. U2.2 should adapt HOME/GRAIN body presentation incrementally after target resource/readability review, preserving the existing input/render lifecycle; no animation expansion in this checkpoint.

Eight persistent user slots and physical FM1 editor uploads remain required and unchanged. No ninth slot. Original24-file manifest remains unavailable; no verification claim is made. Other worktrees and private firmware evidence remain unchanged. No push, merge, flashing or release.
