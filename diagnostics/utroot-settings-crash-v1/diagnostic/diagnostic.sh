#!/bin/sh
# UTROOT SETTINGS CRASH DIAGNOSTIC V1
# Read-only diagnostic for "Settings app crashes / cannot open" on UTROOT (sweet)
#
# Log diagnostik:
#   /storage/1234-5678/UTROOT-Sweet/logs/UTROOT-SETTINGS-CRASH-DIAGNOSTIC-V1.txt
# Fallback:
#   /tmp/UTROOT-SETTINGS-CRASH-DIAGNOSTIC-V1.txt

OTG_UUID="1234-5678"
OTG_MOUNT=""
OTG_VERIFIED=0
OTG_VERIFY_NOTE=""

get_mount_table() {
    if [ -r /proc/self/mountinfo ]; then
        awk '{
            mp=$5; src=$10;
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
    _src="$1"; _want="$2"
    [ -n "$_src" ] || return 1
    [ -b "$_src" ] || [ -e "$_src" ] || return 1
    _src_real=$(resolve_dev "$_src")
    for _by in "/dev/block/by-uuid/$_want" "/dev/disk/by-uuid/$_want"; do
        if [ -e "$_by" ]; then
            _by_real=$(resolve_dev "$_by")
            if [ "$_by_real" = "$_src_real" ]; then echo "verified:by-uuid=$_by"; return 0; fi
        fi
    done
    _blkid_cmd=""
    for _b in blkid /sbin/blkid /system/bin/blkid /usr/sbin/blkid /bin/blkid busybox toybox; do
        if command -v "$_b" >/dev/null 2>&1; then _blkid_cmd="$_b"; break; fi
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
        case "$_got" in *UUID=*) _extracted=$(echo "$_got" | sed -n 's/.*UUID="\([^"]*\)".*/\1/p' | head -1); [ -n "$_extracted" ] && _got="$_extracted" ;; esac
        _got=$(echo "$_got" | tr -d '\r' | awk '{print $1}')
        if [ -n "$_got" ] && [ "$_got" = "$_want" ]; then echo "verified:blkid=$_got"; return 0; fi
        if [ -n "$_got" ]; then echo "mismatch:blkid=$_got (raw=$_raw)"; return 1; fi
    fi
    return 1
}

