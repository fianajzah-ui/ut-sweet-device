#!/bin/sh
# MAP-UBOOT-18 read-only dry-run. NO writes, NO fastboot flash/erase/boot, NO GPT write,
# NO format, NO reboot, NO device change. Safe to run; does not execute installer.
# Usage: sh scripts/map-uboot-18-dry-run.sh [--dry-run]
set -u
DRY=1
[ "${1:-}" = "--dry-run" ] || true
say(){ printf '%s\n' "$*"; }
PASS=0; FAIL=0; UNPROVEN=0
ok(){ say "PASS $1"; PASS=$((PASS+1)); }
no(){ say "FAIL $1"; FAIL=$((FAIL+1)); }
unk(){ say "UNPROVEN $1"; UNPROVEN=$((UNPROVEN+1)); }

say "MAP-UBOOT-18 dry-run (read-only). dry_run=$DRY no_device_write=1 no_flash=1 no_reboot=1"

# device identity (read-only)
if command -v getprop >/dev/null 2>&1; then
  dev=$(getprop ro.product.device 2>/dev/null); model=$(getprop ro.product.model 2>/dev/null)
  [ "$dev" = sweet ] && ok "device=sweet" || no "device!=sweet ($dev)"
  [ "$model" = M2101K6G ] && ok "model=M2101K6G" || unk "model!=M2101K6G ($model)"
else unk "getprop unavailable"; fi

# artifact roots (read-only; no build)
U1=${U1:-/data/data/com.termux/files/usr/tmp/uboot04/u-boot-sm7150-xiaomi-sweet.img}
ESP=${ESP:-/data/data/com.termux/files/usr/tmp/opencode/esp-integration-artifact/esp.img}
W=${WORKSPACE:-/data/data/com.termux/files/home/ut-sweet-device-push}

# U-Boot Android v0 artifact
if [ -f "$U1" ]; then
  ok "U1 present $U1"
  sz=$(wc -c < "$U1" 2>/dev/null || echo 0); [ "$sz" -eq 626688 ] && ok "U1 size 626688" || no "U1 size $sz!=626688"
  magic=$(dd if="$U1" bs=1 count=8 2>/dev/null); [ "$magic" = "ANDROID!" ] && ok "ANDROID!" || no "not ANDROID!"
  hv=$(dd if="$U1" bs=1 skip=40 count=4 2>/dev/null | od -An -tu4 2>/dev/null | tr -d ' '); [ "$hv" = 0 ] && ok "header_version=0" || no "header_version=$hv"
  ps=$(dd if="$U1" bs=1 skip=36 count=4 2>/dev/null | od -An -tu4 2>/dev/null | tr -d ' '); [ "$ps" = 4096 ] && ok "page_size=4096" || no "page_size=$ps"
  if command -v sha256sum >/dev/null 2>&1; then say "SHA256 $(sha256sum "$U1" 2>/dev/null)"; fi
else no "U1 missing $U1"; fi

# ESP artifact
if [ -f "$ESP" ]; then
  ok "ESP artifact present $ESP"
  sz=$(wc -c < "$ESP" 2>/dev/null || echo 0); [ "$sz" -eq 67108864 ] && ok "ESP 64MiB" || no "ESP size $sz"
  if command -v sha256sum >/dev/null 2>&1; then say "SHA256 $(sha256sum "$ESP" 2>/dev/null)"; fi
else no "ESP artifact missing $ESP"; fi

# ESP placed on real FAT32 ESP partition? read-only detect (never assume)
unk "ESP-on-device C12A7328 FAT32 not verified read-only here"

# GPT geometry read-only (no edit)
unk "GPT primary+backup CRC snapshot not re-verified; no GPT write"

# UTROOT read-only (no create/format)
ut=no
if command -v su >/dev/null 2>&1; then
  su -c '/system/bin/blkid -c /dev/null 2>/dev/null' 2>/dev/null | grep -q 'LABEL="UTROOT" TYPE="ext4"' && ut=yes || true
fi
[ "$ut" = yes ] && ok "ext4 LABEL=UTROOT present" || no "no ext4 LABEL=UTROOT (UTROOT 6GiB not created in read-only dry-run)"

# backup gate
unk "full checksummed backup + GPT snapshot + tested MIUI14 recovery NOT verified"

# ABL/AVB read-only props
if command -v getprop >/dev/null 2>&1; then
  say "ro.boot.flash.locked=$(getprop ro.boot.flash.locked 2>/dev/null)"
  say "ro.boot.vbmeta.device_state=$(getprop ro.boot.vbmeta.device_state 2>/dev/null)"
  say "ro.boot.verifiedbootstate=$(getprop ro.boot.verifiedbootstate 2>/dev/null)"
fi
unk "ABL->U1 + AVB for U1+ESP+UTROOT not proven"

# boot sde49 not verified target write
unk "boot sde49 stock restore verified backup not confirmed"

say "SUMMARY PASS=$PASS FAIL=$FAIL UNPROVEN=$UNPROVEN dry_run=1 no_writes=1"
say "DESTRUCTIVE STEPS NOT EXECUTED (need explicit permission + docs/00 + backup + recovery): fastboot boot, fastboot flash boot, GPT edit, FAT32 format, UTROOT format, userdata write, reboot."
exit 0
