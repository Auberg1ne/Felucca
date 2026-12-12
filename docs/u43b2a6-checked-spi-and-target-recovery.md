# U4.3b.2a.6 — checked SPI boundary, watchdog decision and resource strategy

Current parent after explicit integration: `a0e7a3df89d1fe4ace20057bae38f5b2efe53caa`.
Original .6 starting parent: `b97f506af9dfc0fc591dc65a53834a13a7b7748f`.
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Branch: `feat/coffee-grains-u43b-native-sample-maintenance`.

## Integration and preservation

Before integration, both untracked draft SHA256s matched the saved .5a
preservation manifest. The exact .5a published commit was incorporated by
`git cherry-pick --ff`; there was no merge commit, rewrite, stash, reset or clean.
Both original drafts were byte-identical across that operation. `integration.json`
records the exact before/after commit and hashes. The .5a archive remains intact.

Continuing development then found a real draft compile error: the local variable
`done` shadowed the adapter's `done()` function inside FNS_DONE. Renamed that
local to `fns_completion`; no algorithm or hardware operation changed. The new
source hash is in results. The draft test remains the recovered test, not a
recreated model. Original drafts also survive verbatim in the separate master
context checkpoint66b082ee for provenance. Alpha1A and other worktrees/artifacts
are not modified. The historical24-file manifest remains unavailable.

## Actual target status, correctly scoped

Codex and Codespaces are separate environments. The local missing compiler/SDK
finding does not negate the independently recovered Codespaces installation.
No further download/installation was attempted. User supplied actual .5a results:

| Item | External result | Headroom / interpretation |
|---|---:|---|
| Loader image / OTA loader |8216 / 6934B|Strict compile/link pass reported; SM_MIDI_REJECT resolved |
| Application |556164B|25400 physical bytes;428 bytes remaining planning allowance |
| Static RAM |55688 /73728B|18040B spare |
| POOL |337544 /368640B|31096B spare |
| FWSC |610090B|Identity FM-1_900; checksum/CRC review not supplied here |
| .ram_text |953 instructions,no calls|Reported stock validator PASS,not electrical XIP proof |
| .c1_text |119 instructions,job-only call|Reported stock validator PASS,not physical halt/idle proof |
| MMIO |PASS|Reported stock validator |
| Warnings |7|graph_wheel/graph_fm6 named; other5 not individually supplied |

These are **external user-reported target build evidence**, sourcea0e7a3d,
not a fresh .6 target build and not complete independent binary review. Compiler/
linker pins,SDKd179b4484759423312073f5fbb232501aa491047 and engine pin were reported
verified. Do not invent missing hashes, warning text, ELF sections or timings.
`external-codespaces-a0e7a3d.json` preserves the supplied evidence separately.

## Checked transport implementation — still unconnected

New `hal/fm1_nor_checked_spi.h` is a compile-time adapter template, not an installed
SFR driver. No production source includes it. It reuses the .5 durable containment
record and adds **no persistent transport state**, buffers or callback pointers.
Required inline adapter operations: checked CS, proven-idle/fresh START, DONE,
checked FINISH, and TIMER4 NOW. Missing adapter macros fail compilation.

SR1 is eligible only after successful CS assertion, complete commandTX0x05,
complete RX0xff, successful CS deassertion and a fresh timestamp. There is no
public reusable status cache. Invalid, stale, partial, timed-out or unexpected
completion fails into sticky IO FAULT/HOLD, even when received bits look ready.
No reset, retry, CS cleanup after uncertain partial transfer, or XIP escape is
performed. Per call: at most2×byte-budget completion observations, bounded fixed
bookkeeping. Iteration budget is not a calibrated time bound. Deadline covers the
whole transaction and the .5 policy still refuses late READY or post-fault reuse.

The adapter **must prove** physical controller quiescence and fresh completion;
our test simulates that contract, not undocumented register timing. Existing
`fl_tx/fl_rx/fl_rdsr/fl_wait_ready/fl_exit` are unchanged. No operational
containment or sample permission is inferred from this template.

