# U4.1 physical connection and protocol foundation

Base `1f30fc1a8d21a9f0f253cf2f766a1a95a262838f`; engine `c46e0086f69bdc26df1cd144dca9e683cc4531dd`. Branch `feat/coffee-grains-u41-connected-editor-foundation`.

## Decision and implementation

Reuse the existing USB-MIDI editor SysEx path with OTA1. CDC/UAC remain0. No firmware, DSP, native UI, storage, SDK, generated asset or engine change; normal-profile application/static RAM/POOL impact is **zero by source/build-input identity**, not a new binary measurement. No target rebuild is needed for U4.1. Zero binary growth does not qualify USB/TIMER5 or foreground workload under active four-track performance; physical traffic/deadline testing remains outstanding. The existing editor remains one application. New `physical_connection.js` supplies a bounded read-only command boundary and MIDI-port leases; `editor.html` retains its existing `dev` identity, `busyEpoch`, Link, framing, parsers and stable-ID transaction machinery. `make_site.py` copies the new browser dependency. No second editor or independent application/session manager.

The native119 parameter view and frozen unmarked118 wire view are distinct. Physical synchronization requires advertised, successfully negotiated command82 stable-ID119; it does not guess capabilities from parameter count. Legacy parsing/mock/editing APIs remain byte-identical inside PROTO; older physical devices are explicitly unsupported by this U4.1 workflow rather than silently dropping ID118. This is a conservative foundation restriction, not a firmware incompatibility or a claim that the USB transport itself excludes legacy devices.

Physical writes are blocked at both request and raw-frame send boundaries. No SET, PRESET, project mutation, WATCH, user-preset mutation, sample BEGIN/WRITE/END/ERASE, backup restore, MIDI-note output or updater command is exposed. Negotiating command82 changes only its existing ephemeral protocol nonce, not a sound or persistent data. It requires a deliberate user action and exclusive use of the editor connection; close other editor/updater clients before testing.

## Source-grounded transport inventory

| Path | Actual source / flags | Browser/host requirements and suitability |
|---|---|---|
| USB-MIDI SysEx — selected | `usb.c` EP1 MIDI, `ota.c`/`ota_hw.c`, `editor.c`; `felucca.c` includes editor only under OTA; `main.c:ed_service` in foreground | Web MIDI with SysEx permission in a supported secure browser, recommended desktop Chrome/Edge on HTTPS/localhost. Explicit input/output selection. Class-compliant MIDI USB device role on FM1 USB0. Existing physical data cable/connector; connector shape is not inferred from code. No new endpoint/driver installation. Current per-OS behavior remains untested here. Suitable framing already transports binary sample chunks. |
| CDC / Web Serial — rejected for this slice | `FELUCCA_CDC`, EP2 notify/EP3 bulk; `console.c` read-only line console including UBOOT command; runtime serial menu | Current complete profiles use CDC0. No editor binary protocol on this console. Enabling it requires a different target profile/resources and can affect macOS composite/audio binding (`usb.c`, `menu_items.c`). Not needed or silently enabled. |
| WebUSB/vendor bulk — rejected | No existing vendor editor interface; MIDI class descriptors own EP1 | No supported WebUSB protocol. Claiming protected class interfaces or changing USB layout/driver ownership is a new architecture, not authorized. |
| TRS MIDI/UART — rejected as browser sample path | `FELUCCA_UART`, UART1/PH8 MIDI IN; `midi_control.c` | No verified browser-accessible bidirectional editor return path. Do not equate MIDI IN with bulk upload support or DIN throughput with USB MIDI. |
| Emulator / historical bridge | Current `web/emu/index.html`, `worklet.js`, `felucca_web.c`; deliberate Start gesture creates AudioContext | Standalone emulator remains separate and unchanged. No physical fallback to it. Compiled WASM absent here; no playable/audio qualification claimed. Historical S4A is read-only MessageChannel/worker/WASM, not a physical USB protocol. |

`usb.c` defines USB full-speed descriptors, MIDI EP1, device VID0x1209/PID0x0001 and product string Felucca. The source explicitly calls this a TEST identifier requiring replacement before release; do not treat it as production registration or a unique device serial. INFO identifies firmware as `FELUCCA <version>`, not a cryptographically authenticated FM1 model. User-selected ports plus successful protocol validation are the available identity evidence. CDC/UAC endpoints are not enabled. Existing MIDI/audio and CPU2 scheduling are untouched.

USB RX framing has one640-byte pending SysEx buffer and SXQ64 reply packets; editor output is664bytes. Requests must be serialized. `web/EDITOR_PROTOCOL.md` documents historical FM1 v1.0 testing:560/560 reply-paced256-byte pieces, about10ms each; pipelining lost alternate requests. That is historical project evidence, **not** a U4.1 throughput measurement. USB transport is adequate in principle for U4.3; end-to-end reliability/resource/physical qualification is still mandatory. No new FM1 buffers are added.

