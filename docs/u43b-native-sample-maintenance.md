# U4.3b — incomplete lease, fail-closed native checkpoint

Parent `da8cea150593cacb5a7e7449becb43d2be0074bc`; engine `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.

**This is NOT the completed maintenance lease.** The bounded pass preserves a safe checkpoint under assignment§13. The full requested acquisition, admission fence, client/generation binding, negotiated protocol and cleanup are unfinished. No claim is made that they are impossible within32bytes/8192target bytes. No additional resource approval is requested.

## Implemented

Only production file: `firmware/src/editor.c`.

`ed_smp_maintenance_permitted()` currently returns false unconditionally. `ed_smp_blocked()` and the independent metadata writer `ed_smp_journal_write()` require that permission. Existing BEGIN11, WRITE12, END13 and ERASE14 therefore refuse before any NOR mutation. The actual command/handler paths are retained in source; no successful-grant backdoor, test-only bypass or new compile option exists. No extra writable state, buffers, POOL or persistence fields.

The state machine is one closed state: **NO_LEASE → mutation refusal → NO_LEASE**. There is no acquisition boundary, successful lease, active admission fence or release transition yet. Stable119 is not advertised as maintenance support. No new command/capability is implemented or claimed. The browser remains unchanged and blocks physical sample writes at both request/raw boundaries.

The guard performs no transport STOP, owner cancellation, voice mutation, stage cleanup, format/erase, retry, reset or resume. New tests demonstrate that active GRAINSTORM ownership and admitted LIVE voices are preserved when sample operations are refused.

## Necessary compatibility restriction

All native sample mutation clients, including legacy USB/UART and the SMP11–14 sequence used by backup restore, are temporarily read-only. This includes quiescent clients. Current packets lack per-operation client/generation tokens and no entire-transfer fence has been established; a foreground idle predicate would not preserve the safety invariant. Do not use legacy upload/restore utilities to bypass this checkpoint. An older restore client can restore unrelated objects before sample refusal; it is not an atomic restore and must not be presented as supported here.

`ed_bk_write` explicitly rejects sample object IDs32–39 (it accepts only0–9); sample restoration uses guarded commands11–14. All CLAIM/PUBLISH/DELETE mutation callers are in the guarded editor implementation. Metadata reads, playback of previously committed samples, boot recovery, storage formats, eight slots, factory IDs/aliases and119parameters are unchanged. Firmware update/loader operations are separate existing mechanisms, not sample-transfer authorization; they are neither exercised nor newly enabled.

END's old durable-publication/reboot-activation contract is untouched but unreachable for a new upload in this checkpoint. Previously committed media still recovers normally. No new cleanup path can discard CLAIM reservations or clear the fault latch.

## Qualification

`tools/u43b/qualify.py --parent-tree CLEAN_U43 --out NEW_PRIVATE_OUT` records commands/logs. Parent must be the exact commit above.

- 124 strict ASan/UBSan native checks: all8slots, BEGIN/WRITE/END/ERASE refusal, independently guarded journal writer, backup sample-ID refusal, zero writes/erases and unchanged NOR; quiet, GRAINSTORM PLAYING/OWNED with actually admitted LIVE note, running legacy transport/pending PLAY and storage fault. Refusal does not stop or cancel musical state.
- Original unsafe oracle remains unchanged in `tests/u43_sample_safety_test.c`; its4222-check parent evidence is retained in `docs/qualification/u43/native.log`. It is not rewritten into the candidate expectation. That original successful-upload oracle is intentionally not claimed passing on a candidate that refuses uploads.
- Strict native stable119 protocol:2909checks on both parent and candidate.
- 16 selected parent/candidate PCM/state/RNG/admission/decoder histories match exactly:4personalities×C0/C100×single/four-track histories using the existing pointer-free granular oracle. These audio comparisons use plain native builds; no sanitizer exclusions are introduced. Strict safety/protocol builds are separate.
- Retained browser policy305, controller46, local preparation38, isolated transfer35; backup, GRAIN-only, sample-order and WIN provenance checks pass. No browser captures or review package created.
- The inherited C3 recovery classification is **not carried forward as an identical candidate run**. Its setup requires successful uploads, now deliberately refused. Parent failure evidence stays historical; candidate full recovery/successful-transfer qualification is outstanding.

CPU2, DSP, ownership, scheduling, admission and native UI sources are byte-identical to the parent. Existing CPU2 evidence can be reused for unchanged ordinary playback, but **does not qualify an operational maintenance lease**. No C1 acquisition/fallback/reset or XIP-off maintenance call chain is newly qualified. With no grant, sample flash operations cannot execute regardless of C1 state. Actual physical timing, halt effectiveness, stacks and persistent hardware storage remain unqualified.

## Resource evidence

Native ASan stable-test translation-unit deltas (not target code sizes): text−992B, rodata−120B, data−704B, BSS0B; host pool section absent because the existing fixture strips target attributes. Decreases include sanitizer metadata and compiler-eliminated sample paths, not a feature-preserving optimization claim. Additional explicit writable state0B; no new persistent POOL.

GCC instrumented static frames: `ed_handle`2768B parent/candidate, `request`256B parent/candidate, native test main6800B parent/candidate. These are host frames, not target stack high-water or complete IRQ call-chain bounds. Raw section and .su evidence accompanies the checkpoint.

No PI32V2 build was performed. Target application/RAM/POOL deltas are unknown. The1–3KiB estimate and8192B/32B limits apply to the unfinished full lease, not a measured result for it.

## Exact remaining work

1. **Joined CPU0 acquisition:** `mix_block` in `firmware/src/fx.c` reconciles after C1_WAIT, then OW_POLL/GA_AFTER. Use a request/acknowledged bounded publisher at that boundary, not foreground inspection of mutable runtime. Reuse/audit `ow_packet_idle`, `ow_quiet`, `ow_health`; include GRAINSTORM/HOLD, every owner/reader/pending note and storage transaction. No forced stops.
2. **Entire-transfer fence:** cover `events_block`, `keyboard_block`, MIDI accepted-input identities, legacy note/ARP/SEQ entry points, G2/GA command processing, CPU2 submissions, foreground preset/project changes and competing storage. Required releases must keep progressing. Prevent held/rejected input replay on exit. This cross-path invariant is not implemented or proved in this pass.
3. **Client/session/stage:** `ota_frame_get` currently yields shared bytes/length with no retained client origin. Ordinary sample packets carry only slot/length/offset/data, no generation. A fresh control token alone cannot bind later legacy writes. Design origin retention and generation-bearing operation envelopes together. IDs1–38,64–82 are occupied in the relevant namespace;83 is only an audited candidate, **not allocated**. No maintenance capability is advertised.
4. **C1/XIP:** matching DONE plus barrier must establish RAM idle before flash and suppress new jobs throughout the lease. Timeout/fallback holds require explicit qualification; cannot assume CPU0 masking alone or reset a fence after unresolved completion. Existing `fm1_cpu1_hold/wait` mechanisms are references, not newly integrated.
5. **Cleanup:** finite abandoned-session handling with native NOR fault latch/retained claims; no fence release while chip/C1 state is uncertain. No automatic erase/retry/restart/reclamation. Successful commit remains reboot-required.
6. **Qualification:** successful quiet acquisition and authorized transfer, all producer/fault/fallback/abandonment cases, old client compatibility, full sample recovery and resource review. The current native denial must not be replaced with a foreground `is_idle` check to make tests pass.

The full native correction remains within the existing project-owner approval scope, subject to resource limits; no fresh approval is implied merely to resume the unfinished work. Publication is withheld because these mandatory full-lease qualification gates have not passed.

## Target collector preparation

`tools/u43b/target.py` reuses U3.2's collector/profile, pins the approved compiler/linker/SDK and permits only this editor production diff from the exact parent. It preserves all12 GRAINSTORM feature flags, NATIVE_LAB=1, T2/T3, CPU2 and existing compact flags with OTA0/1. Dependency mismatch aborts; no install or fallback. It records existing build logs/sections/symbols/disassembly, source/generated-header hashes, application delta and a NO_WORKING_LEASE review marker. A successful link is not qualification.

The collector help/pin plumbing is host-checked only. The checkpoint is local/unpublished; **do not run target builds or assume Codespaces can fetch it** until the full lease or an explicitly approved intermediate publication is available. No archive or second worktree is needed. After an available exact checkpoint is checked out cleanly in the existing dedicated Codespace:

```sh
set -euo pipefail
cd /workspaces/coffee-grains-p51-target
: "${JIELI_TOOLCHAIN:?Reuse the approved installed JieLi toolchain root}"
: "${AC79_SDK:?Reuse the approved installed AC79 SDK checkout}"
test -z "$(git status --porcelain --untracked-files=no)"
u43b_results=$(mktemp -d /workspaces/u43b-results.XXXXXX)
git rev-parse HEAD > "$u43b_results/source-sha.txt"
for ota in 0 1; do
  python3 tools/u43b/target.py target --native-lab 1 --ota "$ota" \
    --out "$u43b_results/OTA$ota" \
    --compiler-sha256 c45189ee624de0430deb0db02e6dce171fb5538e7fe323e3964dc8ac6236240f \
    --linker-sha256 fd61aff15616bb6f6b58fd2e9ede7af741c7bf05facb3e0cb3d3c9817c268fd9 \
    --sdk-commit d179b4484759423312073f5fbb232501aa491047
done
printf '%s\n' "$u43b_results"
```

This block deliberately does not fetch or guess an unpublished ref/tool path. The eventual source SHA must be pinned explicitly at publication. Existing build directories are preserved by the inherited collector. No toolchain/SDK reinstall, flashing or release.

## Decision

GO only for the local closed-gate safety checkpoint. NO-GO for completed U4.3b, successful native acquisition, physical uploads, target qualification or publication under the full-lease acceptance gate. No screenshots, ZIPs, extra archives, UI/DSP/persistence changes or U4.4 implementation. Historical24-file manifest remains unavailable; no verification claim. Other worktrees and evidence are untouched.
