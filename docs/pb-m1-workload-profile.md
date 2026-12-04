# PB-M1 — passive workload profiling

## Scope and identity

Exact parent: `4be47769fd22caf2b28d8a9fec47fe24d1710539` (T3).
Engine dependency: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Isolated branch: `test/coffee-grains-pb-m1`.

PB-O1 is excluded: `eng_grain.c` is byte-identical to the exact parent. No
ownership capacities, musical parameters, formats, protocol or DSP changes.
`FELUCCA_PB_M1` defaults to **0**, independently of T2/T3. Enabling it requires
explicit `FELUCCA_TARGET_T2=1`; it neither starts a timer nor enables T2 itself.
T3 is optional; without it the same bounded records remain debugger-accessible.

## Measurement boundaries

All durations are unsigned elapsed **TIMER4 ticks** (24 ticks/us), never exclusive
CPU execution. Each individual interval must be shorter than one counter cycle
(about 179 s); unsigned subtraction handles a single wrap. A wedged interval
lasting a complete counter cycle cannot be recovered from this counter alone.

| Record | Exact boundary | Writer / aggregation |
|---|---|---|
| C0/C1 G1–G4 | Around each `mix_part` call | C0 aggregates its lane; C1 stages its lane |
| EVENT | `events_block(n)` | C0 |
| DISPATCH | Attempted `C1_RUN`, including refusal | C0 |
| C1 JOB | C1 receipt initialization and `fn(arg)`; ends before T2 stack scans | C1 stages, C0 accepts after join |
| WAIT | Entire `C1_WAIT`, including its existing poll/hold/T2 snapshot and PB receipt acceptance | C0 |
| RECON | `VL_RECONCILE` through `VO_RECONCILE`, including existing T1/ownership hooks | C0 after join/fallback |
| FX | `perf_pre`, `fx_buses`, optional reverb-side mix and scope capture | C0 |
| MASTER | Existing performance-master or ordinary output/master loop | C0 |
| ACTUAL SHED | Immediately after either actual `shed_voice` selection calls `voice_kill` | C0 |

Track measurements deliberately include the complete per-track mixer workload:
modulation, voice/engine render, inserts, PAN, stereo contributions and sends.
They are not isolated grain-kernel timings. G1–G4 refer to track indices 0–3,
including non-GRAIN engines if selected. Jobs can contain several tracks.

Actual shedding counts overload-initiated fade starts (the existing
`shed_count` sites), **not** pending `shed_req`, budget steals, every generic
`voice_kill`, or completion of the fade. An empty/protected voice set does not
increment it. Existing shedding decisions are unchanged.

Track and job intervals overlap each other and C0 work. Dispatch, waiting and
reconciliation include instrumentation. Clearing sums, `perf_begin`, lane
addition, LFO bookkeeping and HOME-level publication are not all covered by
these stage records. **Do not sum records to reconstruct IRQ duration or CPU
utilization.** Existing T2 inclusive-handler and exclusive audio metrics remain
authoritative for their original meanings. Full-IRQ calibration remains invalid
and scheduling lateness unavailable; PB-M1 confers no deadline qualification.

### TIMER5 contamination

C0 stamps also sample the existing `t5_nested_ticks` accumulator. `nested` is its
saturating accumulated difference, a *partial TIMER5 C-body observation* only.
It omits wrappers and parts outside the existing accumulator's interval.
Timestamp/accumulator reads are not atomic together. A nested completion between
reads can yield `nested > elapsed`; `NEST SKEW` counts that case. No subtraction,
clamping of elapsed time or false exclusive-time claim follows. C1 does not read
this C0 accumulator; C1 elapsed time includes memory contention/stalls.

## Ownership, publication and failure policy

`pbm_profile` is C0-owned. `pbm_receipt` is C1-owned, explicitly 64-byte aligned
and 64 bytes long. It is zeroed with normal BSS before C1 launch. C0 never clears
or polls it while a job runs. C1 resets its mask/completion at job start, records
only the successfully executed tracks and publishes completion before the
**existing** DONE/csync sequence. No new fence, lock, interrupt or wait exists.

