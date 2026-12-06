#!/usr/bin/env bash
# Stage 2: separately booted Linux ARM64 target with real internal UFS. Never run under U-Boot.
set -euo pipefail
IFS=$'\n\t'
PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin
export LC_ALL=C

VERSION=UT-SWEET-STAGE2-TARGET-1.0.0
ESP_GUID=C12A7328-F81F-11D2-BA4B-00A0C93EC93B
ESP_NAME=ESP
ESP_BYTES=67108864
ESP_IMG_NAME=esp.img
UTROOT_IMG_NAME=ut-sweet-sweet-utroot.ext4
UTROOT_LABEL=UTROOT
UTROOT_SHA256=7ae7fa5eacfcfc781de436a3e0f0a9b3efeb95a3a0d48e1975421dab251135c0
UTROOT_SIZE_BYTES=6442450944
ROOT_OPTIONS='root=LABEL=UTROOT rootfstype=ext4 rootwait'
REQUIRED_CONFIRM=YES-FLASH-UT-SWEET
REQUIRED_USERDATA_CONFIRM=YES-WIPE-USERDATA
REQUIRED_GPT_CONFIRM=YES-CREATE-ESP
REQUIRED_ESP_CONFIRM=YES-WRITE-ESP
REQUIRED_BACKUP_CONFIRM=YES-BACKUP
PROTECTED_PARTITIONS='boot recovery dtbo vbmeta vbmeta_system vbmeta_vendor AVB0 super system vendor product odm system_ext metadata abl ablbak xbl xblbak xbl_config xbl_configbak trust tz tzbak hyp hypbak devcfg devcfgbak storsec storsecbak multiimgoem multiimgqti imagefv uefisecapp uefisecappbak uefivarstore cate catebak gsort cmnlib cmnlib64 cmnlibbak cmnlib64bak keymaster keymasterbak keystore keymaster_x86 keystore_x86 persist persistent misc frp secdata cache cust fsc fsg modem modemst1 modemst2 dsp persist_bkp hw_persist'
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)
WORK_DIR=${WORK_DIR:-$REPO_ROOT/.ut-sweet-two-stage}
BACKUP_DIR=${BACKUP_DIR:-$WORK_DIR/stage2-backup}
RESULT_DIR=${RESULT_DIR:-$WORK_DIR/stage2-result}
PAYLOAD_DIR=${PAYLOAD_DIR:-${ARTIFACT_DIR:-$REPO_ROOT/payload}}
ESP_IMG=${ESP_IMG:-$PAYLOAD_DIR/$ESP_IMG_NAME}
UTROOT_IMG=${UTROOT_IMG:-$PAYLOAD_DIR/$UTROOT_IMG_NAME}
DD_BS=${DD_BS:-4M}

die() { printf 'STOP %s\n' "$*" >&2; exit 1; }
blocked() { printf 'BLOCKED %s\n' "$*" >&2; exit 2; }
need() { command -v "$1" >/dev/null 2>&1 || die "perintah tidak ada: $1"; }
sha256() { sha256sum -- "$1" | awk '{print $1}'; }
size_bytes() { wc -c < "$1" | tr -d ' '; }
canon() { readlink -f -- "$1"; }
base_name() { local p; p=$(canon "$1"); printf '%s\n' "${p##*/}"; }

if [ "${1:-}" = -h ] || [ "${1:-}" = --help ]; then
    printf '%s\nStage 2 requires Linux ARM64 + root + real UFS, not U-Boot.\n' "$VERSION"
    printf 'Requires explicit destructive confirmations and pre-existing safe GPT slot.\n'
    exit 0
fi
[ "$#" -eq 0 ] || die "argumen tidak dikenal: $*"

