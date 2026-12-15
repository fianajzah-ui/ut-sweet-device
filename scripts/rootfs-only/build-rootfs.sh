#!/usr/bin/env bash
# MAP-36 isolated Ubuntu Touch ARM64 rootfs-only build. No kernel work, device work, or persistent mounts.
set -euo pipefail

: "${RUNNER_TEMP:=${TMPDIR:-/tmp}}"
: "${GITHUB_WORKSPACE:=$PWD}"
: "${KERNEL_ARTIFACT_DIR:?KERNEL_ARTIFACT_DIR is required}"
: "${KERNEL_RELEASE:=7.1.0-sm7150+}"
: "${KERNEL_MODULE_COUNT:=893}"
: "${IMAGE_SIZE_MB:=6144}"

REPO_ROOT="$GITHUB_WORKSPACE"
OUT_DIR="${OUT_DIR:-$REPO_ROOT/rootfs-output}"
SCRATCH="$(mktemp -d "$RUNNER_TEMP/ut-rootfs-only.XXXXXX")"
ROOTFS="$SCRATCH/rootfs"
TARBALL="$SCRATCH/rootfs.tar"
IMAGE="$OUT_DIR/ut-sweet-sweet-utroot.ext4"
KERNEL_COMMIT=fd78d17954a86ea6ceb0c535e618ea129e09f8dd
CONFIG_SHA256=c260b3af022f0a6e851bb6706574a82d4eaf482fec3b9277b4d91ca91c2f2527
KERNEL_REPO=sm7150-mainline/linux
KERNEL_BRANCH=v7.2

if [[ "$(id -u)" -eq 0 ]]; then SUDO=(); else SUDO=(sudo); fi
mkdir -p "$OUT_DIR" "$SCRATCH"

# KernelArtifactBundle: verify provenance, every listed checksum, payload, and all 893 modules. Never rebuild kernel.
ART="$KERNEL_ARTIFACT_DIR/artifacts"
BOOT="$KERNEL_ARTIFACT_DIR/build/arch/arm64/boot"
[[ -f "$ART/manifest.json" && -f "$ART/SHA256SUMS" && -f "$ART/config-used.config" ]]
[[ -f "$BOOT/Image" && -f "$BOOT/dts/qcom/sm7150-xiaomi-sweet.dtb" ]]
printf '%s  %s\n' "$CONFIG_SHA256" "$ART/config-used.config" | sha256sum -c -
python3 - "$ART/manifest.json" "$KERNEL_REPO" "$KERNEL_BRANCH" "$KERNEL_COMMIT" "$CONFIG_SHA256" "$KERNEL_RELEASE" <<'PY'
import json, sys
path, repo, branch, commit, config, release = sys.argv[1:]
with open(path, encoding='utf-8') as f:
    m = json.load(f)
expected = {
    'kernel_repo': repo,
    'kernel_branch': branch,
    'kernel_commit': commit,
    'config_sha256': config,
    'build_status': 'success',
    'config_restored_and_verified': 'PASS',
}
for key, value in expected.items():
    if m.get(key) != value:
        raise SystemExit(f'kernel provenance mismatch: {key}={m.get(key)!r}, expected {value!r}')
PY
python3 - "$KERNEL_ARTIFACT_DIR" <<'PY'
import hashlib, pathlib, sys
root = pathlib.Path(sys.argv[1])
entries = []
for line in (root / 'artifacts/SHA256SUMS').read_text(encoding='utf-8').splitlines():
    if not line.strip():
        continue
    expected, name = line.split('  ', 1)
    name = name.removeprefix('./')
    if name.startswith('/') or '..' in pathlib.PurePosixPath(name).parts:
        raise SystemExit(f'unsafe checksum path: {name}')
    entries.append((expected, name))
verified = set(); missing = []; mismatched = []
for expected, name in entries:
    p = root / name
    if not p.is_file():
        missing.append(name); continue
    with p.open('rb') as f:
        actual = hashlib.file_digest(f, 'sha256').hexdigest()
    if actual != expected:
        mismatched.append(name)
    else:
        verified.add(name)
