# PB-O1: lazy grain interval calculation

Exact parent: `4be47769fd22caf2b28d8a9fec47fe24d1710539`.
Branch: `test/coffee-grains-pb-o1`.
Isolated tree: `/workspace/work/coffee-grains-pb-o1`.
Engine dependency: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Only production change: move the existing interval block inside the existing
countdown-expiry condition in `firmware/src/eng_grain.c:grain_render`.

## Safety audit

The moved block reads DENS (`P_E3=113`), TYPE (`P_GTYPE=103`) and, only for
STUTTER/TYPE2, RATE (`P_GA=104`). It calculates local `iv` through pure integer
arithmetic, `eng_sample.c:pow2_q16` and generated `pitch_inc`/constant PITCH_OCT
lookup. There are no stores, RNG advances, decoder reads, callbacks, allocations,
lazy initialization or floating-point/errno effects in those calculations.
Valid descriptor ranges keep arguments/shifts/products in their existing domains.

Every use of `iv` in `grain_render` was already inside `v->s[1] <= 0`: countdown
reload/jitter and `gr_spawn`. The original `v->s[1] -= n` and expiry comparison are
unchanged. RNG is still drawn exactly once on expiry, including rejected spawns;
admission, normalization arguments and spawn ordering are unchanged. The STUTTER
rate expression and minimum64 clamp are moved verbatim. Source scanning, existing
grains, filters, gate envelopes and stereo processing are not moved.

Parameter sampling remains at the same **consumption block**. No interval is
cached between calls. `mod.c:mod_begin` composes effective per-track parameters
before `fx.c:mix_part` renders them; `mod_end` restores base values afterward.
`events_block` dispatches control/step events before rendering. Foreground UI edits
cannot run inside the audio ISR; TIMER5 fills MIDI/input rings rather than editing
these parameters. CPU2 renders its assigned tracks, and C0 joins it before returning
to the foreground. Thus the countdown store does not interleave a new parameter
publication, and the deferred reads see the same effective values when needed.
These are the existing ownership assumptions; this patch adds no synchronization.

## Changed files

- `firmware/src/eng_grain.c`: one14-line block relocation (7 deletions/7 insertions).
- `tests/grain_interval_lazy_state_test.c`: exact countdown boundaries, full
  pointer-normalized grain/cache/voice state and RNG signatures across four tracks.
- `tests/grain_interval_lazy_bench.c`: sustained positive-countdown benchmark.
- `tests/run_grain_interval_lazy.py`: exact-parent comparison and existing gates.
- This report and `docs/qualification/grain-interval-lazy-pb-o1-results.json`.

No existing test, golden, build script, UI, asset, parameter, limit, persistent
format, GRAINSTORM ownership/telemetry or other production file is changed.
Compiler `-O2` below is a compiler level, not a PB-O2 implementation.

## Qualification

All **exact-parent equivalence** checks pass with identical generated inputs:

- **56** extra differential captures: all four personalities; DENS0/127; STUTTER
  RATE0/1/64/126/127; forward/reverse; four-track permutations; live base-parameter
  changes; density destination15 and pitch16, personality23, cutoff2 and resonance26
  modulation. Includes signed route amounts, PAN, V-SPRD, C0/25/50/100 and
  WIN0/32/64/96/127 changes at normal control boundaries.
- **24/24** standard captures match the exact parent byte-for-byte, with identical
  PCM hashes, RNG advancement, admission counts, reverse-cache/load and state records.
- **17280** countdown-boundary cases x3 render calls: n1/2/7/16/31/32; counters
  -1,0,n-1,n,n+1,1000000; six densities and five personality-control values on all
  four tracks/types. Full grain/index/reverse cache/voice state hashes agree:
  `4ac244277869115d`. Zone pointers are cleared only in test copies before hashing;
  all state is explicitly initialized. Both parent and candidate also pass this
  fixture under strict ASan/UBSan with **no exclusions**.
- Strict filter transition3553312 checks; frequency response612;
  short envelope152924099 checks/1851392 cases, known306 silence cases remain fixed;
  STUTTER gate42069041 checks/all16384 rate/gate settings; filter slew8738;
  CHAOS3804742; experimental integrated stereo2476742 strict checks.
- Matrix1735962 strict checks; editor/preset573; browser30-entry parity;
  all seven appended destinations/four types/both depth signs audible and
  deterministic; dual-core **0 of29 scenes differ**.
- Fresh ownership lifecycle738596 checks, T1 caller18412832,112 CPU2 scenarios
  each repeated twice, wet-tail/refusal/legacy signatures.
