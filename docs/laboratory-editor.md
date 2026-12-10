# V1.5b.1 — laboratory editor visual identity

## Scope and source

Exact parent: `1f13685181957aa1cbda66aa0ee9fa9d05edd7b9`, published source-only offline editor. Branch `feat/coffee-grains-laboratory-editor`. This is an independent editor-only derivative, not a reconstruction, integration or firmware descendant of unavailable V1.4 source. No further V1.4 recovery search was performed.

The actual existing editor architecture is retained: one HTML application, native input/select controls, the same device/mock Link and capability negotiation, same parameter controls, same tabs and local library. Protocol and stable-ID blocks,119 descriptor metadata,20 factory definitions, backup source and read-only transport source are verified unchanged. No DSP, firmware, audio assets, project/preset formats or IDs are present or modified by this slice.

## Design system

`design/laboratory-tokens.json` is the authoritative palette/spacing reference. `tools/gen_lab_tokens.py` generates `site/laboratory-tokens.css` and a **reference-only** RGB565 color table. The web editor and static240×240 concepts consume the same CSS tokens. Native RGB565 values are not installed into firmware.

Roast #211C18, laboratory green #303D35, cream #E4D4B5, caramel #C58D50, teal #689C91 and amber #E5B75D remain the starting palette. Panel/well/muted/line colors add separation and readable contrast. Personality accents: CLOUD #83B6A3, FROZEN #9EC8DE, STUTTER #DE9C60, SHIMMER #C3A4DF. Accents follow the actual selected GRAIN TYPE, not a permanently assigned channel color. Channel buttons retain their IDs and actual selection state.

The Inter Tight variable font is copied byte-for-byte from the accessible older instrument assets, with its SIL OFL licence; Fukiai icons retain their MIT licence. Body/system fallbacks remain. No scientist/boot/reference artwork was copied. The CG seal is simple original typography; laboratory vials in concepts are original CSS geometry with source included.

Changes: COFFEE GRAINS branding and laboratory subheading; clearer focus rings, contrast, spacing, raised instrument-style buttons, native selects with switch-state edge styling, rotary-styled circular range thumbs, bordered panels and four-channel navigation. The thumbs remain **linear range controls** with the original keyboard, wheel, Shift-step and double-click-reset semantics; no new dial/gesture implementation replaces them.

For the existing MOD119 layout only, GRAIN character/filter controls are brought beside source/grain editing. Miscellaneous LFO sync/insert/env-sync controls become a separate GRAIN SETTINGS panel. Track FX sends/slicer and shared master FX are visually split, with identical scope/IDs. All102 rendered parameter controls and their ranges per personality remain present. Generic/legacy layouts retain their underlying structure; all8 navigation tabs remain available subject to original capability rules.

The unavailable installer link is removed from this editor header. No updater is introduced.

## Connection-state presentation

Offline uses OFFLINE MOD119 / SILENT, Load offline editor / Close offline session and a RAM-only ready message, not Connected/Polling older firmware. Historical mock is labelled separately. Hardware says NOT CONNECTED until the actual existing session has a dump. Simulator says NOT READY until a read-only session is established. The original error/status details remain visible, with a polite status announcement. Presentation helpers send no requests, write no sound values and introduce no timers or observers. Actual hardware and successful live simulator sessions are not available in this package; invalid bridge and denied hardware request paths are tested. The immutable read-only transport whitelist is preserved.

Existing limitations remain: silent offline mock, RAM-only device edits, no bank/sample/backup write emulation, no writable simulator bridge, legacy replacement refusal for nonzero D or unsafe WIN provenance, GRAIN-only offline engine profile. Local browser-library persistence is separate from the RAM-only device mock. No musical features were added.

## Native references and accessible source inspection

Five static native concepts: HOME,GRAIN,ENV,MOD,MIXER, each exported exactly240×240. Open `/lab-native-concepts.html` on the local server. Their illustrative values are not actual framebuffer captures, acoustic measurements or approved hardware layouts. Native GRAIN retains the established physical A selector / B,C,D conceptual control arrangement; no internal parameter is renamed. MIXER faders depict level settings, not VU readings.

The accessible older H13 checkout was inspected only as a **visual implementation reference**: `firmware/src/gfx.c` consumes generated `ui_fonts.h`, `ui_palettes.h` and `ui_keycaps.h`; `firmware/src/ui_graph.c:knob_arc`, `knob`, `cv_begin`/`cv_blit` show existing procedural arcs, card graphics and dirty-rectangle drawing. `assets/fonts/InterTight[wght].ttf` and its OFL text were available. These files are not treated as the requested baseline and no native source was transplanted. No verified current scientist sprite sheet or HOME animation source is included in this surviving editor branch; no recovery search or reference-art redistribution was attempted.

