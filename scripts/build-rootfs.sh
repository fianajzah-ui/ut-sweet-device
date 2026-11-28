#!/usr/bin/env bash
# Bangun rootfs UT 24.04 mainline dari Ubuntu Base 24.04.3.
# TIDAK menyentuh partisi perangkat: semua kerja di $WORK_DIR/$OUT_DIR.
set -euo pipefail
source "$(dirname "$0")/env.sh"

if [ "$(id -u)" -eq 0 ]; then
    SUDO=()
else
    SUDO=(sudo)
fi

IMAGE_SIZE_MB="${IMAGE_SIZE_MB:-6144}"
ROOTFS_PACKAGES=(
    ubuntu-touch-mainline
    ubuntu-touch-core-mainline
    ubuntu-minimal
    libqt5gui5-gles
    libqt5quick5-gles
    lomiri-system-settings
    hfd-service
    libqt5feedback5-hfd
    gpsd
    nfcd
    sensorfw-qt5
    deviceinfo-extras
    mesa-utils
    libgl1-mesa-dri
    busybox-static
    e2fsprogs
    linux-firmware
    alsa-ucm-conf
    upower
    wireless-tools
    wpasupplicant
)

mkdir -p "$WORK_DIR" "$ARTIFACT_DIR"

echo "== Unduh Ubuntu Base $UBUNTU_BASE_VERSION =="
BASE_ARCHIVE="$WORK_DIR/ubuntu-base-$UBUNTU_BASE_VERSION-arm64.tar.gz"
[ -f "$BASE_ARCHIVE" ] || curl -fsSL -o "$BASE_ARCHIVE" "$UBUNTU_BASE_URL"
curl -fsSL -o "$WORK_DIR/SHA256SUMS" "$UBUNTU_BASE_SHA256_URL"
(cd "$WORK_DIR" && sha256sum --check --ignore-missing SHA256SUMS)

echo "== Siapkan staging rootfs =="
"${SUDO[@]}" rm -rf "$ROOTFS_DIR"
"${SUDO[@]}" mkdir -p "$ROOTFS_DIR"
"${SUDO[@]}" tar --numeric-owner -xzf "$BASE_ARCHIVE" -C "$ROOTFS_DIR"

"${SUDO[@]}" mkdir -p \
    "$ROOTFS_DIR/etc/apt/sources.list.d" \
    "$ROOTFS_DIR/etc/apt/preferences.d" \
    "$ROOTFS_DIR/etc/apt/trusted.gpg.d" \
    "$ROOTFS_DIR/etc/deviceinfo/devices" \
    "$ROOTFS_DIR/etc/deviceinfo/sensorfw" \
    "$ROOTFS_DIR/usr/share/repowerd/device-configs" \
    "$ROOTFS_DIR/lib/systemd/system/lomiri-location-service.service.d" \
    "$ROOTFS_DIR/lib/firmware/$FIRMWARE_INSTALL_DIR" \
    "$ROOTFS_DIR/lib/firmware/$GPUQCOM_FW_DIR" \
    "$ROOTFS_DIR/boot/dtbs/qcom"

"${SUDO[@]}" tee "$ROOTFS_DIR/etc/apt/sources.list" >/dev/null <<'EOF'
deb http://ports.ubuntu.com/ubuntu-ports noble main restricted universe multiverse
deb http://ports.ubuntu.com/ubuntu-ports noble-updates main restricted universe multiverse
deb http://ports.ubuntu.com/ubuntu-ports noble-backports main restricted universe multiverse
deb http://security.ubuntu.com/ubuntu-ports noble-security main restricted universe multiverse
deb http://repo.ubports.com/ 24.04-2.x main
EOF

"${SUDO[@]}" tee "$ROOTFS_DIR/etc/apt/preferences.d/ubports.pref" >/dev/null <<'EOF'
Package: *
Pin: origin repo.ubports.com
Pin: release a=24.04-2.x
Pin-Priority: 2001
EOF