- T2:16258904 strict measurement checks,10 HAL thread runs, actual IRQ test and
  96 exact historical PCM/state pairs. T3:100000 concurrent snapshots, TSAN PASS,
  100000 actual capture cycles, actual IRQ hook,15 UI captures and16 active CPU2
  signatures unchanged.
- Additional actual register-access checks remain passing through the existing T2/
  T3 runners. No new sanitizer or semantic regression is found. Full-render tests
  retain their existing legacy signed-overflow/shift exclusions; numerical/kernel
  tests and the supplementary boundary test use full sanitizers.

### Historical frozen-input failure (inherited)

**All24 old historical golden records do not match this environment's exact
parent either.** They are not reported as passing golden comparisons. Candidate
and parent agree on every record. The original fixture pins `felucca_samples.h`
SHA256 `8444552c1f812cbceff91fc9b94dac7fdccfced5674eab7275e964cd1da4eea8`;
both exact parent and candidate use
`d11d8b94409b3403a9d315063458e9cd83843a9c9c5f5776302043d7db228829`.
The historical input identity therefore is not reproduced. The report retains
both historical and exact-parent values for every failing record. No golden or
sample header is regenerated to hide it; no claim that this patch repairs it.
Unrelated inherited full-suite failures are not repaired or counted as successes.

### Infrastructure executable-identity checks

The older T1/T2/T3 orchestration assumed **no DSP code change**, and asserted exact
executable/assembly identity against F1/T1/T2.1. PB-O1 intentionally changes that
code, so those particular comparisons are no longer applicable. In disposable
orchestration copies only, they are replaced with data/BSS size equality and
explicit code-difference reporting. The actual C tests and every PCM/state/RNG/
receipt/sanitizer assertion remain unmodified. Original/adapted runner hashes and
exact diffs are committed in the results. Repository runners remain unchanged.
This exception is not applied to audio/state equivalence. Saved completed gate
results are reused only after checking their source identities; the final focused
comparisons use the final candidate source. No protected oracle tree is edited.

## Native benefit and limitations

GCC does **not** already sink the redundant calculation in the inspected native
builds. In the parent `-O2` disassembly, the density `pow2_q16` call and multiply by
44100 precede the countdown decrement/comparison. In the candidate, a positive
countdown jumps over them and the STUTTER interval adjustment. The expensive call
is therefore removed from each non-expiry visit; no new countdown branch is added.
The exact scope is reduced native work on this path, not a universal speed claim.
The target compiler may generate different code and requires separate inspection.

Pinned-CPU, alternating old/new runs, process CPU time, raw samples retained:

- Sustained non-expiry probe, GCC `-O2`,11 repeats: seven of eight personality/
  track-count median comparisons improve about1.0–3.5%; single-track STUTTER is
  about1.3% slower. This is a **synthetic sustained gap** using a large positive
  countdown, normal head scanning and changing density/rate, not a full song or
  a naturally sustained billion-frame grain interval.
- GCC `-Os`, four-track gap medians: CLOUD+0.66%, FREEZE-12.47%, STUTTER+2.06%,
  SHIMMER+1.69%. The FREEZE run is strongly nonstationary (both binaries vary from
  ~160 to276ns); do not conceal the slower median or infer uniform improvement.
- Full-render C50, one/four tracks, seven alternating repeats: changes are small/
  mixed (-4.2% to+0.8% median). **No reliable whole-render speedup is demonstrated.**

The demonstrated benefit is avoiding an actual call/arithmetic block on a common
non-expiry path, with modest native gap-path timing gains in most cases. Alignment,
branch layout and host variability can outweigh that saving in a particular build.
Do not promote this to a target performance conclusion.

| Native probe | Parent | Candidate | Delta |
|---|---:|---:|---:|
| `-O2` grain_render bytes | 5679 | 5647 | -32 |
| `-O2` whole full-render probe .text | 124924 | 124924 | 0 |
| `-Os` grain_render bytes | 3508 | 3512 | +4 |
| `-Os` gap probe .text | 82840 | 82844 | +4 |
| Probe .data | 428 | 428 | 0 |
| Probe .data.rel.ro size | 15416 | 15416 | 0 |
| Probe .bss | 306472 | 306472 | 0 |
| Native -Os grain_render frame | 296 | 296 | 0 |

