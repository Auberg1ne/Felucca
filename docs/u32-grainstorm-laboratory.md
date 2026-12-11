# U3.2 GRAINSTORM laboratory

Base: `2e0613c99fe4f59141b4a02e2486036f289e85c2`. Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`. Branch: `feat/coffee-grains-u32-grainstorm-laboratory`.

## Implementation

Production allowlist: `firmware/src/ui_grainstorm_draw.c` and new `firmware/src/ui_storm_laboratory.h`. Foreground drawing only. The existing default-off `FELUCCA_NATIVE_LAB` and palette ID10 gate select the new graphics inside the existing GRAINSTORM two-pass canvas; CUSTOM is excluded. No new publisher, cache, mutable global, framebuffer, allocation, clock, DMA operation or audio code. Existing controls, page IDs, navigation, focus, pending/acknowledgement logic and cache invalidation remain unchanged. INFO retains its original diagnostic/recovery content with alternating laboratory row surfaces. Bottom knobs retain the established renderer and exact assignments.

New shared card/header/note helpers organize settings and confirmed runtime states. LINK diagrams use existing configuration values; no simulated activity or audio meter. MEMORY shows stored/empty/selected only: no authoritative recalled-slot identity exists, so no fictitious active slot. MORPH distinguishes NEXT selection from confirmed RUN endpoints; empty NEXT endpoint availability remains explicit. Published morph state has no continuous position or direction-of-time meter, so none is invented. SEQUENCE displays the eight **edited** cells separately from the published current RUN step. The existing full active score remains private to CPU0; no invented active-pattern mirror. STEP EDIT shows its edited value while separately naming the RUN action.

Forty accessible original STORM/gesture SVG concepts were inspected; their text inventory is preserved in `reference-concepts.json`. They remain illustrative references, not firmware contracts. No concept assets or new fonts were imported. Major visual consolidation remains open for U5.1.

## Actual architecture and coverage

Page descriptors: `params.c:597–620`; page predicate and input dispatch: `ui_grainstorm.c:g2_page/g2_edit`; drawing/cache: `ui_grainstorm_draw.c:g2_draw/g2_controls`. All are existing ARP-family performance pages, not an engine. Feature gates are cumulative below.

| Actual page / gate | Controls and authoritative data | U3.2 visual / evidence |
|---|---|---|
| STORM / ALPHA | K1 PLAY right / STOP left; K2 ENERGY; K3 mask; K4 duration; desired configuration plus view.state | Configuration node graph and confirmed status; all six states plus WAIT/STALE/INVALID |
| LINKS1, LINKS2 / ALPHA | K1/K3 target; K2/K4 probability for sources1/2 or3/4 | Two edited-link cards; probability0/127 and participation remain separate |
| INFO / ALPHA | Original K1/K2 ARP/HOLD recovery; K3 HOLD if built; K4 RELEASE if built; diagnostic snapshot | Original14 rows, alternating surfaces; no lost engineering access |
| RELATION / COUNTERPOINT | K1 source; K2 FOLLOW/ANSWER/CONTRAST; K3 signed interval−24…24; K4 target | Selected source outline; actual relation and ANSWER interval |
| FOCUS / CONDUCTOR | K1–4 source influence0…127 in desired.focus | Four source columns and values; no invented voice telemetry |
| CONDUCTOR / MOTION, CHAOS, SPACE | ENERGY/MOTION/CHAOS/SPACE as compiled; desired base, separately published gesture overlay | Shared bounded meter rows labelled EDIT BASE |
| GESTURES / CONDUCTING | K1 GATHER/SCATTER/RISE/SUSPEND/BREAK/DISSOLVE; K2 right trigger/left cancel; K3/K4 unused | SELECT versus RUN, confirmed phase, BUSY/not-queued and pending preserved |
| MEMORY / MEMORY | Four runtime slotsA–D; K1 select, K2 capture, K3 recall, K4 right arm/left confirm clear; view.memory mask/result + foreground notices | Empty/stored/selected/pending/BUSY/clear-armed; no second bank |
| MORPH / MORPH | K1 NEXT FROM, K2 NEXT TO, K3 duration1/2/4/8/16/32s, K4 cancel/start; view.morph endpoints/activity, view.memory validity | NEXT versus RUN, endpoint availability, operation result; no fabricated progress |
| SEQUENCE / SEQUENCE | Eight existing steps; K1 selected step, K2 stop/start, K3 next loop mode, K4 edit page; view.score EDIT array + packed RUN cursor/step | Eight edit cells, selected outline, independent RUN action/fault/idle |
| STEP EDIT / SEQUENCE | K1 EMPTY/WAIT/RECALL/MORPH/GESTURE; K2 memory/from/gesture; K3 morph TO; K4 duration | Edited action plus unchanged parameter-dependent knobs; RUN remains separate |

HOLD (`grainstorm_hold.h`) retains four value seeds, not live gates; RELEASE (`grainstorm_release.h`) uses its existing input-origin hooks and private RNG. Both stay on INFO and acknowledged command paths. COUNTERPOINT (`gcp_admit`), FOCUS (`gf` helpers), MOTION (`gm_step/gm_link`), CHAOS and SPACE (`grainstorm_chaos.h`, `grainstorm_space.h`) transform existing generated responses. CONDUCTING (`grainstorm_conduct.h`) supplies the six bounded gestures. MEMORY/MORPH/SEQUENCE implementations remain `grainstorm_memory.h`, `grainstorm_morph.h`, `grainstorm_sequence.h`: runtime-only performance state and existing project-reset fences, not new project storage. All GRAIN personalities and four tracks remain available under existing all-GRAIN/voice-mode activation restrictions. No restriction is bypassed.

Track/personality source colors reuse the existing GRAIN accent array; diagrams do not claim new per-personality acoustic telemetry. Four selected-channel headers/participation masks are captured separately.

## State ownership and redraw proof

`grainstorm_control.h:g2_publish` constructs the existing CPU0 status after serialized command handling. `grainstorm_mailbox.h:g2_status_publish` publishes with the existing barriers; `g2_poll` copies to `g2_ui.view` before acknowledging the slot. New drawing reads that foreground copy and foreground selections/notices/desired values only, plus the existing palette. It never reads mutable CPU2 state, `gy.run`, `gx` integrators, ownership tables or audio buffers.

CPU2 remains responsible for assigned track-render jobs; CPU0 follows the existing join/fallback/barrier and lifecycle reconciliation. U3.2 adds no synchronization and does not change `g2_publish/g2_poll`, scheduler or command linearization. STOP retains dominance. Cache `g2_graph` and all return conditions are unchanged; it already tracks every new visible field. No snapshot serial/age animation is added. Existing canvas composition/blits and `draw_head` run in the same order. T3 HOME remains earlier in `ui_draw_page`; HOME/U2.2/FX drawing is untouched.

Safe-state limitations: edited cells are not the running score; the current packed RUN action is the only exposed active-step detail. MORPH progress is unavailable. Memory selection is not proof of an active recall. WAIT/STALE/INVALID never imply IDLE. No decoratively inferred output activity.

## Qualification

Machine-readable results, exact commands, logs and native stack/resource evidence: `docs/qualification/u32/`. Reproduction entry points: `tools/u32/qualify.py`, `resources.py`, `compat.py`, `regressions.py`, `captures.py`, `cost.py`; each has `--help`. Existing sequence runner generates the instrumented fixture with real firmware canvas/LCD code.

Strict new renderer checks use ASan/UBSan with **no exclusions**:8,484 assertions; full native fixture9,013 assertions including132 non-COFFEE/CUSTOM scene comparisons. Four additional strict selected-track/mask scenes pass. Parent strict renderer also passes. Checks cover every actual page, state validity/staleness, empty/stored selections, NEXT/RUN distinctions, BUSY/pending, all six gestures, edit action types, parameter extremes, immutability and idle caching. Forced-render LCD operations and transferred pixels match the parent for identical histories; default-off pixels and native executable/readonly/data sections match. Non-COFFEE and matching CUSTOM pages match across all12 pages.

Existing SEQUENCE UI runs with LAB enabled: 2,930,933 checks, including actual encoders, navigation, memory/morph/sequence operations, project fencing, BUSY handling and100 cached evolving snapshots. MORPH actual UI: 11,732,455 checks, including1000 cached evolving-base frames and edits under active morph. Existing U2.2 and U3.1 screen hashes remain identical. Existing CPU2 history generator is reused for32 explicitly narrowed cases (all4 voice modes ×4 failure modes ×2 relations, rotating splits, gesture1), each with deterministic replay. These exercise successful/fallback joins, HOLD/RELEASE, memory/morph/sequence, STOP/drain and unrelated LIVE ownership. They are host histories, not physical cross-core qualification.

96 exact parent/candidate PCM/state/RNG/decoder comparisons pass, with default-off complete production-TU assembly identity for ordinary, ALPHA, ALPHA+T2+T3. Existing audio/CPU2/MORPH regressions retain their inherited signed-overflow/shift exclusions unchanged; they are not claimed as strict DSP UBSan passes. The inherited CRUSH issue remains untouched. No new sanitizer exception, fixture repair or golden update. An attempted ALPHA-only compile without required ownership flags is an unsupported configuration; supported feature-gate checks include the existing six ownership dependency flags. No production workaround was added.

## Resources and target status

Native size-optimized fixture: text +4,166B, rodata +320B, data/readonly relocation data/BSS/POOL +0. Exact default-off section hashes/sizes match. `g2_draw` frame272B (parent320B); new out-of-line helpers8–64B. These are compiler frame estimates, not complete call-chain high-water. Three complete fixtures including I/O: median parent51.84ms, candidate64.67ms; noise and filesystem activity are included. Raw native cost/stack evidence is retained separately from target evidence. No native metric qualifies FM1 fit, stack high-water or audio deadlines. Drawing loops are bounded: STORM4 nodes/arrows, LINKS2 rows, relation/focus/conductor≤4, MEMORY4, SEQUENCE8; no allocation/recursion. Existing two-pass full-body transfers remain the same; idle snapshots do not add transfers.

Actual U3.1 figures are **user-reported** from `/workspaces/u31-target-results.85KDGG`; hashes/warnings/header anchors are recorded in `u31-user-target.json` without copying private binaries. OTA0 app521964/RAM53336/POOL333096; OTA1 app545684/RAM55848/POOL337552. Status remains `LINKED_REQUIRES_BINARY_REVIEW`, `target_qualified=false`. No raw target artifacts/toolchain are available locally for independent binary review. U3.2 target limits: OTA0 app528108/RAM53336/POOL333096; OTA1 app551828/RAM55848/POOL337552. OTA1 reserve must remain≥29736B. New comparison field is `delta_from_user_reported_U31`.

[Target handoff](u32-target-handoff.md) preserves existing Codespaces evidence, reuses the checkout/pins, moves rather than duplicates build trees and uploads/flashes nothing. Actual U3.2 linker budget, dispatch/package reconstruction, default-off target/date comparison, reproducibility (including independent OTA1 repeat), physical stack/IRQ/LCD/DMA and hardware behavior remain outstanding. Do not equate linked anchors or host pixels with physical qualification.

## Preservation and review

Only the two allowlisted production UI files differ. All119 parameters, GRAIN/FX DSP, independent bipolar filtering, CPU2/ownership, five factory samples, eight persistent user slots, editor protocols/storage and recovery remain unchanged. Physical web-editor upload to all eight slots remains mandatory U4 work. The original24-file manifest is unavailable; no fingerprint claim is made. Existing worktrees, private review packages and historical artifacts are preserved.

Private review ZIP contains49 actual lossless240×240 captures, five contact sheets, a page/state manifest, this report and target commands. Illustrative concepts are not mixed with captures. Public Git evidence excludes firmware binaries, SDK/toolchains, private target archives, sample assets and review images. GO for host-qualified U3.2 visual review; target/physical qualification pending. Visual decisions remain provisional until U5.1. No U4/U5 implementation, merge, flashing or release.
