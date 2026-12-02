# GRAINSTORM controlled target T2

Parent: `2eec7afb93b3dadfd29655de381fd71aede99b78` (qualified T1).
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Branch: `test/grainstorm-controlled-t2`. No production ownership activation.

## Gate and changed surfaces

`FELUCCA_TARGET_T2` defaults to **0**. Set its environment value to **1** through
`tools/build.py`; it forwards the same definition to the C translation unit and
CRT startup assembly. Do not define it only in CFLAGS: startup marking must match.
Invalid environment values abort. No interrupt-wrapper assembly is changed.

- `firmware/hal/fm1_t2.h`: saturating counters, deadline classification, bounded
  watermark scan and explicitly owned measurement records.
- `firmware/crt0.S`: gated startup marking, before the first live application C
  frames; calls the register-only CPU2 hold before marking.
- `firmware/src/main.c`: `fm1_t2_boot_hold` and fixed-budget foreground CPU0 scans.
- `firmware/hal/fm1_cpu1.h`: held-core supervisor marking; C1-owned post-work scans
  and receipt; C0 snapshots after the existing matching DONE/csync barrier;
  accepted jobs, observed completions, wait, refusal and fallback counters.
- `firmware/src/audio.c`: inclusive timestamps and telemetry after the existing
  exclusive metrics. No change to scheduling, shedding policy or DSP.
- `firmware/src/felucca.c`: private measurement header include.
- `tools/build.py`: one explicit flag shared by startup and C compilation.
- Four focused C tests, `tests/run_grainstorm_t2.py`, this report and its JSON results.

No parameter, format, engine-memory reservation, UI, modulation, cached ENV,
voice capacity, ownership identity/revision or release policy changes. T1 remains
separately gated. No hardware installation, target execution or T3 is authorized.

## Stack ownership and startup safety

Actual definitions are in `firmware/app.ld` and `firmware/hal/fm1_cpu1.S`:

| Stack | Half-open range / layout | Instrumented bytes |
|---|---|---:|
| CPU0 user | `_ustack_lo=0x01C74100` to `_ustack_top=0x01C7A000` | 24320 |
| CPU0 supervisor | `_sstack_lo=0x01C7A100` to `_sstack_top=0x01C7C000` | 7936 |
| CPU2 user | `_c1_ustack+256` to `_c1_ustack+4096` | 3840 |
| CPU2 supervisor | `_c1_ustack+4096` to `_c1_sstack_top` | 256 |

CPU0's two 256-byte guard bands remain untouched. After CLI and installing the
new stack pointers, the CRT calls the existing register-only halt implementation
through `fm1_t2_boot_hold`. This helper uses no initialized data/BSS; it returns
before marking starts. There are then **no live C frames** on either application
stack. Register-only loops mark the linker ranges, with no calls or pushes, then
call `fm1_cstart`. The existing C startup halt and guard configuration remain.
Previous boot-stack history and the preliminary halt's abandoned frames are not
part of this post-mark high-water interval. This ordering needs target disassembly
review before installation; the target assembler is unavailable here.

CPU2 keeps its existing held-core user watermark facility. The additional
supervisor marking and record reset run only while core hold is established,
before launch. The actual supervisor top must equal user base+4352; otherwise
start refuses. The existing lowest 256 user bytes remain the guard allowance;
T2 reports usable user high-water separately from those bytes. The T2 marker is
`0x54324D4B` on both cores. Default-off keeps the original C1 marker unchanged.

CPU0 scans in the foreground: at most 32 words per stack per main-loop iteration.
CPU2 scans on **its own core**, after work and before DONE: at most 32 words per
stack per job. There is no C0 scan of a running C1 stack and no stack scan in the
audio IRQ on C0. CPU2's bounded scans are included in the observed wait and audio
inclusive interval. Worst sweep lag: 190/62 foreground iterations for C0 user/
supervisor; 30/2 completed jobs for C1 user/supervisor. No jobs means no new C1
sweep; an incomplete or stale result must not be presented as a fresh measurement.

