# U1 — Unified Firmware Foundation: preparation checkpoint

**Status: PARTIAL / NO-GO for completed target qualification.** No PI32V2 firmware was compiled here. OTA0 and OTA1 are separately blocked before compilation. This checkpoint preserves the integration foundation, existing host qualification, exact reproducible profiles and native implementation mapping. It does not claim hardware readiness or install the laboratory UI.

## Identity and isolation

- Branch: `feat/coffee-grains-unified-firmware`.
- Authoritative parent: `3d4ef1b5067a6444a0bf8f864bb9f620ccb49edb` (P5.3).
- Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`, recovered from the previously verified engine bundle and checked out detached inside this new workspace. No other worktree's engine was changed.
- Read-only design reference: `54a915dde4ff737d99a5f45eb80749fe320e293d`.
- Workspace: `/workspace/work/coffee-grains-unified-firmware`.

There are no changes to `firmware/`, `assets/`, `web/`, `.gitmodules`, the original build entrypoints, compiler policy or sample conversion. P5.3's original branch and both visual-review worktrees remain unchanged. No PB-O1/PB-M1, LFO2, factory replacement, twenty-preset import, protocol or format migration is included. Original historical 24-file manifest remains unavailable; no verification claim is made for it.

## Complete-feature profiles

`tools/u1/qualify.py` removes inherited `FELUCCA_*` environment values and explicitly supplies the following. Both profiles have the same flags except OTA.

| Setting | OTA0 | OTA1 |
|---|---:|---:|
| SIZE / CPU2 / FLASH / FACTORY_22K / BOOT_ART / HOME_ART | 1 | 1 |
| SLICE / ICONS / CDC / UAC | 0 | 0 |
| OTA | 0 | 1 |
| TARGET_T2 / TARGET_T3 | 1 | 1 |
| GRAINSTORM_ALPHA / HOLD / RELEASE / COUNTERPOINT | 1 | 1 |
| GRAINSTORM_CONDUCTOR / MOTION / CHAOS / SPACE | 1 | 1 |
| GRAINSTORM_CONDUCTING / MEMORY / MORPH / SEQUENCE | 1 | 1 |

The existing builder expands ALPHA into the required lifecycle/shadow/staged-input/owned-input/owned-release flags. It still validates each dependency. No private compiler switches are invented. The stock compact wrapper forces OTA0; therefore the collector uses the unchanged `build.sh` with explicitly equivalent compact flags for both profiles. T3 remains engineering instrumentation and can replace musical HOME with its diagnostic readout; it has not been silently removed to save space. CPU2 being compiled in does not prove it is enabled or exercised physically.

There is no automatic PLAY/HOLD/score START. MEMORY/MORPH/SEQUENCE remain runtime-only. Parameter count119, source/destination IDs, four modulation routes, FUND projects, preset8/9, 3840-byte slots and192-byte records remain unchanged.

## Target blocker and actual attempts

Missing:

- `/home/agent/.jieli/toolchain/pi32v2/bin/clang` and `ld`.
- `/home/agent/fw-AC79_AIoT_SDK`.

Both original entrypoints were executed with complete-feature flags:

- OTA0 `./build_coffee_grains.sh`: exit **1**.
- OTA1 `./build.sh`: exit **1**.

Both report exactly: `build.sh: no toolchain in /home/agent/.jieli/toolchain (run tools/get_toolchain.sh)`.

Read-only endpoint probes returned HTTP **403** / curl exit22 for both `https://pkgman.jieliapp.com/s/linux-toolchain` and the Gitee AC79 SDK repository. No compiler/SDK was downloaded, no substitute host firmware was produced and no partition was changed.

The old `get_toolchain.sh` fetches a floating archive. It is not a reproducible installation pin. The previous installation name `jieli-linux-toolchains-20260730.1` and clang4.0.1 are historical reported identifiers, not independently verified installed tools here. The collector requires approved clang/ld binary hashes and a full SDK commit before attempting a target build. Use the already-qualified Codespaces installation/manifest; do not generate a new trust decision by downloading an arbitrary newer archive.

SDK package inputs are locked by the baseline's three `SDK_SHA256` entries for AC79NN_SDK_V1.2.1_2023-12-13. The collector makes mismatch fatal; the unchanged builder itself only warns. SDK licence/attribution obligations remain the existing project obligations.

