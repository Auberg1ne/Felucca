# GRAINSTORM P2.0 — PRESS / HOLD / RELEASE

Parent: `5cf93468b6c3fc5fdf4909feef8ebc9213bc0e90` (S1).
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Branch: `feat/grainstorm-performance-p20-gestures`.

This slice adds an optional RELEASE response. PRESS and persistent HOLD retain
parent behavior. RELEASE starts OFF at boot and is not activated by PLAY or page
entry. There are no new persistent parameters, editor messages, musical engines,
voices, grains, samples, timers or synthesis random streams.

## Release contract and boundaries

`grainstorm_release.h` owns C0-only state `gp` and an independent `gp_mail`.
`keyboard_block()` wraps only the physical key-up branch around `key_off()`.
`midi_event()` wraps only explicit wire note-off / zero-velocity note-on around
`midi_note_event()`. It does not instrument the generic `midi_release()` function:
that function also handles replacement, pedal-up and cleanup.

Before release, `gp_prepare()` resolves the full producer/track/channel/key
identity to its unique logical ticket. It requires the current owned domain,
matching voice mode and a component passing `or_eligible()`, nonpending binding,
and `or_binding()` generation/revision validation. The first currently bound
eligible chord component supplies pitch. After the real release, `gp_commit()`
requires that exact ticket to have retired, or that its first explicit MIDI
key-up has put the same request into PEDAL. There is no pitch-only ownership
inference and no cached ENV liveness inference.

A response is a distinct, finite STORM request via existing `ga_admit()` and timed
release. It may share an acoustic group under the established ownership rules;
it does not extend LIVE ownership. Velocity uses the existing A1 track response
velocity (`m_vel`, fallback 96), not exact per-component velocity provenance.

| Cause | RELEASE policy |
|---|---|
| Normal admitted local key-up | Eligible; independent of acoustic release tail |
| Normal admitted explicit MIDI off | Eligible; channels retain full logical identity |
| First MIDI off while sustain is down | Eligible immediately at physical off; LIVE may remain PEDAL-owned |
| Pedal-up or repeated off on a pedal-deferred note | No new response |
| Repeated note-on replacement | No release response; existing PRESS behavior retained |
| Chord off | At most one response using first eligible bound component |
| Pending, refused, lost, unbound or already acoustically retired component | Ineligible; no retrospective response on later completion |
| Sequencer / generated STORM / ARP release | Ineligible |
| CC120 / CC123 or routing cleanup | Never generate; conservatively discard all RELEASE candidates in that block |
| Panic / input overflow / STORM STOP | Fence commands, disable RELEASE, discard candidate |
| Project restore | Independent project fence; disable; acknowledge after queued input consumption, no queue flush |
| Unsupported engine/mode/domain or ownership drain | Disable and fence; no activation restriction bypass |
| Transport stop | Existing sequencer behavior; no new physical release hook |

Normal note release and pedal-up continue to retain HOLD seeds as before.
RELEASE OFF does not clear HOLD seeds or cancel already generated notes. STOP
continues scoped STORM cancellation, preserving unrelated LIVE/SEQ ownership and
allowing downstream effects to continue naturally.

## Arbitration and bounded work

Serialized order remains joined C0 `ga_block()` → existing event processing →
`gp_end()` → `gh_end_events()` → existing CPU2 dispatch. No foreground allocator
calls or new synchronization are introduced.

Priority is PRESS > RELEASE > HOLD. An eligible accepted PRESS blocks RELEASE for
that block, including a PRESS probability miss. Only the first eligible physical
release is retained per block. An eligible RELEASE probability opportunity blocks
HOLD even on a probability miss. If release is muted, excluded, has zero LINK or
ENERGY, or cannot meet the existing rate interval, HOLD may use its normal chance.
A project ACK in HOLD still runs before its RELEASE-priority return.

The candidate is cleared at every block start. There is no queue, catch-up, retry
or deferred admission. Shared `ga_admit()` retains one attempt per block, four
concurrent STORM requests, `(FS+11)/12` frame spacing and >=84 ms spacing.
Probability draws are not admissions and are not claimed to have that rate cap.
RELEASE uses its own xorshift32 stream, reset to `0x50323052` on explicit successful
ON. Repeated confirmed ON does not reseed it. PRESS, HOLD and synthesis RNG
streams are not borrowed.

