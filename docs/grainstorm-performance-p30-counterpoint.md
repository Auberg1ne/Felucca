# GRAINSTORM P3.0 — Musical counterpoint

Parent: `5e5ff6e6350a04898cfdd2300764beb31aca3516` (P2.0).
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Branch: `feat/grainstorm-performance-p30-counterpoint`.

## Musical contract

`FELUCCA_GRAINSTORM_COUNTERPOINT` defaults to **0** and requires ALPHA, HOLD and
RELEASE infrastructure. All four source links default to FOLLOW. No automatic
PLAY, HOLD or RELEASE activation has been added.

| Relationship | Proposed generated pitch |
|---|---|
| FOLLOW | Exact existing source pitch, through the authoritative `ga_admit()` |
| ANSWER | Source pitch + signed interval, clamped to MIDI 0–127 |
| CONTRAST, uninitialized | Current source pitch |
| CONTRAST, initialized | Previous admitted response − (current source − previous admitted source), clamped to 0–127 |

ANSWER exposes −24..+24 semitones, initially +7. This is fixed transposition, not
scale-aware harmony. There is no random pitch selection or new RNG stream.

CONTRAST stores only the source and response of the **last successfully admitted**
response on that source link. Both values commit together only if `ga_admit()`
succeeds. Probability misses and admission refusals update neither. Thus
60,64,67,65 yields 60,56,53,55 when all four proposals are admitted. A repeated
source pitch repeats the prior response. At a range boundary the clamped response
is committed; subsequent contrary motion starts from that clamped value. There
is no wrapping, retry, delayed phrase or compensation for rejected notes.

PRESS, RELEASE and continuing HOLD use the same relationship and history for a
source link. In particular, repeated HOLD responses to an unchanged seed retain
the same CONTRAST response until a different source pitch is successfully used.
Only newly proposed STORM responses are transformed. LIVE/SEQ pitches and already
admitted generated notes, due times, tickets and acoustic bindings are untouched.

## Source-grounded integration

- `grainstorm_alpha.h`: `ga_config_t` has four relationship bytes and four signed
  interval bytes under the new gate. `ga_configure()` validates all fields before
  changing history or copying configuration. PRESS calls `GCP_ADMIT()` only after
  the existing probability decision. PLAY/STOP and domain cleanup reset history.
- `grainstorm_counterpoint.h`: nine-byte C0-owned history; `gcp_configure()`,
  `gcp_scope()`, pure `gcp_pitch()`, and non-inlined `gcp_admit()`. This wrapper calls
  the existing single `ga_admit()`; it does not duplicate its implementation.
- `grainstorm_hold.h` / `grainstorm_release.h`: substitute the same admission
  adapter after their existing probability decisions, without moving arbitration
  or RNG draws. The existing project fence clears counterpoint at serialized C0.
- `midi_control.c` / `seq.c`: existing CC, route, panic and overflow boundaries also
  clear the relevant new history. Existing cleanup/ownership decisions do not change.
- `grainstorm_mailbox.h`: complete runtime configuration travels in the existing
  immutable A2 packet and coherent status snapshot. No new transport, lock,
  interrupt masking or shared C1 state. Foreground cannot mutate `gcp`.
- `params.c` / `ui_grainstorm.c` / `ui_grainstorm_draw.c`: append a RELATION page,
  preserving every existing page index and graph ID. The new graph ID is appended
  too. `g2_page()`, `g2_edit()`, `g2_config_equal()` and the existing drawing cache
  handle the page. These are runtime controls, not musical parameter IDs.
- `ownership_shadow.h` / `tools/build.py`: default-off gate and dependency checks.
  Disabled admission macros expand to the original calls without evaluating the
  additional source argument.

No allocator policy, ownership identity/revision validation, DSP, modulation,
engine submodule, factory/user samples, project/preset serialization or editor
protocol changes. Parameter count119, sources0–10 and destinations0–29 remain.
All-GRAIN / voice-mode activation restrictions remain authoritative.

## History lifecycle

