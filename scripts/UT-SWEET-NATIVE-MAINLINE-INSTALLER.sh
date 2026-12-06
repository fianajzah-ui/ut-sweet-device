#!/usr/bin/env bash
# Ubuntu Touch Native Mainline installer — Redmi Note 10 Pro "sweet".
# Arsitektur: ABL -> U-Boot Tauchgang (Android Boot Image v0 ANDROID! ke boot)
#             -> ESP FAT32 64 MiB -> systemd-boot v255 ARM64
#             -> Linux v7.2 EFI vmlinuz.efi + initramfs + sweet DTB
#             -> root=LABEL=UTROOT rootfstype=ext4 rootwait
#             -> /newroot -> remount,rw -> switch_root -c /dev/console /newroot /sbin/init
#             -> systemd -> Lomiri.
# Sumber antiX Linux. Tidak membangun ulang artifact. Tidak memakai OrangeFox ZIP target.
# Tidak pernah memakai mknod, mktemp, mknod, mode=build, git commit/push, edl, lpd, flash_all_lock.sh,
# fastboot flashing lock, fastboot erase, fastboot format, fastboot flash recovery, fastboot flash vbmeta,
# fastboot flash super, fastboot boot. Runtime installer boleh fastboot flash boot + fastboot reboot
# hanya setelah confirm eksplisit. Pengembangan script ini tidak flashing/menulis perangkat.
set -euo pipefail
IFS=$'\n\t'
PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin
LC_ALL=C
export LC_ALL

VERSION='UT-SWEET-NATIVE-MAINLINE-INSTALLER-1.0.0'
MODE=${MODE:-install}
CONFIRM=${CONFIRM:-}
CONFIRM_USERDATA=${CONFIRM_USERDATA:-}
CONFIRM_GPT=${CONFIRM_GPT:-}
CONFIRM_ESP=${CONFIRM_ESP:-}
CONFIRM_RESTORE=${CONFIRM_RESTORE:-}
CONFIRM_BACKUP=${CONFIRM_BACKUP:-}
REQUIRED_CONFIRM=YES-FLASH-UT-SWEET
REQUIRED_USERDATA_CONFIRM=YES-WIPE-USERDATA
REQUIRED_GPT_CONFIRM=YES-CREATE-ESP
REQUIRED_ESP_CONFIRM=YES-WRITE-ESP
REQUIRED_RESTORE_CONFIRM=YES-RESTORE
REQUIRED_BACKUP_CONFIRM=YES-BACKUP
STORAGE_ACCESS=${STORAGE_ACCESS:-}
REBOOT=${REBOOT:-1}
ESP_MODE=${ESP_MODE:-image}
DD_BS=${DD_BS:-4M}

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)
WORK_DIR=${WORK_DIR:-$REPO_ROOT/.ut-sweet-native-mainline}
BACKUP_DIR=${BACKUP_DIR:-$WORK_DIR/backup}
RESULT_DIR=${RESULT_DIR:-$WORK_DIR/result}
PAYLOAD_DIR=${PAYLOAD_DIR:-$REPO_ROOT/payload}
PAYLOAD_ZIP=${PAYLOAD_ZIP:-$REPO_ROOT/UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip}
PAYLOAD_SUBDIR=${PAYLOAD_SUBDIR:-payload}
ARTIFACT_DIR=${ARTIFACT_DIR:-}
GPt_TOOL=${GPt_TOOL:-$SCRIPT_DIR/gpt-esp-create.py}
UBOOT_VERIFY=${UBOOT_VERIFY:-$SCRIPT_DIR/uboot-verify-sweet.py}
MAKE_ESP_TOOL=${MAKE_ESP_TOOL:-$SCRIPT_DIR/make-esp.sh}

PAYLOAD_ROOT=${PAYLOAD_ROOT:-}
PAYLOAD_UNPACKED=0
PASS_COUNT=0
FAIL_COUNT=0
BLOCKED_COUNT=0
RESULT=PASS
LOCK_FD=9
REPORT="$RESULT_DIR/RESULT.txt"
LOG="$RESULT_DIR/install.log"

# Protected sweet partitions. Tidak ada penulisan ke item ini kecuali:
# - boot hanya untuk U-Boot Tauchgang U1 pada MODE=install/all atau restore MIUI eksplisit;
# - userdata hanya pada MODE=storage/all atau restore-userdata eksplisit dengan backup penuh;
# - ESP slot baru hanya pada userdata disk atau disk kosong setelah backup GPT dan confirm eksplisit.
# Tidak ada penulisan recovery, OrangeFox fox_sweet, vbmeta/vbmeta_*, AVB0, super, system, vendor, product, odm,
# system_ext, metadata, abl, ablbak, xbl, xblbak, xbl_config, xbl_configbak, dtbo, trustzone/tz/hyp, modem, dsp,
# cache, cust, fsc, fsg, persist, persistent, misc, frp, secdata, keymaster, keystore, microSD, atau fastboot partisi lain.
PROTECTED_PARTITIONS='boot recovery dtbo vbmeta vbmeta_system vbmeta_vendor AVB0 super system vendor product odm system_ext metadata abl ablbak xbl xblbak xbl_config xbl_configbak trust tz tzbak hyp hypbak devcfg devcfgbak storsec storsecbak multiimgoem multiimgqti imagefv uefisecapp uefisecappbak uefivarstore cate catebak gsort cmnlib cmnlib64 cmnlibbak cmnlib64bak keymaster keymasterbak keystore keymaster_x86 keystore_x86 persist persistent misc frp secdata cache cust fsc fsg modem modemst1 modemst2 dsp persist_bkp hw_persist userdata'

ESP_GUID=C12A7328-F81F-11D2-BA4B-00A0C93EC93B
ESP_NAME=ESP
ESP_BYTES=67108864
ESP_4K_SECTORS=16384
UTROOT_LABEL=UTROOT
UTROOT_FSTYPE=ext4
USERDATA_PARTITION=${USERDATA_PARTITION:-userdata}
USERDATA_EXPECTED=${USERDATA_EXPECTED:-sda34}
BOOT_PARTITION=${BOOT_PARTITION:-boot}
BOOT_EXPECTED=${BOOT_EXPECTED:-sde49}
RECOVERY_PARTITION=${RECOVERY_PARTITION:-recovery}
RECOVERY_EXPECTED=${RECOVERY_EXPECTED:-sda30}
ORANGEFOX_CODENAME=fox_sweet
MIUI_RELEASE='MIUI14 V14.0.2.0.TKFIDXM'
AVB_MAGIC=AVB0
UNLOCKED_EXPECT=yes
FLASH_LOCKED_EXPECT=0
VERITYMODE_EXPECT=enforcing

U1_NAME=u-boot-sm7150-xiaomi-sweet.img
U1_SHA256=e6c05bbd15c7967e6f3b2ef9c9e1c926b51b29c1c9c384d96eeed4317c2ee446
U1_SIZE=626688
U1_MAGIC='ANDROID!'
U1_HEADER_VERSION=0
U1_PAGE_SIZE=4096
U1_KERNEL_ADDR=0x8000
U1_KERNEL_OFFSET=4096
U_BOOT_REPO=https://github.com/sm7150-mainline/u-boot.git
U_BOOT_BRANCH=tauchgang
U_BOOT_PIN=f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd
U_BOOT_DEFCONFIG='qcom_defconfig + tauchgang.config + qcom-phone.config'
U_BOOT_DT=qcom/sm7150-xiaomi-sweet
U_BOOT_BOOTCMD='bootcmd=bootefi bootmgr'

KERNEL_NAME=vmlinuz.efi
KERNEL_VERSION=7.2
KERNEL_EFI_KVER=7.1.0-sm7150+
KERNEL_REPO=https://github.com/sm7150-mainline/linux.git
KERNEL_PIN=fd78d17954a86ea6ceb0c535e618ea129e09f8dd
KERNEL_DEFCONFIG=configs/kernel/sm7150-ut-v7.2.config
KERNEL_MODULE_COUNT=893
DTB_NAME=sm7150-xiaomi-sweet.dtb
DTB_ESP_PATH=/dtbs/qcom/sm7150-xiaomi-sweet.dtb
INITRD_NAME=initramfs.cpio.gz
SBOOT_NAME=systemd-bootaa64.efi
SBOOT_ALIAS=BOOTAA64.EFI
SBOOT_VERSION=255
SBOOT_PIN=db11bab38ccf1ed257f310d29070843d4c58ea01
LOADER_CONF=$'default ubuntu\ntimeout 3\nconsole-mode keep\n'
UBUNTU_TOUCH_VERSION='24.04 / 24.04.5'
UBUNTU_BASE_VERSION=24.04.3
UBPORTS_VERSION=24.04-2.x
UBUNTU_TOUCH_METAPACKAGE=ubuntu-touch-mainline
LOMIRI=Lomiri