New scans are bounded by existing arrays: origin lookup (96 requests), at most
four component candidates, existing scope/group validation, and exact-ticket
postvalidation (96 requests). At most one release probability/admission opportunity
exists per block. Ineligible events may each incur validation. The pre-existing
MIDI queue-drain loop has not acquired a new batch cap; these bounds are not a
proof of total IRQ execution time or event arrival limits.

## Foreground control and display

With RELEASE compiled in, INFO **K4 left = OFF, right = ON**. INFO K1/K2 recovery,
K3 HOLD, STORM and LINKS mappings remain unchanged. K4 was previously reserved.
ON/OFF reuse the acknowledged HOLD mailbox protocol on a **separate** instance.
OFF and project have independent toggle lanes; ON has one immutable token carrying
generation/OFF/project provenance. BUSY is displayed, never queued or retried.
STOP fences pending ON and saturating generations prevent ABA resurrection.

C0 publishes enabled/result/pending bits through the existing coherent A2 status
snapshot. The renderer never reads `gp` or `gp_mail`. Two status deliveries fence
foreground command notices, following P1.2's existing handling of an older unread
snapshot. INFO distinguishes ON/OFF, pending, BUSY, REFUSED, STALE, WAIT and LIMIT.
The existing graph cache includes the visible release code, not snapshot serial.
RELEASE persists while navigating and editing permitted engine parameters. There
is no final performance UI redesign; a broader main-page gesture display is a
future UI slice, not implemented here.

## Fresh host qualification

See `grainstorm-performance-p20-results.json` and the runners below.

- 96 exact-parent frozen PCM/state pairs at C0/25/50/100; new feature compiled in
  but disabled. Full native production TU compiler assembly/data identity with
  RELEASE compiled out in ordinary, ALPHA+HOLD, and ALPHA+HOLD+T2+T3 profiles.
- 20 additional active PRESS/HOLD parent/candidate comparisons across all five S1
  sources and four personalities. PCM, RNG, grain/decoder, allocator/ledger, GA and
  HOLD state histories match with RELEASE disabled.
- 157,692 focused functional checks; 58,386 strict ASan/UBSan control checks with
  no numeric sanitizer exclusions. Normal releases in all four voice modes,
  replacement, sustain, duplicate off, actual keyboard/chord, shared SEQ owner,
  cleanup, project fencing, command backpressure and PRESS/RELEASE/HOLD priority.
- 20 audible RELEASE source/personality cases, 32 admissions each: 640 total,
  28,593,680 checks and exact replay. Each case renders eight seconds of generated
  output plus input intervals. No faults or capacity violations. This is a bounded
  deterministic audio soak, not physical listening or indefinite stress evidence.
- 48 actual CPU2/join/refusal/fallback histories across four voice modes, three
  tested splits and four failure configurations, each replayed exactly. Explicit
  release events are exercised alongside existing HOLD/STOP behavior.
- 1,045,671 UI checks; deterministic RGB565 captures, actual encoder paths, STOP,
  BUSY and navigation. 1,000 serial-only status frames cause zero redraws.
- 100,000 OFF/ON epochs plus 100,000 concurrent actions on the reused acknowledged
  mailbox, under ASan/UBSan and TSan. Extended RELEASE snapshot: 100,000 STOP cycles
  and 100,000 concurrent edits under both sanitizers, including both-delivery
  notice retirement and independently patterned RELEASE fields.
- Existing T1, T2 helpers/HAL/audio, T3 snapshot/capture, ownership lifecycle,
  short-envelope, STUTTER gate, filter matrix/transition/response, browser matrix
  and actual register-access checker pass. No golden fixtures were changed.

A strict whole-DSP exploratory run observed the inherited `fx.c:582` signed shift
of a negative value during an audible keyboard tail. Full audio/allocator fixtures
retain the established signed-overflow/shift exclusions; all other ASan/UBSan
checks remain enabled and fatal. New control-only and pure transport/snapshot
runs are strict. This does not claim that existing DSP is wholly UBSan-clean.
The S1 historical sample golden/storage fixture limitations remain documented in
S1; unrelated failing tests were not repaired or silently rebaselined here.

### Reproduce

Run from this worktree with its pinned engine and generated S1 22 kHz headers.
`--parent-tree` must be a clean checkout of the exact S1 parent with the identical
S1 generated headers. Outputs must be new paths outside the source tree.

