# Controlled target T1 — activation caller only

## Source and isolation

Baseline `057293944e33a33e0074828158b224fab020e8be`, fetched from
`Auberg1ne/Felucca:test/fm1-grainstorm-foundation-f1`. Engine dependency verified
at `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Implementation branch `test/grainstorm-controlled-t1` in
`/workspace/work/grainstorm-controlled-t1`, using a separate bare repository at
`/workspace/grainstorm-t1.git`. No existing checkout or its refs/index were used
for development. The lost candidate and its historical counts are not evidence
for this implementation. All results below come from fresh compilation/runs.

The original24-file protected SHA256 manifest is unavailable in this environment.
The canonical hash alone cannot verify those files. No claim of24 verified original
fingerprints is made. The accessible unrelated H13 worktree was clean at
`53f73d223c633c5a40ec0a0ceb7a0f4b7e116609`; HEAD, full status, index bytes and
working-tree diff are fingerprinted before/after. It remains unchanged.

## Implementation and lifecycle contract

`FELUCCA_GRAINSTORM_T1` defaults0. Enabling it requires the existing C lifecycle,
owned release, owned input, staged input, shadow and reliable-mirror gates.
Normal firmware does not activate this caller. The explicit test build runs one
boot-time script after8192 control blocks (about5.94s with CTL32/FS44100). There
is no UI, protocol, timer, instrumentation, logging or general event-generation
interface. A volatile private result record is not a concurrent control mailbox.

`fx.c::mix_block` calls `t1_before`, existing `OW_POLL`, then `t1_after` after the
existing CPU2 wait/fallback and `VL_RECONCILE/OL_RECONCILE`. No T1 work executes
on C1. Both entries require an idle control packet; after-poll validation also
waits for queued commands to be consumed. No asynchronous main-loop caller or
unjoined completion reader was added.

Script flow:

1. Request activation once. The existing pure quiescence predicate rejects held
   legacy keys/MIDI, running transport, pending ownership and unsupported setups.
   Rejection does not adopt/clear notes; it records failure and finishes.
2. Admit synthetic logical LIVE (`IO_MIDI`, channel0/key60), SEQ
   (`IO_SEQ`, channel255/key60) and STORM (channel255/key1) on track0/pitch60.
   Full tickets come from actual `ol_prepare`; dispatch uses actual allocator and
   owner-aware release functions. These are **not actual wire-MIDI packets or
   sequencer steps**. Existing MIDI/SEQ paths are independently regression-tested.
3. Check one shared acoustic group with three eligible owners; hold2048 blocks
   (about1.49s), release SEQ while LIVE/STORM survive, then re-admit SEQ.
4. Request STORM STOP(mask1), check LIVE/SEQ survive; release LIVE and check SEQ;
   release SEQ and check pitch60 is no longer gated. Wait for the acoustic tail,
   then request deactivation once. Do not retry cancellation on every DRAIN block.
5. After safe OFF, activate a second session. Admit LIVE/STORM; deactivate while
   LIVE is held. Check DRAIN for32 blocks, closed new admission, surviving LIVE
   and cancelled STORM. Release the matching LIVE ticket; wait for safe OFF.
6. Require observed OFF/OWNED/DRAIN bits7 and report completion. Do not rewind any
   generation, revision, request serial, RNG or downstream effect history.

The script refuses to replace an already-present matching input identity.
Cleanup validates its saved full ticket before emitting an off. A same-identity
replacement or independently held owner is never released by the old ticket.
An independent same-pitch owner can make the final-owner assertion fail; this is
reported interference, not permission to mute that owner to pass the test.

Failures perform matching-ticket cleanup and request the existing deactivation.
Unrelated accepted LIVE/SEQ owners remain in DRAIN until their own release.
Session-wide deactivation intentionally cancels all STORM per the F1 contract;
only the earlier STORM STOP(mask1) promises other-track STORM preservation.
No panic, timeout kill, effect clearing or ownership repair is used. Phases have
a32768-control-block progress bound. Abort retries are bounded64 blocks; if DRAIN
persists, normal OW_POLL continues independently and accepted releases remain
available. A busy packet defers work without entering it. Every invocation is
bounded; there is no busy-wait drain inside the audio callback.

The result record contains three full tickets, block/phase counters, checks,
failures, observed-state bits, done and phase. PASS means done1, failures0,
seen7, phaseT1_DONE. It does not mean FM1 timing/stack/hardware qualification.
No HOME/CDC/SysEx readout is supplied in T1. Inspecting target results requires a
separately qualified method; no debugger-write activation recipe is offered.

## Scope and compatibility

Capacities remain96 requests/288 components/32 groups; all identity and revision
validation is unchanged. No engine_t ABI, DSP, samples, parameters, modulation,
cached ENV semantics, UI, serialization, editor or storage change. All four
personalities and positive-C functionality remain. No heap, extra sample reader,
extra RNG call or extra grain pool is introduced: intentional test notes use the
existing scheduler/allocation path. They naturally produce sound and advance its
ordinary runtime state when the test gate is enabled.

Fixed-mode four-GRAIN sessions and the F1 ARP/HOLD/chain/count-in restrictions
remain. The caller does not edit a saved project to make activation pass. Source
material, envelopes, steals or user interference can cause a failed assertion;
use a controlled project, low listening level and no live input during the script.
Same-pitch independent acoustic envelopes are not promised or required.

## Fresh qualification and recipes

The committed `docs/qualification/grainstorm-t1-results.json` records actual
compiler identity, source/header SHA256, repeated outputs,112 CPU2 case results,
legacy signatures and native section sizes/hashes. Test commands and full logs
are emitted into the chosen external output directory. No lost result is reused.

Prepare a clean F1 baseline worktree and initialize both engine checkouts. Generate
headers in the candidate using the pinned source's existing generator, without
target compilation or SDK provisioning:

```bash
git worktree add --detach ../grainstorm-t1-baseline 057293944e33a33e0074828158b224fab020e8be
git -C ../grainstorm-t1-baseline submodule update --init --recursive
python3 - <<'PY'
import importlib.util
s=importlib.util.spec_from_file_location('b','tools/build.py')
b=importlib.util.module_from_spec(s);s.loader.exec_module(b);b.generate()
PY
python3 tests/run_grainstorm_t1.py \
  --baseline-tree ../grainstorm-t1-baseline --out /tmp/grainstorm-t1-fresh
