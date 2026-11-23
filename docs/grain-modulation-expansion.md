# GRAIN modulation matrix expansion

Base594e58fb2c3243c27d5e36a7e114e8b3ffdba7eb; development branch
feat/coffee-grains-granular-quality. No audio algorithms, storage geometry,
parameter IDs, sample assets, factory defaults or engine API changes.

## Audited architecture

Source of truth: `params.c:N_MSRC/N_MDST/MSLOT`, `mod.c:mod_begin/mod_voice/
mod_end/mod_note/mod_time/mod_dst_name`; `voice.c:track_render`,
`fx.c:mix_part`; `eng_grain.c:grain_block/grain_render/gr_spawn_one`.
Four slots store SRC/DST/AMT in existing P_M1SRC..P_M4AMT fields. Source and
destination enum IDs are distinct from parameter IDs. AMT is signed-64..63.

| Source ID | Name | Value / update |
|---:|---|---|
|0|OFF|inactive|
|1|LFO|Q15 bipolar or unipolar, fade and DEPTH; previous block|
|2|ENV|Q15 amplitude envelope; per voice, or latest voice one block late|
|3|VEL|note velocity*258; latest note for track destinations|
|4|KEY|512*(note-60), clamped bipolar Q15|
|5|RAND|bipolar note-on xorshift snapshot; separate existing RNG|
|6|MODW|CC1*258; default0|
|7|AT|channel aftertouch*258; default0|
|8|EXPR|CC11*258; default unity|
|9|S&H|existing track LFO cycle random snapshot, bipolar|
|10|SLEW|interpolation between existing LFO cycle snapshots, bipolar|

Existing destinations, preserved exactly:

| DST ID | Name | Effective target / scaling |
|---:|---|---|
|0|OFF|none|
|1|PITCH|per-voice pitch; AMT63 at full source about11.8 semitones|
|2|CUT|per-voice filter offset; AMT63 about63 raw steps; GRAIN clamps-50..50|
|3|SHP|per-voice shape/position offset; AMT63 about63 steps|
|4|AMP|per-voice multiplicative gain0..1; bipolar source mapped to0..1|
|5|PAN|track P_PAN, signed descriptor range|
|6|DIST|P_DIST,0..127|
|7|CHO|P_CHOR,0..127|
|8|DLY|P_DLY,0..127|
|9|REV|P_REV,0..127|
|10|RATE|P_LRATE,0..127|
|11|VIB|P_LD_PIT,0..127|
|12|E1|GRAIN SRC110, existing discrete source enumeration|
|13|E2|POS111,0..127|
|14|E3|SIZE112,0..127|
|15|E4|DENS113,0..127|
|16|E5|PTCH114,-24..24|
|17|E6|grain spray115,0..127|
|18|E7|RAND116,0..127|
|19|E8|TONE117,0..127|
|20|DEPTH|multiplicative LFO depth0..1, before its routes|
|21|VEL|note-on velocity offset, clamped1..127|
|22|TIME|late-only sequencer offset0..30ms, additionally step-bound|

Track destinations5..19 use signed additive full-descriptor-range scaling.
Per-voice destinations1..4 combine fixed ENV/LFO routing and matrix values;
VEL/TIME are sampled at note/step events. No old ID or formula changed.

Added destinations:

| DST ID | Hardware/editor meaning | Parameter ID | Raw range |
|---:|---|---:|---|
|23|personality B: DRIFT/HOLD/RATE/INTERVAL|104|0..127|
|24|personality C: WIDTH/MOTION/GATE/HARMONICS|105|0..127|
|25|hardware D: SPREAD/DRIFT/CHAOS/SPARKLE|118|0..100|
|26|RESON|107|0..127|
|27|STRETCH|108|0..127|
|28|WIN|109|0..127|
|29|V-SPRD|95|0..127|

