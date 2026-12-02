# GRAINSTORM T3: bounded telemetry and diagnostic HOME

Parent: `b550552a04a639b5389a12fb2b5ff6a814cc9774`.
Branch: `test/grainstorm-controlled-t3`.
Isolated tree: `/workspace/work/grainstorm-controlled-t3`.
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.

## Gate, scope and changed files

`FELUCCA_TARGET_T3` defaults to **0**. `tools/build.py` forwards only an explicit
value1; it rejects unknown values and T3=1 without T2=1. The HAL also rejects that
inconsistent configuration. T3 does not enable T1, CPU2, ownership or production
playback. The engineering C profile below explicitly keeps the existing T1 gates.
No parameters, formats, transports, partitions, engine ABI, DSP or allocator policy
change. There are no new C1 writes, jobs, decoder traversals or RNG draws.

- `firmware/hal/fm1_t3.h`: fixed packet, request/ready handshake, bounded foreground
  polling and local display view. Only this HAL header contains the synchronization
  compiler barrier; no register-access validator exemption is added.
- `firmware/src/grainstorm_t3.c`: actual IRQ-tail capture and foreground transfer.
- `firmware/src/grainstorm_t3_format.h`: foreground-only bounded text/status formatting.
- `firmware/src/grainstorm_t3_view.h`: small-font numerical HOME rendering.
- `firmware/src/felucca.c`: private header/module inclusion.
- `firmware/src/audio.c`: gated capture after the T2 statistics update.
- `firmware/src/main.c`: foreground poll after CPU0 watermark scanning.
- `firmware/src/ui_draw.c`: gated HOME view; existing menu, dialogs, count-in,
  layers, sleep and update countdown retain precedence. Notice/hot/BPM/help timer
  decay is preserved. No hardware input mapping is changed.
- `tools/build.py`: explicit T3 flag plumbing/validation only.
- `tests/grainstorm_t3_snapshot_test.c`, `grainstorm_t3_capture_test.c`,
  `grainstorm_t3_ui_test.c`, `grainstorm_t3_ui_bench.c`, `run_grainstorm_t3.py`.
- This report, `docs/qualification/grainstorm-t3-results.json` and the illustrative
  `docs/qualification/grainstorm-t3-host-pixels.png`.

## Coherent bounded publication

One CPU0 audio-IRQ producer and one CPU0 foreground consumer share a mailbox.
The foreground requests at most once per 500ms. The IRQ checks the request at its
existing tail, **after all C1 jobs have joined and after T2 counters update**.
It fills one fixed204-byte payload and publishes READY with compiler ordering.
There is no formatting, rendering, logging, flash access, allocation or retry in
that path. With no request it does only the bounded readiness check.

| State | Payload owner | Allowed action |
|---|---|---|
| REQUEST0 READY0 | foreground | request next sample |
| REQUEST1 READY0 | producer | fill then publish; consumer cannot read |
| READY1 | consumer | copy; producer cannot overwrite |
| READY cleared after copy | producer may be requested again | old local view remains immutable |

Unknown flag values fail closed. There is one payload, no backlog and no unbounded
retry. The consumer copies only a published packet and releases it after a compiler
barrier. It renders from its own immutable local view. An IRQ preempting display
rendering cannot change that view. No IRQ masking, lock, blocking join or audio
buffer alias is introduced. If audio stops or the foreground stalls, the old view
becomes stale instead of displaying invented zeros.

Target flags are aligned volatile32-bit words. Both participants run on **the same
CPU0**; empty compiler memory barriers prevent reordering across ownership transfer.
C1 never accesses this mailbox. Host thread tests use C11 atomic flag words to give
publication/readback explicit release/acquire ordering under the C memory model.
Their payload has the same exclusive ownership rules. ThreadSanitizer passes;
its compiler warns that standalone atomic fences are not modeled, but the tested
flag operations themselves are sequentially consistent atomics. This does not
establish AC79 cache or bus correctness.

