#!/sbin/sh
# Add/fix only systemd-boot loader.conf on ESP. No format, no reflash, no rootfs change.
set -eu

ESP_DEV=${ESP_DEV:-/dev/block/by-name/cache}
ESP_MOUNT=${ESP_MOUNT:-}
OWNED=0

# Same shared-output routing as diagnostic/clean baseline.
if [ -n "${UTROOT_DIAGNOSTIC_SHARED:-}" ]; then
    SHARED=$UTROOT_DIAGNOSTIC_SHARED
elif [ -n "${SHARED:-}" ]; then
    SHARED=$SHARED
elif [ -d /sdcard1/Documents ]; then
    SHARED=/sdcard1/Documents
elif [ -d /sdcard/Documents ]; then
    SHARED=/sdcard/Documents
elif [ -d /sdcard1 ]; then
    SHARED=/sdcard1
elif [ -d /sdcard ]; then
    SHARED=/sdcard
else
    SHARED=/tmp
fi
SHARED=${SHARED%/}

STAMP=$(date +%s 2>/dev/null || echo now)
BACKUP_DIR="$SHARED/utroot-esp-add-loader-conf-backup-$STAMP"
mkdir -p "$BACKUP_DIR"

echo "=== UTROOT ESP LOADER CONF BEGIN ==="
echo "ESP_DEV=$ESP_DEV"
echo "SHARED=$SHARED"
echo "BACKUP_DIR=$BACKUP_DIR"

# Find an existing writable ESP mountpoint, or mount cache read-write.
if [ -z "$ESP_MOUNT" ]; then
    if mountpoint -q /cache 2>/dev/null; then
        ESP_MOUNT=/cache
    elif mountpoint -q /mnt/ESP 2>/dev/null; then
        ESP_MOUNT=/mnt/ESP
    elif mountpoint -q /mnt/UTROOT-ESP 2>/dev/null; then
        ESP_MOUNT=/mnt/UTROOT-ESP
    else
        ESP_MOUNT=/mnt/UTROOT-ESP
        mkdir -p "$ESP_MOUNT"
        if [ ! -b "$ESP_DEV" ]; then
            echo "STOP: ESP block device tidak ada: $ESP_DEV. Set ESP_DEV atau ESP_MOUNT."
            exit 1
        fi
        mount -t vfat -o rw "$ESP_DEV" "$ESP_MOUNT"
        OWNED=1
    fi
fi
ESP_MOUNT=${ESP_MOUNT%/}
echo "ESP_MOUNT=$ESP_MOUNT"

if ! mountpoint -q "$ESP_MOUNT" 2>/dev/null; then
    if [ ! -b "$ESP_DEV" ]; then
        echo "STOP: ESP_MOUNT tidak mounted dan ESP_DEV tidak ada: $ESP_DEV"
        exit 1
    fi
    mount -t vfat -o rw "$ESP_DEV" "$ESP_MOUNT"
    OWNED=1
fi

# Check current write access; OrangeFox must have ESP mounted read-write.
WRITE_TEST="$ESP_MOUNT/.utroot-loader-write-test"
if ! (touch "$WRITE_TEST" && rm -f "$WRITE_TEST"); then
    echo "STOP: ESP tidak bisa ditulis. Mount cache/ESP read-write."
    exit 1
fi

# Verify systemd-boot + kernel + initramfs + DTB + entry already on ESP.
BOOT_FOUND=0
for p in \
    "$ESP_MOUNT/EFI/BOOT/BOOTAA64.EFI" \
    "$ESP_MOUNT/EFI/boot/BOOTAA64.EFI" \
    "$ESP_MOUNT/EFI/BOOT/bootaa64.efi" \
    "$ESP_MOUNT/EFI/systemd/systemd-bootaa64.efi" \
    "$ESP_MOUNT/EFI/BOOT/BOOTAA64.EFI"; do
    if [ -f "$p" ]; then BOOT_FOUND=1; break; fi
done

MISSING=""
[ "$BOOT_FOUND" -eq 1 ] || MISSING="$MISSING BOOTAA64.EFI"
[ -f "$ESP_MOUNT/vmlinuz.efi" ] || MISSING="$MISSING vmlinuz.efi"
[ -f "$ESP_MOUNT/initramfs.cpio.gz" ] || MISSING="$MISSING initramfs.cpio.gz"
[ -f "$ESP_MOUNT/dtbs/qcom/sm7150-xiaomi-sweet.dtb" ] || MISSING="$MISSING dtbs/qcom/sm7150-xiaomi-sweet.dtb"
[ -f "$ESP_MOUNT/loader/entries/ubuntu.conf" ] || MISSING="$MISSING loader/entries/ubuntu.conf"

if [ -n "$MISSING" ]; then
    echo "STOP: file ESP berikut belum ada:$MISSING"
    echo "Jangan format. Gunakan ESP image lengkap seperti esp-4096-fixed-loader.img atau build ESP dari GitHub Actions."
    exit 1
fi

echo "=== REQUIRED ESP FILES OK ==="
echo "=== UBUNTU.CONF ==="
cat "$ESP_MOUNT/loader/entries/ubuntu.conf" 2>/dev/null || true

mkdir -p "$ESP_MOUNT/loader"
CONF="$ESP_MOUNT/loader/loader.conf"

if [ -f "$CONF" ]; then
    cp -a "$CONF" "$BACKUP_DIR/loader.conf"
    echo "Backup existing loader.conf: $BACKUP_DIR/loader.conf"
else
    echo "loader.conf tidak ada; membuat baru."
fi

if [ ! -f "$CONF" ]; then
    printf 'default ubuntu\ntimeout 3\n' > "$CONF"
else
    # Preserve unrelated existing settings. Add only missing keys.
    if ! grep -aqE '^[[:space:]]*default[[:space:]]+' "$CONF"; then
        echo "default ubuntu" >> "$CONF"
    fi
    if ! grep -aqE '^[[:space:]]*timeout[[:space:]]+' "$CONF"; then
        echo "timeout 3" >> "$CONF"
    fi
fi

echo "=== LOADER.CONF AFTER ==="
cat "$CONF"

# Required keys; don't overwrite an existing `default` target or `timeout` value.
grep -aqE '^[[:space:]]*default[[:space:]]+' "$CONF"
grep -aqE '^[[:space:]]*timeout[[:space:]]+' "$CONF"

sync 2>/dev/null || true
if [ "$OWNED" -eq 1 ]; then
    umount "$ESP_MOUNT" 2>/dev/null || true
fi

echo "=== NOT TOUCHED ==="
echo "- UTROOT rootfs"
echo "- U-Boot / boot partition"
echo "- kernel / vmlinuz.efi"
echo "- initramfs"
echo "- DTB"
echo "- ubuntu.conf entries except verification"
echo "- optional_static_tls / LD_PRELOAD / libtls-padding"
echo "- a615 / GPU / Lomiri patches"

echo "=== NEXT ==="
echo "1. Reboot satu kali test tanpa patch baru."
echo "2. Tunggu Ubuntu loading."
echo "3. Reboot OrangeFox."
echo "4. Flash utroot-diagnostic-recovery-clean.zip."
echo "5. Atau kirim U-Boot console output + log recovery."
echo "=== UTROOT ESP LOADER CONF END ==="
