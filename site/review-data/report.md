# V1.5b.2 — complete laboratory visual review

This is an editor-only presentation candidate. Parent **c466a8e17759e86b519c3c3949c249cdd7738637**; branch `feat/coffee-grains-laboratory-complete-ui`. No integrated V1.4 firmware is reconstructed. No firmware source, DSP, storage, samples or preset definitions change.

## What runs, and what is a proposal

| Deliverable | Meaning |
|---|---|
| `site/editor.html?mock=1` | Working, silent MOD119 offline editor; existing transport/capability protections |
| `site/review.html` | Separate visual index; does not control the editor |
| `site/native-complete.html` | Source-indexed static native proposals; **not firmware screenshots** |
| `site/storm-laboratory-reference.html` | Static future web proposal; all action buttons disabled; no STORM protocol |
| `site/home-laboratory-storyboard.html` | Illustrative browser motion study; **not measured audio activity** |
| `site/review-assets/` | Actual editor screenshots and browser-rasterized native concepts |

Run `python3 start-review.py --review`. The original default launcher still opens the editor. Nothing needs a compiler, MIDI device, CDN or audio file. The local server binds only 127.0.0.1. The source-only ZIP must be extracted before launch.

## Authoritative references and coverage

Read-only Git references were fetched into a separate bare reference store and checked at exact SHAs:

- MOD119: **a8098663a86c91024969160e08d7f7f633edb3e6**.
- Independent P5.3: **3d4ef1b5067a6444a0bf8f864bb9f620ccb49edb**.

Only source-derived metadata/control labels are included here. No reference repository objects, firmware artwork, samples or compiled binaries enter this branch. See [coverage matrix](complete-laboratory/coverage.md), [machine inventory](../design/native-page-inventory.json), and [source-verification result](../qualification/complete-source-inventory.json). The inventory records source paths, line references, scopes, physical assignments, exclusions and SHA256 of inspected files. The verification runner checks every PAGES definition against the archived source, not previous audit documents.

The MOD119 table contains 47 page definitions. Some are hidden, merged or other-engine-only in GRAIN-only firmware. Twelve additional conditional P5.3 pages are represented separately. There are **128 native concepts**, including grid-row selection, all seven FX pages, nine INSERT types, three reverb models, settings tabs (hidden legacy rows excluded), held layers, source confirmations, naming, diagnostic pages, and STORM states. This is coverage of implemented surfaces and important distinct states, not every possible numerical parameter combination.

Important reconciliations:

- `params.c:577–632` and `ui.c:436 page_visible`: GRAIN has two three-row EDIT grids. ENV has two rows; LFO has three. SELECT chooses a row; K1–K4 retain column assignments. The legacy PERS/FILTER/VOICE pages are not independent GRAIN-only destinations.
- `params.c:519` **LFO 2** is SYNC/TRIG/POL for the existing LFO, not LFO2. No second source is introduced.
- `ui_input.c:500 tracks_edit`: MIXER K1 LEVEL, K2 PAN, K3 REV, K4 MUTE for the selected track. Four visual strips do not remap the four encoders to four track levels. The GLO held layer does have four track-level encoders.
- `ui_input.c:951`: SONG K1 SECTION, K2 TRACK, K3 PATTERN, K4 REPEATS. `ui_input.c:890` STEP K1 cursor, K2 note, K3 time/length, K4 accent/slide flags. DETAIL retains CHANCE/RATCH/NUDGE/VEL.
- `ui_events.c:348 ev_knob`: automation controls depend on the selected row. K1 selects; K2 step and K3 parameter apply to records/add; K4 value, PLAY or quantize is context-sensitive. Busy states refuse edits.
- `ui_help.c:17`, `ui_layer.c:59`, `ui_name.c:5`, `ui_draw.c:1537` establish shortcuts, name-entry and OCT−/OCT+ confirmations. The concepts do not invent new confirmation encoders. `ui_menu.c:213 menu_visible` hides COLOR/STYLE/LARGE/SCOPE/HOME/CHORD ENTRY/SELECT/AUTO SELECT/SCREEN WAKE; those IDs remain in the catalogue, not the visible menu concepts.
- Native reference a809 has its historical factory bank. The working editor's later 20 definitions are preserved separately; this task does not assert native a809 contains those 20 presets.

## Working editor presentation

All eight existing tabs retain their capability rules. Track-local FX and shared master FX now have distinct rack treatment, explicit scope legends and original static diagrams. ENV, LFO, MOD and GRAIN receive recognition graphics. GRAIN motifs and accents follow actual TYPE (CLOUD, FROZEN, STUTTER, SHIMMER), not a permanent track color. Storage, settings, unsupported hints, library and backup panels share borders, spacing, focus and numerical typography.