C0 consumes the receipt only in the existing successful matching-DONE path,
after the existing synchronization. Before aggregation it validates completion,
job generation (including wrap), nonempty four-track mask and exact mask match.
Invalid records change only diagnostic validity/rejection count, never partial
aggregates. Incomplete/failed jobs produce no accepted C1 timing samples.
C0 fallback is explicitly lane 0, even though it uses the same part-render body.
The staged data from a failed C1 attempt is ignored. C1 job duration excludes
T2's bounded stack scans; WAIT includes the existing join diagnostic work.

`c1_valid` describes the last attempted dispatched job's receipt, not acoustic
liveness or a promise that C1 ran in every block. Historical maxima remain
visible after failure. The separate LAST JOIN flag and T3 snapshot age must be
consulted; zero samples means N/A. No unsafe C1 live reads occur in the UI:
the existing request/ready T3 handoff copies **C0 aggregates only** at IRQ tail,
then foreground formats the stable view. At most one extra 256-byte payload copy
per request and one foreground copy, at the existing maximum 2 Hz.

Every metric stores max, saturated accumulated ticks, saturated sample count and
saturated partial-nesting ticks. `UINT32_MAX` is a visible saturation sentinel;
never compute an average from a saturated total/count. Max remains useful after
total saturation. Counters start at boot and are not reset by track/page changes.

## Readout

With PB-M1 + T3, the existing three diagnostic pages remain unchanged and two
6-second pages are appended. No controls or transports are added.

- **PB TRACK MAX ticks**: C0 G1–G4, C1 G1–G4, last-join status, actual sheds and
  nesting-read skew count.
- **PB STAGE MAX ticks**: EVENT, DISPATCH, C1 JOB, WAIT, RECON, FX, MASTER maxima,
  receipt rejections and explicit elapsed/not-summable/unqualified labels.

N/A means no snapshot or no samples; stale snapshot age remains visible. Totals,
counts and partial-nesting totals are in the same T3 packet for debugger capture;
more detailed foreground pages/export are a separate follow-up, not a new
telemetry channel. Refresh remains foreground-only, bounded at 2 Hz. No audio
formatting, logging, flash writes, allocation or scanning has been introduced.

## Host reproduction

Use a clean detached exact-parent tree with the pinned engine and the same
ignored generated headers as the candidate. Never regenerate unrelated goldens.

```sh
python3 tests/run_pbm1.py --parent-tree /absolute/clean/t3-parent --out /tmp/pbm-new
python3 tests/run_grainstorm_t1.py --baseline-tree /absolute/clean/f1 --out /tmp/pbm-t1-new
python3 tests/run_grainstorm_t2.py --parent-tree /absolute/clean/t1 --t1-results /tmp/pbm-t1-new --out /tmp/pbm-t2-new
python3 tests/run_grainstorm_t3.py --parent-tree /absolute/clean/t21 --t2-results /tmp/pbm-t2-new --out /tmp/pbm-t3-new
python3 tests/run_grain_mod_dest.py --out /tmp/pbm-matrix-new
```

The T1/T2/T3 scripts enforce their historical oracle SHAs. PB-M1 has not weakened
those comparisons. New helper/HAL tests use strict ASan/UBSan. Integrated legacy
DSP tests retain the repository's existing signed-overflow/shift exclusions;
there is no claim of strict numerical UB cleanliness for all legacy DSP.

Additional granular/storage/editor gates used the following unchanged tests:

```sh
mkdir -p /tmp/pbm-kernels
for n in grain_filter_transition_test grain_filter_response_test grain_short_envelope_test grain_stutter_gate_test mod_filter_smoothing_test grain_chaos_test cloud_width_test grc_persistence_test editor_stable_test; do
  cc -O1 -g -w -Wno-implicit-function-declaration -ffp-contract=off \
    -Ibuild/gen -Ifirmware/src -Itests -fsanitize=address,undefined \
    -fno-sanitize-recover=all "tests/$n.c" -lm -o "/tmp/pbm-kernels/$n"
  "/tmp/pbm-kernels/$n"
done
```

See `pb-m1-results.json` for fresh raw outputs, exact PCM/state hashes, compiler,
source/header fingerprints, resources, timings and inherited/environmental gaps.

## Target rebuild and remaining qualification