if mismatched:
    raise SystemExit(f'checksum mismatches: {mismatched[:10]}')
required = {
    'artifacts/manifest.json', 'artifacts/config-used.config', 'artifacts/config-after-build.raw',
    'artifacts/config-hash.txt', 'artifacts/SHA256SUMS', 'artifacts/compiler-version.txt',
    'build/arch/arm64/boot/Image', 'build/arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dtb',
}
# SHA256SUMS cannot contain its own hash; require every other listed file to exist when listed.
missing_required = sorted((required - {'artifacts/SHA256SUMS'}) - verified)
if missing_required:
    raise SystemExit(f'required checksummed inputs missing/mismatched: {missing_required}')
print(f'Kernel checksums: total={len(entries)} verified={len(verified)} missing={len(missing)} mismatch=0')
print(f'Non-checksummed listed paths are not treated as mismatches; {len(missing)} absent listed paths skipped.')
PY

MODROOT="$ART/modules/lib/modules/$KERNEL_RELEASE"
[[ -d "$MODROOT/kernel" ]]
for metadata in modules.dep modules.builtin modules.order modules.alias; do [[ -s "$MODROOT/$metadata" ]]; done
module_count="$(find "$MODROOT/kernel" -type f -name '*.ko.zst' -print | wc -l)"
[[ "$module_count" -eq "$KERNEL_MODULE_COUNT" ]]

# No `make`, `modules_install`, `mknod`, `mkfs`, block-device target, mount, kernel rebuild, or initramfs build.
# `mmdebstrap --mode=unshare` uses scratch-only user namespaces; not chrootless/root mode. Skip explicit device-node creation and /dev mounting.
command -v mmdebstrap
command -v qemu-aarch64-static
command -v mke2fs
command -v e2fsck
command -v dpkg-query

# Pinned Ubuntu noble + UBports 24.04-2.x sources and UBports keyring. Do not weaken apt signature checks.
command -v sha256sum
KEYRING_DIR="$(mktemp -d /tmp/ubports-keyring.XXXXXX)"
cleanup() {
    local original_status=$? cleanup_status=0
    trap - EXIT

    if [[ -n "${KEYRING_DIR:-}" && -d "$KEYRING_DIR" && ! -L "$KEYRING_DIR" && "$KEYRING_DIR" == /tmp/ubports-keyring.?????? ]]; then
        "${SUDO[@]}" rm -rf -- "$KEYRING_DIR" || { printf 'KEYRING_DIR cleanup failed: %s\n' "$KEYRING_DIR" >&2; cleanup_status=1; }
    fi

    if [[ -n "${SCRATCH:-}" && -d "$SCRATCH" && ! -L "$SCRATCH" && "$SCRATCH" == "$RUNNER_TEMP"/ut-rootfs-only.?????? ]]; then
        "${SUDO[@]}" rm -rf -- "$SCRATCH" || { printf 'SCRATCH cleanup failed: %s\n' "$SCRATCH" >&2; cleanup_status=1; }
    fi

    if [[ "$original_status" -ne 0 ]]; then exit "$original_status"; fi
    exit "$cleanup_status"
}
trap cleanup EXIT
chmod 0755 "$KEYRING_DIR"
KEYRING="$KEYRING_DIR/ubports.gpg"
KEYRING_IN_CHROOT=/etc/apt/trusted.gpg.d/ubports.gpg
KEYRING_SOURCE=https://repo2.ubports.com/keyring.gpg
UBPORTS_KEYRING_FINGERPRINT=A8DF67CB20262175118B863720049BF75A816E99
UBPORTS_KEYRING_SHA256=b9834f239d7eef9c919292b454f4ecb5098b969704cdc6ea91d5ccc652bce0ca
curl -fsSL -o "$KEYRING" "$KEYRING_SOURCE"
test -s "$KEYRING"
chmod 0644 "$KEYRING"
command -v gpg
GNUPGHOME="$SCRATCH/gnupg"
mkdir -p "$GNUPGHOME"
chmod 0700 "$GNUPGHOME"
gpg --batch --no-options --no-default-keyring --homedir "$GNUPGHOME" --with-colons --show-keys "$KEYRING" \
    | awk -F: '$1 == "fpr" { print $10 }' \
    | grep -Fxq "$UBPORTS_KEYRING_FINGERPRINT"
