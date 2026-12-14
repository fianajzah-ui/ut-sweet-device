#!/bin/sh
# UTROOT SETTINGS DIAGNOSTIC V3
# Read-only diagnostic for UTROOT on Xiaomi Redmi Note 10 Pro (sweet)
# Log hanya ditulis ke mount eksternal (OTG) yang aktif, atau /tmp sebagai fallback.

# --- Deteksi OTG berdasarkan mount aktif (bukan sekadar direktori writable) ---
get_mount_points() {
    # /proc/self/mountinfo: field ke-5 adalah mount point
    if [ -r /proc/self/mountinfo ]; then
        awk '{print $5}' /proc/self/mountinfo 2>/dev/null
    elif [ -r /proc/mounts ]; then
        awk '{print $2}' /proc/mounts 2>/dev/null
    fi
}

OTG_MOUNT=""
while IFS= read -r mp; do
    case "$mp" in
        /storage/emulated*|/storage/self*|/mnt/runtime*|/mnt/user*|/mnt/installer*|/mnt/androidwritable*)
            # mount internal/emulated, bukan OTG
            continue
            ;;
        /storage/*|/mnt/media_rw/*)
            if [ -d "$mp" ] && [ -w "$mp" ]; then
                OTG_MOUNT="$mp"
                break
            fi
            ;;
    esac
done <<EOF
$(get_mount_points)
EOF

LOG_FILE=""
if [ -n "$OTG_MOUNT" ]; then
    if [ -d "$OTG_MOUNT/OTG-DIAGNOSTIC" ] && [ -w "$OTG_MOUNT/OTG-DIAGNOSTIC" ]; then
        LOG_FILE="$OTG_MOUNT/OTG-DIAGNOSTIC/UTROOT-SETTINGS-DIAGNOSTIC-V3.txt"
    else
        LOG_FILE="$OTG_MOUNT/UTROOT-SETTINGS-DIAGNOSTIC-V3.txt"
    fi
fi

if [ -z "$LOG_FILE" ]; then
    LOG_FILE="/tmp/UTROOT-SETTINGS-DIAGNOSTIC-V3.txt"
    echo "PERINGATAN: OTG (mount eksternal) tidak terdeteksi; log disimpan di /tmp"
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
say "OTG mount: ${OTG_MOUNT:-tidak terdeteksi}"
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