Read-only section sizes also remain unchanged within each matched probe. Different
code addresses can change relocation bytes; these are not serialized format edits.
No state or buffers are added: host grain64B, part8160B, track1840B unchanged.
Individual frame reports are not stack high-water/call-chain measurements. The
full linked probes include host fixture code and full-rate generated samples;
they are not FM1 flash/RAM measurements. No supported JieLi toolchain is available
here. No target size, timing improvement, deadline or hardware-fit claim is made.

## Reproduction

Use the exact clean parent and engine pin, matching generated host headers, and
clean F1/T1/T2.1 oracle trees retained by the existing GRAINSTORM gates:

```bash
python3 tests/run_grain_interval_lazy.py \
  --parent-tree /workspace/work/grainstorm-controlled-t3 --out /tmp/pbo1-fresh
# Optional reuse only of already completed gates; hashes are verified:
python3 tests/run_grain_interval_lazy.py \
  --parent-tree /workspace/work/grainstorm-controlled-t3 \
  --reuse-gates /tmp/pbo1-fresh --out /tmp/pbo1-repeat
```

The committed orchestration records its exact resource-check adaptations, then
runs unchanged semantic gates. It reports inherited historical input mismatches
separately instead of rewriting their expected data. Source/header hashes and
benchmark raw measurements are in the machine-readable report.

Strict boundary and experimental stereo supplements:

```bash
cc -O1 -g -w -Wno-implicit-function-declaration -ffp-contract=off \
  -Ibuild/gen -Ifirmware/src -Itests -fsanitize=address,undefined \
  -fno-sanitize-recover=all tests/grain_interval_lazy_state_test.c -lm -o /tmp/pbo1-boundary
/tmp/pbo1-boundary
cc -O1 -g -w -Wno-implicit-function-declaration -ffp-contract=off \
  -Ibuild/gen -Ifirmware/src -Itests -fsanitize=address,undefined \
  -fno-sanitize-recover=all tests/grain_stereo_integrated_test.c -lm -o /tmp/pbo1-lr
/tmp/pbo1-lr
```

Build matching benchmarks (repeat for `-Os`; `-O2` is just the compiler flag):

```bash
PB_PARENT=/workspace/work/grainstorm-controlled-t3
cc -O2 -g -w -Wno-implicit-function-declaration -ffp-contract=off \
  -Ibuild/gen -Ifirmware/src -Itests \
  "-DINTERVAL_UI_SOURCE=\"$PB_PARENT/tests/ui_test.c\"" \
  tests/grain_interval_lazy_bench.c -lm -o /tmp/pbo1-old
cc -O2 -g -w -Wno-implicit-function-declaration -ffp-contract=off \
  -Ibuild/gen -Ifirmware/src -Itests tests/grain_interval_lazy_bench.c -lm -o /tmp/pbo1-new
python3 - <<'PY'
import os,subprocess,statistics
cpu=min(os.sched_getaffinity(0));os.sched_setaffinity(0,{cpu})
for kind in range(4):
 for tracks in [1,4]:
  times=[[],[]];hashes=[set(),set()]
  for trial in range(11):
   for i in [trial%2,1-trial%2]:
    binary=['/tmp/pbo1-old','/tmp/pbo1-new'][i]
    q=subprocess.check_output([binary,str(kind),str(tracks),'500000'],text=True).split()
    times[i].append(float(q[0]));hashes[i].add(q[1])
  assert hashes[0]==hashes[1]
  print(kind,tracks,list(map(statistics.median,times)),times)
PY
size -A /tmp/pbo1-old /tmp/pbo1-new
nm -S /tmp/pbo1-old /tmp/pbo1-new | rg 'grain_render'
objdump -d --disassemble=grain_render /tmp/pbo1-old
objdump -d --disassemble=grain_render /tmp/pbo1-new
```

The full-render measurements use the existing `tests/grain_sparkle_bench.c` with
C50, tracks1/4 and type0..3, same flags and alternating/pinned methodology; the
parent build uses `SPARKLE_UI_SOURCE` to select the exact parent UI/DSP sources.

## Preservation and decision

Only the intended production relocation is present. Original test/golden/build/UI/
asset files remain unchanged. The original24-file manifest remains unavailable;
no fingerprint claim is made for it. Available H13 HEAD/index/status/diff checks
and clean parent/oracle worktrees are preserved. No PB-O2, ALPHA, target activation,
merge, release, flashing, toolchain installation or unrelated optimization.

GO: equivalent lazy calculation and a dedicated test checkpoint for subsequent
target profiling. NO-GO: claims of whole-render or FM1 timing/flash improvement;
repairing historical fixtures or extending optimization scope in this task.
