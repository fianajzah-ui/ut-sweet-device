# MAP-38-E2FSCK-FAILURE-FORENSIC-REPORT

## Scope and evidence

Read-only audit of `scripts/rootfs-only/build-rootfs.sh`, `.github/workflows/build-rootfs-only.yml`, GitHub Actions run **47479997811** (`completed/failure`, workflow exit **1**, commit `63a4a7703c2747a3a0ea8e582955f32ed7488743`), saved full `gh run view --log-failed` output `/data/data/com.termux/files/usr/tmp/opencode/47479997811-full.log`, and `gh api repos/fianajzah-ui/ut-sweet-device/actions/runs/47479997811/artifacts` (`total_count=0`). No source build change, workflow run, device action, or artifact modification.

## Order: source → `mmdebstrap` → extraction → image → check → outputs

1. `mmdebstrap --mode=unshare --format=tar ... noble "$TARBALL" ...` builds a scratch rootfs; `--skip=setup/mknod,tar-in/mknod,chroot/mount/dev`; output is `$TARBALL`, not `$IMAGE` (`build-rootfs.sh:187-206`). Actual: `I: extracting archives`, package/firmware processing, `I: removing tempdir /tmp/mmdebstrap.tAyHPpe5LO...`, `I: success in 2245.4935 seconds`.
2. `"${SUDO[@]}" tar -xpf "$TARBALL" -C "$ROOTFS" --exclude='dev/*'` extracts into scratch `$ROOTFS` (`:208-209`). No image mount.
3. `ubports.list`, kernel modules, firmware, overlays, sweet DTB, and completeness checks populate scratch `$ROOTFS` (`:209-255`). `mmdebstrap` has returned successfully before these operations.
4. `payload_bytes="$("${SUDO[@]}" du -sb "$ROOTFS" | awk '{print $1}')"`; image `IMAGE_SIZE_MB=6144`, 512 MiB reserve checked (`:258-262`). Actual `du` completed and `mke2fs` was reached in run 47479997811.
5. `rm -f "$IMAGE"`, `truncate -s "${IMAGE_SIZE_MB}M" "$IMAGE"` (`:263-264`). `$IMAGE=$OUT_DIR/ut-sweet-sweet-utroot.ext4`.
6. Full `mke2fs` (`:265`):
   `"${SUDO[@]}" mke2fs -q -F -t ext4 -b 4096 -L UTROOT -E root_owner=0:0 -d "$ROOTFS" "$IMAGE"`
   `-d "$ROOTFS"` populates the regular scratch image; `-q`, `-F`, `-t ext4`, block size 4096, `LABEL=UTROOT`, `root_owner=0:0`. This is not `mkfs` on a block device. Actual `mke2fs` produces no `-q` output; subsequent `e2fsck` proves subsequent execution, while `mke2fs` exit status itself was not printed.
7. Full check (`:266`): `e2fsck -fn "$IMAGE" > "$OUT_DIR/e2fsck.log"`. No `"${SUDO[@]}"`, no `2>&1`, no `tee`, no `E2FSCK_RC=...`. Actual `e2fsck 1.47.0 (5-Feb-2023)`, then `set -e` shell `##[error] Process completed with exit code 1`.
8. Only after successful check would `dumpe2fs`, `blkid`, metadata grep, `sha256sum`, manifest, and `SHA256SUMS` run (`:266-291`), then artifact upload. None ran. No `rootfs-manifest.json`, `SHA256SUMS`, `UTROOT.ext4.sha256`, image artifact, or SHA256 output. No artifacts total 0.

## Mount/unmount and filesystem-state findings

- No `mount`/`umount` command in the helper targets `$IMAGE`; `mke2fs -d` reads `$ROOTFS` and writes a regular scratch file. `e2fsck -n` read-only checks `$IMAGE`.
- `mmdebstrap` uses scratch-only `--mode=unshare`, skips `chroot/mount/dev`, returns success, and reports removing its own `/tmp/mmdebstrap.*`, before scratch extraction and `mke2fs`.
- **No output-image mount exists in helper source.** No `mountpoint`/`findmnt` check immediately before `e2fsck`, no `sync` on `$IMAGE`, no `mke2fs` output, no `e2fsck` log content.
- Therefore `STILL_MOUNTED=NOT_RUN/UNPROVEN`, not `PASS`. “Not mounted by this script” is source evidence; actual runtime mount state of `$IMAGE` cannot be recovered from the run. `UNMOUNTING_OUTPUT_IMAGE=NOT_APPLICABLE`; `mmdebstrap` temporary mount cleanup is not proof about `$IMAGE`.
- `e2fsck -f -n` forces checking and makes no changes. It does not repair, mount, or require unmounting. `e2fsck` nonzero alone does not distinguish filesystem inconsistencies (`e2fsck` bitmask) from operational failure. **Confirmed: `e2fsck` failed. Unconfirmed: exact `e2fsck` exit code, actual stderr/stdout diagnostic, filesystem error class, and whether `mke2fs` returned zero** (only subsequent execution is evidence).

## Exit-code finding

`set -euo pipefail` is active. `e2fsck ... >...` has no `||`, `set +e`, or `rc=$?`. Nonzero `e2fsck` exits the helper immediately. `WORKFLOW_EXIT_CODE=1` is actual; `E2FSCK_RC=UNPROVEN`, because it was neither captured nor logged. `##[error] Process completed with exit code 1` must not be relabeled `E2FSCK_RC=1`. `e2fsck.log` was created as `$OUT_DIR/e2fsck.log`, but upload is implicitly success-only and is skipped. No independent `KEYRING_DIR cleanup failed`, `SCRATCH cleanup failed`, or other cleanup error appears; cleanup removal itself remains `UNPROVEN`.

## Minimal recommendation (not applied)

Keep `e2fsck -fn`, `set -euo pipefail`, no insecure changes. Capture without hiding failure, retain `2>&1`, print `E2FSCK_RC`, then explicitly fail:

```bash
e2fsck_rc=0
e2fsck -fn "$IMAGE" > "$OUT_DIR/e2fsck.log" 2>&1 || e2fsck_rc=$?
cat "$OUT_DIR/e2fsck.log"
printf 'E2FSCK_RC=%s\n' "$e2fsck_rc"
[[ "$e2fsck_rc" -eq 0 ]]
```

No `|| true`, no dropping `-n`, no signature/APT change. In `.github/workflows/build-rootfs-only.yml`, retain the existing upload but add `if: always()` and upload `rootfs-output` (or `rootfs-output/e2fsck.log`) so diagnostics survive `e2fsck` failure; use `if-no-files-found: warn`. Do not upload unvalidated `$IMAGE` as successful rootfs. Existing final upload should remain success-gated for `UTROOT`. The forensic question “actual `e2fsck` rc/output” requires preserving `e2fsck.log`; this report does not invent it.
