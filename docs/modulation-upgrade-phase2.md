# Matrix smoothing qualification

Baseline: `845edaac312aff0d3039c58002da37b3f275ef7e`. Phase 1 labels are
committed separately. This change adds runtime smoothing only; no parameter,
source/destination ID, protocol, persistent format or engine reservation changes.

## Audit and bounded policy

| Destination | Existing behavior | Decision |
|---|---|---|
| 2 CUTOFF | Existing 256-frame dry/filter bridge handles bypass and polarity; same-sign target steps can be abrupt | Slew same-sign matrix targets over eight control blocks; zero and sign changes retain the original bridge without added delay |
| 26 RESONANCE | Coefficients can step at a control boundary | Eight-block matrix-target slew, independent of cutoff lane |
| 5 PAN | Live block target changes all established pan laws immediately | One eight-block effective PAN slew shared by mono, V-SPRD and CLOUD side routing |
| 19 TONE | `gr_tone()` already interpolates its coefficient within the render block | Preserve existing behavior |
| 25 personality effect | CLOUD allpass gain already slews; FROZEN owns slewed displacement; CHAOS and SPARKLE act on future grain decisions | Preserve existing mechanisms and grain-spawn semantics |
| Other grain controls | POS, SIZE, density, pitch, RAND, grain spray and WIN feed scanning/spawn/captured grain properties | No blanket slew; changing these would change admission/spawn semantics |
| Other continuous routes | AMP/voice pitch/shape, effects, sends and existing LFO controls have distinct ownership and musical timing | Unchanged; this is not a claim that every route is click-free. A separate, measured change is needed before altering those contracts |
| Discrete SRC/TYPE, allocation controls | Discrete/source lifecycle | No smoothing or new destinations |

Implementation: `mod.c` owns Q8 targets and an exact endpoint countdown. A new
target retargets from the current interpolated value. After eight unchanged
control ticks, the effective integer value equals the raw target exactly.
At CTL=32 and 44.1 kHz this is about 5.8 ms. Continuously retargeted fast LFOs
can be attenuated/lagged; this is intentional. No expensive work is added per
sample. A changing lane uses one bounded signed division per control tick.

The cutoff helper is called after existing TONE, immediately before unchanged
`gr_filter()`. Filter signal histories, coefficient mapping, resonance law,
amplitude and bypass/reset state machine are unchanged. New notes retain
existing direct initialization. Only a requested/draining lane is smoothed:
RESONANCE alone must not alter cutoff targets or vice versa.

PAN temporarily replaces only the existing effective PAN during `mix_part()`;
both the idle return and normal exit restore it before existing `mod_end()`
restores stored base parameters. Route removal drains toward the current base.
No new pan law, side buffer, grain read, sample decode or RNG draw is introduced.
Explicit experimental stereo-integration builds retain their prior processing;
this smoothing targets the shipping mono/lightweight-width path.

## Ownership and lifecycle

Audio-owned filter histories: 24 bytes x 3 voices x 4 tracks = 288 bytes.
Audio-owned PAN histories: 20 bytes x 4 = 80 bytes. Reset epochs: 4 x 4 = 16
bytes. Total new BSS: **384 bytes**. These are explicitly per-track even when
single-core builds reuse the original modulation scratch. `modw_t` stays
48 bytes. Grain records, track structures, the 51,552-byte engine reservation
and persistent allocations are unchanged.

Inactive/reassigned voices and engine changes retire histories. Fresh engine
notes clear their voice history. Defaults, sound loads, sound undo and successful
runtime project restore publish a reset epoch; audio consumes it before the
next block. Failed project imports do not publish resets. The aligned epoch
uses existing control/audio publication boundaries (including existing IRQ
protection for undo/project restore), not a new lock or cross-core writer of
filter histories. PAN has no unrelated engine/phase state aliasing.

Fresh playback with no relevant matrix routes takes the authoritative legacy
path. A live route's removal intentionally has a brief tail; downstream effects
are not cleared to force historical-state equality after a modulated session.
The saved knob values never become slewed state.

## Reproduction and results

Use an exact baseline worktree with generated headers available, then run:

```sh
python3 tests/run_mod_filter_smoothing.py --base-tree /path/to/845edaac --out /tmp/mod-slew
```

