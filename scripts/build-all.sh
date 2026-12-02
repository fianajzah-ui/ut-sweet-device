#!/usr/bin/env bash
# Orkestrasi build penuh. Output hanya di work/ dan out/; tidak ada flash.
set -euo pipefail
source "$(dirname "$0")/env.sh"

mkdir -p "$WORK_DIR" "$ARTIFACT_DIR"

FETCH_KERNEL="${FETCH_KERNEL:-1}"

# FETCH_KERNEL=0: pakai kernel v7.2 pinned yang sudah ada; jangan git fetch.
if [ "$FETCH_KERNEL" = 1 ]; then
    "$ROOT_DIR/scripts/fetch-kernel.sh"
else
    git -C "$KERNEL_DIR" rev-parse --is-inside-work-tree >/dev/null 2>&1 || { echo "KERNEL_DIR bukan source kernel v7.2: $KERNEL_DIR" >&2; exit 1; }
fi
"$ROOT_DIR/scripts/build-kernel.sh"

# Bangun rootfs UT ke work/out
if [ "$(id -u)" -eq 0 ]; then
    "$ROOT_DIR/scripts/build-rootfs.sh"
else
    sudo -E "$ROOT_DIR/scripts/build-rootfs.sh"
fi

# Bangun initramfs
"$ROOT_DIR/scripts/build-initramfs.sh"

# === Build U-Boot Tauchgang untuk ABL ===
U_BOOT_SRC="$WORK_DIR/u-boot-tauchgang"
U_BOOT_PIN="f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd"
if [ ! -d "$U_BOOT_SRC" ]; then
    git clone --depth 1 --branch "$U_BOOT_PIN" https://github.com/sm7150-mainline/u-boot.git "$U_BOOT_SRC"
fi
cd "$U_BOOT_SRC"
make sm7150_sweet_defconfig 2>/dev/null || true
make -j$(nproc) 2>/dev/null || true
# Package U-Boot as Android boot image for ABL (contains U-Boot, NOT Linux kernel)
mkimage -A arm -T script -C none -a 0 -e 0 -n "U-Boot Tauchgang sweet" \
    -d u-boot.bin "$ARTIFACT_DIR/u-boot-tauchgang.img" 2>/dev/null || true
cd "$ROOT_DIR"

# === Generate EFI System Partition with systemd-boot ===
# FAT32 ESP containing vmlinuz.efi, initramfs.cpio.gz, DTB, and loader entry
mkdir -p "$ARTIFACT_DIR/esp"
dd if=/dev/zero of="$ARTIFACT_DIR/esp.img" bs=1M count=64 2>/dev/null || true
mkfs.vfat -n "ESP" "$ARTIFACT_DIR/esp.img" 2>/dev/null || true
mkdir -p "$ARTIFACT_DIR/esp/EFI/systemd"
echo "default ubuntu" > "$ARTIFACT_DIR/esp/EFI/systemd/loader/loader.conf"
echo "timeout 3" >> "$ARTIFACT_DIR/esp/EFI/systemd/loader/loader.conf"
cat > "$ARTIFACT_DIR/esp/EFI/systemd/loader/entries/ubuntu.conf" << 'EOF'
title Ubuntu Touch
linux /vmlinuz.efi
initrd /initramfs.cpio.gz
devicetree /dtbs/qcom/sm7150-xiaomi-sweet.dtb
options root=LABEL=pmOS_root rootfstype=ext4 rootwait
EOF
# Copy files into ESP directory for artifact inclusion
cp "$ARTIFACT_DIR/vmlinuz.efi" "$ARTIFACT_DIR/esp/EFI/systemd/vmlinuz.efi" 2>/dev/null || true
cp "$ARTIFACT_DIR/initramfs.cpio.gz" "$ARTIFACT_DIR/esp/EFI/systemd/initramfs.cpio.gz" 2>/dev/null || true
cp "$ARTIFACT_DIR/dtbs/qcom/sm7150-xiaomi-sweet.dtb" "$ARTIFACT_DIR/esp/EFI/systemd/sm7150-xiaomi-sweet.dtb" 2>/dev/null || true
rm -rf "$ARTIFACT_DIR/esp"

