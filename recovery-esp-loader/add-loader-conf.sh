#!/sbin/sh
# Add/fix only systemd-boot loader.conf on ESP. No format, no reflash, no rootfs change.
set -eu

ESP_DEV=${ESP_DEV:-}
ESP_MOUNT=${ESP_MOUNT:-}
ESP_TMP=${ESP_TMP:-/mnt/UTROOT-ESP}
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
ESP_TMP=${ESP_TMP%/}

STAMP=$(date +%s 2>/dev/null || echo now)
BACKUP_DIR="$SHARED/utroot-esp-add-loader-conf-backup-$STAMP"
mkdir -p "$BACKUP_DIR"

echo "=== UTROOT ESP LOADER CONF BEGIN ==="
echo "ESP_DEV=$ESP_DEV"
echo "ESP_MOUNT=$ESP_MOUNT"
echo "ESP_TMP=$ESP_TMP"
echo "SHARED=$SHARED"
echo "BACKUP_DIR=$BACKUP_DIR"

have() { command -v "$1" >/dev/null 2>&1; }

is_mounted() {
    mountpoint -q "$1" 2>/dev/null
}

boot_marker() {
    [ -f "$1/EFI/BOOT/BOOTAA64.EFI" ] || \
    [ -f "$1/EFI/boot/BOOTAA64.EFI" ] || \
    [ -f "$1/EFI/BOOT/bootaa64.efi" ] || \
    [ -f "$1/EFI/BOOT/bootaa64.efi" ] || \
    [ -f "$1/EFI/systemd/systemd-bootaa64.efi" ]
}

esp_marker() {
    boot_marker "$1" || \
    [ -f "$1/vmlinuz.efi" ] || \
    [ -f "$1/initramfs.cpio.gz" ] || \
    [ -f "$1/loader/entries/ubuntu.conf" ]
}

find_mounted_esp() {
    if [ -f /proc/mounts ]; then
        while read -r _src _dst _type _rest; do
            [ -n "$_dst" ] || continue
            if esp_marker "$_dst"; then printf '%s\n' "$_dst"; return 0; fi
        done < /proc/mounts
    fi

    for p in \
        /cache /sdcard1 /sdcard /mnt/sdcard /mnt/ESP /mnt/UTROOT-ESP \
        /mnt/media_rw /mnt/user/0 /mnt/androidwritable /mnt /data; do
        if esp_marker "$p"; then printf '%s\n' "$p"; return 0; fi
    done
    return 1
}

probe_esp_device() {
    probe_dev=$1
    probe_mnt=$ESP_TMP

    mkdir -p "$probe_mnt" 2>/dev/null || return 1
    if is_mounted "$probe_mnt"; then umount "$probe_mnt" 2>/dev/null || true; fi

    if ! mount -t vfat -o ro "$probe_dev" "$probe_mnt" 2>/dev/null; then
        if ! mount -t msdos -o ro "$probe_dev" "$probe_mnt" 2>/dev/null; then
            if ! mount -t fat -o ro "$probe_dev" "$probe_mnt" 2>/dev/null; then
                return 1
            fi
        fi
    fi

    if esp_marker "$probe_mnt"; then
        umount "$probe_mnt" 2>/dev/null || true
        printf '%s\n' "$probe_dev"
        return 0
    fi

    umount "$probe_mnt" 2>/dev/null || true
    return 1
}

mount_esp() {
    mount_dev=$1
    mount_mnt=$2

    mkdir -p "$mount_mnt"
    if is_mounted "$mount_mnt"; then umount "$mount_mnt" 2>/dev/null || true; fi

    if mount -t vfat -o rw "$mount_dev" "$mount_mnt" 2>/dev/null; then return 0; fi
    if mount -t msdos -o rw "$mount_dev" "$mount_mnt" 2>/dev/null; then return 0; fi
    if mount -t fat -o rw "$mount_dev" "$mount_mnt" 2>/dev/null; then return 0; fi
    return 1
}