PREFERRED=""; PREFERRED_NOTE=""; FALLBACK=""; FALLBACK_NOTE=""
while IFS=$(printf '\t') read -r mp src; do
    [ -n "$mp" ] || continue
    case "$mp" in /storage/emulated*|/storage/self*|/mnt/runtime*|/mnt/user*|/mnt/installer*|/mnt/androidwritable*) continue ;; esac
    case "$mp" in /storage/*|/mnt/media_rw/*|/usb_otg*|/external_sd*|/mnt/usb*|/run/media/*)
        [ -d "$mp" ] || continue
        [ -w "$mp" ] || continue
        note=$(verify_uuid_for_source "$src" "$OTG_UUID"); rc=$?
        if [ $rc -eq 0 ]; then
            if [ "$mp" = "/storage/$OTG_UUID" ] || [ "$mp" = "/usb_otg" ]; then PREFERRED="$mp"; PREFERRED_NOTE="$note (source=$src)"; break; fi
            if [ -z "$FALLBACK" ]; then FALLBACK="$mp"; FALLBACK_NOTE="$note (source=$src)"; fi
        else
            OTG_VERIFY_NOTE="UUID $OTG_UUID tidak dapat diverifikasi untuk mount aktif $mp (source=$src). ${note:-tidak ada blkid/by-uuid yang cocok}"
        fi
        ;;
    esac
done <<EOF
$(get_mount_table)
EOF
if [ -n "$PREFERRED" ]; then OTG_MOUNT="$PREFERRED"; OTG_VERIFIED=1; OTG_VERIFY_NOTE="$PREFERRED_NOTE"
elif [ -n "$FALLBACK" ]; then OTG_MOUNT="$FALLBACK"; OTG_VERIFIED=1; OTG_VERIFY_NOTE="$FALLBACK_NOTE"; fi

LOG_DIR=""; MODULES_DIR=""
if [ "$OTG_VERIFIED" -eq 1 ] && [ -n "$OTG_MOUNT" ]; then
    OTG_BASE="$OTG_MOUNT/UTROOT-Sweet"
    MODULES_DIR="$OTG_BASE/modules"; LOG_DIR="$OTG_BASE/logs"
    mkdir -p "$MODULES_DIR" "$LOG_DIR" 2>/dev/null || true
    if [ ! -d "$LOG_DIR" ] || [ ! -w "$LOG_DIR" ]; then
        MODULES_DIR=""; LOG_DIR=""; OTG_VERIFIED=0
        OTG_VERIFY_NOTE="Direktori UTROOT-Sweet/logs tidak tersedia/writable pada mount terverifikasi"
    fi
fi
if [ "$OTG_VERIFIED" -ne 1 ] || [ -z "$LOG_DIR" ]; then
    LOG_DIR="/tmp"; LOG_FILE="/tmp/UTROOT-SETTINGS-CRASH-DIAGNOSTIC-V1.txt"
    echo "PERINGATAN: UUID $OTG_UUID tidak dapat diverifikasi; log disimpan di /tmp"
    [ -n "$OTG_VERIFY_NOTE" ] && echo "PERINGATAN: $OTG_VERIFY_NOTE"
else
    LOG_FILE="$LOG_DIR/UTROOT-SETTINGS-CRASH-DIAGNOSTIC-V1.txt"
fi

say() { echo "$1"; echo "$1" >> "$LOG_FILE" 2>/dev/null || true; }
sec() { say ""; say "===== $1 ====="; }
show_file() { _p="$1"; _n="$2"; if [ -e "$_p" ]; then say "[$_n] ADA: $_p"; else say "[$_n] TIDAK ADA: $_p"; fi; }

say "=== UTROOT SETTINGS CRASH DIAGNOSTIC V1 BEGIN ==="
say "Root: /data (read-only)"
say "Log path: $LOG_FILE"
say "OTG mount: ${OTG_MOUNT:-tidak terdeteksi/terverifikasi}"
say "OTG UUID verified: $OTG_VERIFIED"
say "OTG verify note: ${OTG_VERIFY_NOTE:-tidak ada}"
say "Waktu: $(date 2>/dev/null || echo 'unknown')"

sec "A. IDENTITAS SISTEM"
say "uname: $(uname -a 2>/dev/null || echo gagal)"
say "cmdline: $(cat /proc/1/cmdline 2>/dev/null | tr '\0' ' ' || echo gagal)"
say "os-release: $(cat /data/etc/os-release 2>/dev/null | tr '\n' '|' || echo 'Tidak ada')"
say "mount /data: $(cat /proc/mounts 2>/dev/null | grep ' /data ' | head -1 || echo gagal)"

sec "B. PAKET SETTINGS / LOMIRI (dpkg status, read-only)"
if [ -f /data/var/lib/dpkg/status ]; then
    say "dpkg status: ADA"
    for pkg in lomiri-system-settings system-settings lomiri-system-settings-plugin-* liblomirisystemsettings1 gsettings-ubuntu-schemas accountsservice-ubuntu-schemas ubuntu-touch-settings suru-icon-theme qml-module-ubuntu-components qml-module-ubuntu-connectivity qml-module-ubuntu-onlineaccounts qml-module-gsettings1.0 libqmenumodel0 libqtdbusmock1 libqtdbustest1; do
        # exact package block check
        if grep -q "^Package: $pkg$" /data/var/lib/dpkg/status 2>/dev/null; then
            ver=$(awk -v p="$pkg" 'BEGIN{RS="";FS="\n"} $0 ~ ("(^|\n)Package: " p "(\n|$)") {for(i=1;i<=NF;i++) if($i ~ /^Version:/){sub(/^Version: /,"",$i); print $i; exit}}' /data/var/lib/dpkg/status 2>/dev/null)
            st=$(awk -v p="$pkg" 'BEGIN{RS="";FS="\n"} $0 ~ ("(^|\n)Package: " p "(\n|$)") {for(i=1;i<=NF;i++) if($i ~ /^Status:/){sub(/^Status: /,"",$i); print $i; exit}}' /data/var/lib/dpkg/status 2>/dev/null)
            say "PKG $pkg | version=${ver:-?} | status=${st:-?}"
        fi
    done
    # broader search for lomiri/system-settings related names
    say "--- paket terkait (nama mengandung system-settings/lomiri-system-settings) ---"
    grep "^Package: .*system-settings" /data/var/lib/dpkg/status 2>/dev/null | sort -u | while read -r l; do say "  $l"; done
else
    say "dpkg status: TIDAK ADA (/data/var/lib/dpkg/status)"
fi

sec "C. BINARY / FILE PENTING"
for p in \
  /data/usr/bin/lomiri-system-settings \
  /data/usr/bin/system-settings \
  /data/usr/lib/*/lomiri-system-settings \
  /data/usr/share/lomiri-system-settings \
  /data/usr/share/applications/lomiri-system-settings.desktop \
  /data/usr/share/applications/system-settings.desktop; do
    if ls $p >/dev/null 2>&1; then
        ls -ld $p 2>/dev/null | head -5 | while read -r l; do say "ADA: $l"; done
    else
        say "TIDAK ADA: $p"
    fi