## Existing editor/emulator architecture and historical gaps

The exact unified source has the existing classic `web/editor.html` application, inline PROTO/Link/mock/descriptors/transfers, `fm1backup.js`, `fm1ota.js`, `fm1pkg.js`. The connection panel uses laboratory tokens/branding with restrained scope; the entire reference54a915d visual editor was not transplanted. Full web visual consolidation remains U5.1. Native laboratory sections are unchanged.

Current emulator uses `index.html:switchOn` → deliberate AudioContext creation → AudioWorklet/load-WASM → `worklet.js:load` → `_initialize`, restoreSectors, web_boot. `web/emu/prepare_worker.js`, `startup.js`, startup_test and the S4A bridge are absent in this baseline. No default-off preparation feature or bridge is manufactured. The historical79cd8e70 Git object is unavailable locally; exact raw GitHub reads recovered `editor_transport.js` and `editor_transport_test.mjs` into private investigation evidence, while named preparation/startup paths return404. S4A's `readonlyFrame`, `WasmReadonlyEndpoint`, ticket/epoch client and after-web_render drain were inspected; their WASM endpoint exports are absent here. Historical files were not imported. Current emulator sources and launch/audio boundaries hash-match the parent.

The laboratory source-only branch remains a visual reference, not a replacement firmware baseline. A mock stays labelled TEST/MOCK; physical access never creates a mock or starts the emulator. No hidden fallback. U4.1 physical read-only mode disables musical/device controls (including track selection); UI tabs remain navigable. Unsupported sequence, project, preset-library and FM6 views show a not-synchronized explanation rather than invented empty contents. Physical GRAINSTORM state is unknown: native UI publication is not a USB capability.

## Lifecycle and ownership

```mermaid
stateDiagram-v2
  [*] --> Disconnected
  Disconnected --> Permission: explicit user action
  Permission --> Disconnected: ports offered / cancel
  Permission --> Error: permission denied
  Disconnected --> Opening: explicit selected input and output
  Opening --> Identifying
  Identifying --> Discovering
  Discovering --> Synchronizing
  Synchronizing --> Ready: validated stable snapshots
  Ready --> Synchronizing: manual refresh
  Opening --> Closing: cancel or disconnect
  Identifying --> Closing: cancel or disconnect
  Discovering --> Closing: cancel or disconnect
  Synchronizing --> Closing: cancel or disconnect
  Ready --> Closing: disconnect
  Closing --> Disconnected
  Identifying --> Unsupported: malformed / unsupported INFO
  Synchronizing --> Error: timeout / changed context
  Error --> Disconnected: explicit retry
  Unsupported --> Disconnected: explicit retry
```

Existing `dev` identity guards every awaited request. Permission results use existing busyEpoch cancellation; at most one unresolved browser permission request is retained. Port open/close leases are transport-local bounded identity-keyed Map entries, not a second application session. At most four port identities (including unfinished closes) are retained, and IDs are bounded256characters. Only one unfinished operation can own a port identity, even through a replacement MIDIPort object; cancellation cannot close a replacement session's port. An unresolved browser open retains its lease until its open/close chain settles; retry returns explicit BUSY, not a second open. If the browser never settles that API operation, close/reload the editor or reconnect USB after collecting evidence. No busy waits/locks/IRQ changes.

Opening timeout2s, request timeout800ms, no automatic retries, at most4 outstanding/queued requests including the current one. Link serializes the wire. Replies above664bytes, malformed data, unsupported identity or bad descriptors fail closed. No stream accumulation buffer is added: Web MIDI delivers framed messages. Close cancels pending Link promises, removes input listener, closes ports and removes the physical access state listener. CLOSING display is bounded2s even if the browser close hangs; the lease still prevents reuse until actual completion. Duplicate UI actions do not create another session. Permission denial, cancellation, stale callbacks and reconnection are covered by simulated tests.

Stable snapshots correlate via the existing session nonce; old Link closures cannot publish into a replacement dev. No new wrapping session counter. INFO/DESC themselves have no wire nonce or descriptor revision: identical late legacy frames cannot be proven fresh on the wire. U4.1 therefore uses native119 stable snapshots for values, does not claim cryptographic identity/freshness for legacy metadata, and does not automatically retry/drop into another transport. This is a protocol limitation, not solved by a UI counter.

Snapshot publication to the existing editor is staged until reads validate. Selection/engine/personality context is checked and observed changes require reconnect rather than painting values under another track/engine. Snapshots are sequential foreground responses, not an atomic multi-track/global instant. A hardware edit-and-return ABA during descriptor reads is not detectable with current protocol: avoid engine/personality changes during initial discovery. A future negotiated descriptor-revision field is the smallest remedy; no such telemetry or firmware extension was added here.