# Hard environment gate: no Android/Termux/U-Boot, no image files, no loop/dm, no microSD.
[ "$(uname -s)" = Linux ] || blocked "stage 2 hanya berjalan di Linux target"
case "$(uname -m)" in aarch64|arm64) ;; *) blocked "stage 2 membutuhkan Linux ARM64 target";; esac
[ "${EUID:-$(id -u)}" -eq 0 ] || blocked "root diperlukan untuk akses UFS nyata"
[ "${STORAGE_ACCESS:-}" = linux-root ] || blocked "STORAGE_ACCESS=linux-root diperlukan"
[ "${CONFIRM:-}" = "$REQUIRED_CONFIRM" ] || blocked "CONFIRM=$REQUIRED_CONFIRM diperlukan"
[ "${CONFIRM_USERDATA:-}" = "$REQUIRED_USERDATA_CONFIRM" ] || blocked "CONFIRM_USERDATA=$REQUIRED_USERDATA_CONFIRM diperlukan"
[ "${CONFIRM_GPT:-}" = "$REQUIRED_GPT_CONFIRM" ] || blocked "CONFIRM_GPT=$REQUIRED_GPT_CONFIRM diperlukan"
[ "${CONFIRM_ESP:-}" = "$REQUIRED_ESP_CONFIRM" ] || blocked "CONFIRM_ESP=$REQUIRED_ESP_CONFIRM diperlukan"
[ "${CONFIRM_BACKUP:-}" = "$REQUIRED_BACKUP_CONFIRM" ] || blocked "CONFIRM_BACKUP=$REQUIRED_BACKUP_CONFIRM diperlukan"
[ -n "${UFS_DEV:-}" ] || blocked "UFS_DEV kosong; tidak menebak /dev atau microSD"
[ -n "${USERDATA_DEV:-}" ] || blocked "USERDATA_DEV kosong; userdata eksplisit"
[ -n "${ESP_DISK:-}" ] || blocked "ESP_DISK kosong; slot GPT harus sudah dipetakan"
[ -n "${ESP_SLOT:-}" ] || blocked "ESP_SLOT kosong; slot GPT harus sudah dipetakan"
[ -n "${ESP_FIRST_LBA:-}" ] || blocked "ESP_FIRST_LBA kosong"
[ -n "${ESP_LAST_LBA:-}" ] || blocked "ESP_LAST_LBA kosong"
[ -n "${ESP_DEV:-}" ] || blocked "ESP_DEV kosong; slot GPT harus sudah dipetakan"
PARTITION_NAME=${PARTITION_NAME:-userdata}
[ "$PARTITION_NAME" = userdata ] || die "PARTITION_NAME harus userdata"

for tool in uname id readlink blockdev lsblk sgdisk sync sha256sum awk wc tr dd cmp e2fsck resize2fs blkid debugfs mdir findmnt flock; do need "$tool"; done
UFS_DEV=$(canon "$UFS_DEV"); USERDATA_DEV=$(canon "$USERDATA_DEV"); ESP_DISK=$(canon "$ESP_DISK")
[ -b "$UFS_DEV" ] && [ -r "$UFS_DEV" ] && [ -w "$UFS_DEV" ] || blocked "UFS_DEV bukan block device read/write nyata: $UFS_DEV"
[ -b "$USERDATA_DEV" ] && [ -r "$USERDATA_DEV" ] && [ -w "$USERDATA_DEV" ] || blocked "USERDATA_DEV bukan block device read/write nyata"
[ -b "$ESP_DISK" ] && [ -w "$ESP_DISK" ] || blocked "ESP_DISK bukan block device read/write nyata"
[ "$UFS_DEV" = "$ESP_DISK" ] || die "ESP_DISK harus sama dengan UFS_DEV"
[ "$UFS_DEV" != "$USERDATA_DEV" ] || die "userdata tidak boleh sama dengan disk UFS"
[ "$ESP_DISK" != "$(canon "$ESP_DEV" 2>/dev/null || printf '%s' "$ESP_DEV")" ] || die "ESP_DEV tidak boleh sama dengan disk"
case "$ESP_SLOT:$ESP_FIRST_LBA:$ESP_LAST_LBA" in *[!0-9:]*|*::*|:*|*:) die "ESP slot/LBA harus numerik";; esac
[ "$ESP_SLOT" -ge 1 ] || die "ESP_SLOT harus >=1"

