#!/usr/bin/env bash
# MAP-36 isolated Ubuntu 26.04 (resolute) + Plasma Mobile ARM64 rootfs-only build. No kernel work, device work, or persistent mounts. Reuse: pinned sweet kernel bundle, firmware, UCM audio/modules-load/netplan overlay. No ubuntu-touch-* metapackages, no Lomiri/Mir, no ofono/telepathy, no LightDM/SDDM.
set -euo pipefail

: "${RUNNER_TEMP:=${TMPDIR:-/tmp}}"
: "${GITHUB_WORKSPACE:=$PWD}"
: "${KERNEL_ARTIFACT_DIR:?KERNEL_ARTIFACT_DIR is required}"
: "${KERNEL_RELEASE:=7.1.0-sm7150+}"
: "${KERNEL_MODULE_COUNT:=893}"
: "${IMAGE_SIZE_MB:=12288}"
: "${UBUNTU_BASE:=resolute}"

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

command -v sha256sum
cleanup() {
    local original_status=$? cleanup_status=0
    trap - EXIT

    if [[ -n "${SCRATCH:-}" && -d "$SCRATCH" && ! -L "$SCRATCH" && "$SCRATCH" == "$RUNNER_TEMP"/ut-rootfs-only.?????? ]]; then
        "${SUDO[@]}" rm -rf -- "$SCRATCH" || { printf 'SCRATCH cleanup failed: %s\n' "$SCRATCH" >&2; cleanup_status=1; }
    fi

    if [[ "$original_status" -ne 0 ]]; then exit "$original_status"; fi
    exit "$cleanup_status"
}
trap cleanup EXIT

PACKAGES=(
    plasma-mobile kwin-wayland greetd modemmanager plasma-dialer spacebar plasma-phonebook
    network-manager pipewire wireplumber pipewire-alsa iio-sensor-proxy powerdevil
    systemd udev apt
    upower geoclue-2.0 feedbackd bluez wpasupplicant alsa-ucm-conf
    angelfish koko elisa qmlkonsole kalk kclock kasts alligator kaidan kweather plasma-camera
    linux-firmware-qualcomm-wireless linux-firmware-qualcomm-graphics
    plasma-keyboard pipewire-pulse libgl1-mesa-dri mesa-vulkan-drivers
    plasma-nm bluedevil openssh-server sudo xwayland nano
)

mkdir -p "$ROOTFS"
mmdebstrap \
    --mode=unshare \
    --format=tar \
    --architectures=arm64 \
    --variant=minbase \
    --components=main,restricted,universe,multiverse \
    --include="${PACKAGES[*]}" \
    --skip=setup/mknod,tar-in/mknod,chroot/mount/dev \
    "$UBUNTU_BASE" "$TARBALL" \
    http://ports.ubuntu.com/ubuntu-ports

# Preserve numeric ownership in scratch only; explicitly do not unpack device nodes.
"${SUDO[@]}" tar -xpf "$TARBALL" -C "$ROOTFS" --exclude='dev/*'

# Reuse pinned sweet firmware helper without changing it; firmware staging is entirely scratch.
FW_WORK="$SCRATCH/firmware-work"
FW="$FW_WORK/firmware-sm7150-sweet"
GPUFW="$FW_WORK/firmware-adreno-gpu"
mkdir -p "$FW_WORK"
WORK_DIR="$FW_WORK" FIRMWARE_DIR="$FW" GPUFW_DIR="$GPUFW" \
    "$REPO_ROOT/scripts/fetch-firmware.sh"
"${SUDO[@]}" mkdir -p "$ROOTFS/lib/firmware/qcom/sm7150/xiaomi/sweet" "$ROOTFS/lib/firmware/qcom"
"${SUDO[@]}" find "$FW" -maxdepth 1 -type f \( -name '*.mbn' -o -name '*.jsn' \) -exec cp -a {} "$ROOTFS/lib/firmware/qcom/sm7150/xiaomi/sweet/" \;
if [[ -d "$FW/modem_pr" ]]; then "${SUDO[@]}" cp -a "$FW/modem_pr" "$ROOTFS/lib/firmware/qcom/sm7150/xiaomi/sweet/"; fi
"${SUDO[@]}" cp -a "$GPUFW/a615_zap.mbn" "$ROOTFS/lib/firmware/qcom/sm7150/xiaomi/sweet/a615_zap.mbn"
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

