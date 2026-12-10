# COFFEE GRAINS / LABORATORY EDITOR

**V1.5b.1 visual candidate — offline and silent.** Editor-only branch from published source-only commit `1f13685181957aa1cbda66aa0ee9fa9d05edd7b9`. This is not reconstructed firmware. No audio, compiled simulator, factory recordings or unverified artwork is bundled.

## Start locally

Extract the review ZIP, open a terminal in its folder and run:

```sh
python3 start-review.py
```

Windows: START-WINDOWS.cmd or `py -3 start-review.py`. macOS/Linux: `python3 start-review.py`. Use `--port 8766` if8765 is occupied. No npm/compiler/MIDI device is needed to review. Keep the terminal open; Ctrl+C stops it.

The launcher opens `http://127.0.0.1:8765/editor.html?mock=1`. Click **Load offline editor**, wait for the offline-ready message, then use the existing controls and CH1–CH4 buttons. There is **no sound**. Device parameter edits are RAM-only; local browser-library storage is separate.

All119 descriptors, four personalities, four modulation routes and20 preset definitions remain. The original safeguards still apply: set D=0 and WIN=64 deliberately before protected legacy preset/library replacement when required. User-bank, sample-upload and full backup writes are not emulated. No writable simulator bridge. Unsupported legacy tabs/capabilities remain visible as inherited; this slice does not add their missing engines.

## Visual review

- [Design/qualification report](docs/laboratory-editor.md)
- [Before/after contact sheet](editor-contact-sheet.jpg)
- [Actual editor screenshots](docs/screenshots/laboratory/)
- [Five240×240 native concept images](docs/native-concepts/)
- Live static concept sheet after launch: `http://127.0.0.1:8765/lab-native-concepts.html`
- [Shared palette/spacing tokens](design/laboratory-tokens.json) and RGB565 **reference** data; not firmware palettes.
- [Fresh machine-readable results](qualification/laboratory-results.json). The original V1.5a qualification files/screenshots remain historical baseline evidence, not fresh tests of these changes.

The existing editor is refined, not replaced: same controls/IDs/ranges, architecture, negotiation and safety gates. New panel grouping, laboratory palette, fonts, mode labels and personality accents are presentation-only. Native images are illustrative design references, not firmware screenshots or measured activity. No final HOME animation has been implemented.

Source licences/attribution: [ATTRIBUTION.md](ATTRIBUTION.md), GPLv3 [LICENSE](LICENSE), MIT [FUKIAI-LICENSE.txt](FUKIAI-LICENSE.txt), SIL OFL [Inter Tight licence](site/fonts/OFL-InterTight.txt). Original copyright notices remain. No external fonts/CDN downloads are required.

The inherited signed-shift effects UBSan issue remains outside this editor-only task. Physical hardware, native LCD, real-time timing and OTA profiles are not qualified here. Do not flash anything for this visual review.

No push/publication is authorized by this local package. If Codex file downloads are unavailable, publishing a dedicated source-only review checkpoint to GitHub will need separate authorization; a workspace path is not a public URL.
