# U4.3b.2a.8 — editor size-marking experiment

Local experimental parent: `9a969c19ff8f369a27bfc7fb068651c59f62f57e` (.7).
Branch: `experiment/coffee-grains-u43b2a8-editor-size`.
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
No automatic publication or operational change. Target savings remain unknown.

## Independently reproduced cause

`tools/size_fns.py:definitions()` recognizes a function only when the text
following the closing parenthesis starts with an optional attribute and `{`.
It deliberately does not preprocess C. The lifetime-gated foreground handler
puts #else/another signature/#endif between `ed_handle_fg(...)` and `{`.

| Exact revision | Source/function | Scanner result |
|---|---|---|
| U3.2 `1f30fc1a8d21a9f0f253cf2f766a1a95a262838f` | ed_handle | detected |
| .5a `a0e7a3df89d1fe4ace20057bae38f5b2efe53caa` | ed_handle_fg exists | missed |
| .7 `9a969c19ff8f369a27bfc7fb068651c59f62f57e` | ed_handle_fg exists | missed |
| experiment | ed_handle_fg | detected |

The scanner implementation is identical in all three historical revisions.
The wrapper `ed_handle` remains detected. Thus the scanner's candidate-name set
can mark the small wrapper and omit the large handler. Eligibility is not an
unconditional attribute: `size_names() - isr_reach(raw_ir)` still applies.
`tools/build.py:build_app()` emits unoptimized target IR, runs size_fns.py and
compiles the marked IR at -Os. No compiler flag, scanner or ISR exclusion changes.

User-reported matched target growth ed_handle->ed_handle_fg +3838 B motivates
this experiment. It is not a prediction of savings. Other reported growth
(mix_block +954, fm1_main +664, ui_draw_page +250, timer5 IRQ +168) is not optimized
or independently attributed here. The uploaded excerpt is not treated as an
independently reviewed complete target IR/call graph; fresh A/B checks require it.

## Small correction

`firmware/src/editor.c:648` places an opening brace directly after each of the
two conditional signatures and removes the common brace. Three-line production
diff: two insertions, one deletion. The selected C tokens are identical for
both FELUCCA_OWNERSHIP_LIFECYCLE_TEST=0 and =1, verified using preprocessing.
Only the scanner's `ed_handle_fg` name is newly detected. No explicit minsize
annotation bypasses the existing ISR exclusion. No body, command, argument,
reply, foreground guard, pin or release ordering changes.

## Foreground proof and remaining target gate

All non-comment firmware references to ed_handle_fg/ed_handle/ed_service occur
in `editor.c` and `main.c`, checked by regression. There are no handler address
escapes or callback-table references. `editor.c:1164` wrapper calls the handler
inside FSR_ENTER/PIN/LEAVE; `editor.c:1176` ed_service dispatches frames to it.
`main.c:304,343` calls ed_service from fm1_main. `main.c:406` calls fm1_main from
startup. Neither ALNK0 nor TIMER5 entry calls the foreground loop; the assembly
wrappers do not reference the editor entry points. USB ISR publishes frames for
foreground consumption rather than invoking the handler.

Source inspection supports foreground-only execution. Local tests also check
that stock marking excludes direct, transitive and address-taken synthetic ISR
references. No local Clang/PI32V2 compiler or complete target IR was available;
actual target graph inspection is a mandatory A/B gate. The target runner uses
the stock `isr_reach` on actual unoptimized IR, requires both IRQ roots, excludes
all four foreground functions from reach, and requires exactly one added
minsize definition: ed_handle_fg. If any assumption fails, stop the experiment.

## Other conditional definitions — read-only findings

Audit is bounded to all SIZE_FILES using the existing signature grammar plus
a 250-character directive-before-brace search. These six foreground variants
are missed in the current scanner candidate-name set:

- storage.c: st_save_to_fg
- upreset.c: up_load_fg
- project.c: project_save_as_fg, project_restore_runtime_fg, project_load_fg
- editor_backup.c: ed_bk_write_fg

Their alternate wrapper names are detected elsewhere. None is changed here.
This does not prove target retention, foreground eligibility or recoverable
bytes for those variants. Each needs its own reachability/attribute and measured
target comparison before proposing a later correction. Broader scanner grammar
coverage is not claimed. A global scanner relaxation was deliberately avoided.

## Fresh host qualification

Run:

```sh
python3 tools/u43b/qualify_2a8.py --out /tmp/CG-editor-size-host-NEW
```

- 5 focused Python tests: all historical scanner cases, both-branch preprocessing,
  sole added name, source references and synthetic ISR exclusion.