No JieLi compiler is available in this environment. No PB-M1 FM1 size, stack,
performance, deadline or hardware safety qualification is claimed. Supplied T3
reference is app 573324/581564 B (8240 B margin), RAM 51784/73728 B, pool
333096/368640 B; these are **not PB-M1 measurements**.

Use separate clean build trees for PB=0 and PB=1 with existing working SDK/compiler.
Run in each tree, assigning `FELUCCA_PB_M1` accordingly:

```sh
set -euo pipefail
export FELUCCA_SIZE=1 FELUCCA_SLICE=0 FELUCCA_ICONS=0 FELUCCA_CDC=0
export FELUCCA_UAC=0 FELUCCA_CPU2=1 FELUCCA_OTA=0 FELUCCA_FLASH=1
export FELUCCA_FACTORY_22K=1 FELUCCA_BOOT_ART=1 FELUCCA_HOME_ART=1
export FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 FELUCCA_PB_M1=1
python3 - <<'PY'
import importlib.util,os,hashlib,subprocess
s=importlib.util.spec_from_file_location('b','tools/build.py')
b=importlib.util.module_from_spec(s);s.loader.exec_module(b)
assert not b.mmio_check()
b.fm1pkg_make.SDK=b.Path(os.environ['AC79_SDK'])
for n,h in b.SDK_SHA256.items():
    assert hashlib.sha256(b.fm1pkg_make.sdk_file(n)).hexdigest()==h,n
flags={'FELUCCA_VOICE_LIFECYCLE':1,'FELUCCA_OWNERSHIP_SHADOW':1,
 'FELUCCA_STAGED_INPUT':1,'FELUCCA_OWNED_INPUT_TEST':1,
 'FELUCCA_OWNED_RELEASE_TEST':1,'FELUCCA_OWNERSHIP_LIFECYCLE_TEST':1,
 'FELUCCA_INPUT_OBSERVER':0,'FELUCCA_VOICE_OBSERVER':0,'FELUCCA_GRAINSTORM_T1':1}
assert b.T2=='1' and b.T3=='1'
assert subprocess.check_output(['git','-C','firmware/engines','rev-parse','HEAD'],text=True).strip()=='c46e0086f69bdc26df1cd144dca9e683cc4531dd'
print('SOURCE',subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip(),'PB-M1',b.PB_M1,flush=True)
b.CFLAGS += [f'-D{k}={v}' for k,v in flags.items()]
raise SystemExit(b.main())
PY
```

This is the existing controlled C OTA0 engineering profile, not production
activation. Do not install/flash automatically. For a profiler-only build without
the test lifecycle caller, omit that explicit Python `flags` injection and use
`./build_coffee_grains.sh` with T2/T3/PB environment gates. Do not conflate the two
profiles' size or runtime results.

Required target checks: final MMIO/RAM/C1 validators, `.c1_text` remains free of
new direct helper calls, link headroom, section/pool accounting, default-off
binary comparison with the same parent build inputs, both stack high-water
measurements and dense four-track profiling overhead under resonance/stereo,
CPU2 fault/fallback and TIMER5 activity. Profiling itself consumes time and can
cross existing overload thresholds on hardware; it never feeds measured values
into scheduling, but cannot promise physical overload decisions will be identical
when the available time budget is changed. No adaptive scheduling is implemented.

Original 24-file manifest is unavailable. Only actually accessible worktrees and
known fingerprints are verified; no claim is made for missing historical files.

## Qualified host results

Final source run: `/tmp/pbm-closeout` (fresh, no source changes during run).
Raw machine-readable evidence: `docs/pb-m1-results.json`.

- 67,946 strict measurement-helper checks; five actual HAL threaded executions
  including job wrap, timeout/hold, refusal and bad-job handling.
- 24 enabled/disabled real-mixer histories (automatic/rotating/fixed masks,
  refused dispatch and completed-but-failed join). PCM/RNG/grain/cost and
  scheduler signatures match.
- 120 **exact-parent** PCM/state pairs: four personalities, six scenarios,
  C0/25/50/100 plus live 0/100/0 transitions. Includes density extremes, minimum
  lengths, reverse, modulation/filter crossings and all four tracks.
- 48 additional enabled/disabled T1 caller/ownership comparisons: all four voice
  modes, normal, refused, failed and partial-job fallback histories.
