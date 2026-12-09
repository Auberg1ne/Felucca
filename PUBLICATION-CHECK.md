# Focused publication eligibility check

Target: public repository Auberg1ne/Felucca; new standalone branch review/coffee-grains-v15a-editor-offline. Prepared locally only; explicit push approval is still required.

| Included material | Basis |
|---|---|
| Unchanged editor.html, fm1backup.js, editor_transport.js | GPL-3.0-only source, original headers/attribution retained; complete corresponding application source is included directly |
| Editor protocol documentation, launcher, review documentation | Source/documentation; GPL text retained |
| Fukiai font and licence | Explicit MIT redistribution permission with copyright/licence notice retained |
| Fresh editor-only screenshots/contact sheet | Captures of this licensed interface; no boot/scientist/simulator artwork or sound data |

Explicit exclusions: .wasm, compiled firmware/images, factory WAVs and encoded sample headers/streams, audition files, boot/scientist/reference artwork, complete-package contact sheets or simulator screenshots, source archives containing uncleared assets, SDK/toolchain binaries. Sample names and numerical preset definitions are metadata, not audio derivatives.

The only retained emu path is a small JavaScript read-only protocol module imported by the unchanged editor. No simulator HTML, worker, AudioWorklet, renderer, compiled application or audio asset accompanies it. The editor's literal sample-management/format code is source code, not an embedded copy of the user recordings.

The old complete-package recording/artwork restrictions remain in force for that separate package and commit92682cce76b8b9b62b1fd2074bde5db9154221b6. Nothing from this check clears those assets. No dependency fetch, source availability promise for absent binaries or external media download is needed to launch this offline branch.

Result: eligible for the requested source-only visual-review delivery with the included GPL/MIT conditions. This is a focused file/licence review, not a blanket legal certification of excluded material or unrelated branches. Retain the notices when redistributing. No new asset-rights blocker was found in the selected file set.
