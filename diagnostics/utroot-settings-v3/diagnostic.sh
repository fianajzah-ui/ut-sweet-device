#!/bin/sh
# UTROOT SETTINGS DIAGNOSTIC V3
# Read-only diagnostic for UTROOT on Xiaomi Redmi Note 10 Pro (sweet)
#
# Log diagnostik:
#   /storage/1234-5678/UTROOT-Sweet/logs/UTROOT-SETTINGS-DIAGNOSTIC-V3.txt
# Fallback:
#   /tmp/UTROOT-SETTINGS-DIAGNOSTIC-V3.txt

# --- Deteksi OTG UUID 1234-5678 berdasarkan mount aktif + identitas volume ---
OTG_UUID="1234-5678"
OTG_MOUNT=""
OTG_VERIFIED=0
OTG_VERIFY_NOTE=""

get_mount_table() {
    # Output: mountpoint<TAB>source
    if [ -r /proc/self/mountinfo ]; then
        # field 5 = mountpoint, field 10 = source (untuk format umum)
        awk '{
            mp=$5; src=$10;
            # jika field 10 terlihat seperti opsi (berisi "," atau "="), coba field berikutnya setelah "-"
            if (src ~ /,|=/ || src == "-") {
                for (i=1;i<=NF;i++) if ($i=="-") { src=$(i+2); break }
            }
            print mp "\t" src
        }' /proc/self/mountinfo 2>/dev/null
    elif [ -r /proc/mounts ]; then
        awk '{print $2 "\t" $1}' /proc/mounts 2>/dev/null
    fi
}

resolve_dev() {
    _d="$1"
    [ -n "$_d" ] || return 1
    if command -v readlink >/dev/null 2>&1; then
        readlink -f "$_d" 2>/dev/null && return 0
    fi
    ls -l "$_d" 2>/dev/null | awk '{print $NF}' && return 0
    echo "$_d"
}

verify_uuid_for_source() {
    _src="$1"
    _want="$2"
    [ -n "$_src" ] || return 1
    [ -b "$_src" ] || [ -e "$_src" ] || return 1

    _src_real=$(resolve_dev "$_src")

    # Bukti 1: /dev/block/by-uuid/<UUID> (jika ada)
    for _by in "/dev/block/by-uuid/$_want" "/dev/disk/by-uuid/$_want"; do
        if [ -e "$_by" ]; then
            _by_real=$(resolve_dev "$_by")
            if [ "$_by_real" = "$_src_real" ]; then
                echo "verified:by-uuid=$_by"
                return 0
            fi
            # by-uuid ada tapi device berbeda; tetap bukti UUID untuk device lain
        fi
    done

    # Bukti 2: blkid (jika tersedia di recovery/OS; coba beberapa lokasi/nama)
    _blkid_cmd=""
    for _b in blkid /sbin/blkid /system/bin/blkid /usr/sbin/blkid /bin/blkid busybox toybox; do
        if command -v "$_b" >/dev/null 2>&1; then
            _blkid_cmd="$_b"
            break
        fi
    done
    if [ -n "$_blkid_cmd" ]; then
        if [ "$_blkid_cmd" = "busybox" ] || [ "$_blkid_cmd" = "toybox" ]; then
            _raw=$($_blkid_cmd blkid -o value -s UUID "$_src_real" 2>/dev/null | tr -d '\r' | head -1)
            [ -z "$_raw" ] && _raw=$($_blkid_cmd blkid "$_src_real" 2>/dev/null | tr -d '\r' | head -1)
        else
            _raw=$($_blkid_cmd -o value -s UUID "$_src_real" 2>/dev/null | tr -d '\r' | head -1)
            [ -z "$_raw" ] && _raw=$($_blkid_cmd "$_src_real" 2>/dev/null | tr -d '\r' | head -1)
        fi
        _got="$_raw"
        # Jika output penuh (bukan hanya UUID), ekstrak UUID="..."
        case "$_got" in
            *UUID=*)
                _extracted=$(echo "$_got" | sed -n 's/.*UUID="\([^"]*\)".*/\1/p' | head -1)
                [ -n "$_extracted" ] && _got="$_extracted"
                ;;
        esac
        # Normalisasi whitespace
        _got=$(echo "$_got" | tr -d '\r' | awk '{print $1}')
        if [ -n "$_got" ] && [ "$_got" = "$_want" ]; then
            echo "verified:blkid=$_got"
            return 0
        fi
        if [ -n "$_got" ]; then
            echo "mismatch:blkid=$_got (raw=$_raw)"
            return 1
        fi
    fi

    # Bukti 3: /sys/block/*/uevent atau /sys/class/block/*/uuid (jarang, tapi dicoba)
    # (tidak diandalkan; bila tidak ada hasil, anggap tidak terverifikasi)
    return 1
}