Native range/select controls and their listeners remain. The only application JavaScript additions create static DOM diagrams and legends when groups are built. No timers, polling, events, writes or protocol requests are added. Source protocol, stable-ID, backup and read-only modules remain byte-identical; parameter handlers and all saved definitions remain unchanged.

Connection modes retain truthful text: offline/silent RAM-only mock; historical mock; simulator read-only/not-ready; hardware not connected; confirmed connection only after an authoritative device dump. Existing errors and unsupported hints remain visible. OTA0 lacks the editor/updater transport; OTA1 enables relevant transport subject to actual target build and capability negotiation. This source-only package qualifies neither physical profile.

The native browser confirm/prompt/file picker remains platform-provided. The test records the actual reset confirmation and cancels it. These OS dialogs are not page DOM, so the atlas does not fabricate browser-chrome screenshots. Their presentation cannot be themed safely in this slice. Backup, user-bank and sample-upload success is not faked: current MOD119 offline mode does not emulate those capabilities. The historical mock is explicitly labelled and is not substituted for MOD119 qualification.

## FX LAB

Seven native pages: FX, SLICER, INSERT, INSERT 2, DLY, REVERB, CHORUS (`params.c:521–527`). INSERT OFF/SOFT/HARD/FOLD/FUZZ/CRUSH/PHASR/FLANG/CHOR are append-only type identities (`params.c:75`). `ins_desc` at 204 selects DRIVE/TONE/LEVEL, BITS/RATE/LPF, or RATE/DEPTH/FDBK; raw A/B/C remain 0–127, with descriptor-specific formatting. INSERT 2 retains K1 MIX. Reverb TYPE is ROOM/SPRING/HALL. No fake bypass or meter is introduced.

Actual routing (`fx.c:633`, `track_insert`, `mix_part`): track DIST → INSERT → SLICER, followed by track gain/pan/sends into buses/master. Shared delay/reverb/chorus are **not a newly invented serial chain**. Numerical control IDs, modulation destinations and dry/filtered transitions are untouched. The diagrams are recognition aids, not actual waveforms. The dedicated FX contact sheet includes all seven pages and type variants.

## GRAINSTORM reference

P5.3 `params.c:597–619` defines STORM, LINKS 1/2, INFO, RELATION, FOCUS, CONDUCTOR, GESTURES, MEMORY, MORPH, SEQUENCE and STEP EDIT, under their original feature gates. `ui_grainstorm.c:g2_edit` is the physical assignment authority; `ui_grainstorm_draw.c:g2_controls` supplies labels and acknowledged-state rules.

- Main K1 right PLAY/left STOP; K2 ENERGY; K3 engines mask; K4 duration.
- Each LINK page has two source target/probability pairs.
- RELATION: source, FOLLOW/ANSWER/CONTRAST, interval −24..24; K4 LINK TO is read-only.
- FOCUS: four source influences. CONDUCTOR: ENERGY/MOTION/CHAOS/SPACE, raw 0–127.
- GESTURES: GATHER/SCATTER/RISE/SUSPEND/BREAK/DISSOLVE. K1 selects; K2 right triggers/left cancels; K3/4 unassigned. Distinct particle arrangements are schematic, not generated music.
- INFO retains K1/K2 left legacy ARP recovery; K3 acknowledged HOLD and K4 acknowledged RELEASE where compiled. Pending is not confirmed enabled.
- MEMORY: four cells, capture/recall, explicit right-arm/left-confirm clear. MORPH: two cells, 1/2/4/8/16/32 seconds, start/cancel.
- SEQUENCE: eight steps; RUN/STOP and LOOP/ONCE; K4 navigates to edit. EMPTY/WAIT/RECALL/MORPH/GESTURE have context-dependent arguments. EMPTY has no duration editing; edits apply at the next start.

IDLE/STARTING/PLAYING/DRAINING/BLOCKED/FAULT, stale/pending, empty endpoints, busy/refused, score fault and HOLD/RELEASE pending are separate static treatments. No mock activity is presented as a running STORM instance. The future web reference has no mailbox, runtime or transport. HOLD is a seed cache, not an editable curve. IMITATE/INTERRUPT/REST, GEL/DNA and freehand HOLD curves are not implemented controls and are excluded.

The three T3 pages are a conditional engineering readout, not the musical HOME. Their snapshots show unavailable/invalid rather than zero-success. Full IRQ bound remains INVALID without calibration; no physical stack/timing claim is made.

## Shared system and portability

[Authoritative tokens](../design/laboratory-tokens.json) remain the single palette/spacing source. RGB565 references are generated, not native firmware changes. Source SVG concepts use expanded quantized RGB565 colors. Working web controls use the full CSS colors. Typography: Inter Tight 2022 OFL; Fukiai icon font MIT; system fallbacks, no redistributed system fonts. Native labels are 11px reference size, values 13px or focal 18px. Physical readability still needs actual display testing.