`complete` marks an observed sweep, `used` is a monotonic observed high-water,
and `invalid` latches on malformed scan bounds/cursor/budget or exhaustion of the
lowest instrumented word. CPU0 checks the exact linked addresses before scanning;
C1 also checks its lowest original guard-marker word. Hardware guards remain in
force. Caller-provided ranges must be aligned readable stack memory; the helper
cannot validate arbitrary pointers. Watermarks can miss marker-valued data and
untouched holes: these are empirical observations, not proof of sufficient stack.
They include instrumentation frames and require target stress coverage and guard/
fault review. No physical high-water is reported by this checkpoint.

## Timing contract and classification

`fm1_alnk0_irq` records TIMER4 as its first C statement, before `in_audio` and the
pending read. The second sample is after the existing render, exclusive meter,
late-half observation, `in_audio=0`, deadline store and shed observation, immediately
before `t2_irq` updates the new statistics. Nested TIMER5 execution between these
samples is automatically **included**, never subtracted. The old `shed_check`,
`audio_max_us`, `felucca_dbg.last_us/max_us` and load IIR are unchanged.

The interval excludes assembly entry/return, compiler prologue/epilogue outside
the samples, the final statistics update, timestamp uncertainty and preemption
outside the sampled interval. It is not complete entry-to-return execution time.

```
FULL_IRQ_BOUND = INCLUSIVE_C_TIME + VERIFIED_OMITTED_OVERHEAD_BOUND
```

`fm1_t2.calibration_valid` starts **0** and this firmware never sets it to 1.
`bound_max` has no qualified meaning while that flag is 0. No arbitrary margin
or observed maximum is supplied. Full-IRQ qualification is **UNAVAILABLE** now.
A future defensible calibration needs target-specific instruction/latency bounds
for wrappers, prologue/epilogue, timestamps and reporting; memory/cache/bus stalls;
all higher-priority interrupts; TIMER5 arrival/carry-in bounds and worst-case
execution during both omitted windows; and clock/configuration validity. An
observed maximum or a percentile cannot establish those worst-case bounds.
Nested arrivals may extend an omitted window and need a bounded response-time
argument. Do not set the flag merely because the measured workload looks fast.
Changing calibration requires a halted/quiescent target and a new measurement
session; counters from different calibrations must not be mixed.

Deadline: `HALF_FRAMES * DAC_TICKS = 128 * 544 = 69632` TIMER4 ticks,
2901.333 microseconds at 24 MHz. `DAC_TICKS` is the established actual I2S divider
(approximately 44117.647 Hz), rather than nominal DSP `FS=44100`. If clocks or
buffer geometry change, this assumption must be reverified against the HAL.

| Result | Rule |
|---|---|
| FAIL | measured interval >= applicable positive deadline, even with invalid calibration |
| PASS | valid calibration and saturating sum < deadline |
| INCONCLUSIVE | valid calibration, measured interval < deadline, sum >= deadline |
| UNQUALIFIED | missing/invalid calibration or invalid deadline, unless measured overrun already proves FAIL |

`measured_overruns` remains visible without calibration. Counter additions and
bound sums saturate at UINT32_MAX. Raw time deltas use unsigned subtraction, valid
across one wrap provided the interval is shorter than 2^32 ticks (~178.957 s).
They cannot detect a completely missed timer wrap, a stopped timer or a clock
change. These are explicit measurement preconditions, not inferred successes.

The handler can also receive auxiliary-only interrupts; sample counts include
those executions. Do not interpret each sample as a rendered audio half or a PASS
sample as workload qualification. Correlate with existing `audio_halves` and
`felucca_dbg.halves`, and test the worst workload. `nested_max` is the existing
TIMER5 C-body accumulation over its existing narrower `in_audio` window, not a
complete accounting of nested wrapper time. Inclusive time is authoritative for
all preemption inside its interval.

**Scheduling lateness is unavailable** (`lateness_available=0`). The existing
DMA half-change counter (`felucca_dbg.late`) detects an observed half change during
render; it is not an absolute IRQ-arrival timestamp and can alias longer delays.
Execution duration and scheduling lateness must not be conflated.

## CPU2 publication and bounded state

C1 owns `fm1_t2_c1` (64-byte aligned, exactly 64 bytes). Work timestamps, incremental
scans and job identity are stored before the existing csync/DONE/csync publication.
C0 reads the snapshot only after successful matching DONE and csync, before any
next job is published. C1 is idle then. The local C0 snapshot is volatile so the
complete diagnostic record remains observable. C0 resets the live record only
under core hold. Runtime data never travels through a lossy ownership channel.