| Actual U1 target evidence | OTA0 | OTA1 |
|---|---|---|
| Status | BLOCKED before compiler | BLOCKED before compiler |
| Source SHA at attempt | exact P5.3 | exact P5.3 |
| Compiler/linker/SDK installed versions | unavailable | unavailable |
| Application bytes / XIP margin | unavailable | unavailable |
| Static RAM / margin | unavailable | unavailable |
| POOL / margin | unavailable | unavailable |
| Target stack / linked sections / symbols | unavailable | unavailable |
| Compiler warnings | not reached | not reached |
| BIN / ELF / FWSC hashes | no outputs | no outputs |
| Linked feature verification | unavailable | unavailable |

Source linker capacities remain XIP581564 B, static RAM73728 B, POOL368640 B. They are limits, not measured U1 usage. Historical P5.2 resources514444/52984/333096 B are not relabelled as P5.3/U1 measurements.

## Deterministic generation and feature preparation

For each profile the unchanged generator ran twice. All seven headers matched within and between OTA profiles. The 22.05kHz SLICE0 library is five zones, seven set records and **113468 encoded bytes**; it remains the existing older S1 library, not the later approved V1.3 originals.

`felucca_samples.h`: `9643f0d8d1ed7c5d0b07dafa1013634ec172120393804858561b201bc0c755c4`, matching the committed P5.3 report. Full hashes are in `docs/qualification/u1/generated-headers.json`.

Host preprocessing checks used the actual builder CFLAGS, including its private foundation expansion. All12 STORM feature gates and T2/T3 are enabled in host macro evidence. This **does not verify a PI32V2 binary**. After a successful target build, inspect target preprocessor output, retained PAGES/dispatch and disassembly; ASCII anchors alone are insufficient. The collector deliberately reports `LINKED_REQUIRES_BINARY_REVIEW`, not fully qualified.

## Fresh host qualification

Machine results and raw-log hash index: `docs/qualification/u1/results.json` and `evidence-index.json`. Production/test sources were not patched to pass failures.

| Applicable gate | Result |
|---|---|
| SEQUENCE runtime and immutable score snapshots | PASS, 4,112,434 checks and deterministic replay |
| Shared LIVE/SEQ/STORM ownership | PASS, 11,351 checks |
| MEMORY / MORPH / conducting gestures | PASS, 194,780,380 / 21,094,989 / 52,758,073 checks |
| Score mailbox | PASS,100000 actions under strict ASan/UBSan and TSan |
| Full P5.3 actual UI | PASS,2,930,933 checks and deterministic render replay |
| CPU2 normal/fault/fallback histories | PASS,864 histories plus144 MORPH-midpoint histories, repeated deterministically |
| Exact P5.2→P5.3 compatibility | PASS,96 C0/25/50/100 PCM/state/RNG/decoder pairs |
| Default-off compiler identity | PASS, complete translation unit assembly in ordinary / ALPHA / ALPHA+T2+T3 profiles; matched UI ELF identical to parent with SEQUENCE disabled |
| Existing T1/T2/T3, lifecycle, filters/transition/response, envelope, STUTTER gate | PASS; original runner and sanitizer policies retained |
| Matrix destinations, editor/provenance and positive/negative DSP responses | PASS; unchanged existing matrix runner |
| Current GRC persistence/backup, WIN compatibility and physical bank ownership | PASS under strict ASan/UBSan |
| Existing browser backup | PASS |
| Current S1 decoding / sample metadata | PASS,226929 frames,5 zones, aliases/eight user IDs; browser mapping48 checks |
| Current sample direct+HOLD behavior | PASS,20 source/personality combinations,339540 checks and replay |
| A4.2 historical navigation | PASS,905256 checks and30 wire assertions in its **four-page ALPHA-only test profile**; complete P5.3 navigation is separately tested above |
| U1 collection/mapping tools | PASS,289 checks;128 real renderer mappings |

The unchanged broad exploratory suite produced15 passing jobs and12 review exits. These exits are preserved, not reclassified as passes:

- The original granular storage oracle and WIN fixture require count118/preset6/7. They cannot qualify FUND/count119. All24 audio captures completed before that storage failure; the supported96-pair current comparison above passed. Golden files remain unchanged.
- Legacy factory/sample-order fixtures contain pre-S1 names and multi-engine selection expectations. The current S1 decoder/order gates pass separately.
- Historical sample-delete bounds under the SLICE0-generated header, grain-only preset-store assertion and generic persistence/backup/INSERT fixture exits remain unresolved broad-fixture coverage gaps. Generic fixtures hit null PC under ASan; do not label this a new GRAIN DSP finding or suppress sanitizer checks. Runtime and old test source bytes are identical to P5.3.
- `sample_test` was initially invoked without its required PIANO_HD fixture argument. This is an invocation/prerequisite gap, not an instrument failure. The reproducible U1 runner does not claim that fixture was qualified.
- The full inherited `web/test_web.mjs` exits13 at unsettled top-level `await editorSessions()`. Focused current matrix/provenance/sample-order and backup tests pass; the full browser suite remains unqualified.
- The old A4.2 comparison runner requires its exact A4.1 parent. An initial missing-argument invocation and an attempt to apply its four-page expectation to twelve-page P5.3 are retained as U1 test-driver errors. The final helper runs its explicit original ALPHA-only profile; the current full-profile test remains unchanged.

