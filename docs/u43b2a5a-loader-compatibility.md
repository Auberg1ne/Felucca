# U4.3b.2a.5a — independent OTA loader include context

Parent: `b97f506af9dfc0fc591dc65a53834a13a7b7748f`.
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Isolated branch: `fix/coffee-grains-u43b2a5a-loader-compatibility`.
Worktree: `/workspace/work/coffee-grains-u43b2a5a-loader-compatibility`.
Authorized archival destination: `checkpoint/coffee-grains-u43b2a5a-loader-compatibility`.

## Finding and minimal correction

External Codespaces PI32V2 evidence established that the independent
`firmware/loader/loader.c` includes `src/usb.c` without the application `core.h`
producer-fence context. `midi_enqueue` therefore treated `SM_MIDI_REJECT` as an
undeclared external function and the loader link failed. This is a confirmed
integration regression, not a missing compiler/SDK problem or relocation-range
problem to fix with a linker option.

The only production change is **four added lines in loader.c**: comment,
loader-local `#define SM_MIDI_REJECT(st,a,b) 0` immediately before the USB include,
and `#undef` immediately afterward. The separate update loader has no application
producer, musical ownership or maintenance acquisition domain. Its existing USB
MIDI queue/parser, update request recognition, range restrictions and permissions
are preserved. No fallback is added in usb.c or a shared header. The application's
real `sample_producer_fence.h` hook and include order are byte-identical to parent.
No wrapper, protocol, DSP, allocator, storage, timer or persistent state changes.

## Shared-source translation unit audit

The quoted-include graph was inspected for every application, loader, simulator
and top-level native test root reaching maintenance-using shared C source:
**160 roots**. The committed include-audit records the relevant shared sources
and the context providers. This conservative graph includes conditional paths;
it does not claim that every possible build profile was compiled.

| Context | Evidence / result |
|---|---|
| Independent loader | Actual complete C TU passes native syntax checking with implicit declarations fatal; also checked with full inherited ALPHA/dependency/T2/T3/LAB flags |
| Exact parent loader | Required negative control fails specifically for implicit `SM_MIDI_REJECT` |
| Complete loader behavior | Preprocessed fixed TU exactly equals parent with only its intended loader-local no-op hook supplied; not a claim of PI32V2 binary equality |
| Production application | `core.h` already includes real producer/rendezvous providers before shared users. Strict syntax audit records exactly the same two inherited `graph_wheel`/`graph_fm6` implicit-declaration errors on parent and candidate; no additional errors |
| Native hostsim | Full ownership-feature syntax check passes with implicit declarations fatal |
| Browser emulator | Its hostsim includes core/provider. Separate strict native syntax audit reports the same two existing graph declarations; no new maintenance-macro failure. Not a WASM build |
| USB-only test TUs | usb_desc_test, uac_test, midi_uart_test, uart_dma_test lacked their standalone context. Each now explicitly includes the **existing** producer header, no permissive new stub/global fallback. Disabled/enabled behavior follows that real header |
| Storage backend-only test | storage_fault_gate_test lacked FSR_UNCERTAIN context. Now explicitly includes the existing rendezvous header; no production backend change |
| Other shared users | `libc.c`, `ota.c`, loader `ldr_core.c` add no maintenance macro use; other application/storage roots include their existing provider, including conditional disabled-domain cases |

The inherited graph findings remain **errors in the strict audit**, not suppressed
or counted as global strict application PASS. Stock target compilation previously
reported those warnings; correcting them is unrelated and intentionally excluded.

## Fresh host qualification

Run in the corrective worktree, preserving a readable exact-parent worktree:

```sh
python3 tools/u43b/qualify_loader_compat.py \
  --out /tmp/u43b2a5a-NEW \
  --parent-tree /workspace/work/coffee-grains-u43b-native-sample-maintenance
```

The parent path must still identify exact b97f506a. Inspect rather than reset it
if it has advanced. All outputs are external; the parent is opened read-only.

New relevant compile checks use `-Werror=implicit-function-declaration`.
Native runtime fixtures use strict ASan/UBSan with no new exclusions. Results:

- Independent loader syntax PASS and required negative control reproduced.
- Full loader preprocessing matches intended parent context exactly.
- USB-MIDI/SysEx/update requests and UART parser pass/replay; UART DMA covers
  840000 bytes of NRPN/note-off streams and 70000 continuous packets.
- Compact and CDC/UAC composite USB descriptor/parser fixtures pass/replay;
  UAC-only independent compilation passes for CDC0 and CDC1. No physical USB/SIE
  access and no broad UAC performance claim.
- Storage-fault gate: six checks pass/replay using simulated backend only.
- Actual producer fence: **20557** strict checks pass/replay, including rejected
  new work and preserved required releases. Application USB source is unchanged.
- .5 containment policy: **128212** strict checks pass/replay.
- Retained .4 CPU2 lease all14 fixed splits + rotating, repeated; producer,
  sample refusal124, storage101, joined60152 and ownership51 pass.
- **16/16** PCM/state/RNG/admission/decoder oracle pairs match. All application
  production inputs are exact-parent-identical, so no musical change is introduced.
- Default-off native fixture `.text/.rodata/.data` bytes identical; BSS sizes
  identical. Native section deltas **0/0/0/0**. Stock MMIO validator passes.

The unchanged older .4 runner retains its original compiler switches; it is not
relabeled a new fatal-implicit-declaration check. The new strict loader/parser/
producer checks independently enforce that rule. Unrelated historical FX,
storage and browser fixture limitations remain documented and are not repaired.
No golden or assertion weakening, sanitizer exclusions or actual NOR operations.

