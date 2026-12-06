# GRAINSTORM A4.2 — navigation and legacy ARP recovery

Parent: `3f270384e3c153ae7936a8014d17436fc2d8dff9`.
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Branch: `feat/grainstorm-alpha-a42-navigation`.
Qualified 2026-12-06. The containing commit is the A4.2 checkpoint.

## Navigation

With `FELUCCA_GRAINSTORM_ALPHA=1`, `ui.c:page_visible()` hides the two existing
ARP records, identified by family and their existing root parameter IDs.
`page_first(FAM_ARP)` is STORM. Both family-button cycling and SELECT/page
forward/backward navigation use that same predicate:

`STORM → LINKS 1 → LINKS 2 → INFO → STORM` (reverse order going backward).

The PAGES array, graph enum, parameter descriptors and IDs are byte-identical
to parent. In the qualified native profile the legacy records remain indices
40/41 and STORM remains 47 (LINKS 1/2/INFO 48/49/50). These are profile-specific
indices, not new persistent IDs. Nothing is deleted, compacted or renumbered.

Valid remembered STORM-family pages retain normal behavior. An old remembered
ARP/ARP2 index falls back to STORM. `page_normalize()` also repairs a stale or
directly selected hidden record in both full and GRAIN-only profiles, before
input can edit it. Rendering normalizes before STORM dispatch so it cannot draw
one obsolete normal-layout frame and then leave a stale graphical cache.
`page_entered()` changes only existing UI/navigation state, not the runtime.

ALPHA=0 keeps the original two legacy pages, first entry and forward/backward
cycling. Exact native executable/data/BSS comparison passes.

## Why recovery access is necessary

Hiding navigation alone would be incomplete. `ownership_lifecycle.h:
 ow_configuration()` and `owned_release.h:or_scope()` still reject nonzero
`P_AMODE` or `P_AHOLD`. Old values must not silently disappear from projects or
be ignored to force STORM activation. Existing sources of those values remain:

| Path | Verified existing behavior / A4.2 policy |
|---|---|
| ARP page encoders | Original direct access is hidden only in ALPHA. Stale indices are normalized before input/rendering. |
| Buttons/quick layers | No separate named ARP/HOLD toggle was found. ARP button enters/cycles the family. Existing layer release quieting and SELECT/modifier/tempo rules remain. |
| Project load, retained restoration, backup | `project.c:project_capture`, `proj_pack`, `proj_import`, `project_restore_runtime` preserve valid parameters, including IDs17/23. Storage code is unchanged. |
| Factory sound loads, Program Change, engine/init sound loads | `ui.c:param_kept()` treats IDs17–32 as track settings; `apply_preset_to` keeps ARP/HOLD. Changing a sound is not a recovery command. Full track defaults initialize them OFF as before. |
| User presets | Records can contain ARP/HOLD, but ordinary `upreset.c:up_load()` keeps the destination track's values. Both stored bytes and kept settings remain compatible. |
| Undo / momentary editing | Existing load undo and momentary restoration code is unchanged. Hidden pages cannot become a new momentary ARP-edit target. No new undo record or persistent recovery state is created. |
| Editor SET/GET, TRACK_PARAM | Existing scalar descriptor/range behavior remains. A client can still deliberately set or clear IDs17/23. Actual wire tests cover all four tracks. |
| Negotiated command82 | `editor_stable.c:ed_stable_handle()` still allows valid stable scalar IDs17/23 under its existing negotiation/range rules. No extended bulk replacement is added. |
| Preset bulk upload/load | UP_PUT stores a record; UP_LOAD uses the same track-setting retention. Existing WIN/C provenance protections remain untouched. |
| Browser | Its ARP sections and TRACK_OWN policy remain compatible with existing firmware. This is FM1 navigation cleanup, not a new browser capability/protocol. |
| MIDI | Fixed CC map has no ARP/HOLD entry. Existing learned CCs can address IDs17/23 (codes18/24); they remain functional and are not silently erased. Actual learned-CC activation and hardware clearing are tested. |
| Motion, locks and matrix | `motion.c:motion_param()` excludes both IDs; they cannot be valid motion/lock events. No matrix destination targets either parameter. No routing changes. |

### Explicit off-only FM1 recovery

The performance page shows **ARP ON: INFO TO CLEAR** when any of the four tracks
has MODE or HOLD enabled; pending STOP/PLAY messages retain priority. The cache
tracks this warning mask, so editor/MIDI changes appear without requiring a
page transition.

On INFO, select the affected track with the existing ALGORITHM/track encoder:

* **K1 left:** set that track's existing ARP MODE (ID17) to OFF.
* **K2 left:** set that track's existing ARP HOLD (ID23) to OFF.
* Positive turns and K3/K4 remain inert on INFO. Recovery cannot enable an ARP.
* MODE/HOLD readouts show current values; **ARP TRACKS** identifies all tracks
  needing recovery (digits or dashes). Other diagnostic fields remain read-only.

This deliberately adds two narrowly scoped recovery actions to INFO; it is no
longer wholly read-only. No general legacy parameter editing page is reintroduced.
The handler uses existing parameter writes and `motion_capture` (which rejects
these non-motion IDs immediately), just as the old parameter editor did. It
never calls an allocator, note-release, STORM or ownership API. It does not
select a MIDI-learn target or modify learned mappings. `events_block()` retains
its existing serialized cleanup of `armp`/`aholdp`, latched held notes and
`arp_silence()` after the edit. The test verifies an existing sounding ARP note
is unchanged in foreground and retired at the next CPU0 boundary.

Nothing is automatically cleared on page entry, project load or PLAY. Existing
all-GRAIN, quiet, ARP/HOLD, engine and voice-mode restrictions remain. After
clearing the flags, release held keys/pedals and wait for any drain; explicitly
request PLAY again. A continuously transmitting learned controller/editor can
re-enable an old value: stop its traffic or remove its mapping using the existing
MIDI-learn/editor controls. A4.2 does not fight external edits or erase settings.
Unrelated LIVE/SEQ/STORM ownership and effect-tail rules are unchanged.

## EDIT PENDING while IDLE

This was expected initial configuration behavior, not a torn mailbox or missing
acknowledgement. At boot, `g2_init()` initializes foreground defaults but sets
neither dirty nor PLAY. The authoritative `ga.config` is still zero/unconfigured.
A2 intentionally sends no configuration command at boot. Thus desired and applied
configuration differ until the first edit or PLAY, even though runtime is IDLE.

A4.2 displays **CONFIG ON PLAY** only for a fresh confirmed IDLE/OFF snapshot
with unconfigured runtime, no dirty edit, no pending PLAY/configuration and no
unacknowledged STOP. This does not claim that engine/voice/input activation
requirements have passed. Before status is available, during an actual pending
edit, after a mismatch, or with stale evidence, existing pending/availability
semantics remain. A subsequent edit or PLAY uses the original complete-config
publisher, and confirmed equality becomes CONFIG APPLIED. No boot command,
auto-PLAY, seed change, mailbox field or runtime initialization was introduced.

## Fresh qualification

See `grainstorm-alpha-a42-results.json` for source hashes, replay, raw summaries,
section identities, stack frames and protected-worktree verification.

* 905,256 navigation/recovery/project/preset/initial-state checks, including the
  unchanged A2 integration test (479,468 checks), with deterministic replay.
* Forward/backward and family-button rings, initial/stale bookmarks, direct
  hidden-record render recovery, all four tracks, actual loaded project values,
  all-GRAIN/ARP/HOLD activation refusal and successful recovery to PLAYING.
* Project pack/import/restore preserves ARP/HOLD; factory/user presets retain
  track settings; stored preset bytes stay intact. Latched ARP/HOLD and learned
  MIDI CCs are exercised on actual input/cleanup paths.
* 30 actual editor wire assertions for GET/SET/TRACK_PARAM, IDs17/23, all tracks.
* Default-off legacy ARP navigation passes; exact parent/candidate native text,
  rodata, data bytes and BSS sizes match.
* Strict UI-only ASan/UBSan: 576 scenes without numerical exclusions. Capture
  instrumentation checks the new warning, recovery and initial-state layouts.
* Fresh A1: 133,523,925 functional checks, 1,856 strict controls, 48 CPU2
  histories/replay and 96 paired PCM/RNG/grain/admission/state captures pass.
* Fresh A2 CPU2: 48 packet/STOP/status and fallback histories with exact replay.
* HAL register-access validator passes. Runtime, mailbox, DSP, allocator,
  matrix, CPU2, persistence and engine source hashes match parent.

The known historical 24-golden generated-sample-input mismatch remains inherited;
no golden was changed. Whole legacy DSP sanitizer runs retain existing signed-
overflow/shift exclusions; UI-only strict coverage has neither exclusion.
Earlier A4.1 physical checks are user-provided evidence for the parent, not a
claim of physical A4.2 qualification. No new regression was found.

Actual host-rendered captures (controlled inputs, not hardware telemetry):

![Initial configuration](grainstorm-alpha-a42-captures/idle-ready.png)
![Legacy configuration blocks STORM](grainstorm-alpha-a42-captures/legacy-blocked.png)
![Explicit recovery](grainstorm-alpha-a42-captures/legacy-info.png)

