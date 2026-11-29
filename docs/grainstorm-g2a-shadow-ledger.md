# G2a accepted-input finalization and bounded shadow ownership ledger

## Checkpoint and scope

Isolated worktree: `/workspace/work/grainstorm-g2a-observers`, branch
`audit/grainstorm-g2a-observers`. Initial recovery verified e7e69929 and exactly
11 accepted-input observer files against `/tmp/g2a-input/final-review.json`. No
unexpected changes were present. Their saved evidence and complete diff passed
review: actual identities/components, pending tokens, sharing, partial admission,
sustain/cleanup, producer distinctions, bounded diagnostic overflow and default-off
elimination were established. Existing acoustic/release policies were unchanged.

The accepted-input observer was committed separately as
`5c07de7e50cfcce4e5336a66d167ce3b0d22d77c`. Its earlier report's uncommitted status
is historical. Continuing after interruption found this commit and the known
partial ledger work (six modified source files plus the new header), including
a declaration-order compile error. No duplicate observer commit or implementation
was created. The include was placed after trk_vmode's definition; no allocator
policy changed. Part B below remains UNCOMMITTED for review.

Option A only: logical owners may share an acoustic voice/group; independent
acoustic envelopes are not promised. This is a default-off shadow, never an
owner-aware release dispatcher. No STORM generator, activation/drain, creative
feature, LFO2, parameter, UI, protocol or persistent-format change is included.
The committed G2a.3 model was not recreated or linked into firmware.

## Reliable architecture and integration

`FELUCCA_OWNERSHIP_SHADOW` defaults to0. Enabling it requires the reliable lifecycle
mirror (`FELUCCA_VOICE_LIFECYCLE=1`). Diagnostic input/voice observers can remain0.
The shadow consumes synchronous input metadata directly, before the optional
IO_EVENT diagnostic sink. It never reads a diagnostic queue or its press tags.
When diagnostics are disabled, the64-tag array is absent; the shared192-byte
input adapter retains only bounded transaction metadata/counters/timebase.

Exact integration points:

| File / symbol | Role |
|---|---|
| `input_observer.h::io_emit` | Mandatory shadow consumption, independent of optional diagnostics |
| `input_observer.h::IO_PREPARE`, `IO_ON_` | Complete intended set before any component dispatch; one-note SEQ/ARP output expansion |
| `seq.c::key_on` | Reserve actual expanded keyboard chord before dispatch; original key/track/root |
| `midi_control.c::midi_play` | Reserve actual post-fallback MIDI expansion before dispatch; original channel/input note/track |
| `voice.c` | Includes ledger after trk_vmode; existing render callback ABI preserved |
| `voice_lifecycle.h::vl_kill/vl_invalidate` | Direct C0 loss/invalidation notifications, even without an allocator transaction |
| `voice_lifecycle.h::vl_end` | Existing synchronous authoritative allocation outcome bridge |
| `fx.c::mix_block` | OL_RECONCILE after VL_RECONCILE and the existing C1 join/fallback |
| `ownership_shadow.h::ol_prepare` | Candidate atomic logical admission with bounded resource checks |
| `ownership_shadow.h::ol_result/ol_reconcile` | Actual selection, pending, generation/revision and completion association |
| `ownership_shadow.h::ol_release/ol_cancel` | Shadow-only ticket/producer cancellation; no voice release calls |
| `ownership_shadow.h::ol_decide/ol_decision_current` | Derived release candidates and stale-snapshot rejection |

The source of truth for physical allocation/completion remains vl_tracks. Each
ledger binding stores only the expected allocation generation and binding revision
(16 bytes), plus a separate one-byte slot-to-group index. It does not duplicate
completion mailboxes, acknowledgements, queues or a full diagnostic trace. Splitting
this index from the64-bit pair avoids224 bytes of native per-record padding.

C0 owns all ledger state and input serials. C1 only publishes the existing mirror's
completion payload; it never reads/writes logical owners or contexts. No64-bit
atomic operation is assumed. ol_reconcile runs synchronously at C0 input boundaries
(no render job in flight), or after C1_WAIT and mirror reconciliation. Failed C1
jobs are held before fallback; the mirror discards potentially torn publication
and reconstructs completion from final state before the ledger reads it.
`audio.c::shed_voice` also reaches the C0 steal notification through voice_kill;
it does not bypass the logical loss observation. No per-sample ownership work,
allocation, RNG draw, decoder traversal, lock or blocking wait is introduced.

