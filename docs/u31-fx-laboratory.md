# U3.1 native FX laboratory

Parent: `fa7de2d5d4470fc9e88226fa1e25037617237687`. Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.

## Implementation and scope

Only production changes: `firmware/src/ui_graph.c` (existing graph dispatch) and new `firmware/src/ui_fx_laboratory.h` (bounded drawing helpers). The inherited `FELUCCA_NATIVE_LAB` default is still zero. Helpers compile out when disabled. Rendering requires COFFEE palette ID10, an existing FX-family page, and non-HOME presentation. Matching CUSTOM is excluded. Existing large-control strips retain their original presentation. No new parameters, controls, navigation, persistence, caches, audio calls, framebuffer, mutable globals, timer, allocation or DMA operations.

Captions distinguish TRACK/DIST+SENDS, TRACK/INSERT, TRACK/SLICER and GLOBAL returns. Every graphic is marked MODEL: it depicts settings, not measured audio or tail state. Delay repeat spacing/decay, reverb room/spring/hall geometry and chorus sweep shape use actual parameters. INSERT reuses the established graph except CRUSH, which uses a bounded staircase schematic instead of invoking the inherited signed-shift quantizer from drawing. OFF/MIX0 labels describe requested settings and preserve transition/tail semantics. Slicer retains the existing step indicator. Selected controls, focus, editing and all seven pages stay in the original UI lifecycle.

`graph_signature`, canvas/blit/dirty handling and existing global-page refresh remain unchanged. No extra animation clock or forced redraw. T3 HOME takes precedence. Captures contain actual 240×240 native renderer output, not concepts; they do not prove physical LCD/DMA behavior.

## Verified inventory and routing

Numeric IDs and source symbols are in [fx-inventory.json](qualification/u31/fx-inventory.json). Page descriptors: `params.c:548–554`; enums/descriptors: `core.h`, `params.c`.

| Existing page | Controls | Actual scope |
|---|---|---|
| FX | DIST33, CHOR34, DLY35, REV36 | DIST local; three independent selected-track sends |
| SLICER | MODE45, PAT46, RATE47, DEPTH48 | Track OFF/GATE/STUT |
| INSERT | TYPE96, A97, B98, C99 | Track insert |
| INSERT2 | MIX100 | Same track insert |
| DLY | TIME/FDBK/COLOR/MIX | Shared global delay return |
| REVERB | TYPE/SIZE/DAMP | Shared ROOM/SPRING/HALL return |
| CHORUS | RATE/DEPTH | Shared global chorus return |

INSERT types: OFF, SOFT, HARD, FOLD, FUZZ, CRUSH, PHASR, FLANG, CHOR. Drive models expose DRIVE/TONE/LEVEL; CRUSH BITS/RATE/LPF; swept models RATE/DEPTH/FDBK; all use existing MIX. Drive TONE and CRUSH LPF are existing two-stage one-pole filters, not a new bipolar FX FILTER. There is no new FILTER page.

`fx.c:mix_part`/`mix_spread`: engine output → local DIST → INSERT → SLICER → gain/dry PAN/sends. Existing width and V-SPRD contributions are untouched. C1 renders its assigned parts; CPU0 follows the existing join/barrier and reconciliation before `fx_buses` and master processing. Chorus/delay and ROOM/SPRING wet paths are mono; HALL adds its existing stereo side return. The three send paths are not presented as a serial chain. Master limiter/LOWCUT/BASS+ and temporary performance effects (`perform.c`) are unchanged and do not become invented ordinary FX pages.

### Independent GRAIN bipolar filter

`eng_grain.c:gr_filter` runs inside the GRAIN renderer before the track effects. Parameter106 remains CUTOFF −50…+50, default0, exact neutral bypass with inherited smoothing/sign transitions;107 remains RESONANCE. Its envelope/LFO/matrix processing, per-voice state and routing are unchanged. INSERT TONE/LPF never disables it and vice versa. Actual encoder tests verify cutoff/resonance survive insert edits. The capture `grain-filter-independent.png` shows the preserved GRAIN control, not an FX filter.

## Fresh host evidence

Machine-readable results and logs: `docs/qualification/u31/`.

