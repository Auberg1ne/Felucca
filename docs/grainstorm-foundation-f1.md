# FOUNDATION F1: diagnostic work accounting separation

Parent: `288b87edb42bbe76c9af4da0219318c21a118d01`; isolated branch
`perf/grainstorm-foundation-f1`, worktree `/workspace/work/grainstorm-foundation-f1`.
No production activation or target caller is introduced.

## Accepted change and target justification

Only production function changed: `ownership_shadow.h::ol_loop`. Saturating
work-visit increments run only when either existing `FELUCCA_INPUT_OBSERVER` or
`FELUCCA_VOICE_OBSERVER` is enabled. No new build flag is introduced. B/C have
both off; diagnostic profile D retains the original accounting. The counter field
and every structure/layout/capacity remain unchanged. Without diagnostics, a fresh
counter stays zero; an existing value is left untouched, not reset. No ownership,
admission, release, health or lifecycle predicate reads this counter.

The uploaded actual pi32v2 evidence has counter loads, saturation tests and stores
retained inside repeated scans: e.g. C `ol_free`, `ol_find`, `ol_prepare`,
`ol_reconcile`/component traversal. This is demonstrated executable work with no
acoustic/ownership authority. Omitting that accounting is justified without
changing scan ordering, identity validation, bounds or allocator decisions.

Actual target source evidence remains frozen in
`/workspace/artifacts/foundation-target-evidence-audit/`: B→C executable input
growth5800 bytes, image5808, rodata unchanged. Those numbers describe the parent,
not F1 savings. No supported target compiler is installed here; no F1 target
savings, fit or timing qualification is claimed.

## Rejected outlining experiment

Experimentally outlined `ow_poll`, `or_before_on` and `or_before_off`. All affected
semantics tests passed, but Linux GCC14.2 -O2 with attributes preserved grew text
224 bytes, added call boundaries and increased potential stack nesting. Therefore
all three annotations were removed. The final patch changes none of those functions
and introduces no IRQ outlining calls or additional outlining stack cost.

Important harness discovery: tests/hostsim.c deliberately strips `__attribute__`.
Unmodified host compatibility runs therefore cannot measure noinline effects.
The independent resource probe used baseline/candidate overlays changing only that
host fixture line, preserving Linux compiler attributes in both builds. No shipping
test/firmware file was altered to construct those external overlays. Ordinary
compatibility results and attribute-preserving measurements are reported separately.

## Deferred changes

`ol_decide` is retained at160 target bytes, but removing its observable shadow
recommendation needs a separate diagnostic contract and tests; no removal here.
Keep its mask/revision, all safety counters, fault/gap bits and full64-bit identities.
No change to `vl_result_t`, pending snapshots, return ABI, chord expansion,
validation factoring or minsize policy is justified by this bounded pass alone.
No reduced96/288/32 capacity, heap, DSP, ENV, matrix, LFO2, UI, persistence or
protocol change. Original frozen and protected worktrees remain untouched.

## Fresh qualification and reproduction

Use the same frozen host generated headers as the parent. Do not regenerate PCM
goldens. New driver preserves command lines, logs, deterministic repeats and
baseline comparisons in a new external output directory:

```sh
python3 tests/run_foundation_f1.py \
  --baseline-tree /workspace/work/grainstorm-g2a-observers \
  --out /tmp/foundation-f1-next
python3 tests/run_ownership_lifecycle.py \
  --reference-tree /tmp/g2a-lifecycle/reference \
  --out /tmp/foundation-f1-next-lifecycle
```

The latter reference is an archived `af462cb` tree as required by its existing
provenance checks, not a dirty LFO2 tree. The baseline for the new F1 comparisons
is clean288b87e. The pure metadata test includes actual headers and reuses the
unchanged287168-check /1000-replay lifecycle/capacity suite in all four diagnostic
flag combinations, plus three direct counter/saturation/noninterference assertions
per combination. Strict ASan/UBSan has no exclusions there. Observer-disabled
reported pool visits intentionally become0; enabled measured maximum remains388.
This changes accounting only, not the underlying loop bounds.

Fresh final lifecycle738596, strict51,112 repeated CPU2 mode/failure/split cases;
exact rejected activation `772e7cb8186efa35`, wet tail `a4de25836cee7cd8`,
326 nonzero samples; ROOM `f84450ec035894c9`; legacy off/unused
`758235bfd95153c1`; full lifecycle PCM `aaaeb9ec1a8bb7b5`.
Parent/F1 ledger PCM/state `3335b26cd9cd9ad3`, admission457370 checks with refused
audio `28c31cf8df2ec325`, release887680 checks/PCM `e21fb37b9d193b33`, repeated exact.
Historical whole-render signed-integer-overflow/shift exclusions remain unchanged;
strict pure metadata/control gates use neither exclusion.

Frozen24 plus repeat/positive-C pass; matrix96 baseline pairs and8738 strict slew
checks pass; four intended smoothing comparisons preserve admission/RNG/load.
Envelope152924099, gate42069041, filter3553312 and WIN/NOR5804 pass. These
default-off gates were rerun during the rejected outlining experiment; final
counter code is likewise compiled out with ownership disabled. The final fresh
off binary section equality establishes their applicability; no golden weakened.
No new failure. Historical ratchet5, seq155_test2, motion30, diagnostic MIDI15
and shipping diagnostic build blockers remain outside this fix, unchanged.

