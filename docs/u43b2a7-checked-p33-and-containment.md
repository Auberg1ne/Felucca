# U4.3b.2a.7 — disconnected checked P33 and containment feasibility

Exact parent: `a53ccdb06ee429efdfb89768ab82eeeb569d4244`.
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Part A and Part B are separate files/tests; neither connects to production.
No existing firmware, DSP, UI, sample assets, protocol, persistence or allocator
input is modified. Alpha1A is not opened or operated on. Its user-verified
package identity remains `7ed4a37df75d4702b6d10e34de71d7cb5622d3f62035ada8f691e544a5f447ea`;
this checkpoint does not establish its binary-to-source provenance.
The historical24-file manifest remains unavailable.

## Implemented boundary

`firmware/hal/fm1_checked_p33.h` supplies `fcp_byte` and `fcp_transaction` through
compile-time abstract SFR operations. No actual register adapter is supplied.
Command, address and data/dummy byte must each start successfully, acquire a
fresh completion and finish with valid response/ack evidence. Closure must
succeed before any response is published. Only exact1 is success. Pending polls
are bounded by the supplied iteration budget; it is not a calibrated time.
At most3*budget poll observations occur; no retry or error cleanup is performed.
The caller must serialize use; the active marker is not a lock or cross-core
synchronization mechanism. Reentrant entry latches a sticky fault.

The caller-owned record is2 B, byte-aligned on the tested host. Nothing allocates
it in production. Faults cannot be cleared through this interface. The original
response remains unchanged on failure, including when a partial finish writes
an apparent zero into private scratch. A successful write proves transport
closure only; it does not prove a watchdog configuration took effect.

The existing disconnected checked SPI template remains unchanged and is retested.
A target adapter must prove controller idle, clearing/observing old completion,
excluding late completions and ordering MMIO accesses. No undocumented SPI/P33
bit behavior is inferred from simulated tests. No arbitrary callbacks are used.
All adapter operations would need RAM/immediate/SFR-only implementation before
any flash-off use; the header alone cannot guarantee placement.

## Watchdog evidence and decision

Verified source:
- `firmware/hal/fm1_sys.h:83`, `fm1__p33_xfer`: writes DAT, starts CON bit4,
  polls bit1, counts timeout then still returns DAT. `fm1__p33_op` and
  `fm1_p33_read` do not propagate validity. CS/control accesses are unchecked.
- `fm1_sys.h:136`, `fm1_wdt_arm`: zero CON, clear WDT_EXPT_EN in VLD_KEEP,
  write timeout/clear, enable. `fm1_wdt_feed`/`fm1_wdt_stop` similarly cannot
  establish success. The source labels0x0D approximately8 seconds; this is not
  an independently verified hardware timing bound.
- `firmware/src/main.c:361`, `fm1_cstart`: holds C1, initializes time/reset
  information, arms watchdog before copying RAM code/data; normal foreground
  feeds it. `firmware/loader/loader.c:86` also arms it and `ldr_poll` feeds it.
- `firmware/hal/fm1_flash.h:73`: fl_spi_wait errors are discarded by fl_tx/rx.
  Erase/program unconditionally call fl_exit after waiting, including uncertain
  timeout. None of those live functions is changed here.
- `firmware/app.ld:24–28`: normal text/rodata are XIP; RAMTEXT holds copied
  .ram_text and .c1_text. `firmware/loader/loader.ld` places its complete image
  in RAM, but that does not make application watchdog helpers RAM-safe.

**NO-GO for installing a fault executor.** Feasibility is unresolved, not proven
impossible. Parking may allow watchdog expiry; feeding/stopping may fail; reset
may fetch XIP while NOR is busy. No one option has enough evidence to guarantee
safe disposition. A checked transport receipt alone is not that guarantee.
No speculative feed, stop, reset, exception handler or parking loop is installed.

Precisely required evidence:
1. Manufacturer AC79/P33 SPI register definitions: busy/start/completion/clear
   semantics, stale completion handling, access ordering, RTC domain select,
   clock/reset behavior, and meaningful write/readback acknowledgements.
2. Watchdog clock/timeout bounds; clear/enable/disable/write protection;
   readback semantics and failure modes; reset domains and reset-vector/ROM
   boot behavior when external NOR remains busy. Does NOR reset with the SoC?
3. Exact fitted NOR part/revision datasheet: status validity after interrupted
   SPI, WIP/error behavior, program/erase worst cases, power/reset handling and
   applicable XIP/continuous-read restoration requirements. JEDEC ID alone is
   insufficient.
4. Target disassembly proving every executor helper/literal/compiler-generated
   dependency and all applicable interrupt/exception/reset paths safe without
   XIP. Verify C1 acknowledgement, cache state, timer availability and stack.
5. Later controlled physical evidence for those assumptions, with a reviewed
   recovery procedure. No hardware testing is authorized by this checkpoint.

RAM-only return safety requires: checked readiness before fl_exit; verified
controller/cache/IRQ restoration before normal return; sticky unresolved faults
remain contained without unsafe reset or hidden XIP fetch. All error branches,
constants, stack, indirect dependencies and asynchronous paths need review.
No implementation is justified until a supported terminal strategy is selected.

