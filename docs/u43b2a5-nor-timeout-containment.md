# U4.3b.2a.5 — NOR containment policy and target feasibility

Parent: `979937abdbc8e710e373fc1a9f7ca9bcd52bf4ff`.
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Branch: `feat/coffee-grains-u43b-native-sample-maintenance`.

## Decision

**GO for the isolated, unconnected RAM containment policy and host proof.
NO-GO for operational NOR timeout containment, XIP-off maintenance, or physical
sample installation.** This is the explicitly permitted independently verifiable
portion, not a claim that the existing driver is repaired. No production driver,
includer, caller, feature flag, lease grant, protocol, UI, DSP or storage format is
changed. Sample mutations remain unconditionally refused in `editor.c`, including
the independent journal guard. No real SPI transaction, erase, program, reset,
flash installation or publication occurred.

The original historical 24-file manifest is unavailable. No verification claim is
made for it. All pre-existing tracked files in this worktree must remain identical
to the exact parent; only the new policy, test, runner and evidence/report are
eligible. Other worktrees and the separately documented Alpha1A are not used.

## Complete existing execution path

The following paths are audited, NOT modified:

| Boundary in existing source | Existing behavior and unresolved condition |
|---|---|
| `src/storage_hw.c:st_read/st_erase/st_prog` | Foreground storage wrappers; `flash_ok` and range checks; IRQ masking and RAM calls. Erase silences audio/LEDs first. `FSR_UNCERTAIN()` is called after errors return. This is too late to make an unsafe XIP return safe. |
| `hal/fm1_flash.h:fl_erase4k/fl_write` | Save IRQs, indirect far-call RAM code, restore IRQs. Program splits into <=256-byte page-contained chunks; an error stops later chunks. IRQ restore is an enable operation, not a nested saved-mask restore. Future maintenance caller must have the verified foreground IRQ context. |
| `fl_enter` | Wait for cache idle, save SFC/SPI, refuse unsupported continuous modes 6/7 before XIP disconnect, wait for SFC idle, disconnect SFC/pins and configure SPI0. Cache/SFC waits are unbounded and have no qualified controller-failure policy. |
| `fl_spi_wait` | Poll bounded iteration count, clear pending flag and report error. This is an iteration limit, not a calibrated time bound. |
| `fl_tx/fl_rx/fl_addr/fl_wren/fl_rdsr` | **Discard `fl_spi_wait` errors.** A received clear WIP bit is not checked complete-transaction evidence. WREN/WEL may also be uncertain. |
| `fl_erase4k_ram/fl_prog_ram` | Check ranges/page boundaries; enter SPI, WREN and WEL test; issue command; invalidate cache and poll ready. WEL refusal and timeout both reach unconditional `fl_exit`. Readiness is not proved on those error paths. Invalid requests/unsupported entry modes return before a new operation is issued. |
| `fl_wait_ready` | Sample `(T4_CNT-t0)/24`, read SR1, accept clear WIP, otherwise return -4 when elapsed > max. Unsigned subtraction tolerates one counter wrap, not an arbitrarily long stalled window. SR1 validity is not represented. |
| `fl_exit` | Restore SPI, return pins to SFC, synchronize, wait SFC idle, restore saved SFC config and synchronize. **No NOR readiness test.** |
| `fl_inval` | Uses SFRs, cache idle and inline `flushinv`; no physical proof that all cache/controller failure cases are safe or bounded. |
| `fl_jedec_ram/fl_status_ram/fl_read_ram` | Also use unchecked byte transfers and unconditional exit. They are not a safe uncertain-busy recovery API. |
| `project.c:persist_boot` | JEDEC and status gate persistence at boot; not evidence that fetching boot/XIP code while a warm-reset NOR is busy is safe. |
| `fl_verify_xip` | Reads through XIP only after a return; cannot prove the safety of that return. |
| `src/editor.c`, `editor_backup.c`, `ota_hw.c`, `project.c`, `upreset.c`, `storage.c`, `fm6_vbank.c` | Sample/journal and ordinary persistence/update consumers ultimately reach the shared driver. Sample mutations remain denied. **The unchanged ordinary persistence/update driver retains its inherited timeout risk; this policy does not repair it globally.** |
| `loader/loader.c` | Same driver, different range window, RAM-based loader with IRQs off; separate callers and watchdog. Any future shared-driver correction must qualify loader dependencies and cannot assume application-only constraints. |

