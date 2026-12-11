# U4.2 Bidirectional connected editor

Parent: `9509653210985309cc5b09f97f8f394655841655`. Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.

U4.2 adds explicitly authorized, descriptor-backed ordinary parameter editing to the existing physical USB-MIDI backend. It is browser-only. No firmware, DSP, ownership, USB, emulator, sample, storage or build-flag changes. Actual FM1 editing and USB/audio performance remain **unqualified**. Host handlers and simulated browser transport are separately identified below.

## Protocol audit and command policy

Authority: `firmware/src/editor.c:ed_handle`, `ed_service`, `ed_desc`, `ed_tdesc`; `firmware/src/editor_stable.c:ed_stable_handle`, `ed_stable_expire`; `firmware/src/ui.c:track_select`; the unchanged `/*PROTO-BEGIN*/` block of `web/editor.html`. Firmware editor service owns these mutations in the foreground; browser code never reads CPU2 mutable state.

All byte fields are 7-bit. Existing signed v14 values are biased by8192. Stable v1/layout1 requires a nonzero14-bit nonce, explicit negotiation, advertised native119 count/flags23. Every job uses the existing serialized stable transaction and fresh nonce; native sessions expire after5seconds or USB reset/disconnect. The frozen legacy118 descriptor/snapshot view is not native119.

| Operation | Actual command/payload | Native semantics and U4.2 policy |
| --- | --- | --- |
| Identify | 1, no args | Advertised engine/count/stable capability; validated before physical synchronization. No version-string capability guess. |
| Descriptor | 5 `[scope,id]` | Context-dependent legacy descriptors0–117, and actual globals. Validate echo/ranges/default; fingerprint includes labels, format, unit and enum names. Re-read target descriptor before SET. **No DESC118 exists.** |
| Scalar GET | 2 `[scope,id]` | Legacy selected-track/global read. U4.2 uses this for globals and initial context discovery only; track editing reads are targeted82. |
| Stable negotiate | 82 `[0,1,1,nonceLo,nonceHi,119,0]` | Reply validates count, flags, version/layout and nonce. Native119 negotiated explicitly. |
| Stable GET | 82 `[1,1,1,nLo,nHi,track,idLo,idHi]` | Explicit track/nativeID. Reply op,rc,version/layout,nonce,track,id,value. Reads motion base value; this is not effective modulated DSP output. |
| Stable SET | 82 `[2,1,1,nLo,nHi,track,idLo,idHi,vLo,vHi]` | Descriptor range checked; **rejects**, rather than clamps, out-of-range values. rc4 invalid range/fixed descriptor; rc5 chain ownership refusal; rc1 malformed, rc2 expired/unavailable, rc3 unsupported. Applies `enum_orig`, then `motion_capture`, `ed_known`, `ui.force`. ACK includes motion base value; U4.2 still independently GETs and validates context. If automation recording is armed, existing motion capture can record an ordinary edit. No explicit storage operation is sent. Existing modulation/parameter locks can mask audible changes; the browser does not claim waveform confirmation. |
| Global SET | 3 `[1,id,vLo,vHi]` | Audited ordinary global IDs only. Native clamps and enum-normalizes; echoes scope/id/current value. Independent GET required. Never use legacy selected-track SET for physical edits. |
| Track query/select | 27 `[]` / `[track]` | Selection calls `track_select`: changes `song.sel`, cursor/entry/bank/follow/UI reload bookkeeping. Does not allocate/release voices or reset parameters. Selection is an explicit edit-authorized barrier, cancels unsent work, drains transmitted work, selects once, refreshes descriptors/snapshot and **returns read-only**. |
| Snapshot | 82 op3 track / op5 globals | Native119: all119 values, selected track engine/preset and globals. Correlated per-response, not atomic multi-track or multi-request snapshots. Existing `stableDump` keeps legacy118 `.p` plus explicit `.personalityC` value118. |
| Metadata | 10 engine names;15 sample info;9 `[2,slot]` project query | Read-only. Eight slots are not proof of available contiguous payload/journal capacity. |
| Legacy reads | 4 dump;29 track dump;31 `[track,id]`;25 ping | Retain U4.1 read policy. Native provenance guards may refuse ambiguous legacy reads; no fallback to writes. Actual synchronization uses82. |
| WATCH | 24 | Not enabled or sent. No automatic hardware-change polling. Native own-change suppression is not an authoritative revision/CAS mechanism. |
| Engine/preset/personality/INSERT type/voice mode | 7 PRESET;3 global20 engine; track103/96/37 | **Unavailable** in physical U4.2. Engine/preset can replace values; voice/group and GRAINSTORM activation restrictions cannot be authoritatively discovered over current USB. Hardware change followed by explicit resynchronization is required. |
| Destructive or unrelated operations | Sample11–14; project load/save; preset bank mutation; backup restore; updater/bootloader; arbitrary MIDI notes; unknown SysEx | Blocked at both request and raw-frame boundaries even with ordinary editing authorization. No generic raw output function is exposed. |

