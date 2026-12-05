# GRAINSTORM ALPHA A1 — bounded event runtime

## Checkpoint and scope

Parent: `4be47769fd22caf2b28d8a9fec47fe24d1710539` (qualified T3 foundation).
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Branch: `feat/grainstorm-alpha-a1`.

PB-M1 `09299df6002b76a3a75c66aacd709c3c25a4ff6d` and PB-O1
`97dc15cff4c49d3965782909371d59a958396a72` remain separate. The GRAIN DSP,
modulation implementation, allocator, CPU2 scheduler, persistence, parameter
namespace and UI are unchanged. This is actual firmware input/allocator/renderer
integration, not a second ownership model or standalone sequencer simulation.

`FELUCCA_GRAINSTORM_ALPHA` defaults to0. Enabled builds require the existing
qualified lifecycle/owned-input/release configuration. `tools/build.py` adds those
explicit foundation defines when ALPHA=1; T1 must be disabled (two competing
activation callers are rejected). No automatic PLAY occurs at boot. There is no
new operator UI or protocol. A2 must supply a separately qualified serialized
control publisher/UI caller before ordinary firmware is hardware-playable.

## Runtime contract and interface

All calls below are internal to the monolithic firmware TU and must execute on
C0 at a serialized, joined control boundary. They are **not** asynchronous
foreground setters. A future UI must publish commands/configuration at that
boundary; it may not write this multi-field state concurrently with audio.

| Symbol | Contract |
|---|---|
| `ga_configure(const ga_config_t*)` | Validate complete config before copying; reject atomically |
| `ga_play()` | Request PLAY; preserve configuration, RNG, active requests and timebase |
| `ga_stop()` | Fence generation immediately; request existing nonblocking deactivation/drain |
| `ga_seed(uint32_t)` | Explicit deterministic nonzero seed, only while IDLE with no pending command |
| `ga.state`, `ow_state.status` | C0 status: IDLE/STARTING/PLAYING/DRAINING/BLOCKED/FAULT and foundation result |
| `ga_block(n)` | Previous block already joined: service required releases/control before events |
| `ga_live(ticket)` | Observe only completed accepted LOCAL/MIDI transactions during this event window |
| `ga_after()` | After existing current-block join, reconciliation and ownership poll; settle status |

`ga_config_t` contains:

- `mask`: participating source **and** destination tracks, four low bits;0 is valid.
- `energy`:0–127, probability of an eligible LIVE input producing a response.
- `target[4]`: one directional target0–3 per source track; self-links are allowed.
- `link[4]`: independent edge probability0–127 per source.
- `duration`: independent generated-note lifetime in audio frames, CTL32 through4FS.

On first PLAY without explicit configuration, engineering defaults are mask15,
ENERGY64, cyclic links0→1→2→3→0 with probability64, durationFS/4. These are runtime
values, not stored instrument defaults or new musical parameter IDs. Changes
apply without restart; existing deadlines retain their spawn-time duration.

Response pitch is the first **actually accepted, eligible, acoustically bound**
component of the LIVE chord, not necessarily its raw root. Velocity follows the
source's effective accepted note velocity. One chord transaction produces at
most one response. Pending-only/refused/lost components generate no response;
there is no delayed response on replay. Generated events are internal only,
without MIDI OUT echo. SEQ/ARP/STORM producers cannot trigger another LINK.
Mask/probability/rate/capacity/eligibility failures are SKIP, never deferred work.
The existing input order decides simultaneous-event priority; no fairness queue
or recursive generative graph is introduced.

ENERGY and LINK127 always pass their probability stage;0 always suppresses it.
Intermediate thresholds use two byte lanes of one private xorshift32 draw,
scaled to0–126. Configured masked-out inputs do not draw. All generator choices
use A1's own RNG; synthesis randomness is never borrowed for probability.

The existing matrix `mod_note` normally advances a global note-RAND seed. A1
lends it a separate A1-owned event-RAND context during the synchronous GRAIN-only
new-voice transaction and restores the original seed unconditionally before
another input or C1 dispatch. `mod.c` and its algorithms are unchanged. This is
safe only under the documented C0 event-window/no-pending/no-ARP constraints;
TIMER5 does not dispatch notes. Tests check `mod_seed` and `gr_rng` are unchanged
by generated admission itself. Subsequent synthesis of additional sounding
grains naturally performs its normal engine RNG/decoder work; no claim is made
that active A1 has the same rendered synthesis history as a performance with
those notes absent. Shared admissions do not retrigger or draw note-RAND.

