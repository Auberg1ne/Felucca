# GRAINSTORM P4.0a — target compatibility correction

Parent: `f819bf4fe6235031ec3f95f082ffbd284c310fd0`.
Branch: `feat/grainstorm-performance-p40a-compat`.
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.

## Correction and reason

The only production change restores the original P3 spelling unconditionally in
`firmware/src/grainstorm_counterpoint.h:gcp_clear()`:

```c
static void gcp_clear(void){gcp=(gcp_state_t){0};}
```

The published P4 spelling `{{0},{0},0}` is removed. Both spellings express the
same zero-valued C members, but the actual JieLi compiler generated different
executable code. P4's native equivalence checks did **not** establish target code
identity. Its warning-cleanup justification is superseded by this correction.
Target compatibility takes precedence over that cleanup. The inherited
missing-braces warning is intentionally retained; no warning suppression is added.

FOCUS thresholds, priority, RNG, configuration lifetime, UI, build gates,
counterpoint semantics, ownership, DSP and persistent formats are unchanged.
There is no compilation-date or reproducible-build infrastructure change.
Earlier reports and artifacts are retained as historical evidence.

## Supplied FM1 evidence

The user established these results in Codespaces. The reported diagnostic
location is `/workspaces/p40-target-results/INIT-AUDIT`; it is unavailable in this
local environment, so these target findings are attributed rather than claimed as
locally reproduced measurements.

| Build | Application B | Static RAM B | App SHA256 |
|---|---:|---:|---|
| P3 reference | 502736 | 52376 | `8c4143cddb8503062430902f246461fbd448f116814407aa400239204a68638d` |
| Published P4 CONDUCTOR=0 | 502336 | 52376 | `f62a2cd0930a158be67b6f9e38f7022c45e2849e495c0d5d19d6cbfbea0e0266` |
| Published P4 CONDUCTOR=1 | 502648 | 52408 | `97c91c00ddc5bc2013150d44faa47f15602ccda9b2ed222a8146fe5c94328127` |
| P4 diagnostic, only original initializer restored, CONDUCTOR=0 | 502736 | 52376 | `a1d6c5aa37b02bfc19e23c9a418c818e70d86eb780a90819f11a00816fbc88a1` |

Both published P4 configurations passed all target validators. Restoring only the
initializer in the isolated diagnostic established, against P3:

- Identical section sizes and addresses.
- Identical symbol tables except the printed ELF filename.
- Identical executable instructions.
- Exactly one differing application byte at **0x780cc**: P3 **0x36**, diagnostic
  **0x37**.
- Disassembly identifies that byte as the embedded compilation-date change from
  **Dec 6 2026** to **Dec 7 2026**.
- Published P3 and both published P4 generated sample-header hashes match.

The compilation date originates at `firmware/src/ui_menu.c:122`, the existing
`__DATE__` text in the menu. That source and its build behavior remain untouched.
The diagnostic proves the disabled executable correction apart from its specifically
identified date byte. It does not measure a new corrected enabled build. Do not
assume that adding 400 bytes predicts that enabled build's exact size or timing.

## Binary comparison contract

The old P4 instruction to require the P3 SHA256 without accounting for the changed
build date is superseded. Complete binary equality is still preferred for builds
with the same embedded date. For different dates, require independent section,
symbol and executable-instruction agreement and establish the exact date-field
location and bytes from that build's evidence.

Do **not** mask arbitrary bytes, all strings, all read-only data, or everything
at a presumed date offset. The observed offset is specific to the documented
P3/diagnostic pair. Other layouts or dates require renewed evidence. A different
full SHA256 alone neither proves a regression nor authorizes ignoring a difference.

The following read-only check applies **only to the two known historical apps**;
it first checks their full identities, then requires exactly the supplied single
byte difference. It performs no normalization or file writes:

