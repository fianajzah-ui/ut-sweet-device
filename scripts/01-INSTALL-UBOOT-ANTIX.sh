#!/usr/bin/env bash
# Stage 1: antiX Linux + Fastboot. Only permitted write: fastboot flash boot U1.
set -euo pipefail
IFS=$'\n\t'
PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin
export LC_ALL=C

VERSION=UT-SWEET-STAGE1-U1-1.0.0
U1_NAME=u-boot-sm7150-xiaomi-sweet.img
U1_SIZE=626688
U1_SHA256=e6c05bbd15c7967e6f3b2ef9c9e1c926b51b29c1c9c384d96eeed4317c2ee446
BOOT_PARTITION=${BOOT_PARTITION:-boot}
REQUIRED_CONFIRM=YES-FLASH-UT-SWEET
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)
WORK_DIR=${WORK_DIR:-$REPO_ROOT/.ut-sweet-two-stage}
RESULT_DIR=${RESULT_DIR:-$WORK_DIR/stage1-result}
BACKUP_DIR=${BACKUP_DIR:-$WORK_DIR/stage1-backup}
U1=${U1:-${ARTIFACT_DIR:-${PAYLOAD_DIR:-$REPO_ROOT/payload}}/$U1_NAME}
UBOOT_VERIFY=${UBOOT_VERIFY:-$SCRIPT_DIR/uboot-verify-sweet.py}

die() { printf 'STOP %s\n' "$*" >&2; exit 1; }
blocked() { printf 'BLOCKED %s\n' "$*" >&2; exit 2; }
need() { command -v "$1" >/dev/null 2>&1 || die "perintah tidak ada: $1"; }
sha256() { sha256sum -- "$1" | awk '{print $1}'; }
size_bytes() { wc -c < "$1" | tr -d ' '; }

if [ "${1:-}" = -h ] || [ "${1:-}" = --help ]; then
    printf '%s\nUsage: CONFIRM=%s U1=/path/%s %s\n' "$VERSION" "$REQUIRED_CONFIRM" "$U1_NAME" "$0"
    printf 'Only stage 1, antiX + Fastboot. No stage-2, no U-Boot shell commands.\n'
    exit 0
fi
[ "$#" -eq 0 ] || die "argumen tidak dikenal: $*"
[ "$(uname -s)" = Linux ] || blocked "stage 1 hanya berjalan di antiX Linux"
if [ ! -f /etc/antix-version ] && { [ ! -r /etc/os-release ] || ! grep -qi 'antix' /etc/os-release; }; then blocked "antiX Linux tidak terdeteksi"; fi
[ "${CONFIRM:-}" = "$REQUIRED_CONFIRM" ] || blocked "CONFIRM=$REQUIRED_CONFIRM diperlukan; tidak ada flashing default"
[ "$BOOT_PARTITION" = boot ] || die "hanya partisi boot yang diizinkan; protected partitions tidak boleh disentuh"
[ -n "$U1" ] || die "U1 kosong"
[ -f "$U1" ] && [ -s "$U1" ] || die "payload U1 tidak ditemukan/kosong: $U1"
[ "$(size_bytes "$U1")" -eq "$U1_SIZE" ] || die "U1 size != $U1_SIZE"
[ "$(sha256 "$U1")" = "$U1_SHA256" ] || die "U1 sha256 != $U1_SHA256"
need python3; need sha256sum; need fastboot; need dd; need cmp; need sync; need wc; need tr; need awk

python3 - "$U1" <<'PY'
import struct, sys
p = sys.argv[1]
with open(p, 'rb') as f:
    d = f.read()