Machine results, scoped raw logs and include-audit are committed under
`docs/qualification/u43b2a5a/`. Full local outputs remain in
`/workspace/artifacts/u43b2a5a-qualified`; discovery/full-loader/simulator syntax
logs are in `/workspace/artifacts/u43b2a5a-discovery`.

## Resources and target acceptance

No runtime state, stack data, buffers, POOL or application logic is added. Native
application fixture code/rodata/data/BSS deltas are zero. There is no comparable
successful parent PI32V2 loader output at this checkpoint, so target loader byte
savings/cost are **not measured**. Constant-zero hook should compile away, but
that expectation is not target qualification.

Codex and Codespaces are separate. User confirmed the recovered Codespaces
compiler/linker pins, AC79 SDK d179b4484759423312073f5fbb232501aa491047 and engine
pin. No PI32V2 build ran in Codex. The independent Codespaces rebuild must succeed
before claiming this corrective target qualified. Physical NOR/IRQ/stack/halt
and installation remain NO-GO independently of a successful link.

Use the unchanged full profile with `build.sh`, not the compact OTA0-forcing
wrapper. From a **fresh isolated source export** of the exact published corrective
commit (see report's fetch/archive instructions), with verified toolchain/SDK env:

```sh
for cg_var in ${!FELUCCA_@}; do unset "$cg_var"; done
export FELUCCA_SIZE=1 FELUCCA_CPU2=1 FELUCCA_FLASH=1 FELUCCA_OTA=1
export FELUCCA_SLICE=0 FELUCCA_ICONS=0 FELUCCA_CDC=0 FELUCCA_UAC=0
export FELUCCA_FACTORY_22K=1 FELUCCA_BOOT_ART=1 FELUCCA_HOME_ART=1
export FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 FELUCCA_NATIVE_LAB=1
export FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1
export FELUCCA_GRAINSTORM_RELEASE=1 FELUCCA_GRAINSTORM_COUNTERPOINT=1
export FELUCCA_GRAINSTORM_CONDUCTOR=1 FELUCCA_GRAINSTORM_MOTION=1
export FELUCCA_GRAINSTORM_CHAOS=1 FELUCCA_GRAINSTORM_SPACE=1
export FELUCCA_GRAINSTORM_CONDUCTING=1 FELUCCA_GRAINSTORM_MEMORY=1
export FELUCCA_GRAINSTORM_MORPH=1 FELUCCA_GRAINSTORM_SEQUENCE=1
set +e
./build.sh > "$CG_RUN/target-build.log" 2>&1
cg_rc=$?
set -e
printf '%s\n' "$cg_rc" > "$CG_RUN/BUILD-EXIT"
tail -n 50 "$CG_RUN/target-build.log"
test "$cg_rc" -eq 0
```

`CG_RUN` is an existing fresh private evidence directory under /tmp, outside
source. No `--release`, install, USB probing, hardware reset or flash operation.
Builder derives all ownership dependencies from ALPHA; retain them and stock
RAM/C1/MMIO/entry/ROM/resource/loader-RAM checks. Full CFLAGS reach the loader
through the existing builder; don't disable features to hide an error.

Collect full build tree, loader ELF/object/disassembly/ota.bin, application
ELF/BIN/FWSC, source/engine/tool/SDK pins, exact env, generated-header hashes,
sections/symbols/full+RAM/C1 disassembly and warnings. Specifically confirm **no
implicit SM_MIDI_REJECT and no unresolved symbol/relocation for that name** in
loader. Keep the two known graph warnings separately inventoried. Inspect actual
placement; stock loader validation rejects allocated sections outside RAM.

Unchanged planning gates: application<=556592 B (U3.2 OTA1 reference548400+8192
cumulative correction ceiling), physical XIP capacity581564; static RAM within
73728 with builder's>=4096 spare; no POOL growth over337552 of368640; explicit
maintenance state<=32B (still21 installed); RAMTEXT/C1 fit24576. Report actual
sizes and deltas, not native extrapolation. Package/source integrity, complete
linked feature dispatch and independent repeat-build comparison remain required.

## Preservation and incorporation into .2a.6

The original engineering branch/worktree, its two untracked .6 files, Alpha1A,
MOD119, documentation/export and other checkpoints are not modified. The local
preservation record fingerprints both .6 files before/after qualification.
The original24-file historical manifest remains unavailable; no claim made.

After explicit resumption approval, the cleanest integration **if engineering
HEAD is still b97f506a** is a reviewed fast-forward cherry-pick of this exact fix:

```sh
# FUTURE integration instructions ONLY; not executed by this corrective task.
cd /workspace/work/coffee-grains-u43b-native-sample-maintenance
sha256sum firmware/hal/fm1_nor_checked_spi.h tests/u43b2a6_checked_spi_test.c
git status --short
# Set FIX to the verified published correction SHA from the delivery report.
test "$(git rev-parse HEAD)" = b97f506af9dfc0fc591dc65a53834a13a7b7748f
git diff-tree --no-commit-id --name-only -r "$FIX"
# Verify no path overlaps the two untracked .6 files, then:
git cherry-pick --ff "$FIX"
sha256sum firmware/hal/fm1_nor_checked_spi.h tests/u43b2a6_checked_spi_test.c
```

Compare fingerprints; no stash/reset/clean/overwrite. If HEAD advanced, inspect
and separately review ordinary cherry-pick conflicts, rather than forcing it.
Do not treat this correction as completed .6 or automatically publish .6.
Historical .5 runner's narrow source-change assertion will correctly reject this
intentional loader change; preserve it and use the explicit new-stage evidence,
not a silently broadened old assertion.

**GO:** focused host loader-context correction and authorized archival publication.
**PENDING:** independent full-feature PI32V2 Codespaces rebuild.
**NO-GO:** sample writes, physical NOR maintenance, installation or release.