The runner asserts the oracle SHA. New isolated tests retain strict ASan/UBSan,
including signed overflow. Existing whole-mixer harnesses retain their historical
signed-overflow/shift exclusions; these are not strict arithmetic qualification
of every legacy mixer operation.

- New strict unit harness: **8,738 checks**, including signed routes, lane
  independence, exact endpoints, route removal, rapid retargeting, personality
  changes, voice lifetimes, project restore, reset publication and four tracks.
- **96 exact baseline PCM/state pairs**: four personalities, internal effect
  values 0/25/50/100 and six scenarios including simultaneous tracks.
- Four active-smoothing comparisons intentionally change PCM; RNG draw counts,
  admissions, reverse admissions, peak active grains and decode-load signatures
  equal baseline.
- Actual threaded CPU2 GRAIN/mixed scenes pass with PAN, V-SPRD, CLOUD width,
  cutoff and resonance routes together. The legacy harness prints its broad
  scene denominator even when the runner selects only four scenes.
- Original filter-transition harness passes **3,553,312 checks** unchanged;
  filter response 612 checks, matrix filter gate 496,437 checks.
- Granular-quality runner: all **24 frozen PCM/state captures** repeat exactly;
  short-envelope **152,924,099** checks; STUTTER gate **42,069,041** checks;
  historical persistence/NOR **5,804** checks.
- CLOUD-width gate: **46,783,560** strict checks and 69 baseline pairs.
- Editor stable native/browser, WIN/C provenance and transport gates pass.
  Latest editor run includes preset 109,038 checks and downgrade 362 checks.
- Migration/model, physical bank ownership **26,299**, WIN **5,818**, C
  persistence **109,035** and backup **320** checks pass. Historical destructive
  downgrade counterexamples remain evidence, not rewritten passing expectations.
- Added-destination/browser tests and historical native modulation test pass.

The broad `tests/run_tests.sh` cannot compile on **both** baseline and new tree:
implicit `graph_wheel`/`graph_fm6` declarations in `ui_graph.c` under current
shipping flags/compiler. No unrelated graphics correction or weaker test was
introduced. Diagnostic multi-engine UI runs produce the same four failures on
both trees: power-on preset/undo expectation, T3 MIDI preset selection,
version-2 DRUM record rename/category, and track-2 power-on expectation. No new
failures were found. An early smoothing prototype delayed crossing zero and
failed the existing transition test; this was fixed by delegating zero/sign
transitions to the original bridge, without changing that assertion.

## Transient measurements and limitations

Fixed deterministic sine probe, maximum adjacent output-sample jump:

| Change | Base | New |
|---|---:|---:|
| LP -45 to -5, resonance 0 | 1706 | 386 |
| LP -5 to -45, resonance 0 | 268 | 294 |
| HP +5 to +45, resonance 0 | 1632 | 130 |
| HP +45 to +5, resonance 0 | 250 | 54 |
| LP -25, resonance 0 to 127 | 772 | 340 |
| HP +25, resonance 0 to 127 | 3702 | 472 |

One LP closing case is worse (first edge 162 to 258); a control slew is not a
universal click-elimination guarantee or proof of subjective superiority.
Resonant waveform history matters. No filter redesign is included.

## Host resources and timing

Optimized DSP benchmark: text 548,511 to 551,183 (**+2,672 bytes**), data
16,604 unchanged, BSS 306,088 to 306,472 (**+384**). Full diagnostic UI
executable including lifecycle hooks: text 1,389,530 to 1,392,274 (**+2,744**),
data 34,688 unchanged, BSS 2,856,448 to 2,856,832 (**+384**).
These native executables include their own fixtures; neither delta is a target
flash measurement.

One representative repeated host benchmark (ns/output frame):

| Tracks/routes | Base | New |
|---|---:|---:|
| 1/off | 71.926 | 75.309 |
| 1/active | 78.071 | 80.957 |
| 4/off | 199.466 | 204.836 |
| 4/active | 218.281 | 228.157 |

Host timing is noisy and includes extra constant ownership checks on the
no-route path. It does not establish FM1 deadline safety. Compiler stack reports:
`grain_render` 320 bytes unchanged; `mix_part` 288 to 304 bytes (+16).
No target stack high-water measurement exists. No JieLi target build, link or
hardware timing was performed; flash/RAM fit remains unverified.
