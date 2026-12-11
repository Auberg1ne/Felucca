# U4.3b.2a.2 — foreground/storage rendezvous

Parent `872b84f9fc4d215e7a4dcce3707f98edf3e45925`; same local branch `feat/coffee-grains-u43b-native-sample-maintenance`. Engine remains `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.

**Foreground/storage rendezvous: COMPLETE for the current single-foreground CPU0 call graph, with host and source qualification.** Actual FM1 execution of the target main loop/HAL remains unqualified. This is **not an operational sample-flash lease**. `ed_smp_maintenance_permitted()` still returns0 unconditionally. No wire command, capability, browser write permission, automatic STOP/cancellation, recovery, formatting or reset is added. Full musical producer fencing, CPU2 submission suppression and session-bound transfer remain unfinished and are not implemented here.

## Production integration and coverage

| Source / symbol | Boundary covered |
|---|---|
| `core.h`, new `sample_storage_rendezvous.h` | CPU0 foreground nesting, closed admission, multipart pins and uncertainty latch; existing lifecycle compile gate |
| `main.c:fm1_main` | Arm only after startup settings/autosave work completes. Own the **entire** foreground iteration, including the inner pacing loop's UI/editor calls, not individual storage calls alone |
| `project.c:project_load/project_restore_runtime/project_save_as` | Whole operation wrappers, before scratch/runtime mutation through final return; nested restore remains owned |
| `upreset.c:up_load` | Complete preset application, including final RAM/UI metadata |
| `storage.c:st_save_to` | Complete A/B save and final readback; every error path returns through leave |
| `editor.c:ed_handle`, `editor_backup.c:ed_bk_write` | Whole handlers; publish backup/FVB continuation pins before dropping operation ownership |
| `storage_hw.c:st_read/st_erase/st_prog`, `ota_hw.c:ota_erase/ota_prog` | Existing physical I/O error returns additionally latch maintenance uncertainty; original return values and hardware operations unchanged |
| `sample_maintenance.h/.mailbox.h` | Distinct **storage-only** reservation/release results at the existing joined C0 boundary; no successful sample permission |

The outer main-loop guard is essential: it covers UI factory presets, project rename/delete/import, user preset saves, settings/autosave, backup capture/commit, FM6 operations, CDC and OTA calls that are not individually wrapped. All their current foreground dispatch occurs inside that envelope. The audio/input ISR and CPU2 render paths are not foreground storage callers. Startup operations are outside the envelope but maintenance stays unarmed until they finish. The main-loop startup and envelope ordering were checked against actual source; the native fixture does not execute target `fm1_main`.

Two operations survive across foreground iterations: backup restore (`ed_bk_put`, pin1), FM6 bank staging (`fvb_tx.on`, pin2). Their pins stay set between packets. A capture, abort, completion or error updates the pin from the authoritative existing state before operation leave. No new timeout/abort/cleanup is introduced. An abandoned existing transaction can therefore keep reservation unavailable until its existing cleanup path runs. Sample stages cannot begin because their native gate remains closed.

## Ordering and state machine

Additional state: five volatile byte fields `{depth, mode, fault, armed, pins}`. No hidden persistent state on the stack. Together with the existing3-byte mailbox: **8/32 approved explicit writable bytes**. No buffers, heap or persistent POOL.

Foreground admission uses a two-check protocol:

1. A nested call increments the current outer operation's depth. Saturation refuses and latches uncertainty rather than wrapping.
2. An outer call checks OPEN, publishes depth1, issues the existing compiler memory barrier, then rechecks OPEN **before the first operation read/mutation**.
3. If interrupted after the first OPEN check but before depth publication, the joined IRQ can reserve; on return the foreground recheck fails before any operation runs. If depth was already published, C0 must wait for final outer leave.
4. Nested work is allowed to finish under CLOSING, because it belongs to the already-owned outer operation. Its leave cannot clear the outer depth.
5. The outer leave publishes all completion, pin and error state before depth reaches0.

C0 acquisition: OPEN → CLOSING → RESERVED. It closes admission **before** observing depth. A pending outer operation leaves the existing mailbox at REQUEST and returns immediately from the IRQ; no wait loop or new scheduler. Only a later joined poll observing depth0, no multipart pin, no uncertainty, armed startup and the existing musical quiet predicates publishes `SM_STORAGE_RESERVED`. Request publication is never acknowledgement.

A multipart pin refuses with `SM_STORAGE_BUSY`; an unacknowledged CLOSING reservation is reopened so the existing transfer can finish. A musical refusal similarly retracts an unacknowledged closing request. This does not stop or restart any musical producer. RESERVED is never silently reopened. Explicit RELEASE needs a successful joined result, depth0, no pins and no fault; it reports `SM_STORAGE_RELEASED`. Join failures and uncertain state cannot release the reservation. Existing one-result-at-a-time mailbox rules prevent overwriting or consuming stale results; no counters can wrap.

`SM_STORAGE_RESERVED` means **only foreground exclusion**. CPU2 can render again next block, MIDI/event processing continues, and no sample flash access is permitted. It is not safe to use this result as an XIP-off or sample-write grant. No external caller exists in this checkpoint.

While internally reserved, the main loop defers conflicting work using a bounded15ms foreground delay plus watchdog service. Audio interrupts are not disabled. There is no spin waiting for a lease and no formatting/logging in the audio path. Required releases continue through the unchanged event path. A later external maintenance control adapter must be placed outside the blocked foreground envelope so it can observe/release a reservation; no protocol or adapter is added here.

## Failure policy

Wrappers funnel all ordinary early returns through leave without changing original operation results. A failed enter has no matching leave. Underflow/overflow and uncertain storage errors latch a maintenance fault. `st_save_to` conservatively latches **any nonzero result**, including pre-I/O validation/ownership refusal; this is not evidence that every such failure left the chip busy. Physical storage/OTA errors also latch it without changing their existing behavior.

The latch has no new automatic clear/reset/recovery. If a closing/reserved fence exists, uncertainty prevents its release. If no reservation was active, ordinary operations continue with their original return/error behavior; only future maintenance eligibility is lost. No existing sample/NOR fault latch is cleared. This conservative policy favors refusal over a potentially false storage-safe acknowledgement.

The synchronization contract is one non-reentrant foreground execution context on CPU0, interrupted by the serialized C0 audio boundary. Volatile bytes and the existing `RING_PUBLISH` compiler barrier are used; this is not a portable multi-threaded lock. CPU2 never writes these fields. Existing successful C1 join/barrier remains the only cross-core completion mechanism; it is not extended by this foreground primitive.

## Focused qualification and recovered evidence

Interruption recovery found the same parent and partial diff, no active compiler/qualification processes and intact evidence. No completed investigation or full suite was restarted.

- **101 strict ASan/UBSan storage checks**, repeated: quiet internal reservation; pre-existing outer operation; nested/reentrant calls and final-owner leave; actual project/preset early-return and save/load paths; deterministic IRQ injection inside the actual outer-entry check/publication window; rejected new operations while reserved; backup transaction begin/abort pins; pending FVB pin; uncertainty, depth overflow/underflow; mailbox BUSY/result ordering; failed-join release refusal; sample refusal with zero NOR mutation. The initial98-check run passed before the final preemption injection was added; final101-check logs supersede that count.
- Retained **60,152 joined-boundary checks**, repeated, including actual host C1 success/join and dispatch/completion failure models. That fixture leaves the foreground domain unarmed and still receives FENCE_UNAVAILABLE; it does not claim a complete sample lease.
- Retained **124 sample refusal checks**, repeated: all eight slots' BEGIN/WRITE/END/ERASE remain refused, zero NOR writes/erases, unrelated owners preserved.
- Retained strict ownership `pure`: **51 checks**, repeated. No new sanitizer exclusions.
- Exact-parent native resource comparison: default-off `.text/.rodata/.data` bytes identical, `.bss` size identical. This is a native fixture comparison, not target application identity.
- Source check verifies the target outer envelope contains editor, OTA, CDC, UI, settings/autosave and pacing-loop calls and is armed after boot operations. This is not hardware execution evidence.

No inherited failures repaired/reclassified. No broad DSP/browser suites, historical fixture reruns or target builds. Prior16-case ordinary PCM/state/RNG/decoder qualification remains preserved; it is **not reported as a fresh16-case run for this checkpoint**. Fresh ordinary behavior evidence here is project/preset/save/load and unchanged default-off native sections. No production DSP/ownership/CPU2 scheduling/storage-format/UI changes. Historical24-file manifest remains unavailable; no verification claim.

## Resources and remaining limits

Plain native O1 retained gate fixture vs exact parent: `.text +448B`, `.rodata0`, `.data0`, linked `.bss0`, `.pool0`. New explicit state5B, cumulative8B. Linked BSS0 reflects layout/padding and does not mean zero state cost. The fixture does **not** link target `main.c` or target physical HAL: this is a partial native code-cost measurement, not full firmware growth. PI32V2 application/RAM/POOL costs remain unknown; the complete correction still has the8192B application planning ceiling and32B state limit. No new POOL object exists.

Native `mix_block` frame remains480B. New plain helpers have8B frames in this build. `ed_handle` is split into a32B wrapper plus the retained handler body; call-chain stack may grow even when a wrapper's own frame is smaller. Raw `.su` reports are retained; they are not target high-water or full interrupt stack bounds. Admission/leave and reservation processing are constant work; no new per-sample processing, scans or timing claims. Target code/stack/deadline/XIP qualification remains outstanding.

Remaining unprotected/incomplete domains: musical producer admission and held-input quarantine; CPU2 dispatch suppression across a complete lease; client/session binding; transfer cleanup and native/browser writes; a foreground maintenance control adapter outside the blocked iteration. Low-level `st_read/st_prog/st_erase` are not standalone general-purpose admission APIs; their current post-boot callers rely on the audited outer foreground envelope. New callers outside that envelope, additional foreground execution contexts, or storage calls from ISR/C1 would invalidate this proof and must leave maintenance unavailable until integrated and qualified.

## Reproduction and stop point

```sh
python3 tools/u43b/qualify_2a2.py --out /tmp/u43b2a2-focus-NEW
python3 tools/u43b/resources_2a2.py --out /tmp/u43b2a2-resources-NEW
```

Output directories must be new. No extra worktree, target toolchain or archive is created. Committed evidence contains only source/text logs and checksums; native executables and temporary linked source views stay outside Git. Existing target collector allowlists are not extended or claimed usable for this changed production set.

GO: focused local foreground/storage checkpoint under its documented single-CPU0-foreground contract. NO-GO: operational sample-flash lease, native/browser mutation, target qualification, incomplete-feature publication. No .2a.3 implementation, push, merge, flashing or release.
