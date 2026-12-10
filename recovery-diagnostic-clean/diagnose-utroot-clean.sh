#!/sbin/sh
# Targeted read-only UTROOT diagnostic. Never formats, flashes, remounts rw, or changes services.
set +u

# Output location is injected by update-binary from the source ZIP directory when available.
# Do not silently prefer internal shared storage; explicit override wins, then source ZIP dir,
# then conventional recovery shared storage. SHARED can also be supplied by the caller.
if [ -n "${UTROOT_DIAGNOSTIC_SHARED:-}" ]; then
    SHARED=$UTROOT_DIAGNOSTIC_SHARED
elif [ -n "${SHARED:-}" ]; then
    SHARED=$SHARED
elif [ -d /sdcard1 ]; then
    SHARED=/sdcard1
elif [ -d /sdcard ]; then
    SHARED=/sdcard
else
    SHARED=/tmp
fi
OUT_DIR="$SHARED/utroot-diagnostic-clean"
OUT="$SHARED/utroot-diagnostic-clean-report.txt"
FILTERED="$OUT_DIR/filtered"
LIGHTDM_OUT="$FILTERED/lightdm"
UNITY_OUT="$FILTERED/unity-system-compositor"
GREETER_OUT="$FILTERED/seat0-greeter"
JOURNAL_OUT="$FILTERED/journal"

mkdir -p "$FILTERED" "$LIGHTDM_OUT" "$UNITY_OUT" "$GREETER_OUT" "$JOURNAL_OUT"
: > "$OUT"
exec 3>&1
exec 1>"$OUT" 2>&1

# Only concrete diagnostic hits. Never match broad `ERROR`, `Mir`, `Lomiri`, `EGL`, or `render`
# because a huge `LD_DEBUG=all` stream contains those words in symbol/relocation lines.
RELEVANT='cannot allocate memory in static TLS block|Failed to load hybris linker|q\.so.*cannot allocate|dlopen failed: library|failed to load bionic libc\.so|libcutils\.so.*not found|maliit-server|mir_socket.*No such file|mir_socket.*not found|kill.*No such process|SIGSEGV|Segmentation fault|terminated with signal 11|signal 11|terminated with signal|Failed to set (the )?current VT mode|Failed to set current VT mode|Failed to start.*greeter|Greeter.*failed|failed to start a greeter|Mesa/NativeSurface|MESA( error)?:.*(ENXIO|allocation failed|get_param|failed)|MESA.*(ENXIO|allocation failed|get_param.*failed)|mirserver.*(ERROR|Failed)|EGL.*failed|DRM.*failed|KMS.*failed|a615.*(error|failed|Unable|Cannot)|a630.*(error|failed)|GMU.*(error|failed)|SQE.*(error|failed)|gpu hw init failed|Unable to load.*a615|Cannot.*a615|ENXIO.*fd_pipe|fd_pipe_new2.*allocation failed|No EDID.*Unable|Unable to determine the current display mode'
LD_DEBUG_LINE='^[[:space:]]*[0-9]+:[[:space:]]*'

log_section() { printf '\n===== %s =====\n' "$*"; }
have() { command -v "$1" >/dev/null 2>&1; }

mounted_at() {
    wanted=$1
    [ -f /proc/mounts ] || return 1
    while read -r _mnt_a mnt_b _mnt_c; do
        [ "$mnt_b" = "$wanted" ] && return 0
    done < /proc/mounts
    return 1
}