## Logical admission and identity contract

A request records a monotonic64-bit ticket, original producer/channel/key/track,
root, intended component count, original voice mode and held/pedal/ARP-input role.
Each component records ordinal, pitch, pending token, group index, acoustic flags
and last retirement reason. Tickets are independent of diagnostic press IDs.
Repeated presses replace the same original input identity with a new ticket.
Stale tickets cannot delete a reused request slot. Request and input clocks do not
rewind on ordinary cleanup; exhaustion faults the shadow and suppresses releases.
Cold initialization tests clear all physical and logical state together, not a
live identity epoch. No live activation/reset/drain mechanism is implemented.

Producer distinction is explicit: keyboard LIVE, MIDI LIVE (channel preserved),
SEQ, test-only STORM, ARP input role and ARP output. ARP inputs retain their
LOCAL/MIDI origin with OL_RARP, and never acquire direct acoustic bindings.
ol_cancel(IO_ARP_IN, track) selects that role; LOCAL/MIDI cancellation selects
that original input producer, including its ARP inputs. ARP output and SEQ use
independent pitch-keyed output identities. No unique held-input ancestry is
invented for generated ARP output. USB/TRS continue sharing MIDI channel identity
as before. MIDI1.0 cannot identify an arbitrarily delayed old note-off after a
same-channel/note repeated press; the existing replace-press interpretation is
preserved, not claimed solved by internal tickets.

Candidate policy: ol_prepare reserves one request and the entire1..4-component
set before component dispatch. It checks both pools, all pitches and original
input bounds before changing the old accepted request. Failure leaves accepted
requests/components intact; no partial candidate chord is silently accepted.
Replacing an existing request can reuse its capacity, but if the larger set does
not fit, its old ticket/components remain intact. The return value is a candidate
admission result; legacy callers deliberately ignore it in shadow mode.

Logical acceptance means a reserved intended set, not acoustic success. Muted
requests can be logically retained with acoustically refused components. Partial
UNISON allocation, coalesced/unselected candidates, upstream shared suppression,
queue-pending and ARP-full components are represented separately. Original knobs,
modulation composition and all real allocator decisions remain authoritative.

The observed existing chord policy is unchanged:

- POLY may retain4 expanded components with only3 simultaneous GRAIN acoustic
  representations; later components can reuse earlier voices.
- MONO/LEGATO/UNISON chord construction returns the root, not three refusals.
- ARP insertion can fit only part of a chord; all intended components remain
  logical candidates, while full-list components are marked separately.
- MIDI chord-history exhaustion falls back to its original root; admission sees
  that actual one-note expansion, not an invented four-tone chord.

Pending follows the physical four-entry, pitch-deduplicated queue. It never adopts
the host model's eight-entry policy. Replacement/cancellation removes acoustic
pending eligibility while retaining the logical held request. Engine replay links
by exact per-track token, never merely matching pitch. The mirror moves tokens
through its replay batch before retiring the queue; the ledger checks both pending
and replay arrays, avoiding loss of later entries during the first replay. Refusal,
coalescence and partial-admission flags are applied to every exact-token pending
reference when replay completes.

When the last logical pending owner is cancelled without changing the legacy
queue, a fixed four-token retirement registry per track retains that known
cancellation until physical replay or queue removal. It costs128 bytes, no new
request/component allocation. Late replay of a known cancelled input therefore
creates an ownerless group and a valid shadow release decision instead of an
orphan/coverage gap. Remaining shared pending owners prevent retirement. The
registry deduplicates/prunes by actual token and fails closed rather than overwrite
if a future producer violates the physical four-entry bound. This is required
logical provenance, not another diagnostic queue or a copy of all input state.

## Shared group and release contract

Groups are keyed by track/passed note and hold masks of current physical slots.
Several logical components/requests can reference one group. Binding generations
and revisions validate physical membership. Same-pitch retriggers transfer current
shared eligibility to the new generation. LEGATO retargets follow actual allocator
selection: unselected held candidates can remain logically accepted/silent and
can re-associate only when real allocator activity selects that pitch.

