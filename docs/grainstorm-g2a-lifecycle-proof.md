# GRAINSTORM G2a.3 — ownership lifecycle proof and memory qualification

Status: isolated host proof, not production note-ownership integration.
Baseline: `51dd585e8cb3c6125e015ddc7a243208b5fa7058`, whose firmware equals
`aeddb4b48a6be2c06f1bc37e7e7c0a85cf0c0627`. Branch:
`feat/coffee-grains-granular-quality`.

## Scope and recovery

Option A only: opt-in ownership integrated with the existing allocator is the
future architecture. Multiple same-pitch requests may share an acoustic voice
or UNISON group; independent envelopes are not promised. This slice implements
only a bounded, standalone C reference model. No firmware includes or links it.
There are no production hooks, extra grains/decodes, parameter/protocol/storage
changes, ARP UI edits, LFO2 work or LAB 0.8 feature implementation.

Recovery found four untracked G2a.3 files, no report and no G2a.3 commit. Their
previous successful run is recovered evidence, distinct from the fresh approved
qualification below. Fourteen modified and ten untracked unrelated files were
protected (24 total, including the later ownership design document). All matched
the recovered per-file SHA256 manifest before qualification; final verification
is required before committing only the five files listed below. The interrupted
LFO2 changes in `core.h`, `voice.c`, `mod.c`, storage and browser code are neither
baseline contracts nor qualified dependencies. `/workspace/Felucca` is untouched.

Eligible files:

- `tests/grainstorm_ownership_model.h`: private vocabulary and fixed layout.
- `tests/grainstorm_ownership_model.c`: standalone lifecycle model.
- `tests/grainstorm_ownership_model_test.c`: deterministic/adversarial tests.
- `tests/run_grainstorm_ownership_lifecycle.py`: isolated qualification driver.
- `docs/grainstorm-g2a-lifecycle-proof.md`: this report.

The original three architecture/audit documents are untracked protected inputs;
this commit deliberately does not include them. See also the committed
`docs/grainstorm-g1-scheduling-proof.md`. Production line references below are
from `git show 51dd585:path`, not dirty working files.

## Ownership contract

A request holds a private 64-bit ticket, source kind, source key, channel, track,
pitch and lifecycle flags. LIVE identity is `(channel,key)` across tracks, so
release follows the accepted original track. GEN/ARP/LOCAL identity additionally
includes track; non-MIDI requests use channel255. Source enums are private test
vocabulary, not modulation IDs. API inputs are validated before array access.

The model accepts HELD or QUEUED requests and reports BOUND, CANDIDATE, PENDING
or SILENT. These distinguish logical acceptance from acoustic admission. Invalid,
muted, full, disabled and exhausted requests return explicit errors. A rejected
replacement preserves the previous accepted request, bindings and ID counters;
test instrumentation may still count lookup visits.

Repeated identical source identities replace their previous ticket, including
pedal-held instances; they do not accumulate an unbounded press count. A stale
internal ticket cannot release its replacement. A raw MIDI1.0 key-up has no
instance ID and resolves the current accepted key, as in the legacy replace
policy. Internal generation safety cannot identify an ambiguously delayed old
wire key-up. Chord expansion/source acceptance is an outstanding production
adapter requirement, not supplied by this generic source-key API.

| Mode | Modeled shared-pitch articulation and release |
|---|---|
| POLY | Same-pitch attack retriggers the shared acoustic binding with a fresh generation. Off releases only when no eligible owner remains. |
| MONO | One eight-pitch candidate list; LAST/LOW/HIGH priority. Same selected pitch coalesces; another selected pitch records an attack. |
| LEGATO | Same shared priority list; selected-pitch changes record legato while a group sounds. No independent envelope per owner. |
| UNISON | One selected group, up to three members under global eight-active-voice budget. Partial admission/stealing is allowed; surviving members retain ownership. No repair spawning. |

Candidates retain relative ordering when one owner leaves and another still
holds the pitch; a new accepted attack touches that pitch. Evicting the oldest
of eight candidates marks its logical requests LOST/ineligible. Stealing the
last acoustic member also marks the group's requests LOST. Those requests may
remain held but silent until off/reset. They do not auto-reclaim a later same-
pitch voice or revive through mono fallback; a fresh explicit attack is needed.
The model intentionally permits idle-only mode/priority configuration and returns
BUSY otherwise. Live voice-mode switching is not qualified here.

