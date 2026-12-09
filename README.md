# COFFEE GRAINS — offline, silent editor visual review

This small review branch contains the **actual unchanged V1.4 web editor**, its source dependencies, a redistributable icon font and screenshots of this editor only. No simulator, audio recordings, encoded sample streams, audition WAVs, scientist/boot artwork or artwork-bearing simulator screenshots are included.

Source: `84b4f7ab660ca909751559fe07d1d4eb6aa8aeb1`. The separate complete review commit `92682cce76b8b9b62b1fd2074bde5db9154221b6` is preserved and is not published by this branch. This is a standalone root commit, not a firmware merge.

## Download and launch (after push approval)

On GitHub select **review/coffee-grains-v15a-editor-offline**, choose **Code → Download ZIP**, then extract it. Open a terminal in the folder containing this README:

```sh
python3 start-review.py
```

Windows: double-click START-WINDOWS.cmd, or `py -3 start-review.py`. macOS/Linux: `python3 start-review.py`. Python3 and a current browser are required; Chrome/Edge recommended. No npm, compiler, simulator, MIDI device or additional download is required. If port8765 is occupied use `python3 start-review.py --port 8766`. Keep the terminal open; Ctrl+C stops it.

The launcher opens `http://127.0.0.1:8765/editor.html?mock=1`. Press **Connect**, then wait for **Connected** and fully loaded controls. This connects to the offline mock. It is **silent**, not an audio preview, and edits to device parameters are RAM-only. The local browser library can persist separately in browser storage.

## Included controls

-119 parameter descriptors, four granular personalities and their D controls: SPREAD / DRIFT / CHAOS / SPARKLE.
- Four channel buttons and20 factory preset definitions, including the original four plus16 FIRST ROAST candidates.
- Existing ENV/LFO, four-route modulation matrix (sources0–10, destinations0–29), effects, mixer, ARP/SEQ and settings controls.
- Correct factory sample **names/IDs only**, aliases and USR1–USR8 references; no sound data.

The existing safeguards remain. Nonzero D and WIN provenance can refuse legacy preset/library replacement: explicitly set D=0 and WIN=64 when needed before selecting another legacy preset. This deliberately changes the current sound. No gate was bypassed.

Device-bank/sample writes and backup/restore remain unavailable in MOD119 offline mode. There is no emulated32-slot flash bank, writable simulator bridge or audible offline editing. Historical mock support remains in the unchanged source but is not current MOD119 metadata. Normal hardware connection source code remains unchanged; do not remove `?mock=1` for this offline review. No physical hardware was tested.

## Visual differences and limitations

The actual editor layout, controls, system fonts and MIT-licensed Fukiai icons are unchanged. No fallback styling was needed; the existing CSS already hides icon spans if the font cannot load. No COFFEE GRAINS artwork is added to the editor. Simulator pages, sounds, artwork contact sheets and simulator screenshots from the complete package are intentionally absent. The small `site/emu/editor_transport.js` file is GPL **protocol source only**, retained as the editor's existing lazy import; it provides no simulator or sound data.

The inherited Felucca installer link has no bundled installer and returns404 locally. The source still says Felucca Editor and retains generic Connected/Polling wording; the OFFLINE MOD119 banner describes the actual mode. These existing visuals are preserved for review, not redesigned.

See `screenshots/`, `editor-contact-sheet.jpg`, `qualification/results.json`, `PUBLICATION-CHECK.md` and `source-identity.json`. Inherited signed-shift UBSan effects findings remain outstanding in firmware; no DSP or new audio qualification is part of this source-only package.

Publication eligibility is **source-only**, with the GPL/MIT notices retained. No push has occurred. Publishing this branch does not authorize publishing the separately restricted complete review package.