## Watchdog/fault executor decision

Source evidence: `main.c:fm1_cstart` arms0x0D reset-mode watchdog before RAM copies;
normal main loop feeds it. Loader arms the same setting and feeds between work
through `ldr_poll`. `fm1_sys.h:fm1_wdt_arm/feed/stop` use P33 functions in ordinary
code. `fm1__p33_xfer` has a bounded100000-iteration loop, increments a timeout
counter but returns a byte regardless; higher P33 helpers discard completion
failure. Therefore calling feed/stop is not checked proof that watchdog state
changed. These helpers are not established RAM-safe during XIP loss.

**No hardware-supported terminal executor can yet be established from the
available evidence. No executor is installed.** Parking indefinitely may expire
the watchdog; expiry/reset may fetch unsafe XIP; feeding/stopping could fail or
execute from flash. Extending a NOR timeout does not fix those problems.

Required evidence is narrow: actual installed NOR/controller readiness and stale
completion specification; SDK P33/watchdog definitions/implementation and reset
behavior; current target startup/P33/flash/RAM disassembly; verified physical
watchdog/exception/reset constraints. Packaging SDK blob integrity is not this
hardware specification. No unsafe reset or physical experiment is authorized.
The .5 policy and .6 template remain testable necessary components,not a complete
solution. Sample mutations stay unconditionally disabled at both native guards
and browser request/raw-send boundaries.

## Focused host qualification and preparation

```sh
python3 tools/u43b/qualify_2a6.py --out /tmp/u43b2a6-NEW
python3 tests/u43b2a6_compare_test.py
```

Fresh external output only. New SPI/capacity/policy tests use strict ASan/UBSan,
no exclusions; implicit declarations are fatal. The unchanged retained .4 runner
keeps its original flags and is not relabelled globally stricter. Actual source
identity proves all existing application/loader/build/asset/web inputs match
corrected parent. Default-off sections and16 PCM/state/RNG/admission/decoder
oracles are checked; existing producer/rendezvous/ownership/C1 gates retained.

Preparation tests (not new runtime capabilities):

- Native capacity fixture uses actual allocator/bitmap helpers against an
  independent first-fit reference. Fresh pool59payload sectors=241664bytes;
  eight logical slots do not imply8×80KiB capacity. Two20-sector max payload
  reservations leave19sectors, insufficient for a third. Fragmentation,retained
  abandoned claims,unresolved stage and exhausted journal are distinguished.
- Browser tests keep physical mutation policy false, observe that SMP_INFO lacks
  authoritative free extent/journal/session data, abandon an unresolved WRITE
  without END/retry/erase, retain uncertain lost-ACK disposition.
- Explicit counterexample: matching legacy slot-only stale ACKs remain
  indistinguishable in the existing **test-only** transfer executor. Its success
  is not hardware persistence or an install grant. Session-bound protocol remains
  missing; no speculative new command/capability/token is implemented.
- Existing local conversion,read-only physical port lifecycle and test-only
  transfer regressions run. No browser graphics/audio UI changes.
- Comparator tests use synthetic files only; actual fresh target repetition is
  separate. No embedded-date byte is silently masked.

Fresh results: checked SPI **105032**,containment **128212**,native capacity
**16146** strict checks with deterministic replay. Browser preparation20,legacy
transfer fixture35,physical policy305 and conversion38 checks pass. Retained
lease14fixed+rotating splits repeat; producer20557,gate124,storage101,joined60152,
ownership51 and16musical oracle pairs pass. Synthetic comparator exact/byte/
length/header scenarios pass. No new failure; the initial draft name collision
was fixed before final qualification. No inherited issue is relabelled fixed.