Private allocation generations change on start/retrigger/reuse, independent of
legacy `voice.age`. Completion requires matching track, slot and generation.
Reset/panic clears bindings and tickets without rewinding global counters. Near
64-bit exhaustion refuses admissions; pending replay becomes silent if generations
cannot be allocated, rather than wrapping. `om_init()` constructs a new universe;
it must never be used as a live reset while old receipts can still arrive.

### Controllers, queues and retirement

- Sustain is channel-owned and defers only LIVE key-ups. GEN/ARP/LOCAL releases
  are not deferred by an unrelated MIDI pedal. Pedal-up releases matching
  deferred tickets without touching other owners or channels.
- CC123 releases the matching LIVE channel, honoring sustain; no track-wide
  pitch/all-off fallback. CC120 and panic deliberately clear all origins and
  pending/bindings on the targeted track, preserving other tracks.
- Panic/CC120 retains OWNED configuration; explicit track reset also returns its
  gate/configuration to OFF. This is an explicit model policy; production reset
  reason dispatch still needs qualification. Channel pedal state is separate,
  not erased for unrelated tracks by track panic/reset.
- Stop cancels GEN only, optionally ARP according to an explicit flag. Live
  owners and pedal remain. Transport reset must compose the correct stop or
  explicit reset intent; there is no new clock/scheduler in this model.
- An engine-transition queue preserves distinct source tickets at the same pitch,
  at most eight/track. Canceling one queued ticket cannot cancel another. Replay
  is ticket-ordered, at most eight bounded passes. Commit invalidates old acoustic
  bindings/HELD eligibility and replays surviving queued requests.
- OFF can arm only with an explicit idle assertion and an empty model track.
  OWNED can enter DRAIN: no new GEN/ARP admission, live releases and tails continue.
  It settles OFF only after requests and active/tail bindings are gone. New live
  input may keep it draining indefinitely; no busy-wait or downstream FX clearing.

The acoustic allocator is a deterministic **test double** with oldest-generation
victim selection, three usable GRAIN slots per track and a global active budget
of eight. It is not `voice_victim()`'s real ranking, envelope/glide simulation,
fade duration, decoder or proof of real allocator articulation equivalence.
Faded/stolen slots remain represented until completion/reuse. Test invariants
check unique tickets, queue/candidate bounds, active budget and that every gated
binding has an eligible request. They do not replace independent production
admission/lifecycle tests.

## Fresh qualification and reproducibility

Run from this worktree with an empty index and a fresh external directory:

```sh
python3 tests/run_grainstorm_ownership_lifecycle.py \
  --out /tmp/grainstorm-g2a3-new --regressions
```

The driver compiles the standalone model directly, but archives the exact
committed production baseline and pinned engine submodule for G1/PCM/legacy
regressions. It checks generated input hashes and restores only its disposable
observer copies. It never builds the protected dirty firmware as baseline.
It fingerprints dirty/untracked files before and after its execution. No existing
fixture, golden or legacy assertion is modified.

Fresh approved qualification (2026-11-28), separate from recovered November23
logs: the initial fresh driver run completed successfully; the final driver also
checks exact inherited failure counts and known build-blocking symbols.
Artifacts: `/tmp/grainstorm-g2a3-final-qualified/` and sibling `.log`.

| Gate | Fresh result |
|---|---|
| Standalone model, strict ASan/UBSan |1,604,819 checks,505,759 modeled events per execution; three identical runs |
| Optimized replay |Identical checks, event maximum and deterministic state assertions |
| Maximum observed instrumented event work |24,052 loop visits, zero modeled audio-path allocation calls |
| G1 real scheduling/observer equality |21,087,781 checks; state95f05fb2ae1195fb, shared RNG2cc55555 |
| Frozen granular PCM/state |24/24 exact golden matches, each rendered twice |
| Filter transitions |3,553,312 strict checks pass |
| Short envelopes |152,924,099 strict checks pass;306 known endpoint-silent cases remain fixed |
| STUTTER gate |42,069,041 strict checks pass |
| MIDI long-run phase |Pass |
| CPU2 diagnostic profile |Four actually selected GRAIN/mixed scenes match at every split; printed29-scene denominator is not the number exercised |
| Ratchet whole UI/storage |5 inherited assertion failures |
| SEQ1.5.5 whole UI/storage |2 inherited assertion failures |
| Motion whole UI/storage |30 inherited assertion failures |
| MIDI control shipping test build |Inherited retired `ANALOG_PRESETS` reference blocks compilation |
| MIDI control diagnostic |15 inherited assertion failures |
| CPU2 shipping test build |Inherited retired `PM_COUNT` reference blocks compilation |

