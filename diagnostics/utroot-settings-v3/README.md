# UTROOT Settings Diagnostic V3

## Overview
Read-only diagnostic script for UTROOT Ubuntu 24.04 on Xiaomi Redmi Note 10 Pro (sweet). 

## Structure
- `diagnostic/diagnostic.sh` - Shell POSIX read-only diagnostic script
- `META-INF/com/google/android/update-binary` - Recovery installer executor
- `META-INF/com/google/android/updater-script` - Edify progress script

## Diagnostic Checks
All checks are READ-ONLY against Ubuntu installation at "/data".

### A. Environment
- Recovery uname, cmdline, mount /data status, filesystem capacity

### B. UTROOT Packages
- dpkg status: lomiri-system-settings, liblomirisystemsettings1 versions

### C. Library & QML
- Qt5 library directory at /data/usr/lib
- Lomiri settings directory at /data/usr/share/lomiri

### D. Settings
- local.prop content (read-only)
- BrightnessItem reference in /data/etc/
- ubuntu.widi.supported status in local.prop

### E. User
- /data/home/phablet existence and permission
- .profile, .cache, .config, .local, .presage presence
- .presage/lm.db existence

### F. Maliit & Presage
- Maliit server executable at /data/usr/bin/maliit-server
- PredictorRegistry occurrences in syslog

### G. Crash Evidence
- syslog size and contents
- kern.log size
- journal availability
- SIGABRT, QML error counts

## OrangeFox Installer
This diagnostic is delivered as a flashable ZIP for OrangeFox Recovery. The ZIP contains:
- `META-INF/com/google/android/update-binary`
- `diagnostic/diagnostic.sh`

The `update-binary` extracts and runs `diagnostic.sh` during recovery session. All filesystem access uses `/data/` prefix.

## Log Output
- Primary: `/data/media/0/UTROOT-SETTINGS-DIAGNOSTIC-V3.txt`
- Fallback: `/tmp/UTROOT-DIAGNOSTIC-V3.txt`

## Build
Built via GitHub Actions workflow `.github/workflows/build-utroot-settings-diagnostic-v3.yml`

## Constraints
- No OS modifications, no package changes, no service restarts
- All diagnostics read-only, no filesystem modifications
- Script extracted and runs in OrangeFox recovery terminal