## Bounds and ownership

- One admission attempt per CTL32 block.
- At least `ceil(FS/12)` audio frames **and84 firmware milliseconds** between
  attempts, including refusals.13 attempts require at least1008 ms: no more
  than12 in a rolling firmware-clock second, even on callback catch-up.
- Milliseconds use the existing TIMER5-updated `fm1_ms`; no new timer/IRQ.
  Unsigned subtraction handles wrap. A delayed/frozen millisecond clock makes
  admission more conservative; actual clock accuracy remains a target prerequisite.
- At most four STORM logical requests, counting other existing STORM requests.
- Exactly one LINK hop; no event queue, retry or retained admission intent.
- Four ticket/deadline records. They are lifecycle timers, not duplicated voice
  ownership or generation/revision storage. The existing ledger remains authority.
- Required release, cancellation and drain ignore admission/probability budgets.
  An unfinished input packet delays mutation until packet completion, never spins.

Pure preflight precedes any destructive action: full ownership health/scope,
current engine/mode, absence of engine fade/pending replay, target mute, free
ledger request/component reservation, key collision, group capacity and physical
voice eligibility. The existing bounded `ad_begin`/`ot_ready` transaction reserves
logical storage before `ol_prepare` and dispatch. A refusal never calls the
allocator, repeated-note OFF, victim ranking or synthesis RNG.

A verified eligible same-pitch group admits a **logical shared owner** through
`IO_SHARED`, without acoustic retrigger. Otherwise POLY requires an unused
physical slot and shared-budget headroom. MONO/LEGATO/UNISON require a completely
quiet track/candidate stack and sufficient shared budget for every voice that
`mono_play` will start. Active nonmatching mono notes, incomplete groups, fading
slots and prospective steals are SKIP. This is an A1 admission restriction,
**not** an allocator policy change. Admitted calls assert no stolen, partial,
queued, refused or fault result. An unexpected invariant failure fences A1 and
requests drain; tests treat it as a failure, not a supported recovery shortcut.

Full64-bit tickets identify releases. The foundation validates acoustic group
generations and binding revisions; A1 never releases a guessed pitch. After
reliable invalidation, an A1 request whose every component is `OL_LOST` and has
no group or pending binding may be retired by the existing logical release API.
That retirement cannot touch replacement voices or unrelated logical owners.
This handles engine reset/steal tombstones which the engine-scoped acoustic
release path intentionally refuses. No identity field or ledger capacity shrinks.

STOP uses the existing OFF→OWNED→DRAIN→OFF lifecycle, cancelling only STORM.
LIVE/SEQ owners and downstream effect histories continue; held keys/pedals and
ordinary acoustic release tails can keep DRAIN active indefinitely. PLAY while
not quiescent is BLOCKED. No forced reset or bypass of the activation proof.

**Inherited domain restrictions remain:** activation requires all four tracks
GRAIN, ARP/HOLD off, no active input/sequence/pending/chain activity, and a quiet
allocator/ledger. Voice-mode configuration is frozen during OWNED. Breaking the
mode/engine contract enters DRAIN; a mode mismatch with still-bound owners may
require restoring the original mode or explicit existing panic/reset before it
can settle. A1 never guesses a release under a different allocator mode.
Engine-invalidated STORM tombstones are safely retired as described above.
A participation mask is not permission to broaden this foundation domain.

Panic/CC120 retain their existing destructive scopes and do not replay A1 notes.
CC123 and sustain retain LIVE ownership semantics. A panic may leave the runtime
armed for genuinely new LIVE input; there is no autonomous event generation.
Existing transport stop still cancels SEQ, not a separate STORM producer.

## Integration and concurrency

- `ownership_shadow.h`: default gate, dependency checks and erased-off hook macros.
- `fx.c::mix_block`: A1 block entry before `events_block`, close event window
  before C1 dispatch, status settlement after existing joined ownership hooks.
- `seq.c::ot_key_press`: save accepted result, then observe its committed ticket
  **after** the outer keyboard transaction. Never change its return value based
  on a subsequent STORM refusal.
- `midi_control.c::midi_note_event`: observe the committed MIDI ticket after
  MIDI identity/controller/chord updates and `AD_END`.
- `seq.c` includes `grainstorm_alpha.h` after qualified lifecycle definitions.