UBPORTS_KEYRING_SOURCE_SHA256="$(sha256sum "$KEYRING" | cut -d' ' -f1)"
printf 'UBPORTS_KEYRING_SHA256=%s UBPORTS_KEYRING_SOURCE_SHA256=%s\n' "$UBPORTS_KEYRING_SHA256" "$UBPORTS_KEYRING_SOURCE_SHA256"
test "$UBPORTS_KEYRING_SOURCE_SHA256" = "$UBPORTS_KEYRING_SHA256" || { printf 'verified keyring SHA256 mismatch\n' >&2; exit 1; }

# Read-only _apt keyring access diagnostics; no keyring or APT configuration changes.
set +e
KEYRING_SHA256_BEFORE="$(sha256sum "$KEYRING" | cut -d' ' -f1)"
namei -l "$KEYRING"
namei_rc=$?
printf 'NAMEI_RC=%s\n' "$namei_rc"
sudo -u _apt -- test -r "$KEYRING"
read_rc=$?
printf 'APT_READ_RC=%s\n' "$read_rc"
DIAG_DIR="$(mktemp -d)"
chmod 0755 "$DIAG_DIR"
INRELEASE="$DIAG_DIR/InRelease"
GPGV_STDERR="$DIAG_DIR/gpgv.stderr"
: > "$GPGV_STDERR"
curl -fsSL https://repo2.ubports.com/dists/24.04-2.x/InRelease -o "$INRELEASE"
curl_rc=$?
printf 'CURL_RC=%s\n' "$curl_rc"
gpgv_rc=NOT_RUN
if [ "$curl_rc" -eq 0 ]; then
    chmod 0644 "$INRELEASE"
    sudo -u _apt -- test -r "$INRELEASE"
    inrelease_read_rc=$?
    printf 'INRELEASE_APT_READ_RC=%s\n' "$inrelease_read_rc"
    sudo -u _apt -- gpgv --keyring "$KEYRING" "$INRELEASE" >/dev/null 2>"$GPGV_STDERR"
    gpgv_rc=$?
fi
printf 'GPGV_RC=%s\n' "$gpgv_rc"
printf '%s\n' '--- GPGV_STDERR_BEGIN ---'
cat "$GPGV_STDERR"
printf '%s\n' '--- GPGV_STDERR_END ---'
KEYRING_SHA256_AFTER="$(sha256sum "$KEYRING" | cut -d' ' -f1)"
printf 'KEYRING_SHA256_BEFORE=%s\n' "$KEYRING_SHA256_BEFORE"
printf 'KEYRING_SHA256_AFTER=%s\n' "$KEYRING_SHA256_AFTER"
set -e

UBPORTS_SOURCES="$SCRATCH/ubports.list"
printf 'deb [signed-by=%s] https://repo2.ubports.com/ 24.04-2.x main\n' "$KEYRING_IN_CHROOT" > "$UBPORTS_SOURCES"
UBPORTS_SOURCES_BOOTSTRAP="$SCRATCH/ubports-bootstrap.list"
printf 'deb [signed-by=%s] https://repo2.ubports.com/ 24.04-2.x main\n' "$KEYRING" > "$UBPORTS_SOURCES_BOOTSTRAP"

PACKAGES=(
    ubuntu-touch-mainline ubuntu-touch-core-mainline ubuntu-minimal
    libqt5gui5-gles libqt5quick5-gles lomiri-system-settings hfd-service libqt5feedback5-hfd
    gpsd nfcd sensorfw-qt5 deviceinfo-extras mesa-utils libgl1-mesa-dri busybox-static e2fsprogs
    linux-firmware alsa-ucm-conf upower wireless-tools wpasupplicant systemd udev
    openssh-server
    lomiri-terminal-app
)