Native `-Os` simulated-adapter leaf is **715B,no calls,40B compiler frame**;
strict instrumentation gives208B frame. Its bus simulation is test infrastructure,
not an estimate of real SFR adapter flash or target stack. Recorded fixture wall
times include process/sanitizer overhead and do not establish per-poll MCU cost.

Installed runtime code/state/POOL delta remains0 by no production includer and
unchanged compiled inputs. Native simulated-adapter `.ram_text` bytes/stack frame
and fixture wall time are recorded in results; those include test bus logic,
not a PI32V2 driver cost. Current explicit maintenance state21B. If the .5 record
is later integrated,+8B=>29/32B,leaving3B; session state must not be hidden in
transient stack data or assigned by weakening identity. It is not yet proved
that the final session adapter fits those remaining bytes.

## Cumulative growth: facts versus candidates

Observed U3.2→.5a delta: **+7764 application,−160RAM,−8POOL**. Against unchanged
8192 ceiling,**428B** remains. Physical margin25400B is a different constraint.
We do not change the ceiling or claim that mandatory remaining code fits428B.

`growth-source-inventory.txt` records30changed firmware paths,642added/18removed
source lines. Line counts are **not byte attribution**. No actual current target
symbols/IR were supplied, so individual target byte contributors remain unknown.

| Source-supported likely contributor | Evidence / potential recovery candidate | Savings status |
|---|---|---|
| Foreground enter/leave wrappers | project_load/restore/save,up_load,st_save_to,editor/backup,OTA/backend; repeated fsr_enter/leave checks may inline into foreground bodies | Unmeasured; examine linked IR/disassembly,consider narrow outlining without losing envelope/nesting/failure scope |
| Quiet/required-release predicates | sample_maintenance sm_commands_quiet/sm_release_clean/sm_music_quiet called from acquisition/reconciliation/release; loops cover track/voice/input ownership | Unmeasured; compare callsites before outlining,retain all checks/order and IRQ performance |
| Producer fencing | keyboard/MIDI/UART/SEQ/ARP/allocator/GA/G2 hooks plus held-input rearm | Required semantics; no removal. Inspect duplicated cold checks only if target demonstrates it |
| C1 lease/probe | suppression,matching-token observations,new RAM no-I/O probe marked used | Likely retained; actual section/symbol bytes required before any selective test-only gate proposal |
| Native sample refusal/backup wrappers | new fail-closed paths retained through editor handlers | Required; no bypass or permission relaxation for size |
| .5/.6 unconnected policy headers | Not included by production at all | Cannot explain the observed growth; removing them would not recover application bytes |
| DSP/UI/factory assets | No production changes in those algorithms/assets since U3.2 in this maintenance slice | Do not remove musical features/art/samples to meet the ceiling |

The old partial native fixture sum3072B is not a target attribution and must not
be subtracted from7764 to infer a missing function's size. Warning removal also
has no demonstrated savings. Need only current `.text`/RAM/C1 section report,
symbol table,disassembly and `felucca_size.ll` (plus same-profile U3.2 equivalents
where retained) for exact attribution; not another complete private archive.

Resource strategy: finish unconnected contracts at0 runtime cost; quantify live
adapter/executor/session costs in a separately reviewed target candidate; recover
only demonstrated duplicated cold paths in small reversible changes; measure each
link and keep all exact musical/ownership gates. No such optimization is made
here. Do not assume8192B covers unfinished functionality. If verified recovery
cannot provide budget,bring a measured request for owner approval.

An **arithmetic-only review option**,not an adopted/requested allocation or size
estimate: raising the cumulative ceiling8192→12288 would put maximum application
at560688B and retain20876B physical headroom. It would leave4524B beyond the
current image. There is no evidence yet that remaining functionality fits that
amount; first obtain actual retained-code/prototype measurements. Existing ceiling
stays8192 throughout this checkpoint.

## Independent inherited graph warning assessment