CPU2 information is copied exclusively from T2's **C0-owned last joined receipt**,
not its live C1 mailbox, stack or fault record. The existing csync/DONE/csync and
C0 WAIT reconciliation remain untouched. After timeout/fallback, invalid receipt
flags stay invalid and the old stack record is not presented as a fresh result.
T1 and ownership fields are read at their serialized CPU0 boundary.

CPU0 watermark states are copied in the foreground, in the same context that
owns their bounded scans; they cannot be interrupted by another writer of those
states. These have the foreground `taken_ms` timestamp, while the IRQ bundle has
its own publication `ms`. The view is a coherent collection of those two owned
records, not a simultaneous whole-machine sample.

## Physical HOME interpretation

Press HOME using the existing navigation. Its normal tap cycles are unchanged.
The diagnostic view replaces only HOME in this engineering profile; leaving HOME
retains normal controls and does not restart T1. Menus, confirmation dialogs,
count-in, layers, screen-off and recovery countdown retain their normal priority.
Knobs/keys retain their existing musical meanings; the readout adds no edits.
Avoid turning controls during a deterministic controlled-caller test.

Three pages rotate automatically every **6s** and refresh at most **2Hz** (except
one immediate redraw on entry/return from an overlay). Existing AF_S15-pixel font,
14 rows at16-pixel pitch, 224-pixel canvas width on the native240x240 display. No
new graphics assets, font rasterization, history arrays or UI parameter IDs.
The committed image is **host fixtures**, including adversarial maximum values,
not physical FM1 measurements. Raw capture hashes are in the results JSON.

**All pages:** SNAPSHOT WAIT means no received packet; FRESH means publication age
<=1000ms; STALE VALUES means last-known data. AGE ms is packet age, not execution
latency. A fresh packet is not proof of CPU2 progress or a recent complete stack
sweep. Compare jobs/completions over successive reads to establish progress.
The clock arithmetic assumes less than one full uint32 millisecond wrap between
observations. Serial saturation cannot prevent a new packet being consumed.

**1/3 STATE:**

- T1 TEST: N/A if absent; INCOMPLETE until actual completion; FAIL for failed
  checks/abort; PASS only for completed DONE with no failures. A stale test status
  says STALE. This is a lifecycle test result, not a hardware safety qualification.
- PHASE is the existing numeric T1 phase: 0WAIT,1ACTIVATE,2SHARED,3PLAY,4STOP,
  5LIVE_OFF,6LAST_OFF,7FIRST_EXIT,8REACTIVATE,9DRAIN_START,10DRAIN_HOLD,11EXIT,
  12ABORT,13DONE. T3 compile-checks that DONE/ABORT mapping.
- DONE/SEEN MASK: Y/N and the **existing latched** ownership-seen mask. Bits1/2/4
  represent OFF/OWNED/DRAIN; mask7 records all three. Brief phases can fall between
  screen updates, so do not require photographing every live transition.
- OWNERSHIP is current OFF/OWNED/DRAIN, N/A or STALE, never inferred from cached ENV.
- C0 is CPU0; C1 is the second hardware CPU (CPU2). Stack values are observed bytes
  only. N/A means absent/untrusted receipt; PENDING means no complete sweep;
  INVALID means watermark/receipt invalidity. A legitimate measured zero is shown
  only after a complete valid sweep. High-water is historical and can lag by the
  inherited bounded scan period; exact last-sweep time is unavailable.
- WM FAULT means **measurement invalidity**: T2 bounds/exhaustion/guard-marker or
  receipt validation, not proof of a physical guard trip. NONE SEEN is not stack
  safety certification. An incomplete collection remains PENDING/N/A.
- GUARD FAULT is **UNAVAILABLE**. The existing fatal record can be written by C1
  asynchronously and does not provide a safe live multi-field publication. T3
  deliberately does not read it. Authoritative physical guard fault telemetry
  requires separate qualification; T3 does not manufacture a zero fault count.

**2/3 IRQ:**

