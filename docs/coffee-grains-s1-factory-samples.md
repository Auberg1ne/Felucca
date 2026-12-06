# COFFEE GRAINS S1 — factory sample replacement

Parent: `599488606f540caab6d3605894f5c4021aeea62a`.
Branch: `feat/coffee-grains-s1-factory-samples`.
Engine: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`, unchanged.

The user clarified that S1 preserves the **eight existing user slots**, USR1–USR8,
raw IDs5–12. The requested ninth was a baseline-count error; no slot was added,
removed or repurposed. No firmware source, DSP, ownership, parameter, storage,
editor protocol or engine-submodule file was modified.

## Identities and intended sound changes

| Visible slot | Raw source ID | Previous asset | New asset | Old 22k frames | New 22k frames | Old aligned IMA B | New aligned IMA B |
|---|---:|---|---|---:|---:|---:|---:|
|1|0|DRONE.wav|CELLO.wav|129225|35831|64614|17916|
|2|2|HIT.wav|GTR.wav|25469|44100|12736|22050|
|3|3|LUTE.wav|HIT.wav|43531|12862|21766|6432|
|4|13|PIANO.wav|ORCH.wav|126000|59718|63000|29860|
|5|14|VOICE.wav|PIANO.wav|66388|74418|33194|37210|
|Total||||390613|226929|195310|113468|

Raw IDs are **not browsing positions**. Seven factory/preset records remain:
indices0,1,2,3,4,5,6 map to raw0,1,2,3,4,13,14. Hidden historical IDs1/4 still
alias source0, with no separate PCM. Five unique zones serve the five exposed
factories; no extra factory sound was silently replaced. USR1–USR8 retain raw5–12,
physical journal/allocator geometry, upload/export and backup IDs.

Factory preset numerical values remain byte-identical (`eng_grain.c:1024`):

| Preset | Unchanged SRC | Intentional new source |
|---|---:|---|
|CLOUD PAD|0|CELLO instead of DRONE|
|GLITCH / STUTTER|2|GTR instead of HIT|
|FROZEN|14|PIANO instead of VOICE|
|SHIMMER|13|ORCH instead of PIANO|

This is deliberately **not a preset redesign**. HIT is available at raw3, but
GLITCH was not silently redirected to it. Existing projects/presets referencing
factory IDs intentionally sound different with this library. User-sample audio,
parameter values, modulation, personalities, GRAINSTORM PLAY/LINK/ENERGY/HOLD,
P1.2 controls and navigation are otherwise unchanged.

## Originals and deterministic preparation

`assets/coffee-grains-s1-masters/` preserves all five supplied WAVs and the
original `manifest.json` byte-for-byte, plus SHA256SUMS. All five supplied hashes
were verified before conversion. These are user-provided recordings; no new
copyright or CC0 claim is made. Original RIFF metadata (including BEXT/LGWV/cues)
is retained in those originals. They contain no SMPL loop declaration.

`tools/prepare_s1_factory.py` checks the complete manifest/order and **all five
source hashes before writing any derivative**. Validation remains active under
Python -O. It requires stereo, 44100 Hz, 16-bit PCM and complete frames; uses the
existing `sampleio.read_any_wav()` arithmetic stereo average; writes canonical
mono 44100-Hz WAVs into `assets/coffee-grains-factory/`; and writes a derivative
manifest containing both master and mono SHA256s. `--verify` performs no writes.
A corrupted last master is tested to leave a sentinel first derivative untouched.

The production generator uses its existing coffee override path with the new
five filenames/display names. It now verifies derivative hashes and includes
that manifest in its cache identity. No codec or resampler implementation changed.
Old DRONE/LUTE/VOICE derivatives are removed from the active asset directory;
the exact parent remains the rollback source. Unrelated factory-preview originals,
synthetic-wave generator, tables, boot/home artwork and fonts are untouched.

Commands:

```sh
python tools/prepare_s1_factory.py --verify
# Only to reproduce the tracked mono derivatives from the preserved originals:
python tools/prepare_s1_factory.py
FELUCCA_SLICE=0 FELUCCA_FACTORY_22K=1 python tools/gen_samples.py build/gen/felucca_samples.h
```

### Audio preparation observations

All originals have **identical left and right PCM**: correlation1, mono/stereo
RMS difference0 dB. Thus averaging loses no phase information or level. No
normalization, gain change, onset removal, fade, time stretch, pitch correction,
effect or arbitrary truncation was applied.

| Master | Original frames / seconds | Original mono peak | Original RMS | Actual decoded peak | Decoded RMS | IMA SNR dB |
|---|---|---:|---:|---:|---:|---:|
|CELLO|71662 / 1.624989|26498|5461.45|26585|5459.91|40.64|
|GTR|88200 / 2.000000|29760|8248.88|29749|8247.63|44.90|
|HIT|25725 / 0.583333|17001|1286.31|18041|1263.36|20.33|
|ORCH|119437 / 2.708322|19499|3629.46|19646|3625.16|31.84|
|PIANO|148837 / 3.374989|29717|6920.44|29629|6914.79|33.79|

Original, mono, resampled and decoded full-scale rail counts are zero. IMA can
overshoot an input peak through quantization (notably HIT) while remaining
bounded. SNR compares firmware-decoded output with the resampled PCM, not with
an unrelated resampling standard. HIT's transient incurs the largest codec error;
this is the unchanged 4-bit codec, not a new quality setting.

The existing target rate is 22050 Hz (`FELUCCA_FACTORY_22K=1`). Its existing
resampler uses a two-sample moving average and linear interpolation. It is not
a new high-order antialias filter. Measured master energy above11025 Hz is below
0.019% for each recording (unwindowed spectral observation, including boundary
leakage); this is not a universal alias-free guarantee. No resampler improvement
was smuggled into S1. Output has floor(N/2) frames: odd-length originals lose only
one source-frame-equivalent (22.68 us) at the terminal resampling boundary, not a
musical truncation. Full playable duration is otherwise retained.

All zones retain current coffee-factory policy: nonlooping, root16=960 (the
existing MIDI60 audition anchor, **not measured instrument tuning**), ls=le=n,
rate32768 in Q16. No sustain loop was invented. Decoded first/last values are
recorded in JSON; GTR ends at +10588, ORCH -2213, PIANO -3240. Those endings were
not faded. Listen for edge character when scanning/reversing near them; no claim
of click-free source boundaries or physical listening acceptance is made.

## Format, bounds and other embedded assets

`gen_samples.Builder.add` uses existing `sampleio.ima_encode`: signed 4-bit IMA,
low nibble first, predictor0/index0 at each zone start; continuous zone streams,
**not independent WAV-IMA blocks**. Odd final nibbles are padded, then each zone
start is aligned to two bytes. New encoded payload113465 B plus3 alignment bytes
=113468 B. The five 28-byte zone records and seven 8-byte target set records
remain the same count/layout; preset/alias/source/name table counts also remain.
Names/string pooling and linker alignment require an actual link to measure.

`eng_grain.c` keeps GR_SEG=256, GR_NIDX=1075, reverse cache128, GR_NG=12,
GR_POLY=3, rate cap2 source samples/output sample, decode budget8 per output sample.
All new lengths fit the existing seek-index capacity, including the supported
44100-Hz generator mode. No array, voice or grain limit was reduced. New lengths
can change index-build completion, traversal duration, fitted grains and seeks;
identical new-content injection isolates DSP equivalence from intentional audio
changes. Existing per-block admission/decode limits remain authoritative.

Optional SLICE BREAK is **22050 additional ADPCM bytes**, byte-identical in the
parent/candidate generator comparison, and absent from the compact SLICE=0
firmware profile. The historical SLICE audition alias shares factory raw3's zone
and therefore intentionally follows its replacement HIT, without a second PCM
copy. The optional legacy SLICE label/internal PIANO macro names are not renamed
in this all-GRAIN/SLICE=0 task. Five old factory-preview sources remain on disk
for provenance/legacy tooling but are overridden, not additional embedded sounds
in the compact library. No independent embedded sample set was deleted.

## Host qualification and limitations

Fresh results and raw records: `coffee-grains-s1-results.json`.

- Every original hash/format/order verified; mono derivatives bit-reproduce;
  all hashes validated before conversion, including a bad-last-master negative
  test. Corrupt derivative rejected before encoding.
- Direct builder replay and cached generator replay produce identical headers
  and encoded streams. No historical golden file changed.
- Actual `gr_dec()` and `sample_next()` strict ASan/UBSan agree on **all226929
  decoded frames**, five complete zones, valid predictor/index/ranges and tails.
  Independent Python IMA decoding also agrees sample-for-sample.
- **60/60 exact parent-versus-candidate PCM/state pairs**: five samples × four
  personalities × forward, reverse and positive-C/filter-modulated scenarios.
  Both compiled source trees receive exactly the **same new generated header**.
  PCM, RNG, grain state, admission and decoder signatures match. All20 reverse
  cases admit reverse grains; all20 forward cases admit forward grains.
  Nonzero output required; maximum observed peak17741, active grains12,
  decode load524160 < existing524288 cap. These are host observations, not FM1
  deadline or shedding qualification.
- GRAINSTORM actual direct/HOLD lifecycle **16320979 checks**, 262144-block audible
  soak with new-library hash `348d92f8bd678756`, exact replay; strict control1964,
  mailbox strict ASan/UBSan and ThreadSanitizer pass. The old factory-library PCM
  hash is intentionally inapplicable; no old oracle was overwritten.
- Additional all-five-source × all-four-personality direct/HOLD test: **20 cases,
  339540 checks**, nonzero output, bounded active requests and exact replay.
- **48 CPU2 actual success/failure/fallback histories plus deterministic replay**
  pass. Ownership lifecycle, T1, T2/T3 helpers, envelope/gate/filter/matrix/browser
  and register-access gates pass with new assets.
- Strict GRC persistence **109035 checks** and user-preset tests pass: versions,
  parameter mappings, 3840-byte project slots, 192-byte preset records unchanged.
- S1 browser test covers the new mock descriptor names, original raw IDs and
  aliases; existing legacy ordering test also passes. Only current eight-slot
  mock factory labels changed; legacy three-slot profiles and protocol are intact.

### Inherited storage-fixture findings, not hidden passes

The historical sample-delete fixture uses flat-memory XIP rebasing outside the
C bounds of SMP_DATA. Strict UBSan reports that access in eng_slice.c:158 in
**both exact parent and candidate using the same injected header**. This prevents
claiming a clean strict-sanitizer run of that legacy fixture. The new complete
factory decoder gate has no sanitizer exclusions.

Its native COFFEE-profile run also reports one historical C3 expectation failure:
`project restore cannot authorize quarantined engine sources`. The exact parent
reproduces the same exit1/failure under identical flags and sample content; the
runner requires that exact match and records it as an inherited limitation.
No storage code or test expectation was repaired. All other checks pass. The
fixture's full multi-engine native profile passes all261 checks. Actual public
user IDs/all-eight reader/delete/reboot/journal paths remain exercised, and the
separate strict GRC/preset gates pass. These results must not be summarized as
"all historical tests green" or as a newly fixed storage issue.

## Resources

Measured raw ADPCM reduction: **81842 B** (195310→113468), plus unchanged table
layouts. The optional BREAK adds the same22050 B in either build if enabled.
Metadata overhead is not subtracted as if removed: five zones140 B, seven target
set records56 B, plus unchanged-count preset/mapping/pointer tables and names.
No claim is made that raw payload reduction equals exact linked application
savings; pointer width, merged strings and alignment matter.

Matched native -Os whole-UI comparison with actual old/new **22050-Hz** headers:

| Section | Parent | S1 | Delta |
|---|---:|---:|---:|
| .text |267550|267550|0|
| .rodata |255928|174072|-81856|
| .data |488|488|0|
| .bss |515144|515144|0|

Native state sizes remain track1840 B, grain-part8160 B, engine reservation51552 B;
project3840 B and preset192 B. User count8. No runtime structure, engine reservation,
stack logic or audio callback operation was added. Matched native compiler frame
sizes are unchanged; the native resource probe omits T2/T3 on both sides and
measures the asset delta, not the absolute target qualification profile. These native measurements are
not target ABI numbers. Static RAM/pool are expected unchanged from52232/333096 B,
but **not remeasured on FM1**.

Subtracting only raw encoded reduction from the supplied581200 B application
suggests roughly499358 B before linked string/alignment effects. This is a
**planning estimate, not a successful link or package**. Actual OTA0 app, RAM,
pool, map, RAM/C1/register checks, callback timing, stack and voice shedding
remain target gates. OTA1 is a separate subsequent build/review, not assumed fit.

## Actual decoded previews

These mono22050-Hz PCM WAVs wrap the **actual strict C firmware decoder output**,
without normalization, resampling, gain or effects. They are not the original
stereo masters and not synthesized approximations:

- [CELLO](coffee-grains-s1-previews/CELLO.wav)
- [GTR](coffee-grains-s1-previews/GTR.wav)
- [HIT](coffee-grains-s1-previews/HIT.wav)
- [ORCH](coffee-grains-s1-previews/ORCH.wav)
- [PIANO](coffee-grains-s1-previews/PIANO.wav)

WAV/PCM hashes and quality/boundary measurements are in the results file.

## Reproduction and FM1 OTA0 handoff

```sh
python tools/prepare_s1_factory.py --verify
FELUCCA_FACTORY_22K=1 FELUCCA_SLICE=0 python tools/gen_samples.py build/gen/felucca_samples.h
python tests/s1_assets_test.py --parent-tree /path/to/clean-p12 --out /tmp/s1-assets.json
python tests/run_s1_samples.py --parent-tree /path/to/clean-p12 --out /tmp/s1-host
python tests/s1_preview_metrics.py --decoded-dir /tmp/s1-host --out /tmp/s1-previews.json
python tests/run_s1_resources.py --parent-tree /path/to/clean-p12 --out /tmp/s1-resources
python tests/run_s1_storm.py --out /tmp/s1-storm
python tests/run_grainstorm_hold.py --out /tmp/s1-hold
python tests/run_grainstorm_hold_cpu2.py --out /tmp/s1-cpu2
python tests/run_grainstorm_hold_regressions.py --out /tmp/s1-regressions
```

In the existing supported JieLi environment, create a separate source worktree:

```sh
git fetch origin feat/coffee-grains-s1-factory-samples
git worktree add --detach /workspaces/coffee-grains-s1-test FETCH_HEAD
cd /workspaces/coffee-grains-s1-test
git submodule update --init --recursive
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
python tools/prepare_s1_factory.py --verify
set -o pipefail
FELUCCA_GRAINSTORM_ALPHA=1 FELUCCA_GRAINSTORM_HOLD=1 \
 FELUCCA_TARGET_T2=1 FELUCCA_TARGET_T3=1 FELUCCA_SIZE=1 \
 ./build_coffee_grains.sh 2>&1 | tee s1-ota0-build.log
```

The unchanged wrapper supplies SLICE0, icons0, CDC0, UAC0, CPU2=1, OTA0, FLASH1,
FACTORY_22K1, BOOT_ART1 and HOME_ART1. Do not use the unqualified default44100-Hz
sample profile accidentally. Record commit/engine/generated-header hashes, app
and package SHA256, map/sections, warnings, RAM/pool and all target validators.
No actual target compiler was available/installed in this task. Do not flash or
replace the rollback artifact automatically. Evaluate OTA1 separately only after
OTA0 resource/integrity qualification; wrapper OTA0 cannot be overridden merely
by prefixing FELUCCA_OTA=1.

## Preservation and scope

Only five active mono assets/names, their provenance, generator integrity/cache
handling, current browser mock labels and new tests/reports/previews are changed.
Original masters are committed separately. No firmware source, engine pin,
project/preset geometry, factory numerical preset, sample decoder, modulation,
ARP, partition, polyphony/grain limit, artwork or legacy golden was changed.
All available prior worktree HEAD/status snapshots and original artifact hashes
are verified; the original24-file manifest remains unavailable and is not claimed
verified. No unrelated F2 optimization, merge, flashing or release was performed.
