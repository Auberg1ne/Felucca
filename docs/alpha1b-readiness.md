# COFFEE GRAINS — Alpha1B readiness and V1 priorities

Assessment date: 2026-12-13. Documentation/source inspection only. No target build,
firmware edits, physical USB test, NOR operation, flashing or release performed.
The ongoing .8 experiment remains at d0b09f08fa675b4aa54207e008d7b767e39cee74.
Read-only source reference: .7 9a969c19ff8f369a27bfc7fb068651c59f62f57e.

## Approved product direction

Preserve Alpha1A's existing sound and personalities. Priorities are (1) genuine
physical editor integration, (2) mandatory direct user sample installation,
(3) native UI refinement, (4) inappropriate product-facing Felucca UI cleanup,
(5) stability/hardware qualification. Eight persistent user slots are accepted;
no ninth slot. Sample upload cannot silently be deferred out of V1.
The subsequent owner-approved HOME decision retains startup illustration and
restores four original scientists in a2×2 layout, independently audio-reactive,
with diagnostics moved to dedicated access. This supersedes any undecided
proposal to use parameter-model graphics as the default HOME. Prototype is a
separate task; this readiness assessment does not change rendering.

## A — exact physical editor implementation

Recommended first pairing: firmware source
`a0e7a3df89d1fe4ace20057bae38f5b2efe53caa` (.5a) and its `web/` directory.
The complete web tree is byte-identical between U4.3
`da8cea150593cacb5a7e7449becb43d2be0074bc`, .5a and inspected .7. U4.2 ordinary
parameter controller was introduced at `41f7784e63fa84d039e8e2fe84859d87132d086d`;
U4.1 transport at `9509653210985309cc5b09f97f8f394655841655`.

Serve the actual web directory and dependencies from that source. This is NOT
the published source-only visual laboratory review branch54a915d, which is an
offline visual reference and not a qualified physical backend. Full standalone
V1.4/20-preset assumptions must not be imported: actual current GRAIN factory
presets are CLOUD PAD, GLITCH, FROZEN, SHIMMER (eng_grain.c:1024), plus32 user
preset slots; GRAIN source IDs0 CELLO,2 GTR,3 HIT,13 ORCH,14 PIANO, aliases1/4→0,
and USR1–USR8 raw5–12. Asset provenance is not requalified by this audit.

### Communication and capability table

