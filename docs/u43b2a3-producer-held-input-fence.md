# U4.3b.2a.3 — musical producer and held-input fence

Parent `d942d79ef5f7691fe9832774a48d3f27d1fc9a21`; same local feature branch; engine `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.

**Host-qualified bounded producer checkpoint, not a sample-flash lease.** Native sample permission remains unconditionally false at handler and independent journal writer. Eight slots,119parameters, sample formats, engine ABI, DSP and modulation are unchanged. No wire command/capability or maintenance UI adapter. CPU2 dispatch suppression is deliberately not implemented. No target build or physical qualification.

## Staging and linearization

Existing internal `SM_ACQUIRE → SM_STORAGE_RESERVED` retains its storage-only semantics. It does **not** close musical admission and cannot authorize XIP-off/NOR operations.

New **internal-only** `SM_PRODUCER_ACQUIRE` uses the same one-request/result mailbox. It prepares the existing foreground/storage rendezvous. After foreground depth0/exclusion, joined C0 publishes the admission-closing byte **before** repeating the authoritative quiet predicate; only a successful final snapshot acknowledges `SM_PRODUCER_RESERVED`. A pending event found there retains an unacknowledged fence and reports MUSIC_BUSY; explicit safe RELEASE is required. No serialized firmware parameter, MIDI/SysEx command or persistent ID is allocated.

Storage CLOSING while an older foreground iteration finishes is preparation, **not an acknowledged musical fence**. Music remains ordinary during that preparation. This is necessary: the in-flight UI operation can still publish an intended PLAY/MEMORY command; rejecting it and later replaying its foreground retry would be unsafe. C0 instead lets the operation finish, inspects its authoritative queues/intents, and refuses producer acquisition if anything is active or pending. Once foreground depth0 is frozen, no legitimate foreground publisher can introduce another command.

A nested MIDI interrupt can publish a packet between the first quiet check and admission closure. The second check detects that packet after ingress closes. No successful producer acknowledgement is sent; the unacknowledged fence remains held, its event consumer rejects the queued ON, and RELEASE refuses until the MIDI queue is empty. This prevents a failed acquisition followed by immediate reopening from replaying that note. There is no automatic STOP, cancellation or reset to manufacture quietness. Unarmed startup, pending packets, incomplete admission, accepted identities, sustain, active voices/gates, mono candidates, deferred engine notes, transport/count-in/chain, ARP state, GA/HOLD/RESPONSE/gestures/MORPH/SEQUENCE or foreground PLAY/MEMORY intent refuse acquisition.

`sm_commands_quiet()` additionally covers step preview, MIDI Program Change mailboxes and advanced GRAINSTORM command/runtime states. `sm_release_clean()` refuses reopening while required owner/voice/queue work remains unresolved. It intentionally does not treat rejected physical keys as accepted owners. Failed joins, storage uncertainty and pending ownership packets cannot release a producer fence.

## Actual admission inventory and coverage

| Actual source / call chain | Fence / disposition |
|---|---|
| USB `midi_in_event`, UART `um_byte` → shared `midi_enqueue` (`midi_uart.c` precheck) | Reject new admissions/controllers/Program Change/Start/Continue **before queue publication**; both transports retain their original shared-channel semantics |
| Already queued MIDI → `events_block` → `midi_event` → `midi_note_event` | Recheck at consumption and direct entry; positive velocity returns before lazy channel state, accepted identity, chord metadata or repeated-note OFF |
| Keyboard scanner → `keyboard_block` → `ot_key_press` / `key_on` → `input_on` | Quarantine DOWN edges; reject before chord planning/old identity release; normal UP still reaches accepted release path |
| Direct LIVE / count-in / live recording → `input_on` | Reject before record/count-in/ARP routing metadata; no deferred note created |
| ARP / legacy ARP HOLD → `arp_add`, `IO_ON_(IO_ARP_OUT)` | Reject new held seed and dispatch; existing held/latch state makes acquisition unavailable |
| Sequencer / ratchets / nudge / VEL-TIME / step audition → `seq_step`, `IO_ON_(IO_SEQ)` | NOTE work returns before RNG, old SEQ release or new metadata; REST/OFF cleanup and `seq_release` remain available. Preview consumes its request normally; no rejected NOTE is stored for reopening |
| Transport requests / external clock | Refuse START/restart admission; preserve STOP and pulse processing. Active transport, count-in and chain cannot acquire; no forced transport stop |
| G2 PLAY/config/MEMORY → `g2_consume`; GA direct entry | Consume refused G2 packets without entering playback/config; preserve STOP. `ga_play/configure/seed/live/admit` independently refuse. Runtime IDLE is never inferred from desired UI state |
| HOLD/RESPONSE/COUNTERPOINT/FOCUS/MOTION/CHAOS/SPACE/gestures/MEMORY/MORPH/SEQUENCE → `ga_admit` | Common generated admission is fenced; capture via `ga_live` fenced before RNG/seed work. Existing active producer or pending control makes acquisition unavailable, rather than cancelling it |
| Reliable allocator / pending engine replay / internal request → `trk_note_on` / `trk_note_on_impl` | Last common note-on backstop, before queue/modulation RNG/allocation. Fenced result is a pure `VL_REFUSED` value: no allocator observer transaction, generation bump, victim or ownership mutation |
| Logical admission / repeated input / owner transfers → `ad_begin`, `IO_ON_`, `ow_request`, `ow_live_allowed`, `ow_replay_allowed` | Refuse new requests/OWNED activation/replay before old-owner mutation. Existing STOP/deactivation/release/reconciliation remain unchanged |
| `voice_start` / `mono_play` | Only reached through the allocator or **valid note-off fallback to a previously accepted mono candidate**. That release path is deliberately not fenced. Existing candidates prevent acquisition |
| Foreground UI/editor/CDC factory/preset/project actions | Existing whole-iteration storage exclusion remains authoritative; no new async producer adapter. Rejected in-flight musical intent is not silently discarded to acquire |

Source inspection found no other callers of `voice_start` or `mono_play` outside `voice.c`. `fx.c` and `mod.c` references are descriptive/comments; rendering existing voices/grains and downstream effects is not new musical admission. Engine-switch pending notes (`xp_*` and lifecycle tokens), count-in notes, sequencer nudges/ratchets/held notes, ARP chord arrays and ownership pending/replay arrays are checked by existing quiet predicates. Active/deferred producers remain unavailable to acquisition; they are not forcibly cleared. Direct writes to internal arrays are not a supported event API.

## Held inputs and cleanup

New state: C0-only27-bit physical key quarantine (4B), C0-published fenced flag (1B). No MIDI per-note buffer. UART intentional rejection is counted as a drop, not enqueue overflow: it must not trigger the inherited automatic overflow panic. MIDI rejection happens before acceptance/queueing; no rejected note identity is stored. Valid Note Off, zero-velocity Note On, pedal UP and CC120/121/123 cleanup remain available. Pedal DOWN and other controllers during the fence are not latched for restoration. USB/UART parser completion is the event boundary; a partially received message completed only after reopening is a new complete protocol event, not an accepted queued note replay.

At acquisition and successful reopening all physical keys are quarantined. `keyboard_block` observes UP to rearm each key; held DOWN cannot restart it. A press immediately after reopening but before its first UP observation is conservatively swallowed and needs release/repress. This is intentional maintenance-path behavior. No accepted chord ownership is overwritten by a rejected DOWN; ordinary key-up cleanup is unchanged.

G2/GA command processing and foreground intent are fenced without adding another scheduler or retry queue. Advanced controls already pending/active refuse acquisition; no maintenance-driven panic, seed clear, score stop, morph cancellation or user parameter restoration is introduced. Required GA timed releases and existing protocol STOP/panic/CC cleanup continue through their original code. The lossy diagnostic observer is not used as authority. Cached ENV is untouched and not used for liveness.

## Qualification

Strict ASan/UBSan, no new exclusions, deterministic repeated runs:

- Final full-feature producer test covers four tracks × four personalities × four voice modes; actual USB event and UART byte producers; raw/direct/SEQ/ARP admission; unchanged RNG/age on refusal; key HOLD across reopening and physical rearm; repeated MIDI ON refusing before old OFF; sustain release; foreground preparation ordering; pending owner packet/failed-join release refusal; active/pending LIVE, SEQ, ARP, GA command, HOLD/SEQUENCE state, engine queue and preview refusal; G2 stale PLAY consumption; blocked HOLD command;10,000 mixed-transport refusal iterations. Counts are recorded in the accompanying final results, not estimated from loop labels.
- Retained sample gate124, storage rendezvous101, actual joined-boundary/C1 failure-model60,152, and ownership `pure`51 checks pass and repeat. The producer/ownership tests were rebuilt after final allocator/ownership refinements; retained no-producer-fence fixtures had already passed during the same pass and their covered paths remain unchanged.
- Fresh16 outside-fence PCM/state/RNG/admission/decoder histories match the exact d942d79 parent source view AND preserved canonical evidence: four personalities × C0/C100 × single/four-track histories. **All producer/advanced GRAINSTORM code is compiled in**, fence unused. Existing plain pointer-free oracle, not sanitizer exclusion of an audio failure.
- Exact-parent native default-off `.text/.rodata/.data` bytes identical, BSS size identical. Full-feature producer test uses all11 dependent advanced flags in addition to ALPHA and ownership dependencies.

New tests/review exposed observer-side history faults from a raw refusal transaction, the nested-ingress snapshot window, premature reopening of its queued ON, and UART treating intentional refusal as overflow/panic. Fixed by pure refusal, close-before-final-check, queue-empty release and UART intent classification; final20557-check producer runs pass. No inherited failure was repaired or relabeled. Historical unsafe U43 evidence and all prior qualification directories remain untouched. No broad browser/DSP/target suite reruns. This is not a full musical performance or physical timing qualification of all advanced features.

## Resource evidence

Additional explicit writable state5B, cumulative **13/32B**, verified by `sizeof`/native symbols: mailbox3 + foreground5 + key mask4 + flag1. No heap, large buffers, persistent POOL or format change.

Plain native O1 retained fixture vs exact parent: **text+1728B**, rodata/data/BSS/POOL size deltas0. Zero linked BSS growth absorbs padding; it is not zero new state cost. The three historical fixture increments sum640+448+1728=2816B since the fail-closed35b720b checkpoint; this is a sum of retained partial native measurements, **not a PI32V2 cumulative application measurement**. Target growth/headroom remains unknown against the cumulative8192B planning ceiling.

Native frames: allocator `trk_note_on`240→240B after reusing its existing result object; `midi_enqueue`8→24B; `mix_block`480→464B. These are compiler static frames, not target high-water or total stack bounds. The fixture does not include target main/HAL reachability. Normal disabled compilation is identical; compiled-in idle code adds bounded condition checks. New quarantine processing is fixed27keys, not unbounded scanning. Quiet inspection reuses bounded existing arrays; no new per-sample processing. No native timing number is represented as an FM1 gain/deadline result.

## Remaining gates and reproduction

```sh
python3 tools/u43b/resources_2a3.py --out /tmp/u43b2a3-resources-NEW
python3 tools/u43b/qualify_2a3.py --out /tmp/u43b2a3-focus-NEW \
  --parent-view /tmp/u43b2a3-resources-NEW/parent-view
```

New output directories only; no worktree/toolchain/target/archive is created. Source/text evidence and source hashes accompany this checkpoint; executables/source views stay outside Git. Existing target collectors are not updated or claimed valid for this changed production set.

GO: local producer/held-input checkpoint under the current single-foreground and serialized C0 contracts. CPU2 dispatch **still runs**; even `SM_PRODUCER_RESERVED` is not a NOR/XIP lease. Next .2a.4 must suppress and qualify dispatch, unresolved completion and hardware idle/XIP safety before any full native lease can be considered. Session/client binding, cleanup and transfer remain later work. No externally usable maintenance adapter, browser grant, uploads or .2a.4 implementation here. New callers outside audited boundaries invalidate coverage and must keep acquisition unavailable.

No PI32V2 build, source publication, merge, flashing or release. Original24-file manifest remains unavailable; no verification claim. Other worktrees and assets remain untouched.