`ui_graph.c` compiles graph_wheel/graph_fm6 definitions under `#if
!FELUCCA_GRAIN_ONLY`,but default draw dispatch refers to them inside ordinary
constant-false runtime conditions. C parsing still requires a declaration even
when optimization discards the branch. This explains the two inherited warnings;
full application/simulator strict syntax audits on parent and loader correction
match exactly. No source change here. A later compile-guard alignment fix must
be separately qualified/default-off/target compared; no assumed flash benefit
and no arbitrary ignored binary differences. Other5warning messages need actual
log review rather than attribution by guesswork.

## Remaining target and physical gates

1. Review actual .5a logs/dependency pins/source+profile+generated hashes,loader
   ELF/symbols and application ELF/sections/disassembly. Confirm complete features
   and that the package embeds that application/loader,CRC/encryption/identity.
2. Repeat a fresh same-source OTA1 build using the procedure below. Matching
   Clang version alone is insufficient;binary pins,SDK blobs,engine,Python/font
   generators,flags and input assets must match. Preserve both build directories.
3. Later separately transfer/build the exact .6 checkpoint (not automatically
   published here); verify its unconnected inputs do not introduce runtime cost.
4. Operational checked SFR adapter and watchdog-safe fault executor;target RAM
   placement of all helpers/constants/veneers/exception paths;C1 exclusion and
   synchronized receipt. Stock no-call validator is necessary,not sufficient.
5. Actual both-core stack/guard high-water,complete IRQ/deadline classification,
   USB/LCD/audio interactions. No physical qualification from successful linking.
6. Session-bound native acquisition/transfer and authoritative capacity/health,
   abandoned-session cleanup,readback/reboot mapping,approved controlled physical
   install/interruption tests with backup/rollback. Eight slots and user data
   preserved. No new sample command or operational lease granted here.

## Reproducible second-build procedure (external Codespaces, .5a)

Use the successful original directory from the supplied recipe. Set CG_FIRST to
its **actual** directory,not an invented path. Do not rebuild over it or operate
on Alpha1A. Original recipe stored SOURCE-COMMIT,ENGINE-COMMIT and
feature-environment.json beside source/. This repeats .5a,not uncommitted .6.