mounted_device_root() {
    md_dev=$1
    md_dev_real=$(readlink -f "$md_dev" 2>/dev/null || true)
    md_dev_base=${md_dev##*/}
    [ -n "$md_dev" ] || return 1

    while read -r md_src md_dst md_rest; do
        [ -n "$md_dst" ] || continue
        md_src_real=$(readlink -f "$md_src" 2>/dev/null || true)
        md_src_base=${md_src##*/}
        if [ "$md_src" = "$md_dev" ] || [ "$md_src_base" = "$md_dev_base" ]; then
            printf '%s\n' "$md_dst"; return 0
        fi
        if [ -n "$md_dev_real" ] && [ -n "$md_src_real" ] && [ "$md_src_real" = "$md_dev_real" ]; then
            printf '%s\n' "$md_dst"; return 0
        fi
    done < /proc/mounts
    return 1
}

device_label() {
    dl_dev=$1
    dl_label=""
    if have blkid; then dl_label=$(blkid -s LABEL -o value "$dl_dev" 2>/dev/null || true); fi
    if [ -z "$dl_label" ] && have tune2fs; then
        dl_label=$(tune2fs -l "$dl_dev" 2>/dev/null | sed -n 's/^Filesystem volume name:[[:space:]]*//p' | head -n 1 || true)
    fi
    printf '%s\n' "$dl_label"
}

find_utroot_device() {
    if [ -n "${UTROOT_DEV:-}" ]; then printf '%s\n' "$UTROOT_DEV"; return 0; fi
    if have blkid; then
        found=$(blkid -o device -t LABEL=UTROOT -t TYPE=ext4 2>/dev/null || true)
        [ -n "$found" ] && { printf '%s\n' "$found"; return 0; }
    fi
    if have findfs; then
        found=$(findfs LABEL=UTROOT 2>/dev/null || true)
        [ -n "$found" ] && { printf '%s\n' "$found"; return 0; }
    fi
    if have blkid || have tune2fs; then
        for candidate in /dev/block/* /dev/sd* /dev/mmcblk*; do
            [ -b "$candidate" ] || continue
            [ "$(device_label "$candidate")" = UTROOT ] || continue
            printf '%s\n' "$candidate"; return 0
        done
    fi
    [ -b /dev/block/sda34 ] && { printf '%s\n' /dev/block/sda34; return 0; }
    [ -b /dev/sda34 ] && { printf '%s\n' /dev/sda34; return 0; }
    return 1
}

filter_stream() {
    grep -a -vE "$LD_DEBUG_LINE" 2>/dev/null | grep -aEi "$RELEVANT" 2>/dev/null || true
}

save_head_tail() {
    input=$1
    prefix=$2
    if [ ! -f "$input" ]; then return 0; fi

    # Stream input. Never make a full cleaned copy or archive loader relocation dumps.
    filter_stream < "$input" | head -n 300 > "$prefix.first-relevant.txt"
    filter_stream < "$input" | tail -n 300 > "$prefix.last-relevant.txt"
}

count_match() {
    pattern=$1
    input=$2
    if [ ! -f "$input" ]; then printf '0\n'; return 0; fi
    tr -d '\000' < "$input" 2>/dev/null | grep -aEi "$pattern" 2>/dev/null | wc -l
}

ROOT=${UTROOT_MOUNT:-/mnt/UTROOT-DIAG}
OWNED=0
DEV=${UTROOT_DEV:-}

log_section "RECOVERY + KERNEL"
date 2>/dev/null || true
id
uname -a 2>/dev/null || true
cat /proc/cmdline 2>/dev/null || true

log_section "TOOLS"
for tool in sh tar mount umount blkid findfs tune2fs journalctl grep sed head tail tr wc sha256sum chroot; do
    if have "$tool"; then echo "OK $tool=$(command -v "$tool")"; else echo "NO $tool"; fi
done

log_section "PROC MOUNTS (filtered)"
grep -Ei 'UTROOT|sda34|sdc57|mmcblk0p|/data[[:space:]]|/mnt[[:space:]]' /proc/mounts 2>/dev/null | head -n 100 || true

if [ -z "$DEV" ]; then DEV=$(find_utroot_device || true); fi
if [ -n "$DEV" ] && [ -z "${UTROOT_MOUNT:-}" ]; then
    existing_root=$(mounted_device_root "$DEV" || true)
    if [ -n "$existing_root" ]; then ROOT=$existing_root; echo "Using existing UTROOT mountpoint=$ROOT"; fi
fi

echo "UTROOT_DEV=$DEV"
echo "ROOT_MOUNT=$ROOT"

if [ -n "$DEV" ]; then
    log_section "UTROOT FILESYSTEM HEADER"
    if have tune2fs; then tune2fs -l "$DEV" 2>&1 | head -n 45 || true; fi
    echo "device_label=$(device_label "$DEV")"
fi

mkdir -p "$ROOT"
if mounted_at "$ROOT"; then
    echo "UTROOT already mounted at $ROOT"
elif [ -n "$DEV" ]; then
    if mount -t ext4 -o ro "$DEV" "$ROOT"; then OWNED=1; echo "mounted read-only"; else echo "mount read-only failed"; fi
fi

if [ -f "$ROOT/sbin/init" ] || [ -L "$ROOT/sbin/init" ]; then
    LIGHTDM="$ROOT/var/log/lightdm"

    log_section "ROOTFS IDENTITY"
    ls -l "$ROOT/sbin/init" "$ROOT/sbin" 2>/dev/null || true
    cat "$ROOT/etc/os-release" 2>/dev/null || true

    log_section "SYSTEMD TARGET"
    systemctl_target=$(readlink -f "$ROOT/etc/systemd/system/default.target" 2>/dev/null || true)
    echo "default.target=$systemctl_target"
    ls -l "$ROOT/lib/systemd/system/graphical.target" "$ROOT/lib/systemd/system/multi-user.target" 2>/dev/null || true
    echo "graphical.target wants:"; find "$ROOT/etc/systemd/system/graphical.target.wants" -maxdepth 1 -print 2>/dev/null | head -n 50 || true
    echo "multi-user.target wants:"; find "$ROOT/etc/systemd/system/multi-user.target.wants" -maxdepth 1 -print 2>/dev/null | head -n 50 || true

    log_section "LIGHTDM + LOMIRI UNITS"
    for unit in lightdm.service display-manager.service lomiri.service lomiri-system-compositor.service mir.service graphical.target multi-user.target getty.target; do
        echo "--- $unit ---"
        ls -l "$ROOT/usr/lib/systemd/system/$unit" "$ROOT/lib/systemd/system/$unit" "$ROOT/etc/systemd/system/$unit" 2>/dev/null || true
    done

    log_section "ACTIVE INSTRUMENTATION + PATCH CHECK"
    WRAPPER="$ROOT/usr/bin/lomiri-greeter-wrapper"
    LSC="$ROOT/usr/share/ubuntu-touch-session/lsc-wrapper"
    if [ -f "$WRAPPER" ]; then
        cp -a "$WRAPPER" "$FILTERED/lomiri-greeter-wrapper.current" 2>/dev/null || true
        if grep -aqE '^export LD_DEBUG=all$' "$WRAPPER"; then echo "LD_DEBUG_ALL=YES"; else echo "LD_DEBUG_ALL=NO"; fi
        if grep -aqE '^export LD_DEBUG_VERBOSE=1$' "$WRAPPER"; then echo "LD_DEBUG_VERBOSE=YES"; else echo "LD_DEBUG_VERBOSE=NO"; fi
        grep -nE 'LD_DEBUG|LD_DEBUG_VERBOSE' "$WRAPPER" 2>/dev/null || true
        if [ -f "$WRAPPER.bak-before-lddebug-all" ]; then echo "BACKUP lomiri-greeter-wrapper.bak-before-lddebug-all=YES"; else echo "BACKUP lomiri-greeter-wrapper.bak-before-lddebug-all=NO"; fi
    else
        echo "lomiri-greeter-wrapper=NO"
    fi
    if [ -f "$LSC" ]; then
        cp -a "$LSC" "$FILTERED/lsc-wrapper.current" 2>/dev/null || true
        grep -nE 'GLIBC_TUNABLES|optional_static_tls|LD_PRELOAD' "$LSC" 2>/dev/null || true
    fi
    if [ -f "$ROOT/usr/lib/aarch64-linux-gnu/libtls-padding.so" ]; then echo "libtls-padding.so=YES"; else echo "libtls-padding.so=NO"; fi

    log_section "FILTERED LIGHTDM"
    save_head_tail "$LIGHTDM/lightdm.log" "$LIGHTDM_OUT/lightdm"
    cat "$LIGHTDM_OUT/lightdm.first-relevant.txt" "$LIGHTDM_OUT/lightdm.last-relevant.txt" 2>/dev/null || true

    log_section "FILTERED UNITY-SYSTEM-COMPOSITOR"
    save_head_tail "$LIGHTDM/unity-system-compositor.log" "$UNITY_OUT/unity-system-compositor"
    cat "$UNITY_OUT/unity-system-compositor.first-relevant.txt" "$UNITY_OUT/unity-system-compositor.last-relevant.txt" 2>/dev/null || true

    log_section "FILTERED GREETER (NO LD_DEBUG RELOCATIONS)"
    echo "seat0-greeter original size (not copied):"
    wc -c "$LIGHTDM/seat0-greeter.log" 2>/dev/null || true
    save_head_tail "$LIGHTDM/seat0-greeter.log" "$GREETER_OUT/seat0-greeter"
    echo "--- first relevant ---"; head -n 120 "$GREETER_OUT/seat0-greeter.first-relevant.txt" 2>/dev/null || true
    echo "--- last relevant ---"; tail -n 120 "$GREETER_OUT/seat0-greeter.last-relevant.txt" 2>/dev/null || true

    log_section "ACCUMULATED LOG COUNTS (NOT NECESSARILY FRESH BOOT)"
    echo "q_tls=$(count_match 'cannot allocate memory in static TLS block' "$LIGHTDM/seat0-greeter.log")"
    echo "libcutils=$(count_match 'libcutils\.so.*not found' "$LIGHTDM/seat0-greeter.log")"
    echo "maliit=$(count_match 'maliit-server' "$LIGHTDM/seat0-greeter.log")"
    echo "sigsegv=$(count_match 'SIGSEGV|terminated with signal 11|signal 11' "$LIGHTDM/lightdm.log")"
    echo "enxio=$(count_match 'ENXIO|No such device or address|fd_pipe_new2' "$LIGHTDM/unity-system-compositor.log")"
    echo "a615=$(count_match 'a615|a630|GMU|SQE' "$LIGHTDM/unity-system-compositor.log")"

    log_section "JOURNALCTL OFFLINE — FILTERED PREVIOUS BOOT"
    if have journalctl; then
        journalctl --root="$ROOT" -b -1 -n 300 -o short-monotonic 2>&1 | filter_stream | head -n 300 \
            > "$JOURNAL_OUT/journal-previous-boot.filtered.txt" || true
        cat "$JOURNAL_OUT/journal-previous-boot.filtered.txt" 2>/dev/null || true

        journalctl --root="$ROOT" -b -1 -n 300 -o short-monotonic \
            -u lightdm.service -u lomiri.service -u lomiri-system-compositor.service -u mir.service 2>&1 \
            | filter_stream | head -n 300 > "$JOURNAL_OUT/lomiri-previous-boot.filtered.txt" || true
        echo "--- Lomiri units ---"; cat "$JOURNAL_OUT/lomiri-previous-boot.filtered.txt" 2>/dev/null || true

        journalctl --root="$ROOT" -b -1 -n 300 -o short-monotonic -k 2>&1 \
            | filter_stream | head -n 300 > "$JOURNAL_OUT/kernel-previous-boot.filtered.txt" || true
        echo "--- Kernel ---"; cat "$JOURNAL_OUT/kernel-previous-boot.filtered.txt" 2>/dev/null || true
    else
        echo "journalctl tidak tersedia; lihat filtered LightDM logs."
    fi

    log_section "FIRMWARE KEY FILES"
    FW="$ROOT/lib/firmware/qcom/sm7150/xiaomi/sweet"
    for f in a615_zap.mbn adsp.mbn cdsp.mbn ipa_fws.mbn modem.mbn venus.mbn wlanmdsp.mbn; do
        if [ -f "$FW/$f" ]; then echo "OK $f"; else echo "NO $f"; fi
    done
    if [ -f "$FW/a615_zap.mbn" ] && have sha256sum; then sha256sum "$FW/a615_zap.mbn"; fi
    if [ -f "$FW/a615_zap.mbn.bak-before-sweet" ]; then echo "BACKUP a615_zap.mbn.bak-before-sweet=YES"; else echo "BACKUP a615_zap.mbn.bak-before-sweet=NO"; fi

    # Only targeted filtered output is archived. Never tar the full /var/log or huge LD_DEBUG log.
    if have tar; then
        tar -czf "$OUT_DIR/targeted-logs.tar.gz" -C "$OUT_DIR" filtered 2>/dev/null || true
    fi
else
    log_section "UTROOT NOT MOUNTED OR /sbin/init MISSING"
    echo "Periksa DEV, mount, /sbin/init. Tidak melakukan perbaikan."
fi

sync 2>/dev/null || true
if [ "$OWNED" -eq 1 ]; then umount "$ROOT" 2>/dev/null || true; fi

echo
echo "REPORT=$OUT"
echo "LOGS=$FILTERED"
echo "TARGETED_LOGS=$OUT_DIR/targeted-logs.tar.gz"
echo "ORIGINAL_SEAT0_GREETER_NOT_COPIED=1"
echo "Diagnostic report: $OUT" >&3
