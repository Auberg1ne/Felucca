# GRAINSTORM P5.1 — runtime behavioral MEMORY

Parent `53df2787315bf6c9532c394e6b276ebbfbad0a85`; isolated branch
`feat/grainstorm-performance-p51-memory`; engine
`c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
The commit containing this report is the checkpoint. Machine results, individual
PCM/state signatures, source hashes and raw-evidence checksum are in
[grainstorm-performance-p51-results.json](grainstorm-performance-p51-results.json).
No P5.1 FM1 link, physical stack, IRQ deadline or physical musical qualification
is claimed. No firmware package or installation is produced here.

## Captured authority and validity

`ga_config_t` is32 bytes: duration, participation mask, ENERGY, four destinations,
four LINK probabilities, four counterpoint relationships, four signed intervals,
four FOCUS values, MOTION, CHAOS and SPACE. Four fixed slots store this exact
validated **base**, with four validity bits. Temporary conducting values, phase,
private RNGs, SPACE/counterpoint histories, HOLD seeds, enable commands, ownership
and notes are excluded. Patches, samples, effects, modulation and sequencer state
are not read or copied. This is runtime RAM, not persistence or a preset.

`FELUCCA_GRAINSTORM_MEMORY` defaults0 and requires CONDUCTING and its complete
existing dependency chain. Existing IDs and serialized layouts remain unchanged.
MEMORY is appended to the page family. The inherited P3 initializer and target
warnings are preserved; no warning cleanup or compilation-date masking is added.

C0 alone owns `gb.slot`, validity, acknowledged sequence and result. Recall uses
`ga_configure()` without a second validation or interpolation implementation.
The existing validator checks all fields before configuration/history mutation;
invalid stored configuration is rejected atomically. Capture copies only the
already accepted authoritative base. Empty recall refuses without mutation.
CLEAR invalidates only the selected bit; it never changes the active configuration.

Valid command domains are stable IDLE/OFF with no activation request, or
PLAYING/OWNED with valid all-GRAIN ownership configuration. Pending STOP, panic,
input overflow, project fences, STARTING/DRAINING/BLOCKED/FAULT and invalid domains
refuse. Cold IDLE before any configuration acceptance deliberately refuses
CAPTURE (no validated authoritative base exists yet). After ordinary configuration
acceptance or PLAY/STOP, stable idle capture/recall works. This does not bypass
ownership or auto-start playback. Empty CLEAR remains valid in a stable domain.

## One bounded transaction and foreground reconciliation

The existing immutable `g2_packet_t` command slot is reused. MEMORY packets add
command, slot, nonwrapping transaction sequence and lifecycle generation. There is
no second queue or telemetry transport. Publication is not confirmation.
Producer refuses BUSY if a config/PLAY packet or memory command is outstanding,
base edits are still dirty, or STOP is pending. It never silently queues/retries.
Ordinary dirty edits are still sent by the existing foreground poll; a refused
MEMORY action requires another deliberate encoder action after that publication.

Packet publication linearizes at ready=1 after the complete packet. C0 consumes
only at `G2_CONSUME` in the already-joined serialized CPU0 boundary. STOP wins in
`g2_take`, drops the packet and fences its generation. Ordinary configuration
packets precede an accepted MEMORY request; MEMORY precedes the conducting command
consumed later in `ga_block`. Pending project/panic/overflow guards are checked
before memory mutation even though their cleanup occurs later in events processing.
An action published after the current consume point belongs to the next boundary.

The sequence and lifecycle generation saturate at UINT32_MAX; further commands
refuse EXHAUSTED rather than wrapping. Generation changes invalidate old packets.
STOP and panic preserve slot validity, project restoration clears it. Boot's static
initialization starts empty. No automatic replay, activation or re-capture follows
fencing. Input/route/domain safety remains in the existing runtime.

A coherent existing status snapshot now carries acknowledged sequence, generation,
result and validity. While memory acknowledgment is pending, ordinary configuration
publication is held back, **not** audio, navigation or engine editing. Every actual
base encoder edit is tracked by field-byte mask; duration is an indivisible32-bit
field, padding is ignored. Tracking includes edit-and-return-to-original actions.
On successful acknowledgment, the latest confirmed base replaces the old foreground
desired configuration, then explicitly edited fields are overlaid and published
normally. Untouched recalled fields cannot be overwritten by stale pre-recall
values. Pending PLAY/STOP still follows the original bridge rules.

A buffered snapshot with an older sequence and an older/equal generation is not
an acknowledgment. A later generation cancels the pending transaction as STALE;
confirmed configuration plus subsequent explicit edits is reconciled, without
retrying the memory action. Refusals release backpressure and preserve edits.
Host SPSC tests use atomic flags; target uses the existing single-C0 interrupt/
foreground volatile publication discipline and compiler barriers. No new locks,
IRQ disabling, spin, allocation or CPU2 synchronization is introduced.

## Gestures, notes and lifecycle

CAPTURE during all six gestures copies base only. Recall during ATTACK/HOLD
preserves absolute overlay and progression; during RETURN/CANCEL it invokes the
existing rebase to latest base with unchanged remaining deadline. BREAK continues
to affect only ENERGY. Completion resolves exactly to the recalled base plus any
later accepted edits. Existing structural-edit history and HOLD mask cleanup is
retained; no full-configuration mutation occurs on interpolation ticks.

MEMORY itself makes no RNG draws or admissions, never changes accepted note pitch,
velocity or due time, and does not issue ownership releases. Existing accepted
notes finish normally. PRESS > RELEASE > HOLD, four concurrent STORM requests,
rate/attempt limits, depth-one propagation, LIVE/SEQ independence, downstream tails
and STOP/drain remain authoritative. No MEMORY/MORPH/SEQUENCE/DNA scheduler exists.

## Hardware page

- K1 selects A–D only.
- K2 right requests CAPTURE; left does nothing.
- K3 right requests RECALL; left does nothing.
- K4 right arms CLEAR; a separate left action confirms it. Selection or other
  edits disarm; BUSY is not queued. Merely entering the page does nothing.

Four EMPTY/STORED cells and selection are drawn from the coherent snapshot;
unavailable/stale snapshots show `?` and STATUS UNAVAILABLE. Pending, acknowledged,
empty, invalid, refused, stale, BUSY and exhausted results are distinct. Acknowledgment
refers to the last submitted action; selecting another slot is not another command.
No stored-value summary is copied into snapshots, keeping transport bounded.

Reuse existing canvas/fonts/knobs and LCD lifecycle. No new image/font tables or
framebuffer. Memory metadata only invalidates the MEMORY page cache. A memory-only
packet is not shown as a configuration update on other pages. Config changes caused
by recall still redraw their real changed controls. No animation or control-rate
progress is published. [Screenshots](grainstorm-p51-screens) are deterministic actual
firmware RGB565 host captures, not physical LCD qualification.

## Qualification and resources

| Fresh gate | Result |
|---|---|
| MEMORY actual lifecycle | 194,780,380 checks + exact replay |
| Existing P5–P1 UI | 23,933,726 checks, old controls and no idle redraw |
| MEMORY actual UI | 104,655 checks + identical RGB565 replay |
| Strict mailbox | 100000 concurrent actions, ASan/UBSan and TSan |
| Frozen parent PCM/state | 96 exact pairs |
| Enabled, unused PCM/state | 540 exact pairs + replay |
| CPU2 memory transactions | 864 histories + replay, including capture/recall and STOP dropping CLEAR |
| Existing gesture CPU2 | 864 histories + replay |
| Gesture runtime | 52,758,073 checks + replay |
| Effective-zero/soak | 20,216,520 checks + replay |
| Shared ownership | 1,704,201 checks + replay |
| RELEASE | 157,692 checks + replay |
| Default-off identity | Three full production assembly/data profiles; matched complete UI ELF byte-identical |
| Assets / MMIO / gates | All7 generated headers identical; actual register validator PASS; bad gates refused |

No unexplained regression remains. Development-only syntax/fixture failures and the
initial disabled native code-generation mismatch were corrected and rerun. In
particular, disabled rendering uses the original expression rather than an extra
local variable; no binary difference was waived. The fresh raw evidence retains
qualification logs; unrelated historical failures were not repaired.

See machine results for fresh exact commands and outputs. Runtime tests cover four
slots/all fields, overwrite, empty/invalid recall, all gesture phases and cancellation,
pending encoder edits, idle, STOP, panic, overflow, project fences, saturation,
10,000 lifecycle cycles and shared LIVE/SEQ/STORM ownership. Strict standalone
mailbox tests cover100000 concurrent actions, publication, STOP, stale snapshots,
reconciliation and capacity with ASan/UBSan and TSan. Concurrent accepted counts are
scheduler-dependent; state invariants, not identical thread interleavings, are tested.

Compiled-out native production assembly profiles and a complete matched UI ELF are
compared against exact P5.0. Enabled-unused audio compares identical injected stimuli
and includes positive macros and every source/personality. Historical golden inputs
are preserved; historical probe endpoints are not rewritten as new DSP expectations.
Whole-DSP sanitizers retain inherited signed-overflow/shift exclusions; standalone
mailbox helpers are strict. No unrelated inherited arithmetic is repaired.

Matched native GCC -Os UI harness sections: text290094→292206 (+2112B),
rodata178872→178968 (+96B), data.rel.ro27128→27224 (+96B), data520 unchanged,
BSS808512→808736 (+224B). These are native measurements, **not FM1 costs**.
Slots128B, complete gb136B; existing command mailbox136→164, foreground136→168,
status76→88, graph cache+8B. Named growth204B; aggregate BSS includes alignment.
Config32B unchanged; packet40→52B. No engine reservation/pool change.

Native frames: gb_fence8B, gb_consume16B, gb_send72B;
g2_poll16→48B; mix_block288→304B dynamic bounded. Full `.su` evidence is retained.
Host harness strips attributes; these are neither target ABI sizes nor physical
stack high-water. Capture copies32B, recall uses one existing bounded validator/
cleanup path, reconciliation scans at most29 configuration bytes, and slot indexing
is direct after bounds checks. No per-sample work; inactive cost is the existing
command discriminator/status publication plus lifecycle fences when applicable.
No FM1 cycle/deadline inference is made from host behavior.

Supplied P5.0 target baseline: app508816/581564, margin72748; RAM52552/73728,
pool333096/368640; enabled SHA256
`4bc682c6e0234b798f14e81758520f655b3ac555790d64603afe3a41071d5735`.
P4.2/P4.4/P4.6/P5.0 physical acceptance remains pending as supplied.

## Reproduction

Use BUILDING.md dependencies and the pinned engine. Generate compact assets with
`FELUCCA_SLICE=0 FELUCCA_FACTORY_22K=1`; all seven generated headers must match P5.0.
Run from the candidate into nonexistent external output directories:

```sh
python tests/run_grainstorm_memory.py --out /tmp/p51-control-new
python tests/run_grainstorm_memory_ui.py --out /tmp/p51-ui-new
python tests/run_grainstorm_memory_cpu2.py --out /tmp/p51-cpu2-new
python tests/run_grainstorm_memory_audio.py --parent-tree /path/to/clean-P5.0 --out /tmp/p51-audio-new
python tests/run_grainstorm_memory_compat.py --parent-tree /path/to/clean-P5.0 --out /tmp/p51-compat-new
python tests/run_grainstorm_memory_resources.py --parent-tree /path/to/clean-P5.0 --out /tmp/p51-resource-new
cc -O1 -g -pthread -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all tests/grainstorm_memory_mailbox_test.c -o /tmp/p51-mailbox-new
/tmp/p51-mailbox-new
cc -O1 -g -pthread -Wall -Wextra -Werror -fsanitize=thread tests/grainstorm_memory_mailbox_test.c -o /tmp/p51-tsan-new
/tmp/p51-tsan-new
```

## Sequential FM1 OTA0 builds

Use one clean candidate checkout with the actual JieLi toolchain/SDK and existing
compact wrapper. Do not duplicate large toolchains/worktrees. No flash authorized.
The loop preserves both outputs before rebuilding the same build directory:

```sh
set -euo pipefail
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
test -z "$(git status --porcelain)"
export FELUCCA_SIZE=1 FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1
export FELUCCA_GRAINSTORM_RELEASE=1 FELUCCA_GRAINSTORM_COUNTERPOINT=1
export FELUCCA_GRAINSTORM_CONDUCTOR=1 FELUCCA_GRAINSTORM_MOTION=1
export FELUCCA_GRAINSTORM_CHAOS=1 FELUCCA_GRAINSTORM_SPACE=1
export FELUCCA_GRAINSTORM_CONDUCTING=1 FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1
results=$(mktemp -d ../p51-target-results.XXXXXX)
git rev-parse HEAD > "$results/SOURCE-COMMIT"
for memory in 0 1; do
  export FELUCCA_GRAINSTORM_MEMORY="$memory"
  out="$results/memory-$memory"
  mkdir -p "$out"
  ./build_coffee_grains.sh 2>&1 | tee "$out/build.log"
  cp build/felucca.bin build/felucca.fwsc build/felucca.elf "$out/"
  sha256sum "$out"/felucca.{bin,fwsc,elf} > "$out/SHA256SUMS"
done
```

The existing build regenerates/recompiles using selected environment flags;
retain all logs/ELFs, sections/symbols/disassembly and RAM/POOL validation evidence.
Require actual target validators, link, package integrity and fit. Disabled must
match exact P5.0 flags/toolchain/assets/date. If dates differ, independently locate
the actual embedded date field; no arbitrary binary difference is ignored.
Do not overwrite rollback firmware. No OTA1 qualification is implied.

## Preservation and disposition

Prior accessible worktrees retain their recorded HEAD/status/index fingerprints;
prior qualification archives retain SHA256 identity. The original24-file manifest
remains unavailable and its verification is not claimed. No merge, installation,
flash, release, storage/protocol changes or future feature implementation.
Host GO; target link and physical qualification remain separate gates.