The TYPE order above is CLOUD, FREEZE, STUTTER, SHIMMER (not display marketing
order). Internal personality-A/B names104/105 are hardware B/C; internal C118
is hardware D. TYPE103 (hardware A) is deliberately unmodulated/discrete.
New destinations operate only when rendered and requested engines are GRAIN;
other engines ignore them. Their enum slots remain selectable but display '-'
on hardware outside GRAIN, avoiding renumbered lists on engine changes.

All are updated once per32-frame audio block (about0.726ms/1378Hz at44.1kHz).
Each route adds `(((source*amount)>>6)*range)>>15`; duplicate targets sum before
one clamp. AMT63 is slightly less than a full range; AMT-64 reaches a full
negative range. WIN remains per-grain spawn-latched; existing TONE, filter,
SPREAD and DRIFT smoothing and personality scheduling remain unchanged. No
coefficient/state smoothing was added to controls that previously had none.

## Missing parameters and decisions

All continuous controls on the current GRAIN EDIT grid now have destinations,
except DTUNE44: fine offsets are allocated at note-on, so temporary block writes
would not retune sounding UNISON voices. Adding it requires a separate lifecycle
design. VCE37, TYPE103, hidden GLMOD41/PRIO42/ALLOC43/MUTE40 are discrete and not
added. Hidden PAN39 was already available. Hidden GLD38 is a shared glide/voice
lifecycle control, not a new grain-spawn destination. Shared ENV/LFO envelope
rate/depth and voice-allocation controls outside GRAIN EDIT are not added to
this scoped expansion; existing matrix and fixed ENV/LFO routes remain intact.

Existing caveat: CLOUD/FREEZE override grain spray115 with personality WIDTH/
MOTION105; E6 is consequently not independently audible in those types. This
pre-existing DSP behavior is untouched; the newly available105 route supplies
the actual position-spread control. At CUTOFF0, RESON is intentionally inaudible.
GATE0 intentionally silences STUTTER, and SHIMMER's existing2x pitch cap can make
positive INTERVAL changes converge. These are not missing modulation updates.

## Base/effective ownership and costs

The established matrix mechanism temporarily writes effective values to the
part's t->p inside mod_begin, keeps at most four unique parameter IDs/base
values in its existing modw_t, and restores them in mod_end before leaving the
audio block, including the idle return. Main-loop UI/editor/project access is
excluded by the existing ISR/C1 scheduling barrier. No new concurrent writer
or publication channel is introduced. CPU2 owns each part and its modw_t;
no buffer/state is shared between tracks. New ID118 still fits the existing
uint8_t kid[]; offsets remain four int32s. No extra sample reads, grain capacity,
RNG calls, heap allocation or per-sample modulation work. Modulating scheduling
controls can naturally change subsequent admission/RNG counts through their
existing DSP behavior; the matrix itself makes no random draws.

## UI, browser and transport

Hardware names use mod_dst_name and the canonical descriptors. Effect labels
reuse grain_effect_label, moved from the UI-only file into params.c. Matrix
cache keys include TYPE without adding state, so external personality changes
redraw labels. Long full names wrap into two lines in the existing cards/rows;
no source/destination names are abbreviated or reinterpreted. Matrix slot,
encoder and scrolling semantics are unchanged.

web/editor.html uses firmware-provided DST descriptors on actual connections;
its separate mock list is updated to exactly30 entries. modDst and option-label
refresh supply the same contextual names, including on track/TYPE switches.
A pre-existing ED_DESC bound of24 names would have hidden entries24..29, so the
firmware, parser and mock now bound the existing variable-length enum tail at32.
No command number, framing, parameter-array ordering, P_COUNT advertisement,
WIN library marker or negotiated ID118 access changes. Old firmware's maximum22
still yields exactly23 strings; the updated parser handles that unchanged. An
old client stops at24 names and ignores remaining tail strings, so it may show
numeric/partial names for newly added destinations; use the updated editor.
All30 firmware names fit the existing response buffer and8-character name limit.

## Storage and compatibility