## V1.5c HOME animation proposal — NOT implemented

Use four independent laboratory stations, selected-channel framing separate from activity, with later cleared scientist sprites or the original schematic vial fallback. Before any sprite is copied, verify authorship/redistribution rights and actual source dimensions/encoding in the integrated target tree. Do not copy previous concept art into public packages by assumption.

A future idle/active/energetic three-pose state can follow a coherent **actual per-track post-render level snapshot**, with hysteresis and bounded UI cadence. Do not infer acoustic liveness from cached ENV/m_env or a key press alone. Keep any decorative steam/bubble phase on a separate UI timebase; never advance synthesis RNG or show a decorative signal as measured activity. If no valid level snapshot exists, display neutral state, not zero-success data.

Reuse the integrated target's canvas/dirty-rectangle lifecycle and LCD/DMA synchronization. Proposed initial ceiling:10 UI animation updates/second while visible, reduced idle cadence, no redraw when neither pose/meter/selection changes; no page-return restart of musical state, allocations, per-sample work or extra decoder traversal. These are design proposals, not measured safe deadlines. Inspect the actual target's CPU0/CPU2 publication ordering, state ownership, sprite flash/RAM cost, transfer bytes and stack/timing before implementation. This editor-only branch cannot establish those properties. No final HOME animation, sprite decoder or firmware hook was implemented.

## Qualification and interpretation

See `qualification/laboratory-results.json` and source tests. Protocol tests exercise all descriptors across personalities, stable D boundaries, all20 factory arrays, invalid/stale negotiation, protected legacy replacement and atomic malformed bulk refusal. The complete protocol/stable blocks and backup/read-only source modules match the parent byte-for-byte.

Browser tests compare actual before/after control sets/limits, exercise personality switching, channel isolation/edit retention, negative modulation, four representative UI preset loads with deliberate D0/WIN64 preparation, all tabs, two desktop sizes and responsive widths. Native exports are static concepts. Functional Chromium tests use explicit headless/no-sandbox mode, not a browser-security qualification. No physical MIDI, DSP/PCM, LCD or FM1 timing qualification is claimed.

Desktop height is measured after loading and font readiness, not estimated. The first dense layout increased scrolling and was refined by splitting GRAIN/FX groups and widening desktop use. Final measurements are in the results file. Mobile remains a long control surface; eliminating all scrolling was not achieved and would require a separately agreed navigation refinement. No controls were removed to improve the metric.

During test development, an unscoped TYPE selector matched the FX TYPE instead of GRAIN; it was corrected. Fractional screenshot placement was corrected with an explicit reference-only pixel-aligned export mode. Initial failed harness logs are retained outside the package; these were not hidden as product regressions. The final available gates must pass before commit.

Inherited signed-left-shift UBSan effects findings remain an outstanding instrument qualification item. This branch contains no audio renderer or compiled simulator; no DSP changes, audio sanitizer suppressions or new audio qualification claims were made.

## Portability, publication and remaining decisions

Apply CSS/token assets and the small presentation-only HTML/UI changes to a future integrated source tree **after** verifying its descriptor and transport versions. No firmware merge is implied. The source-only package contains no audio/WASM/uncleared artwork, and carries GPL/MIT/OFL notices and source for its reference graphics. Publication still requires explicit authorization; no push is part of this task.

GO for user visual review and deciding the next UI refinement. Native integration/HOME animation remain NO-GO until the correct integrated source, asset rights and target resource/lifecycle gates are available. Palette, branding scale, panel order and native concepts remain candidate design choices, not final user musical/hardware approval.

## Final measured summary

554 protocol/descriptor/preset/safety assertions and23 presentation-state assertions pass. The browser confirms102 unchanged rendered controls/ranges per personality, all8 tabs, four channel edit retention and four representative actual factory loads. All20 factory parameter arrays pass protocol comparison.

Sound document height:1355→1338px at1440px wide (17px shorter);1355→1171px at1920px (184px shorter). At375px the candidate is4526px tall: no horizontal overflow, but mobile vertical density remains a limitation. Controls were retained and made more readable rather than hidden to improve that metric. Cream/panel contrast=9.82:1, muted/panel=7.17:1; this is token evidence, not full WCAG certification.

Current native capture set: five exact240×240 frames. Historical/live mode wording and dark-OS palette pass; actual hardware and a successful live simulator session remain unavailable. New helpers have zero transport calls and produce zero repeated DOM writes for an unchanged fixture state.
