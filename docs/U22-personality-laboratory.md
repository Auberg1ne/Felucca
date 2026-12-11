# U2.2 Granular personality laboratory

Base `ae7bd855266b0923029c4b10c7041e4d7d2fbd04`; branch `feat/coffee-grains-u22-personality-laboratory`; engine `c46e0086f69bdc26df1cd144dca9e683cc4531dd`. This is actual native renderer code, not a concept collection. No DSP, descriptors, controls, storage, editor, CPU2, samples or preset definitions are modified.

## U2.1 target evidence and original comparison failure

The supplied actual Codespaces results are recorded verbatim as user-reported evidence in `qualification/u22/u21-target-user-evidence.json`. They are not represented as independently inspected artifacts here.

| U2.1 enabled profile | App | Static RAM | POOL |
|---|---:|---:|---:|
|OTA0|518304|53336|333096|
|OTA1|541944|55848|337552|

Seven collectors completed. U1 and U2.1 enabled OTA1 repeat pairs reportedly have identical BIN/ELF/FWSC; disabled OTA1 equals U1. Disabled OTA0 differs only in the proven Dec10→Dec11 byte at one-based BIN506302 / ELF507102. The original qualification-summary status FAIL_OR_UNRESOLVED is preserved, not silently rewritten. The supplied line-by-line IR explanation records only the date and specifically enumerated `srcloc` node offsets: OTA0 54 single nodes, OTA1 58, plus two paired nodes in each. See JSON for exact shifts/counts. No generalized metadata-ignore rule was added; a different future mismatch remains unresolved until separately explained.

The linked-dispatch review from U2.1 remains applicable to unchanged PAGES, g2_page/g2_edit/mailbox, runtime and renderer dispatch. Source still routes HOME to T3 before musical HOME; ENV/LFO/GRAIN to the existing parameter grid; MOD to draw_matrix_visuals. Actual new PI32V2 sections, retention, call graph and resource deltas require the U2.2 target build. Physical LCD, stack and full IRQ timing remain unqualified. Do not repeat seven U2.1 builds.

## Implementation and visual meaning

`FELUCCA_NATIVE_LAB` remains default0. The body extension additionally requires `palette_cur()==10`, so CUSTOM cannot activate it merely by matching COFFEE RGB values. Existing palette IDs/settings and fonts remain unchanged.

- HOME: existing four card canvases show a TYPE and DENS parameter model, with the original authoritative level meter and selected-track border. The existing pose-canvas updates are reused; no new animation clock, synthesized grain telemetry or LCD work is introduced. COFFEE laboratory HOME uses procedural parameter models in place of its scientist picture; original HOME_ART remains available outside this body gate, with no asset deletion. T3 always takes precedence.
- GRAIN: all original controls/labels, 12-cell layout and focus are preserved. COFFEE surfaces, text and borders use the shared tokens. Previously unused cells show explicitly labelled MODEL schematics; no new editable parameter occupies them.
- ENV/LFO: original envelope and LFO calculations/geometry remain. Their existing canvases gain a bounded personality band in unused bottom rows; ENV amount uses actual sustain, LFO uses actual phase. Phase was selected because it already invalidates the existing waveform canvas; RATE would require an extra transfer or a stale model and was rejected.
- MOD: all four routes, source/destination names, signed depths and navigation remain. Each existing row canvas gains a model of its actual AMT magnitude; this is not source activity telemetry. No user route is consumed.

TYPE0 uses distributed cloud dots; TYPE1 suspended crystals; TYPE2 rhythmic rectangles; TYPE3 ascending harmonic layers. Every pattern has exactly12 bounded iterations. The actual engine/descriptor order is CLOUD/FREEZE/STUTTER/SHIMMER. U2.1's FROZEN/STUTTER accent entries and comment were swapped; this directly relevant visual mapping is corrected for COFFEE, without renumbering anything. A small header compatibility adapter preserves the old colors for non-COFFEE/custom headers, including a CUSTOM palette that exactly matches the COFFEE RGB values. The current preset name remains a preset name.

All patterns are labelled models or documented parameter schematics, not actual grain positions or independent freeze-anchor state. No synthesis RNG is read or advanced. No writable global, audio-thread work, heap, framebuffer or pool allocation is added. Existing cache fields, redraw predicates, cv_begin/cv_blit geometry and DMA synchronization are reused unchanged. Pixel-drawing loops alter existing canvases only.

## Focused qualification

- Strict ASan/UBSan actual UI tests (no disabled sanitizer checks): limits, three focus rows, four personalities, idle caching and all five requested bodies.
-20 representative captures plus4 focus/extreme captures; all are lossless240×240 LCD-bus renderer output. The representative TYPE0 case begins at fixture defaults; later types intentionally inherit max-value stress settings. They are visual tests, not audio auditions.
-220 non-COFFEE cases compare exactly with U2.1: ten other palette IDs plus CUSTOM × four personalities × five surfaces. Matching-colored CUSTOM is specifically checked inactive.
-Exact default-off captures and matched native executable section bytes/sizes; complete default-off production assembly in ordinary/full-ALPHA/T2+T3 profiles.
-Identical LCD call counts and transferred pixels against U2.1 for every tested scene, including extremes; idle scenes perform no transfers. Extra drawing is CPU work within the existing canvas, not extra DMA operations.
-96 exact parent PCM/state/RNG/decoder comparisons across four personalities, C0/25/50/100 and six histories.
-T3 strict renderer checks prove15 diagnostic images/hashes and actual HOME precedence unchanged. No T3 validity/calibration semantics changed.
-Existing full P5.3 enabled UI/ownership/mailbox/navigation/immutable score test rerun with the laboratory gate. That existing whole-musical harness retains its inherited signed-overflow/shift exceptions; the new focused UI/T3 tests do not disable those checks.
-The existing native COFFEE contrast thresholds remain satisfied.

