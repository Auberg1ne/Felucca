# G2a optimized ledger finalization and owned-input transaction qualification

## Checkpoint

Accepted optimization/staged admission is committed locally as
`0d711bf3c3489991aa6e4d16aba38c2f613a70a3`, parent
`1ac20c8216f8d8f43166973e38e6b586bb933204`, on
`audit/grainstorm-g2a-observers`. Its12 files matched the accepted per-file manifest
before staging; the index contained only those12 files. No completed optimization
work was recreated. The new transaction changes described here remain uncommitted.

Engine submodule stays at `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Worktree: `/workspace/work/grainstorm-g2a-observers`.

## Test-controlled contract

`FELUCCA_OWNED_INPUT_TEST` defaults to0, requires `FELUCCA_STAGED_INPUT`, and exposes
only a private C0 test switch `ot_enabled`, initially0. No firmware/UI/protocol
operation enables it. Host tests set it explicitly in a fresh isolated fixture.
Normal production input remains the legacy path; no STORM event dispatch or
owner-aware production note-off was introduced. No activation/drain is implemented.

The proof is deliberately **logical preflight acceptance**, not a guarantee of
new acoustic voices. After accepted preflight, the existing allocator may share,
retarget, queue, steal, partially admit or refuse acoustically according to its
unchanged policy. There is no rollback guarantee after acoustic dispatch begins.
The requested preservation guarantee applies to rejected capacity/identity/fault
preflight, before physical replacement starts. Production activation must not
silently equate these different outcomes.

Integration points:

- `input_admission.h::ad_reserved`: side-effect-free reservation validation,
  factored from the existing prepare check. Validate full old ticket before
  physical mutation; during subsequent legacy OFF/ON replay, allow that known
  old logical ticket to have been retired normally.
- `input_admission.h::ot_ready`: checks acceptance, reservation serial/slots,
  old-ticket identity, complete relevant-track history, idle input context and
  bounded metadata headroom. Requires physical-input/ledger-ticket presence to
  agree at the keyboard/MIDI boundaries. Reject stale, faulted or nested plans.
- `midi_control.c::midi_note_event`: test gate before `midi_channel` initialization,
  repeated-note `midi_release`, expression/target bookkeeping and `midi_play`.
  `midi_event` remains the real MIDI parser/router entry used by tests.
- `seq.c::ot_key_press`: plan proposed root before changing `kb_note`, `kb_trk`,
  `kb_chord` or `kb_chn`. On acceptance only, release an existing keyboard press
  using its original track/data, then call the real `key_on`/chord/allocator path.
- `seq.c::keyboard_block`: test-gated musical-key branch calls this entry before
  metadata mutation, retaining the existing page/layer/wake classification.
  `kb_prev` still consumes the hardware edge; refusal does not retry each block.
  Nonmusical/layer paths and normal builds retain their legacy dispatch.

Already staged ACCEPT packets reuse their validated plan rather than opening a
nested stage in `key_on` or `midi_note_event`. `AD_END` closes the existing stage.
The new test switch is not a general permission to bypass planning: qualification
enters keyboard playback through `ot_key_press`/`keyboard_block`, not a direct
private `key_on` call. Production would require a closed entry API.

All mutation is C0-owned within a synchronous packet, with no concurrent input or
allocator mutation. No new C1 writes, mailboxes, memory barriers, decoder passes,
grains, sample reads, RNG draws or audio-sample loops exist. Existing completion
reconciliation remains after the existing CPU2 barrier. Target synchronization
and timing still need hardware qualification.

## Refusal and acceptance observations

Failed capacity preflight preserved the old logical ticket/expansion, acoustic
voices/envelopes, allocator/mirror data, pending queue, chord display/history,
MIDI ownership/channel state, keyboard root/track/chord metadata, grain RNG and
source state. No `IO_OFF`/allocator transaction was emitted: the input observer
stack/serial/event counters were unchanged. Tests hash all these states before
and after refusal. Only the diagnostic ledger work-visit counter is excluded;
preflight legitimately counts its scans. No identity, fault/gap, allocation or
acoustic field is excluded. The transaction result itself intentionally changes.

A rejected MIDI replacement and an omitted replacement produced identical next
8 blocks of PCM: hash `28c31cf8df2ec325`. This separately demonstrates a continuing
physical note, rather than merely unchanged logical metadata.

Additional tested boundaries:

- All4 voice modes ×3 priorities ×4 tracks with held same-pitch MIDI channels;
  failed MIDI and keyboard replacement leaves the old input intact.
- Real component exhaustion during one-note→four-note replacement; full96-request
  pool rejecting a new channel without even lazy channel initialization.
- Original-track and channel identity on accepted replacement and pedal-held
  repeated notes; another channel's logical ownership survives.
- Scanned keyboard press/refusal/release: after a refused repeat the old root,
  chord and track still determine release.
- Full24-entry MIDI chord history: repeated chord reclaims its own slot;
  old unchorded input retains legacy one-note fallback when no slot is free.
- Real partial UNISON group under shared decode/admission pressure.
- Actual four-entry pending queue, replacement, cancellation and replay; refused
  chord expansion preserves queued pitches and full pending tokens.
- Stale serial/reservation and reused logical slot/ticket; explicit abort;
  nested BUSY retains the bounded outer context until abort.
- Missing physical/logical correspondence, coverage gaps and exhausted IO,
  allocator or ledger revision metadata refuse before OFF.
- ARP root-input attribution stays distinct from generated ARP events.

A shared SEQ/STORM owner is still not a production release authority. Accepted
legacy release functions retain their known pitch-based limitations. No claim is
made that this test gate fixes cross-producer note-off semantics. That remains a
separate required implementation and qualification gate.

## Fresh qualification

Evidence: `/tmp/g2a-owned`. Reference is an archive of the new committed checkpoint,
not suspended LFO2 or dirty count126 sources. Reference identity is checked by the
new runner before builds. Reproduce into a new external directory:

```sh
python3 tests/run_owned_input_transaction.py \
  --reference-tree /tmp/g2a-owned/reference --out /tmp/g2a-owned-next
