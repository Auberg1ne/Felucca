# U4.3 Sample LAB — safety-gated checkpoint

Parent: `41f7784e63fa84d039e8e2fe84859d87132d086d`; engine `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.

## Decision and completion boundaries

**Native flash/audio safety gate fails. Physical sample mutation remains disabled at both request and raw-frame boundaries.** Ordinary U4.2 parameter authorization does not grant sample writes. No firmware correction or new command was implemented. The product requirement remains direct browser→physical FM1 persistent upload; this checkpoint does not satisfy it yet.

| Milestone | Status |
| --- | --- |
| Browser local preparation | Implemented and focused host/browser qualified |
| Physical transfer availability | SAFETY-GATED, not enabled |
| Reply-paced transfer infrastructure | Isolated test-only module; not imported by the editor; no physical grants |
| Native storage/handler transfer | Synthetic eight-slot upload, simulated reboot and native decoder parity qualified in host NOR model |
| Actual physical FM1 transfer | NOT TESTED |
| Actual hardware persistence after restart | NOT TESTED |

### Demonstrated blocker

`tests/u43_sample_safety_test.c` uses the real editor handler, allocator and GRAINSTORM activation. With GA_PLAYING/OW_OWNED, an actually admitted LIVE note and no legacy transport running, command11 BEGIN returns rc0 and programs/erases NOR. The voice and ownership state survive. This is frozen baseline behavior, **not an expected safety invariant and not a new regression**.

`ed_flash_stop()` (`firmware/src/editor.c`) checks `transport_busy()` (`firmware/src/ui.c`), requests legacy transport stop and waits up to100ms. That predicate covers song/chain/count-in/transport PLAY; it does not cover GRAINSTORM, logical owners, active acoustic voices, active sample references or sustained/pending LIVE activity. The sample handlers invoke no `ow_quiet`, GRAINSTORM drain, allocation-generation guard or CPU2 completion/maintenance lease. `audio_silence()` clears DMA output, not acoustic or logical ownership.

The HAL turns XIP off in RAM code with CPU0 IRQs disabled; this is not itself a GRAINSTORM/voice admission fence or explicit CPU2 join. Normal IRQ join ordering may establish some C1-idle cases, but a complete sample-maintenance invariant, fallback/timeout behavior and protection against new admission over the entire transfer are not enforced here. We do not infer safety from a disabled UI or assert a physical C1 collision was measured.

Second finding: END durably publishes the new extent but intentionally retains the running map/zone pointers until reboot. SMP_INFO and existing backup sample readers refer to that running map. A post-END metadata read can therefore show empty or the old sample; it cannot independently verify the new publication. Native END CRC/readback checks are strong commit evidence, but not fresh running metadata, full independent export or hardware restart verification.

## Architecture and exact storage contract

Source authorities: `firmware/src/sample_storage.h`, `sample_alloc.h`, `sample_journal.c`, `eng_sample.c`, `editor.c`, `editor_backup.c`; `firmware/hal/fm1_flash.h`, `firmware/src/storage_hw.c`; `tools/sampleio.py`; the unchanged editor PROTO sample helpers and `web/fm1backup.js`. Symbol/line index: `docs/qualification/u43/source-references.json`.

- Five exposed factory sources:0 CELLO,2 GTR,3 HIT,13 ORCH,14 PIANO. Historical1/4 aliases resolve to0. Numeric source IDs5–12 are USR1–USR8. Wire sample destination slots are **0–7**, not raw source IDs. Factory/preset indices and raw source namespaces differ; no ninth slot or ID renumbering.
- Shared user region: base0xA0000, size0x3C000=245760bytes/240KiB,60×4096-byte sectors. First sector is the journal. `SMP_USER_SIZE=0x14000` is a legacy per-upload ceiling, **not eight separate80KiB partitions**.
- FSMP header480bytes: magic0x504D5346, version1, nz1–16,8-byte name, data_len, IEEE CRC32 of all audio bytes, reserved fields,16×28-byte zones. Zone: byte offset, decoded count, loop start/end, rate Q16 relative to44100, root in1/16 semitone, loop predictor/index, MIDI key endpoints and loop flag. Payload begins at extent+512;32bytes at+480 hold the allocation descriptor. Implicit IMA4 low-nibble-first; there is no separate PCM/codec tag in FSMPv1.
- Native validation: n>0; ceil(n/2) within payload; valid loop bounds; index≤88; root0..2032; key0..127; rate>0 and≤4<<16; looped0/1. Native rates are not globally fixed to22050. The existing user conversion pipeline chooses mono22050 (rate32768); FACTORY_22K is not its justification.
- CRC32: polynomial0xEDB88320, initial/final XOR0xFFFFFFFF, audio coverage exactly data_len. SMA v2 also binds all480 header bytes by CRC; journal records have separate CRC and commit word. These are storage structures, not browser-supplied arbitrary flash addresses.
- Allocation is bounded contiguous first-fit over unclaimed sectors, retaining all claims permanently. BEGIN journals CLAIM before erasing a new extent; END commits header/descriptor and journal PUBLISH last. No recycling, automatic compaction or deletion reclaim. Root has128×32-byte positions including anchor; a complete upload requires CLAIM/PUBLISH capacity. A free logical slot is not proof of contiguous or journal capacity. Multiple maximum-size uploads cannot fit eight times into59 data sectors.
- Replacement stages in another extent; current published/running sample remains retained on failures before valid publication. After END, old running zones stay valid until reboot; reboot chooses the authoritative publication. Never promise rollback after uncertain I/O or END. Deletion journals a tombstone without reclaiming sectors; it remains blocked in this UI.
- An unanchored nonblank/unknown/corrupt journal is preserved and quarantined, not automatically formatted. Readback failure/timeouts set unresolved slot/global I/O fault and `flash_ok=0` to block further chip writes. Reservations survive recovery. Generation half-range/revision checks remain unchanged.
- BEGIN can write the trust anchor/CLAIM and erase sectors. It is **not a harmless capacity probe**, even if a later stage fails. No capacity-probing BEGIN is sent.

## Actual wire protocol

All frames use existing USB-MIDI SysEx and existing foreground service. No new transport/interface, generic raw sender, WATCH or automatic notes/STOP/erase.

| Command | Request args | Reply args and actual meaning |
| --- | --- | --- |
|15 SMP_INFO|none|`[8,80,(zones,nameNUL,payloadKiBceil)×8]`. Running-map metadata only; zero cannot distinguish empty/unavailable/quarantined. No free-space, journal-capacity, CRC or generation field.|
|11 SMP_BEGIN|`[slot,lenLo,lenMid,lenHi]`, byte length|`[slot,rc]`. rc0 claimed/erased stage; rc1 general refusal/I/O/storage/transport. Not a commit. Zero-length may still acquire resources natively; new preparation refuses empty payload.|
|12 SMP_WRITE|`[slot,offLo,offMid,offHi,...pack7(bytes)]`|`[slot,offLo,offMid,offHi,rc]`. Offset is bytes from extent base,≥512,256-aligned.1–256 decoded bytes. rc1 invalid/busy,rc3 flash. No accepted-length field; validate exact request and echoed offset, never invent a length ACK.|
|13 SMP_END|`[slot,...pack7(480-byte-header)]`|`[slot,rc]`.0 verified persistent publication;1 stage/unavailable/transport/journal;2 header/capacity;3 audio CRC;4 header/descriptor flash/readback;5 descriptor verification. Nonzero does not prove that nothing was written.|
|14 SMP_ERASE|`[slot]`|`[slot,rc]`, durable DELETE, no audio-sector reclaim. Blocked; not failure cleanup.|

pack7 is one high-bit mask plus up to7 low-seven-bit bytes.256 raw bytes→293 packed bytes, WRITE total303 wire bytes.480-byte header→549 packed bytes, END total556 wire bytes. Both fit existing640-byte pending RX; replies fit664-byte output. Native WRITE validates alignment and extent bounds, **not a sequential frontier**; duplicate/aligned out-of-order writes are not a safe retry protocol. The isolated browser recipe enforces exact sequential256-byte chunks plus final partial chunk, one outstanding request and zero retries.

Staging is RAM state keyed by slot, not the stable119 session nonce. No wire abort/cancel or payload-resume command exists. Browser disconnect does not roll back NOR or guarantee a stage was cleared. Reboot recovery retains CLAIM reservations. No restart, erase or cleanup mutation is automatic.

Existing backup GET66 can export objects32–39 only through its capture/list generation. Capture invokes `ed_flash_stop` and accesses the running map, not the new pending publication. It is not enabled as a supposedly harmless post-END verification substitute. Backup restore remains blocked; `fm1backup.js` is unchanged.

## Local preparation and presentation

Production changes: `web/editor.html`, `web/make_site.py`, new `sample_laboratory.js` and `sample_laboratory_ui.js`. Firmware, physical write gates, U4.2 parameter controller, original PROTO/converter/backup, emulator, assets and build inputs remain unchanged.

The existing Samples tab now permits disconnected local preparation. Protected factory IDs and eight destinations are explicit. Connected metadata is labelled a running-map snapshot with time; unknown/stale and ambiguous zero entries are not shown as verified empty space. Legacy sample mutation controls remain inert in physical mode. Local import, preview, trim, destination selection and Prepare FSMP produce **no device frames**. Upload is permanently disabled in this checkpoint; ordinary parameter authorization does not change it.

Supported import is explicitly PCM8/16/24/32 or float32/64 RIFF WAV, mono/stereo,8–192kHz. No MP3/FLAC/OGG/AIFF or extensible-WAV claim. Full RIFF/chunk/frame/alignment validation precedes existing `parseWav`; malformed/truncated/duplicate formats and embedded loop requests are rejected. No implicit loop/pitch conversion. Root is an explicit0–127 MIDI control, default60. Original files are read locally and never uploaded to a server.

Limits before processing:16MiB file,1.5million input frames,30seconds,2channels. Resulting mono array≤661500samples. Existing arithmetic channel mean and moving-average/linear resampler are reused; this is not advertised as a new high-quality resampler. Original rate/channels/bits/duration and converted duration/count are shown, including endpoint differences. No arbitrary truncation. Explicit frame trim can reduce a long local input to the per-upload ceiling.

Prepare reuses existing `buildSlot`/`imaEncode`/`crc32`. Default quantization is truncation of amplitude×32768 with int16 endpoint saturation; **no normalization/fade by default**. Optional normalization to30000 is explicit and off initially. No fade option is implemented. Max local payload81408bytes (80KiB minus512); single-zone maximum162816decoded samples≈7.384seconds at22050. This is the existing browser upload ceiling, not the universal native FSMP capacity.

Full header/zone/length/CRC validation precedes any isolated transfer test. The preparer accepts a conservative zero-reserved FSMP subset; it does not claim to validate every historical extension. IMA preview decodes the actual prepared bytes; every synthetic fixture sample is compared with native `sample_next` after simulated reboot. Waveforms are labelled LOCAL, never inferred stored audio.

Preview requires an explicit button. Its AudioContext is separate from the emulator, closed on stop/end/page exit/clear; pending close causes explicit BUSY rather than spawning contexts. One file read remains leased until completion; generation checks reject stale completions after clear. There is no background audio startup or microphone activation. Input/raw/preview buffers are bounded; conservative transient browser memory is below roughly100MiB for the accepted limits, not a measured browser heap high-water. FM1 callback allocations remain unchanged.

## Isolated transfer infrastructure

`tools/u43/reply_paced_transfer.mjs` is **test-only and not loaded in the editor**. It reuses existing request/pack/parser functions and backup-style strict ACK validation. It validates encoded content before preflight, checks eight-slot metadata and ceiling, copies bounded content, then BEGIN→sequential WRITE→END→read running metadata.4000ms/zero-retry is inherited from backup transfer practice, **not a qualified target worst-case timeout**. No production Link timeout was changed.

Progress advances by the exact chunk length only after a validated ACK. Wrong slot/offset/short/error ACK stops. No END follows unresolved WRITE; no automatic retry/restart/ERASE. Cancellation before mutation is clean; after BEGIN it is interrupted, and an unanswered mutation is uncertain. An acknowledged END is reported as `COMMIT_ACKNOWLEDGED_REBOOT_REQUIRED`, not complete live/payload/hardware verification. Failure during post-END observation preserves the commit-acknowledged distinction. There is no physical upload grant, live exclusive-transfer owner or replacement confirmation flow to enable prematurely.

Those parts deliberately remain pending native safety approval: exclusive parameter-queue drain and successful reconciliation, exact session/content-bound grants at both boundaries, occupied-slot review/confirmation, foreground upload caller, target-justified operation timeouts and controlled physical persistence tests. UI progress/success screenshots are unavailable rather than fabricated. Test infrastructure alone is not the requested product milestone.

## Host evidence and inherited failures

Raw logs, exact commands, hashes, browser captures manifest, source references and resource inventory are in `docs/qualification/u43/`. Private review includes actual browser captures using a clearly labelled simulated adapter, not an FM1.

- Local conversion/format tests:38 checks; silence, impulse, sine, transient, stereo/resampling, minimum/maximum length, malformed data/header/CRC and oversized rejection. Python `tools/sampleio.py` produces identical480-byte header and258-byte audio for the515-sample fixture; representative resampler comparison error0.0. No claim that all resamplers are bit-equivalent.
- New strict ASan/UBSan native test:4222 assertions;8wire slots, real handlers/NOR, retained unrelated data, reboot publication and exact native decoder samples, plus actual unsafe GRAINSTORM/LIVE BEGIN counterexample.
-35 isolated transfer checks across8slots, chunk/final-partial boundaries, malformed/negative/lost replies, stage cancellation and no destructive retries.
- Existing native stable protocol2909; U4.2 actual-handler7752; policy305; queue46; backup, sample-order48, GRAIN-only20 and WIN provenance11 retained.
- Existing NOR storage and fault-latch cases run strictly; sample recovery characterization and parent comparison are reported separately, including the identical parent/candidate261-result run:260 pass, one inherited C3 project-quarantine assertion fails. It is not repaired or counted as passing.
- Existing U4.1/U4.2 browser assertions are reused unchanged, with only loopback URL relocated from8765 to8873 in private temporary copies to preserve an unrelated existing server.

Host XIP limitation: the inherited fixture rebased user samples outside a statically bounded factory C array and tripped UBSan. New `tests/u43_xip/felucca_samples.h` models factory/user addressing in a single backing object and reuses the unchanged generated assets. No sanitizer suppression/exclusion or firmware change. The new native test copies factory bytes into its backing window. The unmodified legacy recovery assertions can use the same test representation via `u43_sample_recovery_test.c`; physical/target pointer and XIP safety are still unqualified. Existing U4.1 fixture failures remain tracked, not repaired.

## Required separately approved native correction

Do not implement this proposal without project-owner approval. Existing interfaces do not provide a browser-verifiable safe maintenance lease.

1. At the existing serialized CPU0 event boundary **after successful C1 join/barrier**, service an explicit bounded maintenance request. Reuse/audit `ow_packet_idle`, `ow_quiet`, `ow_health` and configuration checks. Refuse while GRAINSTORM active/draining, any LIVE/SEQ/STORM/ARP owner, sustain/pending admission, acoustic/sample reader, transport/count-in or unresolved completion exists. Do not cancel unrelated owners to obtain a lease.
2. Fence new input and CPU2 sample jobs for the entire transfer, not just one predicate check before BEGIN. Preserve release-required processing and ensure accepted-input identities remain coherent. Keep C1 in the proven RAM idle/halt state before XIP-off work; qualify normal join, timeout/fallback and reset paths. Do not use cached ENV or stale `g2_ui.view` as liveness.
3. Native BEGIN/WRITE/END must reject without flash writes unless the current maintenance lease and upload stage are valid. Publish bounded authoritative eligibility/result/capability information through a separately designed negotiated extension. No new command number is assigned here. Define how competing existing USB/UART clients are fenced.
4. Commit/abort/disconnect cleanup must not release a fence while NOR is unresolved. Preserve existing fault latch, claims and recovery; no automatic format/compaction/erase/retry. A late I/O completion cannot authorize another write. Graceful abort without reclaim may be possible, but must be proved separately.
5. Keep existing END reboot-activation contract unless a separately approved live-map change is justified. Expose a safe committed-publication identity/CRC if needed; otherwise report commit ACK and require controlled reboot before fresh metadata/readback/playback verification.

Planning only: a small request/acknowledged lease and generation could require roughly16–32bytes of explicit state and approximately1–3KiB application code, but **neither is measured or approved**, and reuse may reduce them. Target link/stack, publication ordering and full resource design are prerequisites. The8192-byte planning allowance is not consumed automatically. No persistent format/POOL allocation is proposed.

Required tests before opening the gate: all producers/modes/sustain/pending/refusal; dense GRAINSTORM and HOLD; no admission between eligibility and flash; C1 successful/failed/fallback joins; XIP RAM disassembly; flash timeout/fault-latch lifetime; competing requests/USB reset; capacity/fragmentation/journal/quarantine; all8slots; old-media/projects/backup; interrupted transfer and controlled reboot. No physical mutation until a compatible independently qualified installed OTA1 firmware and owner-approved bench procedure exist.

## Reproduction

Use existing generated headers and the exact engine pin; do not install SDKs or rebuild firmware. The parent tree must be clean at the exact U4.2 commit.

```sh
python3 tools/u43/qualify.py --parent-tree /absolute/path/to/clean-u42 --out /absolute/new/private/u43-results
python3 -m http.server 8873 --bind 127.0.0.1
# In another terminal at the same candidate source root:
# Reuse native browser descriptor tables produced by tools/u42/qualify.py.
node tools/u43/browser.mjs "$PWD" /absolute/u42-results/browser-tables.json /absolute/new/private/u43-results/fixtures/source.wav /absolute/new/private/u43-browser
```

The qualifier preserves the inherited failure by requiring parent and candidate exit1 with exactly matching output; all new applicable tests must exit0. It records exact compiler flags and uses no sanitizer exclusions. Browser transport tables come from actual native gateway descriptors; they do not represent connected physical hardware. The test-only transfer engine is never imported into the production page.

## Physical bench plan and GO/NO-GO

A. On already qualified installed OTA1/stable119 firmware: identity, read-only119 snapshot,8-slot metadata, disconnect/reconnect, no unsolicited mutations. OTA0 cannot reply. No flashing is requested.

B. Backup and recovery prerequisites; approved sacrificial **empty** user slot; recorded device/project/sample metadata; prove native maintenance guard and actual space/journal eligibility first. Current baseline fails this prerequisite. Stop before BEGIN.

C. After corrected firmware qualification and explicit owner approval only: one small synthetic bounded upload, validate replies, record native commit strength, preserve unrelated slots and factories. No ERASE, arbitrary STOP or capacity probes.

D. Controlled restart, fresh metadata/export/CRC where supported, sample selection and playback; existing project references. No physical persistence claim from host NOR reboot.

E. Approved recovery plan before sacrificial interruption testing; no deliberate power interruption until recovery prerequisites are established. Never blindly retry or infer rollback from empty metadata.

F. USB/TIMER5/foreground flash timing, full audio IRQ deadlines, both CPU stacks, C1 synchronization/fallback, GRAINSTORM workload and LCD/DMA remain physical qualification work.

**GO**: local preparation and collaborative review of the safety-gated source checkpoint. **NO-GO**: physical transfer authorization and persistent hardware qualification. No source/DSP/storage/parameter IDs or engine dependencies changed. Original historical24-file manifest remains unavailable; no verification claim. Existing worktrees/artifacts are preserved. No firmware release, merge, flashing or U4.4 implementation.