- New LAB FX renderer: strict ASan/UBSan, no sanitizer exclusions; 10,244 assertions (10,443 in the full native fixture including legacy comparisons), limits/focus/bypass/navigation/filter independence and replay pass.
- 29 actual lossless captures, four contact sheets, consistent fixture; explicit extremes separate. All nine insert types, slicer modes, shared buses, preserved GRAIN page and large strip included.
- Default-off pixels and native text/rodata/data sections match parent exactly. Complete production-TU assembly matches for ordinary, ALPHA, ALPHA+T2+T3 profiles.
- 99 non-COFFEE/CUSTOM INSERT scene comparisons match exactly. Tested redraw call counts and transferred pixels match; unchanged idle scenes perform no transfers. This does not claim exhaustive every-palette/every-page cross-product coverage.
- 96 inherited audio PCM/state/RNG/decoder comparisons pass. Their inherited harness sanitizer exclusions remain documented in recorded commands; this is not strict DSP UBSan qualification.
- 27 additional four-track comparisons: all four personalities, positive personality D, nine insert types, GRAIN cutoff−50/0/+50, resonance96, DIST/sends. PCM plus grain/RNG/admission/FX histories match parent under ASan. Each cutoff produces distinct output in this fixed probe. The probe holds cutoff through the fixture's normal per-block updates. No production DSP change.
- Preserved U2.2: 10,436 UI assertions,24 capture hashes identical to saved U2.2; 220 non-COFFEE scenes. Existing SEQUENCE UI: 2,930,933 checks with LAB enabled, including BUSY, navigation, immutable active/edit state and caching. Existing CPU2/ownership paths are unchanged and included in default-off TU/audio checks; these are not physical dual-core measurements.

Inherited failure: strict unmodified parent LAB rendering hits `fx.c:680` negative-left-shift in CRUSH graph. Retained in `strict-parent.log`; not repaired or suppressed. New LAB renderer avoids calling that quantizer for its schematic and passes strict checks. Non-COFFEE legacy rendering/DSP retain the inherited issue. Combined audio uses ASan only, explicitly not a claim that existing effects DSP is UBSan-clean. No historical goldens or tests were weakened.

## Resources and bounded work

Native GCC size-optimized mapped fixture: code +1,584B, rodata +416B, relocation readonly data/data/BSS/POOL +0. Default-off sections and all section sizes identical. `draw_graph` frame remains272B; caption helper48B bounded frame; these are compiler frame estimates, not complete call-chain high-water. Largest new draw loops: chorus128 point visits, reverb8, delay7, CRUSH at most17. No audio-thread work.

Three complete-fixture runs including file output: median parent91.41ms, candidate90.18ms. Noise/I/O dominate; no speedup or target deadline claim. Raw native cost and stack evidence included. Native code size does not establish PI32V2 fit.

## Target status and limits

Actual U2.2 numbers are **user-reported** from `/workspaces/u22-target-results.xa2PYf`, recorded with hashes in `u22-user-target.json`: OTA0 app519976/RAM53336/POOL333096; OTA1 app543824/RAM55848/POOL337552. Both collector exits0 but status remains `LINKED_REQUIRES_BINARY_REVIEW`, `target_qualified=false`. Seven matched headers/anchors and seven inherited warnings per profile are preserved. Private target binaries are not available here. Source dispatch remains unchanged; U3.1 adds only gated FX drawing at existing dispatch.

U3.1 target not built here: no qualified local JieLi/SDK. Limits: OTA0 app524072/RAM53336/POOL333096; OTA1 app547920/RAM55848/POOL337552. New collector compares explicitly against U2.2, using `delta_from_user_reported_U22`; historical misnamed evidence is not rewritten.

Pending: actual sections/link/package reconstruction, linked dispatch, target default-off/date-only comparison, independent repeat-build reproducibility (including OTA1), complete stack/IRQ deadlines, physical LCD/DMA and UI legibility. No target/physical qualification is implied. Physical FM1 editor sample upload remains mandatory U4 work; unchanged eight user slots, five factory sources,119 parameters and all GRAINSTORM features are preserved.

## Reproduction and review

See [u31-target-handoff.md](u31-target-handoff.md) for a single disk-conscious Codespaces block after visual approval. Existing builder and pinned toolchain/SDK required; no reinstalls/new worktrees. Collector moves, rather than duplicates, build trees and preserves previous evidence. It uploads nothing.

Host recipes (all output paths fresh, outside checkout):

```sh
python3 tests/run_grainstorm_sequence_ui.py --help
python3 tools/u31/qualify.py --fixture /workspace/artifacts/u31-fixture --parent-tree /workspace/work/coffee-grains-u22-personality-laboratory --out /tmp/u31-fresh-ui
python3 tools/u31/resources.py --evidence /tmp/u31-fresh-ui --parent-tree /workspace/work/coffee-grains-u22-personality-laboratory
python3 tools/u31/compat.py --help
python3 tools/u31/combined_audio.py --parent-tree /workspace/work/coffee-grains-u22-personality-laboratory --compat /workspace/artifacts/u31-compat --out /tmp/u31-fresh-combined
python3 tools/u31/captures.py --help
```

Exact fixture commands and compiler flags are indexed with evidence hashes. Prior U1/U2 branches and other worktrees are unchanged. Historical24-file manifest unavailable: no claim to its fingerprint verification. Review ZIP stays private; Git publication contains source/tools/documentation/compact logs only, no firmware binaries, private target evidence, SDK/toolchains, sample recordings or captures.

GO: focused host implementation and collaborative native visual review. Pending actual target budget/link/binary review and physical qualification. Stop at U3.1; no U3.2.
