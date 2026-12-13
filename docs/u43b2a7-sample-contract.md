# U4.3b.2a.7 Part B — host-only transfer and capacity specification

No wire IDs, capability advertisement, browser upload grant, firmware session
state or physical adapter is introduced. `tools/u43b/sample_contract_2a7.mjs`
is an independent executable specification, not imported by the editor.

## Identity, ordering and uncertainty

An externally established device/client epoch and transfer generation are each
unsigned nonzero 64-bit values. The test model accepts a pre-established epoch;
it does not implement epoch uniqueness, peer authentication, reboot persistence
or physical transport negotiation. These remain mandatory design gates before
wire integration. Generation exhaustion refuses reuse. A transaction binds
slot, total encoded length and full-content SHA256; each packet also binds
operation, 32-bit sequence, offset and length. No sequence wrap is allowed.
One pending command and one receiver receipt are retained; there is no deferred
queue. A duplicate of the last exact packet returns the same modeled receipt
without applying it again; older/reordered/conflicting packets are refused.

Actual wire WRITE packets must additionally bind exact payload bytes (or a
verified packet digest); this metadata-only model contains no payload and does
not prove payload integrity, cryptographic authenticity or electrical writes.
A commit requires independent final content verification and durable journal
publication. The model's `durable` boolean is an assumed receipt property, NOT
proof of real persistence. No existing slot-only ACK can be upgraded to this
contract without a reviewed protocol change. The .6 stale-ACK counterexample
remains a retained regression.

Cancellation before an unresolved command becomes CANCELLED; abandoning an
outstanding command becomes UNCERTAIN. Both block automatic restart and late
ACK resurrection. A lost commit ACK can leave sender UNCERTAIN while receiver
is COMMITTED. No automatic retry, erase or optimistic rollback is authorized.
The receiver model may return its cached commit receipt, but a real client must
query/reconcile authoritative state through a separately designed mechanism.
Lease release on disconnect requires actual controller readiness and storage
resolution; sender cancellation is not a hardware safety proof.

Open integration decisions: epoch creation/persistence and client binding;
wire widths/encoding; command namespace ownership; content and packet digest
validation; cancellation acknowledgement; authoritative query and post-reboot
reconciliation; bounded state ownership. Do not weaken identity to fit3 B.

## Capacity and replacement

The existing native allocator remains authoritative:
`firmware/src/sample_storage.h`, `smp_alloc_find`, `smp_alloc_find_largest`,
`smp_user_stage_begin`, `smp_user_stage_abort`. Eight slots at raw IDs5–12 are
unchanged. Factory IDs and aliases are unchanged. The pool has60 sectors of
4096 B, with one journal sector and59 payload sectors. Payload starts512 B into
an allocation. The model conservatively requires two journal records for
CLAIM/PUBLISH and limits payload to81408 B, matching the retained fixture.

Report separately: logical slots; health/uncertainty; free payload sectors;
largest contiguous allocation; remaining journal records; stage reservations;
quarantined/unreclaimable claims; and revision/freshness of the snapshot.
Unknown health must refuse an installation, even with ample nominal bytes.
Do not conflate an80 KiB nominal slot limit with available storage.

Replacement reserves new space while keeping the old committed sample selected.
CLAIM precedes destructive work; durable PUBLISH changes the selected mapping.
Abort, delete or interruption does not recycle existing claims. Journal
exhaustion can refuse installation with payload sectors still free. No journal
compaction, extent recycling, storage format or migration is introduced here.
The native .6 fixture exercises actual bitmap/staging helpers and zero NOR
mutations. The new JS replacement example is specification-only, not a second
implementation of the durable journal. Real power-loss and reboot recovery
remain acceptance gates, not proved by that example.

## Focused reproduction

Run `node tools/u43b/test_sample_contract_2a7.mjs` for identity, replay, duplicate,
cancel and uncertain commit cases. The unified `qualify_2a7.py` also runs retained
native capacity, browser refusal and transfer tests. Physical upload remains
unconditionally unavailable. No persistence or protocol changes are made.