PREFERRED=""
PREFERRED_NOTE=""
FALLBACK=""
FALLBACK_NOTE=""

while IFS=$(printf '\t') read -r mp src; do
    [ -n "$mp" ] || continue
    case "$mp" in
        /storage/emulated*|/storage/self*|/mnt/runtime*|/mnt/user*|/mnt/installer*|/mnt/androidwritable*)
            continue
            ;;
    esac
    case "$mp" in
        /storage/*|/mnt/media_rw/*|/usb_otg*|/external_sd*|/mnt/usb*|/run/media/*)
            # kandidat mount aktif eksternal; JANGAN anggap nama mountpoint sebagai bukti UUID
            [ -d "$mp" ] || continue
            [ -w "$mp" ] || continue
            note=$(verify_uuid_for_source "$src" "$OTG_UUID")
            rc=$?
            if [ $rc -eq 0 ]; then
                if [ "$mp" = "/storage/$OTG_UUID" ]; then
                    PREFERRED="$mp"
                    PREFERRED_NOTE="$note (source=$src)"
                    break
                fi
                if [ -z "$FALLBACK" ]; then
                    FALLBACK="$mp"
                    FALLBACK_NOTE="$note (source=$src)"
                fi
            else
                # simpan alasan terakhir untuk diagnostik
                OTG_VERIFY_NOTE="UUID $OTG_UUID tidak dapat diverifikasi untuk mount aktif $mp (source=$src). ${note:-tidak ada blkid/by-uuid yang cocok}"
            fi
            ;;
    esac
done <<EOF
$(get_mount_table)
EOF

if [ -n "$PREFERRED" ]; then
    OTG_MOUNT="$PREFERRED"
    OTG_VERIFIED=1
    OTG_VERIFY_NOTE="$PREFERRED_NOTE"
elif [ -n "$FALLBACK" ]; then
    OTG_MOUNT="$FALLBACK"
    OTG_VERIFIED=1
    OTG_VERIFY_NOTE="$FALLBACK_NOTE"
fi

# --- Siapkan direktori log diagnostik (hanya di OTG, tidak pernah di /data) ---
LOG_DIR=""
MODULES_DIR=""
if [ "$OTG_VERIFIED" -eq 1 ] && [ -n "$OTG_MOUNT" ]; then
    OTG_BASE="$OTG_MOUNT/UTROOT-Sweet"
    MODULES_DIR="$OTG_BASE/modules"
    LOG_DIR="$OTG_BASE/logs"
    mkdir -p "$MODULES_DIR" "$LOG_DIR" 2>/dev/null || true
    if [ ! -d "$MODULES_DIR" ] || [ ! -d "$LOG_DIR" ] || [ ! -w "$MODULES_DIR" ] || [ ! -w "$LOG_DIR" ]; then
        MODULES_DIR=""
        LOG_DIR=""
        OTG_VERIFIED=0
        OTG_VERIFY_NOTE="Direktori UTROOT-Sweet/modules atau logs tidak tersedia/writable pada mount terverifikasi"
    fi
fi

if [ "$OTG_VERIFIED" -ne 1 ] || [ -z "$LOG_DIR" ]; then
    LOG_DIR="/tmp"
    LOG_FILE="/tmp/UTROOT-SETTINGS-DIAGNOSTIC-V3.txt"
    echo "PERINGATAN: UUID $OTG_UUID tidak dapat diverifikasi; log disimpan di /tmp"
    [ -n "$OTG_VERIFY_NOTE" ] && echo "PERINGATAN: $OTG_VERIFY_NOTE"
else
    LOG_FILE="$LOG_DIR/UTROOT-SETTINGS-DIAGNOSTIC-V3.txt"
fi

# Fungsi bantuan menulis log
say() {
    echo "$1"
    echo "$1" >> "$LOG_FILE" 2>/dev/null || true
}

# --- START ---
say "=== UTROOT SETTINGS DIAGNOSTIC V3 BEGIN ==="
say "Root: /data"
say "Log path: $LOG_FILE"
say "OTG mount: ${OTG_MOUNT:-tidak terdeteksi/terverifikasi}"
say "OTG UUID verified: $OTG_VERIFIED"
say "OTG verify note: ${OTG_VERIFY_NOTE:-tidak ada}"
say "Modules dir: ${MODULES_DIR:-tidak tersedia}"
say "Memulai diagnostic baca-only..."

# --- A. ENVIRONMENT ---
say "--- A. ENVIRONMENT ---"
say "uname: $(uname -a 2>/dev/null || echo 'gagal')"
say "cmdline: $(cat /proc/1/cmdline 2>/dev/null | tr '\0' ' ' || echo 'gagal')"
say "mount /data: $(cat /proc/mounts 2>/dev/null | grep ' /data ' | head -1 || echo 'gagal')"
say "kapasitas: $(df - /data 2>/dev/null | tail -1 || echo 'gagal')"
say "os-release: $(cat /data/etc/os-release 2>/dev/null || echo 'Tidak ada')"

# --- B. UTROOT Paket ---
say "--- B. UTROOT Paket ---"
if [ -f /data/var/lib/dpkg/status ]; then
    say "dpkg status: ada"
    say "lomiri-system-settings versi: $(grep "Package: lomiri-system-settings" /data/var/lib/dpkg/status 2>/dev/null | awk -F': ' 'NR==1{print $3}' || echo 'not found')"
    say "liblomirisystemsettings1 versi: $(grep "Package: liblomirisystemsettings1" /data/var/lib/dpkg/status 2>/dev/null | awk -F': ' 'NR==1{print $3}' || echo 'not found')"
else
    say "dpkg status: tidak ada"
fi

# Library & QML
say "--- Library & QML ---"
if [ -d /data/usr/lib ]; then
    say "Qt5 library dir: ada"
else
    say "Qt5 library dir: tidak ditemukan"
fi
if [ -d /data/usr/share/lomiri ]; then
    say "Lomiri settings dir: ada"
else
    say "Lomiri settings dir: tidak ditemukan"
fi

# --- C. SETTINGS ---
say "--- C. SETTINGS & KONFIGURASI ---"
say "local.prop: $(cat /data/data/local.prop 2>/dev/null || echo 'Tidak ada')"
say "BrightnessItem ref: $(grep -r 'BrightnessItem' /data/etc/ 2>/dev/null | head -1 || echo 'Tidak ditemukan')"
say "ubuntu.widi.supported: $(grep 'ubuntu.widi.supported' /data/data/local.prop 2>/dev/null || echo 'Tidak ditemukan di local.prop')"

# --- D. USER ---
say "--- D. USER ---"
say "/data/home/phablet: $([ -d /data/home/phablet ] && echo 'Ada' || echo 'Tidak ada')"
say "Permission /home/phablet: $(stat -c '%A %U %G' /data/home/phablet 2>/dev/null || echo 'Tidak ada')"
say ".profile: $([ -f /data/home/phablet/.profile ] && echo 'Ada' || echo 'Tidak ada')"
say ".cache: $([ -d /data/home/phablet/.cache ] && echo 'Ada' || echo 'Tidak ada')"
say ".config: $([ -d /data/home/phablet/.config ] && echo 'Ada' || echo 'Tidak ada')"
say ".local: $([ -d /data/home/phablet/.local ] && echo 'Ada' || echo 'Tidak ada')"
say ".presage: $([ -d /data/home/phablet/.presage ] && echo 'Ada' || echo 'Tidak ada')"

# --- E. MALIIT & PRESPACE ---
say "--- E. MALIIT & PRESPACE ---"
say "lm.db: $([ -f /data/home/phablet/.presage/lm.db ] && echo 'Ada' || echo 'Tidak ada')"
if [ -f /data/usr/bin/maliit-server ]; then
    say "Maliit executable: Ada (di /data/usr/bin)"
else
    say "Maliit executable: Tidak ada di /data/usr/bin"
fi
say "Cari PredictorRegistry: $(grep -c 'PredictorRegistry' /data/var/log/syslog 2>/dev/null || echo '0') kejadian"

# --- F. LOG ---
say "--- F. LOG & CRASH EVIDENCE ---"
say "syslog size: $(ls -l /data/var/log/syslog 2>/dev/null | awk '{print $5}' || echo '0') bytes"
say "kern.log size: $(ls -l /data/var/log/kern.log 2>/dev/null | awk '{print $5}' || echo '0') bytes"
say "journal availability: $([ -d /data/var/log/journal ] && echo 'Tersedia' || echo 'Tidak tersedia')"
say "Cari SIGABRT: $(grep -c 'ABRT\\|SIGABRT' /data/var/log/syslog 2>/dev/null || echo '0') kejadian"
say "Cari QML errors: $(grep -c 'cannot find module' /data/var/log/syslog 2>/dev/null || echo '0') kejadian"

# --- SELESAI ---
say "--- SELESAI ---"
say "Log file: $LOG_FILE"
say "Selesai. Jangan lakukan modifikasi apa pun pada sistem."