## Host resources and target risk

Attribute-preserving native GCC14.2 -O2 -ffp-contract=off probes, same generated
inputs and exercised managed activation: render .text −320 bytes, input .text
−256 bytes; .rodata/.data/.bss deltas0. Default-off .text/.rodata/.data/.bss deltas0.
Different harness reachability gives different text totals; these reductions must
not be added together or called target flash savings.

Ledger5864, adapter192, stage72, mirror1680, lifecycle6 bytes remain; no grain/track
state, engine reservation, buffers or pool change. Final native frame sizes are
unchanged: mix_block272, trk_note_on240, trk_note_off256, ol_prepare112,
ol_reconcile96, ol_remove80 bytes. These are individual host .su frames, not
call-chain high-water or target stack measurements. Final F1 adds no call and
removes only accounting operations when diagnostics are off.

Sequential host medians, after compilation completed: seven render runs and15
event/cleanup runs, identical rendered/output-state signatures:

| Probe | Parent | F1 |
|---|---:|---:|
| One-track ns/frame |83.176|81.894|
| Four-track ns/frame |212.844|211.265|
| Note-event ns |626.202|611.896|
|96-note CC123 ns |30446|30316|

These small changes include host noise; do not extrapolate speedups to FM1.
Timing samples and exact executable section records are preserved with the F1
external review evidence. Host timing is not FM1 callback/deadline qualification.
Target savings remain unknown; expect removal of the demonstrated counter work,
not recovery of the whole5.8KB lifecycle increment or a guaranteed OTA1 fit.

## Exact supported target rebuild recipe

Use separate clean detached worktrees of the final F1 commit for each combination.
Do not rebuild on the frozen MOD119 or protected development tree. The local
commit must first be transferred separately; no push is authorized by F1.

```bash
set -euo pipefail
# In an existing clone containing the reviewed F1 commit:
F1_SHA=REPLACE_WITH_REPORTED_F1_COMMIT
F1_PROFILE=B       # B or C
F1_OTA=0           # 0 or 1
case "$F1_PROFILE/$F1_OTA" in B/0|B/1|C/0|C/1) ;; *) exit 2;; esac
F1_TREE="../foundation-f1-${F1_PROFILE}-ota${F1_OTA}"
test ! -e "$F1_TREE"
git worktree add --detach "$F1_TREE" "$F1_SHA"
cd "$F1_TREE"
git submodule update --init --recursive
test "$(git rev-parse HEAD)" = "$F1_SHA"
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
test -z "$(git status --porcelain)"
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
test -x "$JIELI_TOOLCHAIN/pi32v2/bin/clang"
test -f "$AC79_SDK/cpu/wl82/tools/uboot.boot"
for F1_VAR in ${!FELUCCA_@}; do unset "$F1_VAR"; done
export FELUCCA_SIZE=1 FELUCCA_SLICE=0 FELUCCA_ICONS=0 FELUCCA_CDC=0
export FELUCCA_UAC=0 FELUCCA_CPU2=1 FELUCCA_FLASH=1 FELUCCA_OTA="$F1_OTA"
export FELUCCA_FACTORY_22K=1 FELUCCA_BOOT_ART=1 FELUCCA_HOME_ART=1
export F1_PROFILE
python3 - <<'PY' 2>&1 | tee target-build.log
import importlib.util, os, hashlib
p=os.environ['F1_PROFILE']; assert p in ('B','C')
s=importlib.util.spec_from_file_location('b','tools/build.py')
b=importlib.util.module_from_spec(s);s.loader.exec_module(b)
b.fm1pkg_make.SDK=b.Path(os.environ['AC79_SDK'])
for name,expected in b.SDK_SHA256.items():
    assert hashlib.sha256(b.fm1pkg_make.sdk_file(name)).hexdigest()==expected,name
flags={'FELUCCA_VOICE_LIFECYCLE':1,'FELUCCA_OWNERSHIP_SHADOW':1,
 'FELUCCA_STAGED_INPUT':1,'FELUCCA_OWNED_INPUT_TEST':1,
 'FELUCCA_OWNED_RELEASE_TEST':1,'FELUCCA_OWNERSHIP_LIFECYCLE_TEST':int(p=='C'),
 'FELUCCA_INPUT_OBSERVER':0,'FELUCCA_VOICE_OBSERVER':0}
print('F1 configuration',flags,flush=True)
b.CFLAGS += [f'-D{k}={v}' for k,v in flags.items()]
raise SystemExit(b.main())
PY
```

The builder does not forward these private feature names from the environment;
this uses its unchanged documented import/CFLAGS route. Do not use the compact
wrapper for OTA1 because it forces OTA0. Preserve failed logs and objects too;
compare symbol/section reports and warnings against the uploaded parent profiles.
For successful builds retain .elf/.bin/.fwsc, SHA256 and actual RAM/POOL margins.
Compile-only B/C still lack the approved active target caller. Do not infer runtime
ownership retention, fit, stack or deadline from an inactive build. No toolchain
install, FM1 build, firmware package or hardware operation was performed here.