C0 owns `fm1_t2` and `fm1_t2_c1_last`; foreground C0 owns its two scanner states.
`receipt_valid` clears on a new accepted job and sets only after matching receipt
identity. Timeout/bad-job paths hold C1 first, increment fallback counters and keep
the previous snapshot stale; no speculative live-stack read is made. Receipt
errors invalidate measurement without altering allocator or fallback decisions.

`jobs` counts accepted publications; `completions` counts matching DONE observations
at the existing one-wait-per-job join; `refused` counts failed run attempts while
C1 is off. These are actual submission/join observations, not inferred from split
selection. Successful fallback is still carried out by the existing mixer after
WAIT fails. `waits`, saturating `polls`, `wait_max`, `bad_job`, `timeout` and
`fallback` retain failures. C1 body time includes its two bounded scans, but excludes
validation/dispatch and final publication. `job_overruns` compares this interval
with the control-block budget encoded in the submitted part-render argument
(`n * 544`), not the full audio-half deadline. `shed_observations` counts pending
shed requests observed at ISR end; existing `shed_count` records actual voice sheds.
No shedding or overload policy is changed. Poll-counter traffic adds overhead and
must be included in target stress measurements.

All state is static, reset at boot. Explicit new state: 112-byte statistics,
2x16-byte CPU0 scans, 64-byte C1 receipt, 64-byte snapshot = **272 bytes**, plus
linker alignment. No new stack buffers, pool arrays, heap, per-voice fields,
RT formatting/logging or flash writes. Scan loops are bounded at 32 words each;
startup marking is finite and before audio. The wait loop retains its existing
4-ms timeout. No new waiting dependency is introduced.

## Fresh host qualification

See `docs/qualification/grainstorm-t2-results.json` for commands' input hashes,
all PCM/signature pairs, section hashes, compiler identity and nested T1 evidence.

- Strict ASan/UBSan helpers: **9,223,623 checks**. Wrap, saturated arithmetic,
  invalid calibration/deadlines, all deadline classifications, retained measured
  overruns, nested time, every modeled stack depth/size through 1088 words,
  fixed scan budgets, canaries and invalid cursors/bounds.
- Actual C1 HAL under a register/timer/halt overlay, **10 deterministic strict
  ASan/UBSan runs**: threaded real job loop, DONE publication, job wrap, both
  watermarks, refused submission, timeout/hold, stale snapshot and bad-job fallback.
  Shared mailbox words use C11 atomics in the host overlay; target retains its
  established volatile/csync protocol. This validates ordering, not AC79 cache
  hardware or register addresses.
- Actual `audio.c` IRQ with deterministic mixer/MMIO stubs under strict ASan/UBSan:
  old/new/off/on outputs identical, nested timing and timer wrap, unchanged
  exclusive meter, measured overrun visibility and existing overload shedding.
- **96/96** exact parent-vs-candidate PCM/state records at C0/25/50/100, all four
  personalities and six scenarios each. Source/RNG/admission/decoder signatures
  match. These comparisons use existing legacy sanitizer exclusions for signed
  overflow/shift in inherited DSP; new measurement tests have no exclusions.
- Fresh T1: **18,412,832 checks**, strict non-render helper 5 checks, existing
  lifecycle **738,596 checks**, wet-tail/refusal identities, **112 CPU2 scenarios
  each repeated twice**, including all four modes, seven splits and four failure
  models. Legacy off/infrastructure PCM/state hash `2e81f32364e1c6c2` unchanged.
- Default-off CRT preprocessor output identical; IRQ wrappers unchanged. Complete
  firmware native-compiler assembly identical after removing only source-line
  comments. Matched native executable .text/.c1_text/.rodata/.data bytes identical,
  BSS size identical. These do not replace a pi32v2 target comparison.

No new host failure. Existing render sanitizer exclusions are explicitly retained;
this slice did not run or repair unrelated full-suite/UI/editor historical failures.
The supported JieLi toolchain is unavailable locally. No new target image, warning
count, physical stack high-water, deadline or actual FM1 resource fit is claimed.

## Resource evidence

Matched native HAL/helper probe (including enabled benchmark driver):