C0 owns every A1 write. C1 reads neither config, RNG nor deadline records.
No synchronization primitive, lock, busy-wait, allocation, logging, flash write,
parameter overlay, modulation route or UI lifetime dependency is introduced.
No source-head, grain scheduling, filter, envelope, voice limit or decoder code
is changed. Note-on/off musical events naturally cause their ordinary DSP work.

## Qualification and reproduction

Use the exact clean parent with the pinned engine and identical generated inputs.
Outputs must be outside source. See machine-readable
`grainstorm-alpha-a1-results.json` for raw outputs, hashes and native measurements.

```sh
python3 tests/run_grainstorm_alpha.py --parent-tree /absolute/clean/t3-parent --out /tmp/a1-new
python3 tests/run_grainstorm_alpha_bench.py --out /tmp/a1-bench-new
python3 tests/run_grainstorm_t1.py --baseline-tree /absolute/clean/f1 --out /tmp/a1-t1-new
python3 tests/run_grainstorm_t2.py --parent-tree /absolute/clean/t1 --t1-results /tmp/a1-t1-new --out /tmp/a1-t2-new
python3 tests/run_grainstorm_t3.py --parent-tree /absolute/clean/t21 --t2-results /tmp/a1-t2-new --out /tmp/a1-t3-new
python3 tests/run_grain_mod_dest.py --out /tmp/a1-matrix-new
```

The existing scripts enforce their historical oracle SHAs. Strict new-code
compiler warning checks preserve the unchanged legacy warning log and reject
warnings attributed to the A1 module/test. The dedicated control/ownership probe
uses ASan/UBSan with **no numeric exclusions**. Rendered integration tests retain
the established legacy DSP signed-overflow/shift exclusions; that is not a claim
of blanket strict numerical cleanliness for old DSP.

Additional unchanged strict suites: filter transitions, frequency response,
short envelopes, STUTTER gate, filter smoothing, CHAOS, CLOUD width, GRC
persistence/NOR and stable editor. Their executable commands are retained with
raw logs; compile each with the repository's existing sanitizer flags. No golden
or storage fixture is regenerated.

## Target status and build preparation

No target toolchain or hardware measurements are available here. Native results
cannot establish FM1 link fit, stack high-water, IRQ deadlines, CPU2 hardware
visibility or physical halt effectiveness. OTA1 remains a **production
requirement**, not waived because OTA0 is convenient for engineering. Previously
reported OTA1 FOUNDATION overflow is unresolved; A1 must be linked/measured with
editor/updater features intact before claiming production readiness.

The existing compact wrapper builds an unarmed A1 engineering image:

```sh
FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 \
  FELUCCA_SIZE=1 ./build_coffee_grains.sh
```

It preserves compact OTA0 flags and does **not** inject T1. Do not combine with
old Python CFLAGS recipes that force `FELUCCA_GRAINSTORM_T1=1`. For an OTA1 link
check, preserve the other compact switches:

```sh
FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 \
FELUCCA_SLICE=0 FELUCCA_ICONS=0 FELUCCA_CDC=0 FELUCCA_UAC=0 FELUCCA_CPU2=1 \
FELUCCA_OTA=1 FELUCCA_FLASH=1 FELUCCA_FACTORY_22K=1 FELUCCA_BOOT_ART=1 \
FELUCCA_HOME_ART=1 FELUCCA_SIZE=1 ./build.sh
```

No installation, flashing, release package or automatic PLAY caller is provided.
The next slice is a separately qualified serialized control publisher/caller,
followed by real target resource/deadline tests; no ALPHA feature expansion is
implicitly authorized.

## Fresh results and resource evidence

Final unchanged-source run: `/tmp/a1-complete`. Main functional checks:
**133,523,925**, deterministic event-trace replay `b9a7a9fd79f7d8d0`.
The strict control/ownership probe passed1856 checks without DSP numeric
exclusions. All48 actual threaded C1 histories (four modes × normal/refused/
failed/partial jobs × automatic/rotating/fixed split) passed and replayed exactly.
All96 parent/enabled-idle PCM, RNG, grain, admission and decoder signatures match.
Complete default-off native firmware TU assembly/data definitions match the exact
parent in both ordinary and FOUNDATION-enabled configurations. Original T3's
matched native executable-section/data/BSS comparisons also pass. No target
binary identity claim is made without a target build.