- C IRQ MAX ticks/us is T2's maximum **inclusive measured C interval**. Microseconds
  are floored by24; ticks are authoritative. It includes nested execution within
  the measured interval, but excludes wrappers and T3 publication afterward.
- DEADLINE remains the existing128x544=69632 ticks (~2901.333us) for the actual
  configured I2S divider. No sample-rate/buffer configuration changes.
- FULL BOUND stays INVALID and FULL ticks N/A in this checkpoint: calibration
  starts0 and T3 has no setter. A future valid calibration flag would expose its
  bound; observed maxima or arbitrary margins cannot justify setting that flag.
  Any future bound must include T3's worst-case omitted publication work and all
  applicable outside-interval preemption, timestamp and architectural uncertainty.
- IRQ STATUS preserves T2 rules: measured overrun FAIL regardless of calibration;
  otherwise UNQUALIFIED without a valid bound, PASS only below a valid bound,
  INCONCLUSIVE when that bound reaches the deadline while measurement does not.
- Measured overruns, samples and existing narrower TIMER5 nested accumulator are
  copied without alteration. Auxiliary-only IRQ samples are not rendered halves.
- LATENESS is UNAVAILABLE; execution time is not IRQ scheduling lateness.
- C1 RECEIPT MATCHED describes T2's last matched join, not a new job on every
  snapshot. STALE/NONE or N/A must not be interpreted as measured stack success.

**3/3 CPU2:** ON/OFF/GAVE UP plus actual submitted jobs, matched completions,
waits, poll count/max wait, fallbacks, timeouts, bad jobs, receipt errors and the
existing job-budget overrun count. Values unavailable before C1 starts are N/A.
A maximum32-bit value has a `+` suffix; counters retain their existing saturation.
Read the last matched receipt with its validity flag; do not infer CPU2 health
solely from ON or a fresh CPU0 snapshot.

## Fresh qualification and costs

See the committed machine-readable report for source/header hashes, compiler,
actual commands/log recipes, all96 PCM/state pairs and15 framebuffer hashes.

- Strict ASan/UBSan: **100000** concurrently published packets, deterministic
  replay; invalid flags, partial publication, stalled requests, age wrap, maximum
  formatting, T1 PASS/FAIL/DRAIN/incomplete, invalid/stale C1 watermarks.
- ThreadSanitizer: **PASS**, no reported races (host atomic flag adaptation only).
- Actual production capture/foreground source: **100000** bounded transfers,
  source-field identity, backpressure and serial saturation under strict sanitizers.
- Actual `audio.c` IRQ hook: strict sanitized test proves capture follows the T2
  update, unread packets cannot be overwritten, measured FAIL becomes visible
  without calibration, and inherited output/exclusive metrics are unchanged.
- Native UI: **15**240x240 captures; all210 text rows fit actual font widths and
  display bounds; refresh throttling, real HOME dispatch, navigation and normal
  notice/input-timer decay pass. Pixel fixtures are not a physical readability test.
- **16** active T3/T1/CPU2 cases match fresh T1 PCM/state/completion signatures,
  including all four modes, normal/prefix fallback and two split policies. The
  diagnostic C1 fields in that integration shim are C0 host stubs; actual allocator/
  DSP jobs run, while the separate T2 HAL tests cover receipt publication. Neither
  substitutes for hardware cache/visibility qualification.
- Fresh T1:18412832 caller checks,738596 lifecycle checks,112 CPU2 cases repeated
  twice, plus strict helper/wet-tail/refusal identities. Fresh T2:16258904 strict
  measurement checks,10 HAL thread runs, actual IRQ test and96 exact PCM/state
  comparisons. Real-render tests retain only their existing signed-overflow/shift
  sanitizer exclusions; new measurement/capture tests have none.
- Actual register-access validator PASS, unchanged rules. Default-off UI executable
  .text/.rodata/.data bytes and BSS sizes match the parent. Complete native firmware
  code-generation text matches with T2=0 **and** T2=1 while T3=0, removing only
  source-line comments. No new host failure; unrelated historical full-suite tests
  were not repaired or treated as fresh successes.

