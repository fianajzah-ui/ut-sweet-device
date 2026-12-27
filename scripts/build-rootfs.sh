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
    libtls-padding0
    gpsd
    nfcd
    sensorfw-qt5
    deviceinfo-extras
    mesa-utils
    libgl1-mesa-dri
    busybox-static
    e2fsprogs
    linux-firmware
    alsa-utils
    alsa-ucm-conf
    systemd-timesyncd
    upower
    wireless-tools
    wpasupplicant
)

mkdir -p "$WORK_DIR" "$ARTIFACT_DIR"

echo "== Unduh Ubuntu Base $UBUNTU_BASE_VERSION =="
# Nama berkas HARUS sama dengan entri di SHA256SUMS Ubuntu
# (...-base-arm64.tar.gz). Nama lama tanpa "-base" membuat --ignore-missing
# tidak memverifikasi apa pun, sehingga checksum efektifnya mati.
BASE_ARCHIVE="$WORK_DIR/ubuntu-base-${UBUNTU_BASE_VERSION}-base-arm64.tar.gz"
[ -f "$BASE_ARCHIVE" ] || curl -fsSL -o "$BASE_ARCHIVE" "$UBUNTU_BASE_URL"
printf '%s  %s\n' "$UBUNTU_BASE_SHA256" "$BASE_ARCHIVE" | sha256sum --check -
curl -fsSL -o "$WORK_DIR/SHA256SUMS" "$UBUNTU_BASE_SHA256_URL"
grep -F "ubuntu-base-${UBUNTU_BASE_VERSION}-base-arm64.tar.gz" \
    "$WORK_DIR/SHA256SUMS" >/dev/null || {
    echo "entri Ubuntu Base tidak ada di SHA256SUMS resmi" >&2
    exit 1
}

echo "== Siapkan staging rootfs =="
"${SUDO[@]}" rm -rf "$ROOTFS_DIR"
"${SUDO[@]}" mkdir -p "$ROOTFS_DIR"
"${SUDO[@]}" tar --numeric-owner -xzf "$BASE_ARCHIVE" -C "$ROOTFS_DIR"

