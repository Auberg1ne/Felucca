# U2.1 — Phase A evidence gate (partial, no runtime changes)

Parent: `8ba6137b197d97c6d88ef7e89f243f07eadbe4a3`.
Branch: `feat/coffee-grains-u21-native-laboratory`.
Required engine remains `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
Approved visual reference: `54a915dde4ff737d99a5f45eb80749fe320e293d`.

## Gate

The assignment requires actual linked PAGES/dispatch, dependency and binary-difference review **before runtime modifications**. The named Codespaces directories and target ELF/BIN artifacts are unavailable in this execution environment. Therefore Phase B has not started. No renderer, palette, font, audio, storage, sample, UI navigation or protocol source was changed. U1's published source and all other worktrees are preserved. No new host musical regression run is warranted for a collector-only change.

User-reported measurements, not independently verified here:

| Profile | App / margin | Static RAM / margin | POOL / margin |
|---|---:|---:|---:|
| OTA0 | 517992 / 63572 | 53336 / 20392 | 333096 / 35544 |
| OTA1 | 541664 / 39900 | 55848 / 17880 | 337552 / 31088 |

Both reported exit0, FM-1_900, twelve gates, seven anchors, seven inherited warnings, matching headers and MMIO validation. Physical stack/IRQ/hardware qualification remains pending. These reports do not by themselves resolve unexplained historical binary hashes.

## Source findings (not binary proof)

`firmware/src/ui_menu.c:122` renders `__DATE__`. This establishes a possible compiled metadata difference, not its actual location or exclusive responsibility for any target byte difference. The collector reports differing bytes without masking any and records candidate date strings. Review section placement, symbols and executable disassembly before declaring a metadata-only difference.

`firmware/src/ui_graph.c:701` excludes `graph_wheel` and the FM6 helpers under `#if !FELUCCA_GRAIN_ONLY`, while `graph_draw` default dispatch at lines2393–2398 still names graph_wheel/graph_fm6 under constant-false C expressions. The preprocessor removes declarations but the compiler still parses these calls, explaining the reported implicit-declaration warning mechanism. Actual absence from retained code must be verified in the target ELF; successful linking alone is not that proof. No warning suppression or production fix was made.

## Evidence extraction

`tools/u2/collect_binary_review.py` is a read-only collector. It requires the actual installed toolchain root and both existing evidence roots, uses its existing common/bin/objdump, and outputs a fresh private tar.gz with checksums. It copies target ELF/BIN/FWSC/loader, LLVM IR when available, and text evidence; never includes compiler/SDK archives, WAVs or generated sample headers. Firmware images can embed recordings/artwork, so the resulting archive is **private qualification evidence, not authorized for public redistribution**.

The collector does not install, rebuild, mutate inputs, normalize disassembly, ignore bytes, or claim linked/hardware qualification. It captures all historical-to-U1 application comparisons to avoid choosing OTA profiles based on guessed paths. The actual build manifest must establish which is OTA0 versus OTA1. The currently checked-out source is explicitly not treated as proof of the older build's inputs.

Run after transferring this single script privately to Codespaces:

```bash
python3 collect_binary_review.py \
  --u1 /workspaces/u1-results.bRVYkH \
  --historical /workspaces/p53-target-results/SEQUENCE-1 \
  --checkout /workspaces/coffee-grains-p51-target \
  --toolchain "$JIELI_TOOLCHAIN" \
  --out /workspaces/u21-binary-review-FRESH
```

Attach the resulting private archive for Phase A review. Do not publish it to GitHub. Missing artifacts or objdump failures remain visible in review.json. No complete source-identity or package verification claim is made by collection.

## Repeat-build comparison recipe

Use the already published U1 tools in an isolated U1 checkout, actual installed `JIELI_TOOLCHAIN`/`AC79_SDK`, independently approved `U1_CC_SHA`, `U1_LD_SHA`, `U1_SDK_COMMIT` and fresh external output directories. No toolchain reinstall or large additional worktree is required. The collector clears inherited FELUCCA variables and applies the exact U1 twelve-feature profile; no flag substitutions are needed.

```bash
set -euo pipefail
for ota in 0 1; do
  for repeat in 1 2; do
    python3 tools/u1/qualify.py target --ota "$ota" \
      --out "/workspaces/u1-repeat-ota${ota}-${repeat}-FRESH" \
      --compiler-sha256 "$U1_CC_SHA" \
      --linker-sha256 "$U1_LD_SHA" --sdk-commit "$U1_SDK_COMMIT"
  done
done
# Compare the two build-evidence/felucca.bin files per profile with cmp -l.
# Retain complete byte differences, ELF sections/symbols/disassembly and source manifests.
# Do not ignore any differences without proven source and linked-section attribution.
```

## Qualification / decisions

Collector unit checks cover identical bytes, a one-byte difference, truncation and no masking. A synthetic end-to-end run covers extraction, checksum verification, objdump exit recording, archive creation and input preservation. These are helper checks, not target results.

- GO: Phase A private evidence collection and review.
- NO-GO: Phase B runtime edits until required actual target binary review passes.
- NO-GO: completed U2.1, hardware readiness or a resource delta claim.

No U2.2 implementation recommendation changes: after clearing Phase A, implement only the mapped shared header/palette slice using AF_S/AF_M, existing buffers and foreground status, then qualify actual 240x240 captures and both target profiles against +2048 app / +0 static RAM / +0 POOL limits. Eight user slots remain unchanged; the ninth-slot request has been withdrawn.