- Actual IRQ shedding distinction passed (pending request alone does not count).
- 100,000 concurrent coherent **enlarged** T3 packets and 100,000 actual PB
  snapshot capture/take cycles; 25 display cases with max-value/font bounds;
  explicit WAIT/C1-JOB label/value mapping.
- Complete default-off native firmware TU assembly matches the exact parent.
  Matched native linked text/rodata/data bytes and BSS sizes match exactly.
- Fresh original T1/T2/T3 suites passed: T1 caller 18,412,832 checks, lifecycle
  738,596 checks, 112 CPU2 scenarios; T2 16,258,904 strict helper checks,
  ten actual HAL repetitions and 96 PCM/state pairs; T3 original snapshot,
  capture, IRQ, UI, CPU2, code-generation and ThreadSanitizer gates passed.
- Matrix: 1,735,962 strict checks, 573 editor/preset checks, browser30-ID parity,
  audible signed-depth checks and 29 dualcore scenes passed. With PB explicitly
  enabled, the strict matrix checks passed again and 84 destination/personality/
  signed-depth PCM comparisons matched their PB-disabled results exactly.
- Filter transition 3,553,312 checks; frequency response612; short envelope
  152,924,099; gate42,069,041; smoothing8738; CHAOS3,804,742; CLOUD width46,783,560;
  GRC persistence109,035; stable editor2909: all passed under their existing
  sanitizer configurations. No fixtures or expected results were regenerated.

### Native resources and overhead (not FM1)

GCC14.2, x86-64. The matched native UI/mixer probe measures PB **relative to T3**,
not relative to an uninstrumented firmware without T2/T3:

| Section | PB incremental bytes |
|---|---:|
| `.text` | +902 |
| `.rodata` | +192 |
| `.data.rel.ro` (host relocatable pointer tables) | +128 |
| `.data` | 0 |
| `.bss` | +640 |
| test-only TLS synthetic clock | +4 |

This probe does not retain the actual C1 HAL or active T3 mailbox producer. It
must not be treated as a full FM1 image estimate. A **separate** actual-HAL native
probe retains the C1 loop/run/wait paths: +205 text, +56 `.c1_text`, +384 BSS,
zero data/rodata. Do not sum separate probes: their helper/state retention overlaps.

Production explicit added state is 256-byte C0 aggregate +64-byte aligned C1
receipt +256-byte IRQ packet extension +256-byte foreground view extension =
**832 bytes**, plus target linker alignment/padding. No grain/track/engine-memory
reservation, audio buffer or pool allocation changes. Without T3 the explicit
addition is320 bytes. Fixed core-sized scalar structures do not rely on host
pointer padding; linker padding and final residency still require a target map.

`-O2 -fstack-usage` full-render benchmark: `mix_part`304→304 B;
`mix_block`192→208 B; new timed helpers48 B each and record helper8 B.
The separate HAL probe's C1-loop frame remains48 B. The `-Os` UI/mixer probe has
`mix_block`320→288 B, draw104→104 B and formatter8→8 B; these compiler/inlining
variations are not physical high-water measurements or complete call-chain bounds.

Median native **ns per output frame**, three runs, positive-C100, full mono/stereo
mix output and host `clock_gettime` timestamp overhead included:

| Tracks | CLOUD off/on | FROZEN off/on | STUTTER off/on | SHIMMER off/on |
|---|---|---|---|---|
| 1 | 121.367 / 145.932 | 117.685 / 145.413 | 122.190 / 146.786 | 115.664 / 126.445 |
| 4 | 348.981 / 351.572 | 336.759 / 342.637 | 356.071 / 352.098 | 311.998 / 308.217 |

These are one-core native renders of one/four tracks; actual threaded CPU2 paths
are qualified functionally, not benchmarked as FM1 timing. One-track cost rises
9.3–23.6%; small signed four-track differences (−1.2% to +1.8%) include benchmark
noise/compiler layout and are **not speedup evidence**. Host timestamp and calling
costs differ from TIMER4. Raw repetitions are retained.

Bounded work: normally four track intervals and four C0 stage intervals, with
optional dispatch/wait and one C1 job interval. A successful parallel block adds
22 TIMER4 reads across both cores, four track records, seven stage/job records
and at most four receipt-track validations/aggregations. Failed/partial jobs may
add a bounded four-track C0 replay; no new scheduler loop or sample/grain work.
At most64 words of extra snapshot payload per existing handoff, at2 Hz.
Instrumentation cost can affect real overload thresholds, so physical testing is
still necessary even though no scheduler decision reads profiler data.