## Resources, evidence and next gate

Installed application/static state/POOL delta is0: all existing tracked inputs
are identical to parent and the new header has no production includer. Current
explicit maintenance allocation remains21/32 B. The proposed8 B containment
record plus this2 B record would total31 B if both later installed, leaving1 B;
this is arithmetic, not an approved integrated allocation. Session identity needs
a separate evidence-backed allocation decision, never weaker identity or hidden
stack persistence. Application ceiling556592 B remains unchanged: externally
reported .5a556164 B leaves428 B planning and25400 B physical margin.

No PI32V2 .7 build or savings claimed. Native fixture numbers include simulated
adapter/reentrancy machinery and cannot predict FM1 code, stack or timing.
Source-only attribution candidates remain repeated foreground guard wrappers,
quiet/release scans and retained probe/lease code. Unconnected .5/.6/.7 headers
cannot explain previously linked growth. Measure matching target symbols and
call sites before outlining; avoid summing aliases/overlapping inline ranges.
If428 B is inadequate, present measured recovery or an explicit budget proposal.
Do not silently consume physical margin or remove musical features.

Reproduce focused qualification:

```sh
python3 tools/u43b/qualify_2a7.py --out /tmp/CG-u43b2a7-fresh-results
```

The output path must not already exist. Strict ASan/UBSan applies to new and
retained transport/containment/capacity fixtures. The inherited .4 integration
runner keeps its existing warning flags; no new sanitizer exclusions are added.
It retains CPU2 lease/splits, fencing, storage, ownership, zero sample writes
and16 frozen musical oracle pairs. Exact-parent preservation is additionally
established by byte-checking every pre-existing tracked input; the default-off
native fixture sections are compared directly. This is not a target binary
identity claim. Any initial development run is superseded by final results.

`tools/u43b/analyze_2a7_codespaces.sh` verifies original archive checksums, refuses
unsafe archive members, extracts privately under fresh /tmp directories,
compares six artifacts and all generated headers without normalization, and
produces section/symbol/disassembly/IR indices. Script syntax can be checked
locally; actual private Codespaces archives are not present here. Differing IR
is reported for explicit review, never normalized. Missing members stop analysis.
Matched U3.2 attribution requires its exact source/engine/feature flags, compiler
and generator identities, generated headers, ELF/IR and resource reports.
No per-function savings or full feature dispatch is proved by string anchors.

Next decision: obtain the exact register/watchdog/reset evidence above and
review existing target artifacts. GO for independent host contracts; NO-GO for
live adapter/executor, operational sample lease, physical upload or release.

## Final host results

| Gate | Result |
|---|---|
| New checked P33/SFR, strict ASan/UBSan and deterministic replay |32987 checks PASS|
| Retained checked SPI |105032 checks PASS|
| Retained containment |128212 checks PASS|
| Actual native allocator/capacity |16146 checks PASS; zero NOR writes/erases|
| New host/browser contract model |8719 checks PASS|
| Retained browser contract/transfer/policy/conversion |20 /35 /305 /38 checks PASS|
| CPU2 software lease |14 fixed splits plus rotating split, repeated PASS|
| Producer/storage/joined/ownership |20557 /101 /60152 /51 checks PASS|
| Native sample refusal |124 checks PASS|
| Frozen PCM/state/RNG/admission/decoder oracle |16/16 matched|
| Parent inputs, default-off native text/rodata/data, BSS size |Unchanged|
| Register-access validator |PASS|

New native `-Os` simulated P33 leaf `.ram_text` is406 B; compiler frame64 B.
It contains calls to simulated adapter helpers, including a reentrancy fixture;
this is NOT a RAM-only target executor or a complete stack bound. Instrumented
leaf frame192 B; simulated select helper176 B under sanitizers. The full plain
fixture text2361 B, rodata767 B, data16 B, BSS64 B includes test scaffolding and
assertion strings, not production allocations. Plain leaf64 B plus callee
frames is not a measured high-water mark. No native timing number is promoted
to an FM1 performance result. Total poll work is bounded by3*budget per call;
fixture wall times are recorded only for reproduction, not deadline analysis.

No new regressions were observed in the focused gates. Existing graph implicit
declarations and the historical unrelated golden/effects issues remain outside
this checkpoint; the focused passes do not resolve them. No broad suites were
rerun. `.7` PI32V2 placement, cost, stack and physical behavior are unqualified.

Machine results and raw text: `docs/qualification/u43b2a7/`. New contract and
transport source hashes are included; all prior tracked files were checked
against the exact parent. No commit publication is authorized or performed.

Independent loader syntax was also checked successfully with implicit function
declarations as errors; the existing loader-specific producer-fence fix remains
unchanged. Reproduction (no assembly generation or target qualification):

```sh
cc -std=gnu11 -fno-builtin -fsyntax-only -Werror=implicit-function-declaration \
  -Wno-int-to-pointer-cast -Wno-pointer-to-int-cast \
  -Ifirmware/hal -Ifirmware/src -Ibuild/gen firmware/loader/loader.c
```
