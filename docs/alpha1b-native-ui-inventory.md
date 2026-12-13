# Native UI inventory — Alpha1B readiness

Source: `.7` 9a969c19ff8f369a27bfc7fb068651c59f62f57e. Full STORM/GRAIN_ONLY/CPU2 policy; native laboratory enabled. This is a read-only metadata inspection, not physical button/LCD qualification. T3 HOME override is separately documented.

59 compiled page descriptors; 35 visible for GRAIN;37 menu rows. Hidden descriptors are retained for ID/storage/diagnostic compatibility, not evidence that users can navigate to them.

| ID | Descriptor | Reachable for GRAIN | Proposed action |
|---:|---|---|---|
|0|ENV|Yes|KEEP / POLISH|
|1|ENV DEST|No|KEEP hidden; removal requires separate audit|
|2|LFO|Yes|KEEP / POLISH|
|3|LFO 2|No|KEEP hidden; removal requires separate audit|
|4|LFO DEST|No|KEEP hidden; removal requires separate audit|
|5|MOD|Yes|KEEP / POLISH|
|6|FX|Yes|KEEP / POLISH|
|7|SLICER|Yes|KEEP / POLISH|
|8|INSERT|Yes|KEEP / POLISH|
|9|INSERT 2|Yes|KEEP / POLISH|
|10|DLY|Yes|KEEP / POLISH|
|11|REVERB|Yes|KEEP / POLISH|
|12|CHORUS|Yes|KEEP / POLISH|
|13|SCL|No|KEEP hidden; removal requires separate audit|
|14|CHORD|No|KEEP hidden; removal requires separate audit|
|15|EDIT 1|Yes|KEEP / POLISH|
|16|EDIT 2|Yes|KEEP / POLISH|
|17|PERS|No|KEEP hidden; removal requires separate audit|
|18|FILTER|No|KEEP hidden; removal requires separate audit|
|19|A-FILT|No|KEEP hidden; removal requires separate audit|
|20|LANES|No|KEEP hidden; removal requires separate audit|
|21|LANES 2|No|KEEP hidden; removal requires separate audit|
|22|SLICES|No|KEEP hidden; removal requires separate audit|
|23|OPERATOR|No|KEEP hidden; removal requires separate audit|
|24|OP ENV|No|KEEP hidden; removal requires separate audit|
|25|OPERATOR 2|No|KEEP hidden; removal requires separate audit|
|26|OP1 ENV|No|KEEP hidden; removal requires separate audit|
|27|OP2 ENV|No|KEEP hidden; removal requires separate audit|
|28|OP3 ENV|No|KEEP hidden; removal requires separate audit|
|29|OP4 ENV|No|KEEP hidden; removal requires separate audit|
|30|OP LEVEL|No|KEEP hidden; removal requires separate audit|
|31|VOICE|No|KEEP hidden; removal requires separate audit|
|32|VOICE 2|No|KEEP hidden; removal requires separate audit|
|33|VOICE 3|No|KEEP hidden; removal requires separate audit|
|34|SONG|Yes|KEEP / POLISH|
|35|USER|Yes|KEEP / POLISH|
|36|PRESETS|Yes|KEEP / POLISH|
|37|PHRASES|Yes|KEEP / POLISH|
|38|PROJECT|Yes|KEEP / POLISH|
|39|TOOLS|Yes|KEEP / POLISH|
|40|ARP|No|KEEP hidden recovery; OWNER DECISION before code removal|
|41|ARP 2|No|KEEP hidden recovery; OWNER DECISION before code removal|
|42|STEP|Yes|KEEP / POLISH|
|43|DETAIL|Yes|KEEP / POLISH|
|44|AUTOMATION|Yes|KEEP / POLISH|
|45|MIXER|Yes|KEEP / POLISH|
|46|CLOCK|Yes|KEEP / POLISH|
|47|STORM|Yes|KEEP / POLISH|
|48|STORM LINKS 1|Yes|KEEP / POLISH|
|49|STORM LINKS 2|Yes|KEEP / POLISH|
|50|STORM INFO|Yes|KEEP / POLISH|
|51|RELATION|Yes|KEEP / POLISH|
|52|FOCUS|Yes|KEEP / POLISH|
|53|CONDUCTOR|Yes|KEEP / POLISH|
|54|GESTURES|Yes|KEEP / POLISH|
|55|MEMORY|Yes|KEEP / POLISH|
|56|MORPH|Yes|KEEP / POLISH|
|57|SEQUENCE|Yes|KEEP / POLISH|
|58|STEP EDIT|Yes|KEEP / POLISH|