The main suite includes16,384 randomized control blocks and two20,000-block
replays. An additional64-cycle,262,144-block randomized lifecycle soak passed
**747,361,074 checks**, about190 seconds of modeled audio time, across all four
voice modes, track/page changes, sustain, CC120/123, panic and live controls.
The observed randomized peak was3 STORM owners; the dedicated capacity fixture
explicitly fills all4 and refuses the fifth. Full96-request,288-component and
physical/global-capacity refusal tests preserve exact pre-attempt musical and
ownership state. Required releases continue under zero ENERGY/mask and saturated
admission counters. Millisecond/frame wrap and pending activation are tested.

Fresh existing gates passed:

- T1 caller18,412,832 checks, lifecycle738,596,112 CPU2 cases and wet-tail proof.
- T2 16,258,904 strict helper checks, actual HAL publication/wait/fault tests,
  IRQ/exclusive-metric checks and96 legacy PCM/state pairs.
- T3 snapshot/capture/UI/CPU2/default-off gates and ThreadSanitizer publication.
- Matrix1,735,962 checks,573 editor/preset checks, browser30-ID parity and29
  dualcore scenes.
- Filter transition3,553,312; response612; short-envelope152,924,099;
  STUTTER gate42,069,041; smoothing8738; CHAOS3,804,742; CLOUD46,783,560;
  GRC persistence/NOR109,035; stable editor2909.

Native GCC14.2 x86-64, matched active-caller benchmark, A1 versus the same
FOUNDATION configuration without A1: **+3315 text, +32 rodata, +0 data,
+192 linked BSS bytes**. The C0 runtime object itself is160 bytes on this ABI
(config16, four ticket/deadline records16 each, clocks/RNG/counters/flags);
linked alignment accounts for the difference. Target64-bit alignment and linker
padding require the actual map; these numbers are not pi32v2 estimates or
measurements. No per-track/per-grain state, engine reservation, pool or audio
buffer allocation is added. No heap is used.

Native `-Os -fstack-usage`: existing `mix_block` remains272 B, MIDI note handler
128 B; new `ga_block`80 B, `ga_live`256 B (inlined admission/allocator result
transport), request lookup8 B. These are compiler frame sizes, not stack
high-water marks or complete call-chain bounds.

Five interleaved repetitions, median **ns/output frame**:

| Tracks | A1 idle baseline/on | Active baseline/on |
|---|---|---|
| 1 |90.078 /92.710 |90.300 /277.195 |
| 4 |244.405 /237.759 |242.659 /402.760 |

Idle PCM hashes match. Small negative differences are noise/layout, not speedup
claims. Active renders include additional sounding grains and ordinary ownership
work, not just dispatcher overhead; each active case accepted218 responses over
32768 blocks. The native clock is derived from modeled audio time; production
uses the existing millisecond counter. Raw repetitions are retained. Nothing
here proves FM1 utilization or callback deadline safety.

### Bounded work analysis

No new runtime loop depends on accumulated event backlog. At block entry at
most4 ticket/deadline slots are inspected. Ticket lookup scans at most96 ledger
requests; lost-request retirement follows at most4 indexed components. Required
release and STOP delegate to the existing bounded identity-validated foundation
functions; their scans remain96 requests/288 components/32 groups and existing
finite four-track/eight-voice loops. They are not subject to admission throttling.

One prospective accepted-input response scans at most96 requests to validate
its ticket and at most4 components/32 bound slots for source eligibility. Once
an attempt is charged, preflight scans at most96 requests for STORM count,
96 key identities,96 mode owners,32 groups/slots, four tracks/eight voices,
plus the existing fixed bitmap reservation and transaction/reconciliation work.
No allocator preflight occurs on a rate-limited attempt. Multiple incoming LIVE
transactions still pay bounded observation/probability costs in the existing
input loop; its existing queue/burst bounds are not replaced with a new queue.
These are iteration bounds, **not target cycles**. Bulk drain cost and worst
input bursts need actual target stack/deadline measurement.

### Inherited limits and outstanding gates

Historical frozen sample-header SHA256 is
`8444552c1f812cbceff91fc9b94dac7fdccfced5674eab7275e964cd1da4eea8`;
the available parent/candidate header is
`d11d8b94409b3403a9d315063458e9cd83843a9c9c5f5776302043d7db228829`.
All24 historical golden PCM inputs mismatch on the exact parent as well.
The historical generated ADPCM header is absent. These are inherited-input gaps,
not A1 regressions; no reference was regenerated. Exact-parent comparisons use
identical available headers and pass. Legacy numeric/warning exclusions remain
explicit above. A standalone full `ui_test.c` main also has the existing GRAIN-only
FM6 `fop_op` compilation issue; focused UI/editor and framework runners avoid that
unrelated profile. It was not repaired or counted as a passing gate.