| Event | Policy |
|---|---|
| Explicit PLAY accepted by the existing command path | Clear all histories, including an explicit PLAY while already playing |
| STOP | Clear immediately at C0, then existing scoped cancellation/drain |
| Target track, relationship or interval edit | Clear that source link; active generated notes finish normally |
| Source/target participation bit changes | Clear every affected link on either removal or re-entry |
| UI selects another source to edit | No musical change or history reset |
| Ordinary sample/personality/engine parameter edits within the valid domain | Retain history; source identities are fixed track links, not sample IDs |
| ENERGY zero, LINK probability edit/zero, source or target mute | Suspend as before; retain history without advancement |
| HOLD OFF / RELEASE OFF | Retain shared relationship history for the other gestures; existing gesture fences unchanged |
| Project restoration | Clear at the existing C0 project-fence consumer before event processing; no asynchronous history writes or queue flush |
| Ownership not PLAYING/OWNED, unsupported engine/mode/domain | Clear all; existing activation/drain restrictions remain |
| Panic / input overflow / route change | Clear all histories |
| CC120 / CC123 | Clear source links whose source or target is in the existing MIDI target-track mask |
| Normal note-off / sustain / acoustic completion | No special counterpoint reset; accepted RELEASE follows P2.0 physical-release eligibility |
| Transport STOP | No new history authority; existing transport/ownership behavior retained |

An interval edit resets its link even if that interval is currently unused by
FOLLOW/CONTRAST. This makes pitch-configuration edits an explicit restart point.
Source/target mute and probability failure never create hidden melodic drift.
Histories are not ownership records and are never inferred from pitch or ENV.

Project clearing is a boundary reset, not a new input-discard policy: subsequent
accepted PRESS activity follows the unchanged A1/P2 event contract. HOLD and
RELEASE retain their acknowledged restoration fences. No additional stale-input
queue, event replay or deferred capture has been introduced.

## Bounded work and compatibility

The transform performs constant-size integer arithmetic. Intermediate pitch is
bounded to −127..254 for CONTRAST and −24..151 for ANSWER; it is clamped before
admission. Four source histories are the entire melodic memory.

The shared limits remain four concurrent STORM requests, one accounted admission
attempt per control block, frame spacing `(FS+11)/12` and >=84 ms spacing, no forced
stealing, and PRESS > RELEASE > HOLD. Multiple PRESS probability successes may
call the adapter in one block; the existing admission path refuses later calls
by its rate guard. No new cap or scheduler changes are implied. HOLD/RELEASE
continue their single bounded opportunity after direct processing.

Configuration validates four links then checks four links for reset. Scoped
cleanup scans four links. Domain checking reuses `ow_configuration(1)` at the C0
post-join stage. There are no additional sample reads, decoder traversals,
per-sample operations, queues, allocations or C1 communication. No total IRQ-time
bound follows from these operation counts or from the unchanged MIDI queue drain.

FOLLOW performs no history commits and consumes no additional probability RNG.
The compiled-out production TU has exact native compiler assembly/data identity
with the parent in ordinary, ALPHA+HOLD+RELEASE and T2/T3 configurations. With the
feature compiled in, comparisons normalize only the newly added runtime config
fields; every legacy GA field, PCM, RNG, grain/decoder, allocator and ownership
history remains compared. New history has no musical role in FOLLOW.

## Hardware UI

RELATION is appended to the existing ARP/STORM navigation family after INFO.
STORM, LINKS1, LINKS2 and INFO mappings, including INFO K3 HOLD and K4 RELEASE,
are unchanged. Legacy ARP pages remain hidden as before.

- K1 selects the source link G1–G4.
- K2 selects FOLLOW / ANSWER / CONTRAST.
- K3 edits the stored ANSWER interval, clamped to −24..+24. Its stored value remains
  visible when another relationship is selected; it is musically used only by ANSWER.
- K4 displays the configured destination read-only. Edit that destination on LINKS.

Rows show source, destination and desired relationship; ANSWER rows also show the
interval. Runtime status is confirmed by the existing snapshot. CONFIG APPLIED /
EDIT PENDING distinguishes desired edits from confirmed configuration. No page
entry restarts the runtime. Permitted engine editing and navigation remain live.

Rendering uses the existing 240×240 LCD/canvas lifecycle, fonts, knobs and theme.
No new framebuffer or assets. Cache comparisons include the selected source and
all configuration fields; snapshot serial alone does not force redraw. PNGs in
`grainstorm-p30-screens/` decode actual firmware RGB565 host rendering in its
big-endian wire order. They are not physical LCD qualification or mockups.

## Fresh host qualification

See `grainstorm-performance-p30-results.json` for commands, raw outputs, hashes,
resource reports and complete changed-file inventory.