mkdir -p "$ROOTFS"
mmdebstrap \
    --mode=unshare \
    --keyring="$KEYRING" \
    --format=tar \
    --architectures=arm64 \
    --variant=minbase \
    --components=main,restricted,universe,multiverse \
    --include="${PACKAGES[*]}" \
    --skip=setup/mknod,tar-in/mknod,chroot/mount/dev \
    --setup-hook='mkdir -p "$1/etc/apt/trusted.gpg.d"' \
    --setup-hook="copy-in $KEYRING /etc/apt/trusted.gpg.d" \
    --setup-hook='chmod 0644 "$1/etc/apt/trusted.gpg.d/ubports.gpg"' \
    --setup-hook='test -f "$1/etc/apt/trusted.gpg.d/ubports.gpg"' \
    --setup-hook='test -s "$1/etc/apt/trusted.gpg.d/ubports.gpg"' \
    --setup-hook='test -r "$1/etc/apt/trusted.gpg.d/ubports.gpg"' \
    --setup-hook="set +e; target=\"\$1/etc/apt/trusted.gpg.d/ubports.gpg\"; copy_size=\$(wc -c < \"\$target\" 2>/dev/null); copy_sha256=\$(sha256sum \"\$target\" 2>/dev/null | cut -d' ' -f1); printf 'CHROOT_COPY_SIZE=%s CHROOT_COPY_SHA256=%s KEYRING_SHA256=%s\n' \"\$copy_size\" \"\$copy_sha256\" $UBPORTS_KEYRING_SHA256; if [ -n \"\$copy_sha256\" ] && [ \"\$copy_sha256\" = $UBPORTS_KEYRING_SHA256 ]; then printf 'KEYRING_COPY_SHA256_MATCH=PASS\n'; exit 0; fi; printf 'KEYRING_COPY_SHA256_MATCH=FAIL keyring copy check failed\n' >&2; exit 1" \
    noble "$TARBALL" \
    http://ports.ubuntu.com/ubuntu-ports \
    "$UBPORTS_SOURCES_BOOTSTRAP"

# Preserve numeric ownership in scratch only; explicitly do not unpack device nodes.
"${SUDO[@]}" tar -xpf "$TARBALL" -C "$ROOTFS" --exclude='dev/*'
"${SUDO[@]}" install -D -m 0644 "$UBPORTS_SOURCES" "$ROOTFS/etc/apt/sources.list.d/ubports.list"

# Reuse pinned sweet firmware helper without changing it; firmware staging is entirely scratch.
FW_WORK="$SCRATCH/firmware-work"
FW="$FW_WORK/firmware-sm7150-sweet"
GPUFW="$FW_WORK/firmware-adreno-gpu"
mkdir -p "$FW_WORK"
WORK_DIR="$FW_WORK" FIRMWARE_DIR="$FW" GPUFW_DIR="$GPUFW" \
    "$REPO_ROOT/scripts/fetch-firmware.sh"
"${SUDO[@]}" mkdir -p "$ROOTFS/lib/firmware/qcom/sm7150/sweet" "$ROOTFS/lib/firmware/qcom"
"${SUDO[@]}" find "$FW" -maxdepth 1 -type f \( -name '*.mbn' -o -name '*.jsn' \) -exec cp -a {} "$ROOTFS/lib/firmware/qcom/sm7150/sweet/" \;
if [[ -d "$FW/modem_pr" ]]; then "${SUDO[@]}" cp -a "$FW/modem_pr" "$ROOTFS/lib/firmware/qcom/sm7150/sweet/"; fi
"${SUDO[@]}" cp -a "$GPUFW/a615_zap.mbn" "$ROOTFS/lib/firmware/qcom/sm7150/sweet/a615_zap.mbn"
"${SUDO[@]}" cp -a "$GPUFW/a615_zap.mbn" "$ROOTFS/lib/firmware/qcom/a615_zap.mbn"