|Capability|Verified implementation / qualification boundary|
|---|---|
|Transport|Existing USB-MIDI SysEx F0 7D 46 4C cmd…F7; OTA1 compiles editor RX/foreground replies; FLASH1 dependency. CDC/UAC0 are sufficient. OTA0 can enumerate MIDI yet lacks these editor replies (felucca.c:13–46, usb.c:761–933).|
|USB identity|Source uses test VID1209/PID0001, product Felucca; INFO FELUCCA version. Not cryptographic hardware identity or production USB allocation. Do not rename wire identity casually (usb.c:9,228; physical_connection.js:validateInfo).|
|Discovery|User grants Web MIDI SysEx permission, explicitly selects input/output ports, then Connect. No automatic port pairing/reconnect or device-name capability guess (editor.html:3179–3199,3300; physical_connection.js:attach).|
|Handshake|INFO validation requires advertised stable119. Existing command82 v1/layout1, fresh nonzero14-bit nonce; supported count/flags checked. Legacy frozen118 view is not native119. Unknown/legacy devices refused by this physical workflow, not silently mapped (editor_stable.c:4–75).|
|Reads|Descriptors0–117/globals; stable snapshots include119 scalars, explicit track, current engine/preset/global metadata. ID118 is read separately and preserved. DUMP/GET represent base/motion values, not effective audio-rate modulation. No atomic multi-track instant.|
|Ordinary writes|Read-only until explicit Enable parameter editing. TRACK_IDS/GLOBAL_IDS whitelist plus actual descriptor/context validation. Targeted command82 track SET; ordinary global SET. Independent readback required; no optimistic confirmation (physical_parameters.js:TRACK_IDS/create/wireIO).|
|Four-track selection|Explicit authorized select barrier: drain prior edit, select once, refresh descriptors/snapshot, return read-only. Track voices are not reset by selection.|
|Hardware→browser|Manual Resynchronize is implemented. No physical WATCH subscription or background polling; current snapshot can age. External/context edits detected during a transaction suspend editing. This is not complete continuously bidirectional synchronization.|
|Errors/reconnection|800ms request timeout, zero mutation retries;4 backend outstanding reads;8 queued parameter keys+1 job; bounded coalescing; BUSY explicit. Lost ACK/disconnect after send becomes uncertain. Session invalidation prevents stale completions updating replacements. Explicit reconnect/resync then reauthorize.|
|Concurrency limit|No firmware CAS/descriptor revision; an edit between preflight GET and SET can race/ABA. Readback is an observed value, not exclusive ownership proof. Exclusive editor client required; initial bench procedure must avoid simultaneous edits of one parameter.|
|Storage|Project/sample metadata reads only. Physical preset load/store, project load/save, backup restore, sample BEGIN/WRITE/END/ERASE and updater commands blocked in this backend, including raw send. No parameter edits imply permission for these actions.|
|GRAINSTORM|No authoritative USB runtime/config/status API. Browser cannot PLAY/STOP/HOLD/RESPONSE/gesture/memory/morph/sequence STORM; unknown is not IDLE. Native functionality remains available.|
|Sample LAB|Local WAV import/downmix/resample/trim/name/root/optional normalization and decoded ADPCM preview; upload disabled. Destination slot selector is not a storage grant. No device waveform/readback, replacement/delete, capacity authority or installed-audio preview claim.|
|Simulator|Existing emulator is separate; actual integrated S4A read-only bridge/export/startup components are absent in this tree. Mock is explicitly TEST/MOCK; historical111 mock is not physical119 proof. No writable bridge or automatic physical fallback.|

Physical track write IDs are exactly:
`0–7,9–16,33–36,38–40,44–60,91–95,97–100,102,104–117`.
Globals: `0,1,3–11,24`. Fixed/reserved descriptors remain non-editable even if
listed. These cover volume/envelope/LFO, sends/insert parameters, glide/pan/mute,
detune/V-SPRD, four modulation routes, B/C, filter and grain controls.
Blocked: personalityTYPE103, INSERT type96, voice mode37, engine/preset loads,
ID118 writes and other unlisted structural operations. Current sound identity
and GRAINSTORM activation restrictions cannot be authoritatively negotiated.

### Personality/control mapping

Hardware TYPE103 selects CLOUD/FREEZE/STUTTER/SHIMMER (display naming differs
from product CLOUD PAD/FROZEN). B104 and C105 descriptors dynamically resolve:
DRIFT/WIDTH, HOLD/MOTION, RATE/GATE, INTERVAL/HARMONICS. Each range0–127.
D118 labels SPREAD/DRIFT/CHAOS/SPARKLE, range0–100; canonical internal name C.
No DESC118 exists on the legacy endpoint, so the browser rightly refuses writes
rather than fabricating a descriptor (params.c:24–36,249–286).
CUTOFF106 is−50..50 with exact zero bypass; RES107, STRETCH108, WIN109 and
V-SPRD95 are separate controls. Native descriptors and ID118/WIN provenance
safeguards remain authoritative. Hardware personality changes require explicit
resynchronization before browser edits. No physical TYPE selector is enabled.

### Private launch and first test requirements

On the computer actually connected to FM1, serve a matching checkout:

```sh
python3 -m http.server 8765 --bind 127.0.0.1
# Open http://localhost:8765/web/editor.html (NO ?mock=1).
```

A supported secure-context browser with Web MIDI SysEx (e.g. desktop Chromium)
is required; permission/API availability must be checked, not assumed by OS name.
If serving remotely in Codespaces, the browser must still run on the computer
with the USB instrument and use a secure forwarded HTTPS origin. GitHub's HTML
source viewer is not the application. No installer/update link should be used
for this initial editor test. Close all other editors/updaters using those ports.