## Actual combined control layouts

- EDIT1 (GRAN): row1 SRC110/POS111/SIZE112/DENS113; row2 PTCH114/SPRD115/RAND116/TONE117; row3 STRETCH108/WIN109. EDIT2 (PERS): row1 TYPE103/B104/C105/D118; row2 CUTOFF106/RES107; row3 VOICE37/DTUNE44/V-SPRD95. Source: params.c GRAIN_GRID and page_param_id. Legacy PERS/FILTER/VOICE descriptors being hidden does not remove these controls.
- ENV combines ADSR1–4 with destinations5–7 and sync102. LFO combines9–16 and91–93: the hidden descriptor titled LFO2 is the existing LFO sync/trigger/polarity subpage, not an implemented second oscillator. MOD is presented under the SCL hardware family, with four routes and SRC/DST/AMT. The old SCL/CHORD pages and SCL held layer are suppressed in GRAIN_ONLY.
- FX family retains local DIST/chorus/delay/reverb sends, SLICER, INSERT+MIX, shared delay, reverb and chorus. FX LAB is gated by NATIVE_LAB and palette10; its MODEL graphics describe controls, not measured audio response.
- ARP family presents12 STORM pages in the listed order: PLAY/STOP, ENERGY, participation/duration; links; INFO HOLD/RESPONSE and legacy recovery; relation; focus; conductor macros; gestures; memory; morph; sequence; step edit. Detailed actual controls are in ui_grainstorm.c:g2_edit/gy_ui_edit/g2_line and ui_grainstorm_draw.c. Persistent runtime is independent of page lifetime; requested and acknowledged state remain distinct.

## Menus

| Tab | Row | Action |
|---|---|---|
|DISPLAY|COLOR|KEEP / POLISH|
|DISPLAY|STYLE|KEEP / POLISH|
|DISPLAY|LARGE|KEEP / POLISH|
|DISPLAY|ANIM|KEEP / POLISH|
|DISPLAY|LEDS|KEEP / POLISH|
|DISPLAY|SCREEN OFF|KEEP / POLISH|
|DISPLAY|SCOPE|KEEP / POLISH|
|DISPLAY|HOME|KEEP / POLISH|
|CONTROL|HOLD|POLISH label: layer gesture threshold, not STORM HOLD|
|CONTROL|KNOB ACCEL|KEEP / POLISH|
|CONTROL|FX LATCH|KEEP / POLISH|
|CONTROL|BPM LOCK|KEEP / POLISH|
|CONTROL|SCALE LEDS|KEEP / POLISH|
|CONTROL|STEP PREVIEW|KEEP / POLISH|
|CONTROL|CHORD ENTRY|KEEP / POLISH|
|CONTROL|SELECT|KEEP / POLISH|
|AUDIO|SPEAKER EQ|KEEP / POLISH|
|AUDIO|USB LEVEL|POLISH / hide unsupported profile-only control; preserve IDs/settings|
|AUDIO|CLICK|KEEP / POLISH|
|AUDIO|CLICK LEVEL|KEEP / POLISH|
|AUDIO|COUNT-IN|KEEP / POLISH|
|AUDIO|TUNE|KEEP / POLISH|
|MIDI|MIDI IN|KEEP / POLISH|
|MIDI|T1 CHANNEL|KEEP / POLISH|
|MIDI|T2 CHANNEL|KEEP / POLISH|
|MIDI|T3 CHANNEL|KEEP / POLISH|
|MIDI|T4 CHANNEL|KEEP / POLISH|
|MIDI|AUTO SELECT|KEEP / POLISH|
|MIDI|SCREEN WAKE|KEEP / POLISH|
|MIDI|LEARN CLEAR|KEEP / POLISH|
|SYSTEM|USB SERIAL|POLISH / hide unsupported profile-only control; preserve IDs/settings|
|SYSTEM|RESTORE LAST|KEEP / POLISH|
|SYSTEM|HELP|KEEP / POLISH|
|SYSTEM|2ND CORE|KEEP / POLISH|
|SYSTEM|CALIBRATION|KEEP / POLISH|
|SYSTEM|INFO|KEEP; proposed dedicated diagnostic entry must preserve existing information|
|SYSTEM|ABOUT|REDESIGN product introduction; KEEP legal credits|

## Other screens, overlays and interactions