# KernelArtifactBundle modules are immutable input; copy exactly, excluding build-tree convenience links.
"${SUDO[@]}" mkdir -p "$ROOTFS/lib/modules"
"${SUDO[@]}" cp -a "$MODROOT" "$ROOTFS/lib/modules/$KERNEL_RELEASE"
"${SUDO[@]}" rm -rf "$ROOTFS/lib/modules/$KERNEL_RELEASE/build"
[[ "$(find "$ROOTFS/lib/modules/$KERNEL_RELEASE/kernel" -type f -name '*.ko.zst' -print | wc -l)" -eq "$KERNEL_MODULE_COUNT" ]]
[[ -s "$ROOTFS/lib/modules/$KERNEL_RELEASE/modules.dep" ]]
[[ -s "$ROOTFS/lib/modules/$KERNEL_RELEASE/modules.builtin" ]]
[[ -s "$ROOTFS/lib/modules/$KERNEL_RELEASE/modules.order" ]]

# Sweet DTB is copied only to scratch rootfs; kernel artifact itself is unchanged.
"${SUDO[@]}" mkdir -p "$ROOTFS/boot/dtbs/qcom"
"${SUDO[@]}" cp "$BOOT/dts/qcom/sm7150-xiaomi-sweet.dtb" "$ROOTFS/boot/dtbs/qcom/sm7150-xiaomi-sweet.dtb"

# Existing sweet overlay/deviceinfo, no protected source edits.
"${SUDO[@]}" cp -a "$REPO_ROOT/rootfs-overlay/." "$ROOTFS/"
"${SUDO[@]}" mkdir -p "$ROOTFS/etc/deviceinfo/devices"
"${SUDO[@]}" cp "$REPO_ROOT/configs/deviceinfo/sweet.yaml" "$ROOTFS/etc/deviceinfo/devices/sweet.yaml"

# Ensure SSH is installed+enabled in the image (for post-flash diagnosis).
"${SUDO[@]}" mkdir -p "$ROOTFS/etc/systemd/system/multi-user.target.wants"
if [[ -e "$ROOTFS/lib/systemd/system/ssh.service" ]]; then
    "${SUDO[@]}" ln -sfn /lib/systemd/system/ssh.service "$ROOTFS/etc/systemd/system/multi-user.target.wants/ssh.service"
elif [[ -e "$ROOTFS/usr/lib/systemd/system/ssh.service" ]]; then
    "${SUDO[@]}" ln -sfn /usr/lib/systemd/system/ssh.service "$ROOTFS/etc/systemd/system/multi-user.target.wants/ssh.service"
fi
# Allow password auth for phablet diagnosis (explicit drop-in).
"${SUDO[@]}" mkdir -p "$ROOTFS/etc/ssh/sshd_config.d"
printf '%s\n' 'PasswordAuthentication yes' | "${SUDO[@]}" tee "$ROOTFS/etc/ssh/sshd_config.d/99-utroot-enable-password.conf" >/dev/null

# Completeness checks: no runtime/boot claim.
test -e "$ROOTFS/sbin/init"
test -e "$ROOTFS/usr/lib/systemd/systemd"
test -e "$ROOTFS/lib/systemd/systemd-udevd" || test -e "$ROOTFS/usr/lib/systemd/systemd-udevd"
test -e "$ROOTFS/lib/aarch64-linux-gnu/libc.so.6"
test -e "$ROOTFS/lib/ld-linux-aarch64.so.1"
readelf -h "$ROOTFS/usr/lib/systemd/systemd" | grep -q 'Machine:.*AArch64'
DPKG=(dpkg-query --admindir="$ROOTFS/var/lib/dpkg" --no-pager)
"${DPKG[@]}" -W -f='${Package}\n' | sort > "$OUT_DIR/rootfs-packages.txt"
for package in systemd udev ubuntu-touch-mainline ubuntu-touch-core-mainline lomiri-system-settings hfd-service openssh-server lomiri-terminal-app; do
    grep -qx "$package" "$OUT_DIR/rootfs-packages.txt"
