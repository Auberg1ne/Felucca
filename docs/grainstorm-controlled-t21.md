# GRAINSTORM T2.1: HAL stack-range conversion correction

Exact parent: `0f41e0dedd21b1a756e83990f1469960008c3825`.
Isolated branch/worktree: `test/grainstorm-controlled-t2-fix`,
`/workspace/work/grainstorm-controlled-t2-fix`.
Engine remains `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.

## Correction

The T2 target linked, then the actual `tools/build.py:mmio_check()` correctly
rejected two `const volatile uint32_t *` conversions in `src/main.c:226–227`.
The host T2 runner had omitted that architectural validator. This correction
addresses both the low-level access placement and the qualification gap.

Only two production files change:

- `firmware/hal/fm1_t2.h`: adds `fm1_t2_scan_stack`, an always-inline wrapper
  accepting a byte-addressable stack base, converting to the same volatile word
  pointer inside HAL, then calling the unchanged `t2_scan`.
- `firmware/src/main.c`: the two calls use that HAL wrapper. Exact linker symbols,
  numeric bounds, computed word counts, 32-word budgets and invalid-state handling
  stay in place. No new state or access is introduced.

Tests/report files:

- `tests/grainstorm_t2_measure_test.c`: compares every incremental scanner state
  through both entry points across every existing modeled size/depth; also checks
  wrapper null-base invalidation.
- `tests/run_grainstorm_t2.py`: invokes the actual builder's register-access
  validator before T2 qualification. No copied validator or special exemption.
- This report and `docs/qualification/grainstorm-t21-results.json`.

`tools/build.py` is byte-identical to the parent. Its SHA256 is
`afe1c4feaa9b739e2687172f7187167dc1c9a4247f6abc14f2680e7c198e683b`.
CRT marking, guards, stack ranges, volatile reads, budgets, timing classification,
CPU2 publication/barriers, ownership, DSP, modulation, storage, and UI are unchanged.
The helper is inside the existing T2/helper-test gate, so it is absent when off.
No target interrupt wrappers or build flags are changed.

## Qualification

The committed JSON contains fresh T1/T2 output, source/header fingerprints, all
96 PCM/state pairs, section hashes, validator negative control and enabled native
code-generation comparison. No old counts substitute for fresh qualification.

Reproduce using the clean F1/T1 oracles and matching generated headers:

```bash
python3 tests/run_grainstorm_t1.py \
  --baseline-tree /workspace/work/grainstorm-t1-base --out /tmp/t21-t1-fresh
python3 tests/run_grainstorm_t2.py \
  --parent-tree /workspace/work/grainstorm-controlled-t1 \
  --t1-results /tmp/t21-t1-fresh --out /tmp/t21-fresh
# Actual repository validator independently, no compiler or SDK required:
python3 - <<'PY'
import importlib.util
s=importlib.util.spec_from_file_location('b','tools/build.py')
b=importlib.util.module_from_spec(s);s.loader.exec_module(b)
errors=b.mmio_check()
assert not errors, '\n'.join(errors)
print('register access: PASS')
PY
```

The untouched parent reproduces exactly two failures; this candidate yields zero
errors with the same validator bytes. Strict ASan/UBSan measurement checks pass,
including per-call wrapper/original state identity, and actual threaded C1 HAL
and stubbed actual IRQ checks are repeated. Existing T1 caller/lifecycle, all four
voice modes, seven CPU2 splits, four failure models and deterministic replay are
retained. Fresh totals: **16,258,904 strict measurement checks**, **10** strict
threaded HAL runs, actual IRQ on/off/reference identity, **96/96** exact PCM/state
pairs, **18,412,832** T1 caller checks, **738,596** lifecycle checks and **112 CPU2
scenarios repeated twice**. No new failure. Real-render tests retain only their existing signed-overflow/shift
sanitizer exclusions; new measurement tests have none.

Default-off executable .text/.c1_text/.rodata/.data bytes and BSS sizes match the
T1 oracle. Complete native firmware assembly off matches after removing only
source-line comments, and CRT preprocessing is unchanged. The T1 oracle already
matched the T2 parent; this establishes transitive parent/fix off-equivalence.

Supplementary enabled full native assembly comparison also matches: remove only
inline-assembly source-line comments, normalize `.LFB/.LFE` metadata numbers and
consistently rename six compiler-private `CSWTCH` symbols by first occurrence.
The initial textual comparison differed in those private names, not instructions
or data. Canonical SHA256 for both parent/fix is
`1dba6dd508c8e97809a34494ce2625b8904f3feeb6356e162a7b37fb4977a0d8`.
This is host compiler evidence, not a pi32v2 image-size guarantee.

## Target status and limits

User-reported **parent T2** measurements, before its validation failure:
application568272 B, static51304/73728 B, pool333096/368640 B,
nominal application headroom13292 B; RAM text916 instructions/no calls PASS,
C1 text119 instructions/job call only PASS, five existing warnings. That build
was **FAIL**, not an installable qualified T2 artifact.

No local JieLi compiler is available. The correction passes the repository's
actual register-access validator, but a complete corrected target rebuild and
package validation remain required. No corrected target size or warnings are
claimed. No storage, heap, per-voice field or scan iteration is added; native
resource evidence is recorded in the JSON. Native .text/.c1_text/.rodata/.data
bytes and BSS sizes match T2 in both enabled and disabled probes: **zero resource
delta** in those probes. Explicit measurement state remains 272 bytes. The saved
native helper microbenchmark measured 106.947 ns versus the parent's 102.984 ns;
identical probe bytes make this run-to-run host noise, not evidence of added
instructions or an FM1 timing change. Physical stack use and deadlines remain
unqualified. Full-IRQ calibration remains invalid, measured overruns remain
visible, and scheduling lateness remains unavailable under the accepted T2 contract.

## Exact C OTA0 rebuilds: T2 disabled and enabled

Run in the existing toolchain-enabled Codespace. The two builds preserve all C/T1
engineering flags and differ only in `FELUCCA_TARGET_T2`. The disabled control is
**not** an ordinary-production activation recommendation: T1's controlled caller
is still compiled for both C profiles. No installation command is included.

```bash
set -euo pipefail
cd /workspaces/coffee-grains-preview
git fetch origin test/grainstorm-controlled-t2-fix
T21_SHA=$(git rev-parse FETCH_HEAD)
# Compare T21_SHA with the exact published SHA in the handoff before proceeding.
test "$(git rev-parse "$T21_SHA^")" = 0f41e0dedd21b1a756e83990f1469960008c3825
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
for T2_PROFILE in 0 1; do
  BUILD_TREE="/workspaces/grainstorm-t21-t2-${T2_PROFILE}"
  git worktree add --detach "$BUILD_TREE" "$T21_SHA"
  cd "$BUILD_TREE"
  git submodule update --init --recursive
  test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
  test -z "$(git status --porcelain)"
  for v in ${!FELUCCA_@}; do unset "$v"; done
  export FELUCCA_SIZE=1 FELUCCA_SLICE=0 FELUCCA_ICONS=0 FELUCCA_CDC=0
  export FELUCCA_UAC=0 FELUCCA_CPU2=1 FELUCCA_OTA=0 FELUCCA_FLASH=1
  export FELUCCA_FACTORY_22K=1 FELUCCA_BOOT_ART=1 FELUCCA_HOME_ART=1
  export FELUCCA_TARGET_T2="$T2_PROFILE"
  python3 - <<'PY' 2>&1 | tee target-t21-c-ota0.log