Stealing, natural completion and invalidation remove acoustic eligibility without
pretending that the physical input was released. Components retain distinct
retirement reasons and OL_LOST; they do not automatically respawn or reacquire a
later unrelated group. Refused components likewise do not automatically gain
eligibility. Real mode changes are observed; original admission mode is retained,
while actual slot results determine representation. No ranking or voice policy is
copied from the standalone test model.

Removing STORM must not make a group releasable while LIVE or SEQ still owns it.
Only a group with no eligible logical references can contribute currently gated
slots to a shadow release mask. Incomplete track coverage or a metadata fault
suppresses such decisions. A decision contains a revision and slot mask; validation
checks current generations, revisions and logical references. Old snapshots are
rejected. Required release is derived from persistent ownerless group state, not
a lossy receipt: after unrelated activity invalidates a snapshot, a fresh query
recovers the required release without allocating another ownership entry.

Neither release nor cancellation calls trk_note_off, trk_all_off or voice_kill.
The existing pitch-only production release conflict remains audible in legacy
playback. A dedicated counterexample test proves actual SEQ release still ends a
same-pitch MIDI acoustic voice, while the shadow keeps the MIDI logical owner and
returns no release authorization for it. This demonstrates observation and safe
shadow policy, not a claim that production ownership is fixed.

Sustain retains the logical request until the real pedal-up release. CC123 follows
actual channel note releases/deferments; MIDI-forget cleanup removes that MIDI
producer's track requests. Panic's explicit all-origin track cleanup removes all
logical producers. CC120's legacy track-wide acoustic behavior is observed;
non-MIDI physical holds can remain logically held but acoustically lost. Future
owned controller semantics require approval; current behavior is not changed.

## Capacity, gaps and bounded work

| Resource | Capacity / size, native |
|---|---|
| Logical requests |96 ×16 bytes |
| Components |288 ×16 bytes |
| Shared groups |32 ×8 bytes |
| Generation/revision snapshots |32 ×16 bytes +32 slot indices |
| Ledger contexts |4 ×16 bytes |
| Cancelled pending provenance |16 ×8 bytes (included below) |
| Complete ledger |7240 bytes, alignment8 |
| Shared adapter without diagnostic tags |192 bytes |

Capacity is independent of the diagnostic64-tag cache. Tests retain80 actual MIDI
requests with diagnostics saturated and no ledger gap. The budget can represent
27 four-tone keyboard inputs,24 four-tone MIDI chord-history inputs,16 SEQ and16
ARP component outputs,4 test STORM chords, plus9 singleton requests:96 requests,
261 components. It does NOT cover every possible2048-channel/note MIDI hold,
nor96 arbitrary four-tone requests. At most72 four-component requests fit when
all288 components are used. There is no per-track reservation/fairness policy.

On candidate capacity failure, a separate capacity counter and per-track coverage
gap are latched. Legacy input is not refused. Existing accepted logical owners
are not evicted. Subsequent releases can free capacity without allocating entries;
new candidates can then fit. The coverage gap does NOT silently clear, so the
shadow cannot authorize unsafe releases while earlier legacy input was untracked.
A future quiescent recovery contract is required. Invalid inputs, stale events,
mirror faults, unknown direct producers and input-context overflow are likewise
explicit; they do not masquerade as legacy allocator refusal. No m_env or envelope
cache is read for ownership/liveness.

Bounded primitives, with R=96, C=288, G=32:

- Request lookup ≤R; component lookup / reference count ≤C.
- Admission ≤2R+3C=1056 pool iterations including old replacement and reservation.
- Removal normally scansC, with no allocation. If all4 components are pending,
  each may scanC shared references and at most24 registry/presence iterations:
  removal ≤5C+96=1536. Producer cancellation ≤R+R(5C+96)+D=157824 source-loop
  iterations using D≤G+GC+G²=10272 for a deliberately loose decision bound.
- A detach or association pass ≤C. Reconciliation scans32 slots/32 groups;
  ordinary settled blocks do not rescan every component. Conservatively allowing
  every slot/group to change gives ≤2G+2G²+2GC=20544 loop iterations.
- A decision validation scans at most32 bindings and their bounded reference sets.
- Chord transactions dispatch at most4 components; all propagation is fixed-depth.
  CC123 can invoke up to128 existing per-note releases plus4 track all-offs, so
  controller floods multiply the bounded event cost. Existing MIDI drain can be
  refilled while running; no universal callback deadline is claimed.