# Prove real UFS from Linux sysfs, and reject loop, device-mapper, RAM, NVMe, microSD, and unknown backing.
ufs_base=$(base_name "$UFS_DEV")
ufs_sys=$(readlink -f "/sys/class/block/$ufs_base" 2>/dev/null || true)
[ -n "$ufs_sys" ] && [ -d "$ufs_sys" ] || blocked "UFS sysfs tidak ditemukan"
case "$ufs_sys" in *loop*|*dm-*|*mmcblk*|*nbd*|*ram*|*nvme*|*microsd*) blocked "backing bukan UFS nyata";; esac
ufs_link=$(readlink -f "$ufs_sys/device" 2>/dev/null || true)
case "$ufs_sys:$ufs_link" in *ufs*|*UFS*) ;; *) blocked "UFS nyata tidak terbukti dari sysfs";; esac
[ -d /sys/class/ufs_hba ] || blocked "/sys/class/ufs_hba tidak ada; UFS nyata tidak terbukti"
find /sys/class/ufs_hba -mindepth 1 -maxdepth 1 -print -quit 2>/dev/null | grep -q . || blocked "tidak ada UFS host aktif"
[ "$(blockdev --getro "$UFS_DEV")" = 0 ] || blocked "UFS read-only"
[ "$(blockdev --getro "$USERDATA_DEV")" = 0 ] || blocked "userdata read-only"
sector_size=$(blockdev --getss "$UFS_DEV")
case "$sector_size" in 512|4096) ;; *) die "sector size tidak didukung: $sector_size";; esac
[ $((ESP_BYTES % sector_size)) -eq 0 ] || die "ESP 64MiB tidak selaras sector size"
sector_count=$((ESP_BYTES / sector_size))
[ $(( (ESP_LAST_LBA - ESP_FIRST_LBA + 1) )) -eq "$sector_count" ] || die "rentang ESP bukan tepat 64MiB ($sector_count sektor)"
[ "$ESP_FIRST_LBA" -ge 1 ] || die "ESP_FIRST_LBA harus >=1"
max_lba=$(( $(blockdev --getsize64 "$UFS_DEV") / sector_size - 1 ))
[ "$ESP_LAST_LBA" -le "$max_lba" ] || die "rentang ESP di luar disk"

# Explicit userdata identity and no protected-partition writes.
partname=$(lsblk -n -o PARTNAME "$USERDATA_DEV" | head -n 1 | tr -d ' ')
[ "$partname" = userdata ] || die "PARTNAME bukan userdata: ${partname:-tidak diketahui}"
parent=$(lsblk -n -o PKNAME "$USERDATA_DEV" | head -n 1 | tr -d ' ')
[ -n "$parent" ] || die "parent userdata tidak diketahui"
parent_dev=$(readlink -f "/dev/$parent")
[ "$parent_dev" = "$UFS_DEV" ] || die "userdata bukan partisi pada UFS_DEV"
for p in $PROTECTED_PARTITIONS; do [ "$partname" != "$p" ] || die "protected partition: $p"; done
case "$(canon "$ESP_DEV" 2>/dev/null || printf '%s' "$ESP_DEV")" in "$USERDATA_DEV"|"$UFS_DEV"|*protected*|*boot*|*recovery*|*vbmeta*|*super*|*system*|*vendor*|*product*|*odm*|*metadata*|*abl*|*xbl*|*dtbo*|*modem*|*persist*|*misc*|*frp*|*secdata*|*keymaster*|*keystore*|*userdata*|*mmcblk*|*loop*|*dm-*) die "ESP_DEV target protected/unsafe";; esac
userdata_slot=$(lsblk -n -o PARTN "$USERDATA_DEV" | head -n 1 | tr -d ' ')
[ "$ESP_SLOT" != "$userdata_slot" ] || die "ESP_SLOT tidak boleh mengambil slot userdata"
if findmnt -n "$USERDATA_DEV" 2>/dev/null | grep -q .; then die "userdata masih mounted"; fi