| Surface/control | Existing behavior and proposed classification |
|---|---|
|Startup/splash|KEEP existing illustration; preserve calibration/boot/reset indications. Approved HOME follows startup.|
|HOME normal|HOME controls/tempo/transport/channel/16-step strip; scope/tracks/levels options. OWNER APPROVED restoration to four scientists, independent activity. Prototype separately; decide how saved alternate HOME views are presented without overwriting settings.|
|T3 HOME|Current target build replaces normal HOME with rotating diagnostics every6s, refresh up to2Hz. REDESIGN access: retain diagnostics on dedicated path, never default performance HOME.|
|HOME taps/hold|HOME→MIXER→CLOCK→HOME; from other family returnHOME. HeldHOME opens MENU. KEEP.|
|Page taps / SELECT|Family button advances visible pages; SELECT modes BPM/PAGE/MODW/VEL and GLO+SELECT tempo. KEEP/POLISH discoverability.|
|ALGORITHM / PRESETS|Track/engine/context selection and preset browse; MENU uses tabs/rows; PRESETS context switches to sequence/list cursor rather than destroying current pattern. GRAIN_ONLY limits engine selection to GRAIN. KEEP/POLISH labels.|
|K1–K4|Context-dependent values; EDIT/ENV/LFO grids have row selection and context. MOD K1route/K2source/K3destination/K4signedamount. KEEP.|
|PLAY / REC|Transport start/stop, REC arming/count-in; GLO+PLAY restart. Distinct from STORM PLAY/STOP. KEEP/POLISH distinction.|
|Octave / update|OCT± octave; together resets octave. Action pages OCT+execute/OCT−cancel; both held5s triggers UBOOT/update countdown, boot-held pair calibration. KEEP safety/recovery reservations.|
|Quick layers|FX held effects/macros/latch; GLO mute/solo/levels/fill/tap/MIDI learn; EDIT preset/init; SEQ tools/length/div/swing/gate including Euclid; REC record settings. Double-tap locks maps. SCL layer disabled for GRAIN_ONLY. KEEP; POLISH remaining engine-generic legends.|
|Sequence overlays|Step entry, detail CHANCE/RATCH/NUDGE/VEL, held-step parameter locks, automation rows, tool/Euclid/fill; preserve musical behavior. KEEP.|
|SAVE actions|USER32 slots, factoryPRESETS4, PHRASES, PROJECT4 slots, TOOLS; actions/overwrite/erase/init dialogs and SAVE-held undo. KEEP safeguards; POLISH destructive naming.|
|NAME|On-device keyboard/encoder naming for user presets/projects; EDIT rename; OCT+confirm/OCT−cancel. KEEP.|
|MENU subviews|CALIBRATION, INFO, ABOUT/CREDITS scrolling; failure/update/count-in/dialog overlays. KEEP functional safety; REDESIGN product-facing branding only.|
|Screen sleep / wake|Timed off/wake, swallowed wake gesture, MIDI wake policy. KEEP; physically verify LCD behavior.|
|Missing samples / blocked domains|NO SAMPLE fallback notice, unsupported loaded engine ownership/refusals, stopped-only saves, STORM BLOCKED/DRAINING/FAULT and stale/pending notices. KEEP explicit truthful feedback.|
|MIDI learn|Existing map, arm/receive/clear and learned CC interactions. KEEP; validate product naming and avoid destructive default reset.|
|Maintenance UI|No operational sample installation screen/grant exists in .7. Do not invent an accessible maintenance lease from diagnostic mailbox code.|

## Residual identity findings

- Product-facing ABOUT still links github.com/hugelton/Felucca and contains its QR; revise destination/introduction later while preserving attribution and licenses (ui_menu.c:12,127,146).
- USB/INFO uses Felucca/test VID/PID and firmware string; KEEP during compatibility testing. Public identity/VID/PID registration requires a separate release decision, not a cosmetic string substitution.
- Legacy FM6/operator, analog filter, drum lanes and slices remain hidden/unselectable in the GRAIN profile. REMOVE from visible product presentation only if an actual leak is demonstrated; do not delete dormant code/IDs in this assessment.
- Native and browser CLOUD/FREEZE versus CLOUD PAD/FROZEN spelling needs POLISH without changing serialized enums. Generic GRAN/SPRY page titles should be reviewed against existing owner-approved screenshots.
- Scientist artwork and recordings have separate redistribution provenance; owner-approved use does not authorize public repackaging. No public asset delivery is performed here.
- No musical capability is proposed for removal. Owner decisions remain for optional presentation of scope/tracks/levels, developer menus, and final preset collection. Scientist HOME and eight user slots are already decided.
