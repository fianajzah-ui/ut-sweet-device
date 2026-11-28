#!/usr/bin/env bash
# Bangun boot.img + rootfs.img untuk UT 24.04 (sweet) langsung di Termux.
# Tidak butuh loop mount / sudo / PC.
set -euo pipefail

PREFIX="${PREFIX:-/data/data/com.termux/files/usr}"
HOME_DIR="${HOME:-/data/data/com.termux/files/home}"

# --- EDIT SESUAI KEBUTUHAN ---
WORK="$HOME_DIR/ut-sweet-build"        # folder kerja build
TOOLS="$WORK/tools"                    # clone halium-generic-adaptation-build-tools di sini
OUT="$WORK/images"
STAGE="$WORK/stage"
DEVICE_TARBALL="$TOOLS/out/device_sweet.tar.xz"
BOOT_FROM="$TOOLS/workdir/tmp/partitions/boot.img"

ROOTFS_URL="https://ci.ubports.com/job/ubuntu-touch-rootfs/job/ubports%252F24.04-2.x/lastSuccessfulBuild/artifact/ubuntu-touch-android9plus-rootfs-arm64.tar.gz"
GSI_URL="https://ci.ubports.com/job/UBportsCommunityPortsJenkinsCI/job/ubports%252Fporting%252Fcommunity-ports%252Fjenkins-ci%252Fgeneric_arm64/job/halium-11.0/lastSuccessfulBuild/artifact/halium_halium_arm64.tar.xz"
CHANNEL="24.04-2.x/arm64/android9plus/daily"
IMAGE_SIZE="3700M"
# -----------------------------

mkdir -p "$OUT" "$WORK/downloads"

fetch() {
    local url="$1" file="$2"
    if [ ! -s "$WORK/downloads/$file" ]; then
        echo "Download $file ..."
        wget --show-progress -O "$WORK/downloads/$file" "$url"
    else
        echo "Sudah ada: $file"
    fi
}

fetch "$ROOTFS_URL" "rootfs.tar.gz"
fetch "$GSI_URL" "halium_halium_arm64.tar.xz"

if [ ! -f "$DEVICE_TARBALL" ]; then
    echo "ERROR: $DEVICE_TARBALL belum ada. Jalankan ./build.sh -b workdir dulu."
    exit 1
fi

echo "Menyiapkan staging rootfs ..."
rm -rf "$STAGE"
mkdir -p "$STAGE"
tar xpf "$WORK/downloads/rootfs.tar.gz" --numeric-owner -C "$STAGE"
# PENTING: rootfs UBports punya symlink `system -> /android/system`. Kalau
# archive GSI/device diekstrak apa adanya, entri `system/` mengganti symlink itu
# jadi folder nyata dan android-rootfs.img salah tempat (/system/var/... bukan
# /var/...), sehingga initramfs Halium gagal mount Android → layar mentok logo.
# Strip komponen `system/`-nya.
tar xpf "$WORK/downloads/halium_halium_arm64.tar.xz" --numeric-owner \
    --strip-components=1 -C "$STAGE"
tar xpf "$DEVICE_TARBALL" --numeric-owner \
    --strip-components=1 --exclude='partitions/*' -C "$STAGE"

# Debug default (sama seperti prepare-fake-ota.sh)
mkdir -p "$STAGE/etc/init" "$STAGE/etc/default"
printf 'start on startup\nexec /usr/sbin/sshd -D -o PasswordAuthentication=yes -o PermitEmptyPasswords=yes\n' \
    > "$STAGE/etc/init/ssh.override"
printf 'start on startup\nexec /bin/bash /usr/bin/usb-tethering\n' \
    > "$STAGE/etc/init/usb-tethering.conf"
printf 'ADBD_SECURE=0\n' > "$STAGE/etc/default/adbd"

# Diagnostics: tulis log boot ke /userdata/ut-debug.log (masuk ke ubuntu.img).
# Kalau boot gagal, masuk MIUI dan baca dengan:
#   pkg install e2fsprogs
#   debugfs -R 'cat /userdata/ut-debug.log' /data/ubuntu.img
cat > "$STAGE/etc/init/ut-debug.conf" <<'EOF'
description "Dump boot diagnostics for sweet port debugging"
start on startup
task
script
    {
        echo "=== UT boot debug $(date -u) ==="
        echo "--- cmdline ---"; cat /proc/cmdline 2>&1
        echo "--- uname ---"; uname -a 2>&1
        echo "--- mounts ---"; mount 2>&1
        echo "--- dmesg (tail 400) ---"; dmesg 2>&1 | tail -n 400
        echo "--- lxc-android ---"; status lxc-android 2>&1 || true
        echo "--- done ---"
    } > /userdata/ut-debug.log 2>&1
end script
EOF

# Halium GSI image rename
if [ -e "$STAGE/var/lib/lxc/android/system.img" ]; then
    mv "$STAGE/var/lib/lxc/android/system.img" \
       "$STAGE/var/lib/lxc/android/android-rootfs.img"
fi

# Guard: initramfs Halium mencari android-rootfs.img di /var/lib/lxc/android/,
# bukan /system/var/lib/lxc/android/. Cek sebelum bikin image.
[ -L "$STAGE/system" ] || { echo "ERROR: symlink system -> . hilang"; exit 1; }
[ -s "$STAGE/var/lib/lxc/android/android-rootfs.img" ] || {
    echo "ERROR: android-rootfs.img tidak ada di /var/lib/lxc/android/"; exit 1;
}

# Channel OTA
mkdir -p "$STAGE/etc/system-image/config.d"
cat > "$STAGE/etc/system-image/channel.ini" <<EOF
[service]
base: system-image.ubports.com
http_port: 80
https_port: 443
channel: $CHANNEL
device: sweet
EOF
ln -sf ../client.ini "$STAGE/etc/system-image/config.d/00_default.ini"
ln -sf ../channel.ini "$STAGE/etc/system-image/config.d/01_channel.ini"

echo "Membuat rootfs.img ($IMAGE_SIZE) dengan mke2fs -d ..."
IMG="$OUT/rootfs.img"
rm -f "$IMG"
truncate -s "$IMAGE_SIZE" "$IMG"
# Di GitHub Actions staging berisi direktori dengan mode ketat (mis. "void"),
# jadi mke2fs perlu root untuk membacanya. Di Termux tetap pakai mke2fs biasa.
run_priv() {
    if [ "$(id -u)" -eq 0 ]; then
        "$@"
    elif command -v sudo >/dev/null 2>&1; then
        sudo "$@"
    else
        "$@"
    fi
}

run_priv mke2fs -F -b 4096 -d "$STAGE" "$IMG"
if dumpe2fs -h "$IMG" 2>/dev/null | grep -q orphan_file; then
    run_priv tune2fs -O '^orphan_file' "$IMG" || true
fi

cp "$BOOT_FROM" "$OUT/boot.img"
echo "SELESAI: $OUT/boot.img + $OUT/rootfs.img"