```

Pillow/fontTools are existing generator prerequisites. The runner uses identical
generated inputs for F1/candidate comparisons and records their hashes. Here the
normal host generator produced full-rate samples; target22k input generation is
separate. New host signatures are not required to equal historical signatures
from another generated profile. Exact same-input F1/candidate equality is required.

Fresh coverage: actual allocator in all four voice modes; shared ownership,
independent cancellations, other-track STORM retention on scoped STOP, real MIDI
held during DRAIN, same-pitch independent ownership, stale script tickets,
wet ROOM residue after OFF, activation-refusal snapshot, and busy-packet deferral.
112 CPU2 configurations are each repeated: four modes × four normal/failure models
× seven split policies. They require nonzero audio, valid joined binding/generation,
no unreconciled publication and observed completion/fallback. A subsequent four-track
dense render exercises all personalities/positive C. CPU2 cases shorten only the
test hold to32 blocks; the main caller suite uses the actual2048-block default.
Failure models retain existing hold-before-fallback semantics; deterministic output
per failure model is not PCM identity to a successful job.

Strict no-render controls use ASan/UBSan without exclusions. Real-render tests
retain the F1 historical signed-integer-overflow/shift exclusions in old DSP; no
new exclusions, skipped assertions or regenerated goldens. Legacy off and compiled
infrastructure comparisons require exact deterministic PCM/state against F1.
Native off/infrastructure .text/.rodata/.data bytes and .bss size must match F1.
The existing738596-check lifecycle and paired rejected-event/wet-tail gates run
fresh with the caller disabled. No full historical suite is represented as green:
known F1 ratchet/seq155/motion/diagnostic-MIDI failures remain outside this slice,
unchanged and uncorrected.

Final fresh results (GCC14.2, identical recorded generated headers):

| Gate | Result |
|---|---|
| Actual T1 caller, repeated |18412832 checks; all four modes and interference cases pass |
| Strict T1 no-render controls |5 checks, no sanitizer exclusions |
| Existing lifecycle, repeated |738596 checks, PCM/state `282aac21696b60fe` |
| T1 CPU2 |112 cases, each repeated; nonzero audio and completion/fallback invariants pass |
| F1/candidate ordinary off |Exact PCM/state `2e81f32364e1c6c2` |
| F1/candidate infrastructure, caller off |Exact same signature |
| Rejected request versus omitted request |Exact `772e7cb8186efa35` |
| Continuing OWNED versus safe OFF wet tail |Exact `a4de25836cee7cd8`,326 nonzero samples; ROOM `f84450ec035894c9` |
| Native disabled .text/.rodata/.data |Exact bytes and sizes against F1, both profiles |
| Native disabled BSS |Exact size against F1, both profiles |

Native GCC -O2 enabled-caller footprint over compiled C infrastructure: .text
+3136B, .rodata +64B, .data0, BSS +64B. The result record is56 bytes; linked
padding accounts for the native BSS difference. No production structure, grain/
track state or engine-memory reservation grows. Native individual stack frames:
mix_block192→208, t1_before32, t1_on48, t1_off32 bytes. These are compiler frame
reports, not high-water, whole-call-chain costs or target ABI measurements. The
native fixture strips compiler attributes as its standard harness does; T1 adds
no compiler attributes, so it remains a matched comparison. Enabled code-size
probes are footprint measurements, not active-session latency benchmarks.

The inactive compiled test caller performs two bounded entry checks per control
block after completion; an active phase may dispatch up to three notes, using the
existing bounded96/288/32 machinery. There is no per-sample T1 processing. No host
timing or target CPU deadline is claimed.

## Target build and remaining gates

Use the supported existing JieLi toolchain/SDK, a fresh detached checkout of the
published T1 commit, and the engine pin above. Preserve the C OTA0 engineering
flags: SIZE1 SLICE0 ICONS0 CDC0 UAC0 CPU2=1 OTA0 FLASH1 FACTORY_22K1
BOOT_ART1 HOME_ART1. Do not use a host compiler as a target substitute.
Private gates must be appended to the unchanged imported builder's CFLAGS, since
the builder does not forward arbitrary environment feature names:

```bash
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
for v in ${!FELUCCA_@}; do unset "$v"; done
export FELUCCA_SIZE=1 FELUCCA_SLICE=0 FELUCCA_ICONS=0 FELUCCA_CDC=0
export FELUCCA_UAC=0 FELUCCA_CPU2=1 FELUCCA_OTA=0 FELUCCA_FLASH=1
export FELUCCA_FACTORY_22K=1 FELUCCA_BOOT_ART=1 FELUCCA_HOME_ART=1
set -o pipefail
python3 - <<'PY' 2>&1 | tee target-t1.log
import importlib.util,os,hashlib
s=importlib.util.spec_from_file_location('b','tools/build.py')
b=importlib.util.module_from_spec(s);s.loader.exec_module(b)
b.fm1pkg_make.SDK=b.Path(os.environ['AC79_SDK'])
for n,h in b.SDK_SHA256.items():
    assert hashlib.sha256(b.fm1pkg_make.sdk_file(n)).hexdigest()==h,n
