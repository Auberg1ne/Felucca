# U4.3b.2a — joined refusal foundation, incomplete admission fence

Parent: `35b720b53fd77674486d046e2dc7d0b71cc56127`. Same local feature branch; no publication. Engine remains `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.

**INCOMPLETE. No operational maintenance lease can be acknowledged.** This is the coherent safe checkpoint permitted by assignment section7, not completion of the requested acquisition/entire-lease fence. No successful acquisition or safe active-lease release is claimed. Native sample mutations and browser writes remain closed. No new command, negotiated capability, transfer envelope, persistent field or externally accessible maintenance entry point.

## Production changes and ordering

- `firmware/src/fx.c:mix_block`: pass a per-block join outcome to a new internal poll after VL_RECONCILE, OL_RECONCILE, T1_BEFORE, OW_POLL, T1_AFTER, GA_AFTER, G2_PUBLISH and VO_RECONCILE. OW_POLL can retire a drain; GA_AFTER can change GA state. Neither earlier state is sufficient. The poll occurs before downstream effects and never clears their histories.
- `firmware/src/seq.c`: include the implementation after ownership and GA/G2 definitions.
- `firmware/src/sample_maintenance.h:sm_joined_poll/sm_music_quiet`: C0-only bounded inspection. Reuses ow_packet_idle/ow_health/ow_quiet(0), requires ownership OFF and no pending command, and additionally checks GA, G2 pending PLAY/config/STOP, HOLD and RESPONSE commands/state, mono candidates, gates and legacy ARP HOLD. No all-GRAIN configuration restriction is imposed just to inspect quietness. This is a **musical** predicate, not proof of storage or admission safety.
- `firmware/src/sample_maintenance_mailbox.h:sm_submit/sm_take_result`: three-byte internal request/result mailbox under the existing FELUCCA_OWNERSHIP_LIFECYCLE_TEST gate. No new compile flag or wire interface. Firmware has no submit caller; focused tests exercise the internal functions. These helpers must not be used by a future wire command as permission to modify samples.

Mailbox: EMPTY → REQUEST → RESULT → EMPTY. Foreground exclusively owns command until REQUEST publication; C0 owns result until RESULT publication; foreground consumes once before another request. Busy/invalid submissions change nothing. Publication uses the existing RING_PUBLISH compiler barrier and byte-sized volatile phase on the **same CPU0**, with one non-reentrant foreground producer. Not a cross-core mailbox or portable C11 threaded protocol. No counters to wrap, retries, locks, allocations or overwritable queued release. An unconsumed result creates explicit backpressure. Results are JOIN_FAILED, MUSIC_BUSY, FENCE_UNAVAILABLE, or ALREADY_OFF (internal release when no lease can exist). **There is no acquired state or grant result.**

Successful C1_WAIT retains the existing FM1_C1_SYNC/matching DONE contract; new code adds no C1 reads or writes. Dispatch rejection and any nonzero wait result mark this block unqualified for maintenance, even when ordinary fallback renders it. A later successful block can be inspected afresh; no prior failure is represented as successful acquisition. CPU2-disabled/no-job blocks still cannot grant a lease. Existing HAL timeout/hold/fallback remains unchanged; no physical XIP-idle or halt proof is claimed.

## Coverage and exact blockers

| Path | This checkpoint | Remaining operational-fence requirement |
|---|---|---|
| Reconciled owners, voices, pending admissions, sustain and input identity | Inspected only at joined C0 boundary | Preserve authoritative predicates while fenced; do not infer liveness from cached ENV |
| events_block / keyboard_block / MIDI | Unchanged; refused request does not swallow notes | Quarantine rejected/held input without replay, while preserving required releases and accepted identities |
| LIVE / SEQ / ARP / G2 / GA / HOLD | Busy-state inspection; no admission fence | Gate actual producer admission/commands and pending replay for the entire lease |
| CPU2 submission | Record rejection/completion failure, no scheduling change | Prevent every new conflicting job throughout an acquired lease; qualify unresolved completion and RAM-idle handling |
| Foreground preset/project changes | Unchanged | Rendezvous with in-flight foreground work, then fence all mutation paths |
| Competing storage operations | Unchanged | Establish serialized transaction exclusion and fault-aware release |
| Sample BEGIN/WRITE/END/ERASE and journal writes | Existing unconditional native refusal retained unchanged | No authorization until full fence and later session-bound protocol are qualified |

Concrete foreground integration surfaces: `project.c:project_load/project_restore_runtime/project_save_as`, `upreset.c:up_load`, `storage.c:st_save_to`, editor handlers and backup writers. A foreground operation may be interrupted between its initial check and its mutation. A quiet C0 snapshot or adding entry guards alone cannot prove exclusion of that in-flight operation. A foreground rendezvous plus an audited entire-operation fence is still needed. This is unfinished engineering, not a claim of impossibility or a request for larger budgets/renewed approval.

No existing producer is stopped, cancelled or fenced in this intermediate checkpoint. Rejected requests do not create an operational fence, so their input continues normally rather than being replayed later. ALREADY_OFF is not an active-fence release test. Complete held-input rejection, safe release, storage-fault recovery and acquire/dispatch exclusion remain unqualified. U4.3b.2b wire integration must wait for these remaining .2a obligations.

## Focused evidence

Fresh strict ASan/UBSan, no sanitizer exclusions:

- 60,152 checks in `tests/u43b2a_maintenance_test.c`, repeated deterministically: actual mixer hook with a host pthread C1 success/join, dispatch refusal, accepted-but-not-completed and full-job/error hold-before-fallback models; explicit unresolved join; busy-result backpressure; 10,000 request/result cycles; owner/drain/pending/health/voice/input/transport/sustain/GA/HOLD refusal; real MIDI admission and release remain available after refusal. Failure models do not simulate unsafe live C1 continuing after fallback.
- Existing `tests/u43b_sample_gate_test.c`:124 checks, repeated; all eight slots' native mutations remain refused, zero NOR writes/erases, unrelated owners retained. Source unchanged.
- Existing strict ownership lifecycle `pure`:51 checks, repeated. No new complete ownership/CPU2 scheduling qualification claim.
- Fresh candidate16 selected PCM/state/RNG/admission/decoder histories exactly match the retained parent checkpoint evidence (`docs/qualification/u43b/results.json`), already established equal to U43. Four personalities × C0/C100 × single/four-track histories. No full historical rerun or new sanitizer exclusions. Plain audio fixture as before.
- Plain native exact-parent comparison: default-off .text/.rodata/.data bytes identical and .bss size identical. Source view materializes only parent fx.c/seq.c from Git and links unchanged dependencies; it is not another Git worktree. File-prefix mapping normalizes temporary include paths only.

No failures in the executed focused gates. No inherited failures repaired or reclassified. The historical unsafe U43 oracle/evidence remains untouched. Not run: full successful-lease/fencing tests, storage transaction qualification, broad historical suites, PI32V2 or physical tests. Browser/editor/emulator sources, sample assets, IDs, 119parameters, storage formats, DSP, allocator and ownership capacities are unchanged. Historical24-file manifest remains unavailable; no verification claim.

## Resources and bounded work

Native uninstrumented O1 retained gate fixture, owned profile vs exact parent: .text +640B, .rodata0, .data0, linked .bss0, .pool0. The new mailbox is **3 explicit writable bytes**, verified by sizeof and native nm; zero linked BSS delta absorbs layout/padding and does not mean zero new state. Cumulative new explicit maintenance state3/32B; no POOL or buffers. Helpers not called by firmware can be eliminated, so these numbers do not estimate later operational-caller reachability.

Native GCC static mix_block frame464→480B (+16B); test main784B unchanged. Strict instrumented helper frames: sm_submit16B, sm_take_result16B, sm_music_quiet32B, sm_joined_poll16B. These are native static frames, not target high-water, complete interrupt stack bounds or instruction timing. ASan aggregate section growth includes redzones/metadata and is not the plain resource result. Raw reports are retained.

Per ordinary block: one bounded phase check; join outcome is a local scalar. No new scan on a block without an internal request. A requested musical inspection uses existing fixed-size ownership scans, including at most16×128 MIDI note cells,32voices,96requests and288components, plus other fixed arrays; short-circuit refusals can stop earlier. No measured target cycles, timing improvement, deadline or XIP fit is claimed. PI32V2 application/RAM/POOL deltas remain unknown; complete-correction8192B/32B cumulative limits are unchanged.

## Reproduction and decision

```sh
python3 tools/u43b/qualify_2a.py --out /tmp/u43b2a-focus-NEW
python3 tools/u43b/resources_2a.py --out /tmp/u43b2a-resources-NEW
```

Both output locations must not already exist. Raw results/commands are in `docs/qualification/u43b2a/`; binaries and temporary source views remain outside Git. Existing U4.3b target collector is intentionally **not updated**: its production allowlist does not admit these new files, so do not treat it as a valid target recipe for this checkpoint. No target build requested or performed.

GO: local refusal-foundation checkpoint only. NO-GO: completed .2a operational lease, .2b wire integration, native/browser writes, target/physical qualification or feature publication. Existing feature worktree preserved; archived35b720b remote remains unchanged. No push, merge, flashing or release.