curl -fsSL -o "$WORK_DIR/keyring.gpg" "$UBPORTS_KEYRING"
"${SUDO[@]}" cp "$WORK_DIR/keyring.gpg" "$ROOTFS_DIR/etc/apt/trusted.gpg.d/ubports.gpg"

# qemu-user-static hanya diperlukan bila host build bukan aarch64.
if [ "$(uname -m)" != "aarch64" ]; then
    command -v qemu-aarch64-static >/dev/null || {
        echo "qemu-aarch64-static diperlukan di host x86_64" >&2
        exit 1
    }
    "${SUDO[@]}" cp "$(command -v qemu-aarch64-static)" "$ROOTFS_DIR/usr/bin/qemu-aarch64-static"
fi

echo "== Install paket UT mainline =="
"${SUDO[@]}" chroot "$ROOTFS_DIR" /bin/bash -c '
set -eux
export DEBIAN_FRONTEND=noninteractive
export DEBCONF_NONINTERACTIVE_SEEN=true
apt-get update
apt-get -y --no-install-recommends install "$@"
' bash "${ROOTFS_PACKAGES[@]}"

echo "== Firmware sweet =="
"$ROOT_DIR/scripts/fetch-firmware.sh"

# Jalur ini harus sama persis dengan firmware-name di DTS sweet v6.13.4:
#   qcom/sm7150/sweet/{adsp,cdsp,ipa_fws,modem,venus,wlanmdsp}...
FWDIR="$ROOTFS_DIR/lib/firmware/$FIRMWARE_INSTALL_DIR"
find "$FIRMWARE_DIR" -maxdepth 1 -type f \( -name '*.mbn' -o -name '*.jsn' \) \
    -exec cp -a {} "$FWDIR/" \;
[ -d "$FIRMWARE_DIR/modem_pr" ] && cp -a "$FIRMWARE_DIR/modem_pr" "$FWDIR/"

# ZAP shader GPU: DTS memakai qcom/sm7150/sweet/a615_zap.mbn. Referensi
# postmarketOS juga memasang salinan legacy di qcom/a615_zap.mbn.
"${SUDO[@]}" cp -a "$GPUFW_DIR/a615_zap.mbn" "$FWDIR/a615_zap.mbn"
"${SUDO[@]}" cp -a "$GPUFW_DIR/a615_zap.mbn" \
    "$ROOTFS_DIR/lib/firmware/$GPUQCOM_FW_DIR/a615_zap.mbn"

# WiFi ath10k WCN3990 dan microcode a630 berasal dari paket linux-firmware
# Ubuntu noble (sudah diinstal di atas). Pastikan berkas intinya ada.
for f in \
    "$ROOTFS_DIR/lib/firmware/$ATH10K_FW_DIR/firmware-5.bin.zst" \
    "$ROOTFS_DIR/lib/firmware/$ATH10K_FW_DIR/board-2.bin.zst" \
    "$ROOTFS_DIR/lib/firmware/$GPUQCOM_FW_DIR/a630_gmu.bin.zst" \
    "$ROOTFS_DIR/lib/firmware/$GPUQCOM_FW_DIR/a630_sqe.fw.zst"; do
    [ -f "$f" ] || { echo "firmware dari linux-firmware hilang: $f" >&2; exit 1; }
done

"${SUDO[@]}" find "$ROOTFS_DIR/lib/firmware" -type f -exec chmod 0644 {} \;
"${SUDO[@]}" chown -R root:root "$ROOTFS_DIR/lib/firmware"

echo "== Modul kernel =="
KVER=$(make -s -C "$KERNEL_DIR" ARCH=arm64 \
    CROSS_COMPILE="${CROSS_COMPILE:-aarch64-linux-gnu-}" kernelrelease)
"${SUDO[@]}" make -C "$KERNEL_DIR" ARCH=arm64 \
    CROSS_COMPILE="${CROSS_COMPILE:-aarch64-linux-gnu-}" \
    INSTALL_MOD_PATH="$ROOTFS_DIR" modules_install
"${SUDO[@]}" cp "$ARTIFACT_DIR/dtbs/qcom/sm7150-xiaomi-sweet.dtb" \
    "$ROOTFS_DIR/boot/dtbs/qcom/sm7150-xiaomi-sweet.dtb"