done

sec "D. QML / PLUGIN SETTINGS"
for p in \
  /data/usr/lib/*/qt5/qml/Ubuntu/Connectivity \
  /data/usr/lib/*/qt5/qml/Ubuntu/Connections \
  /data/usr/lib/*/qt5/qml/GSettings.1.0 \
  /data/usr/lib/*/qt5/qml/Ubuntu/Components \
  /data/usr/share/lomiri-system-settings/qml \
  /data/usr/lib/lomiri-system-settings; do
    if ls $p >/dev/null 2>&1; then
        say "ADA: $p"
        ls $p 2>/dev/null | head -20 | while read -r l; do say "  $l"; done
    else
        say "TIDAK ADA: $p"
    fi
done

sec "E. CRASH FILES (apport / whoopsie / systemd-coredump)"
for p in /data/var/crash /data/var/lib/apport/coredump /data/var/lib/systemd/coredump; do
    if [ -d "$p" ]; then
        say "DIR ADA: $p"
        ls -lt "$p" 2>/dev/null | head -20 | while read -r l; do say "  $l"; done
        # show names containing settings
        ls "$p" 2>/dev/null | grep -i "settings" | head -20 | while read -r f; do
            say "  -- CRASH MATCH: $p/$f --"
            head -60 "$p/$f" 2>/dev/null | while read -r l; do say "  $l"; done
        done
    else
        say "DIR TIDAK ADA: $p"
    fi
done

sec "F. LOG APLIKASI SETTINGS (upstart/cache)"
for d in /data/home/phablet/.cache/upstart /data/home/phablet/.cache/lomiri-system-settings /data/home/phablet/.config; do
    if [ -d "$d" ]; then
        say "DIR ADA: $d"
        ls -lt "$d" 2>/dev/null | head -15 | while read -r l; do say "  $l"; done
    else
        say "DIR TIDAK ADA: $d"
    fi
done
# upstart logs for system-settings
for f in /data/home/phablet/.cache/upstart/application-click-lomiri-system-settings*.log /data/home/phablet/.cache/upstart/*system-settings*.log; do
    if [ -f "$f" ]; then
        say "-- LOG: $f --"
        tail -120 "$f" 2>/dev/null | while read -r l; do say "  $l"; done
    fi
done

sec "G. SYSLOG / KERN.LOG (filter crash settings)"
for logf in /data/var/log/syslog /data/var/log/syslog.1 /data/var/log/kern.log /data/var/log/kern.log.1; do
    if [ -f "$logf" ]; then
        sz=$(ls -l "$logf" 2>/dev/null | awk '{print $5}')
        say "FILE: $logf size=${sz:-?}"
        say "  [match settings/segfault/qml/sigabrt] (max 120 baris)"
        grep -Ei "lomiri-system-settings|system-settings|segfault|sigabrt|sigsegv|qml.*error|cannot load|module .* not installed|undefined symbol|qsystemsettings|ofono|connectivity" "$logf" 2>/dev/null | tail -120 | while read -r l; do say "  $l"; done
    else
        say "FILE TIDAK ADA: $logf"
    fi
done

sec "H. JOURNAL (jika ada, read-only listing)"
if [ -d /data/var/log/journal ]; then
    say "journal: ADA"
    ls -lt /data/var/log/journal 2>/dev/null | head -10 | while read -r l; do say "  $l"; done
else
    say "journal: TIDAK ADA"
fi

sec "I. LOKALISASI / LOCALE (sering terkait crash UI)"
say "locale: $(cat /data/etc/default/locale 2>/dev/null | tr '\n' '|' || echo 'tidak ada')"
say "phablet .pam_environment: $( [ -f /data/home/phablet/.pam_environment ] && echo ADA || echo TIDAK-ADA )"
say "phablet .profile: $( [ -f /data/home/phablet/.profile ] && echo ADA || echo TIDAK-ADA )"

sec "SELESAI"
say "Log file: $LOG_FILE"
say "Selesai. Tidak ada perubahan pada /data."
