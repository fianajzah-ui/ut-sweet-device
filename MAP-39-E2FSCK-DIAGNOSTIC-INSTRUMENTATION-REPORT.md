# MAP-39-E2FSCK-DIAGNOSTIC-INSTRUMENTATION-REPORT

## Changes

### `scripts/rootfs-only/build-rootfs.sh`

Around `mke2fs`/`e2fsck`, preserving `set -euo pipefail`, `e2fsck -fn`, no signature/APT change:

```diff
-"${SUDO[@]}" mke2fs ... "$IMAGE"
-e2fsck -fn "$IMAGE" > "$OUT_DIR/e2fsck.log"
+mke2fs_rc=0
+"${SUDO[@]}" mke2fs ... "$IMAGE" || mke2fs_rc=$?
+printf 'MKE2FS_RC=%s\n' "$mke2fs_rc"
+[[ "$mke2fs_rc" -eq 0 ]]
+e2fsck_rc=0
+e2fsck -fn "$IMAGE" > "$OUT_DIR/e2fsck.log" 2>&1 || e2fsck_rc=$?
+cat "$OUT_DIR/e2fsck.log"
+printf 'E2FSCK_RC=%s\n' "$e2fsck_rc"
+[[ "$e2fsck_rc" -eq 0 ]]
```

- `MKE2FS_RC=<actual>` printed; explicit nonzero `mke2fs` still stops before `e2fsck`.
- `e2fsck` **stdout + stderr** captured in `$OUT_DIR/e2fsck.log` (`>... 2>&1`); full log printed to GitHub Actions (`cat`); `E2FSCK_RC=<actual>` printed.
- `e2fsck -fn` unchanged; no `|| true`, no weakening; `[[ "$e2fsck_rc" -eq 0 ]]` fails workflow on any nonzero result. `set -e` remains.
- No `mke2fs` output-file change; no signature, APT, rootfs, pins, kernel, or UTROOT-format change.

### `.github/workflows/build-rootfs-only.yml`

Existing `Upload rootfs-only artifact` remains **success-only** (no `if: always()`), uploads `rootfs-output`, and `if-no-files-found: error`. Separate:

```yaml
- name: Upload e2fsck diagnostic
  if: always()
  uses: actions/upload-artifact@v4
  with:
    name: ut-rootfs-e2fsck-diagnostic-${{ github.run_id }}
    path: rootfs-output/e2fsck.log
    if-no-files-found: warn
    retention-days: 30
```

Diagnostic artifact `ut-rootfs-e2fsck-diagnostic-<run_id>` uploads on success **and failure**, is separate from `ut-sweet-rootfs-only-<run_id>`, does not upload `UTROOT`, and warns rather than requires log presence. It runs after success-only UTROOT step, which is skipped on failure. No commit/push/workflow dispatch.

## Validation

- `bash -n scripts/rootfs-only/build-rootfs.sh`: **PASS**
- `git diff --check`: **PASS**
- `python3 -c 'import yaml; yaml.safe_load(...)'`: **YAML_PARSE=PASS** for `.github/workflows/build-rootfs-only.yml`
- `e2fsck -fn` retained; `MKE2FS_RC`/`E2FSCK_RC` now available; `e2fsck.log` stdout/stderr retained and printed.
- Artifact handling verified from workflow diff: `UTROOT` success-only vs independent `if: always()` diagnostic. Runtime artifact upload **NOT_RUN** in this task.