The strict full32-group test observed20736 instrumented pool visits in one
operation. This counter omits fixed slot/group/control loops and is NOT a universal
maximum or target cycle count. Structural bounds above are conservative, not
measured FM1 instructions. Scan cost is a real concern; incremental reference
counts/free lists are possible later optimizations, requiring their own identity
and overflow tests. No such optimization is silently mixed into this proof.

## Qualification

Fresh artifacts: `/tmp/g2a-ledger`. Reused Part A evidence remains under
`/tmp/g2a-input`; mirror evidence under `/tmp/g2a-mirror`. Source baseline for new
comparisons is an immutable archive of5c07de7 with its engine/generated inputs,
not protected dirty count126/LFO2 sources.

| Fresh gate | Result |
|---|---|
| Actual input/allocator shadow scenarios |129494 checks, deterministic repeated |
| Strict actual metadata headers |287168 checks;1000 lifecycle/capacity replays; repeated exact |
| Parent/off/mirror/input/shadow/all-diagnostics |Exact PCM/state3335b26cd9cd9ad3 across all6 |
| Legacy overlap + changed-track MIDI sustain |13435 checks at overlap checkpoint, plus track/sustain assertions; parent/off/shadow exact1d597ff936959760 |
| Cancelled pending + replay refusal |3781 checks; parent/off/shadow exact28e9b1c3c7a3819c |
| Actual MIDI CPU2 split/fallback |28/28 off/on pairs exact, association assertions pass |
| Frozen granular + positive-C gates |24/24 exact/repeated; quality gates pass |
| Matrix |96 exact baseline pairs;4 historical intended smoothing differences preserve RNG/admission/load |
| Filter / short envelope / STUTTER gate |3553312 /152924099 /42069041 checks pass |
| Observer / cached ENV compatibility |All8 gates pass;12/12 ENV PCM exact and frozen history traces |
| Persistence/NOR + user presets |5804-check suite and user preset gate pass |
| Strict bank / C persistence / stable editor / C editor |26299 /109035 /2909 /2663 checks pass |
| Current legacy regression counts |Ratchet5, SEQ2, motion30, diagnostic MIDI15, unchanged; MIDI drift passes |

New metadata uses strict ASan/UBSan without arithmetic exclusions. Whole-render
fixtures retain documented historic signed-overflow/shift exclusions. No assertion,
golden or unrelated test expectation is weakened. G1's21087781-check proof and the
unchanged refined G2a.3 model's1606303 checks/1656-byte host model are reused;
timing math, model code and allocator policy were not changed. Do not confuse the
standalone model's memory/queue rules with this ledger.

Development failures were resolved before qualification: include order initially
preceded trk_vmode; initial replay logic missed the mirror's in-flight replay batch;
final review added required provenance for last-owner pending cancellation and
propagated replay refusal flags; an auxiliary test entry-point macro collided with UI's main macro. The fixes are
not inherited failures. Original logs are retained. No unresolved new functional
or sanitizer regression was found. Historical shipping MIDI/CPU2 build blockers
ANALOG_PRESETS/PM_COUNT and the LP-closing smoothing-probe limitation remain.

Reproduce the focused gate (new external output directory):

```
python3 tests/run_ownership_shadow.py --out /tmp/shadow-new \
  --baseline-tree /tmp/g2a-ledger/parent
```

The runner verifies the exact parent source. The separate required-release assertions first ran twice in
`metadata-required-release-1.log` and `-2.log`. The final `final-focused/` run
repeats them with the pending retirement/refusal additions, and includes both
overlap and pending gates plus all28 CPU2 comparisons. Final broad quality/matrix/
ENV evidence is in `final-broad/`; final resource/timing evidence in
`final-resources/`. Earlier runs are retained rather than overwritten.

## Resources and performance

Native linked host full-render benchmark (-O2):

| Build | size text aggregate | size data | BSS |
|---|---:|---:|---:|
| Parent / all disabled |551087|16604|306472|
| Mirror only |553667|16604|308168|
| Mirror + diagnostic input, no ledger |556150|16604|309416|
| Production-candidate shadow + mirror, no diagnostic tags |563990|16604|315656|
| Shadow + mirror + input tags + voice diagnostics |566346|16604|318376|

