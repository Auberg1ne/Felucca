# Page coverage matrix

References are read-only source archives. Concepts are static proposals. Full IDs/controls/scopes and source hashes are in `design/native-page-inventory.json`.

| Native page | Reference / source | Availability | Web counterpart | Visual treatment / completion |
|---|---|---|---|---|
| ENV | mod119/firmware/src/params.c:516 | visible | Sound / ENV | env, env-row2 |
| ENV DEST | mod119/firmware/src/params.c:517 | excluded | Sound / ENV destinations | Excluded — merged into ENV grid row 2 |
| LFO | mod119/firmware/src/params.c:519 | visible | Sound / LFO + GRAIN SETTINGS | lfo, lfo-row2, lfo-row3 |
| LFO 2 | mod119/firmware/src/params.c:520 | excluded | Sound / GRAIN SETTINGS (same LFO) | Excluded — merged into LFO grid row 2; not LFO2 source |
| LFO DEST | mod119/firmware/src/params.c:521 | excluded | Sound / LFO destinations | Excluded — merged into LFO grid row 3 |
| MOD | mod119/firmware/src/params.c:522 | visible | Sound / MOD | mod |
| FX | mod119/firmware/src/params.c:523 | visible | Sound / FX track/master + GRAIN SETTINGS INSERT | fx |
| SLICER | mod119/firmware/src/params.c:524 | visible | Sound / FX track/master + GRAIN SETTINGS INSERT | slicer |
| INSERT | mod119/firmware/src/params.c:525 | visible | Sound / FX track/master + GRAIN SETTINGS INSERT | insert |
| INSERT 2 | mod119/firmware/src/params.c:526 | visible | Sound / FX track/master + GRAIN SETTINGS INSERT | insert-2 |
| DLY | mod119/firmware/src/params.c:527 | visible | Sound / FX track/master + GRAIN SETTINGS INSERT | dly |
| REVERB | mod119/firmware/src/params.c:528 | visible | Sound / FX track/master + GRAIN SETTINGS INSERT | reverb |
| CHORUS | mod119/firmware/src/params.c:529 | visible | Sound / FX track/master + GRAIN SETTINGS INSERT | chorus |
| SCL | mod119/firmware/src/params.c:530 | excluded | Not exposed for GRAIN-only offline profile | Excluded — hidden in GRAIN-only profile |
| CHORD | mod119/firmware/src/params.c:531 | excluded | Not exposed for GRAIN-only offline profile | Excluded — hidden in GRAIN-only profile |
| EDIT 1 | mod119/firmware/src/params.c:532 | visible | Sound / GRAIN source controls | edit-1, edit-1-row2, edit-1-row3 |
| EDIT 2 | mod119/firmware/src/params.c:533 | visible | Sound / GRAIN and personality/filter controls | edit-2, edit-2-row2, edit-2-row3 |
| PERS | mod119/firmware/src/params.c:534 | excluded | Sound / personality D | Excluded — merged into GRAIN grid page 2 |
| FILTER | mod119/firmware/src/params.c:535 | excluded | Sound / filter/window | Excluded — merged into GRAIN grid page 2 |
| A-FILT | mod119/firmware/src/params.c:536 | excluded | Not exposed for GRAIN-only offline profile | Excluded — ANALOG only |
| LANES | mod119/firmware/src/params.c:537 | excluded | Not exposed for GRAIN-only offline profile | Excluded — DRUM only |
| LANES 2 | mod119/firmware/src/params.c:538 | excluded | Not exposed for GRAIN-only offline profile | Excluded — DRUM only |
| SLICES | mod119/firmware/src/params.c:539 | excluded | Not exposed for GRAIN-only offline profile | Excluded — SLICE only |
| OPERATOR | mod119/firmware/src/params.c:540 | excluded | Not exposed for GRAIN-only offline profile | Excluded — FM6 only |
| OP ENV | mod119/firmware/src/params.c:541 | excluded | Not exposed for GRAIN-only offline profile | Excluded — FM6 only |
| OPERATOR 2 | mod119/firmware/src/params.c:542 | excluded | Not exposed for GRAIN-only offline profile | Excluded — FM6 only |
| OP1 ENV | mod119/firmware/src/params.c:543 | excluded | Not exposed for GRAIN-only offline profile | Excluded — DIGITAL only |
| OP2 ENV | mod119/firmware/src/params.c:544 | excluded | Not exposed for GRAIN-only offline profile | Excluded — DIGITAL only |
| OP3 ENV | mod119/firmware/src/params.c:545 | excluded | Not exposed for GRAIN-only offline profile | Excluded — DIGITAL only |
| OP4 ENV | mod119/firmware/src/params.c:546 | excluded | Not exposed for GRAIN-only offline profile | Excluded — DIGITAL only |
| OP LEVEL | mod119/firmware/src/params.c:547 | excluded | Not exposed for GRAIN-only offline profile | Excluded — DIGITAL only |
| VOICE | mod119/firmware/src/params.c:548 | excluded | Sound / VOICE | Excluded — GRAIN grid hides this EDIT page |
| VOICE 2 | mod119/firmware/src/params.c:549 | excluded | Sound / VOICE | Excluded — GRAIN grid hides this EDIT page |
| VOICE 3 | mod119/firmware/src/params.c:550 | excluded | Sound / V-SPRD | Excluded — GRAIN grid hides this EDIT page |
| SONG | mod119/firmware/src/params.c:552 | visible | Projects / song (capability gated) | song |
| USER | mod119/firmware/src/params.c:555 | visible | Library / device bank (unsupported in offline119) | user |
| PRESETS | mod119/firmware/src/params.c:556 | visible | Sound / 20 factory definitions | presets |
| PHRASES | mod119/firmware/src/params.c:557 | visible | No dedicated offline phrase loader | phrases |
| PROJECT | mod119/firmware/src/params.c:559 | visible | Projects / device slots (capability gated) | project |
| TOOLS | mod119/firmware/src/params.c:560 | visible | Sound init / sequencer clear, existing confirm | tools |
| ARP | mod119/firmware/src/params.c:561 | visible | Sound / ARP | arp |
| ARP 2 | mod119/firmware/src/params.c:562 | visible | Sound / ARP | arp-2 |
| STEP | mod119/firmware/src/params.c:563 | visible | Sequencer / grid + tables | step |
| DETAIL | mod119/firmware/src/params.c:564 | visible | Sequencer / row fields | detail |
| AUTOMATION | mod119/firmware/src/params.c:566 | visible | Sequencer / motion (capability gated) | automation |
| MIXER | mod119/firmware/src/params.c:570 | visible | Tracks / four strips | mixer |
| CLOCK | mod119/firmware/src/params.c:571 | visible | Settings / GLOBAL | clock |
| STORM | grainstorm-p53/firmware/src/params.c:598 | conditional | Static future web proposal only | storm-main |
| STORM LINKS 1 | grainstorm-p53/firmware/src/params.c:599 | conditional | Static future web proposal only | storm-l1 |
| STORM LINKS 2 | grainstorm-p53/firmware/src/params.c:600 | conditional | Static future web proposal only | storm-l2 |
| STORM INFO | grainstorm-p53/firmware/src/params.c:601 | conditional | Static future web proposal only | storm-info |
| RELATION | grainstorm-p53/firmware/src/params.c:604 | conditional | Static future web proposal only | storm-rel |
| FOCUS | grainstorm-p53/firmware/src/params.c:607 | conditional | Static future web proposal only | storm-focus |
| CONDUCTOR | grainstorm-p53/firmware/src/params.c:610 | conditional | Static future web proposal only | storm-conductor |
| GESTURES | grainstorm-p53/firmware/src/params.c:613 | conditional | Static future web proposal only | storm-gestures |
| MEMORY | grainstorm-p53/firmware/src/params.c:615 | conditional | Static future web proposal only | storm-memory |
| MORPH | grainstorm-p53/firmware/src/params.c:617 | conditional | Static future web proposal only | storm-morph |
| SEQUENCE | grainstorm-p53/firmware/src/params.c:619 | conditional | Static future web proposal only | storm-sequence |
| STEP EDIT | grainstorm-p53/firmware/src/params.c:620 | conditional | Static future web proposal only | storm-step_edit |