## Capability matrix

| Item | Source of truth / U4.1 handling |
|---|---|
| Firmware identity | INFO version string; no unique serial/model attestation |
| Protocol | Existing INFO tagged capabilities; stable command82 layout/version/flags negotiated, not firmware-version guesses |
| Parameter values | Stable119 current-track snapshot + globals; legacy118 and ID118 remain distinct; D value shown explicitly |
| Parameter descriptors | Existing DESC for118 legacy IDs, engine-aware metadata; no native DESC118, so no fabricated D descriptor |
| Four tracks / selected track | TRACK query, never TRACK select; other-track pan remains unknown unless read, not zero |
| Personalities / FX | Actual device engine names/descriptors, optional engineOnly restriction and values; no hardcoded full feature set for unknown devices |
| GRAINSTORM | Unknown/not exposed by existing USB protocol; no new CPU2 read or telemetry publisher |
| Samples | Actual SMP_INFO names/zone counts/data KiB; unknown when unavailable. No fabricated occupied slots |
| Factory/user capacity | Product requirement five factories + eight logical USR1–USR8; connected counts are reported from device. Free allocator/journal space is not advertised |
| Projects/presets/sequence | PROJECT op2 queries four used flags, unknown on timeout; factory names from NAMES. Project manager/user bank/sequence views remain unavailable; no inferred active sequences |
| Physical editing/upload | Unavailable at command boundary, irrespective of UI controls. U4.2/U4.3 are not implemented |

Unknown INFO fields are not supported capabilities. Unsupported native layout/capability flags fail closed. A future append-only, versioned INFO capability description could advertise GRAINSTORM, storage readiness and requestable descriptor/sample detail. Do not append bytes blindly to SMP_INFO: its existing browser validator rejects trailing data. Any extension needs an ownership/command allocation audit and explicit opt-in/versioning; no IDs or formats allocated in U4.1.

## U4.3 sample transfer findings — no implementation

Source: `sample_storage.h`, `eng_sample.c:smp_user_header_valid`, `sample_journal.c`, `editor.c:ed_smp_*`, `web/editor.html:buildSlot/smpUpload`, `tools/sampleio.py:user_slot` and EDITOR_PROTOCOL sample tables.

- Five factories retain raw IDs0,2,3,13,14 with1/4 aliases; eight user IDs5–12 unchanged.
- Eight logical mappings share0xA0000…0xDBFFF (0x3C000=240KiB),60×4096-byte sectors; first protected sector is journal metadata. No eight equal persistent partitions, automatic recycling or pool enlargement.
- FSMP v1 header480bytes within512-byte prefix, ≤16zones, uppercase ASCII name8bytes, CRC32 payload. Mono IMA ADPCM nibbles with per-zone predictor/index, offsets/sample/loop bounds and Q16 rates. Existing conversion produces22050Hz; the decoder validates nonzero rate≤4<<16, not a promise of qualified arbitrary sample rates.
- Existing browser/tool conservative per-upload ceiling:0x14000−512=81408encoded bytes (about7.384s combined at22050Hz for two samples/byte). This is **not free shared pool capacity** and does not mean eight maximum uploads fit. Firmware allocation/journal capacity can reject earlier. Existing conversion uses moving-average anti-aliasing plus linear interpolation; no new resampler/format introduced.
- SMP_BEGIN reserves/journals an extent and erases its sectors; SMP_WRITE accepts reply-paced chunks≤256bytes with aligned offsets≥512; SMP_END sends480-byte header and validates payload CRC before commit-last publication; SMP_ERASE journals deletion rather than reclaiming audio sectors. Existing claims/quarantine/generation rules and compatibility anchors remain authoritative.
- Interrupted/uncertain writes must not be blindly retried or formatted. Query/reconcile committed identity and CRC before offering continuation/replacement; preserve uncommitted claims and recovery rules. SMP_INFO alone has no payload CRC or free-extent/journal budget. No reconnect resume capability is claimed.
- Future write safety needs explicit current GRAINSTORM OWNED→DRAIN→OFF/voice/CPU2/sample-reference qualification. Existing `ed_flash_stop` stops song/chain/count-in, not proof that STORM owners and held seeds are quiescent. Do not bypass these requirements merely because legacy sample write commands exist.

Historical USB-MIDI sample transfer framing is sufficient in principle. U4.3 still requires actual browser conversion, pacing/verification, flash ownership, interrupted-transfer recovery and physical tests. Emulator uploads do not satisfy that requirement. No ninth slot.

## Qualification and limitations