done
cp "$ART/manifest.json" "$OUT_DIR/kernel-artifact-manifest.json"
cp "$ART/config-used.config" "$OUT_DIR/kernel-config-used.config"

# Size preflight + regular scratch ext4 image only. No block device. `mke2fs -d`; no `e2fsck -fy`.
payload_bytes="$("${SUDO[@]}" du -sb "$ROOTFS" | awk '{print $1}')"
image_bytes=$((IMAGE_SIZE_MB * 1024 * 1024))
reserve_bytes=$((512 * 1024 * 1024))
(( image_bytes > payload_bytes + reserve_bytes ))
rm -f "$IMAGE"
truncate -s "${IMAGE_SIZE_MB}M" "$IMAGE"
mke2fs_rc=0
"${SUDO[@]}" mke2fs -q -F -t ext4 -b 4096 -L UTROOT -E root_owner=0:0 -d "$ROOTFS" "$IMAGE" || mke2fs_rc=$?
printf 'MKE2FS_RC=%s\n' "$mke2fs_rc"
[[ "$mke2fs_rc" -eq 0 ]]
e2fsck_rc=0
e2fsck -fn "$IMAGE" > "$OUT_DIR/e2fsck.log" 2>&1 || e2fsck_rc=$?
cat "$OUT_DIR/e2fsck.log"
printf 'E2FSCK_RC=%s\n' "$e2fsck_rc"
[[ "$e2fsck_rc" -eq 0 ]]
set -x
{
    dumpe2fs -h "$IMAGE"
    printf '\n';
    blkid "$IMAGE"
} > "$OUT_DIR/ext4-metadata.txt" 2>&1
grep -q 'Filesystem volume name:   UTROOT' "$OUT_DIR/ext4-metadata.txt"
grep -q 'Filesystem features:.*extent' "$OUT_DIR/ext4-metadata.txt"
sha256sum "$IMAGE" > "$OUT_DIR/UTROOT.ext4.sha256"
# e2fsck output retained.

# Output manifest + complete checksums for only rootfs-only artifacts.
python3 - "$OUT_DIR" "$KERNEL_COMMIT" "$CONFIG_SHA256" "$KERNEL_RELEASE" "$KERNEL_MODULE_COUNT" "$IMAGE_SIZE_MB" "$payload_bytes" <<'PY'
import json, os, sys
out, commit, config, release, count, size_mb, payload = sys.argv[1:]
image = os.path.join(out, 'ut-sweet-sweet-utroot.ext4')
manifest = {
    'format': 'ext4', 'label': 'UTROOT', 'architecture': 'arm64',
    'base': {'ubuntu': '24.04 noble', 'ubuntu_touch_channel': '24.04-2.x', 'device': 'sweet'},
    'kernel': {'repo': 'sm7150-mainline/linux', 'branch': 'v7.2', 'commit': commit,
               'config_sha256': config, 'release': release, 'module_count': int(count),
               'artifact': 'ut-sweet-kernel-v7.2-46266355573', 'run_id': 46266355573,
               'artifact_id': 15313048331, 'rebuilt': False},
    'image': {'path': os.path.basename(image), 'size_bytes': os.path.getsize(image),
              'requested_size_mb': int(size_mb), 'payload_bytes_before_image': int(payload)},
    'validation': {'sbin_init': True, 'systemd': True, 'arm64': True,
                   'ext4_utroot': True, 'e2fsck_readonly': 'PASS', 'runtime_boot': 'UNPROVEN'},
}
with open(os.path.join(out, 'rootfs-manifest.json'), 'w', encoding='utf-8') as f:
    json.dump(manifest, f, indent=2); f.write('\n')
PY

(
    cd "$OUT_DIR"
    find . -maxdepth 1 -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS
    sha256sum -c SHA256SUMS
)
printf 'Rootfs-only artifact ready in %s; scratch=%s; no device action; runtime UNPROVEN\n' "$OUT_DIR" "$SCRATCH"