```sh
python - /path/to/P3-felucca.bin /path/to/INIT-AUDIT-felucca.bin <<'PY'
import hashlib, pathlib, sys
p3, audit = [pathlib.Path(p).read_bytes() for p in sys.argv[1:]]
assert hashlib.sha256(p3).hexdigest() == '8c4143cddb8503062430902f246461fbd448f116814407aa400239204a68638d'
assert hashlib.sha256(audit).hexdigest() == 'a1d6c5aa37b02bfc19e23c9a418c818e70d86eb780a90819f11a00816fbc88a1'
assert len(p3) == len(audit) == 502736
assert [i for i, (a, b) in enumerate(zip(p3, audit)) if a != b] == [0x780cc]
assert (p3[0x780cc], audit[0x780cc]) == (0x36, 0x37)
print('Only the documented Dec 6 -> Dec 7 compilation-date byte differs')
PY
```

A future candidate with a different SHA256 must not bypass these guards. Compare
its complete image and identify any date bytes using its own ELF/disassembly.
Any additional or unexplained difference is a failed comparison requiring review.
This document does not introduce a generic date-masking utility or alter `__DATE__`.

## Focused host qualification

`tests/run_grainstorm_p40a_compat.py` reuses only the affected counterpoint and
FOCUS suites, including their strict ASan/UBSan arithmetic/control tests, mailbox
and coherent snapshot tests under ASan/UBSan and TSan, deterministic replay and
actual allocator/lifecycle checks. Full 540-case audio, UI, CPU2, NOR and other
unrelated expensive suites are intentionally not repeated.

It also compares the complete production TU native compiler assembly/data against
both clean P3 and published P4 trees with CONDUCTOR=0, in three profiles:

1. Ordinary firmware.
2. ALPHA + HOLD + RELEASE + COUNTERPOINT and ownership infrastructure.
3. The same plus T2/T3 diagnostics.

All generated headers and the engine pin must match first. Only compiler
preprocessor **line comments** are excluded from assembly-text comparison; no
instruction, data, assembler directive or compilation-date content is masked.
Native assembly identity is reported as native evidence, not JieLi qualification.

Run from this correction checkout with the same S1 22 kHz generated headers:

```sh
python tests/run_grainstorm_p40a_compat.py \
  --p3-tree /path/to/clean-P3-64417cf \
  --p4-tree /path/to/clean-P4-f819bf4 \
  --out /tmp/p40a-qualification
```

The counterpoint suite covers 34,564,320 actual checks and 2,172,421 strict
integer/history combinations; FOCUS covers 71,213,640 actual checks and 16,384
strict scaling combinations, with replay. Pure mailbox/snapshot concurrency and
applicable control tests are strict. Rendered fixtures keep their documented
inherited DSP signed-overflow/shift exclusions; no historical golden or unrelated
failure is repaired. Final fresh results and exact commands are in the adjacent
machine-readable report and raw evidence archive.

## Target rebuild and remaining limits

No target build was run here. In separate clean worktrees at the published
correction SHA, keep the same SDK/compiler, dependencies, samples and flags:

```sh
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
set -o pipefail
FELUCCA_SIZE=1 FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1 \
FELUCCA_GRAINSTORM_RELEASE=1 FELUCCA_GRAINSTORM_COUNTERPOINT=1 \
FELUCCA_GRAINSTORM_CONDUCTOR=0 FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 \
./build_coffee_grains.sh 2>&1 | tee p40a-disabled-ota0.log
```

Repeat in the other clean worktree with `FELUCCA_GRAINSTORM_CONDUCTOR=1` and
`p40a-enabled-ota0.log`. Retain the warning; all existing validators remain
mandatory. Record actual sections/symbols/instructions, sizes, warnings, hashes
and the compilation date. Compare the disabled image under the strict contract
above, not by accepting its size alone. Corrected enabled target resources,
physical stack, full IRQ bounds and physical FOCUS acceptance are not newly
qualified by this host correction.

No merge, flashing, public release, further optimization or reproducible-build
change. Prior worktrees and recorded artifacts remain protected. The original
24-file manifest remains unavailable; no verification claim is made for it.

Raw focused evidence: `/workspace/artifacts/grainstorm-performance-p40a-compat/host-evidence.tar.gz`.
SHA256: `555f444eedd5bd129d92a22a4afad33e5da7ec91e1612440e124f20a536bf937`.
The JSON report records fresh results, supplied target provenance, source hashes
and the exact four-file inventory. 19 prior worktrees and 310 recorded artifact
hashes remain unchanged; this does not verify the unavailable original 24-file manifest.