No new regression or new sanitizer diagnostic was found. The legacy failing
suites run against the exact archived baseline, not the ownership model or dirty
LFO2 source. The final driver asserts the required passing statuses, frozen PCM,
known inherited assertion counts and build-error symbols; a changed count/status
stops qualification for review. It does not weaken or repair those old tests.
Neither these gates nor G2a.3 claim a completely passing full historical suite.

The model test explicitly covers all120 release permutations of five same-pitch
owners in each mode, two-way LIVE/GEN overlap, multiple channels, pedal/repeated
notes, all priorities, pending cancellation/full queues, stale completions,
partial UNISON steals, reset/reassignment, original-track key-up, scoped Stop,
CC120/123/panic, invalid fields, near-ID-wrap refusal and full-capacity recovery.
Thirty-two deterministic random streams of8192 events are each replayed twice;
state invariants are checked after modeled events. Link wrappers count
malloc/calloc/realloc/free only during modeled API calls: zero. Test setup,
recursive permutation enumeration and test-side snapshots are host harness work,
not proposed callback stack/storage.

Strict model/G1/numerical kernels use ASan+UBSan with signed overflow enabled
and non-recovering failures. Existing whole-mixer/UI/MIDI tests retain their
historical signed-overflow/shift exclusions; those exclusions do not apply to
new model code. Diagnostic CPU2 output equivalence is not a TSan race test or
actual FM1 timing evidence.

## Capacity and computational qualification

`OM_REQUESTS=64` is a **global logical request limit**, not64 voices and not64
per track. HELD (including unselected/LOST/pedal-held) and QUEUED tickets share
it. All64 may belong to one track and one shared acoustic pitch; tests verify
this in all four modes. A distinct65th request returns FULL without stealing a
logical ticket. At full capacity, repeating an already accepted identity can
replace its own slot; freeing one accepted ticket allows one new admission.
Panic clears affected capacity and permits fresh admission. These are tested,
not inferred from acoustic polyphony.

Queues are capped at8/track (32 queued globally if all four are full), consuming
the same64 slots. The model differs intentionally from production's current four
pitch-deduplicated queue entries and overwrite-last behavior. It cannot be copied
into production as an unnoticed queue-policy change. Mono candidates cap8/track;
logical requests may exceed candidates, with evicted requests explicitly silent.
Repeated notes do not leak request capacity; different source identities do
consume it even at the same pitch. No hidden auto-resurrection frees or reassigns
a held stolen request.

There is no proof that64 records represent the full production input space:
16 MIDI channels x128 input keys already permit2048 logical inputs, before chord
components, local keys and generated/ARP output. Acoustic budget8 does not reduce
held logical ownership to8. Production needs compressed accepted-input markers
and explicit bounded rejection/admission rules, or a separately reviewed capacity.
Never derive ownership from raw physically held lists alone.

Instrumented maximum: **24,052 loop-body visits** for `om_pedal(&m,0,0)` in the
MONO burst test. Setup admits64 LIVE requests, distributes them cyclically over
four tracks at pitches20..83 on channel0, sets pedal, CC123-defers them, then
releases pedal. Eight-candidate eviction leaves silent logical requests; each
removal may rescan eligibility and select/rebind the remaining group. The same
peak is reproduced on repeated strict and optimized runs. It is an observed
maximum of tested traces, not the mathematical worst case or CPU cycles.

With R=64, C=8 candidates, T=4, S=8 slots/track, U=3 members and Q=8 queued/track,
ordinary lookup is O(R), candidate reconciliation O(C*R + U*(T*S+R)), and bulk
pedal/CC123/Stop may repeat reconciliation R times. Conservative instrumented
bounds from the loop nesting are: bind<=112, sync<=944, erase<=1024, on<=2120,
pedal/Stop<=65600, CC123<=69696, engine commit<=8840 visits. These loose bounds
include mutually exclusive paths and exceed measured traces. The test's65536
per-event assertion is a tested-workload guard, not a production scheduling cap
or proof that every possible modeled event fits that threshold. Some loops,
condition checks, library operations and invariant scans are not instrumented;
therefore these numbers are not complete instructions or elapsed-time bounds.
The host-only invariant checker itself is O(R²+T*S*R), outside modeled audio calls.

Potential reductions, not implemented: batch channel releases and reconcile each
dirty track once; index accepted requests/free slots instead of full lookup;
maintain per-pitch eligible counts or source masks with audited storage tradeoffs;
replay an indexed queue instead of repeatedly selecting minimum ticket; compress
live acceptance using existing input/chord tables. These require separate tests
for ordering, shared articulation, partial acceptance and stale-generation safety.
No per-sample ownership work, RNG or sample decoding is present in the model.