`main.c` arms an approximately eight-second watchdog; `fm1_sys.h` watchdog
helpers use the P33 path. The loader also arms/feeds a watchdog. Consequently,
"stay forever in a RAM loop" is not yet a safe terminal policy: reset may occur
while NOR is unresolved. Existing watchdog functions are not automatically
RAM-safe, and disabling/feeding a watchdog has not been justified here. No such
change or automatic reset workaround is introduced.

## Invariants and implemented policy

`hal/fm1_nor_containment.h` supplies `fnc_begin`, `fnc_observe`, `fnc_finish` and
the eight-byte `fnc_state_t`. They always inline; no code or storage is emitted
by the actual firmware because it does not include this header. The focused test
instantiates the real observation implementation in `.ram_text` as a native
leaf. This establishes host leaf behavior, not PI32V2 placement.

| State/event | Required disposition |
|---|---|
| OFF + explicit begin on clean initialized RAM record | WAIT; record TIMER4 start. No automatic begin/retry. |
| WAIT + checked valid busy SR1, valid clock, before deadline | PENDING; caller remains in RAM, XIP off, IRQs masked and C1 fenced. |
| WAIT + checked valid ready SR1, valid clock, before deadline | EXIT_OK; necessary policy permission only. Controller/mode restoration, C1 and all other hardware gates still apply. |
| Invalid/incomplete SPI transaction, invalid clock/deadline, ordering/corruption | Sticky FAULT / HOLD. Never interpret apparent SR1=0 as success. |
| At/after deadline, including first READY at that time | Sticky FAULT / HOLD. Deliberately more conservative than inherited driver's ready-first test; **not wired in**, so no existing timing semantics change. |
| FAULT + later READY, new begin, finish or restored clock | HOLD; no recovery permission and no fault clear API. |
| READY + successful separately proven controller exit and IRQ restoration | Explicit finish permits OFF bookkeeping. A repeated observation instead faults; there is no indefinitely reusable READY receipt. |

**HOLD is a decision, not a physical parking mechanism.** The helper returns to
its RAM caller. No operational executor has been installed; it must not be used
as an adapter that simply returns an error to flash code. The future RAM executor
must prevent exit, IRQ restoration and XIP return on HOLD. All terminal behavior,
including watchdog/exception exposure, remains a hardware gate.

The caller must supply a complete checked command+address/data/status transport
result and a reliable clock; today's `fl_rdsr` cannot supply that contract. It
must keep a fixed reviewed deadline for the entire operation, not increase it
during polling. The record must survive the entire window/fault; zeroing a local
record or invoking a new window after a fault is prohibited. One uint32 TIMER4
wrap is supported; elapsed observations must span less than 2^32 ticks (~178.96s
at 24MHz). Stopped clock or unresolved wrap history is invalid. No timeout is
proof of readiness, and no deadline derives from an observed maximum here.

## Fresh host qualification and resources

Reproduce from this checkpoint with a fresh external output directory:

```sh
python3 tools/u43b/qualify_2a5.py --out /tmp/u43b2a5-NEW
```

The runner records exact commands/logs, replays the strict policy test, invokes
the repository `tools/build.py:mmio_check`, checks no production includer exists,
compares native default-off executable sections and retains the unchanged
`qualify_2a4.py` suite. Machine results are committed under
`docs/qualification/u43b2a5/`. Existing sources, goldens and exclusions are not
edited. New containment tests use strict ASan/UBSan with no exclusions.

The new test covers normal immediate/delayed ready, every SR1 byte, invalid SPI
completion even with clear WIP, invalid clock/deadline, exact-deadline/late-ready,
single timer wrap, 100000 synthetic permanent-busy observations, duplicate and
corrupt state, refusal to restart/finish/recover a fault, and deterministic replay.
Synthetic observations perform **zero device I/O**, not actual program/erase.

Fresh final-source results:

| Gate | Result |
|---|---|
| Containment policy, strict ASan/UBSan | **128212 checks**, identical strict replay and plain build output |
| Native `.ram_text` observation leaf | **138 bytes**, no calls; **8-byte** compiler stack frame (16 under instrumentation) |
| Existing CPU2 lease | **1104** per fixed subset, **1103** rotating; all 14 fixed subsets plus rotating repeated deterministically |
| Producer / sample refusal / storage rendezvous | **20557 / 124 / 101** checks, repeated |
| Joined mailbox / ownership | **60152 / 51** checks, repeated |
| PCM/state/RNG/admission/decoder oracle | **16/16** pairs, all four personalities, C0/C100, single/four-track histories |
| Repository MMIO validator | PASS, no errors |
| Default-off fixture | `.text/.rodata/.data` bytes identical; BSS size identical |
| New applicable failures | None |
| PI32V2 / physical NOR / stack high-water | Unavailable / not attempted / unqualified |

