# U3.2 Codespaces handoff after visual approval

Reuse `/workspaces/coffee-grains-p51-target` and existing approved JieLi/SDK installations. Do not remove prior evidence, reinstall or create another worktree. The collector preserves the previous build with one move, extracts reports, then moves its single new build tree into that profile's evidence. It does not duplicate binary trees. Existing U2.1/U2.2/U3.1 evidence is not opened for writing. Approximately1.7GB free was user-reported; inspect current free space before proceeding. No automatic cleanup or upload.

The private review ZIP contains this block with the **exact published SHA already filled in**. For this source version, paste the exact reviewed SHA at the first prompt. Compiler/linker hashes and SDK commit must be the previously approved pins, not self-derived checksums from unknown binaries. Existing environment values are reused.

```bash
set -euo pipefail
cd /workspaces/coffee-grains-p51-target
test -z "$(git status --porcelain --untracked-files=normal)"
test -z "$(git -C firmware/engines status --porcelain --untracked-files=normal)"
df -h /workspaces
read -r -p 'Exact published U3.2 review SHA: ' u32_sha
[[ "$u32_sha" =~ ^[0-9a-f]{40}$ ]]
git fetch origin feat/coffee-grains-u32-grainstorm-laboratory
test "$(git rev-parse FETCH_HEAD)" = "$u32_sha"
git merge-base --is-ancestor 2e0613c99fe4f59141b4a02e2486036f289e85c2 "$u32_sha"
test "$(git ls-tree "$u32_sha" firmware/engines | awk '{print $3}')" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
git switch --detach "$u32_sha"
test "$(git -C firmware/engines rev-parse HEAD)" = c46e0086f69bdc26df1cd144dca9e683cc4531dd
for u32_var in JIELI_TOOLCHAIN AC79_SDK U1_CC_SHA U1_LD_SHA U1_SDK_COMMIT; do
  if [ -z "${!u32_var:-}" ]; then read -r -p "Existing approved $u32_var: " "$u32_var"; fi
  test -n "${!u32_var}"; export "$u32_var"
done
u32_session=$(mktemp -d /workspaces/u32-target-results.XXXXXX)
printf 'New evidence directory: %s\n' "$u32_session"
for u32_ota in 0 1; do
  if python3 tools/u32/target.py target --ota "$u32_ota" --native-lab 1 \
      --compiler-sha256 "$U1_CC_SHA" --linker-sha256 "$U1_LD_SHA" \
      --sdk-commit "$U1_SDK_COMMIT" --out "$u32_session/OTA$u32_ota" \
      > "$u32_session/OTA$u32_ota-console.log" 2>&1; then u32_rc=0; else u32_rc=$?; fi
  printf '%s\n' "$u32_rc" > "$u32_session/OTA$u32_ota-exit.txt"
  printf '\nOTA%s exit=%s\n' "$u32_ota" "$u32_rc"
  if [ -f "$u32_session/OTA$u32_ota/result.json" ]; then cat "$u32_session/OTA$u32_ota/result.json"; fi
  if [ -f "$u32_session/OTA$u32_ota/warnings.txt" ]; then cat "$u32_session/OTA$u32_ota/warnings.txt"; fi
done
printf '\nEvidence: %s\n' "$u32_session"
du -sh "$u32_session"
git status --short
```

Profiles use unchanged `build.sh`: ALPHA/HOLD/RELEASE/COUNTERPOINT/CONDUCTOR/MOTION/CHAOS/SPACE/CONDUCTING/MEMORY/MORPH/SEQUENCE=1; TARGET_T2/TARGET_T3/NATIVE_LAB/CPU2/SIZE/FLASH/FACTORY_22K/BOOT_ART/HOME_ART=1; SLICE/ICONS/CDC/UAC=0. OTA is the only difference. Existing headers/build plumbing remain authoritative for required ownership dependencies.

Return the two result/manifest JSONs, warnings, section reports and generated-header summaries first; no complete private recollection needed. U3.2 budgets: OTA0 app528108/RAM53336/POOL333096; OTA1 app551828/RAM55848/POOL337552. OTA1 reserve≥29736B. New comparison key: `delta_from_user_reported_U31`. A successful resource gate remains `LINKED_REQUIRES_BINARY_REVIEW`, `target_qualified=false`. Default-off target equivalence, actual package/dispatch review and independent repeat builds remain outstanding; two OTA profiles are not repeat-build evidence. Physical stack/IRQ/LCD checks and U4 connected editor/sample uploads are separate.