```

| Gate | Result |
|---|---|
| Final actual transaction suite |457370 checks; repeated process output exact |
| Strict new pre-dispatch rejection |Pass, no arithmetic sanitizer exclusions |
| Strict existing pure stage probe |91 checks, no arithmetic exclusions |
| Runtime-disabled parent/current allocator/pending/overlap |Exact PCM/state `3335b26cd9cd9ad3`, `28e9b1c3c7a3819c`, `1d597ff936959760` |
| Runtime-disabled canonical ownership |2486 event snapshots exact, repeated |
| Previous staged actual-input scenarios |Exact `7b54131d24dd81ee` |
| CPU2 |28 parent / test-compiled-disabled / test-enabled triplets exact |
| Frozen granular quality |24 frozen captures/repeat pass, positive-C effects preserved |
| Matrix |96 exact baseline pairs;8738 strict smoothing checks; active-state/admission/RNG/load comparisons pass |
| Filter/short envelope/gate |3553312 /152924099 /42069041 checks pass |
| WIN persistence/NOR |5804 checks pass |
| Bank ownership/C persistence/stable editor/C editor |26299 /109035 /2909 /2663 strict checks pass |
| Observer and ENV-history |All8 gates pass;12/12 ENV PCM exact |
| MIDI long-run drift |Pass |

Whole-render ASan/UBSan probes retain inherited signed-overflow/shift exclusions
in unrelated DSP. New pure tests have no exclusions. No existing assertions or
goldens were weakened. G1/G2a.3 and previous independent cancellation evidence are
reused; their implementations did not change.

`focused/results.json` records the initial398799-check transaction suite and the
parent/current/C1 comparisons. The final suite added pending/missing-ticket/
revision/reused-generation/nesting cases and was separately rebuilt/repeated as
`final-transaction`; its457370 checks supersede that initial suite count. Metadata
headroom/correspondence guards were refined during qualification. Final affected
cases were rerun; inactive-path broader results remain applicable because those
new readiness guards are not executed with the private switch off.

Inherited failures were freshly reproduced unchanged: ratchet5, SEQ1552, motion30,
diagnostic MIDI15. Existing shipping-test compile blockers `ANALOG_PRESETS` /
`PM_COUNT` and the LP-closing smoothing limitation remain. None was repaired.
During development, a snapshot initially included the diagnostic scan counter;
the final test excludes only that counter and independently verifies PCM.
An auxiliary `-O0` host attempt cannot eliminate target-only HAL assembly; supported
optimized host qualification was used. No unresolved new regression remains.

## Resources

Identical native x86-64 `cc -O2 -g -ffp-contract=off` fixtures. GNU size text is
aggregate text/read-only ELF content, not FM1 flash. Data stays16604 bytes.

| Profile | Text aggregate | BSS |
|---|---:|---:|
| Parent/current all new flags off |551087|306472 |
| Committed staged reference |569458|314376 |
| Current staged, transaction compiled out |569522|314376 |
| Transaction test compiled, runtime unused |570290|314376 |
| Transaction test exercised by benchmark |571570|314376 |

The shared reservation-check refactor adds64 host text bytes to the staged profile.
The exercised test fixture adds2112 over the committed staged reference. Constant
propagation and test instrumentation affect differences between test fixtures;
these are not target code-size promises. The private flag is1 explicit byte,
absorbed by existing host BSS alignment. Ledger5864, stage72, adapter192 and
mirror1680 bytes remain unchanged; capacities stay96/288/32. Default-off text,
data and BSS remain exactly unchanged. `nm` confirms no test-switch state when
compiled out. No grain/track/engine reservation or audio-buffer state was added.

Host compiler frames: `ot_ready`32 bytes; `ad_reserved`8; `ad_begin`40;
`ol_prepare`128 in staged-only,112 in exercised test; `mix_block`208 unchanged.
`keyboard_block`176→192 with the refactored staged-only compile; exercised test112
because the compiler extracts helpers (`key_on`64, `key_off`48). MIDI event160
before,144 in exercised test. These are individual compiler frames, not call-chain
high-water or target stack proof. Test snapshot copies live on the host test stack,
not firmware. Bounded headroom refusal is conservative near64-bit exhaustion;
no wrapping, blocking or automatic destructive recovery is used.

Median sequential host timings (5 render runs,9 input runs; no concurrent builds):

| Profile | Note ns/event |96-note CC123 ns |1-track ns/frame |4-track ns/frame |
|---|---:|---:|---:|---:|
| Committed staged reference |474.814|27121|81.326|208.061 |
| Current staged, transaction compiled out |502.538|26981|82.185|210.287 |
| Test compiled, switch unused |504.339|27932|81.551|208.899 |
| Test enabled |510.472|27581|83.241|210.194 |

Benchmark track/audio signatures are exact across all four variants. The enabled
candidate adds about36ns/event (7.5%) over the committed staged reference in this
probe. Subtracting current staged-only gives about8ns/event; compiler layout and
host noise prevent treating this subtraction as a target instruction count.
Timing samples are retained in `resources/timing.json`. Host wall-clock
measurements do not qualify FM1 deadlines. No target toolchain was provisioned or
build infrastructure resumed. Later target builds must explicitly pass the
new compile flag through the existing builder CFLAGS mechanism described in the
previous report; the builder does not forward arbitrary environment feature names.
The private test switch has no device activation path. No hardware-test firmware
or production activation is authorized by this proof.

## Inventory, preservation and disposition

Modified, uncommitted:

- `firmware/src/input_admission.h` — shared reservation validation and private test
  readiness/identity guards.
- `firmware/src/midi_control.c` — pre-release test transaction boundary.
- `firmware/src/seq.c` — original-metadata-preserving test keyboard entry.

New, uncommitted:

- `tests/owned_input_transaction_test.c` — actual paths, refusals, acceptance,
  physical/logical snapshots and omitted-event PCM oracle.
- `tests/run_owned_input_transaction.py` — pinned parent/reference comparisons,
  strict tests and actual CPU2 triplets.
- `docs/grainstorm-g2a-owned-input-qualification.md` — this report.

Count119, parameter/source/destination IDs, four routes, persistence, protocols,
UI, DSP, ENV history and suspended LFO2 are unchanged. Original development HEAD
must remain a809866 with an empty index and all24 protected hashes matching
`9d96973b71b713b023114ea98867a65eb9f9252a415a507b8d9e5b2d24078d45`.
The frozen matrix worktree and `/workspace/Felucca` are untouched.

GO: review the isolated test-controlled transaction proof. NO-GO: production
owner-aware release, active GRAINSTORM, general activation/drain or target timing/fit
claims. Next smallest slice is to specify and prove generation/revision-validated
producer-scoped release routing for an accepted transaction, including shared
logical owners and cancelled pending replay. Preserve the old physical input on
preflight refusal; separately define acoustic refusal/partial-admission policy.
Qualify release/stop/sustain and quiescent activation/drain before production use.