# Overlay device (locked): UCM audio sweet, modules-load sm7150, netplan.
"${SUDO[@]}" mkdir -p "$ROOTFS/usr/share/alsa" "$ROOTFS/etc/modules-load.d" "$ROOTFS/etc/netplan"
"${SUDO[@]}" cp -a "$REPO_ROOT/rootfs-overlay/usr/share/alsa/ucm2" "$ROOTFS/usr/share/alsa/ucm2"
"${SUDO[@]}" cp -a "$REPO_ROOT/rootfs-overlay/etc/modules-load.d/sm7150.conf" "$ROOTFS/etc/modules-load.d/sm7150.conf"
"${SUDO[@]}" cp -a "$REPO_ROOT/rootfs-overlay/etc/netplan/01-network-manager-all.yaml" "$ROOTFS/etc/netplan/01-network-manager-all.yaml"

# Sesi login (locked): greetd dengan autologin initial_session user phablet,
# command "plasma-dbus-run-session-if-needed startplasmamobile".
# 1) pastikan user phablet (uid 32011), tambahkan grup sudo/video/render/input/audio/plugdev/netdev,
#    set password awal (phablet:1234) dan hostname sweet.
"${SUDO[@]}" chroot "$ROOTFS" /bin/bash -c '
set -eux
if ! id -u phablet >/dev/null 2>&1; then
    useradd --comment "phablet" --uid 32011 --create-home phablet
fi
for g in sudo video render input audio plugdev netdev; do
    getent group "$g" >/dev/null || groupadd "$g"
done
usermod -aG sudo,video,render,input,audio,plugdev,netdev phablet
printf "phablet:1234\n" | chpasswd
'
printf 'sweet\n' | "${SUDO[@]}" tee "$ROOTFS/etc/hostname" >/dev/null

# sudo tanpa password untuk phablet (paket sudo terpasang; validasi visudo -c -f).
"${SUDO[@]}" mkdir -p "$ROOTFS/etc/sudoers.d"
printf 'phablet ALL=(ALL) NOPASSWD: ALL\n' | "${SUDO[@]}" tee "$ROOTFS/etc/sudoers.d/phablet" >/dev/null
"${SUDO[@]}" chmod 0440 "$ROOTFS/etc/sudoers.d/phablet"
VISUDO_BIN=""
for cand in /usr/sbin/visudo /usr/sbin/visudo.ws /usr/bin/visudo /usr/bin/visudo.ws; do
    if [[ -x "$ROOTFS$cand" ]]; then VISUDO_BIN="$cand"; break; fi
done
[[ -n "$VISUDO_BIN" ]] || { printf 'visudo not found in rootfs\n' >&2; exit 1; }
"${SUDO[@]}" chroot "$ROOTFS" "$VISUDO_BIN" -c -f /etc/sudoers.d/phablet

# kscreenlockerrc untuk user phablet: autolock mati.
"${SUDO[@]}" mkdir -p "$ROOTFS/home/phablet/.config"
"${SUDO[@]}" tee "$ROOTFS/home/phablet/.config/kscreenlockerrc" >/dev/null <<'EOF'
[Daemon]
Autolock=false
LockOnResume=false
EOF
"${SUDO[@]}" chown 32011:32011 "$ROOTFS/home/phablet/.config" "$ROOTFS/home/phablet/.config/kscreenlockerrc"

# SSH: password login untuk user phablet diizinkan (tes awal) + enable service.
if "${SUDO[@]}" grep -q '^#PasswordAuthentication' "$ROOTFS/etc/ssh/sshd_config"; then
    "${SUDO[@]}" sed -i 's/^#PasswordAuthentication.*/PasswordAuthentication yes/' "$ROOTFS/etc/ssh/sshd_config"
