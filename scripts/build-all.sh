#!/usr/bin/env bash
# Orkestrasi build penuh. Output hanya di work/ dan out/; tidak ada flash.
set -euo pipefail
source "$(dirname "$0")/env.sh"

mkdir -p "$WORK_DIR" "$ARTIFACT_DIR"

FETCH_KERNEL="${FETCH_KERNEL:-1}"
ROOTFS_MODE="${ROOTFS_MODE:-image}"
export ROOTFS_MODE

# FETCH_KERNEL=0: pakai kernel v7.2 pinned yang sudah ada; jangan git fetch.
if [ "$FETCH_KERNEL" = 1 ]; then
    "$ROOT_DIR/scripts/fetch-kernel.sh"
else
    git -C "$KERNEL_DIR" rev-parse --is-inside-work-tree >/dev/null 2>&1 || { echo "KERNEL_DIR bukan source kernel v7.2: $KERNEL_DIR" >&2; exit 1; }
fi
"$ROOT_DIR/scripts/build-kernel.sh"

# ROOTFS_MODE=microsd: rootfs microSD sudah disiapkan; jangan membuat/memformat ubuntu.img.
if [ "$ROOTFS_MODE" = microsd ]; then
    :
elif [ "$(id -u)" -eq 0 ]; then
    "$ROOT_DIR/scripts/build-rootfs.sh"
else
    sudo -E "$ROOT_DIR/scripts/build-rootfs.sh"
fi
"$ROOT_DIR/scripts/build-initramfs.sh"

python3 "$ROOT_DIR/scripts/make_bootimg.py" \
    --kernel "$ARTIFACT_DIR/Image.gz" \
    --ramdisk "$ARTIFACT_DIR/initramfs.cpio.gz" \
    --dtb "$ARTIFACT_DIR/dtbs/qcom/sm7150-xiaomi-sweet.dtb" \
    --output "$ARTIFACT_DIR/boot.img" \
    --cmdline "$BOOT_CMDLINE_FILE" \
    --name "$DEVICE_CODENAME" \
    --page-size "$BOOT_PAGE_SIZE" \
    --base "$BOOT_BASE" \
    --kernel-addr "$BOOT_KERNEL_ADDR" \
    --ramdisk-addr "$BOOT_RAMDISK_ADDR" \
    --second-addr "$BOOT_SECOND_ADDR" \
    --tags-addr "$BOOT_TAGS_ADDR" \
    --dtb-addr "$BOOT_DTB_ADDR" \
    --os-version "$BOOT_OS_VERSION" \
    --max-size "$BOOT_PARTITION_SIZE"

# build-kernel.sh menulis manifest kernel; simpan sebelum dibuat boot manifest.
if [ -f "$ARTIFACT_DIR/manifest.json" ]; then
    cp "$ARTIFACT_DIR/manifest.json" "$ARTIFACT_DIR/kernel-manifest.json"
fi

python3 - "$ROOT_DIR" "$ARTIFACT_DIR" <<'PY'
import hashlib, json, os, sys
root, out = sys.argv[1], sys.argv[2]
rootfs_mode = os.environ.get("ROOTFS_MODE", "image")
files = ["boot.img", "Image.gz", "initramfs.cpio.gz",
         "dtbs/qcom/sm7150-xiaomi-sweet.dtb"]
if rootfs_mode != "microsd":
    files.append("ubuntu.img")
manifest = {
    "device": "sweet",
    "target": "ubuntu-touch-24.04-mainline",
    "kernel_branch": "v7.2",
    "kernel_release": os.environ.get("KERNEL_RELEASE", "7.1.0-sm7150+"),
    "rootfs_mode": rootfs_mode,
    "rootfs": {"mode": rootfs_mode,
               "label": "UTROOT",
               "fstype": "ext4",
               "cmdline": "root=LABEL=UTROOT rootfstype=ext4"},
    "kernel": {"repo": os.environ.get("KERNEL_REPO", ""),
               "ref": os.environ.get("KERNEL_REF", ""),
               "commit": os.environ.get("KERNEL_COMMIT", "")},
    "firmware": {"repo": os.environ.get("FIRMWARE_REPO", ""),
                 "ref": os.environ.get("FIRMWARE_REF", "")},
    "files": {},
}
for name in files:
    path = os.path.join(out, name)
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    manifest["files"][name] = {"sha256": h.hexdigest(),
                               "size": os.path.getsize(path)}
with open(os.path.join(out, "manifest.json"), "w") as f:
    json.dump(manifest, f, indent=2)
    f.write("\n")
with open(os.path.join(out, "SHA256SUMS"), "w") as f:
    for name in files + ["manifest.json"]:
        path = os.path.join(out, name)
        h = hashlib.sha256()
        with open(path, "rb") as fh:
            for chunk in iter(lambda: fh.read(1024 * 1024), b""):
                h.update(chunk)
        f.write(f"{h.hexdigest()}  {name}\n")
PY

"$ROOT_DIR/scripts/verify-artifacts.sh"
echo "build selesai. TIDAK ada partisi yang ditulis."