Future staged bench order, after owner approval and rollback prerequisites:
1. Record OS/browser/USB ports, actual firmware identity and checksum/profile.
2. Read-only permission/port/INFO/native119 negotiation, four-track metadata,
   all current personality descriptors and ID118 snapshot. Connecting must not
   alter a parameter, play a note or request storage/firmware changes.
3. Unplug/cancel/reconnect and unsupported/OTA0 refusal; stale snapshots truthful.
4. Explicit authorize one reversible safe scalar; ACK+readback, hardware listen,
   unrelated values/owners preserved; then safe ranges and all4 tracks.
5. Hardware knob change followed by manual resync; conflict/rapid-input tests;
   simultaneous edits demonstrate documented race semantics, not CAS safety.
6. Gradually add sequencer/STORM/HOLD/FX and CPU2 workload while checking audio,
   deadline/stack/synchronization and UI responsiveness. No sample commands.

Ordinary parameter writes may be captured by existing motion recording and
subsequently by normal autosave. Blocking browser storage commands does NOT
prove zero background NOR activity: project.c:1598–1695 autosaves changed music
when stopped/quiet/idle and RESTORE LAST is enabled. No settings are changed in
this assessment. A future absolutely-no-NOR bench session needs a separately
reviewed control of ordinary persistence; do not silently promise it or change
RESTORE LAST during a read-only test. Sample mutations remain independently
unconditionally refused at editor.c:99 and journal gate145.

## B — complete native inventory

See NATIVE_UI_INVENTORY.md and native-pages-and-menu.tsv/inventory.json:
59 descriptor pages,35 visible for GRAIN,37 menu rows, plus HOME and overlays.
The metadata probe executes page_visible/page_family only, no audio/storage or
test suites. It uses UI HAL stubs; it is not hardware navigation qualification.
The complete legacy ui_test file cannot compile in this profile due its old
unguarded FM6 test reference fop_op (and its own main macro handling); no test
was repaired or disabled to claim a pass. The metadata extractor instead uses
only its stub/include prefix, without executing test cases.

Proposed actions: KEEP all musical controls/safety/credits; POLISH labels and
mode/disabled feedback; REDESIGN HOME and product-facing ABOUT/URLs; REMOVE only
proven irrelevant visible affordances in a later approved UI slice (not DSP,
IDs or serialized settings). OWNER DECISION remains necessary for optional
scope/tracks/levels exposure and developer menus. Four scientist HOME is now
approved, not an open aesthetic vote. Hidden FM6/analog/drum/slice/ARP pages
are not demonstrated user-facing leaks. No musical removal proposed.

## C — smallest Alpha1B candidate

First determine whether existing Alpha1A already advertises stable119 using a
separately approved read-only identity test; OTA0/OTA1 is not proved by its name.
Do not overwrite a working instrument merely to discover this.
If new firmware is needed, propose the existing exact .5a full-profile OTA1
checkpoint a0e7a3d, paired with its unchanged web directory, as the FIRST
ENGINEERING editor bench candidate. No new firmware code is needed to exercise
existing read-only and authorized scalar paths. Keep all musical gates, CPU2,
factory samples, eight slots, FX, ownership and sample refusal unchanged.
Do not call this the final polished/native HOME build: T3 currently replaces
HOME. The approved restoration is an independent visual/resource prototype.
Any altered T3 profile or later .8 optimization needs its own accepted target
results; none is silently folded into Alpha1B.

Alpha1A preserved package SHA256:
`7ed4a37df75d4702b6d10e34de71d7cb5622d3f62035ada8f691e544a5f447ea`.
External source candidate62b0cd140a7e53df6db74be9d9ebeddfa2acc67e is not available
as a local Git object here; exact binary-to-source provenance remains unresolved.
Therefore no exact Alpha1A↔candidate PCM identity is claimed. Existing .5a host
and external target evidence does not substitute for that missing comparison.