## Memory and stack qualification

| Component | Bytes / alignment / location |
|---|---|
| `om_request` |16; alignment8 native,4 tested32-bit;64 entries=1024 |
| `om_voice` binding |16; alignment8/4;4x8 entries=512 |
| `om_track` |16; alignment1;4 entries=64 |
| Channel pedal array |16 |
| Request/generation counters |16 |
| Four diagnostic event counters |16 |
| Loop-visit instrumentation counter |8 |
| Total caller-owned model |1656; alignment8/4 |
| Native optimized model object |text9403, data0, BSS0 bytes (`size`, includes read-only sections in text column) |
| Existing GRAIN/track/engine records |No changes |

Static assertions verify sizes and offsets on both host ABIs: voice1024,
track1536, pedal1600, next_request1616, operations1648. Diagnostic geometry objects
contain a caller-state symbol of1656 bytes, distinct from the state-free model
function object. The largest individual GCC `-O2 -fstack-usage` frame is112 bytes
(`om_on`), followed by96 (`bind_one`) and80 (`sync_mono`, `om_engine_commit`).
These are per-function host static frames, not call-chain high-water marks. For
example adding reported frames along on→activate→sync→bind→steal→silence→remove
is384 bytes, excluding caller, interrupts, sanitizer/test wrappers and library
frames; compiler inlining can make such addition conservative. No target stack
watermark or target call-chain bound was measured. The host harness itself uses
large static snapshots and test-side arrays; none is a proposed firmware buffer.

No heap or dynamic-sized arrays occur in the model. One caller-owned `om_model`
is1656 bytes; static zero-initialized placement would add that many BSS bytes
before any integration adapters, source acceptance maps, IRQ publication or
linker alignment. It must not be allocated as a local ISR object. Request/voice
records are explicitly16 bytes; no assumed grain padding, engine-buffer aliasing
or persistent bytes are reused. `om_result` is returned by value (24 native bytes,
20 on the tested32-bit ABI); it is not a persistent registry entry.

The geometry probes use native x86-64 and freestanding x86 `-m32`, **not JieLi**.
They are useful layout evidence but do not establish FM1 ABI, uint64 arithmetic
cost, linking, stack high-water usage or real-time safety. No target build was
performed. The module is not linked into production, so actual firmware code,
BSS, pool, stack, storage and callback deltas from this slice are zero.

Model geometry is `16*R+632`: R64=1656, R128=2680, R256=4728, R2292=37304 bytes.
Only geometry, not large-capacity behavior/performance, is qualified for the latter
three variants. The2292 sensitivity point is illustrative, not a proven exact
maximum of all input expansions. Even2048 tickets would require33400 bytes by
this geometry. Dense duplication of every MIDI press is not the intended design.
Removing host diagnostic counters could save24 bytes before alignment, while
compressed acceptance/group representations may save more but need proof.

`firmware/app.ld:14–21` defines RAM73728 bytes, POOL368640, XIP0x8DFBC and separate
RAMTEXT/NOINIT/stacks. Historical user-supplied target results were RAM42792 and
POOL328236, leaving30936 and40404 bytes respectively at that earlier revision.
Subtracting1656 from that historical RAM margin gives29280 bytes, **illustrative
only**: no current target map establishes that availability or a final integration
size. Existing51552-byte engine reservation is not spare ledger RAM and remains
unchanged. No pool/stack/NOINIT budget is borrowed.

## Exact future production integration points

All references below are to the committed baseline, not interrupted LFO2 edits.
These are required future hooks, none connected by G2a.3.