### Parameter coverage

Only the current validated GRAIN engine permits physical editing. Track scope0 whitelist:

`0–7, 9–16, 33–36, 38–40, 44–60, 91–95, 97–100, 102, 104–117`.

These cover ordinary level/envelope/tuning, existing LFO, FX sends/DIST, glide/PAN/mute/detune, SLICER, all four modulation routes, LFO sync/trigger/polarity, quantization/V-SPRD, current INSERT A/B/C/MIX, envelope sync, personality B/C, bipolar GRAIN CUTOFF/RESONANCE, STRETCH/WIN, source/position/size/density/pitch/grain spread/random/TONE. A whitelist entry alone does not enable a fixed/reserved or unavailable descriptor: actual matching scope/ID and min<max are mandatory. No parameter IDs were added or renumbered.

Global scope1 whitelist: `0,1,3–11,24`: BPM, swing, tuning, shared delay/room returns and existing global TYPE. MIDI routing/clock ownership, engine, project slots/actions and initialization remain unavailable.

`docs/qualification/u42/capabilities.json` is the machine-readable whitelist. Actual descriptors, not this document, determine ranges and dynamic names. Native-handler trials cover all4 GRAIN personalities and4 tracks. In particular106 is−50..50 with exact zero bypass,107 is resonance0..127; they are independent of97 INSERT TONE and99 CRUSH LPF. No code deactivates GRAIN filtering when editing INSERT. Actual CRUSH setup is ID96=5 in the test adapter only. WIN109 and STRETCH108 use native descriptors and targeted stable IDs. ID118 is read explicitly from native119, preserved, displayed and **not writable** because the legacy descriptor endpoint omits it. No fabricated D descriptor or guessed capability.

## State and transaction lifecycle

The existing `dev`/`busyEpoch`, `Link`, `ctl`, `sets` and confirmed `dev.dump` remain owners. `physical_parameters.js` holds only bounded transaction records, not another sound/session store. The old PROTO, legacy/mock editing, backup protections and emulator sources are unchanged.

```mermaid
stateDiagram-v2
    [*] --> ReadOnly: identify + negotiate + descriptors + snapshot
    ReadOnly --> Authorized: explicit Enable parameter editing
    Authorized --> Queued: explicit supported edit
    Queued --> Checking: serial context + descriptor + prior-value read
    Checking --> InFlight: exact one-shot SET grant
    InFlight --> Verifying: valid native ACK
    Verifying --> Confirmed: independent GET + post-context check
    Confirmed --> Authorized
    Checking --> Suspended: changed value/context or invalid response
    InFlight --> Uncertain: lost/malformed ACK or disconnect
    Verifying --> Uncertain: failed verification/context change
    Suspended --> ReadOnly: explicit resynchronize
    Uncertain --> ReadOnly: explicit resynchronize, never retry mutation
    Authorized --> ReadOnly: disable; cancel unsent edits
```

Controls distinguish queued/checking/in-flight/verifying/confirmed/rejected/uncertain/cancelled/stale states. `dev.dump` changes only after successful readback; local control values and `sets` hold intent. UI rendering, initial snapshots, selecting a page and enabling editing do not SET. Native enum alias normalization (sample1→0) is shown from independent readback. A different valid readback is labelled normalized **or externally changed**, not attributed solely to firmware normalization.

Each job is bound to the `dev` closure plus track/engine/personality103/INSERT96 and copied descriptor fingerprint. Before SET: query hardware track, targeted type/INSERT, re-read descriptor and compare current scalar to the last confirmed value. An observed external edit suspends rather than overwriting it. After SET: independently GET and recheck context. Global writes are also context-bound conservatively.

