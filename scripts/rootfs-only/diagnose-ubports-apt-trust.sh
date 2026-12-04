#!/usr/bin/env bash
# Read-only runtime probe executed inside mmdebstrap scratch rootfs.
set -uo pipefail

ROOT=${1:?scratch rootfs required}
CONTEXT=${DIAGNOSTIC_CONTEXT:-SCRATCH}
KEYRING=$ROOT/etc/apt/trusted.gpg.d/ubports.gpg
LIST=$ROOT/etc/apt/sources.list.d/ubports.list
KEYRING_HOST=${UBPORTS_KEYRING_HOST:-unknown}
FINGERPRINT=A8DF67CB20262175118B863720049BF75A816E99
TAG=${DIAGNOSTIC_TAG:-unknown}
TMP=${DIAGNOSTIC_TMP:?DIAGNOSTIC_TMP required}

printf '\n=== RUNTIME DIAGNOSTIC %s ===\n' "$TAG"
printf 'CONTEXT=%s\n' "$CONTEXT"
printf 'ROOT=%s\n' "$ROOT"
printf 'HOST_OS_RELEASE_BEGIN\n'; cat /etc/os-release 2>&1 || true; printf 'HOST_OS_RELEASE_END\n'
printf 'HOST_UNAME='; uname -a 2>&1 || true
printf 'KEYRING_HOST=%s\n' "$KEYRING_HOST"
printf 'KEYRING_INSIDE=%s\n' "$KEYRING"
printf 'APT_CONFIG=%s\n' "${APT_CONFIG-}"
printf 'CONTAINER=%s MMDEBSTRAP_MODE=%s\n' "${container-}" "${MMDEBSTRAP_MODE-}"

printf '%s\n' '--- SCRATCH keyring existence/type/size (host-visible scratch paths; not target-chroot proof) ---'
if [ -e "$KEYRING" ]; then printf 'KEYRING_EXISTS=YES\n'; else printf 'KEYRING_EXISTS=NO\n'; fi
if [ -f "$KEYRING" ]; then printf 'KEYRING_REGULAR=YES\n'; else printf 'KEYRING_REGULAR=NO\n'; fi
if [ -s "$KEYRING" ]; then printf 'KEYRING_NONEMPTY=YES\n'; else printf 'KEYRING_NONEMPTY=NO\n'; fi
if [ -r "$KEYRING" ]; then printf 'KEYRING_CURRENT_USER_READABLE=YES\n'; else printf 'KEYRING_CURRENT_USER_READABLE=NO\n'; fi
stat -c 'KEYRING_MODE=%a KEYRING_UID=%u KEYRING_GID=%g KEYRING_SIZE=%s KEYRING_NAME=%n' "$KEYRING" 2>&1 || true
sha256sum "$KEYRING" 2>&1 || true
printf 'HOST_KEYRING_SHA256_AND_SIZE\n'; stat -c 'SIZE=%s' "$KEYRING_HOST" 2>&1 || true; sha256sum "$KEYRING_HOST" 2>&1 || true
if command -v cmp >/dev/null 2>&1; then cmp -s "$KEYRING_HOST" "$KEYRING"; printf 'SOURCE_DEST_CMP_RC=%s\n' "$?"; fi

printf '%s\n' '--- full OpenPGP fingerprint ---'
if command -v gpg >/dev/null 2>&1; then
  GNUPGHOME=$TMP/probe-gnupg-$TAG
  mkdir -p "$GNUPGHOME"
  chmod 0700 "$GNUPGHOME"
  gpg --batch --no-options --no-default-keyring --homedir "$GNUPGHOME" --with-fingerprint --show-keys "$KEYRING" 2>&1 || true
  FPRS=$(gpg --batch --no-options --no-default-keyring --homedir "$GNUPGHOME" --with-colons --show-keys "$KEYRING" 2>/dev/null | awk -F: '$1=="fpr"{print $10}')
  printf 'ALL_FPRS_BEGIN\n%s\nALL_FPRS_END\n' "$FPRS"
  printf '%s\n' "$FPRS" | grep -Fxq "$FINGERPRINT"; printf 'FINGERPRINT_PIN_RC=%s\n' "$?"
else
  printf 'GPG=NOT FOUND LOCALLY\n'
fi