Explicit state:204-byte packet;212-byte mailbox;252-byte foreground view;8-byte UI
refresh state = **472 new bytes**, plus actual linker padding. No new pool or
per-grain/track storage. The UI native probe's changes are +3054B text,+672B rodata,
0 data,+392B BSS. This probe includes existing host UI/measurement fixtures and
can eliminate unused producer storage; it is **not** whole-firmware or target RAM.
The explicit declaration total is the appropriate candidate-state estimate.

Saved native timings: actual capture/foreground fixture22.010ns per pair;
1000 HOME calls at500ms logical intervals averaged239.491us versus52.604us with
T3 off. At2Hz this is roughly0.479ms/s native UI time, not an FM1 deadline budget.
Existing normal HOME caching differs from the numerical redraw. Fixed IRQ-tail
copy cost is outside T2's sampled interval. There is no per-sample processing.
Worst source work: one readiness check each IRQ, at most one204-byte publication
per outstanding request, one transfer/foreground poll per500ms and14 text rows
per refresh. No audio-path stack scan, retry, logging or formatting.

Supplementary complete C-profile **native compiler** frame reports: IRQ192B,
C1 main48B, fm1_cstart272B and ui_draw_page240B in both parent and T3. Helpers may
be inlined and call chains differ: these are not stack high-water measurements or
pi32v2 ABI costs. Reproduce using `cc -Os -S -fstack-usage`, normal include paths,
T2=1, C/T1 private gates, and T3=0/1. Do not execute/assemble that emitted target-
inline-assembly text using the host compiler.

## Startup review and remaining T4 evidence

No CRT, linker, guard or CPU2 HAL implementation changes. Source ordering remains:
CLI/new C0 stack pointers; early register-only C1 halt returns; C0 marking loops
exclude both256-byte guard bands with no live application C frames; C startup holds
C1 again, initializes memory and copies RAM/C1 text; C1 user marking occurs while
held, supervisor top is checked before additional marking, records reset before
launch; only then ROM/entry/ALIVE handshake; audio/timers start afterward. T3 BSS
flags are initialized before any consumer or producer executes. CPU2 marks must
not be refreshed while that core runs. The baseline disassembly supports ordering,
not physical halt effectiveness or stack safety.

T4 requirements, **not implemented here**: actual T3 target link/headroom/package
and warning review; verify retained C1/RAM checks and unchanged disabled target
binary; physical CPU2 halt/launch/visibility; both stack sweeps/guard handling and
bounded screen performance under dense four-track load; complete IRQ omitted-
overhead proof including this publication path; independent lateness mechanism
if needed; reliable crash/guard publication; fallback/overload and reset tests.
Display fills/blits may flicker or consume bus bandwidth; native pixels/timing
cannot qualify physical readability or audio deadlines.

Accepted **parent T2.1** reference only: app568272/581564, margin13292;
RAM51304/73728; pool333096/368640; package610090; SHA256
`1d465e5cfbdd5f99c1c72df4179b721c8c305649c83d91300d1b6bd91bec2cd6`.
The parent reported five existing compiler warnings; T3 target warnings are not measured.
The JieLi toolchain is unavailable locally. No new T3 target sizes/package, physical
stack safety, complete IRQ timing, scheduling lateness or real-time fit is claimed.

## Reproduction

Use the existing pinned engine and identical generated host headers in clean F1,
T1 and T2.1 oracle trees. Output directories must be new and outside source:

```bash
python3 tests/run_grainstorm_t1.py --baseline-tree /workspace/work/grainstorm-t1-base --out /tmp/t3-t1-fresh
python3 tests/run_grainstorm_t2.py --parent-tree /workspace/work/grainstorm-controlled-t1 --t1-results /tmp/t3-t1-fresh --out /tmp/t3-t2-fresh
python3 tests/run_grainstorm_t3.py --parent-tree /workspace/work/grainstorm-controlled-t2-fix --t2-results /tmp/t3-t2-fresh --out /tmp/t3-fresh
```