Native full firmware C generation with ALPHA+T2+T3 enabled passed front-end and
architectural MMIO checks; this deliberately keeps target assembly as text and
is **not** a JieLi build/link. Actual FM1 enabled/disabled binaries, section/pool
maps, RAM/C1 no-call validators, stack watermarks, clock accuracy and callback
measurements remain outstanding. OTA1 headroom is a production blocker until
measured/resolved without removing required features. No target compiler was
installed or downloaded.

Original24 protected fingerprints remain unavailable. Accessible H13, T3,
PB-M1 and PB-O1 worktrees remain unchanged and clean; their exact HEADs and known
H13 index fingerprint are recorded. No claim is made about missing historical
manifest entries.

**GO:** isolated default-off host-qualified A1 checkpoint. **NO-GO:** production
activation, unrestricted mode/engine transitions, OTA1/stack/deadline/hardware
qualification, or an unreviewed asynchronous UI caller.

### Longer soak recipe

After the same compiler flags used by `run_grainstorm_alpha.py`:

```sh
mkdir -p /tmp/a1-soak-new
python3 - <<'PY'
from pathlib import Path
r=Path.cwd()
s=(r/'tests/grainstorm_alpha_test.c').read_text().replace('"ownership_shadow_test.c"','"'+str(r/'tests/ownership_shadow_test.c')+'"')
s=s[:s.index('int main(void)')]+'int main(void){randomized();printf("A1 long soak checks=%u\\n",checks);return 0;}\n'
s=s.replace('cycle<16','cycle<64').replace('b<1024','b<4096').replace('16384 blocks','262144 blocks')
Path('/tmp/a1-soak-new/soak.c').write_text(s)
PY
cc -O1 -g -w -Wno-implicit-function-declaration -ffp-contract=off \
 -Ibuild/gen -Ifirmware/src -Itests -DFELUCCA_GRAINSTORM_ALPHA=1 \
 -DFELUCCA_VOICE_LIFECYCLE=1 -DFELUCCA_OWNERSHIP_SHADOW=1 \
 -DFELUCCA_STAGED_INPUT=1 -DFELUCCA_OWNED_INPUT_TEST=1 \
 -DFELUCCA_OWNED_RELEASE_TEST=1 -DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1 \
 -fsanitize=address,undefined -fno-sanitize=signed-integer-overflow,shift \
 -fno-sanitize-recover=all /tmp/a1-soak-new/soak.c -lm -o /tmp/a1-soak-new/soak
/tmp/a1-soak-new/soak
```

Changed files (only this isolated slice):

- `firmware/src/grainstorm_alpha.h`: bounded runtime and private control API.
- `firmware/src/ownership_shadow.h`: gate/dependency declarations and erased-off hooks.
- `firmware/src/fx.c`: joined/event-window runtime boundaries.
- `firmware/src/seq.c`: completed keyboard transaction observation and runtime include.
- `firmware/src/midi_control.c`: completed MIDI transaction observation.
- `tools/build.py`: validated explicit ALPHA build gate and required foundation flags.
- `tests/grainstorm_alpha_test.c`: actual lifecycle/input/allocator/trace qualification.
- `tests/grainstorm_alpha_bench.c`: matched native control/render workload.
- `tests/run_grainstorm_alpha.py`: sanitizer, CPU2, PCM/state, identity and resource runner.
- `tests/run_grainstorm_alpha_bench.py`: interleaved timing/section/stack recipe.
- `docs/grainstorm-alpha-a1.md`: contract, evidence, limitations and commands.
- `docs/grainstorm-alpha-a1-results.json`: raw machine-readable qualification evidence.

Additional granular/storage/editor reproduction:

```sh
mkdir -p /tmp/a1-kernels-new
for n in grain_filter_transition_test grain_filter_response_test grain_short_envelope_test grain_stutter_gate_test mod_filter_smoothing_test grain_chaos_test cloud_width_test grc_persistence_test editor_stable_test; do
  cc -O1 -g -w -Wno-implicit-function-declaration -ffp-contract=off \
    -Ibuild/gen -Ifirmware/src -Itests -fsanitize=address,undefined \
    -fno-sanitize-recover=all "tests/$n.c" -lm -o "/tmp/a1-kernels-new/$n"
  "/tmp/a1-kernels-new/$n"
done
```