DST values0..29 fit existing signed16 runtime values, byte-packed preset values
with+64 bias, project fields and all current editor scalar encodings. No new
format or ID migration is required. FUND13/project3840 bytes, presets8/9/192
bytes, retained state, backups and bank geometry remain unchanged. Existing
slots0..22 retain identical meanings/scales and old valid presets load unchanged.
The physical ownership guard and provenance checks are untouched.

This is backward compatibility, not a claim of lossless downgrade of new routes:
older firmware cannot represent23..29 and can clamp them to its last destination
when loading recognized records. Keep an external backup and do not resave new
route-bearing sounds under older firmware. A guarantee of lossless downgrade
would require a separate semantic format/version policy; none is silently
introduced here. Unknown/future-format bank protections do not protect against
loss inside an otherwise recognized old format.

## Validation and limitations

Reproduce:

```
python3 tests/run_grain_mod_dest.py --out /tmp/mod-expand/new
node tests/grain_mod_browser_test.mjs
python3 tests/run_granular_quality.py --sanitize --oracle-tree /tmp/coffee-grc-fd7 --out /tmp/mod-expand/quality
python3 tests/run_cloud_width.py --base-tree /tmp/coffee-cloud-c421 --out /tmp/mod-expand/width
python3 tests/run_editor_stable.py --baseline-tree /tmp/coffee-grc-fd7 --e-tree /tmp/coffee-e-371 --out /tmp/mod-expand/editor
python3 tests/run_grc_migration.py --oracle-tree /tmp/coffee-preset-evidence-606 --out /tmp/mod-expand/migration
```

New strict math tests pass1,735,953 checks and cover every cached source, released ENV gates, engine changes, every depth-64..63, new destination, personality and
track; descriptor clamps, duplicate routes, exact base restoration, isolation,
project round trips, complete names and hardware label bounds/cache refresh.
New native editor/preset tests pass573 checks and cover all30 old/new destinations in four slots,
GET metadata and actual preset save/reload. Browser checks compare complete
firmware/mock tables and contextual labels. Audio comparisons cover7 destinations
x4 personalities x2 signed depths, deterministic repeats and nonzero output,
checking saved bases after every block. Audio fixtures use depths-16/+16 and
low notes to avoid intentional GATE0 silence and pitch-cap convergence; numerical
tests cover the full depth range. Four real threaded GRAIN/mixed scenes distribute
all seven destinations across tracks and four slots, matching every split.

All24 frozen legacy PCM/state captures and repeat pass. The existing width69
compatibility pairs, four-track CPU2 scenes, short-envelope152924099 checks,
STUTTER gate42069041, historical NOR5804, editor/browser and ownership/migration
regression gates pass, along with strict filter-transition3553312, LFO/MOD UI45563
and hardware-D UI1068419 checks. Full-mixer fixtures retain historical signed-overflow/
shift exclusions; new local matrix/UI/editor tests use strict ASan/UBSan.
The old modulation suite first stopped under strict sanitizers at the unchanged
ANALOG eng_analog.c:177 negative left shift. With its established mixer exclusions
it passes. Its host instruction counter is unavailable and explicitly skipped.
Broad unrelated historical failures are not claimed fixed.

Host -O2 benchmark executable versus exact594e58f: text548267→548607(+340),
data16540→16604(+64), BSS306088 unchanged. This DSP benchmark does not retain
all UI code. A diagnostic full-UI host executable measured text1389050→1389442
(+392), data34624→34688(+64), BSS2856448 unchanged. Target flash totals require
an actual link. No engine/grain/
track state growth, buffer allocation or engine-reservation change. Median of3
host full-render ns/frame (one/four tracks): matrix off66.010/172.771 base versus
67.279/172.342 new; four old E routes70.342/173.187 base versus69.834/174.201 new,
with exact PCM hashes; four new routes75.918/199.338. The latter change includes
the intended DSP work (SPREAD and personality changes), not just routing cost.
Host measurements do not qualify an FM1 callback deadline. Target stack, flash
and RAM/link fit still require FELUCCA_SIZE=1 ./build_coffee_grains.sh and hardware
timing; no Codespaces or target tooling was required or installed for this task.