See `docs/qualification/u41/`:305 new policy/port lifecycle checks; actual native stable C handler2,909 strict ASan/UBSan checks; new guarded backend reads the real native gateway's119-value snapshot and eight-slot metadata and rejects both parameter/sample writes without sending them. Browser captures exercise actual editor DOM with clearly labelled deterministic simulated MIDI, not a physical FM1. Permission accept/deny, unsupported browser/device, identifying/synchronizing, malformed INFO, cancellation at handshake/sync, reconnect, readonly controls, mobile layout and no hidden mock fallback are covered.

Existing backup, GRAIN-only, sample-order and WIN provenance browser tests pass. Confirmed inherited failures: broad test_web mock-vs-MOD119 descriptor fixture (108 differences then fmtValue error); stretch test expects no WIN109 refresh; historical WIN-controls test reaches a legacy read rejected by native119 provenance. Parent/candidate logs are identical after path normalization. Initial no-argument stable/WIN test invocations are unavailable without required gateway arguments, not new regressions. Real native handler and guarded gateway checks supply focused protocol evidence instead. The isolated editorSessions fixture exits13 in both parent and candidate: its VM lacks negotiateStable, so load rejects before awaited libAdopt. Production has that function; no connection correction or unrelated test weakening was made.

Compiled emulator WASM and named startup/preparation fixtures are unavailable; unchanged source hashes and deliberate Start boundary are verified. No playable-emulator/native-WASM parity or physical browser-permission qualification is claimed. Native firmware/build sources unchanged, so no expensive DSP/CPU2/target suites were repeated. Existing U3.2 user-reported target results remain `LINKED_REQUIRES_BINARY_REVIEW`, `target_qualified=false`, recorded separately without private binary access. Reproducibility/dispatch/package, physical stack/IRQ/LCD and actual MIDI connection remain outstanding.

## Hardware test prerequisites and safe abort

1. Keep the known-working rollback package, backups and documented recovery workflow. U4.1 does not install firmware or require a new target build. Identify the **currently installed** version; it is not known here.
2. Use an already qualified editor-enabled OTA1 build with the advertised stable119 protocol. OTA0 editor-less firmware cannot reply. A successful U3.2 target link is not permission to flash it. If no suitable installed firmware exists, stop for the existing firmware installation/physical qualification review.
3. Connect the FM1's USB data port with a known data cable. Keep CDC/UAC settings as qualified; close updater, other editors and MIDI tools competing for the port. Use a secure desktop browser with Web MIDI SysEx support (Chrome/Edge recommended, current OS/driver combination unqualified).
4. Serve the existing web directory locally (`python3 -m http.server 8765 --bind 127.0.0.1` from repository root), open `http://127.0.0.1:8765/web/editor.html`. Do not use mock=1 for hardware. No automatic port opens occur.
5. Click Choose MIDI access, approve SysEx, select the actual input/output ports explicitly, then Connect. Expected source product is Felucca; firmware INFO must be FELUCCA plus compatible stable119 capabilities. Do not substitute similarly named or unrelated devices.
6. Expect IDENTIFYING → DISCOVERING → SYNCHRONIZING → READY / READ ONLY. Confirm real descriptors, selected-track values, ID118 and reported slot count. GRAINSTORM remains unknown. No sample uploads, preset loading or parameter writes should be available.
7. Refresh manually, disconnect/reconnect, cancel during read, deny permissions and unplug once safe. Confirm stale indication and no automatic reopening. Do not change engine/personality during initial descriptor discovery. Collect screenshot, INFO/version, selected ports, browser/OS and console error text; do not attach proprietary firmware/SDK or recordings.
8. Abort with Cancel/disconnect or close the tab. No panic/notes/flash command is sent. If a browser port operation hangs, its lease reports BUSY; reload/USB reconnect after collecting evidence. Do not repeatedly start duplicate sessions or attempt updater recovery from this editor.

## Reproduction and review

`node web/test_physical_connection.mjs`; `node tools/u41/verify_source.mjs`; compile the existing native gateway then `node tools/u41/native_protocol.mjs /path/to/gateway`. `tools/u41/browser.mjs ROOT DESC_JSON OUT` requires installed Playwright/Chromium and a loopback8765 server; its fixture is test-only and visibly labelled. `tests/descdump.c` generates the native JSON. Exact commands/results and checksums are recorded with qualification evidence. `web/make_site.py` includes the new JS dependency without changing firmware packaging semantics.

Public branch includes only source/tools/docs/compact evidence. Captures/ZIP remain private; no firmware/SDK/toolchain/sample recordings/WASM were added. Existing worktrees and artifacts are preserved; the historical24-file manifest remains unavailable and is not claimed verified. GO for U4.1 read-only foundation/visual review; physical read-only bench qualification pending. Writes, sample upload, new firmware extensions and U4.2+ remain NO-GO in this checkpoint. Stop for collaborative review.