```bash
# Existing trusted JIELI_TOOLCHAIN and AC79_SDK exports must remain verified.
set -euo pipefail
: "${CG_FIRST:?Set the existing successful /tmp build evidence directory}"
: "${JIELI_TOOLCHAIN:?Verified toolchain root}"
: "${AC79_SDK:?Verified SDK root}"
test "$(cat "$CG_FIRST/SOURCE-COMMIT")" = a0e7a3df89d1fe4ace20057bae38f5b2efe53caa
test "$(cat "$CG_FIRST/ENGINE-COMMIT")" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
CG_SECOND=$(mktemp -d /tmp/u43b2a5a-ota1-repeat.XXXXXX)
export CG_FIRST CG_SECOND
mkdir "$CG_SECOND/source"
( cd "$CG_FIRST/source" && tar --exclude='./build' -cf - . ) |
  tar -xf - -C "$CG_SECOND/source"
cp "$CG_FIRST/SOURCE-COMMIT" "$CG_FIRST/ENGINE-COMMIT" "$CG_SECOND/"
python3 - <<'PY'
import hashlib,json,os,pathlib,runpy,subprocess
first=pathlib.Path(os.environ['CG_FIRST']).resolve()
second=pathlib.Path(os.environ['CG_SECOND']).resolve()
flags=json.loads((first/'feature-environment.json').read_text())
features=('ALPHA','HOLD','RELEASE','COUNTERPOINT','CONDUCTOR','MOTION','CHAOS',
          'SPACE','CONDUCTING','MEMORY','MORPH','SEQUENCE')
expected={**{'FELUCCA_GRAINSTORM_'+x:'1' for x in features},
 'FELUCCA_SIZE':'1','FELUCCA_CPU2':'1','FELUCCA_FLASH':'1','FELUCCA_OTA':'1',
 'FELUCCA_SLICE':'0','FELUCCA_ICONS':'0','FELUCCA_CDC':'0','FELUCCA_UAC':'0',
 'FELUCCA_FACTORY_22K':'1','FELUCCA_BOOT_ART':'1','FELUCCA_HOME_ART':'1',
 'FELUCCA_TARGET_T2':'1','FELUCCA_TARGET_T3':'1','FELUCCA_NATIVE_LAB':'1'}
assert flags==expected, 'Different original profile: inspect; do not simplify'
# Reject any modified/untracked source addition in the first export. All
# source files are copied unchanged; build/ alone is regenerated.
def files(root):
 return {str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest()
         for p in root.rglob('*') if p.is_file() and p.relative_to(root).parts[0]!='build'}
assert files(first/'source')==files(second/'source')
env={k:v for k,v in os.environ.items() if not k.startswith('FELUCCA_')}
env.update(flags);env['CG_RUN']=str(second)
os.chdir(second/'source')
os.environ.clear();os.environ.update(env)
b=runpy.run_path('tools/build.py')
b['fm1pkg_make'].SDK=pathlib.Path(env['AC79_SDK'])
tc=pathlib.Path(env['JIELI_TOOLCHAIN'])
for file,sha in {'pi32v2/bin/clang':'c45189ee624de0430deb0db02e6dce171fb5538e7fe323e3964dc8ac6236240f',
 'pi32v2/bin/ld':'fd61aff15616bb6f6b58fd2e9ede7af741c7bf05facb3e0cb3d3c9817c268fd9'}.items():
 assert hashlib.sha256((tc/file).read_bytes()).hexdigest()==sha,file
assert subprocess.check_output(['git','-C',env['AC79_SDK'],'rev-parse','HEAD'],text=True).strip()=='d179b4484759423312073f5fbb232501aa491047'
for file,sha in b['SDK_SHA256'].items():
 assert hashlib.sha256(b['fm1pkg_make'].sdk_file(file)).hexdigest()==sha,file
(second/'feature-environment.json').write_text(json.dumps(flags,indent=2)+'\n')
with (second/'target-build.log').open('w') as log:
 rc=subprocess.run(['./build.sh'],env=env,stdout=log,stderr=subprocess.STDOUT).returncode
(second/'BUILD-EXIT').write_text(str(rc)+'\n')
print('Second build:',second,'exit:',rc)
raise SystemExit(rc)
PY
```

Match the first timezone/locale and generator versions;record them rather than
changing metadata policy between runs. This procedure never cleans the first
build and does not change firmware source or link flags. Its strict source-copy
comparison is not a substitute for the original source archive provenance.

Compare BIN,ELF,FWSC,loader BIN/ELF/OTA and generated headers. With this .6 tool
available privately in Codespaces (not automatically pushed),run:

```sh
python3 tools/u43b/compare_target_builds.py \
  --first "$CG_FIRST/source/build" --second "$CG_SECOND/source/build" \
  --out /tmp/u43b-target-comparison-NEW
```

Otherwise collect `sha256sum` and `cmp` outputs for the same files for review.
Comparator exits2 on **any** difference and reports byte ranges;it masks0bytes.
If only __DATE__ differs,establish actual constant/reference,ELF/section/symbol/
instruction equality and package CRC propagation independently. Old offsets are
not valid for a new image. Do not call a difference PASS on text-pattern similarity.
Even exact file equality proves neither that the runs were fresh nor physical
stack/timing/NOR safety;source/profile/dependency/fresh-build records are required.

## Stop point

Local host checkpoint only. No automatic push,optimization,warning cleanup,
physical NOR operation,reset,flashing,release or next-stage activation. GO for
unconnected checked transport/preparation;NO-GO for operational fault executor,
physical sample writes and complete target/physical qualification. Mandatory
upload remains on the Christmas path;it cannot silently move toV1.1.