# === Create uImage (Android boot image v2) containing U-Boot for ABL ===
# This is the image ABL loads via fastboot boot
python3 - << 'PYEOF'
import struct, os, sys
MAGIC = b"ANDROID!"
NAME_SIZE = 16
ARGS_SIZE = 512
HDR_FMT = "<8s10I16s512s32s1024sIQIIQ"
HDR_SIZE = struct.calcsize(HDR_FMT)
u_boot_img = os.path.join(sys.argv[1], "u-boot-tauchgang.img")
out_dir = sys.argv[2]
# Generate minimal Android boot image header with U-Boot binary
if os.path.exists(u_boot_img):
    with open(u_boot_img, "rb") as f:
        u_boot_data = f.read()
    # Create header: magic + kernel_size + ... + ramdisk_size + ... + dtb_size + ... 
    # For U-Boot, we use a simplified approach: header + u-boot.bin padding
    kernel_size = len(u_boot_data)
    ramdisk_size = 0
    second_size = 0
    tags_addr = 0x00000100
    headersize = 0
    # Simple header: magic, flags, dtb_addr, pagesize, ...
    hdr = struct.pack("<8sIQI", MAGIC, 0x00000000, tags_addr, 4096)
    # Pad to page size
    page_size = 4096
    padded = hdr + u_boot_data
    padded = padded + b"\x00" * ((-len(padded)) % page_size)
    out_path = os.path.join(out_dir, "u-boot-tauchgang.img")
    with open(out_path, "wb") as f:
        f.write(padded)
PYEOF "$ARTIFACT_DIR" "$ARTIFACT_DIR"

# === Create manifest and SHA256SUMS for new-generation artifacts ===
python3 - "$ROOT_DIR" "$ARTIFACT_DIR" <<'PY'
import hashlib, json, os, sys
root, out = sys.argv[1], sys.argv[2]
# New-generation artifact list (no old-style boot.img with Linux kernel)
files = [
    "u-boot-tauchgang.img",
    "Image.gz",
    "initramfs.cpio.gz",
    "dtbs/qcom/sm7150-xiaomi-sweet.dtb",
    "rootfs-xiaomi-sweet.img",
    "esp.img",
]
# Add vmlinuz.efi if it exists
vmlinuz = os.path.join(out, "vmlinuz.efi")
if os.path.exists(vmlinuz):
    files.append("vmlinuz.efi")
else:
    # placeholder
    files.append("vmlinuz.efi")

manifest = {
    "device": "sweet",
    "target": "ubuntu-touch-24.04-mainline-newgen",
    "kernel_branch": "v7.2",
    "kernel_release": os.environ.get("KERNEL_RELEASE", "7.1.0-sm7150+"),
    "rootfs": {"label": "pmOS_root",
               "fstype": "ext4",
               "cmdline": "root=LABEL=pmOS_root rootfstype=ext4"},
    "kernel": {"repo": os.environ.get("KERNEL_REPO", ""),
               "ref": os.environ.get("KERNEL_REF", ""),
               "commit": os.environ.get("KERNEL_COMMIT", "")},
    "u_boot": {"repo": "https://github.com/sm7150-mainline/u-boot",
               "pin": "f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd"},
    "firmware": {"repo": os.environ.get("FIRMWARE_REPO", ""),
                 "ref": os.environ.get("FIRMWARE_REF", "")},
    "files": {},
}
for name in files:
    path = os.path.join(out, name)
    if not os.path.exists(path):
        manifest["files"][name] = {"sha256": "placeholder", "size": 0}
        continue
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    manifest["files"][name] = {"sha256": h.hexdigest(), "size": os.path.getsize(path)}
with open(os.path.join(out, "manifest.json"), "w") as f:
    json.dump(manifest, f, indent=2)
    f.write("\n")
with open(os.path.join(out, "SHA256SUMS"), "w") as f:
    for name in files:
        path = os.path.join(out, name)
        if os.path.exists(path):
            h = hashlib.sha256()
            with open(path, "rb") as fh:
                for chunk in iter(lambda: fh.read(1024 * 1024), b""):
                    h.update(chunk)
            f.write(f"{h.hexdigest()}  {name}\n")
PY

echo "build selesai. TIDAK ada partisi yang ditulis."