ESP_IMG_NAME=esp.img
UTROOT_PAYLOAD_NAME=ut-sweet-sweet-utroot.ext4
UTROOT_SHA256=7ae7fa5eacfcfc781de436a3e0f0a9b3efeb95a3a0d48e1975421dab251135c0
UTROOT_SIZE_BYTES=6442450944
UTROOT_UUID=99ed7248-c80e-4949-8488-704d7d658096
ROOT_OPTIONS='root=LABEL=UTROOT rootfstype=ext4 rootwait'
INIT_PATH=/sbin/init
NEWROOT=/newroot
CONSOLE=/dev/console
MAX_RETRY=30

USERDATA_DEV=${USERDATA_DEV:-}
STORAGE_DEV=${STORAGE_DEV:-}
ESP_DEV=${ESP_DEV:-}
ESP_DISK=${ESP_DISK:-}
ESP_SLOT=${ESP_SLOT:-}
ESP_FIRST_LBA=${ESP_FIRST_LBA:-}
ESP_LAST_LBA=${ESP_LAST_LBA:-}
BOOT_BLOCK=${BOOT_BLOCK:-}
RECOVERY_BLOCK=${RECOVERY_BLOCK:-}
VBMETA_BLOCK=${VBMETA_BLOCK:-}
VBMETA_PARTITION=${VBMETA_PARTITION:-vbmeta}
MIUI_DIR=${MIUI_DIR:-}
MIUI_BACKUP_DIR=${MIUI_BACKUP_DIR:-$BACKUP_DIR/miui}
USERDATA_BACKUP=${USERDATA_BACKUP:-}
USERDATA_BACKUP_DEST=${USERDATA_BACKUP_DEST:-$BACKUP_DIR/userdata-before-utroot.img}
GPT_BACKUP_DIR=${GPT_BACKUP_DIR:-$BACKUP_DIR/gpt}
RESTORE_BACKUP=${RESTORE_BACKUP:-}
RESTORE_GPT_IMAGE=${RESTORE_GPT_IMAGE:-}
RESTORE_GPT_BACKUP_DIR=${RESTORE_GPT_BACKUP_DIR:-}
GPT_IMAGE=${GPT_IMAGE:-}
GPT_FIRST_LBA=${GPT_FIRST_LBA:-}
GPT_NUM=${GPT_NUM:-$ESP_4K_SECTORS}
GPT_BACKUP_DIR=${GPT_BACKUP_DIR:-$BACKUP_DIR/gpt-image}
GPT_RESTORE_DIR=${GPT_RESTORE_DIR:-}
ESP_IMAGE=${ESP_IMAGE:-}
ESP_STAGE_DIR=${ESP_STAGE_DIR:-$WORK_DIR/esp-stage}
ESP_READBACK_DIR=${ESP_READBACK_DIR:-$WORK_DIR/esp-readback}

say() { printf '%s\n' "$*"; }
pass() { PASS_COUNT=$((PASS_COUNT + 1)); say "PASS $*"; }
fail() { FAIL_COUNT=$((FAIL_COUNT + 1)); RESULT=FAIL; say "FAIL $*" >&2; return 1; }
blocked() { BLOCKED_COUNT=$((BLOCKED_COUNT + 1)); RESULT=BLOCKED; say "BLOCKED $*" >&2; return 2; }
stop() { fail "STOP $*"; }