### Inherited / environmental limitations

All24 historical golden PCM inputs mismatch **on the exact parent as well**.
The available sample-header SHA256 is
`d11d8b94409b3403a9d315063458e9cd83843a9c9c5f5776302043d7db228829`, while the
frozen fixture records
`8444552c1f812cbceff91fc9b94dac7fdccfced5674eab7275e964cd1da4eea8`.
The historical generated ADPCM header is also absent. Thus the original
historical-input golden qualification cannot be claimed. Parent/candidate used
identical available headers and all exact-parent comparisons passed; no new
regression was identified. The legacy short-probe's306 silent cases remain a
historical hash input; production envelope tests independently verify306→0.

One early T2 host repetition failed its unchanged synthetic startup timeout
while other compiler/test processes ran; the synthetic counter can expire while
the worker is OS-descheduled. A fresh complete T2 run passed ten consecutive HAL
repetitions, and PB-enabled HAL tests passed five. That environmental result is
retained in the raw evidence rather than hidden or “fixed” by relaxing timeouts.
Two intermediate PB harness runs were deliberately invalidated by source/input
fingerprint changes during refinement; another stopped at a generated strict-test
indentation warning. They are not qualification evidence. The final complete run
passed unchanged-source verification. The final WAIT/JOB display regression is
included in that run.

### Disposition

**GO** for the independently host-qualified, default-off PB-M1 checkpoint and
its dedicated branch publication. **NO-GO** for FM1 resource/deadline/hardware
qualification until an actual build and physical measurements. Target RAM/C1
no-call validation must include the enlarged snapshot copy and compiler inlining;
native evidence cannot establish those architectural properties on pi32v2.
No PB-O1/O2, adaptive scheduling or ALPHA activation is included.

Additional resource and enabled-matrix reproduction, after the above runners:

```sh
for PB in 0 1; do
  cc -Os -g -Wall -Wextra -Werror -Wno-unused-variable -Wno-unused-function \
    -fstack-usage -DFELUCCA_TARGET_T2=1 -DFELUCCA_PB_M1="$PB" \
    '-DPBM_TICKS()=ticks_mock()' -I/tmp/pbm-new/hal \
    tests/grainstorm_t2_resource_test.c -o "/tmp/pbm-new/hal-resource-$PB"
  size -A "/tmp/pbm-new/hal-resource-$PB"
done
cc -O1 -g -w -Wno-implicit-function-declaration -ffp-contract=off \
  -Ibuild/gen -Ifirmware/src -Itests -DFELUCCA_TARGET_T2=1 -DFELUCCA_PB_M1=1 \
  -include tests/pbm1_host_clock.h -fsanitize=address,undefined \
  -fno-sanitize-recover=all tests/grain_mod_dest_test.c -lm -o /tmp/pbm-new/matrix-strict
/tmp/pbm-new/matrix-strict
cc -O1 -g -w -Wno-implicit-function-declaration -ffp-contract=off \
  -Ibuild/gen -Ifirmware/src -Itests -DFELUCCA_TARGET_T2=1 -DFELUCCA_PB_M1=1 \
  -include tests/pbm1_host_clock.h -DGRANULAR_QUALITY_LEGACY_SHORT_PROBE=1 \
  -fsanitize=address,undefined -fno-sanitize=signed-integer-overflow,shift \
  -fno-sanitize-recover=all /tmp/pbm-matrix-new/audio.c -lm -o /tmp/pbm-new/matrix-audio
for K in 0 1 2 3; do
  for D in 23 24 25 26 27 28 29; do
    for AMOUNT in -16 0 16; do
      env MOD_DEST="$D" MOD_AMOUNT="$AMOUNT" GRAIN_SOURCE=13 \
        /tmp/pbm-new/matrix-audio "$K" 1 /tmp/pbm-new/one.pcm > /tmp/pbm-new/one.json
      cmp /tmp/pbm-new/one.pcm "/tmp/pbm-matrix-new/$K-$D-$AMOUNT.pcm"
    done
  done
done
```