## Exact C OTA0 build commands: T3 off and on

Use the supported existing Codespaces toolchain/SDK. No host substitute, installer
or flashing command. Both builds retain T2=1 and all C/T1 flags; only T3 differs.
T3-off should match the accepted **T2.1-enabled** control, not the T1 image.

```bash
set -euo pipefail
cd /workspaces/coffee-grains-preview
git fetch origin test/grainstorm-controlled-t3
T3_SHA=$(git rev-parse FETCH_HEAD)
# Compare with the exact published checkpoint SHA supplied in the handoff.
test "$(git rev-parse "$T3_SHA^")" = b550552a04a639b5389a12fb2b5ff6a814cc9774
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
for T3_PROFILE in 0 1; do
  BUILD_TREE="/workspaces/grainstorm-t3-c-ota0-${T3_PROFILE}"
  git worktree add --detach "$BUILD_TREE" "$T3_SHA"
  cd "$BUILD_TREE"
  git submodule update --init --recursive
  test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
  test -z "$(git status --porcelain)"
  for v in ${!FELUCCA_@}; do unset "$v"; done
  export FELUCCA_SIZE=1 FELUCCA_SLICE=0 FELUCCA_ICONS=0 FELUCCA_CDC=0
  export FELUCCA_UAC=0 FELUCCA_CPU2=1 FELUCCA_OTA=0 FELUCCA_FLASH=1
  export FELUCCA_FACTORY_22K=1 FELUCCA_BOOT_ART=1 FELUCCA_HOME_ART=1
  export FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3="$T3_PROFILE"
  python3 - <<'PY' 2>&1 | tee target-t3-c-ota0.log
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
assert b.T2=='1' and b.T3==os.environ['FELUCCA_TARGET_T3']
print('SOURCE',subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip(),flush=True)
print('T2',b.T2,'T3',b.T3,flags,flush=True)
b.CFLAGS += [f'-D{k}={v}' for k,v in flags.items()]
raise SystemExit(b.main())
PY
  sha256sum build/felucca.bin build/felucca.fwsc build/felucca.elf > SHA256SUMS-t3.txt
  "$JIELI_TOOLCHAIN/common/bin/size" -A build/felucca.elf > sections-t3.txt
  "$JIELI_TOOLCHAIN/common/bin/nm" -n -S build/felucca.elf > symbols-t3.txt
  "$JIELI_TOOLCHAIN/common/bin/objdump" -d build/felucca.elf > disassembly-t3.txt
  cd /workspaces/coffee-grains-preview
done
```

Before any separately approved installation: compatible complete off-device data
backup, known-good rollback package/checksum, correct FM1 identity, stable power,
and verified FM-1-transporter recovery path (`BUILDING.md`). OTA0 lacks normal
editor/updater services; no in-app rollback guarantee. Firmware rollback does not
make saved-format downgrade safe. Preserve the accepted parent package unchanged.
For a later approved measurement session, enable the existing second-core setting
and reboot if required: source launches it at boot, not via a T3 control. ON alone
does not qualify it. First observe T1 without unrelated held notes/sequencer input;
then separately approved four-track/resonance/reverse/PAN/V-SPRD traffic tests.
A blocked/incomplete caller can be intentional preservation of unrelated owners.

## Preservation and decision

The original24-file manifest remains unavailable: no claim to verifying it. The
isolated work does not transplant suspended LFO2 or other dirty files. H13 HEAD,
status, index SHA and diff SHA match the saved fingerprint; parent/oracle trees
remain clean. No production activation, T4 implementation, ALPHA, merge, flash,
release, partition change or unrelated optimization.

GO: independently host-qualified, default-off T3 checkpoint and target compilation.
NO-GO: T3 target fit/physical stack/complete deadline/guard safety claims until
qualified separately; production GRAINSTORM remains NO-GO.