# Backup directory must be real, separate from /dev, and not on userdata.
BACKUP_DIR=$(mkdir -p -- "$BACKUP_DIR" && canon "$BACKUP_DIR")
RESULT_DIR=$(mkdir -p -- "$RESULT_DIR" && canon "$RESULT_DIR")
case "$BACKUP_DIR" in /|/dev|/dev/*|/proc|/proc/*|/sys|/sys/*|"$USERDATA_DEV"|"$USERDATA_DEV"/*) die "BACKUP_DIR tidak aman";; esac
mkdir -p -- "$WORK_DIR"; exec 9>"$WORK_DIR/stage2.lock"; flock -n 9 || blocked "stage2.lock sedang dikunci"
trap sync EXIT

# Existing slot must be unused; no overlap with protected or other partitions is allowed.
if sgdisk -p "$UFS_DEV" 2>/dev/null | awk '$1 ~ /^[0-9]+$/ {print $1}' | grep -qx "$ESP_SLOT"; then die "ESP_SLOT sudah digunakan"; fi
# sgdisk itself refuses overlap. Never alter any existing partition or protected range.
ESP_IMG=$(canon "$ESP_IMG"); UTROOT_IMG=$(canon "$UTROOT_IMG")
[ -f "$ESP_IMG" ] && [ -s "$ESP_IMG" ] || die "esp.img tidak ada/kosong"
[ -f "$UTROOT_IMG" ] && [ -s "$UTROOT_IMG" ] || die "UTROOT image tidak ada/kosong"
[ "$(size_bytes "$ESP_IMG")" -eq "$ESP_BYTES" ] || die "esp.img bukan 64MiB"
for p in ::/EFI/boot/BOOTAA64.EFI ::/EFI/systemd/systemd-bootaa64.efi ::/EFI/systemd/loader/loader.conf ::/EFI/systemd/loader/entries/ubuntu.conf ::/vmlinuz.efi ::/initramfs.cpio.gz ::/dtbs/qcom/sm7150-xiaomi-sweet.dtb; do mdir -i "$ESP_IMG" "$p" >/dev/null || die "esp.img kehilangan $p"; done
esp_sha=$(sha256 "$ESP_IMG")
if [ -n "${ESP_IMG_SHA256:-}" ]; then [ "$esp_sha" = "$ESP_IMG_SHA256" ] || die "esp.img sha256 != ESP_IMG_SHA256"; fi
[ "$(size_bytes "$UTROOT_IMG")" -ge "$UTROOT_SIZE_BYTES" ] || die "UTROOT image terlalu kecil"
[ "$(sha256 "$UTROOT_IMG")" = "$UTROOT_SHA256" ] || die "UTROOT sha256 != $UTROOT_SHA256"
e2fsck -n "$UTROOT_IMG" >/dev/null || die "UTROOT e2fsck -n FAIL"
[ "$(blkid -o value -s TYPE "$UTROOT_IMG")" = ext4 ] || die "UTROOT source bukan ext4"
[ "$(blkid -o value -s LABEL "$UTROOT_IMG")" = "$UTROOT_LABEL" ] || die "UTROOT source label != $UTROOT_LABEL"

# Mandatory backups BEFORE GPT or userdata changes. Save outside target storage.
sync
sgdisk --backup="$BACKUP_DIR/gpt-before-esp.sgdisk.bin" "$UFS_DEV" || die "GPT backup gagal"
sgdisk -p "$UFS_DEV" > "$BACKUP_DIR/gpt-before-esp.txt" || die "GPT inventory backup gagal"
[ -s "$BACKUP_DIR/gpt-before-esp.sgdisk.bin" ] || die "GPT backup kosong"
dd if="$USERDATA_DEV" of="$BACKUP_DIR/userdata-before-utroot.img" bs="$DD_BS" conv=fsync status=none || die "full userdata backup gagal"
sync
[ -s "$BACKUP_DIR/userdata-before-utroot.img" ] || die "userdata backup kosong"
userdata_before_size=$(blockdev --getsize64 "$USERDATA_DEV")
[ "$(size_bytes "$BACKUP_DIR/userdata-before-utroot.img")" -eq "$userdata_before_size" ] || die "userdata backup size mismatch"
src_sha=$(sha256 "$USERDATA_DEV"); backup_sha=$(sha256 "$BACKUP_DIR/userdata-before-utroot.img")
[ "$src_sha" = "$backup_sha" ] || die "userdata backup sha256 mismatch"
printf '%s  %s\n' "$backup_sha" "$BACKUP_DIR/userdata-before-utroot.img" > "$BACKUP_DIR/userdata-before-utroot.img.sha256"
printf '%s  %s\n' "$(sha256 "$BACKUP_DIR/gpt-before-esp.sgdisk.bin")" "$BACKUP_DIR/gpt-before-esp.sgdisk.bin" > "$BACKUP_DIR/gpt-before-esp.sgdisk.bin.sha256"
cp "$ESP_IMG" "$BACKUP_DIR/esp-input.img"; cmp "$ESP_IMG" "$BACKUP_DIR/esp-input.img" || die "ESP input backup mismatch"
sync

# Create exactly one new 64MiB ESP in the explicitly mapped empty slot. No other partition is removed/moved.
sgdisk --new="$ESP_SLOT:$ESP_FIRST_LBA:$ESP_LAST_LBA" --typecode="$ESP_SLOT:EF00" --change-name="$ESP_SLOT:$ESP_NAME" "$UFS_DEV" || die "sgdisk ESP creation FAIL"
sync
if command -v partprobe >/dev/null 2>&1; then partprobe "$UFS_DEV" >/dev/null 2>&1 || true; fi
if command -v udevadm >/dev/null 2>&1; then udevadm settle >/dev/null 2>&1 || true; fi
blockdev --rereadpt "$UFS_DEV" >/dev/null 2>&1 || true
ESP_DEV=$(canon "$ESP_DEV" 2>/dev/null || printf '%s' "$ESP_DEV")
[ -b "$ESP_DEV" ] && [ -w "$ESP_DEV" ] || blocked "ESP_DEV belum menjadi block device setelah sgdisk"
[ "$(blockdev --getsize64 "$ESP_DEV")" -eq "$ESP_BYTES" ] || die "ESP block size != 64MiB"
[ "$ESP_DEV" != "$USERDATA_DEV" ] || die "ESP_DEV == USERDATA_DEV"
esp_parent=$(lsblk -n -o PKNAME "$ESP_DEV" | head -n 1 | tr -d ' ')
[ "$(readlink -f "/dev/$esp_parent" 2>/dev/null || printf '%s' "$esp_parent")" = "$UFS_DEV" ] || die "ESP_DEV bukan partisi pada UFS_DEV"
[ "$(lsblk -n -o PARTN "$ESP_DEV" | head -n 1 | tr -d ' ')" = "$ESP_SLOT" ] || die "ESP_DEV slot != ESP_SLOT"
[ "$(lsblk -n -o PARTNAME "$ESP_DEV" | head -n 1 | tr -d ' ')" = "$ESP_NAME" ] || die "ESP partition name != ESP"

# Put validated FAT32 ESP image and byte-compare readback.
dd if="$ESP_IMG" of="$ESP_DEV" bs=4M conv=fsync status=none || die "ESP image write FAIL"
sync
dd if="$ESP_DEV" of="$RESULT_DIR/esp-readback.img" bs=4M count=16 conv=fsync status=none || die "ESP readback FAIL"
cmp -n "$ESP_BYTES" "$ESP_IMG" "$RESULT_DIR/esp-readback.img" || die "ESP readback cmp FAIL"
[ "$(sha256 "$RESULT_DIR/esp-readback.img")" = "$esp_sha" ] || die "ESP readback sha256 FAIL"

# Deploy UTROOT to userdata only after backups + ESP readback. Resize and verify offline.
dd if="$UTROOT_IMG" of="$USERDATA_DEV" bs="$DD_BS" conv=fsync status=none || die "UTROOT deploy FAIL"
sync
e2fsck -fy "$USERDATA_DEV" >/dev/null || die "e2fsck before resize FAIL"
resize2fs "$USERDATA_DEV" >/dev/null || die "resize2fs UTROOT FAIL"
sync
e2fsck -fy "$USERDATA_DEV" >/dev/null || die "e2fsck after resize FAIL"
sync
[ "$(blkid -o value -s TYPE "$USERDATA_DEV")" = ext4 ] || die "userdata bukan ext4 setelah resize"
[ "$(blkid -o value -s LABEL "$USERDATA_DEV")" = "$UTROOT_LABEL" ] || die "LABEL=UTROOT hilang"
debugfs -R 'stat /sbin/init' "$USERDATA_DEV" 2>/dev/null | grep -q Inode || die "/sbin/init tidak ditemukan pada UTROOT"
sync

printf 'VERSION=%s\nRESULT=STAGE2_STORAGE_PASS\nESP=FAT32-64MiB-C12A7328-ESP\nESP_SLOT=%s\nESP_READBACK=cmp+sha256\nUTROOT=ext4-UTROOT-resize2fs-e2fsck\nROOT_CONTRACT=%s\nGPT_BACKUP=%s\nUSERDATA_BACKUP=%s\nPROTECTED_PARTITIONS=%s\nNOT_READY_TO_BOOT=YES\nBOOT_READY=UNVERIFIED\nINSTALLER_TARGET_BOOT_MECHANISM=UNVERIFIED\n' "$VERSION" "$ESP_SLOT" "$ROOT_OPTIONS" "$BACKUP_DIR/gpt-before-esp.sgdisk.bin" "$BACKUP_DIR/userdata-before-utroot.img" "$PROTECTED_PARTITIONS" | tee "$RESULT_DIR/RESULT.txt"