```sh
python tests/run_grainstorm_release.py --out /tmp/p20-control
python tests/run_grainstorm_release_audio.py --out /tmp/p20-audio
python tests/run_grainstorm_release_cpu2.py --out /tmp/p20-cpu2
python tests/run_grainstorm_release_ui.py --out /tmp/p20-ui
python tests/run_grainstorm_p20_compat.py --parent-tree /path/to/clean-S1 --out /tmp/p20-compat
python tests/run_grainstorm_release_active_compat.py --parent-tree /path/to/clean-S1 --out /tmp/p20-active
PYTHONDONTWRITEBYTECODE=1 python tests/run_grainstorm_hold_regressions.py --out /tmp/p20-regressions
```

The UI runner includes the new RELEASE-field snapshot test under ASan/UBSan and
TSan. Committed PNGs are decoded from real host firmware RGB565 rendering (big
endian wire order), not mockups; they do not establish physical LCD acceptance.

## Native resources and target gate

Matched GCC 14.2 `-Os` native whole-A2 test executables, RELEASE=1 versus exact S1
ALPHA+HOLD baseline: text **+2,224 B**, rodata **+160 B**, data **0**, linked BSS
**+160 B** including native alignment. These are host fixture measurements, not
FM1 image estimates. Explicit new runtime is **40 B** and mailbox **40 B**; native
status 52→56 B, A2 mailbox 96→100 B, foreground 88→96 B, drawing cache 48→52 B.
Host and JieLi ABI/alignment and retained function sets need not match.

Native compiler frames: `midi_event` 32→80 B, `gp_prepare` 80 B, `gp_commit` 8 B,
`gp_fence` 8 B, `ga_stop` 8→16 B; `mix_block` remains 272 B and `ga_admit` remains
256 B (dynamic, bounded). These are individual compiler frames, not measured
stack high-water or a complete nested call-chain bound. No target timing or
stack safety claim follows from them. No additional decode, per-sample processing,
core communication or allocation has been introduced.

No local JieLi build was performed. S1's measured app 499,364 B / 581,564 B,
RAM 52,232 B / 73,728 B and pool 333,096 B / 368,640 B remain **parent evidence**.
P2's target sizes, physical audio/controls, callback load, stack, actual shedding,
full IRQ bound and OTA1 remain unqualified. Use the actual SDK/toolchain:

```sh
git fetch origin feat/grainstorm-performance-p20-gestures
# Check the published commit against the accompanying handoff SHA before checkout.
git worktree add --detach /workspaces/coffee-grains-p20 origin/feat/grainstorm-performance-p20-gestures
cd /workspaces/coffee-grains-p20
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
set -o pipefail
FELUCCA_SIZE=1 FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1 \
FELUCCA_GRAINSTORM_RELEASE=1 FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 \
./build_coffee_grains.sh 2>&1 | tee p20-ota0.log
```

The wrapper preserves compact OTA0 flags, CPU2, factory 22 kHz samples and artwork.
Repeat with `FELUCCA_GRAINSTORM_RELEASE=0` in a separate clean target build for the
parent-identity check. Review linked sections/disassembly, all validators and
warnings before any separately authorized hardware installation. Do not infer
OTA1 or IRQ qualification from successful OTA0 linking.

## Scope and preservation

Only the new release header, guarded control/input/UI hooks, build gate, focused
qualification files and this evidence change. The engine, samples, eight user
slots, preset/project schemas, parameters, modulation, DSP and ownership policies
are untouched. Existing project restore only gains a default-off project-fence
publication, under its existing restore boundary.

15 previously recorded worktrees and 306 existing artifact hashes were checked
unchanged; the S1 parent also remains clean. The original 24-file manifest remains
unavailable, so no claim of its verification is made. No merge, installation,
flashing, firmware packaging or public release is part of P2.0.

Raw command logs, section/symbol/stack reports, assembly comparisons and RGB565
captures: `/workspace/artifacts/grainstorm-performance-p20-gestures/host-evidence.tar.gz`.
SHA256: `5486edbbd415521207067191ca1c5d5287b7f6e07230ddb10329fb0c66d04e2a`.
The JSON report contains the complete changed-file inventory and implementation
fingerprints. No target artifact is produced by these host tests.