Inherited unrelated FX signed-shift and historical storage/browser fixture gaps
remain documented by U1/U4 and are not repaired, rerun broadly, or counted as
passes here. Existing source-contract output intentionally still identifies the
unrepaired live-driver timeout blocker. No sanitizer exclusions were added.

Default-off equivalence follows exact-parent identity of every existing tracked
production/test/build input and absence of a production include. Native fixture
`.text/.rodata/.data` bytes and BSS sizes are also compared using these verified
identical inputs. This is not a new independent PI32V2 binary comparison. The
retained runner freshly replays all 16 PCM/state/RNG/admission/decoder oracle
pairs; by unchanged production inputs they are also exact-parent .2a.4 results.

Installed application/static state/POOL delta is zero by unreachability and
unchanged build inputs. Future integration would reserve **8 additional durable
RAM bytes**, making **29/32** explicit maintenance bytes before any adapter state;
this is conditional and not allocated now. Target ABI alignment/stack/code must
be measured independently. Native leaf bytes and compiler stack frames are in
the committed results; test harness state/frames are not firmware costs.

## Target feasibility and required evidence

No installed PI32V2 compiler or AC79 SDK was found in the environment paths,
known earlier installation locations or bounded `/workspace`/`/home/agent`
searches. No download/install, substitute host firmware, or target build was
performed. Actual current PI32V2 consumption and headroom remain **unavailable**.
The older U3.2 OTA1 reference 548400/55848/337552 bytes is not a new measurement.

Before operational integration:

1. Validate against the actual 0x856014 NOR/controller evidence: checked SPI
   completion, status framing, failure/readiness semantics, clock behavior,
   permitted exit sequence and watchdog/exception-safe terminal disposition.
   A JEDEC ID check is not a manufacturer fault-behavior specification.
2. Verify `_rt_load/_rt_start/_rt_end` and startup copy before first call.
   `app.ld` provides shared RAMTEXT 0x01C00000..0x01C06000 for `.ram_text` and
   `.c1_text`, with XIP load images. Check combined run/load budgets, not only
   total application size. All constants, literals, veneers, compiler arithmetic
   helpers, callbacks and stack arguments must stay RAM/immediate/SFR-only.
3. Use existing far-call entry, foreground IRQ-context checks and joined C1
   barrier/suppression. Audit nesting, exceptions, NMI/watchdog and DMA; IRQ
   masking and a software idle receipt alone are not physical XIP exclusion.
4. Inspect actual PI32V2 ELF sections, relocations and disassembly, including
   begin/observe/finish inlining and adapter/executor. Preserve the stock RAM
   no-call/C1/MMIO validators; audit indirect dependencies beyond them.
5. Measure actual stack frames/high-water on both cores and safe audio/DMA
   disposition during the maintenance window. No complete IRQ/deadline or stack
   qualification is inferred from native execution.
6. Preserve cumulative +8192 application ceiling, <=32 explicit maintenance
   bytes, no POOL/buffers/capacity changes. Existing target collector allowlists
   do **not** yet cover the active .2a.2–.4 HAL/runtime changes; review/extend the
   exact whitelist before using a collector, rather than bypassing it.

## Remaining critical path / Christmas schedule

Next checkpoint: **checked SPI evidence plus hardware-supported RAM fault
executor design**, with NOR/controller/watchdog prerequisites explicit. Do not
enable the candidate or increase timeouts merely to complete the stage.

Then: operational target RAM/CPU2 window proof; session/client/generation-bound
sample protocol and abandoned-stage cleanup; authoritative allocator/journal
capacity reporting; guarded browser upload/readback and reboot-required commit
handling; controlled physical installation and interruption/recovery tests with
backup/rollback prerequisites. All eight user slots, producer identities and
existing samples must be preserved. No new sample command/capability is allocated.

Shorten the path by reusing the qualified rendezvous/fence/lease, preparing
target disassembly checks and browser contract tests while collecting only the
missing chip/watchdog evidence. Keep one fixed complete OTA1 profile and preserve
existing artifacts. Do not repeat musical/DSP audits for unconnected policy code.
Physical upload remains mandatory; a Christmas release cannot claim it while
the fail-closed boundary remains necessary.

**NO-GO remains explicit:** complete NOR containment, XIP-off operations, sample
write permission, physical installation and release. This local checkpoint is
only a host-qualified design/kernel boundary. No automatic next phase or push.