- 96 exact-parent frozen PCM/state pairs; compiled-out production TU identity in
  three profiles, including ALPHA+HOLD+RELEASE and T2/T3.
- 20 active PRESS/HOLD FOLLOW histories plus 20 active RELEASE FOLLOW histories
  compared against P2.0. Legacy configuration/state is serialized explicitly to
  exclude only the new config fields. RELEASE comparisons additionally hash `gp`
  and physical/allocator state throughout rendering. No old golden files change.
- Real allocator/gesture suite: 34,564,320 checks, all four voice modes, every
  source/target pair including self-links, negative/positive ANSWER, deterministic
  CONTRAST melody, repetition, refusal, full STORM capacity, shared owners,
  sustain, local/MIDI/chords, cleanup, STOP, project and unsupported-mode resets.
- 2,172,421 strict integer/history checks: exhaustive MIDI source/history/response
  combinations and signed ANSWER intervals, clamping, pure proposals, commit only
  on admission, invalid inputs, config validation and scoped clearing.
- Strict new control path plus reused acknowledged command tests under ASan/UBSan;
  100,000 OFF/ON epochs and 100,000 concurrent actions also run under TSan.
- Extended configuration/status: 100,000 STOP cycles and 100,000 concurrent edits,
  independently patterned relationship and interval bytes, under ASan/UBSan and
  TSan. Unsupported configurations fail before changing live state/history.
- 180 audible rendering cases: 3 relationships × 3 gestures × 5 S1 sources × 4
  personalities. Each renders eight source events, with nonzero audio, valid
  bounded state, distinct PCM hashes for all three relationships and exact replay.
  HOLD may legitimately admit more than eight continuing responses. This is
  deterministic audio evidence, not human listening acceptance.
- 144 actual CPU2 success/refusal/fallback histories: four modes × four failure
  configurations × three tested splits × three relationships, each replayed.
- 1,368,829 UI checks: real encoders, complete mailbox updates, interval bounds,
  read-only K4, navigation and active edits; 1,000 serial-only frames produce zero
  redraws. Screen bounds and deterministic captures pass.
- Unchanged A1 suite: 133,523,925 checks with deterministic randomized lifecycle
  replay. Unchanged A2/HOLD suite: 16,320,979 lifecycle checks, including A2's
  479,467 UI/integration checks and the 262,144-block HOLD soak. The soak retains
  P2's PCM hash `348d92f8bd678756` and 2,265 attempts under compiled-in FOLLOW.
- Build gate preflight: default OFF, invalid-value rejection, missing prerequisite
  rejection and correct enabled CFLAGS pass without attempting target compilation.
- Existing T1, T2 helpers/HAL/audio, T3 snapshots/capture, ownership lifecycle,
  envelope, gate, filter matrix/transition/response, browser matrix and actual
  register-access validator pass.

Full audio fixtures retain the inherited signed-overflow/shift exclusions used
by P2.0; strict new arithmetic, transport/snapshot and applicable control tests
have no such exclusions. Existing DSP is not claimed to be entirely UBSan-clean.
Historical pre-S1 sample goldens and the documented S1 storage fixture limitations
are unchanged; unrelated failures were not repaired or rebaselined. No new
regression was identified in the applicable fresh gates.

### Reproduction

Use this checkout with the pinned engine and S1 generated 22 kHz headers. Parent
is a separate clean P2.0 checkout with the same headers. Output paths must be new
and outside both trees.

```sh
python tests/run_grainstorm_counterpoint.py --out /tmp/p30-control
python tests/run_grainstorm_counterpoint_audio.py --out /tmp/p30-audio
python tests/run_grainstorm_counterpoint_cpu2.py --out /tmp/p30-cpu2
python tests/run_grainstorm_counterpoint_ui.py --out /tmp/p30-ui
python tests/run_grainstorm_counterpoint_legacy.py --out /tmp/p30-legacy
python tests/run_grainstorm_p30_compat.py --parent-tree /path/to/clean-P2 --out /tmp/p30-compat
python tests/run_grainstorm_counterpoint_active_compat.py --parent-tree /path/to/clean-P2 --out /tmp/p30-active
python tests/run_grainstorm_counterpoint_resources.py --parent-tree /path/to/clean-P2 --out /tmp/p30-native
PYTHONDONTWRITEBYTECODE=1 python tests/run_grainstorm_hold_regressions.py --out /tmp/p30-regressions
```