# Ubuntu Base hanya membawa direktori /dev kosong. Tanpa /dev/null, apt-key
# gagal dan apt mengira gpgv tidak terpasang walau biner gpgv ada di base.
for node in null:1:3:666 zero:1:5:666 random:1:8:444 urandom:1:9:666; do
    name=${node%%:*}; rest=${node#*:}; maj=${rest%%:*}; rest=${rest#*:}
    min=${rest%%:*}; mode=${rest#*:}
    "${SUDO[@]}" rm -f "$ROOTFS_DIR/dev/$name"
    "${SUDO[@]}" mknod -m "$mode" "$ROOTFS_DIR/dev/$name" c "$maj" "$min"
done

"${SUDO[@]}" mkdir -p \
    "$ROOTFS_DIR/etc/apt/sources.list.d" \
    "$ROOTFS_DIR/etc/apt/preferences.d" \
    "$ROOTFS_DIR/etc/apt/trusted.gpg.d" \
    "$ROOTFS_DIR/etc/deviceinfo/devices" \
    "$ROOTFS_DIR/etc/deviceinfo/sensorfw" \
    "$ROOTFS_DIR/usr/share/repowerd/device-configs" \
    "$ROOTFS_DIR/usr/lib/systemd/system/lomiri-location-service.service.d" \
    "$ROOTFS_DIR/lib/firmware/$FIRMWARE_INSTALL_DIR" \
    "$ROOTFS_DIR/lib/firmware/$GPUQCOM_FW_DIR" \
    "$ROOTFS_DIR/boot/dtbs/qcom"

# Ubuntu Base sudah membawa ubuntu.sources (deb822) untuk noble. Membiarkannya
# bersama sources.list kita membuat semua target apt terdaftar dua kali.
"${SUDO[@]}" rm -f "$ROOTFS_DIR/etc/apt/sources.list.d/ubuntu.sources"

# /etc/resolv.conf di Ubuntu Base sengaja kosong, sehingga apt-get update di
# dalam chroot gagal resolve DNS tetapi tetap mengembalikan exit code 0.
# Pinjami resolver host hanya selama build paket, lalu kembalikan kosong.
[ -r /etc/resolv.conf ] || { echo "resolv.conf host tidak ada" >&2; exit 1; }
"${SUDO[@]}" cp /etc/resolv.conf "$ROOTFS_DIR/etc/resolv.conf"

"${SUDO[@]}" tee "$ROOTFS_DIR/etc/apt/sources.list" >/dev/null <<'EOF'
deb http://ports.ubuntu.com/ubuntu-ports noble main restricted universe multiverse
deb http://ports.ubuntu.com/ubuntu-ports noble-updates main restricted universe multiverse
deb http://ports.ubuntu.com/ubuntu-ports noble-backports main restricted universe multiverse
deb http://ports.ubuntu.com/ubuntu-ports noble-security main restricted universe multiverse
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
command -v gpgv >/dev/null || { echo "gpgv tidak ditemukan di rootfs" >&2; exit 1; }
apt-get update
# apt-get update bisa "sukses" walau semua indeks gagal diunduh. Pastikan
# paket UT benar-benar terlihat sebelum melanjutkan.
apt-cache show ubuntu-touch-mainline >/dev/null || {
    echo "indeks apt kosong: ubuntu-touch-mainline tidak ditemukan" >&2
    exit 1
}
apt-get -y --no-install-recommends install "$@"
' bash "${ROOTFS_PACKAGES[@]}"

echo "== Firmware sweet =="
"$ROOT_DIR/scripts/fetch-firmware.sh"

# Jalur ini harus sama persis dengan firmware-name di DTS sweet v7.2:
#   qcom/sm7150/xiaomi/sweet/{adsp,cdsp,ipa_fws,modem,venus,wlanmdsp}...
FWDIR="$ROOTFS_DIR/lib/firmware/$FIRMWARE_INSTALL_DIR"
"${SUDO[@]}" find "$FIRMWARE_DIR" -maxdepth 1 -type f \( -name '*.mbn' -o -name '*.jsn' \) \
    -exec cp -a {} "$FWDIR/" \;
[ -d "$FIRMWARE_DIR/modem_pr" ] && "${SUDO[@]}" cp -a "$FIRMWARE_DIR/modem_pr" "$FWDIR/"

# ZAP shader GPU: DTS memakai qcom/sm7150/xiaomi/sweet/a615_zap.mbn.
# Referensi postmarketOS juga memasang salinan legacy di qcom/a615_zap.mbn.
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
# Gunakan output build v7.2 yang sama (O="$BUILD_DIR"), bukan source tree
# tanpa konfigurasi. Kernel release 7.1.0-sm7150+ bukan dari nama source v7.2.
LLVM_SUFFIX="${LLVM_SUFFIX_OPT-${KERNEL_COMPILER_SUFFIX:--18}}"
if [ -n "$LLVM_SUFFIX" ]; then LLVM_VALUE="$LLVM_SUFFIX"; else LLVM_VALUE=1; fi
LLVM_AR_BIN="${LLVM_AR_BIN-llvm-ar${LLVM_SUFFIX}}"
KVER=$(make -s -C "$KERNEL_DIR" O="$BUILD_DIR" ARCH=arm64 \
    LLVM="$LLVM_VALUE" LLVM_IAS=1 LLVM_AR="$LLVM_AR_BIN" kernelrelease)
if [ -d "$ARTIFACT_DIR/modules/lib/modules/$KVER" ]; then
    # build-kernel.sh sudah memverifikasi modul, vermagic, modules.dep, dan
    # modules.alias. Pakai persis modul dari build yang sama.
    "${SUDO[@]}" mkdir -p "$ROOTFS_DIR/lib/modules"
    "${SUDO[@]}" rm -rf "$ROOTFS_DIR/lib/modules/$KVER"
    "${SUDO[@]}" cp -a "$ARTIFACT_DIR/modules/lib/modules/$KVER" \
        "$ROOTFS_DIR/lib/modules/$KVER"
else
    "${SUDO[@]}" make -C "$KERNEL_DIR" O="$BUILD_DIR" ARCH=arm64 \
        LLVM="$LLVM_VALUE" LLVM_IAS=1 LLVM_AR="$LLVM_AR_BIN" \
        INSTALL_MOD_PATH="$ROOTFS_DIR" DEPMOD=/bin/true modules_install
fi
"${SUDO[@]}" cp "$ARTIFACT_DIR/dtbs/qcom/sm7150-xiaomi-sweet.dtb" \
    "$ROOTFS_DIR/boot/dtbs/qcom/sm7150-xiaomi-sweet.dtb"
# Regenerasi depmod di rootfs bila tersedia; artifact build sudah menyertakan modules.dep/alias.
if "${SUDO[@]}" chroot "$ROOTFS_DIR" /bin/bash -c 'command -v depmod >/dev/null'; then
    "${SUDO[@]}" chroot "$ROOTFS_DIR" /bin/bash -c "depmod -a '$KVER'"
else
    echo "NOTE: depmod tidak ada di rootfs; memakai modules.dep dari artifact build"
fi

echo "== Overlay berkas konfigurasi =="
"${SUDO[@]}" cp -a "$ROOT_DIR/rootfs-overlay/." "$ROOTFS_DIR/"
"${SUDO[@]}" cp "$ROOT_DIR/configs/deviceinfo/sweet.yaml" \
    "$ROOTFS_DIR/etc/deviceinfo/devices/sweet.yaml"

# Jika overlay menyertakan firmware tambahan (mis. AW88263S ACF), normalisasi permission.
if [ -d "$ROOTFS_DIR/lib/firmware" ]; then
    "${SUDO[@]}" find "$ROOTFS_DIR/lib/firmware" -type d -exec chmod 0755 {} \;
    "${SUDO[@]}" find "$ROOTFS_DIR/lib/firmware" -type f -exec chmod 0644 {} \;
    "${SUDO[@]}" chown -R root:root "$ROOTFS_DIR/lib/firmware"
fi

# File overlay di checkout bisa 0600 / owner uid Termux. cp -a mempertahankan
# itu, jadi service non-root tidak bisa membaca deviceinfo/UCM/hosts.
# mke2fs -E root_owner hanya mengatur owner direktori root, bukan isi tree.
"${SUDO[@]}" chroot "$ROOTFS_DIR" /bin/bash -c '
set -e
PERM_PATHS=(
    /etc/default/gpsd /etc/default/locale /etc/deviceinfo
    /etc/hostname /etc/hosts /etc/lightdm/lightdm.conf.d
    /etc/modules-load.d /etc/netplan
    /usr/lib/systemd/system/lomiri-location-service.service.d
    /usr/share/alsa/ucm2/Xiaomi /usr/share/alsa/ucm2/conf.d/sm8250
    /usr/share/repowerd/device-configs
)
for p in "${PERM_PATHS[@]}"; do chown -R root:root "$p"; done
find "${PERM_PATHS[@]}" -type d -exec chmod 0755 {} +
find "${PERM_PATHS[@]}" -type f -exec chmod 0644 {} +
'

echo "== User phablet & grup UT =="
"${SUDO[@]}" chroot "$ROOTFS_DIR" /bin/bash -c '
set -eux
USER=phablet
id -u "$USER" >/dev/null 2>&1 || adduser --gecos Ubuntu --disabled-password --uid 32011 "$USER"
passwd -d "$USER"
# User sistem 1000/1001 tidak boleh muncul di greeter Lomiri.
# Perhatikan quoting: blok chroot ini dibungkus single quote, jadi regex
# memakai double quote dengan backslash ganda agar \1 sampai ke sed.
sed -i -E "s/^(UID_MIN[[:space:]]+).*/\\11002/" /etc/login.defs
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
mkdir -p "/home/$USER/Music" "/home/$USER/Pictures" "/home/$USER/Videos" \
    "/home/$USER/Downloads" "/home/$USER/Documents"
chown -R 32011:32011 "/home/$USER"
touch /.writable_image
'

echo "== Aktifkan service dasar =="
"${SUDO[@]}" chroot "$ROOTFS_DIR" /bin/bash -c '
set -eux
if command -v systemctl >/dev/null; then
    systemctl enable systemd-timesyncd.service || true
fi
'

echo "== Bersihkan & buat image =="
"${SUDO[@]}" chroot "$ROOTFS_DIR" /bin/bash -c '
set -eux
apt-get clean
rm -rf /var/cache/apt/* /var/lib/apt/lists/*
rm -f /usr/bin/qemu-aarch64-static
# Kembalikan resolv.conf ke kondisi Ubuntu Base (kosong). NetworkManager
# yang akan mengelola DNS saat sistem boot nanti.
: > /etc/resolv.conf
'

IMAGE="$ARTIFACT_DIR/rootfs-xiaomi-sweet.img"
"${SUDO[@]}" rm -f "$IMAGE"
"${SUDO[@]}" truncate -s "${IMAGE_SIZE_MB}M" "$IMAGE"
# Sengaja memakai mke2fs -d, bukan loop mount.
"${SUDO[@]}" mke2fs -q -F -t ext4 -b 4096 -L UTROOT \
    -E root_owner=0:0 -d "$ROOTFS_DIR" "$IMAGE"
"${SUDO[@]}" e2fsck -fy "$IMAGE" >/dev/null

echo "rootfs image: $IMAGE"