import importlib.util,os,hashlib,subprocess
s=importlib.util.spec_from_file_location('b','tools/build.py')
b=importlib.util.module_from_spec(s);s.loader.exec_module(b)
errors=b.mmio_check()
assert not errors, '\n'.join(errors)
b.fm1pkg_make.SDK=b.Path(os.environ['AC79_SDK'])
for n,h in b.SDK_SHA256.items():
    assert hashlib.sha256(b.fm1pkg_make.sdk_file(n)).hexdigest()==h,n
flags={'FELUCCA_VOICE_LIFECYCLE':1,'FELUCCA_OWNERSHIP_SHADOW':1,
 'FELUCCA_STAGED_INPUT':1,'FELUCCA_OWNED_INPUT_TEST':1,
 'FELUCCA_OWNED_RELEASE_TEST':1,'FELUCCA_OWNERSHIP_LIFECYCLE_TEST':1,
 'FELUCCA_INPUT_OBSERVER':0,'FELUCCA_VOICE_OBSERVER':0,'FELUCCA_GRAINSTORM_T1':1}
assert b.T2==os.environ['FELUCCA_TARGET_T2']
print('SOURCE',subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip(),flush=True)
print('T2',b.T2,flags,flush=True)
b.CFLAGS += [f'-D{k}={v}' for k,v in flags.items()]
raise SystemExit(b.main())
PY
  # Reached only if the entire build, including final validators, succeeded.
  sha256sum build/felucca.bin build/felucca.fwsc build/felucca.elf > SHA256SUMS-t21.txt
  "$JIELI_TOOLCHAIN/common/bin/size" -A build/felucca.elf > sections-t21.txt
  "$JIELI_TOOLCHAIN/common/bin/nm" -n -S build/felucca.elf > symbols-t21.txt
  "$JIELI_TOOLCHAIN/common/bin/objdump" -d build/felucca.elf > disassembly-t21.txt
  cd /workspaces/coffee-grains-preview
done
```

Use fresh directories; do not overwrite known rollback firmware. Review final
RAM-execution, C1 and register-access PASS lines, all warnings, actual resource
headroom and package checks. No target fit or performance qualification follows
merely from this host correction. Prior T2 backup/recovery prerequisites remain.

## Preservation and closeout

The original 24-file manifest remains unavailable; no verification claim is made.
The clean T2 parent and other source worktrees are unchanged. H13 HEAD, status,
index hash and diff hash match the saved fingerprint. No LFO2, T3, ALPHA, OTA
optimization, production activation, installation, merge, force-push or flash.

GO: publish this bounded HAL-placement correction for a fresh target build.
NO-GO: corrected target qualification until all final target checks pass; physical
stack/deadline claims and production playback activation remain NO-GO.