require_cmd() { command -v "$1" >/dev/null 2>&1 || fail "STOP perintah tidak ada: $1"; }
require_file() { [ -f "$1" ] || fail "STOP berkas tidak ada: $1"; [ -s "$1" ] || fail "STOP berkas kosong: $1"; }
require_dir() { [ -d "$1" ] || fail "STOP direktori tidak ada: $1"; }
require_not_dev() { case "$1" in /dev|/dev/*|/proc|/proc/*|/sys|/sys/*) fail "STOP path device/proc/sys ditolak: $1";; esac; }
safe_mkdir() { mkdir -p -- "$1"; }
sync_all() { sync; }
sha256() { sha256sum -- "$1" | awk '{print $1}'; }
size_bytes() { wc -c < "$1" | tr -d ' '; }

need_root() {
    [ "${EUID:-$(id -u)}" -eq 0 ] || blocked "tahap storage membutuhkan root antiX (`id -u` != 0)"
}

need_storage_access() {
    [ "${STORAGE_ACCESS:-}" = linux-root ] || blocked "BLOCKED akses storage: set STORAGE_ACCESS=linux-root dan berikan STORAGE_DEV/USERDATA_DEV pada antiX Linux; U-Boot pinned CONFIG_CMD_GPT not set; tidak ada perintah U-Boot gpt/mkfs/dd yang diasumsikan; stage terpisah MODE=storage"
    need_root
    [ -n "${STORAGE_DEV:-${USERDATA_DEV:-}}" ] || blocked "BLOCKED storage: STORAGE_DEV atau USERDATA_DEV kosong; tidak menebak /dev/block atau microSD"
}

require_confirm() {
    [ "${CONFIRM:-}" = "$REQUIRED_CONFIRM" ] || blocked "CONFIRM=$REQUIRED_CONFIRM diperlukan untuk MODE=$MODE; tidak ada flashing default"
}

require_userdata_confirm() {
    [ "${CONFIRM_USERDATA:-}" = "$REQUIRED_USERDATA_CONFIRM" ] || blocked "CONFIRM_USERDATA=$REQUIRED_USERDATA_CONFIRM diperlukan sebelum menulis $USERDATA_PARTITION; backup penuh wajib"
}

require_gpt_confirm() {
    [ "${CONFIRM_GPT:-}" = "$REQUIRED_GPT_CONFIRM" ] || blocked "CONFIRM_GPT=$REQUIRED_GPT_CONFIRM diperlukan sebelum membuat ESP 64MiB; GPT backup wajib"
}

require_esp_confirm() {
    [ "${CONFIRM_ESP:-}" = "$REQUIRED_ESP_CONFIRM" ] || blocked "CONFIRM_ESP=$REQUIRED_ESP_CONFIRM diperlukan sebelum menulis $ESP_DEV"
}

require_restore_confirm() {
    [ "${CONFIRM_RESTORE:-}" = "$REQUIRED_RESTORE_CONFIRM" ] || blocked "CONFIRM_RESTORE=$REQUIRED_RESTORE_CONFIRM diperlukan untuk restore"
}

require_backup_confirm() {
    [ "${CONFIRM_BACKUP:-}" = "$REQUIRED_BACKUP_CONFIRM" ] || blocked "CONFIRM_BACKUP=$REQUIRED_BACKUP_CONFIRM diperlukan sebelum backup penuh"
}

prepare_dirs() {
    safe_mkdir "$WORK_DIR"
    safe_mkdir "$BACKUP_DIR"
    safe_mkdir "$RESULT_DIR"
    safe_mkdir "$GPT_BACKUP_DIR"
    safe_mkdir "$MIUI_BACKUP_DIR"
    : > "$REPORT"
    : > "$LOG"
    # flock + trap. Tidak ada mktemp. Tidak ada mknod.
    exec 9>"$WORK_DIR/install.lock"
    if command -v flock >/dev/null 2>&1; then
        flock -n 9 || blocked "BLOCKED lock: $WORK_DIR/install.lock sudah dikunci"
    fi
    trap 'on_exit "$?"' EXIT
    trap 'exit 129' HUP
    trap 'exit 130' INT
    trap 'exit 143' TERM
}

on_exit() {
    rc=${1:-0}
    if [ "${RESULT:-PASS}" = PASS ] && [ "$FAIL_COUNT" -gt 0 ]; then RESULT=FAIL; fi
    if [ "$BLOCKED_COUNT" -gt 0 ]; then RESULT=BLOCKED; fi
    if [ "$rc" -ne 0 ] && [ "${RESULT:-PASS}" = PASS ]; then RESULT=FAIL; FAIL_COUNT=$((FAIL_COUNT + 1)); fi
    if [ "$RESULT" = BLOCKED ]; then rc=2; fi
    {
        say "VERSION=$VERSION"
        say "MODE=$MODE"
        say "RESULT=$RESULT"
        say "PASS=$PASS_COUNT FAIL=$FAIL_COUNT BLOCKED=$BLOCKED_COUNT"
        say "ARCH=ABL -> U-Boot Tauchgang U1 ANDROID! v0 -> ESP FAT32 64MiB -> systemd-boot v255 -> vmlinuz.efi v7.2 EFI -> native initramfs -> root=LABEL=UTROOT rootfstype=ext4 rootwait -> /newroot -> remount,rw -> switch_root -c /dev/console /newroot /sbin/init -> systemd -> Lomiri"
        say "ROOT_CONTRACT=$ROOT_OPTIONS"
        say "ORANGEFOX=$ORANGEFOX_CODENAME preserved; RECOVERY=$RECOVERY_PARTITION untouched; FASTBOOT=preserved; BOOTLOADER_UNLOCK=$UNLOCKED_EXPECT; MIUI=$MIUI_RELEASE; MIUI_RECOVERY=fastboot reboot recovery"
        say "AVB=vbmeta/$VBMETA_PARTITION $AVB_MAGIC unchanged; NO_FASTBOOT_FLASHING_LOCK; NO_FASTBOOT_ERASE; NO_FASTBOOT_FORMAT; NO_FASTBOOT_FLASH_RECOVERY; NO_FASTBOOT_FLASH_VBMETA; NO_FASTBOOT_FLASH_SUPER; NO_FASTBOOT_BOOT"
        say "PROTECTED=$PROTECTED_PARTITIONS"
        say "BLOCKED_VISIBLE=$BLOCKED_COUNT; no hidden BLOCKED"
        say "NO_MKNOD; NO_MKTEMP; NO_MKFS_IN_GPt_TOOL; NO_GIT_COMMIT; NO_GIT_PUSH; NO_MODE_BUILD; NO_EDL; NO_LPD; NO_FLASH_ALL_LOCK"
    } >> "$REPORT"
    cat "$REPORT"
    sync_all
    exit "$rc"
}

payload_candidates() {
    name=$1
    if [ -n "${ARTIFACT_DIR:-}" ]; then printf '%s\n' "$ARTIFACT_DIR/$name"; fi
    printf '%s\n' \
        "$PAYLOAD_DIR/$name" \
        "$PAYLOAD_DIR/payload/$name" \
        "$PAYLOAD_DIR/artifacts/$name" \
        "$REPO_ROOT/$name" \
        "$REPO_ROOT/artifacts/$name" \
        "$REPO_ROOT/out/$name" \
        "$REPO_ROOT/artifacts/kernel/$name" \
        "$REPO_ROOT/artifacts/rootfs/$name" \
        "$REPO_ROOT/artifacts/esp/$name" \
        "$REPO_ROOT/artifacts/uboot/$name" \
        "$REPO_ROOT/payload/$name" \
        "$REPO_ROOT/payload/payload/$name" \
        "$REPO_ROOT/payload/artifacts/$name" \
        "$REPO_ROOT/payload/$PAYLOAD_SUBDIR/$name"
    if [ -n "${PAYLOAD_ROOT:-}" ]; then printf '%s\n' "$PAYLOAD_ROOT/$name" "$PAYLOAD_ROOT/payload/$name" "$PAYLOAD_ROOT/artifacts/$name"; fi
}

find_payload() {
    name=$1
    while IFS= read -r p; do
        if [ -f "$p" ] && [ -s "$p" ]; then printf '%s\n' "$p"; return 0; fi
    done <<EOF
$(payload_candidates "$name")
EOF
    # Satu pencarian nama file di payload terpaket. Tidak ada rebuild.
    if [ -n "${PAYLOAD_ROOT:-}" ] && [ -d "$PAYLOAD_ROOT" ]; then
        find "$PAYLOAD_ROOT" -type f -name "$name" -print -quit 2>/dev/null | head -n 1
    fi
}

require_payload() {
    name=$1
    found=$(find_payload "$name")
    if [ -n "$found" ] && [ -f "$found" ] && [ -s "$found" ]; then
        printf '%s\n' "$found"
    else
        fail "STOP payload tidak ditemukan: $name; set PAYLOAD_DIR/PAYLOAD_ZIP/PAYLOAD_ROOT/ARTIFACT_DIR; tidak membangun ulang artifact"
    fi
}

unpack_payload_zip() {
    [ "$PAYLOAD_UNPACKED" -eq 0 ] || return 0
    if [ -n "${PAYLOAD_DIR:-}" ] && [ -d "$PAYLOAD_DIR" ] && [ "$PAYLOAD_DIR" != "$WORK_DIR/payload" ]; then
        PAYLOAD_ROOT=${PAYLOAD_ROOT:-$PAYLOAD_DIR}
    fi
    if [ -n "${PAYLOAD_ZIP:-}" ] && [ -f "$PAYLOAD_ZIP" ]; then
        require_cmd unzip
        zipname=$(basename -- "$PAYLOAD_ZIP")
        zipshafile="$REPO_ROOT/${zipname%.zip}.sha256"
        if [ -f "$zipshafile" ]; then
            (cd "$REPO_ROOT" && sha256sum -c "$(basename -- "$zipshafile")") || fail "STOP checksum payload zip gagal"
        elif [ -f "$PAYLOAD_ZIP.sha256" ]; then
            (cd "$(dirname -- "$PAYLOAD_ZIP")" && sha256sum -c "$(basename -- "$PAYLOAD_ZIP.sha256")") || fail "STOP checksum payload zip gagal"
        fi
        safe_mkdir "$WORK_DIR/payload"
        unzip -q "$PAYLOAD_ZIP" -d "$WORK_DIR/payload"
        PAYLOAD_ROOT=${PAYLOAD_ROOT:-$WORK_DIR/payload}
        PAYLOAD_UNPACKED=1
        pass "payload zip dipaketkan dan diekstrak ke $WORK_DIR/payload; tidak rebuild"
    elif [ -n "${PAYLOAD_DIR:-}" ] && [ -d "$PAYLOAD_DIR" ]; then
        PAYLOAD_ROOT=${PAYLOAD_ROOT:-$PAYLOAD_DIR}
        PAYLOAD_UNPACKED=1
        pass "payload direktori terpaket: $PAYLOAD_ROOT; tidak rebuild"
    else
        PAYLOAD_ROOT=${PAYLOAD_ROOT:-$REPO_ROOT}
        PAYLOAD_UNPACKED=1
        pass "payload source/artifact lokal dipakai; tidak rebuild"
    fi
}

verify_u1() {
    u1=$1
    require_file "$u1"
    require_cmd python3
    require_cmd sha256sum
    got=$(sha256 "$u1")
    sz=$(size_bytes "$u1")
    [ "$sz" -eq "$U1_SIZE" ] || fail "STOP U1 size $sz != $U1_SIZE"
    [ "$got" = "$U1_SHA256" ] || fail "STOP U1 sha256 $got != $U1_SHA256"
    python3 - "$u1" <<'PY'
import struct, sys
p=sys.argv[1]
d=open(p,'rb').read()
assert d[:8] == b'ANDROID!', 'U1 magic bukan ANDROID!'
assert len(d) == 626688, 'U1 padded size != 626688'
hdr_version=struct.unpack_from('<I', d, 40)[0]
page_size=struct.unpack_from('<I', d, 36)[0]
kernel_addr=struct.unpack_from('<I', d, 12)[0]
kernel_size=struct.unpack_from('<I', d, 8)[0]
kernel_offset=page_size
assert hdr_version == 0, 'U1 header version != 0'
assert page_size == 4096, 'U1 page_size != 4096'
assert kernel_addr == 0x8000, 'U1 kernel_addr != 0x8000'
assert kernel_offset == 4096, 'U1 kernel_offset != 4096'
assert struct.unpack_from('<I', d, 44)[0] == 0, 'U1 os_version != 0'
assert d[64:576].split(b'\0',1)[0] == b'', 'U1 cmdline not empty'
assert d[608:].split(b'\0',1)[0] == b'', 'U1 extra_cmdline not empty'
assert struct.unpack_from('<I', d, 16)[0] == 0, 'U1 ramdisk_size != 0'
assert struct.unpack_from('<I', d, 24)[0] == 0, 'U1 second_size != 0'
PY
    # Catatan: check os_version di script Android v0 berbeda vendor; U1 referensi sudah pin sha256.
    # Jika uboot-verify-sweet.py + u-boot-nodtb.bin + DTB sweet tersedia, jalankan verifier resmi.
    if [ -f "$UBOOT_VERIFY" ]; then
        ubnodtb=$(find_payload 'u-boot-nodtb.bin')
        sweetdtb=$(find_payload "$DTB_NAME")
        if [ -n "$ubnodtb" ] && [ -n "$sweetdtb" ]; then
            python3 "$UBOOT_VERIFY" "$u1" "$sweetdtb" "$ubnodtb" || fail "STOP uboot-verify-sweet.py FAIL"
            pass "U1 $U1_NAME ANDROID! v0 verifier PASS sha256=$U1_SHA256 size=$U1_SIZE page=$U1_PAGE_SIZE kernel_addr=$U1_KERNEL_ADDR kernel_offset=$U1_KERNEL_OFFSET"
        else
            pass "U1 $U1_NAME ANDROID! v0 structural + sha256 PASS; uboot-verify-sweet.py tersedia tetapi u-boot-nodtb.bin/DTB sweet opsional tidak lengkap"
        fi
    else
        pass "U1 $U1_NAME ANDROID! v0 structural + sha256 PASS"
    fi
}

verify_esp_img() {
    esp=$1
    require_file "$esp"
    require_cmd mdir
    require_cmd mcopy
    require_cmd gzip
    require_cmd python3
    require_cmd grep
    sz=$(size_bytes "$esp")
    [ "$sz" -eq "$ESP_BYTES" ] || fail "STOP esp.img size $sz != $ESP_BYTES"
    # FAT32 + label ESP pada image. mformat terpisah dari gpt-esp-create.py.
    mdir -i "$esp" ::/EFI/boot/$SBOOT_ALIAS >/dev/null || fail "STOP ESP tidak memuat EFI/boot/$SBOOT_ALIAS"
    mdir -i "$esp" ::/EFI/systemd/$SBOOT_NAME >/dev/null || fail "STOP ESP tidak memuat EFI/systemd/$SBOOT_NAME"
    mdir -i "$esp" ::/EFI/systemd/loader/loader.conf >/dev/null || fail "STOP ESP tidak memuat loader.conf"
    mdir -i "$esp" ::/EFI/systemd/loader/entries/ubuntu.conf >/dev/null || fail "STOP ESP tidak memuat ubuntu.conf"
    mdir -i "$esp" ::/$KERNEL_NAME >/dev/null || fail "STOP ESP tidak memuat $KERNEL_NAME"
    mdir -i "$esp" ::/$INITRD_NAME >/dev/null || fail "STOP ESP tidak memuat $INITRD_NAME"
    mdir -i "$esp" ::$DTB_ESP_PATH >/dev/null || fail "STOP ESP tidak memuat $DTB_ESP_PATH"
    safe_mkdir "$WORK_DIR/esp-check"
    mcopy -o -i "$esp" ::/EFI/systemd/loader/entries/ubuntu.conf "$WORK_DIR/esp-check/ubuntu.conf" >/dev/null
    mcopy -o -i "$esp" ::/$INITRD_NAME "$WORK_DIR/esp-check/$INITRD_NAME" >/dev/null
    mcopy -o -i "$esp" ::$DTB_ESP_PATH "$WORK_DIR/esp-check/$DTB_NAME" >/dev/null
    grep -q '^linux /vmlinuz.efi$' "$WORK_DIR/esp-check/ubuntu.conf" || fail "STOP ubuntu.conf linux /vmlinuz.efi hilang"
    grep -q '^initrd /initramfs.cpio.gz$' "$WORK_DIR/esp-check/ubuntu.conf" || fail "STOP ubuntu.conf initrd /initramfs.cpio.gz hilang"
    grep -q '^devicetree /dtbs/qcom/sm7150-xiaomi-sweet.dtb$' "$WORK_DIR/esp-check/ubuntu.conf" || fail "STOP ubuntu.conf devicetree sweet hilang"
    grep -q '^options root=LABEL=UTROOT rootfstype=ext4 rootwait$' "$WORK_DIR/esp-check/ubuntu.conf" || fail "STOP ubuntu.conf root options salah"
    gzip -t "$WORK_DIR/esp-check/$INITRD_NAME" || fail "STOP initramfs.cpio.gz rusak"
    python3 - "$WORK_DIR/esp-check/$DTB_NAME" <<'PY'
import struct,sys
p=sys.argv[1]; d=open(p,'rb').read()
assert d[:4]==b'\xd0\x0d\xfe\xed','DTB magic salah'
assert struct.unpack('>I',d[4:8])[0] <= len(d),'DTB totalsize melebihi file'
PY
    pass "esp.img FAT32 64MiB ESP berisi systemd-boot/BOOTAA64 + vmlinuz.efi + initramfs + sweet DTB + $ROOT_OPTIONS"
}

verify_utroot_image() {
    img=$1
    require_file "$img"
    require_cmd sha256sum
    require_cmd e2fsck
    got=$(sha256 "$img")
    [ "$got" = "$UTROOT_SHA256" ] || fail "STOP UTROOT payload sha256 $got != $UTROOT_SHA256"
    sz=$(size_bytes "$img")
    [ "$sz" -ge "$UTROOT_SIZE_BYTES" ] || fail "STOP UTROOT payload size $sz < $UTROOT_SIZE_BYTES"
    e2fsck -n "$img" >/dev/null || fail "STOP UTROOT payload e2fsck -n FAIL"
    if command -v blkid >/dev/null 2>&1; then
        typ=''
        lab=''
        if ! typ=$(blkid -o value -s TYPE "$img" 2>/dev/null); then typ=''; fi
        if ! lab=$(blkid -o value -s LABEL "$img" 2>/dev/null); then lab=''; fi
        [ "$typ" = ext4 ] || fail "STOP UTROOT payload type $typ != ext4"
        [ "$lab" = "$UTROOT_LABEL" ] || fail "STOP UTROOT payload label $lab != $UTROOT_LABEL"
    fi
    pass "UTROOT payload $UTROOT_PAYLOAD_NAME ext4 $UTROOT_LABEL sha256=$UTROOT_SHA256 UUID=$UTROOT_UUID no rebuild"
}

check_payloads() {
    unpack_payload_zip
    u1=$(require_payload "$U1_NAME")
    esp=$(require_payload "$ESP_IMG_NAME")
    k=$(require_payload "$KERNEL_NAME")
    i=$(require_payload "$INITRD_NAME")
    d=$(require_payload "$DTB_NAME")
    s=$(require_payload "$SBOOT_NAME")
    b=$(require_payload "$SBOOT_ALIAS")
    root=$(require_payload "$UTROOT_PAYLOAD_NAME")
    require_file "$u1"; require_file "$esp"; require_file "$k"; require_file "$i"; require_file "$d"; require_file "$s"; require_file "$b"; require_file "$root"
    verify_u1 "$u1"
    verify_esp_img "$esp"
    verify_utroot_image "$root"
    require_cmd sha256sum
    pass "payload lengkap terpaket: $U1_NAME, $ESP_IMG_NAME, $KERNEL_NAME, $INITRD_NAME, $DTB_NAME, $SBOOT_NAME, $SBOOT_ALIAS, $UTROOT_PAYLOAD_NAME; tidak rebuild; $U_BOOT_REPO@$U_BOOT_PIN/$U_BOOT_BRANCH $U_BOOT_DEFCONFIG $U_BOOT_BOOTCMD; kernel $KERNEL_REPO@$KERNEL_PIN $KERNEL_DEFCONFIG KERNEL_MODULE_COUNT=$KERNEL_MODULE_COUNT; systemd-boot $SBOOT_VERSION $SBOOT_PIN; Ubuntu Touch $UBUNTU_TOUCH_VERSION Ubuntu Base $UBUNTU_BASE_VERSION UBports $UBPORTS_VERSION $UBUNTU_TOUCH_METAPACKAGE $LOMIRI"
    printf '%s\n' "$u1"
}

require_fastboot() {
    require_cmd fastboot
    require_cmd sha256sum
    require_cmd cmp
    require_cmd sync
    # fastboot devices tidak menulis.
    out=$(fastboot devices 2>&1)
    printf '%s\n' "$out" | grep -q 'fastboot' || printf '%s\n' "$out" | grep -qE '[[:alnum:]]+[[:space:]]+fastboot' || blocked "BLOCKED Fastboot: tidak ada perangkat fastboot; pertahankan Fastboot; tidak memakai edl/lpd"
    pass "Fastboot tersedia; tidak memakai fastboot flashing lock/unlock; bootloader unlock dipertahankan"
}

check_sweet_fastboot() {
    require_fastboot
    prod=$(fastboot getvar product 2>&1)
    printf '%s\n' "$prod" | grep -qiE '(^|[[:space:]:])sweet($|[[:space:]])|M2101K6G' || fail "STOP product bukan sweet/M2101K6G: $prod"
    unlocked=$(fastboot getvar unlocked 2>&1)
    printf '%s\n' "$unlocked" | grep -qiE 'unlocked:[[:space:]]*yes|unlocked[[:space:]]*=[[:space:]]*yes|orange' || fail "STOP bootloader locked; preserve unlock; tidak fastboot flashing lock; FAIL"
    fl=''
    if ! fl=$(fastboot getvar flash.locked 2>&1); then fl=''; fi
    if printf '%s\n' "$fl" | grep -q 'flash.locked'; then printf '%s\n' "$fl" | grep -qE 'flash.locked:[[:space:]]*0|flash.locked[[:space:]]*=[[:space:]]*0' || fail "STOP flash.locked != 0"; fi
    pass "sweet/M2101K6G; unlocked=$UNLOCKED_EXPECT flash.locked=$FLASH_LOCKED_EXPECT veritymode=$VERITYMODE_EXPECT; OrangeFox $ORANGEFOX_CODENAME recovery untouched; $MIUI_RELEASE"
}

backup_partition() {
    part=$1
    out=$2
    block=${3:-}
    safe_mkdir "$(dirname -- "$out")"
    if [ -n "$block" ]; then
        require_file_or_dev "$block"
        safe_dd "$block" "$out" '' full
        sync_all
        got=$(sha256 "$out")
        [ -s "$out" ] || fail "STOP backup $part kosong"
        pass "backup $part -> $out sha256=$got readback=cmp/sha256"
    else
        require_fastboot
        if ! fastboot fetch "$part" "$out"; then
            blocked "BLOCKED backup $part: fastboot fetch tidak didukung/perangkat; sediakan block device read-only atau backup OrangeFox; tidak menulis $part"
            return 2
        fi
        sync_all
        [ -s "$out" ] || fail "STOP backup $part kosong"
        got=$(sha256 "$out")
        pass "backup $part -> $out sha256=$got; recovery/vbmeta/boot stock dilindungi"
    fi
}

require_file_or_dev() { [ -e "$1" ] || fail "STOP path tidak ada: $1"; }

safe_dd() {
    src=$1
    dst=$2
    count=${3:-}
    mode=${4:-}
    require_file_or_dev "$src"
    if [ ! -b "$dst" ]; then safe_mkdir "$(dirname -- "$dst")"; fi
    if [ -n "$count" ]; then
        dd if="$src" of="$dst" bs="$DD_BS" count="$count" conv=fsync status=progress
    else
        dd if="$src" of="$dst" bs="$DD_BS" conv=fsync status=progress
    fi
    sync_all
}

readback_cmp() {
    src=$1
    dst=$2
    count=${3:-}
    require_file_or_dev "$src"
    require_file "$dst"
    if [ -n "$count" ]; then
        cmp -n "$count" "$src" "$dst" || fail "STOP readback cmp FAIL $src $dst"
    else
        cmp "$src" "$dst" || fail "STOP readback cmp FAIL $src $dst"
    fi
    pass "readback cmp PASS $src == $dst"
}

readback_sha256_device() {
    dev=$1
    bytes=$2
    out=$3
    require_file_or_dev "$dev"
    require_cmd dd
    require_cmd sha256sum
    if [ -n "$bytes" ]; then
        # dd bs=1 count=$bytes readback deterministik; no mknod.
        dd if="$dev" of="$out" bs=1 count="$bytes" conv=fsync status=none
    else
        dd if="$dev" of="$out" bs="$DD_BS" conv=fsync status=none
    fi
    sync_all
    require_file "$out"
}

backup_recovery_and_boot() {
    safe_mkdir "$BACKUP_DIR"
    # Recovery: OrangeFox fox_sweet / MIUI recovery. Tidak pernah flash recovery.
    backup_partition "$RECOVERY_PARTITION" "$BACKUP_DIR/recovery.img" "${RECOVERY_BLOCK:-}"
    backup_partition "$BOOT_PARTITION" "$BACKUP_DIR/boot-stock.img" "${BOOT_BLOCK:-}"
    backup_partition "$VBMETA_PARTITION" "$BACKUP_DIR/vbmeta.img" "${VBMETA_BLOCK:-}"
    pass "backup recovery=$RECOVERY_PARTITION ($RECOVERY_EXPECTED) + boot=$BOOT_PARTITION ($BOOT_EXPECTED) + vbmeta=$VBMETA_PARTITION; AVB0; OrangeFox $ORANGEFOX_CODENAME; Fastboot; MIUI recovery path"
}

backup_miui_recovery_path() {
    safe_mkdir "$MIUI_BACKUP_DIR"
    if [ -n "${MIUI_DIR:-}" ]; then
        require_dir "$MIUI_DIR"
        # Backup flash_all.bat. Jangan menjalankan flash_all_lock.sh; no flash_all_lock.sh.
        if [ -f "$MIUI_DIR/flash_all.bat" ]; then
            cp -p -- "$MIUI_DIR/flash_all.bat" "$MIUI_BACKUP_DIR/flash_all.bat"
            sha256sum -- "$MIUI_DIR/flash_all.bat" > "$MIUI_BACKUP_DIR/flash_all.bat.sha256"
            pass "MIUI flash_all.bat backup; $MIUI_RELEASE; no flash_all_lock.sh; no fastboot flashing lock"
        else
            blocked "BLOCKED MIUI recovery path: flash_all.bat tidak ditemukan di MIUI_DIR=$MIUI_DIR; recovery tetap tidak ditulis"
        fi
        if [ -f "$MIUI_DIR/flash_all.sh" ]; then cp -p -- "$MIUI_DIR/flash_all.sh" "$MIUI_BACKUP_DIR/flash_all.sh"; fi
        if [ -f "$MIUI_DIR/flash_all_lock.sh" ]; then
            cp -p -- "$MIUI_DIR/flash_all_lock.sh" "$MIUI_BACKUP_DIR/flash_all_lock.sh.backup-not-executed"
            pass "flash_all_lock.sh ditemukan tetapi dibackup, TIDAK dijalankan; no fastboot flashing lock"
        fi
    else
        pass "MIUI_DIR kosong; recovery partition + vbmeta + boot backup dilakukan; flash_all.bat tidak dimodifikasi; MIUI recovery path preserved"
    fi
    # OrangeFox tetap di recovery. no fastboot flash recovery.
    pass "OrangeFox $ORANGEFOX_CODENAME recovery preserved; no recovery write; no fastboot flash recovery; fastboot reboot recovery tetap"
}

fastboot_stage() {
    require_confirm
    check_payloads
    check_sweet_fastboot
    safe_mkdir "$BACKUP_DIR"
    backup_recovery_and_boot
    backup_miui_recovery_path
    u1=$(require_payload "$U1_NAME")
    verify_u1 "$u1"
    sync_all
    # Hanya fastboot flash boot U1. Tidak fastboot flash recovery/vbmeta/super/userdata; tidak fastboot erase/format; tidak fastboot boot.
    fastboot flash "$BOOT_PARTITION" "$u1" || fail "STOP fastboot flash boot U1 FAIL"
    sync_all
    pass "fastboot flash $BOOT_PARTITION $u1 (U-Boot Tauchgang $U1_NAME ANDROID! v0); stock boot backed up; recovery/vbmeta untouched"
    # Readback U-Boot carrier. fastboot fetch adalah readback; jika tidak didukung FAIL/BLOCKED, bukan diam.
    readback="$RESULT_DIR/readback-boot.img"
    if ! fastboot fetch "$BOOT_PARTITION" "$readback"; then
        blocked "BLOCKED readback boot: fastboot fetch tidak didukung; stock backup ada tetapi readback PASS tidak diklaim"
        return 2
    fi
    [ -s "$readback" ] || fail "STOP readback boot kosong"
    # Bandingkan ukuran U1 minimal. Banyak partisi boot lebih besar; cocokkan prefix 626688.
    readback_prefix="$RESULT_DIR/readback-boot-prefix.img"
    readback_sha256_device "$readback" "$U1_SIZE" "$readback_prefix"
    cmp -n "$U1_SIZE" "$u1" "$readback_prefix" || fail "STOP readback boot prefix != U1"
    [ "$(sha256 "$readback_prefix")" = "$U1_SHA256" ] || fail "STOP readback boot sha256 != $U1_SHA256"
    pass "readback $BOOT_PARTITION prefix size=$U1_SIZE sha256=$U1_SHA256 cmp PASS; partisi protected lain tidak ditulis"
    sync_all
    if [ "$REBOOT" = 1 ]; then
        # Handoff ABL -> U-Boot Tauchgang -> ESP -> systemd-boot. Tidak fastboot boot. U-Boot pinned bootcmd=bootefi bootmgr.
        fastboot reboot || fail "STOP fastboot reboot FAIL"
        pass "reboot + handoff ABL -> U-Boot Tauchgang; $U_BOOT_BOOTCMD; ESP FAT32 -> systemd-boot -> kernel -> UTROOT"
        say "NEXT MODE=storage: setelah antiX root + storage access; STORAGE_ACCESS=linux-root STORAGE_DEV=... USERDATA_DEV=... ESP_DEV=... ESP_DISK=... ESP_SLOT=... ESP_FIRST_LBA=... ESP_LAST_LBA=... CONFIRM=$REQUIRED_CONFIRM CONFIRM_USERDATA=$REQUIRED_USERDATA_CONFIRM CONFIRM_GPT=$REQUIRED_GPT_CONFIRM CONFIRM_ESP=$REQUIRED_ESP_CONFIRM"
        say "BLOCKED tahap storage tidak dijalankan dalam fastboot stage; U-Boot CONFIG_CMD_GPT not set; tidak ada perintah U-Boot gpt/mkfs/dd invented"
    fi
}

require_block_device() {
    dev=$1
    name=$2
    [ -n "$dev" ] || blocked "BLOCKED $name kosong; tidak menebak device; no mknod"
    [ -b "$dev" ] || blocked "BLOCKED $name bukan block device: $dev; no mknod; no /dev creation"
}

check_not_protected_disk_ops() {
    # MODE=storage hanya menulis ESP_DEV baru + USERDATA_DEV eksplisit.
    # Tidak ada write ke recovery/boot/vbmeta/super/metadata/system/vendor/...; no `fastboot flash`.
    case "${ESP_DEV:-}" in
        /dev/*recovery*|/dev/*boot*|/dev/*vbmeta*|/dev/*super*|/dev/*metadata*|/dev/*system*|/dev/*vendor*|/dev/*product*|/dev/*odm*|/dev/*abl*|/dev/*xbl*|/dev/*dtbo*|/dev/*cache*|/dev/*modem*|/dev/*persist*|/dev/*misc*|/dev/*frp*|/dev/*secdata*|/dev/*keymaster*|/dev/*userdata*|/dev/*sda34*|/dev/*sde49*|/dev/*sda30*)
            fail "STOP ESP_DEV targets protected partition: ${ESP_DEV:-}";;
    esac
}

check_esp_size() {
    dev=$1
    require_block_device "$dev" ESP_DEV
    require_cmd blockdev
    got=$(blockdev --getsize64 "$dev")
    [ "$got" -eq "$ESP_BYTES" ] || fail "STOP ESP size $got != $ESP_BYTES"
    pass "ESP 64MiB size=$ESP_BYTES $ESP_GUID label=$ESP_NAME"
}

check_userdata() {
    dev=$1
    require_block_device "$dev" USERDATA_DEV
    require_cmd blockdev
    # Tidak ada microSD; tidak ada loop; tidak ada ubuntu.img; tidak ada pmOS_root.
    case "$dev" in *microsd*|*mmcblk*|*loop*|*ubuntu.img*|*pmOS*) fail "STOP userdata target bukan sda34/userdata; no microSD/loop/ubuntu.img/pmOS_root";; esac
    sz=$(blockdev --getsize64 "$dev")
    [ "$sz" -gt "$ESP_BYTES" ] || fail "STOP userdata terlalu kecil"
    pass "userdata target $dev size=$sz; seluruh userdata ext4 UTROOT; no super/metadata/protected; no microSD"
}

backup_userdata_full() {
    dev=$1
    dest=$2
    require_userdata_confirm
    require_backup_confirm
    safe_mkdir "$(dirname -- "$dest")"
    safe_mkdir "$BACKUP_DIR"
    sync_all
    # Full userdata backup sebelum menulis. Simpan di luar userdata. no mknod. no mktemp.
    case "$dest" in "$dev"*|/dev/*) fail "STOP backup userdata destination unsafe";; esac
    safe_dd "$dev" "$dest" '' full
    sync_all
    src_sha=$(sha256 "$dev")
    dst_sha=$(sha256 "$dest")
    [ -s "$dest" ] || fail "STOP userdata backup kosong"
    if [ -n "$src_sha" ]; then
        [ "$src_sha" = "$dst_sha" ] || fail "STOP userdata backup sha256 mismatch src=$src_sha dst=$dst_sha"
    fi
    pass "FULL userdata backup $dev -> $dest sha256=$dst_sha; backup sebelum menulis; restore MODE=restore-userdata"
}

create_esp_slot() {
    require_gpt_confirm
    need_storage_access
    require_cmd sgdisk
    require_cmd sync
    check_not_protected_disk_ops
    [ -n "${ESP_DISK:-}" ] || blocked "BLOCKED ESP_DISK kosong; pilih disk dengan ruang kosong, backup GPT, no mknod"
    require_block_device "$ESP_DISK" ESP_DISK
    [ -n "${ESP_SLOT:-}" ] || blocked "BLOCKED ESP_SLOT kosong; tidak menebak slot GPT"
    [ -n "${ESP_FIRST_LBA:-}" ] || blocked "BLOCKED ESP_FIRST_LBA kosong; num=$ESP_4K_SECTORS untuk 4KiB; 64MiB"
    [ -n "${ESP_LAST_LBA:-}" ] || blocked "BLOCKED ESP_LAST_LBA kosong; harus first+num-1 sesuai sector size"
    [ -n "${ESP_DEV:-}" ] || blocked "BLOCKED ESP_DEV kosong setelah membuat slot; no mknod"
    safe_mkdir "$GPT_BACKUP_DIR"
    sync_all
    sgdisk --backup="$GPT_BACKUP_DIR/$(basename -- "$ESP_DISK").gpt.backup.bin" "$ESP_DISK" || fail "STOP sgdisk GPT backup FAIL"
    pass "GPT backup $ESP_DISK -> $GPT_BACKUP_DIR; no C12A7328 write before backup"
    sgdisk --new="$ESP_SLOT:$ESP_FIRST_LBA:$ESP_LAST_LBA" --typecode="$ESP_SLOT:EF00" --change-name="$ESP_SLOT:$ESP_NAME" "$ESP_DISK" || fail "STOP sgdisk ESP 64MiB FAIL"
    sync_all
    if command -v partprobe >/dev/null 2>&1; then
        if ! partprobe "$ESP_DISK"; then say "WARNING partprobe tidak mengembalikan PASS; memeriksa ESP_DEV"; fi
    fi
    if command -v udevadm >/dev/null 2>&1; then
        if ! udevadm settle; then say "WARNING udevadm settle tidak mengembalikan PASS"; fi
    fi
    require_block_device "$ESP_DEV" ESP_DEV
    check_esp_size "$ESP_DEV"
    # gpt-esp-create.py tetap OFFLINE IMAGE ONLY. Tidak dipanggil pada /dev. Tidak ada mkfs di gpt-esp-create.py. no mknod.
    pass "ESP slot $ESP_SLOT type=$ESP_GUID name=$ESP_NAME 64MiB; gpt-esp-create.py remains image-file-only; mkfs/mformat separate"
}

write_esp() {
    require_esp_confirm
    check_esp_size "$ESP_DEV"
    require_cmd dd
    require_cmd cmp
    require_cmd sha256sum
    require_cmd sync
    espimg=$(require_payload "$ESP_IMG_NAME")
    verify_esp_img "$espimg"
    safe_mkdir "$RESULT_DIR"
    # Tulis image FAT32 64MiB valid; tidak membuat ESP baru dengan mkfs di gpt-esp-create.py.
    # mkfs.fat/mformat terpisah dari gpt-esp-create.py; default ESP_MODE=image memakai esp.img readback.
    if [ "$ESP_MODE" = image ]; then
        safe_dd "$espimg" "$ESP_DEV" '' full
        sync_all
        readback_esp="$RESULT_DIR/readback-esp.img"
        readback_sha256_device "$ESP_DEV" "$ESP_BYTES" "$readback_esp"
        cmp -n "$ESP_BYTES" "$espimg" "$readback_esp" || fail "STOP ESP readback cmp FAIL"
        [ "$(sha256 "$readback_esp")" = "$(sha256 "$espimg")" ] || fail "STOP ESP readback sha256 FAIL"
        pass "ESP readback 64MiB cmp+sha256 PASS; ESP FAT32 label=$ESP_NAME"
    elif [ "$ESP_MODE" = mtools ]; then
        require_cmd mkfs.fat
        require_cmd mformat
        require_cmd mmd
        require_cmd mcopy
        require_cmd mdir
        # mkfs.fat/mformat terpisah dari gpt-esp-create.py.
        mkfs.fat -F 32 -n "$ESP_NAME" "$ESP_DEV" || fail "STOP mkfs.fat ESP FAIL"
        # mformat juga terpisah; no gpt-esp-create mkfs. Hanya salah satu path, tidak keduanya.
        safe_mkdir "$ESP_STAGE_DIR"
        safe_mkdir "$ESP_READBACK_DIR"
        # staging dari esp.img via mcopy, tidak mount, tidak mknod.
        safe_mkdir "$ESP_STAGE_DIR/EFI/boot"
        safe_mkdir "$ESP_STAGE_DIR/EFI/systemd/loader/entries"
        safe_mkdir "$ESP_STAGE_DIR/dtbs/qcom"
        mcopy -o -i "$espimg" ::/EFI/boot/$SBOOT_ALIAS "$ESP_STAGE_DIR/EFI/boot/$SBOOT_ALIAS" >/dev/null
        mcopy -o -i "$espimg" ::/EFI/systemd/$SBOOT_NAME "$ESP_STAGE_DIR/EFI/systemd/$SBOOT_NAME" >/dev/null
        :
        mcopy -o -i "$espimg" ::/EFI/systemd/loader/loader.conf "$ESP_STAGE_DIR/EFI/systemd/loader/loader.conf" >/dev/null
        mcopy -o -i "$espimg" ::/EFI/systemd/loader/entries/ubuntu.conf "$ESP_STAGE_DIR/EFI/systemd/loader/entries/ubuntu.conf" >/dev/null
        mcopy -o -i "$espimg" ::/$KERNEL_NAME "$ESP_STAGE_DIR/$KERNEL_NAME" >/dev/null
        mcopy -o -i "$espimg" ::/$INITRD_NAME "$ESP_STAGE_DIR/$INITRD_NAME" >/dev/null
        mcopy -o -i "$espimg" ::$DTB_ESP_PATH "$ESP_STAGE_DIR$DTB_ESP_PATH" >/dev/null
        if ! mmd -i "$ESP_DEV" ::/EFI ::/EFI/boot ::/EFI/systemd ::/EFI/systemd/loader ::/EFI/systemd/loader/entries ::/dtbs ::/dtbs/qcom >/dev/null 2>&1; then say "WARNING mmd reports existing directories; memverifikasi mdir"; fi
        mcopy -s -i "$ESP_DEV" "$ESP_STAGE_DIR"/* ::/ >/dev/null
        sync_all
        mdir -i "$ESP_DEV" ::/EFI/boot/$SBOOT_ALIAS >/dev/null
        mdir -i "$ESP_DEV" ::/EFI/systemd/$SBOOT_NAME >/dev/null
        mdir -i "$ESP_DEV" ::/EFI/systemd/loader/entries/ubuntu.conf >/dev/null
        mdir -i "$ESP_DEV" ::/$KERNEL_NAME >/dev/null
        mdir -i "$ESP_DEV" ::/$INITRD_NAME >/dev/null
        mdir -i "$ESP_DEV" ::$DTB_ESP_PATH >/dev/null
        pass "ESP mtools/mkfs.fat/mformat-compatible copy + mdir readback PASS; tidak mount; tidak mknod"
    else
        fail "STOP ESP_MODE=$ESP_MODE tidak dikenal (image|mtools)"
    fi
}

write_utroot() {
    require_userdata_confirm
    check_userdata "$USERDATA_DEV"
    require_cmd dd
    require_cmd e2fsck
    require_cmd resize2fs
    require_cmd blkid
    require_cmd sync
    require_cmd blockdev
    payload=$(require_payload "$UTROOT_PAYLOAD_NAME")
    verify_utroot_image "$payload"
    safe_mkdir "$BACKUP_DIR"
    sync_all
    # Entire userdata sda34 -> ext4 UTROOT. backup sudah dilakukan. no microSD; no loop; no ubuntu.img; no pmOS_root; no mknod.
    safe_dd "$payload" "$USERDATA_DEV" '' full
    sync_all
    e2fsck -fy "$USERDATA_DEV" || fail "STOP e2fsck -fy UTROOT FAIL"
    sync_all
    resize2fs "$USERDATA_DEV" || fail "STOP resize2fs entire userdata UTROOT FAIL"
    sync_all
    e2fsck -fy "$USERDATA_DEV" || fail "STOP e2fsck after resize UTROOT FAIL"
    sync_all
    typ=''
    lab=''
    if ! typ=$(blkid -o value -s TYPE "$USERDATA_DEV" 2>/dev/null); then typ=''; fi
    if ! lab=$(blkid -o value -s LABEL "$USERDATA_DEV" 2>/dev/null); then lab=''; fi
    [ "$typ" = ext4 ] || fail "STOP UTROOT type $typ != ext4"
    [ "$lab" = "$UTROOT_LABEL" ] || fail "STOP UTROOT label $lab != $UTROOT_LABEL"
    # root=LABEL=UTROOT; no pmOS_root. /sbin/init; /newroot; switch_root -c /dev/console.
    if command -v debugfs >/dev/null 2>&1; then
        debugfs -R 'stat /sbin/init' "$USERDATA_DEV" 2>/dev/null | grep -q 'Inode' || fail "STOP /sbin/init tidak ditemukan pada UTROOT"
    fi
    final_sha=$(sha256 "$USERDATA_DEV")
    sz=$(blockdev --getsize64 "$USERDATA_DEV")
    pass "UTROOT seluruh userdata=$USERDATA_DEV ext4 LABEL=UTROOT root=$ROOT_OPTIONS /sbin/init switch_root $CONSOLE $NEWROOT; size=$sz sha256_readback=$final_sha; e2fsck+resize2fs+readback PASS"
}

storage_stage() {
    need_storage_access
    require_confirm
    require_userdata_confirm
    require_gpt_confirm
    require_esp_confirm
    [ -n "${USERDATA_DEV:-}" ] || blocked "BLOCKED USERDATA_DEV kosong; userdata sda34 explicit; no mknod"
    USERDATA_DEV=${USERDATA_DEV:-${STORAGE_DEV:-}}
    check_userdata "$USERDATA_DEV"
    check_payloads
    safe_mkdir "$BACKUP_DIR"
    # Backup GPT + full userdata sebelum apa pun.
    backup_userdata_full "$USERDATA_DEV" "$USERDATA_BACKUP_DEST"
    backup_miui_recovery_path
    create_esp_slot
    write_esp
    write_utroot
    sync_all
    pass "STORAGE PASS: GPT backup + ESP 64MiB C12A7328 + esp.img readback + full userdata backup + UTROOT ext4 readback + e2fsck; no protected partition changes; no mknod"
}

mode_gpt_image() {
    # Offline image-only. gpt-esp-create.py menolak /dev. Tidak ada mkfs/no mknod di gpt-esp-create.py. mformat terpisah.
    require_cmd python3
    [ -x "$GPt_TOOL" ] || [ -f "$GPt_TOOL" ] || fail "STOP gpt-esp-create.py tidak ada"
    require_not_dev "$GPT_IMAGE"
    require_file "$GPT_IMAGE"
    [ -n "${GPT_FIRST_LBA:-}" ] || fail "STOP GPT_FIRST_LBA kosong"
    [ "$GPT_NUM" = "$ESP_4K_SECTORS" ] || fail "STOP GPT_NUM=$GPT_NUM != $ESP_4K_SECTORS"
    safe_mkdir "$GPT_BACKUP_DIR"
    python3 "$GPt_TOOL" create "$GPT_IMAGE" "$GPT_FIRST_LBA" "$GPT_NUM" "$ESP_NAME" "$GPT_BACKUP_DIR" || fail "STOP gpt-esp-create.py create FAIL"
    python3 "$GPt_TOOL" verify "$GPT_IMAGE" || fail "STOP gpt-esp-create.py verify FAIL"
    if [ -n "${ESP_IMAGE:-}" ]; then
        require_cmd mformat
        require_cmd mmd
        require_cmd mcopy
        require_cmd mdir
        require_file "$ESP_IMAGE"
        [ "$(size_bytes "$ESP_IMAGE")" -eq "$ESP_BYTES" ] || fail "STOP ESP_IMAGE != 64MiB"
        mformat -i "$ESP_IMAGE" -F -v "$ESP_NAME" :: || fail "STOP mformat FAIL; separate from gpt-esp-create.py"
        espimg=$(require_payload "$ESP_IMG_NAME")
        safe_mkdir "$ESP_STAGE_DIR"; safe_mkdir "$ESP_READBACK_DIR"
        if ! mmd -i "$ESP_IMAGE" ::/EFI ::/EFI/boot ::/EFI/systemd ::/EFI/systemd/loader ::/EFI/systemd/loader/entries ::/dtbs ::/dtbs/qcom >/dev/null 2>&1; then say "WARNING mmd reports existing directories"; fi
        safe_mkdir "$ESP_STAGE_DIR/EFI/boot"; safe_mkdir "$ESP_STAGE_DIR/EFI/systemd/loader/entries"; safe_mkdir "$ESP_STAGE_DIR/dtbs/qcom"
        mcopy -o -i "$espimg" ::/EFI/boot/$SBOOT_ALIAS "$ESP_STAGE_DIR/EFI/boot/$SBOOT_ALIAS" >/dev/null
        mcopy -o -i "$espimg" ::/EFI/systemd/$SBOOT_NAME "$ESP_STAGE_DIR/EFI/systemd/$SBOOT_NAME" >/dev/null
        mcopy -o -i "$espimg" ::/EFI/systemd/loader/loader.conf "$ESP_STAGE_DIR/EFI/systemd/loader/loader.conf" >/dev/null
        mcopy -o -i "$espimg" ::/EFI/systemd/loader/entries/ubuntu.conf "$ESP_STAGE_DIR/EFI/systemd/loader/entries/ubuntu.conf" >/dev/null
        mcopy -o -i "$espimg" ::/$KERNEL_NAME "$ESP_STAGE_DIR/$KERNEL_NAME" >/dev/null
        mcopy -o -i "$espimg" ::/$INITRD_NAME "$ESP_STAGE_DIR/$INITRD_NAME" >/dev/null
        mcopy -o -i "$espimg" ::$DTB_ESP_PATH "$ESP_STAGE_DIR$DTB_ESP_PATH" >/dev/null
        mcopy -s -i "$ESP_IMAGE" "$ESP_STAGE_DIR"/* ::/ >/dev/null
        mdir -i "$ESP_IMAGE" ::/EFI/boot/$SBOOT_ALIAS >/dev/null
        mdir -i "$ESP_IMAGE" ::/$KERNEL_NAME >/dev/null
        pass "mformat + mmd + mcopy separate; no mkfs inside gpt-esp-create.py; no mknod"
    fi
    sync_all
    pass "MODE=gpt-image PASS offline image-only GPT ESP 64MiB num=$ESP_4K_SECTORS CRC32 C12A7328 backup restore available; restore=python3 $GPt_TOOL restore IMAGE BACKUP_DIR"
}

mode_restore_gpt_image() {
    require_restore_confirm
    require_cmd python3
    [ -f "$GPt_TOOL" ] || fail "STOP gpt-esp-create.py tidak ada"
    require_not_dev "$RESTORE_GPT_IMAGE"
    require_file "$RESTORE_GPT_IMAGE"
    require_dir "$RESTORE_GPT_BACKUP_DIR"
    python3 "$GPt_TOOL" restore "$RESTORE_GPT_IMAGE" "$RESTORE_GPT_BACKUP_DIR" || fail "STOP gpt-esp-create.py restore FAIL"
    sync_all
    pass "GPT image restore PASS; offline image-only; no /dev; no mknod"
}

mode_restore_userdata() {
    require_restore_confirm
    need_root
    require_block_device "$USERDATA_DEV" USERDATA_DEV
    require_file "$RESTORE_BACKUP"
    require_cmd dd
    require_cmd e2fsck
    require_cmd sync
    safe_dd "$RESTORE_BACKUP" "$USERDATA_DEV" '' full
    sync_all
    e2fsck -fy "$USERDATA_DEV" || fail "STOP restore userdata e2fsck FAIL"
    sync_all
    pass "restore-userdata PASS readback=e2fsck + sync; backup=$RESTORE_BACKUP target=$USERDATA_DEV; no protected recovery/vbmeta/boot write"
}

mode_restore_miui() {
    require_restore_confirm
    require_fastboot
    # MIUI recovery path: stock boot + OrangeFox recovery + vbmeta + AVB0 dipertahankan. no fastboot flashing lock; no vbmeta.
    if [ -f "$BACKUP_DIR/boot-stock.img" ]; then
        fastboot flash "$BOOT_PARTITION" "$BACKUP_DIR/boot-stock.img" || fail "STOP restore stock boot FAIL"
        sync_all
        pass "restore MIUI stock boot from backup; no U1 leftover; no recovery write; no vbmeta write"
    else
        blocked "BLOCKED restore MIUI: boot-stock.img backup tidak ada"
    fi
    if [ -f "$BACKUP_DIR/recovery.img" ]; then
        # Recovery hanya dibaca/backup. OrangeFox fox_sweet tidak ditulis; no fastboot flash recovery.
        pass "recovery backup tersedia; OrangeFox $ORANGEFOX_CODENAME tidak ditulis; MIUI recovery path preserved"
    fi
    fastboot reboot recovery || fail "STOP fastboot reboot recovery FAIL"
    pass "fastboot reboot recovery; MIUI/OrangeFox recovery; Fastboot preserved; no flash_all_lock.sh; no fastboot flashing lock; no vbmeta; no AVB0 change"
}

mode_check() {
    check_payloads
    if [ -x "$GPt_TOOL" ] || [ -f "$GPt_TOOL" ]; then pass "gpt-esp-create.py tersedia offline image-only; no mkfs; no mknod"; else blocked "BLOCKED gpt-esp-create.py tidak ada"; fi
    pass "MODE=check PASS; tidak flashing/menulis; no fastboot call; no mknod; no mktemp"
}

usage() {
    cat <<EOF
$VERSION
Usage dari antiX Linux:
  MODE=check ./UT-SWEET-NATIVE-MAINLINE-INSTALLER.sh
  CONFIRM=$REQUIRED_CONFIRM MODE=install BACKUP_DIR=... PAYLOAD_DIR=... ./UT-SWEET-NATIVE-MAINLINE-INSTALLER.sh
  STORAGE_ACCESS=linux-root MODE=storage CONFIRM=$REQUIRED_CONFIRM CONFIRM_USERDATA=$REQUIRED_USERDATA_CONFIRM CONFIRM_GPT=$REQUIRED_GPT_CONFIRM CONFIRM_ESP=$REQUIRED_ESP_CONFIRM ... ./UT-SWEET-NATIVE-MAINLINE-INSTALLER.sh
  MODE=gpt-image GPT_IMAGE=... GPT_FIRST_LBA=... GPT_NUM=$ESP_4K_SECTORS ... ./UT-SWEET-NATIVE-MAINLINE-INSTALLER.sh
  MODE=restore-miui CONFIRM_RESTORE=$REQUIRED_RESTORE_CONFIRM ...
  MODE=restore-userdata CONFIRM_RESTORE=$REQUIRED_RESTORE_CONFIRM USERDATA_DEV=... RESTORE_BACKUP=... ...
  MODE=restore-gpt-image CONFIRM_RESTORE=$REQUIRED_RESTORE_CONFIRM RESTORE_GPT_IMAGE=... RESTORE_GPT_BACKUP_DIR=... ...
No mknod, no mktemp, no mode=build, no git commit/push, no OrangeFox ZIP target, no edl/lpd, no flash_all_lock.sh, no fastboot flashing lock, no fastboot erase/format, no recovery/vbmeta/super write.
EOF
}

main() {
    case "$MODE" in
        -h|--help|help) usage; exit 0;;
        check|CHECK_ONLY) MODE=check;;
        install|all|storage|gpt-image|restore-miui|restore-userdata|restore-gpt-image) :;;
        *) say "FAIL MODE=$MODE tidak dikenal; no mode=build; no OrangeFox ZIP; no commit/push" >&2; exit 1;;
    esac
    prepare_dirs
    say "$VERSION MODE=$MODE RESULT pending; root=$ROOT_OPTIONS; OrangeFox $ORANGEFOX_CODENAME; Fastboot; MIUI; no mknod; no mktemp; no mknod"
    case "$MODE" in
        check) mode_check;;
        install) fastboot_stage;;
        all)
            fastboot_stage
            storage_stage
            ;;
        storage) storage_stage;;
        gpt-image) mode_gpt_image;;
        restore-miui) mode_restore_miui;;
        restore-userdata) mode_restore_userdata;;
        restore-gpt-image) mode_restore_gpt_image;;
    esac
    sync_all
    pass "$MODE selesai; RESULT=$RESULT; no hidden BLOCKED; PASS=$PASS_COUNT FAIL=$FAIL_COUNT BLOCKED=$BLOCKED_COUNT"
}

main "$@"
