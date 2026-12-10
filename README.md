# COFFEE GRAINS / COMPLETE LABORATORY REVIEW

**V1.5b.2 — working offline/silent editor plus static native proposals.** Editor-only branch `feat/coffee-grains-laboratory-complete-ui`, exact parent `c466a8e17759e86b519c3c3949c249cdd7738637`. No firmware reconstruction, audio, WASM or restricted artwork.

## Launch

Extract the complete ZIP first. In its folder run:

```sh
python3 start-review.py --review
```

Windows: `py -3 start-review.py --review`; macOS/Linux: `python3 start-review.py --review`. Python standard library only. Keep the terminal open; Ctrl+C stops it. Use `--port 8766` if needed. No npm, compiler or MIDI device is required.

Open `http://127.0.0.1:8765/review.html` for the index, or `http://127.0.0.1:8765/editor.html?mock=1` for the working editor. Click **Load offline editor**. The unchanged default launcher and existing platform shortcuts still open the editor directly.

## Review surfaces

- [Technical report and reproduction commands](docs/complete-laboratory-ui.md).
- [Complete source coverage matrix](docs/complete-laboratory/coverage.md).
- [Fresh machine-readable results](qualification/complete-results.json).
- [Before/after web contact sheet](site/review-assets/web-contact-sheet.jpg).
- [Complete native contact sheet](site/review-assets/native-contact-sheet.jpg).
- [FX LAB contact sheet](site/review-assets/fx-contact-sheet.jpg).
- [GRAINSTORM contact sheet](site/review-assets/storm-contact-sheet.jpg).
- [Individual screenshots](site/review-assets/) — eight actual editor tabs at four widths; 128 native static concepts.
- Running index links the native gallery, future STORM web concept, HOME motion study, SVG source and coverage.

The native concepts are **not firmware screenshots**. STORM is a separate, disabled static proposal with no transport. HOME movement is illustrative, not audio activity. No native firmware is installed or modified.

## Preserved behavior

119 descriptors, 20 factory definitions, four personalities, four channels, four modulation routes, current factory sample references and USR1–USR8 remain unchanged. Protocol, command82, D/WIN guards, backup and read-only simulator modules remain unchanged. Existing range/select controls retain keyboard, wheel, Shift-step and double-click reset behavior.

Device parameter edits in offline mode are RAM-only. Browser library storage is separate. Deliberately set D=0 and WIN=64 before protected legacy preset/library replacement when required. User-bank, sample-upload and full backup writes are not emulated. Unsupported pages show their actual capability hints. Simulator mode is read-only. Physical connection and OTA0/OTA1 target operation are not qualified by this package.

Native confirms/prompt/file pickers remain browser/OS-provided. Their behavior is preserved; screenshots do not counterfeit OS dialogs. See the report for the recorded cancellation test.

[GPLv3 source](LICENSE), [Fukiai MIT notice](FUKIAI-LICENSE.txt), [Inter Tight OFL](site/fonts/OFL-InterTight.txt), [attribution](ATTRIBUTION.md) and [asset inventory](docs/complete-laboratory/assets.md). Inter Tight copyright is **2022 The Inter Project Authors**. No system font binaries are included.

Earlier V1.5a/b.1 reports and images are preserved as historical evidence. The inherited effects signed-shift UBSan issue remains outside this presentation-only task. Physical LCD, native stack/timing and firmware fit remain unqualified.

Prepared locally for review. **No push is authorized automatically.** A Codex workspace path is not a public download link. After explicit publication approval, the dedicated GitHub branch can provide Download ZIP; previous review branches remain separate.