| Production path | Required ownership boundary and unproved gate |
|---|---|
| `firmware/src/voice.c:146` `voice_victim`; `:179` `voice_kill`; `:187` `voice_room`; `:201` `voice_reuse`; `:216` `voice_alloc`; `:293` `voice_start` | Preserve actual victim ranking, low-note protection, engine caps, fades and admission order. Invalidate the old binding before reuse; return explicit admission and private generation receipts. Do not use `vage` as a private token. Compare real allocator traces to model intent rather than replacing it with the test double. |
| `voice.c:339` `mono_play`, `:373` `mono_pick`, `:388` `mono_remove`, `:397` `trk_note_on`, `:444` `trk_note_off` | Shared owner-aware candidates and last-owner release in every mode, including partial UNISON and live mode changes. No remaining pitch-all-off release may bypass ownership on an enabled track. |
| `voice.c:402–410`, `:496–526` `engine_block` | Preserve owner/ticket through deferred admission and cancellation; decide explicit capacity/refusal policy and reset/replay ordering. No ownerless pitch-only replay. |
| `voice.c:583–609` `env_tick`, `:682` `track_render`; `fx.c:1150–1178` `mix_block` | C0 owns ledger. Reconcile C1 natural/one-shot retirement after existing `C1_WAIT()` before subsequent control mutation. Pass completion with captured generation, not just slot. No C1 writes into the ledger or volatile-only replacement for barriers. |
| `firmware/src/midi_control.c:76` `midi_release`, `:104` `midi_play`, `:129` `midi_note_event`, `:155` `midi_pedal_up` | Accepted input/component markers, repeated-key replace, original-track release and channel pedal identity. Attach only admitted/queued components, preserve partial chords and refusal outcomes. Raw held-note tables are not acoustic leases. |
| `midi_control.c:166` `midi_forget_track`, `:183` `midi_silence_track`, `:313–342` CC120/123/121/64, routing release `:368–383` | Scope controllers and all-origin destructive exceptions explicitly; remove unsafe CC123 all-off fallback only inside owned path. Reconcile accepted bookkeeping on route changes and lost events. |
| `firmware/src/chord.c:18–30`; `seq.c:670` `input_on`, `:685` `input_off`, `:758` `key_on`, `:776` `key_off` | Track each accepted expanded component and its source lifetime; distinguish ARP input chord from sounded ARP outputs. MIDI chord table24 x4 and local27 x4 cannot be treated as a single admitted pitch. |
| `seq.c:301` `arp_silence`, `:309` `arp_off`, `:431` `arp_fire`, `:895` `seq_release`, `:905` `seq_stop`, `:966–1050` note/ratchet paths | Carry GEN/ARP receipts through ties, retriggers, gates and Stop without changing timing/chance/RNG. One generated producer per lane. Preserve INT versus external-clock ARP stop semantics. |
| `seq.c:1348` `events_block`, panic `:1385–1410`; `ui.c:1128–1144` undo/reset; project restore | Publish bounded reset intent through existing safe control boundary; clear registry and producer receipts together. Track selection alone must not invalidate accepted ownership. |
| Protected `firmware/src/core.h`, `voice.c` and other dirty files | Do not overwrite, combine or certify the postponed LFO2 work. A later production slice needs explicit conflict handling/isolation and its own clean baseline qualification. |

The OFF branch must remain the authoritative legacy implementation, including
controller ordering, pending behavior, velocity/modulation, RNG and voice ages.
No owner maintenance/decoding is needed when all tracks are OFF. Arming must
prove both physical-input and allocator quiescence, not just model emptiness.
A default-off observation hook cannot assert safety until it sees every reuse,
steal, reset and both-core completion. Full mixer historical-state equality after
an enabled session is not promised; downstream effects retain natural histories.

## GO / NO-GO and next slice

- **GO — isolated bounded host proof:** required modeled lifecycle and fresh
  qualification pass, with explicit64-request limit, test-double scope and
  inherited regression failures. This is not a fix to production ownership.
- **GO — subsequent default-off hook implementation as a separately qualified
  slice:** start with allocator admission/steal/reset/generation observers and
  post-C1 retirement receipts in an isolated baseline. Do not route playback
  through ownership or change victim policy. Require exact disabled PCM/state,
  no RNG/age/decoder changes, ABI/layout assertions and complete lifecycle traces.
  This recommends the next bounded slice; it is not a claim
  that its production gates already pass. Protected dirty files must first be handled
  explicitly without overwriting them.
- **NO-GO — production playback activation:** real allocator conformance,
  input/chord acceptance capacity and refusal policy, pending/reset adapters,
  live voice-mode changes, all destructive controller paths and CPU2 concurrency
  remain unproved. Target link/map, stack and worst-case event/audio timing are
  required before FM1 qualification. A finite host loop count does not qualify
  the deadline. No event bank, creative lab feature or ARP UI work is authorized.

Smallest next slice: default-off generation/admission lifecycle observers only,
with independently tested receipts and post-render completion reconciliation.
Keep owned dispatch disabled until the complete producer/controller integration
passes all-mode survival tests; do not promote a partial pitch guard as a fix.

## Protected work verification

All24 protected files were checked against the recovered SHA256 values before
qualification and are checked again before and after the local commit. Canonical
manifest digest (sorted compact JSON of path→SHA256): `9d96973b71b713b023114ea98867a65eb9f9252a415a507b8d9e5b2d24078d45`.
External manifest: `/tmp/g2a3-protected-approved.json`; qualification snapshots
also record all dirty/untracked input hashes. The resulting worktree intentionally
retains those unrelated changes; it must not be described as clean.