| Section | Off/T1 | T2 on | Delta |
|---|---:|---:|---:|
| .text | 720 | 1936 | +1216 |
| .c1_text | 245 | 614 | +369 |
| .rodata | 25 | 80 | +55 |
| .data | 16 | 16 | 0 |
| .bss | 4928 | 5248 | +320 |

The +320 linked BSS includes padding; explicit state is 272. This probe does not
include the entire application startup/mixer and is not an FM1 size prediction.
A million native IRQ-helper plus two 32-word scans averaged 102.984 ns/iteration
in the saved run; this is neither full IRQ time nor target cycles. There is one
extra timer read at each audio measurement boundary, fixed reporting work, two
bounded C1 scans per job, a matched snapshot copy, and a saturating increment per
wait poll. No extra sample/decoder/RNG work. The foreground scans add 64 reads per
main-loop iteration, not per sample.

Native compiler static frame evidence: C1 job loop 32→48 bytes; actual C IRQ body
192→192; `fm1_cstart` (including inlined main) 272→272; new preliminary halt helper
8 bytes. Those are x86 compiler frames, not target ABI or whole-call-chain/high-
water measurements. Reproduce with `cc -Os -S -fstack-usage` plus the same include
and feature flags; do not assemble or execute the emitted target-inline-asm text
with the host toolchain. Inspect target ELF/disassembly/.c1_text call restrictions
and actual target guards before hardware testing.

T1 measurements supplied by the user: application567712, static51000/73728,
pool333096/368640, nominal app headroom13852, loader6934, package610090; five
existing warnings. They are the parent reference, not measured T2 usage.

## Host reproduction

Use clean T1 and F1 detached worktrees with the same generated host headers and
engine pin. Outputs must be outside source. `run_grainstorm_t1.py` still requires
its F1 oracle; no goldens are regenerated.

```bash
python3 tests/run_grainstorm_t1.py \
  --baseline-tree /workspace/work/grainstorm-t1-base --out /tmp/t2-t1-fresh
python3 tests/run_grainstorm_t2.py \
  --parent-tree /workspace/work/grainstorm-controlled-t1 \
  --t1-results /tmp/t2-t1-fresh --out /tmp/t2-fresh
```

The T2 runner verifies T1 evidence input/header hashes, runs strict helpers and
HAL/IRQ tests, compares 96 records, checks default-off binary/assembly identity,
and records source fingerprints. The HAL overlay changes only MMIO, clock, halt,
csync and host mailbox atomics; substitutions are committed in the runner.

## Exact FM1 C OTA0 rebuild (build only)

In the existing toolchain-enabled Codespace, fetch the published branch and use a
new detached worktree. Record the fetched SHA and verify it against the published
checkpoint; never build a dirty or floating revision.

```bash
cd /workspaces/coffee-grains-preview
 git fetch origin test/grainstorm-controlled-t2
T2_SHA=$(git rev-parse FETCH_HEAD)
git worktree add --detach /workspaces/grainstorm-t2-c-ota0 "$T2_SHA"
cd /workspaces/grainstorm-t2-c-ota0
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
test -z "$(git status --porcelain)"
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
for v in ${!FELUCCA_@}; do unset "$v"; done
export FELUCCA_SIZE=1 FELUCCA_SLICE=0 FELUCCA_ICONS=0 FELUCCA_CDC=0
export FELUCCA_UAC=0 FELUCCA_CPU2=1 FELUCCA_OTA=0 FELUCCA_FLASH=1
export FELUCCA_FACTORY_22K=1 FELUCCA_BOOT_ART=1 FELUCCA_HOME_ART=1
export FELUCCA_TARGET_T2=1
set -o pipefail
python3 - <<'PY' 2>&1 | tee target-t2-c-ota0.log
import importlib.util,os,hashlib,subprocess
s=importlib.util.spec_from_file_location('b','tools/build.py')
b=importlib.util.module_from_spec(s);s.loader.exec_module(b)
b.fm1pkg_make.SDK=b.Path(os.environ['AC79_SDK'])
for n,h in b.SDK_SHA256.items():
    assert hashlib.sha256(b.fm1pkg_make.sdk_file(n)).hexdigest()==h,n
flags={'FELUCCA_VOICE_LIFECYCLE':1,'FELUCCA_OWNERSHIP_SHADOW':1,
 'FELUCCA_STAGED_INPUT':1,'FELUCCA_OWNED_INPUT_TEST':1,
 'FELUCCA_OWNED_RELEASE_TEST':1,'FELUCCA_OWNERSHIP_LIFECYCLE_TEST':1,
 'FELUCCA_INPUT_OBSERVER':0,'FELUCCA_VOICE_OBSERVER':0,'FELUCCA_GRAINSTORM_T1':1}
assert b.T2=='1'
print('SOURCE',subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip(),flush=True)
print(flags,flush=True);b.CFLAGS += [f'-D{k}={v}' for k,v in flags.items()]
raise SystemExit(b.main())
PY
# Run only after successful build; retain complete logs and ELF.
sha256sum build/felucca.bin build/felucca.fwsc build/felucca.elf
"$JIELI_TOOLCHAIN/common/bin/size" -A build/felucca.elf
"$JIELI_TOOLCHAIN/common/bin/nm" -n -S build/felucca.elf > target-t2-symbols.txt
"$JIELI_TOOLCHAIN/common/bin/objdump" -d build/felucca.elf > target-t2-disassembly.txt
```

