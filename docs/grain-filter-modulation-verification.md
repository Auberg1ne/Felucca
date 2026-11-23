# Filter modulation verification

Base0a032c54fceed927c40e3d2579718f40c8f83eba. No DSP, destination ID, range,
modulation scale, storage, preset or protocol changes were necessary.

| Destination ID | Stable token | GRAIN hardware/browser label | Target |
|---:|---|---|---|
|2 (MD_CUT)|CUT|CUTOFF|per-voice offset added to saved parameter106|
|26 (MD_GRES)|RESON|RESONANCE|effective parameter107, restored after each block|

There is no separate FLT matrix ID in this revision. FLT is the label on fixed
ENV/LFO routing controls; these also contribute to m.cutoff. Matrix CUT2 was
already fully wired. `mod.c:mod_voice_add` adds `(source*amount)>>7` to the
per-voice Q8 cutoff modulation; `mod_voice` combines/clamps this with fixed
routes. `eng_grain.c:grain_render` calculates
`clamp(p[P_GCUT] + m->cutoff/256, -50, 50)` and passes it to gr_filter.
Stored106 is never overwritten by this route. Destination26 uses
`mod_param→P_GRES`, canonical0..127 range scaling and mod_begin/mod_end's
existing temporary effective/base restoration. Both update on the existing
32-frame control cadence. Depth range remains-64..63, with existing integer
rounding (full MODW gives about+62 raw cutoff steps at+63, -63 at-64).

Negative effective cutoff is LPF, positive HPF, effective0 is exact bipolar
filter bypass. A saved base0 with a nonzero modulation offset is intentionally
filtered. Following an active filter, bypass settles through the existing
256-sample transition; it is not an immediate hard switch. TONE, envelope/gain
and other processing remain independent of the bipolar filter bypass.
RESONANCE is intentionally inaudible at effective cutoff0, and negative
resonance modulation at base0 clamps to0 without changing audio.

The only production edits clarify display names: GRAIN's existing CUT token
now renders CUTOFF via mod_dst_name and browser modDst; browser RESON renders
RESONANCE to match the hardware's existing canonical parameter107 label. The
hardware's existing long-name wrapping and browser option refresh handle these
full names. Raw enum strings CUT/RESON, IDs2/26 and all descriptor layouts remain
unchanged. Other engines still display CUT. No extra destination was added.

## Reproduction

```
python3 tests/run_grain_filter_mod.py --out /tmp/filter-mod-verify/full
python3 tests/run_granular_quality.py --sanitize --oracle-tree /tmp/coffee-grc-fd7 --out /tmp/filter-mod-verify/quality
python3 tests/run_editor_stable.py --baseline-tree /tmp/coffee-grc-fd7 --e-tree /tmp/coffee-e-371 --out /tmp/filter-mod-verify/editor
```

`grain_filter_mod_test.c` passes496,437 checks with strict ASan/UBSan including signed-overflow:
all four personalities, every saved cutoff-50..50 and depth-64..63, per-voice
matrix offsets, positive/negative clamps, exact zero PCM with accumulation,
canaries and +/-150000 integrator bounds. Every resonance base0..127/depth
combination is checked against wide reference arithmetic. An8192-block matrix
LFO sweep crosses zero and both polarities with simultaneous alternating
minimum/maximum effective resonance; saved bases restore after every block.
The final dry handoff is checked against gr_output exactly.

The audio runner makes136 deterministic nonzero full-mixer captures across all
four personalities, both destinations and cutoff bases-25/0/+25. Signed
sounding comparisons use depths-16/+16; extrema-64/+63 cover resonance0/127.
All40 non-bypass signed cases change PCM, while eight zero-cutoff resonance
cases preserve exact PCM. Repeats match, final peaks remain bounded and stored
bases106/107 are asserted unchanged after every block. These are measurable
PCM differences, not subjective hardware listening claims.

Existing strict filter transitions:3,553,312 checks passed, including manual/
modulated0↔+/-1, polarity reversal, block boundaries and resonance extremes.
The612-check frequency-response suite also passes: negative LP cutoff falls,
positive HP cutoff rises, and HP treble is preserved without an extra LP stage.
All24 frozen C0 PCM/state fixtures, short envelope152924099, STUTTER gate42069041,
NOR5804, preset, editor/browser and provenance regressions pass. Browser tests
verify GRAIN CUTOFF/RESONANCE and unchanged non-GRAIN CUT labels; the native
matrix metadata tests from the previous commit already prove both stable IDs
are exposed in the hardware/editor descriptor list.

Full-mixer audio fixtures retain their established signed-overflow/shift
exclusions for unrelated historical paths; local new filter tests are fully
strict. No new regression was observed; broad unrelated historical failures
are not claimed fixed. No target compiler, flashing, release, push or merge is
part of this verification. Production changes add no buffers or runtime state.