printf '%s\n' '--- mode and parent ownership chain ---'
D=$KEYRING
while [ -n "$D" ] && [ "$D" != / ]; do
  stat -c 'PATH_MODE=%a UID=%u GID=%g TYPE=%F NAME=%n' "$D" 2>&1 || true
  NEXT=${D%/*}
  [ "$NEXT" = "$D" ] && break
  D=${NEXT:-/}
done
if command -v namei >/dev/null 2>&1; then namei -l "$KEYRING" 2>&1 || true; fi

printf '%s\n' '--- _apt readability: HOST first, TARGET/CHROOT separately ---'
printf 'HOST_APT_PASSWD='; getent passwd _apt 2>&1 || true
if id _apt >/dev/null 2>&1; then printf 'HOST_APT=EXISTS\n'; else printf 'HOST_APT=MISSING\n'; fi
if command -v runuser >/dev/null 2>&1 && id _apt >/dev/null 2>&1; then
  runuser -u _apt -- test -r "$KEYRING"; printf 'HOST_APT_KEYRING_READ_RC=%s\n' "$?"
  runuser -u _apt -- test -r "${KEYRING%/*}"; printf 'HOST_APT_KEYRING_PARENT_READ_RC=%s\n' "$?"
else
  printf 'HOST_APT_RUNUSER_CHECK=NOT AVAILABLE\n'
fi
# Real target account and readability inside a scratch chroot; no global user change.
if command -v chroot >/dev/null 2>&1; then
  chroot "$ROOT" /bin/sh -c '
    printf "TARGET_APT_PASSWD="; getent passwd _apt 2>&1 || true
    if id _apt >/dev/null 2>&1; then printf "TARGET_APT=EXISTS\n"; else printf "TARGET_APT=MISSING\n"; fi
    if command -v runuser >/dev/null 2>&1 && id _apt >/dev/null 2>&1; then
      runuser -u _apt -- test -r /etc/apt/trusted.gpg.d/ubports.gpg; printf "TARGET_APT_KEYRING_READ_RC=%s\n" "$?"
      runuser -u _apt -- test -r /etc/apt/trusted.gpg.d; printf "TARGET_APT_KEYRING_PARENT_READ_RC=%s\n" "$?"
      runuser -u _apt -- test -x /etc/apt/trusted.gpg.d; printf "TARGET_APT_KEYRING_PARENT_SEARCH_RC=%s\n" "$?"
      runuser -u _apt -- test -r /etc/apt; printf "TARGET_APT_PARENT_ETC_APT_READ_RC=%s\n" "$?"
      runuser -u _apt -- test -x /etc/apt; printf "TARGET_APT_PARENT_ETC_APT_SEARCH_RC=%s\n" "$?"
    else
      printf "TARGET_APT_RUNUSER_CHECK=NOT AVAILABLE\n"
    fi
    stat -c "TARGET_KEYRING_MODE=%a TARGET_KEYRING_UID=%u TARGET_KEYRING_GID=%g TARGET_KEYRING_SIZE=%s" /etc/apt/trusted.gpg.d/ubports.gpg 2>&1 || true
    for p in / /etc /etc/apt /etc/apt/trusted.gpg.d; do stat -c "TARGET_PARENT_MODE=%a TARGET_PARENT_UID=%u TARGET_PARENT_GID=%g TARGET_PARENT_TYPE=%F NAME=%n" "$p" 2>&1 || true; done
  ' 2>&1 || true
else
  printf 'TARGET_APT_CHROOT=NOT AVAILABLE\n'
fi

printf '%s\n' '--- actual source list / signed-by ---'
if [ -e "$LIST" ]; then stat -c 'LIST_MODE=%a LIST_UID=%u LIST_GID=%g LIST_SIZE=%s LIST_NAME=%n' "$LIST"; cat "$LIST"; else printf 'LIST=NOT FOUND %s\n' "$LIST"; fi
printf 'OTHER_SOURCES_BEGIN\n'
find "$ROOT/etc/apt" -maxdepth 3 -type f \( -name '*.list' -o -name '*.sources' \) -not -name 'ubports.list' -print -exec cat {} \; 2>&1 || true
printf 'OTHER_SOURCES_END\n'

printf '%s\n' '--- active APT configuration: HOST view then TARGET/CHROOT ---'
printf 'APT_CONFIG=%s\n' "${APT_CONFIG-}"
printf 'MMDEBSTRAP_APT_CONFIG=%s\n' "${MMDEBSTRAP_APT_CONFIG-}"
printf 'HOST_APT_CONFIG_VERSION='; apt-config --version 2>&1 | head -n 1 || true
if [ -n "${APT_CONFIG-}" ]; then printf 'APT_CONFIG_FILE='; stat -c '%n size=%s mode=%a uid=%u gid=%g' "$APT_CONFIG" 2>&1 || true; fi
printf '%s\n' 'HOST_APT_CONFIG_BEGIN'; apt-config dump 2>&1 || true; printf '%s\n' 'HOST_APT_CONFIG_END'
printf '%s\n' 'SCRATCH_APT_CONFIG_FILE='; stat -c '%n size=%s mode=%a uid=%u gid=%g' "$ROOT/apt.conf" 2>&1 || true
printf '%s\n' 'SCRATCH_APT_CONFIG_BEGIN'; cat "$ROOT/apt.conf" 2>&1 || true; printf '%s\n' 'SCRATCH_APT_CONFIG_END'
if command -v chroot >/dev/null 2>&1; then
  printf '%s\n' 'TARGET_APT_CONFIG_BEGIN'
  chroot "$ROOT" /bin/sh -c 'APT_CONFIG=/apt.conf apt-config dump' 2>&1 || true
  printf '%s\n' 'TARGET_APT_CONFIG_END'
  printf 'TARGET_APT_CONFIG_VERSION='; chroot "$ROOT" apt-config --version 2>&1 | head -n 1 || true
fi
printf 'TARGET_Dir::Etc=see TARGET_APT_CONFIG_BEGIN/END\n'
printf 'TARGET_Dir::Etc::trusted=see TARGET_APT_CONFIG_BEGIN/END\n'
printf 'TARGET_Dir::Etc::trustedparts=see TARGET_APT_CONFIG_BEGIN/END\n'
printf '%s\n' '--- signature settings in scratch config ---'
grep -Ei 'trusted|insecure|unauthenticated|weak|signed-by|APT::Key|Dir::Etc' "$ROOT/apt.conf" "$ROOT/etc/apt" -R 2>/dev/null || true
printf 'NO_TRUST_BYPASS_CONFIG=CHECKED\n'
printf '=== END RUNTIME DIAGNOSTIC %s ===\n' "$TAG"