find_esp_device() {
    for name in cache esp efi efi_system efisys efi-system kernel boot recovery esp_system; do
        for prefix in /dev/block/by-name /dev/block /dev; do
            dev="$prefix/$name"
            if [ -b "$dev" ]; then
                if probe_esp_device "$dev"; then return 0; fi
            fi
        done
    done

    for dev in /dev/block/by-name/* /dev/block/* /dev/sd* /dev/mmcblk*; do
        [ -b "$dev" ] || continue
        if probe_esp_device "$dev"; then return 0; fi
    done
    return 1
}

dump_esp_diagnostic() {
    echo "=== ESP AUTO-DETECT FAILED ==="
    echo "=== PROC MOUNTS ==="
    cat /proc/mounts 2>/dev/null || true
    echo "=== PARTITIONS ==="
    cat /proc/partitions 2>/dev/null || true
    echo "=== BLOCK /dev/block ==="
    ls -lah /dev/block 2>/dev/null || true
    echo "=== BLOCK by-name ==="
    ls -lah /dev/block/by-name 2>/dev/null || true
    echo "=== DEV ==="
    ls -lah /dev 2>/dev/null | head -n 150 || true
    echo "=== BY-NAME CANDIDATES ==="
    for name in cache esp efi efi_system efisys kernel boot recovery sdcard; do
        echo "--- $name ---"
        ls -l "/dev/block/by-name/$name" "/dev/block/$name" "/dev/$name" 2>/dev/null || true
    done
    echo "STOP: ESP partition tidak ketemu. Tidak ada `cache` yang wajib; set ESP_MOUNT atau ESP_DEV kalau recovery shell tersedia. Tidak format."
}

# Find mounted ESP, existing ESP_DEV, explicit ESP_MOUNT, or auto-scan.
if [ -z "$ESP_MOUNT" ]; then
    echo "=== FIND_MOUNTED_ESP ==="
    found=$(find_mounted_esp || true)
    if [ -n "$found" ]; then
        ESP_MOUNT=$found
        echo "AUTO ESP_MOUNT=$ESP_MOUNT (mounted)"
    elif [ -n "$ESP_DEV" ]; then
        ESP_MOUNT=$ESP_TMP
        mkdir -p "$ESP_MOUNT"
        if ! mount_esp "$ESP_DEV" "$ESP_MOUNT"; then
            echo "STOP: mount ESP_DEV=$ESP_DEV failed."
            dump_esp_diagnostic
            exit 1
        fi
        OWNED=1
        echo "AUTO ESP_MOUNT=$ESP_MOUNT from ESP_DEV=$ESP_DEV"
    else
        echo "=== FIND_ESP_DEVICE ==="
        found=$(find_esp_device || true)
        if [ -n "$found" ]; then
            ESP_DEV=$found
            ESP_MOUNT=$ESP_TMP
            mkdir -p "$ESP_MOUNT"
            if ! mount_esp "$ESP_DEV" "$ESP_MOUNT"; then
                echo "STOP: mount auto ESP_DEV=$ESP_DEV failed."
                dump_esp_diagnostic
                exit 1
            fi
            OWNED=1
            echo "AUTO ESP_MOUNT=$ESP_MOUNT from ESP_DEV=$ESP_DEV"
        else
            dump_esp_diagnostic
            exit 1
        fi
    fi
fi
ESP_MOUNT=${ESP_MOUNT%/}
echo "ESP_MOUNT=$ESP_MOUNT"

if ! is_mounted "$ESP_MOUNT"; then
    if [ -z "$ESP_DEV" ]; then
        found=$(find_esp_device || true)
        if [ -n "$found" ]; then ESP_DEV=$found; fi
    fi
    if [ -n "$ESP_DEV" ]; then
        mkdir -p "$ESP_MOUNT"
        if mount_esp "$ESP_DEV" "$ESP_MOUNT"; then
            OWNED=1
        else
            echo "STOP: mount ESP_DEV=$ESP_DEV ESP_MOUNT=$ESP_MOUNT failed."
            dump_esp_diagnostic
            exit 1
        fi
    else
        echo "STOP: ESP_MOUNT tidak mounted dan ESP_DEV kosong."
        dump_esp_diagnostic
        exit 1
    fi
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