"${SUDO[@]}" chroot "$ROOTFS_DIR" /bin/bash -c "depmod -a '$KVER'"

echo "== Overlay berkas konfigurasi =="
"${SUDO[@]}" cp -a "$ROOT_DIR/rootfs-overlay/." "$ROOTFS_DIR/"
"${SUDO[@]}" cp "$ROOT_DIR/configs/deviceinfo/sweet.yaml" \
    "$ROOTFS_DIR/etc/deviceinfo/devices/sweet.yaml"

echo "== User phablet & grup UT =="
"${SUDO[@]}" chroot "$ROOTFS_DIR" /bin/bash -c '
set -eux
USER=phablet
id -u "$USER" >/dev/null 2>&1 || adduser --gecos Ubuntu --disabled-password --uid 32011 "$USER"
passwd -d "$USER"
id -u system >/dev/null 2>&1 || adduser --gecos system --no-create-home --disabled-login --disabled-password --uid 1000 system
id -u radio >/dev/null 2>&1 || adduser --gecos radio --no-create-home --disabled-login --disabled-password --uid 1001 radio

sed -E -i \
    -e "s/^group:.*(files|compat)/\0 extrausers/" \
    -e "s/^passwd:.*(files|compat)/\0 extrausers/" \
    -e "s/^shadow:.*(files|compat)/\0 extrausers/" \
    /etc/nsswitch.conf

mkdir -p /var/lib/extrausers
for db in group passwd shadow gshadow; do
    grep "^$USER:" "/etc/$db" >> "/var/lib/extrausers/$db" || true
    sed -i "/^$USER:/d" "/etc/$db"
done
chmod 0644 /var/lib/extrausers/group /var/lib/extrausers/passwd
chmod 0640 /var/lib/extrausers/shadow /var/lib/extrausers/gshadow
chown root:shadow /var/lib/extrausers/shadow /var/lib/extrausers/gshadow

ensure_group() {
    name=$1; gid=$2
    if getent group "$name" >/dev/null; then
        groupmod -g "$gid" "$name"
    else
        groupadd -g "$gid" "$name"
    fi
}
ensure_group audio 1005
ensure_group gps 1021
ensure_group bluetooth 1002
ensure_group android_net 3003
ensure_group android_net2 3004
ensure_group android_net3 3002
ensure_group android_graphics 1003
ensure_group android_input 1004
ensure_group sdcard_rw 1015
ensure_group android_media 1013
ensure_group android_nvram 9997
ensure_group android_cache 2001
usermod -a -G tty,sudo,adm,dialout,cdrom,plugdev,audio,dip,video,gps,radio,bluetooth,systemd-journal,android_net,android_net2,android_net3,android_graphics,android_input,sdcard_rw,android_media,android_nvram,android_cache "$USER"

grep -q '^VARIANT=' /etc/os-release || echo "VARIANT=Touch" >> /etc/os-release
grep -q '^VARIANT_ID=' /etc/os-release || echo "VARIANT_ID=touch" >> /etc/os-release
touch /.writable_image
'

echo "== Bersihkan & buat image =="
"${SUDO[@]}" chroot "$ROOTFS_DIR" /bin/bash -c '
set -eux
apt-get clean
rm -rf /var/cache/apt/* /var/lib/apt/lists/*
rm -f /usr/bin/qemu-aarch64-static
'

IMAGE="$ARTIFACT_DIR/ubuntu.img"
"${SUDO[@]}" rm -f "$IMAGE"
"${SUDO[@]}" truncate -s "${IMAGE_SIZE_MB}M" "$IMAGE"
# Sengaja memakai mke2fs -d, bukan loop mount.
"${SUDO[@]}" mke2fs -q -F -t ext4 -b 4096 -L UTROOT \
    -E root_owner=0:0 -d "$ROOTFS_DIR" "$IMAGE"
"${SUDO[@]}" e2fsck -fy "$IMAGE" >/dev/null || true

echo "rootfs image: $IMAGE"