Review actual startup mark loops and halt ordering, stack addresses, C1 receipt
alignment, .c1_text checks, linked regions/headroom, package integrity and all
warnings. Do not remove features, change partitions or silently switch toolchains.
Build an independent `FELUCCA_TARGET_T2=0` control with otherwise identical C/T1
flags to establish target off-equivalence; do not reuse an enabled build directory.

## Measurement access, future hardware gates and recovery prerequisites

There is no HOME screen, console output, telemetry protocol, flash report or new
RT logging. The accessible records are ELF symbols `fm1_t2`, `fm1_t2_c0_user`,
`fm1_t2_c0_super`, `fm1_t2_c1_last` and existing `t1`, `felucca_dbg`, `shed_count`,
`fm1_c1_gave_up`. Use a qualified debugger/probe to halt **both** cores and read
bounded records using exact ELF addresses/types. Snapshot C0's last joined C1
receipt, not a running C1's in-progress record. On CPU2-off builds, no C1 result
exists. HALT stops timing: exclude halt/resume intervals or reboot for a new run.
No debugger/probe or readback path is proven available on the physical user's FM1;
that is a prerequisite, not authorization to add a logging path. OTA0/CDC0 does
not promise editor/serial telemetry. If bounded snapshots cannot be collected,
physical measurement qualification remains blocked.

Before a separately approved installation: verify successful target link/package,
backup all compatible projects/presets off-device, preserve a known-working
rollback package and SHA256, stable power, correct FM1 identity, and a proven
FM-1-transporter recovery path (`BUILDING.md`, Installing/Recovery). OTA0 excludes
normal updater/editor services; do not assume normal in-app rollback. Firmware
rollback is not saved-data downgrade protection; older firmware may destroy newer
formats. No install or recovery command is run by this task.

A future approved session must cover CPU2 actually enabled and disabled; T1
OFF→OWNED→DRAIN→OFF, unrelated live/SEQ/STORM owners, final-owner release and ROOM
tails; maximum four-track grain/reverse-cache/resonance/SPREAD/V-SPRD load; note,
MIDI, UI and TIMER5 traffic; observed fallback/timeouts/shedding; enough foreground
iterations/jobs for complete stack sweeps; saturation/invalid flags and guards.
Capture early/late snapshots, counters, workload and clock settings. No fault
injection, debugger halt or installation is automatic. Full IRQ PASS remains
unavailable until the omitted-overhead proof exists. Scheduling lateness remains
unavailable. No host duration is a real-time qualification.

## Preservation and decision

The original 24-file manifest is unavailable: **no claim of verifying it**. Work
is isolated from the original/H13 development trees. `/workspace/Felucca` HEAD,
clean status, index SHA256 and complete diff SHA256 match the saved T1 fingerprint;
T1 and F1 oracle source worktrees remain clean. Only the files listed above are
eligible for this commit. No MOD119, GRAINSTORM creative, suspended LFO2, persistence
or production playback files are transplanted.

GO: default-off instrumentation checkpoint and target compilation preparation.
NO-GO: physical stack/deadline qualification, full-IRQ PASS, scheduling-lateness
claims, hardware installation, production ownership activation, T3 or ALPHA.
