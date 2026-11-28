#!/usr/bin/env bash
# Orkestrasi build penuh. Output hanya di work/ dan out/; tidak ada flash.
set -euo pipefail
source "$(dirname "$0")/env.sh"

mkdir -p "$WORK_DIR" "$ARTIFACT_DIR"

"$ROOT_DIR/scripts/fetch-kernel.sh"
"$ROOT_DIR/scripts/build-kernel.sh"
if [ "$(id -u)" -eq 0 ]; then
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

python3 - "$ROOT_DIR" "$ARTIFACT_DIR" <<'PY'
import hashlib, json, os, sys
root, out = sys.argv[1], sys.argv[2]
files = ["boot.img", "Image.gz", "initramfs.cpio.gz",
         "dtbs/qcom/sm7150-xiaomi-sweet.dtb", "ubuntu.img"]
manifest = {
    "device": "sweet",
    "target": "ubuntu-touch-24.04-mainline",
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