No existing test assertions, goldens, production gates or sanitizer exclusions were changed. Existing whole-DSP runners retain their published signed-overflow/shift exceptions; new mailbox tests use strict coverage. These inherited limitations prevent claiming a globally clean historical suite. The known effects signed-shift qualification item remains open.

## Native resources and stack evidence

Fresh **native GCC**, not PI32V2, full-P5.3 UI harness: `.text`299934, `.rodata`179640, `.data`520, `.bss`809280 B. This large host harness is not firmware RAM usage. U1 adds no linked runtime source or state; no target byte delta is measured.

Native compiler frames: gy_shape8, gy_stop8, gy_enter32, gy_ui_send8, gx_begin80, ga_block80, foreground ev_knob880 B. These are individual frames, not summed physical high-water bounds. Source-defined CPU0 user/supervisor spans are24320/7936 B with256-byte guard bands (`app.ld:34–35`); CPU2 reserves4096/256 B (`fm1_cpu1.S`, with low-user guard allowance). Actual linked addresses, physical guard behavior and simultaneous call chains still require FM1 evidence. T2 full-IRQ bounds remain invalid without calibration; no deadline safety is inferred from host time.

## Native implementation mapping and first slice

`native-map.json` maps **every one of the128 approved concepts** to a real P5.3 renderer, required data, implementation method, priority and classification. It is metadata only; no PNG/SVG/font collection is linked into firmware.

Implementation order:

1. Shared `draw_head`, `scientist_header`, `menu_head`, `palette_set`: adapt existing colors/status/value hierarchy and native AF_S/AF_M fonts. Preserve palette identities, controls, coherent status and redraw signatures.
2. HOME/GRAIN: reuse `draw_scientists_home` and `draw_grain_grid`; proposed bubbling/particles remain illustrative until bounded native rendering, rights and target costs are qualified.
3. ENV/LFO/MOD: existing parameter grid and `draw_matrix_visuals`; preserve selected rows and four route semantics.
4. FX LAB: `graph_fx`, `graph_insert`, `draw_columns`; distinguish track processing from global buses. New schematic geometry needs a measured native slice, no new DSP or fake meters.
5. STORM: `g2_draw`, `gf_draw`, `gm_draw`, `ge_draw`, `gb_draw`, `gx_draw`, `gy_draw`; reuse coherent g2_ui.view and g2_graph cache. No foreground reads of mutable audio runtime state.
6. Existing mixer/clock/roll/events, storage confirmations/naming and menus; preserve all action restrictions and physical assignments.

Recommended first **implementation** slice after target collection: palette/header adaptation only. Reuse existing buffers/fonts/status storage, add no bitmap assets or persistent settings. Planning envelope **0–2KiB XIP**, **0 new static RAM/POOL**, no large automatic arrays. These are conditional design estimates, not measured savings or proven fit. Native15px font metrics require adaptation; the11px browser proposals are not firmware-ready assets. Do not copy all128 concepts or animated sprites into the target.

## Reproduction and target handoff

Local host preparation (outputs must be fresh directories outside source):

```sh
python3 tools/u1/qualify.py prepare --ota 0 --out /tmp/u1-prepare-ota0-FRESH
python3 tools/u1/qualify.py prepare --ota 1 --out /tmp/u1-prepare-ota1-FRESH
python3 tests/u1_tools_test.py
python3 tools/u1/host_regressions.py --out /tmp/u1-host-FRESH
```

The host runner preserves review exits and returns nonzero for unresolved suites. Sequence compatibility/resources additionally use the existing runners with their exact P5.2 oracle `13da3e5e3be454c25f1981eb1ded90386bcefe64`; local read-only oracle evidence is outside this branch. See recorded command JSON for every run. Do not substitute another commit or require old factory hashes after intentional S1 replacement.

For an already installed, independently approved Codespaces toolchain/SDK, set `JIELI_TOOLCHAIN`, `AC79_SDK`, `U1_CC_SHA`, `U1_LD_SHA` and `U1_SDK_COMMIT` from that approved manifest. Then run each profile separately:

```sh
python3 tools/u1/qualify.py target --ota 0 --out /tmp/u1-target-ota0-FRESH \
  --compiler-sha256 "$U1_CC_SHA" --linker-sha256 "$U1_LD_SHA" --sdk-commit "$U1_SDK_COMMIT"
python3 tools/u1/qualify.py target --ota 1 --out /tmp/u1-target-ota1-FRESH \
  --compiler-sha256 "$U1_CC_SHA" --linker-sha256 "$U1_LD_SHA" --sdk-commit "$U1_SDK_COMMIT"
```

These are local U1 tools, not yet published. Until transfer is separately authorized, the existing remote P5.3 can be built directly without changing firmware source:

```bash
cd /workspaces/coffee-grains-preview
set -euo pipefail
test -z "$(git status --porcelain)"
git fetch origin feat/grainstorm-performance-p53-sequence
git switch --detach 3d4ef1b5067a6444a0bf8f864bb9f620ccb49edb
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
for u1var in ${!FELUCCA_@}; do unset "$u1var"; done
export FELUCCA_SIZE=1 FELUCCA_SLICE=0 FELUCCA_ICONS=0 FELUCCA_CDC=0 FELUCCA_UAC=0
export FELUCCA_CPU2=1 FELUCCA_FLASH=1 FELUCCA_FACTORY_22K=1 FELUCCA_BOOT_ART=1 FELUCCA_HOME_ART=1
export FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1 FELUCCA_GRAINSTORM_RELEASE=1
export FELUCCA_GRAINSTORM_COUNTERPOINT=1 FELUCCA_GRAINSTORM_CONDUCTOR=1 FELUCCA_GRAINSTORM_MOTION=1
export FELUCCA_GRAINSTORM_CHAOS=1 FELUCCA_GRAINSTORM_SPACE=1 FELUCCA_GRAINSTORM_CONDUCTING=1
export FELUCCA_GRAINSTORM_MEMORY=1 FELUCCA_GRAINSTORM_MORPH=1 FELUCCA_GRAINSTORM_SEQUENCE=1
export FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1
# Verify approved compiler/linker/SDK pins before building, as specified above.
# Deliberately choose one profile per attempt; archive failures before proceeding.
export FELUCCA_OTA=0  # change only this to 1 for the editor-enabled build
u1out=$(mktemp -d ../u1-ota${FELUCCA_OTA}.XXXXXX)
git rev-parse HEAD > "$u1out/SOURCE-COMMIT"
set +e
./build.sh > "$u1out/build.log" 2>&1
u1rc=$?
set -e
printf '%s\n' "$u1rc" > "$u1out/BUILD-EXIT"
# Preserve compiler/linker objects and diagnostics even on failure; these are not qualified firmware.
if test -d build; then cp -a build "$u1out/build-evidence"; fi
cat "$u1out/build.log"
if test "$u1rc" -ne 0; then exit "$u1rc"; fi
sha256sum build/felucca.bin build/felucca.elf build/felucca.fwsc > "$u1out/SHA256SUMS"
"$JIELI_TOOLCHAIN/common/bin/objdump" -h build/felucca.elf > "$u1out/sections.txt"
"$JIELI_TOOLCHAIN/common/bin/objdump" -t build/felucca.elf > "$u1out/symbols.txt"
"$JIELI_TOOLCHAIN/common/bin/objdump" -d build/felucca.elf > "$u1out/disassembly.txt"
```

The collector preserves a pre-existing build directory separately, ensuring stale firmware does not masquerade as the next profile. The direct stock-builder recipe requires the operator to identify stale artifacts explicitly on failures. No linker-map flag or link semantics are changed. Collect a genuine map only through a separately reviewed supported link invocation; current section/symbol/disassembly output remains mandatory.

Before marking target PASS: verify all twelve feature gates with PI32V2 preprocessing plus linked PAGES/dispatch and actual disassembly, stock RAM/C1/MMIO checks, SDK/package integrity, identity, all margins, warnings and measured stack evidence. Compare two fresh builds of each profile; explain only a proven embedded-date field, never mask arbitrary differences. Do not disable features, resize partitions, clear effect histories or bypass storage protection to fit.

## Decision

- **GO:** isolated source foundation, host evidence preservation and native implementation planning.
- **NO-GO:** completed U1 target qualification; actual full-feature OTA0/OTA1 fit and linked feature proof are unavailable.
- **NO-GO:** hardware installation/readiness or first native runtime UI modification on an asserted known target budget.

Resume with the qualified installed Codespaces toolchain/SDK and real target artifacts. No push, merge, flashing or release was performed.