## Resource evidence and remaining target work

Matched GCC 14.2 `-Os` native full-UI executables use the **same P2 UI harness**,
with the candidate counterpoint gate enabled: text **+1,712 B**, rodata **+64 B**,
data **0**, linked BSS **+64 B** including native alignment. UI drawing/control
paths are retained. The smaller A2 harness is separately recorded; it is not the
basis for these full-UI deltas. One `ga_admit()` implementation remains in each
native image, plus the small non-inlined counterpoint wrapper.

| Native object | P2 | P3 |
|---|---:|---:|
| C0 counterpoint history | 0 | 9 B |
| `ga_config_t` | 16 | 24 B |
| Complete `ga` runtime | 160 | 168 B |
| Existing A2 packet | 24 | 32 B |
| Existing A2 status | 56 | 64 B |
| Existing A2 mailbox | 100 | 116 B |
| Foreground state | 96 | 112 B |
| Drawing cache | 52 | 60 B |

No new command mailbox is allocated. Config bytes are carried by the existing
one. Native compiler frames: `gcp_admit` 48 B; `gcp_scope` 24 B; `ga_configure`
8→40 B; `ga_admit` remains 256 B; `ga_live` and `ga_block` remain 80 B;
`mix_block` remains 304 B in this harness. `g2_draw` is 304→288 B, a compiler
frame difference, not a whole-stack improvement. These are individual frames,
not stack high-water or a complete nested bound. The extra wrapper call has an
additional frame; no FM1 call/stack cost is measured here.

No local JieLi target build or physical qualification was performed. The supplied
P2.0 FM1 OTA0 application 500,712 / 581,564 B (80,852 B headroom), RAM 52,312 /
73,728 B and pool 333,096 / 368,640 B remain **parent measurements**. Host bytes
cannot establish P3 target fit. Numerical physical stack, complete IRQ bound,
actual shedding, listening acceptance and OTA1 remain open.

From the verified P3 checkout in the real SDK/toolchain environment:

```sh
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
set -o pipefail
# Enabled OTA0; preserve CPU2, samples, artwork and all compact wrapper flags.
FELUCCA_SIZE=1 FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1 \
FELUCCA_GRAINSTORM_RELEASE=1 FELUCCA_GRAINSTORM_COUNTERPOINT=1 \
FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 \
./build_coffee_grains.sh 2>&1 | tee p30-enabled-ota0.log
```

In a **separate clean worktree** at the same P3 commit, run the disabled comparison:

```sh
set -o pipefail
FELUCCA_SIZE=1 FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1 \
FELUCCA_GRAINSTORM_RELEASE=1 FELUCCA_GRAINSTORM_COUNTERPOINT=0 \
FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 \
./build_coffee_grains.sh 2>&1 | tee p30-disabled-ota0.log
```

Verify the disabled target app against P2.0 using identical toolchain/dependencies.
Collect actual linked sections/symbols, RAM/pool, validators, warnings, hashes and
stack/disassembly evidence. Do not infer full IRQ or physical stack safety from
successful linking or functional acceptance. No firmware package/installation,
merge, flashing or public release is authorized by this source checkpoint.

## Preservation and limits

The original 24-file manifest remains unavailable; no claim of its verification
is made. Previously recorded worktree HEAD/status/index and artifact SHA256
checks are retained in the machine-readable report, with clean S1 and P2 parents.
Samples and the generated S1 sample header remain unchanged. No suspended LFO2,
PB-O1, PB-M1 or earlier GRAINSTORM worktree is incorporated or modified.

This slice contains FOLLOW/ANSWER/CONTRAST only. There is no scale harmony engine,
recursive LINK, phrase queue, new sequencer, advanced conducting, DNA, GEL,
persistence or per-gesture relationship selection. Dense/mono ownership conflicts
can still refuse generated proposals under the existing safety rules; histories
then remain unchanged and no response is retried.

Raw qualification archive: `/workspace/artifacts/grainstorm-performance-p30-counterpoint/host-evidence.tar.gz`.
SHA256: `3be02d0ae9ec8bd2140cf7b2df15ca63448871a9f5b6f32e665b02aac38fa1b2`.
The JSON report includes the complete changed-file inventory and implementation
SHA256 fingerprints. No target firmware artifact was created.