Panel headers: uppercase 12px with modest tracking. Values: tabular numerals. Borders: line role; selected: teal/personality accent; focus: amber 2px outline with offset. Disabled remains native `disabled`, reduced opacity plus explanatory text. Errors use words, not color alone. No new alert meanings or bypass states are encoded by color. Shared graphical grammar: rounded instrument wells, sparse schematic graphs, patch-bay routes, rhythmic segments, four memory cells. Native uses grid rows and physical assignments; it is not a miniature web form.

Future integration should port tokens and selected compact geometry only, after source/navigation review. Do not copy this HTML renderer into audio code. No new musical IDs or persistence fields are needed for these concepts. Connected-device UI must always derive labels and capability from its negotiated descriptors.

## Living Laboratory proposal

The three-state storyboard includes idle, active and energetic illustrative motion, with reduced-motion support. No uncleared scientist artwork is copied. Original CSS vials, steam and bubbles are the fallback.

Proposed future native budget, **estimates only**: 24×32 RGB565 vial sprite = 1,536 bytes/frame; four reusable frames = 6,144 bytes; 16×16 steam tile = 512 bytes/frame, four = 2,048 bytes. One shared tile buffer or existing canvas subregion; no full framebuffer allocation proposed. Position four stations inside the 240×240 viewport, clipping at panel boundaries. Start at ≤10 fps active, ≤2 fps decorative idle, with zero redraw when the visible state is static. Cadence is a proposal, not measured FM1 capability.

Use dirty rectangles only, render in foreground, and obey existing `lcd_sync`/DMA buffer ownership before reuse. Do not clear the full screen for animation ticks. Coalesce UI edits before decorative frames; defer animation when the UI is busy. Target deadline/stack/RAM/link tests and physical flicker testing remain mandatory before implementation. Never borrow audio RNG or synth state. No callback formatting, allocation or animation work.

`home_levels.h:10–60` already provides four bounded post-C1-join peak/envelope publications (aligned independent words) and foreground reads, with a 50ms reference frame interval. This is a potential amplitude source, **not ownership/voice-liveness evidence** and not implemented here. Track/type and sequencer activity require separate authoritative status with defined freshness. If unavailable, show static artwork and an unavailable label; decorative steam must not impersonate audio. Character blinking needs cleared sprites first.

## Validation and limitations

See [fresh results](../qualification/complete-results.json) and reproduction commands below. Original older results remain historical. No unrelated DSP/target tests run. The inherited signed-shift effects UBSan issue remains unresolved outside this presentation slice. No firmware flash, native LCD or FM1 timing qualification is claimed. Original historical 24-file manifest is unavailable; this task does not claim verification of it. Existing accessible worktree HEAD/status and immutable parent assets are preserved.

```sh
node tests/protocol.mjs
node tests/presentation.mjs
python3 tools/gen_lab_tokens.py --verify
python3 tests/source_inventory.py
# Optional fresh pinned-source audit; requires the two archived reference trees:
python3 tests/source_inventory.py --references /path/to/references
python3 tests/browser.py --out /tmp/lab-controls-FRESH
python3 tests/presentation.py --out /tmp/lab-modes-FRESH
python3 tests/complete_browser.py --web-only --out /tmp/lab-web-FRESH
python3 tests/native_concepts.py --out /tmp/lab-native-FRESH
python3 tests/review_controls.py --out /tmp/lab-inputs-FRESH
python3 tests/presentation_delta.py
python3 tools/check_review_archive.py /path/to/review.zip /tmp/review-extract-FRESH
# Chromium, Python Playwright, Pillow and system DejaVu font are test-only requirements.
```

Publication: source-only GPL/MIT/OFL eligible with notices retained. No recordings, encoded audio, WASM, restricted scientist/boot artwork or firmware binaries. New SVG/CSS graphics include their complete editable source. **Local commit only; publication needs explicit authorization.** GitHub delivery after approval should use this branch, preserving the previous review branch. Workspace paths are not assumed downloadable.

## Measured scrolling and review readiness

Final Sound-page document heights: 1440px viewport: 1589px, 1920px viewport: 1334px, 768px viewport: 2857px, 375px viewport: 5321px. All 32 viewport/tab combinations have scrollWidth equal to viewport width. The approved parent Sound page at 1440px was 1,338px high. Added scope/recognition cues increase vertical height; compact strips reduce their cost but do not claim a net reduction from b.1. Mobile remains a long single-column editor. Further density refinements should follow user review rather than hiding controls.

GO for collaborative visual review. Native firmware integration, physical readability, final HOME animation and connected-device qualification remain separate. No final musical/UI acceptance is claimed.
