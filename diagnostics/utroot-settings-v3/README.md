# UTROOT Settings Diagnostic V3

## Overview
Read-only diagnostic script for UTROOT Ubuntu 24.04 on Xiaomi Redmi Note 10 Pro (sweet).

## Structure
- `diagnostic/diagnostic.sh` - POSIX shell read-only diagnostic script
- `META-INF/com/google/android/update-binary` - Recovery installer executor
- `META-INF/com/google/android/updater-script` - Edify script

## Diagnostic Scope (read-only)
All checks read from Ubuntu installation under `/data/...` only. No files in `/data` are modified.

### A. Environment
- `uname`, `/proc/1/cmdline`, `/proc/mounts` entry for `/data`, `df - /data`, `/data/etc/os-release`

### B. UTROOT Packages
- `/data/var/lib/dpkg/status` presence
- `lomiri-system-settings` and `liblomirisystemsettings1` version lookup

### C. Library & QML
- `/data/usr/lib` presence
- `/data/usr/share/lomiri` presence

### D. Settings
- `/data/data/local.prop` (read-only)
- `BrightnessItem` reference under `/data/etc/`
- `ubuntu.widi.supported` in `local.prop`

### E. User
- `/data/home/phablet` existence/permission
- `.profile`, `.cache`, `.config`, `.local`, `.presage`
- `.presage/lm.db`

### F. Maliit & Presage
- `/data/usr/bin/maliit-server` presence
- `PredictorRegistry` count in `/data/var/log/syslog`

### G. Crash Evidence
- syslog/kern.log size, journal availability
- SIGABRT and QML error counts in syslog

## Output Locations
- ZIP module (canonical): `/storage/1234-5678/UTROOT-Sweet/modules/utroot-settings-diagnostic-v3.zip`
- Diagnostic log: `/storage/1234-5678/UTROOT-Sweet/logs/UTROOT-SETTINGS-DIAGNOSTIC-V3.txt`
- Installer log: `/storage/1234-5678/UTROOT-Sweet/logs/UTROOT-SETTINGS-DIAGNOSTIC-V3-INSTALLER.txt`
- Fallback (if OTG/UUID cannot be verified or dirs unavailable): `/tmp/UTROOT-SETTINGS-DIAGNOSTIC-V3.txt` and `/tmp/UTROOT-SETTINGS-DIAGNOSTIC-V3-INSTALLER.txt`

## OTG/UUID Validation (limitation)
The script checks active mounts from `/proc/self/mountinfo` or `/proc/mounts` and then attempts to verify volume identity for UUID `1234-5678` using available evidence (`/dev/block/by-uuid/` or `blkid` when present). It does **not** treat the mountpoint name `/storage/1234-5678` as proof of filesystem UUID. If UUID cannot be verified reliably, validation fails and the script falls back to `/tmp` with a warning. This is intentional to avoid false claims.

## Constraints
- No OS modifications, no package changes, no service restarts
- No chmod/chown/rm/mv/sed/mount/fsck on `/data`
- No kernel/boot/DTB/touch configuration changes
- No flash performed during audit

## Build
Built via GitHub Actions workflow `.github/workflows/build-utroot-settings-diagnostic-v3.yml` (workflow_dispatch, branch `build-v3`). GitHub artifact availability depends on the workflow being registered on the default branch; see audit report.