Externally reported .5a full OTA1 evidence (no new artifact inspection here):

|Resource|Usage/capacity|Headroom|
|---|---:|---:|
|Application|556164/581564|25400 physical;428 planning against556592|
|Static RAM|55688/73728|18040|
|POOL|337544/368640|31096|
|RAM execution|3456/24576|21120|
|NOINIT|15568/15696|128|

Independent external repeat reports six identical artifacts/seven headers;
matched U3.2 attribution reports7764 B growth. .8 measured correction savings
are not supplied yet; keep its A/B experiment running independently. Source
.6/.7 disconnected helpers add no production includer/state, but they are not
new target-qualified runtime integrations.

Before installation: preserve exact Alpha1A image+manifest and a verified
rollback/recovery procedure for that device; understand project/user sample
compatibility and backup limitations. Browser backup capture/restore are not
qualified physical workflows here. Do not assume reinstalling a firmware image
backs up user data. Verify complete target package identity/integrity, loader,
section/resource/MMIO checks, all musical feature gates, mutation refusal,
required releases and applicable host regressions. Installation itself requires
separate owner approval; none is performed or requested automatically now.

GO: prepare a paired private editor bench handoff and owner-approved read-only
session. NO-GO: claim Alpha1A musical identity, physical editor qualification,
sample installation, final HOME acceptance or release before the stated gates.

## D — remaining V1 work in owner-priority order

|Workstream|Next bounded deliverable|Blocking gates|
|---|---|---|
|Alpha1B physical editor P0|Exact paired source/package/browser manifest, private launch and staged physical results|Alpha1A recovery/provenance; actual device/OS/browser; physical traffic and race behavior|
|Complete connected instrument controls P0/P1|Define truthful V1 coverage; proper negotiated D118 descriptor/edit, safe context/personality and preset workflow, hardware→browser status policy|Protocol/capability ownership, lifecycle restrictions, fail-closed tests; no fake descriptors/WATCH assumptions|
|Native product UI P1|Approved scientist HOME prototype, dedicated diagnostics; label/affordance cleanup from inventory|Actual sprite linked cost, flash budget, LCD/DMA/input/20Hz tests; no scientific model posing as live activity|
|Physical samples P0 mandatory|Checked actual SFR/P33 and watchdog-safe RAM containment; operational lease; session-bound transfer+authoritative capacity; controlled install/recovery|Manufacturer/NOR/reset evidence, IRQ/C1/XIP safety,32-byte state budget, planning ceiling; power loss/unknown commit; no automatic formatting/reclaim|
|Physical sample/editor experience P0|USR1–USR8 upload, naming/replacement/deletion/progress/accurate space/preview semantics and backup interoperability|Real committed sample visibility/readback, allocation/journal exhaustion; no stale slot-only ACK; preserve factories/old maps|
|Final hardware P0|Extended musical+editor+sample stress, independent owners/releases, startup/power/load, USB variants and actual stack/IRQ/C1/LCD measurements|Valid timing bounds and overrun reporting; qualified artifacts and recovery; physical acceptance, not host counts|
|Release P0|Final pinned OTA1 resource/identity/reproducibility/dispatch/package checks, licences/manual/backup/recovery and owner musical approval|Mandatory samples and connected editor pass; per-asset redistribution rights; product USB identity decision|
|V1.1 optional|LFO2, extended creative features, more presets/sample redesign, simulator migration, advanced artwork/animations, broader UI redesign|Explicit future scope; never a substitute for missing V1 sample upload|

No invented completion percentage or guaranteed Christmas schedule. December25
remains the target; unresolved manufacturer-supported containment can block it.
Do not shorten the path by enabling writes or skipping recovery tests. Browser
private testing and native visual prototyping can proceed independently while
that blocker is investigated. The minimum next checkpoint is the paired editor
handoff/approved read-only FM1 session, while .8 finishes its existing target A/B.
The subsequent HOME request is recorded as an authorized isolated prototype,
not authorization to deploy, remove diagnostics or change musical behavior.