flags={'FELUCCA_VOICE_LIFECYCLE':1,'FELUCCA_OWNERSHIP_SHADOW':1,
 'FELUCCA_STAGED_INPUT':1,'FELUCCA_OWNED_INPUT_TEST':1,
 'FELUCCA_OWNED_RELEASE_TEST':1,'FELUCCA_OWNERSHIP_LIFECYCLE_TEST':1,
 'FELUCCA_INPUT_OBSERVER':0,'FELUCCA_VOICE_OBSERVER':0,'FELUCCA_GRAINSTORM_T1':1}
print(flags,flush=True);b.CFLAGS += [f'-D{k}={v}' for k,v in flags.items()]
raise SystemExit(b.main())
PY
```

The supported target compiler is unavailable on this executor; no T1 target build,
package or target resource/timing claim is made. Measured F1 C OTA0 reference was
566032B application,50952/73728B static RAM,333096/368640B pool; remaining application
slot15532B is not a guarantee of T1 fit. OTA1 optimization remains suspended.
Require actual target link/regions/package integrity and warning review before any
installation decision. CPU2 must be actually running, not merely compiled in, to
qualify its hardware path. No stack, timing telemetry or on-device readout is
implemented; their qualification belongs outside T1 and is not authorized here.

Backup and recovery remain mandatory before a separately approved hardware test:
keep known-good rollback firmware/checksum and a compatible complete project/preset
backup off-device. Verify recovery with the existing BUILDING.md/FM-1-transporter
workflow. OTA0 excludes normal editor/updater services, so do not promise normal
updater rollback from this app. Do not install or run the installer as part of T1.
Older firmware can destroy newer saved formats; firmware rollback is not data
downgrade. Use only a compatible restore path. No factory reset or partition change.

GO: qualified caller checkpoint and controlled target build preparation.
NO-GO: production activation, hardware performance claims, unapproved installation,
ALPHA, stack/timing/readout work or T2. Stop after T1.