The wire has **no descriptor revision or compare-and-swap**. An external edit/context ABA between preflight and SET cannot be prevented or proved absent by a browser generation. A hardware/browser race in that interval remains last-applied-write-wins; readback reports the observed value, not causal exclusivity. This limitation requires physical review; the editor does not claim atomic context safety absent from the native protocol. Persistent/observed context changes suspend editing. Manual refresh re-reads all required descriptors and values, returns read-only and requires a new deliberate authorization.

Authorization is ephemeral, never persisted, revoked on disconnect/cancel/synchronization failure/refusal/uncertainty. Disable cancels unsent jobs. Transmitted operations continue readback if possible and cannot be called cancelled; an unknown outcome is uncertain. A closed session cannot update its replacement. Explicit track selection cannot proceed after a failed/incomplete preceding edit; it is not coalesced with parameter assignments. Engine/personality/INSERT-type controls remain disabled. No implicit reconnect or mock fallback.

## Bounds and pacing

- 8 pending parameter keys plus1 transaction in progress. Coalesce only identical parameter/scope and validated context; last accepted intent retained. A ninth distinct queued key is explicit BUSY and is not accepted. No pointer-event backlog or per-input promise chain.
- 1 serialized Link frame in flight, backend maximum4 outstanding requests, request800ms, **zero retries**. Grants are checked again at raw send. All mutations require both a narrow command shape and the exact current transaction grant.
- A normal successful edit uses11 request/reply exchanges: negotiation1, context3, descriptor1, prior scalar1, SET1, independent scalar1, post-context3. Stops on first failure; no polling/retry loop. The native5second session expiry remains authoritative.
- Existing receive bound664bytes/658 reply args retained. The firmware640-byte pending SysEx RX and foreground/TIMER5 service are unchanged. Browser traffic measurements do not establish USB service or audio safety.
- Controller statistics saturate at unsigned32 maxima. State entries reuse the finite parameter-key map; queue8, active1, descriptors bounded by U4.1 discovery. No audio-core work or native allocation is introduced.

## Focused qualification and resources

Fresh raw commands/logs/results/checksums are in `docs/qualification/u42/`. Strict ASan/UBSan apply to the existing native stable test and actual C gateway; no sanitizer exclusions were added. The gateway executes real `editor.c`/`editor_stable.c` handlers; transport is a host pipe, **not an FM1**.

- 305 retained connection-policy/lease/lifecycle checks.
- 46 new queue/raw-boundary checks, including10,000 rapid inputs, final intent,8-key capacity, cancellation, transmitted readback, refusal, lost replies and raw-frame mutation attempts.
- 2,909 existing strict native stable checks.
- 7,752 actual native-handler assertions:4tracks×4personalities, signed cutoff/zero/resonance, B/C, WIN/STRETCH/V-SPRD, sends/INSERT/global routing, SRC normalization, unchanged unrelated scalars/tracks/118, external conflict/context suspension, real applied/lost reply, not-applied timeout, malformed ACK, selected-track barrier. Native track setup in tests is not a browser-exposed engine/personality operation.
- 35 new actual-browser DOM assertions with a clearly labelled **SIMULATED TRANSPORT** adapter;17 captures. Native-derived dynamic descriptor tables drive this adapter.26 retained U4.1 browser checks also pass. No physical waveform or USB safety claim.
- Existing backup, GRAIN-only20, sample-order48 and WIN provenance11 checks pass. No transfer or bulk-layout safeguards weakened.

No new matrix/DSP regression was identified because no firmware inputs changed. Confirmed inherited fixture failures remain: old111 mock versus MOD119 table then missing `fmtValue`; stretch fixture's obsolete no-WIN-refresh expectation; historical WIN-controls legacy/native119 provenance mismatch; editorSessions isolated VM missing `negotiateStable`/exit13. These are parent-confirmed evidence in `docs/qualification/u41/inherited-classification.json`; not repaired or reclassified as new regressions. Historical gateway arguments/WASM absent artifacts remain unavailable, not passing tests. New focused tests do not depend on these fixtures. No broad expensive DSP rerun or target rebuild was requested.

