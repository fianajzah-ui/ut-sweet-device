#!/sbin/sh
# Prepare one clean Lomiri baseline. Only logging instrumentation + old logs are touched.
set +u

ROOT=${UTROOT_MOUNT:-/data}
ROOT=${ROOT%/}

# Same shared-output routing as utroot-diagnostic-clean.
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
BACKUP="$SHARED/ofox-clean-baseline-$STAMP"
mkdir -p "$BACKUP"

echo "=== UTROOT CLEAN BASELINE BEGIN ==="
echo "ROOT=$ROOT"
echo "SHARED=$SHARED"
echo "BACKUP=$BACKUP"

if [ ! -f "$ROOT/sbin/init" ] && [ ! -L "$ROOT/sbin/init" ]; then
    echo "STOP: UTROOT /sbin/init tidak ditemukan. Set UTROOT_MOUNT."
    exit 1
fi

# Verify write access before changing anything.
WRITE_TEST="$ROOT/.utroot-clean-baseline-write-test"
if ! (touch "$WRITE_TEST" && rm -f "$WRITE_TEST"); then
    echo "STOP: UTROOT tidak bisa ditulis. Mount UTROOT read-write di OrangeFox."
    exit 1
fi

# Print active patches for later comparison; never revert them.
echo "=== PATCH STATE BEFORE (unchanged) ==="
LSC="$ROOT/usr/share/ubuntu-touch-session/lsc-wrapper"
if [ -f "$LSC" ]; then
    grep -nE 'GLIBC_TUNABLES|optional_static_tls|LD_PRELOAD' "$LSC" 2>/dev/null || true
fi
if [ -f "$ROOT/usr/lib/aarch64-linux-gnu/libtls-padding.so" ]; then
    echo "libtls-padding.so=YES"
else
    echo "libtls-padding.so=NO"
fi
echo "Patches lain tidak diubah."

WRAPPER="$ROOT/usr/bin/lomiri-greeter-wrapper"
if [ -f "$WRAPPER" ]; then
    cp -a "$WRAPPER" "$BACKUP/lomiri-greeter-wrapper.current"
    echo "Wrapper backup: $BACKUP/lomiri-greeter-wrapper.current"

    if [ -f "$WRAPPER.bak-before-lddebug-all" ]; then
        cp -a "$WRAPPER" "$BACKUP/lomiri-greeter-wrapper.before-restore"
        cp -a "$WRAPPER.bak-before-lddebug-all" "$WRAPPER"
        echo "RESTORE=lomiri-greeter-wrapper.bak-before-lddebug-all"
    else
        # Keep current wrapper in $BACKUP, then remove only test instrumentation.
        cp -a "$WRAPPER" "$BACKUP/lomiri-greeter-wrapper.before-remove-lddebug"
        if grep -aqE '^export LD_DEBUG=all$|^export LD_DEBUG_VERBOSE=1$' "$WRAPPER"; then
            sed -i '/^export LD_DEBUG=all$/d;/^export LD_DEBUG_VERBOSE=1$/d' "$WRAPPER"
            echo "RESTORE=remove-LD_DEBUG-lines-no-backup"
        else
            echo "RESTORE=already-clean"
        fi
    fi
else
    echo "STOP: $WRAPPER tidak ada."
    exit 1
fi

echo "=== LD_DEBUG CHECK AFTER ==="
if grep -aqE '^export LD_DEBUG=all$' "$WRAPPER"; then echo "LD_DEBUG_ALL=YES"; else echo "LD_DEBUG_ALL=NO"; fi
if grep -aqE '^export LD_DEBUG_VERBOSE=1$' "$WRAPPER"; then echo "LD_DEBUG_VERBOSE=YES"; else echo "LD_DEBUG_VERBOSE=NO"; fi
grep -nE 'LD_DEBUG|LD_DEBUG_VERBOSE' "$WRAPPER" 2>/dev/null || true

if grep -aqE '^export LD_DEBUG=all$|^export LD_DEBUG_VERBOSE=1$' "$WRAPPER"; then
    echo "STOP: instrumentasi LD_DEBUG masih ada. Backup sudah dibuat; periksa wrapper."
    exit 1
fi

LIGHTDM="$ROOT/var/log/lightdm"
LOG_BACKUP="$BACKUP/lightdm.before"
mkdir -p "$LIGHTDM" "$LOG_BACKUP"

if [ -d "$LIGHTDM" ]; then
    # Backup succeeds before any log is truncated.
    if [ -n "$(find "$LIGHTDM" -maxdepth 1 -type f -print 2>/dev/null | head -n 1)" ]; then
        cp -a "$LIGHTDM"/. "$LOG_BACKUP"/ || {
            echo "STOP: backup log gagal; log tidak dikosongkan."
            exit 1
        }
    fi
fi

echo "=== LOG SIZES BEFORE ==="
for log in lightdm.log unity-system-compositor.log seat0-greeter.log; do
    if [ -f "$LIGHTDM/$log" ]; then
        wc -c "$LIGHTDM/$log" 2>/dev/null || true
    fi
done

for log in lightdm.log unity-system-compositor.log seat0-greeter.log; do
    if [ -f "$LIGHTDM/$log" ]; then
        : > "$LIGHTDM/$log"
    fi
done

echo "=== LOG SIZES AFTER ==="
for log in lightdm.log unity-system-compositor.log seat0-greeter.log; do
    if [ -f "$LIGHTDM/$log" ]; then
        wc -c "$LIGHTDM/$log" 2>/dev/null || true
    fi
done

echo "=== NOT TOUCHED ==="
echo "- persistent /var/log/journal (gunakan journalctl -b / -b -1)"
echo "- optional_static_tls / LD_PRELOAD / libtls-padding"
echo "- a615_zap / a615 / a630 / GMU / SQE / GPU"
echo "- ESP / U-Boot / kernel / DTB / rootfs patch lain"
echo "- backups .bak-* lama"

sync 2>/dev/null || true
echo "=== NEXT ==="
echo "1. Reboot satu kali tanpa patch baru."
echo "2. Tunggu Ubuntu loading; sentuh hanya untuk menyalakan layar."
echo "3. Reboot OrangeFox."
echo "4. Flash utroot-diagnostic-recovery-clean.zip."
echo "5. Baca utroot-diagnostic-clean-report.txt di folder output."
echo "=== UTROOT CLEAN BASELINE END ==="