assert d[:8] == b'ANDROID!', 'U1 magic bukan ANDROID!'
page = struct.unpack_from('<I', d, 36)[0]
kernel_size = struct.unpack_from('<I', d, 8)[0]
kernel_off = page
n = ((kernel_size + page - 1) // page) * page if page else 0
assert len(d) == 626688, 'U1 padded size != 626688'
assert page == 4096, 'U1 page_size != 4096'
assert struct.unpack_from('<I', d, 40)[0] == 0, 'U1 header version != 0'
assert struct.unpack_from('<I', d, 12)[0] == 0x8000, 'U1 kernel_addr != 0x8000'
assert kernel_off == 4096, 'U1 kernel offset != 4096'
assert struct.unpack_from('<I', d, 44)[0] == 0, 'U1 os_version != 0'
assert struct.unpack_from('<I', d, 16)[0] == 0, 'U1 ramdisk_size != 0'
assert struct.unpack_from('<I', d, 24)[0] == 0, 'U1 second_size != 0'
assert d[48:64].split(b'\0', 1)[0] == b'', 'U1 name not empty'
assert d[64:576].split(b'\0', 1)[0] == b'', 'U1 cmdline not empty'
assert d[608:1632].split(b'\0', 1)[0] == b'', 'U1 extra_cmdline not empty'
assert len(d) == kernel_off + n, 'U1 padded layout invalid'
PY

# Optional official deeper verifier; never synthesize U-Boot or U-Boot commands.
if [ -f "$UBOOT_VERIFY" ] && [ -n "${U_BOOT_NODTB:-}" ] && [ -n "${SWEET_DTB:-}" ]; then
    [ -f "$U_BOOT_NODTB" ] && [ -s "$U_BOOT_NODTB" ] || die "U_BOOT_NODTB tidak ada/kosong"
    [ -f "$SWEET_DTB" ] && [ -s "$SWEET_DTB" ] || die "SWEET_DTB tidak ada/kosong"
    python3 "$UBOOT_VERIFY" "$U1" "$SWEET_DTB" "$U_BOOT_NODTB" >/dev/null || die "uboot-verify-sweet.py FAIL"
fi

mkdir -p -- "$WORK_DIR" "$BACKUP_DIR" "$RESULT_DIR"
command -v flock >/dev/null 2>&1 && exec 9>"$WORK_DIR/stage1.lock" && { flock -n 9 || blocked "stage1.lock sedang dikunci"; }
trap sync EXIT

out=$(fastboot devices 2>&1)
printf '%s\n' "$out" | grep -qE '[[:alnum:]]+[[:space:]]+fastboot' || printf '%s\n' "$out" | grep -q 'fastboot' || blocked "tidak ada perangkat fastboot"
prod=$(fastboot getvar product 2>&1)
printf '%s\n' "$prod" | grep -qiE '(^|[[:space:]:])sweet($|[[:space:]])|M2101K6G' || die "product bukan sweet/M2101K6G: $prod"
unlocked=$(fastboot getvar unlocked 2>&1)
printf '%s\n' "$unlocked" | grep -qiE 'unlocked:[[:space:]]*yes|unlocked[[:space:]]*=[[:space:]]*yes|orange' || die "bootloader locked; tidak mengubah unlock state"
fl=''
if ! fl=$(fastboot getvar flash.locked 2>&1); then fl=''; fi
if printf '%s\n' "$fl" | grep -q 'flash.locked'; then
    printf '%s\n' "$fl" | grep -qE 'flash.locked:[[:space:]]*0|flash.locked[[:space:]]*=[[:space:]]*0' || die "flash.locked != 0"
fi

# Backup stock boot before the only write. Prefer read-only block backup when supplied.
if [ -n "${BOOT_BLOCK:-${BOOT_DEV:-}}" ]; then
    BOOT_BLOCK=${BOOT_BLOCK:-${BOOT_DEV:-}}
    [ -b "$BOOT_BLOCK" ] || die "BOOT_BLOCK bukan block device: $BOOT_BLOCK"
    dd if="$BOOT_BLOCK" of="$BACKUP_DIR/boot-stock.img" bs=4M conv=fsync status=none
else
    fastboot fetch "$BOOT_PARTITION" "$BACKUP_DIR/boot-stock.img" || blocked "backup boot stock gagal; tidak menulis boot"
fi
[ -s "$BACKUP_DIR/boot-stock.img" ] || die "backup boot stock kosong"
sync
backup_sha=$(sha256 "$BACKUP_DIR/boot-stock.img")
printf '%s  %s\n' "$backup_sha" "$BACKUP_DIR/boot-stock.img" > "$BACKUP_DIR/boot-stock.img.sha256"

# No fastboot reboot/unlock/lock/erase/format/recovery/vbmeta/super/userdata operation.
fastboot flash "$BOOT_PARTITION" "$U1" || die "fastboot flash boot U1 FAIL"
sync
fastboot fetch "$BOOT_PARTITION" "$RESULT_DIR/readback-boot.img" || blocked "readback boot gagal; readback PASS tidak diklaim"
[ -s "$RESULT_DIR/readback-boot.img" ] || die "readback boot kosong"
dd if="$RESULT_DIR/readback-boot.img" of="$RESULT_DIR/readback-boot-prefix.img" bs=1 count="$U1_SIZE" status=none
cmp -n "$U1_SIZE" "$U1" "$RESULT_DIR/readback-boot-prefix.img" || die "readback boot cmp FAIL"
[ "$(sha256 "$RESULT_DIR/readback-boot-prefix.img")" = "$U1_SHA256" ] || die "readback boot sha256 FAIL"
sync

printf 'VERSION=%s\nRESULT=STAGE1_PASS\nU1_SHA256=%s\nBOOT_STOCK_BACKUP=%s\nREADBACK=cmp+sha256\nPROTECTED=recovery,vbmeta,super,userdata,ESP,GPT,boot-other-names,microSD\nNOT_READY_TO_BOOT=YES\nSTAGE2_NOT_RUN=YES\nINSTALLER_TARGET_BOOT_MECHANISM=UNVERIFIED\n' "$VERSION" "$U1_SHA256" "$BACKUP_DIR/boot-stock.img" | tee "$RESULT_DIR/RESULT.txt"