Firmware/build-input identity and unchanged PROTO/emulator/updater/backup hashes are verified. **Incremental FM1 application/static RAM/POOL:0/0/0bytes by unchanged inputs**, not a fresh target link. Existing U3.2 OTA1 reference548400/55848/337552 and margins33164/17880/31088 are inherited target evidence, not newly measured U4.2 results. JavaScript/source-size and simulated pacing evidence are recorded separately; there is no useful native stack/callback delta for browser-only code. No FM1 timing inference from browser/native pipe timings.

## GRAINSTORM and samples

Current USB has no authoritative GRAINSTORM runtime status/config API. No STORM PLAY/STOP, HOLD, gesture, sequence, memory/morph or CPU2 data are exposed or inferred. An unknown label is not an idle state. Existing ordinary parameters are not GRAINSTORM telemetry.

Possible later extension, **not implemented**: foreground editor service reads a fresh, already reconciled `g2_ui.view` via the existing `g2_poll`/status-ready ownership, never consumes the audio mailbox independently or directly reads CPU2. Add an explicitly negotiated versioned read-only capability and a bounded subset (e.g.<=48bytes with validity/age, state/ownership/faults and supported-feature flags), reusing `ed_out` rather than a new publisher. No command ID is allocated here. Mailbox/foreground ordering, stale snapshots, compiled-out profiles, backward negotiation, read-only policy and target resources must be separately tested. Application/stack cost needs measurement and approval; zero added writable globals/POOL is a design goal, not a result.

Physical sample upload is mandatory U4.3 work. Five factory sources, IDs/aliases and USR1–USR8 remain unchanged; sample mutation and backup restore remain blocked. Logical free slots do not imply free shared240KiB payload/journal capacity. No ninth slot, format migration or storage workaround.

## Reproduction and physical handoff

With existing generated `build/gen` headers and the exact pinned engine:

```sh
python3 tools/u42/qualify.py --out /absolute/new/private/u42-results
# Optional browser evidence; installed Playwright and Chromium, no SDK install:
python3 -m http.server 8765 --bind 127.0.0.1
# In another terminal, at this same source root:
node tools/u42/browser.mjs "$PWD" /absolute/new/private/u42-results/browser-tables.json /absolute/private/browser-output
node tools/u41/browser.mjs "$PWD" /absolute/new/private/u42-results/desc.json /absolute/private/u41-browser-output
```

Use a new output directory, preserve historical artifacts. The qualifier generates native descriptor JSON from the existing C fixture and dynamic physical descriptor tables from the actual gateway. The fake MIDI adapter and test observation hooks are never included in the functional physical backend.

Physical prerequisites: already installed, independently qualified OTA1/stable119 compatible firmware, known backup/recovery path, correct browser SysEx permission and explicitly selected ports. No flashing is part of U4.2.

A. Connect/read-only, verify identity/119 negotiation, snapshots, port cancellation and reconnect with zero unsolicited mutations. OTA0 cannot reply; stop if no qualified installed compatible firmware exists.

B. Only after A and project-owner approval: record one non-destructive original value, explicitly enable editing, change once, verify readback/native screen, restore and verify. Check whether automation recording is armed before editing.

C. Test representative track/global/FX/filter edits, explicit track barriers and hardware personality/engine changes followed by manual resync. Rapid bounded changes, disable/disconnect after a controlled SET, uncertainty reconciliation; never blind retry. Confirm native118 remains intact.

D. Physical USB/TIMER5/foreground traffic and audio deadline/stack/LCD/CPU2/GRAINSTORM workload qualification remain outstanding. No sample writes or destructive storage operations.

Private review ZIP contains the functional disconnected editor, optional inherited111 mock, screenshots/contact sheet and report. It contains no firmware, SDK, WASM, recordings or encoded samples. No historical simulator bridge was restored. Review captures are actual browser rendering with simulated MIDI, not physical FM1. U5.1 visual redesign, U4.3 sample writes and U4.4 GRAINSTORM protocol work are not implemented.

**GO** for collaborative browser/host review and a staged, separately authorized physical bench test. **NO-GO** for claiming physical bidirectional qualification, GRAINSTORM transport completeness or sample upload. The original historical24-file manifest is unavailable; no verification claim is made. Only this isolated worktree was edited; other worktrees and private firmware evidence remain untouched.
