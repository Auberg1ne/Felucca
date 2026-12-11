# U3.1 target handoff after visual approval

Run in the existing Codespaces terminal. Reuses the qualified toolchain/SDK and `/workspaces/coffee-grains-p51-target`; does not install dependencies, create worktrees, flash or publish. Existing evidence directories remain untouched. Each collector preserves the previous build by moving it once, extracts compact reports, then moves its single new build tree into its output. No duplicate copy of the binary tree is made. Inspect free space first; stop if it cannot hold the two additional normal build trees and reports. Do not delete historical evidence automatically.

Use the existing independently approved `U1_CC_SHA`, `U1_LD_SHA`, `U1_SDK_COMMIT` pins and installed `JIELI_TOOLCHAIN`/`AC79_SDK` paths. If unset, paste the previously approved values when prompted; do not derive expected pins from the binaries being checked.

```bash
set -euo pipefail
cd /workspaces/coffee-grains-p51-target
# Preserve any changes: fail rather than reset or clean.
test -z "$(git status --porcelain --untracked-files=normal)"
test -z "$(git -C firmware/engines status --porcelain)"
df -h /workspaces
u31_branch=feat/coffee-grains-u31-fx-laboratory
git fetch origin "$u31_branch"
u31_sha=$(git rev-parse FETCH_HEAD)
printf 'Fetched U3.1 %s; compare with the published review SHA before proceeding.\n' "$u31_sha"
git switch --detach "$u31_sha"
git merge-base --is-ancestor fa7de2d5d4470fc9e88226fa1e25037617237687 HEAD
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
for u31_var in JIELI_TOOLCHAIN AC79_SDK U1_CC_SHA U1_LD_SHA U1_SDK_COMMIT; do
  if [ -z "${!u31_var:-}" ]; then read -r -p "Existing approved $u31_var: " "$u31_var"; fi
  test -n "${!u31_var}"; export "$u31_var"
done
u31_session=$(mktemp -d /workspaces/u31-target-results.XXXXXX)
printf 'Preserved evidence and new results: %s\n' "$u31_session"
for u31_ota in 0 1; do
  if python3 tools/u31/target.py target --ota "$u31_ota" --native-lab 1 \
      --compiler-sha256 "$U1_CC_SHA" --linker-sha256 "$U1_LD_SHA" \
      --sdk-commit "$U1_SDK_COMMIT" --out "$u31_session/OTA$u31_ota" \
      > "$u31_session/OTA$u31_ota-console.log" 2>&1; then u31_rc=0; else u31_rc=$?; fi
  printf '%s\n' "$u31_rc" > "$u31_session/OTA$u31_ota-exit.txt"
  printf 'OTA%s exit=%s\n' "$u31_ota" "$u31_rc"
  cat "$u31_session/OTA$u31_ota/result.json"
done
printf '\nResults: %s\n' "$u31_session"
du -sh "$u31_session"
git status --short
```

The collector's complete profile enables ALPHA, HOLD, RELEASE, COUNTERPOINT, CONDUCTOR, MOTION, CHAOS, SPACE, CONDUCTING, MEMORY, MORPH, SEQUENCE, TARGET_T2, TARGET_T3, NATIVE_LAB, CPU2, SIZE, FLASH, FACTORY_22K, BOOT_ART and HOME_ART. SLICE/ICONS/CDC/UAC remain0. OTA is the only profile difference. Dependencies implied by existing headers stay authoritative; no invented caller flags.

Return the two `result.json`, `manifest.json`, `warnings.txt`, section reports and generated-header summaries first; do not recollect prior private archives. Budget pass is not binary or physical qualification. Linked status stays `LINKED_REQUIRES_BINARY_REVIEW`, `target_qualified=false`. Default-off target comparison and independent repeat builds remain outstanding; do not silently count the two different OTA profiles as reproducibility repeats. Physical stack/IRQ/LCD checks and U4 physical editor uploads remain pending.