## Additional source contexts

| Context | Source | Treatment |
|---|---|---|
| MENU DISPLAY / CONTROL / AUDIO / MIDI / SYSTEM | menu_items.c:40–85 | All source-visible rows; nine retained hidden rows excluded; CPU2 conditional; no remapped encoders |
| Held FX / GLO / SCL / EDIT / SEQ / REC layers | ui_layer.c:59, layer_knob | Source shortcuts, bounded screen concepts |
| Name USER / PROJECT | ui_name.c:5 | 12 characters; K1 cursor, K2 char, K3 category/random name |
| Twelve confirmations | ui_draw.c:1537 | OCT− NO / OCT+ YES |
| T3 STATE / IRQ / CPU2 | P5.3 grainstorm_t3_format.h:35 | Optional read-only engineering HOME, unavailable values preserved |
| BOOT / HOME | main.c, home_scientists.c, home_levels.h | Cleared procedural fallback, no copied restricted artwork |

## Explicit exclusions

- **Other-engine EDIT pages**: Listed in pages with explicit exclusion; absent from GRAIN-only navigation
- **Second independent LFO**: Not implemented; LFO 2 page is existing LFO settings
- **Native sample upload manager**: No equivalent web-style manager in PAGES; SRC selection and source editing represented
- **HOLD curve editor / DNA / GEL / IMITATE / INTERRUPT / REST**: Not present in P5.3 controls; no visual control invented
- **Scientist splash frames**: Redistribution not established; original procedural fallback only
- **Physical display fidelity**: Static browser-rendered proposals, not firmware or LCD captures
- **Hardware connection/backup success**: No attached device or writable simulator; preserve and show unavailable
- **Calibration measurements**: System action concept only; no target calibration or readings fabricated

Native INFO reads FIRMWARE / USB / CPU (`ui_menu.c:395`). CALIBRATION has PRESS and TURN RIGHT stages (`ui_input.c:1825`); any piano key cancels, 30s inactivity restores old mapping. No calibration measurements are fabricated.