Disabled code/data/BSS deltas are exactly0, and nm has no ledger/adapter/mirror
storage. Candidate increment versus mirror: +10323 text aggregate,0 data,+7488 BSS.
Combined candidate versus disabled: +12903/0/+9184. Full diagnostics versus
disabled: +15259/0/+11904. These are measured executable deltas, not target flash.
Actual .text section grows9231 versus mirror; .rodata decreases16 due compiler
layout; .data is unchanged. `size` text includes related read-only/unwind sections.

Explicit native candidate state totals9112: ledger7240 +adapter192 +mirror1680
(including its pointer/replay scalar). Full diagnostic explicit total11832 adds
1024 press-tag bytes and1696 voice-diagnostic bytes. Linker BSS alignment accounts
for the difference from executable deltas. The shared adapter is reused rather
than copying all1216 diagnostic bytes. The host-only G2a.3 model is not linked.
Ledger bookkeeping includes56 bytes of diagnostic counters; these are not an
extra trace or ownership authority and could be separated in a later optimization.

Freestanding x86-32 geometry: request16, component16, group8, binding16,
context12, decision12, ledger7220, adapter156; combined with mirror1676 gives9052
explicit bytes. This is NOT a JieLi layout. There is no voice_t, track_t, grain,
audio buffer, engine reservation, project or preset size increase. The51552-byte
engine reservation is not borrowed as spare ledger storage.

Native compiler frames: ol_prepare112, ol_reconcile96, ol_event96, ol_decide56,
ol_remove56, ol_detach16, simple lookup/share8 bytes. Compared with mirror-only,
midi_note_event144→160, mix_block192→208 and keyboard_block112→128; note-on240 and
note-off160 remain unchanged. There is no VLA/heap/recursion. These are individual
host compiler frames, not whole-chain high-water or FM1 stack safety. Test-only
capacity probes copy arrays on their own main stack; firmware does not.

Five sequential full-render medians, ns/frame, dense CLOUD C50:

| Tracks | Disabled | Mirror | Shadow | Full diagnostics |
|---|---:|---:|---:|---:|
|1|78.151|80.720|82.052|83.909|
|4|206.137|212.542|211.471|211.449|

Audio signatures match. The shadow increment versus mirror is1.332ns/frame for
one track; four-track medians overlap/noise reverses that ordering. These are not
worst-case bounds or evidence of negative cost. Settled reconciliation avoids component scans unless binding
state changes.

Nine-run medians for actual MIDI operations, with shadow state consumed outside
the timed region to prevent deleting an unobserved state machine:

| Operation | Disabled | Mirror | Shadow | Full diagnostics |
|---|---:|---:|---:|---:|
| Note event (ns) |67.059|100.111|1859.024|1907.297|
| CC123 cleanup of96 held notes (ns) |3606|7191|188543|190406|

State signatures match; enabled benchmarks report gap0/capacity0. Input cost is
substantial: approximately19× mirror-only per note and26× for this cleanup. This
is an explicit realtime risk, not disguised by the small steady-render change.
Full pools/group membership/controller storms can cost more. Group reference
counts, free-cell bitmaps and incremental pending indexes are optimization
opportunities; any such change must retain this reference implementation's frozen
outcomes, capacity atomicity and generation safety. No target deadline conclusion
can be drawn from x86 timings or instrumented loop counts.

The known JieLi compiler paths `/home/agent/.jieli/toolchain/pi32v2/bin/clang` and
`/opt/jieli/toolchain/pi32v2/bin/clang` were not executable/present; pi32v2-clang was
not on PATH. No compiler/SDK was downloaded, installed or substituted. No FM1
link/map/flash fit, target ABI, stack watermark, cache or callback-deadline evidence
exists for this slice. Historical earlier measurements42792/73728 RAM and
328236/368640 pool are context only, not proof of current headroom. Ledger BSS
cannot be charged to that pool as if it were unused general memory.

## Remaining gates and next concrete step

**GO:** isolated shadow-ledger host proof and review of the uncommitted default-off
implementation. Part A observer finalization is committed. Normal playback still
uses the unchanged allocator and pitch-based releases.

**NO-GO:** production owner-aware releases, active GRAINSTORM, or target performance
qualification. Important unresolved contracts:

1. Real input paths must stage acceptance. key_on currently calls chord_build
   directly into kb_chord before preflight; rejecting later cannot simply return
   without preserving the old expansion. MIDI repeated input releases the old
   press before midi_play, and midi_note_event commits MIDI ownership after its
   void return. Whole-chord/replacement atomic owned admission requires staged
   expansion, explicit success results, and ordered commitment/rollback at those
   original input boundaries. Shadow mode intentionally leaves them unchanged.
2. Capacity/fairness, user-visible rejection and quiescent coverage-gap recovery
   must be approved; no claim that96 entries cover unrestricted MIDI input.
3. ARP aggregate ancestry/HOLD and future STORM identity rules remain separate
   from original LIVE identity. Do not treat ARP input/output as equivalent.
4. Mode/priority changes, rejected/pending/retired owners' future eligibility,
   controller scopes and muted logical acceptance must be explicitly approved for
   owned operation. Current observations follow legacy, not a new musical policy.
5. Input ticket safety cannot invent generations absent from MIDI1.0 messages.
   Target input-burst/cleanup cost, RAM/link and stack limits need qualification.
6. Release snapshots must be revalidated/recomputed after revision changes. A
   future synchronous dispatcher must consume them at the actual safe boundary;
   this proof does not connect them to voice release or implement activation/drain.

Smallest next G2a slice: default-off staged keyboard/MIDI admission transactions,
including repeated-press preflight before old release, pure chord expansion into
local staging, explicit return status and atomic original-input bookkeeping.
Continue shadow comparison first. Separately budget/optimize pool/reference scans
before FM1 activation. Only after those tests and target gates should an approved
slice connect generation-validated owner-aware releases. No new roadmap numbering
or LAB feature is introduced here.

## Exact changed files and final preservation

Part A commit5c07de7 contains only the11 previously qualified accepted-input files.
Part B files, all UNCOMMITTED:

- `firmware/src/ownership_shadow.h` — bounded ledger/derived release decisions.
- `firmware/src/input_observer.h` — reliable shared adapter independent of tags,
  preflight interface and overflow notification.
- `firmware/src/voice_lifecycle.h` — conditional reliable steal/invalidate bridge.
- `firmware/src/voice.c` — ledger include after voice-mode helper.
- `firmware/src/seq.c` — keyboard intended-set preflight only.
- `firmware/src/midi_control.c` — MIDI intended-set preflight only.
- `firmware/src/fx.c` — post-barrier shadow reconciliation.
- `tests/ownership_shadow_test.c` — actual inputs/allocator, scopes, capacity.
- `tests/ownership_shadow_metadata_test.c` — strict actual-header lifecycle proof.
- `tests/ownership_shadow_cpu2_test.c` — actual MIDI/render/fallback associations.
- `tests/ownership_shadow_pending_test.c` — last pending-owner cancellation,
  shared queue provenance and refused replay.
- `tests/ownership_shadow_overlap_test.c` — legacy acoustic counterexample and
  original-track MIDI/sustain regression.
- `tests/ownership_shadow_bench.c` — actual MIDI input/cleanup benchmark.
- `tests/run_ownership_shadow.py` — pinned-parent reproducible qualification.
- `docs/grainstorm-g2a-shadow-ledger.md` — this report.

Final HEAD remains5c07de7, branch audit/grainstorm-g2a-observers; index empty.
The15 files above are the only modified/untracked files. The original development
worktree remains at a809866 with its protected24 files; canonical fingerprint
verification is recorded in `/tmp/g2a-ledger/final-review.json`. Suspended LFO2 is
unchanged. The clean independent FM1 test worktree remains at a809866. The separate
/workspace/Felucca worktree was not used. Nothing was pushed, merged, flashed or
released. No Actions work was resumed. The December1 matrix build excludes these
later changes and cannot qualify this ledger's target resources or timing.

Final dependency verification: engine submodule HEAD is the committed clean
`c46e0086f69bdc26df1cd144dca9e683cc4531dd`; no engine dependency was changed.
Final strict storage/editor and inherited-failure reruns are retained separately
in `final-storage/` and `final-current-legacy/`. Final native results supersede
intermediate resource/timing logs kept under `resources/`.

Fault boundary: direct ticket cancellation/removal needs no new identity or pool
entry, including after ledger-ticket exhaustion. Faulted metadata never authorizes
acoustic releases. Input-clock exhaustion rejects further serialized observations;
active-owned cleanup/recovery from that state is not claimed qualified. It needs
the separately approved quiescent fault/recovery contract before activation.