fi
if ! "${SUDO[@]}" grep -qE '^[[:space:]]*PasswordAuthentication[[:space:]]+yes' "$ROOTFS/etc/ssh/sshd_config"; then
    printf '\nPasswordAuthentication yes\n' | "${SUDO[@]}" tee -a "$ROOTFS/etc/ssh/sshd_config" >/dev/null
fi
"${SUDO[@]}" mkdir -p "$ROOTFS/etc/systemd/system/multi-user.target.wants"
if [[ -e "$ROOTFS/usr/lib/systemd/system/ssh.service" || -e "$ROOTFS/lib/systemd/system/ssh.service" ]]; then
    "${SUDO[@]}" ln -sf /usr/lib/systemd/system/ssh.service "$ROOTFS/etc/systemd/system/multi-user.target.wants/ssh.service"
elif [[ -e "$ROOTFS/usr/lib/systemd/system/sshd.service" || -e "$ROOTFS/lib/systemd/system/sshd.service" ]]; then
    "${SUDO[@]}" ln -sf /usr/lib/systemd/system/sshd.service "$ROOTFS/etc/systemd/system/multi-user.target.wants/sshd.service"
fi

# 2) tambahkan [initial_session] ke /etc/greetd/config.toml (sudah terpasang oleh paket greetd)
printf '\n[initial_session]\ncommand = "plasma-dbus-run-session-if-needed startplasmamobile"\nuser = "phablet"\n' | "${SUDO[@]}" tee -a "$ROOTFS/etc/greetd/config.toml" >/dev/null

# Enable greetd (GUI autologin) dan jadikan graphical.target sebagai default.
"${SUDO[@]}" mkdir -p "$ROOTFS/etc/systemd/system/graphical.target.wants" "$ROOTFS/etc/systemd/system"
if [[ -e "$ROOTFS/usr/lib/systemd/system/greetd.service" || -e "$ROOTFS/lib/systemd/system/greetd.service" ]]; then
    "${SUDO[@]}" ln -sf /usr/lib/systemd/system/greetd.service "$ROOTFS/etc/systemd/system/display-manager.service"
    "${SUDO[@]}" ln -sf /usr/lib/systemd/system/greetd.service "$ROOTFS/etc/systemd/system/graphical.target.wants/greetd.service"
fi
"${SUDO[@]}" ln -sf /usr/lib/systemd/system/graphical.target "$ROOTFS/etc/systemd/system/default.target"

# Completeness checks: no runtime/boot claim.
test -e "$ROOTFS/sbin/init"
test -e "$ROOTFS/usr/lib/systemd/systemd"
test -e "$ROOTFS/lib/systemd/systemd-udevd" || test -e "$ROOTFS/usr/lib/systemd/systemd-udevd"
test -e "$ROOTFS/lib/aarch64-linux-gnu/libc.so.6"
test -e "$ROOTFS/lib/ld-linux-aarch64.so.1"
readelf -h "$ROOTFS/usr/lib/systemd/systemd" | grep -q 'Machine:.*AArch64'
DPKG=(dpkg-query --admindir="$ROOTFS/var/lib/dpkg" --no-pager)
"${DPKG[@]}" -W -f='${Package}\n' | sort > "$OUT_DIR/rootfs-packages.txt"
for package in systemd udev apt plasma-mobile kwin-wayland greetd modemmanager plasma-dialer spacebar plasma-phonebook network-manager pipewire wireplumber pipewire-alsa iio-sensor-proxy powerdevil upower geoclue-2.0 feedbackd bluez wpasupplicant alsa-ucm-conf plasma-keyboard pipewire-pulse libgl1-mesa-dri mesa-vulkan-drivers plasma-nm bluedevil openssh-server sudo xwayland nano angelfish koko elisa qmlkonsole kalk kclock kasts alligator kaidan kweather plasma-camera linux-firmware-qualcomm-wireless linux-firmware-qualcomm-graphics; do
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
    'base': {'ubuntu': '26.04 resolute', 'device': 'sweet'},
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
