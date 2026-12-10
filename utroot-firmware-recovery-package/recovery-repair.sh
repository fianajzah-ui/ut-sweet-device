#!/bin/sh
# Pasang firmware pinned sweet ke rootfs UTROOT yang sudah ada. Tidak memformat.
set -eu

TAR_FILE=${1:-}
[ -n "$TAR_FILE" ] || { echo "TAR_FILE wajib diberikan" >&2; exit 1; }
[ -f "$TAR_FILE" ] || { echo "TAR_FILE tidak ada: $TAR_FILE" >&2; exit 1; }

WORK=${RECOVERY_TMP:-/tmp}/utroot-firmware-repair
ROOT=${UTROOT_MOUNT:-/mnt/UTROOT}
DEV=${UTROOT_DEV:-}
OWNED=0

mkdir -p "$WORK" "$ROOT"
rm -rf "$WORK"
mkdir -p "$WORK"

cleanup() {
    sync 2>/dev/null || true
    if [ "$OWNED" -eq 1 ]; then
        umount "$ROOT" 2>/dev/null || true
    fi
}
trap cleanup EXIT HUP INT TERM

# Ekstrak salinan firmware.
if command -v tar >/dev/null 2>&1; then
    tar -xzf "$TAR_FILE" -C "$WORK"
else
    echo "tar tidak tersedia" >&2
    exit 1
fi

mounted_at() {
    wanted=$1
    [ -f /proc/mounts ] || return 1
    while read -r _mnt_a mnt_b _mnt_c; do
        [ "$mnt_b" = "$wanted" ] && return 0
    done < /proc/mounts
    return 1
}

# Baca volume label tanpa mengharuskan blkid. OrangeFox kadang hanya punya tune2fs.
device_label() {
    dl_dev=$1
    dl_label=""

    if command -v blkid >/dev/null 2>&1; then
        dl_label=$(blkid -s LABEL -o value "$dl_dev" 2>/dev/null || true)
    fi

    if [ -z "$dl_label" ] && command -v tune2fs >/dev/null 2>&1; then
        dl_label=$(tune2fs -l "$dl_dev" 2>/dev/null | \
            sed -n 's/^Filesystem volume name:[[:space:]]*//p' | head -n 1 || true)
    fi

    printf '%s\n' "$dl_label"
}

if mounted_at "$ROOT"; then
    echo "UTROOT sudah mounted di $ROOT"
    mount -o remount,rw "$ROOT" || {
        echo "Gagal remount rw $ROOT" >&2
        exit 1
    }
else
    # Cari LABEL=UTROOT + ext4. Jangan memilih jika ada duplikat.
    if [ -z "$DEV" ] && command -v findfs >/dev/null 2>&1; then
        DEV=$(findfs LABEL=UTROOT 2>/dev/null || true)
    fi

    if [ -z "$DEV" ] && command -v blkid >/dev/null 2>&1; then
        DEV=$(blkid -o device -t LABEL=UTROOT -t TYPE=ext4 2>/dev/null || true)
    fi

    if [ -z "$DEV" ] && { command -v blkid >/dev/null 2>&1 || command -v tune2fs >/dev/null 2>&1; }; then
        MATCHES=""
        for candidate in /dev/block/* /dev/sd* /dev/mmcblk*; do
            [ -b "$candidate" ] || continue
            candidate_label=$(device_label "$candidate")
            [ "$candidate_label" = UTROOT ] || continue

            if command -v blkid >/dev/null 2>&1; then
                candidate_type=$(blkid -s TYPE -o value "$candidate" 2>/dev/null || true)
                if [ -n "$candidate_type" ] && [ "$candidate_type" != ext4 ]; then
                    continue
                fi
            fi
            MATCHES="$MATCHES $candidate"
        done

        # shellcheck disable=SC2086
        set -- $MATCHES
        if [ "$#" -eq 1 ]; then
            DEV=$1
        elif [ "$#" -gt 1 ]; then
            echo "Duplikat LABEL=UTROOT; tidak memilih. Kandidat:" >&2
            printf '%s\n' "$@" >&2
            echo "Set UTROOT_DEV=/dev/... secara eksplisit." >&2
            exit 1
        fi
    fi

    [ -n "$DEV" ] || {
        echo "Partisi ext4 LABEL=UTROOT tidak ditemukan." >&2
        echo "blkid tidak wajib; tune2fs juga bisa membaca label." >&2
        echo "Set UTROOT_DEV=/dev/block/sda34 secara eksplisit (contoh)." >&2
        echo "Kandidat block device:" >&2
        ls -l /dev/block /dev 2>/dev/null | head -n 80 >&2 || true
        if command -v tune2fs >/dev/null 2>&1; then
            echo "Scan label dengan tune2fs bila perlu." >&2
        fi
        exit 1
    }

    echo "UTROOT device: $DEV"
    mount -t ext4 -o rw "$DEV" "$ROOT"
    OWNED=1
fi

# Validasi rootfs existing; tidak pernah menimpa rootfs atau memformat.
[ -f "$ROOT/sbin/init" ] || [ -L "$ROOT/sbin/init" ] || {
    echo "Rootfs UTROOT ditemukan, tetapi /sbin/init tidak ada di $ROOT" >&2
    exit 1
}

# Script package ini tidak memformat; hanya menambah firmware yang hilang.
sh "$WORK/tools/repair-utroot-firmware.sh" "$ROOT"
sync
echo "Firmware sweet ditambahkan ke $ROOT/lib/firmware/qcom/sm7150/xiaomi/sweet"
echo "Reboot Ubuntu Touch. Tidak ada partisi yang di-format."