Inherited unresolved U1 persistence/backup/sample-delete/INSERT fixtures, known effects signed-shift issue and full-browser unsettled-await issue remain documented in U1/U2.1. No unrelated repair, warning suppression, golden edit or broad baseline audit was performed. The two inherited implicit declaration diagnostics require the existing host compatibility flag, not a changed firmware warning policy.

## Resources, bounds and target handoff

Native GCC matched harness results and raw frame/section evidence are recorded in qualification/u22. They are not JieLi measurements. Pattern code is shared: one native ui_lab_pattern implementation, not repeated inlined bodies. Limits are12 marks per pattern, up to four HOME models or five unused GRAIN cells, four MOD row bands, one ENV/LFO band. Original screen transfers and buffers are unchanged.

The native cost runner records complete-fixture CPU/wall time including file output, explicitly not isolated graph timing or FM1 timing. Frame sizes are individual compiler frames, not target high-water bounds.

U2.2 target limits relative to actual U2.1: app+4096, static RAM+0, POOL+0. Maxima OTA0 522400/53336/333096; OTA1 546040/55848/337552. Target tools are unavailable here; these are acceptance limits, not achieved measurements.

`tools/u22/target.py` reuses the reviewed complete U1 profile, independent toolchain/SDK pins and output preservation. Its base and strict five-file allowlist cover only these renderer edits; the original U1/U2 collectors are not bypassed or weakened. The two profiles remain distinct. After approved source checkout in the existing Codespaces build environment:

```bash
# Existing installed and independently approved JIELI_TOOLCHAIN / AC79_SDK and
# U1_CC_SHA / U1_LD_SHA / U1_SDK_COMMIT are required; do not reinstall.
for ota in 0 1; do
  result=$(mktemp -d /workspaces/u22-ota${ota}.XXXXXX)
  python3 tools/u22/target.py target --ota "$ota" --native-lab 1 --out "$result/build" \
    --compiler-sha256 "$U1_CC_SHA" --linker-sha256 "$U1_LD_SHA" --sdk-commit "$U1_SDK_COMMIT"
done
```

The limiting complete-feature target profile retains T2/T3 and HOME_ART, so HOME is diagnostic there. Musical-HOME pictures use an explicitly separate T3-disabled host visual profile; no target diagnostic feature is silently removed to obtain a budget pass. Select COFFEE ID10 to see the laboratory body styling.

### Actual native measurements

Matched GCC harness: .text +2215B, .rodata +0B, readonly relocation data +0B, writable .data/.bss/.pool all0B. This is native evidence, not the JieLi budget result. One shared ui_lab_pattern is retained. Per-function native frames: draw_grain_grid192B unchanged, draw_matrix_visuals176B unchanged, scientist_sprite56→96B, ui_lab_pattern96B. These must not be summed into a claimed target high-water bound.

Complete native fixture median wall times including file output: parent 0.181024s, candidate 0.181470s, three fresh runs each. This benchmark includes I/O and cannot establish isolated rendering overhead or FM1 timing. LCD operation/pixel counts are separately exactly equal.

## Reproduction and review

```bash
python3 tests/run_grainstorm_sequence_ui.py --out /tmp/u22-fixture-FRESH
python3 tools/u22/qualify.py --fixture /tmp/u22-fixture-FRESH \
 --parent-tree /path/to/clean/U21 --out /tmp/u22-ui-FRESH
python3 tools/u22/resources.py --evidence /tmp/u22-ui-FRESH --parent-tree /path/to/clean/U21
python3 tools/u22/captures.py --evidence /tmp/u22-ui-FRESH --out /tmp/u22-pictures-FRESH
python3 tools/u22/compat.py --parent-tree /path/to/clean/U21 --out /tmp/u22-compat-FRESH
python3 tools/u22/t3.py --parent-tree /path/to/clean/U21 --out /tmp/u22-t3-FRESH
python3 tools/u22/cost.py --evidence /tmp/u22-ui-FRESH --out /tmp/u22-cost-FRESH
```

The convenient private review ZIP contains25 actual PNGs (20 representative,4 extreme and1 unavailable-measurement diagnostic), four personality sheets, the cross-personality sheet, capture manifest and this report. Source publication does not include firmware/private evidence binaries. No hundreds of redundant screenshots are generated; non-COFFEE exact comparisons use one private pixel stream per profile.

GO for collaborative visual review and a fresh U2.2 target link. NO-GO for declaring target resources, physical readability, stack or deadline qualification complete. Stop here: no FX LAB/STORM/connected-editor redesign, flashing, release or U2.3 implementation. All119 parameters, eight persistent user slots, five factory sources, mandatory future physical editor upload and storage safety remain unchanged. No LFO2 or GRAINSTORM synchronization. The historical24-file manifest remains unavailable and is not claimed verified.