- Strict ASan/UBSan: stable editor2909, checked P3332987, SPI105032,
  containment128212, native allocator/capacity16146 checks. No new exclusions.
- Browser physical policy305, parameter queue46 (10000 rapid inputs), sample
  conversion38, session model8719, legacy transfer35 and contract20 checks.
- Backup tests and WIN provenance11 checks passed.
- CPU2 lease14 fixed splits plus rotating split repeated; producer20557,
  storage101, joined mailbox60152, ownership51 retained checks passed.
- 16/16 frozen PCM/state/RNG/admission/decoder oracle cases matched.
- Loader syntax checked with implicit function declarations as errors.
- Stock register-access validator passed; sample mutation remained refused.

Parent/candidate native .text/.rodata/.data are byte-identical in both off and
owned fixtures. BSS sizes match; explicit runtime state and POOL change0.
Native compiler frame entries match for359 off and428 owned functions. These
frame comparisons ignore source locations, not frame sizes/types; they do not
prove target stack bounds. The native compiler does not execute the JieLi IR
size-marking pipeline: zero native deltas are compatibility evidence, not a
claim that target optimization has no benefit. No native timing improvement is
claimed. Raw .su files remain in the external qualification output.

No new regression in these gates. Existing unrelated legacy golden, FX signed
shift and graph declaration qualification issues are not repaired or resolved
by this experiment. Broad historical suites were not silently reclassified.

## Exact target A/B experiment

`tools/u43b/target_2a8.py` is a standalone GPL source script. Transfer that file
privately to `/workspaces/target_2a8.py` (no branch push is needed), then run:

```sh
set -euo pipefail
: "${JIELI_TOOLCHAIN:?Existing qualified toolchain root}"
: "${AC79_SDK:?Existing qualified SDK root}"
export JIELI_TOOLCHAIN AC79_SDK
cg_ab=$(mktemp -d /tmp/CG-editor-size-AB.XXXXXX)
python3 /workspaces/target_2a8.py \
  --repo /workspaces/coffee-grains-preview --out "$cg_ab/run"
```

A and B use independent fresh snapshots of exact .5a. A is unchanged; B applies
only the exact editor brace patch. The editor file and scanner in .5a match the
local .7 parent; .6/.7 disconnected headers are not imported into this target
experiment. This keeps watchdog and transfer work out of the A/B. The runner
verifies engine c46e0086, compiler/linker SHA256s, SDK d179b448 and three SDK blobs.
It clears inherited FELUCCA_* flags and applies the complete feature profile
from .5a (OTA1, SIZE/CPU2/FLASH/22K/art/T2/T3/NATIVE_LAB and all twelve STORM gates;
SLICE/ICONS/CDC/UAC=0). Neither profile is simplified. Loader strict check and
stock resource/RAM/C1/MMIO checks run. No dependency installation or flashing.

The script records both target resource/section/symbol/disassembly and unmasked
LLVM comparisons, all six artifact hashes and seven generated header hashes.
A must reproduce known app556164/RAM55688/POOL337544/NOINIT15568 and RAM sections
3040+416 B. This is a size experiment, not a new claim of historical binary
reproducibility; date/path differences are preserved and must be reviewed.
B must leave RAM/POOL/NOINIT unchanged, add only ed_handle_fg to minsize, retain
generated headers and demonstrate positive application savings while remaining
at or below556592 B. No speculative estimate is substituted for those results.

Target .text merges executable and readonly content; symbol deltas are not
additive savings because of aliases, inline bodies and layout. The decisive
measurement is total application delta. Save disassembly for target prologue,
stack/call review; no physical timing/UI responsiveness approval is inferred.

Private compressed evidence (reports, ELF/BIN/FWSC/loader files, IR and generated
headers) is preserved outside repositories under `/workspaces/CG-editor-size-private.*`.
At least1 GiB persistent free space plus128 MiB package allowance and4 GiB /tmp
free space are required. No SDK/compiler/sample masters are packaged. Failed
runs preserve partial evidence where reserve permits. Existing archives and
worktrees are not cleaned or overwritten. Target procedure syntax was checked
locally only; PI32V2 execution is pending.

## Decision

GO for an isolated target A/B measurement; experimental local checkpoint only.
NO-GO for claiming target savings, target/physical qualification or deploying
this correction until measured results and actual graph/attribute checks pass.
Planning ceiling remains556592 B. No Alpha1A changes, NOR operations, sample
permissions, protocol/storage format changes, automatic push, merge or release.