## Resources and read-only legacy size audit

Native `cc -Os`, enabled A4.2 versus enabled exact A4.1:

* Text **+528 B**, rodata **+32 B**, data/relocation data/BSS **0 B**.
* No new static state, capacity change, engine-pool allocation or audio work.
  The existing cache byte also tracks the warning/initial-state display.
* Checked native compiler frames unchanged: `page_visible` 8 B,
  `page_normalize` 16 B, `open_family` 32 B, `g2_draw` 288 B,
  `edit_param` 128 B, `ui_input` 224 B and `mix_block` 288 B.
* Added foreground work is bounded: a four-track warning scan plus constant
  navigation/initial-state predicates; INFO also scans four tracks for its mask.
  No callback timing improvement is claimed; target frame/high-water and CPU
  deadline qualification are unavailable here.

Hiding pages does **not** make ARP processing dead code. Retained native symbols
are identical in parent and candidate:

| Symbol | Native bytes | Dependency |
|---|---:|---|
| `arp_chord_off` | 129 | chord releases/recording and producer handling |
| `arp_off` | 143 | gate note-offs, stop and recorded note lifetime |
| `arp_step` | 353 | internal/external clock step timing |
| `arp_fire` | 1,399 | note lists, modes/probability, recording and triggers |
| `held_key`, `held_dt` | 64 + 64 B BSS | held chord/key identity and remapping |
| `midi_arp_grid` | 16 B BSS | external clock fractional timing |
| `N_AMODE` pointer table | 120 native bytes | descriptors, editor and recovery labels |

The four visible text symbols sum to 2,024 native bytes. This is **not** complete
ARP size or a predicted removal saving: other routines are inlined into event,
input or MIDI handlers; metadata is shared; removing callers changes retention.
Target code generation/ABI differ. No target ELF/map was supplied for this audit.
No target saving is measured or promised.

Potential future removal requires separate approval and compatibility policy:

1. `seq.c:arp_add/remove`, `arp_list/pick/fire`, chord/off/step/external clock
   processing and their input/recording paths. Currently needed for deliberately
   preserved old settings, editor and learned-CC behavior.
2. `midi_clock.c` ARP phase/gate rescaling, MIDI grids and reset paths. Shared
   clock/sequence timing must remain; this is not a blanket clock-code removal.
3. Runtime fields in `core.h:track_t` (held list, ARP phase/note/chord/gate state,
   previous mode/HOLD) and static held-key arrays. Ownership quiescence, MIDI,
   UI LEDs, note acceptance and cleanup inspect them; not independently removable.
4. Hidden ARP page records and labels. Records cannot be deleted while preserving
   internal indices. Descriptors/IDs17–24 must remain for serialization and editor
   compatibility. `ui_graph.c` has a GR_ARP signature case but **no dedicated
   graph_arp renderer**; the scope drawing is shared and not an ARP-only saving.

This slice removes none of that implementation and introduces no size-oriented
feature stripping. Actual A4.2 target flash/RAM usage requires an FM1 link; native
bytes must not be subtracted from target headroom. OTA1 optimization remains out
of scope. In the existing supported JieLi environment, use the same parent flags:

```sh
FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 FELUCCA_SIZE=1 ./build_coffee_grains.sh
```

No local target compiler was available, installed or substituted.

## Reproduction and changed files

```sh
python tests/run_grainstorm_a42.py --parent-tree /workspace/work/grainstorm-alpha-a41-ui --out /tmp/repro-a42
python tests/run_grainstorm_a41_strict.py --out /tmp/repro-a42-strict
python tests/run_grainstorm_alpha.py --parent-tree /workspace/work/grainstorm-controlled-t3 --out /tmp/repro-a42-a1
python tests/run_grainstorm_a2_cpu2.py --out /tmp/repro-a42-cpu2
```

Use clean exact oracle trees, the pinned engine, and matching generated headers;
output directories must be new and outside source. The machine report records
inputs and raw evidence checksum.

Changed production files: `ui.c`, `ui_input.c`, `ui_draw.c`, `ui_grainstorm.c`,
`ui_grainstorm_draw.c`. Tests: `grainstorm_a42_test.c`,
`grainstorm_a42_editor_test.c`, `run_grainstorm_a42.py`. Documentation: this
report, result JSON and three captures. No firmware musical/persistence/protocol
source changed. Unrelated accessible worktrees are unchanged; the original
24-file fingerprint manifest is unavailable and is not claimed verified.
No merge, hardware installation, flash or release was performed.
