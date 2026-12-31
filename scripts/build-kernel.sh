#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"

fail() { echo "FAIL: $*" >&2; exit 1; }

git -C "$KERNEL_DIR" rev-parse --is-inside-work-tree >/dev/null 2>&1 || fail "jalankan fetch-kernel.sh dulu; kernel source bukan git worktree: $KERNEL_DIR"

actual=$(git -C "$KERNEL_DIR" rev-parse HEAD)
[ "$actual" = "$KERNEL_COMMIT" ] || fail "HEAD kernel $actual != $KERNEL_COMMIT"
[ -z "$(git --no-optional-locks -C "$KERNEL_DIR" status --porcelain)" ] || fail "worktree kernel tidak bersih"
grep -q '^VERSION = 7$' "$KERNEL_DIR/Makefile" || fail "VERSION bukan 7"
grep -q '^PATCHLEVEL = 1$' "$KERNEL_DIR/Makefile" || fail "PATCHLEVEL bukan 1"
grep -q '^SUBLEVEL = 0$' "$KERNEL_DIR/Makefile" || fail "SUBLEVEL bukan 0"
grep -q 'sm7150-xiaomi-sweet.dtb' "$KERNEL_DIR/arch/arm64/boot/dts/qcom/Makefile" || fail "DTB sweet tidak ada di Makefile kernel"

JOBS="${JOBS:-$(nproc)}"
CONFIG_FILE="$ROOT_DIR/$KERNEL_BASE_CONFIG"
IMAGE="$BUILD_DIR/arch/arm64/boot/Image"
EFI="$BUILD_DIR/arch/arm64/boot/vmlinuz.efi"
DTB_SRC="$BUILD_DIR/arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dtb"
DTB_DST="$ARTIFACT_DIR/dtbs/qcom/sm7150-xiaomi-sweet.dtb"
EXPECTED_KVER="${KERNEL_RELEASE:-7.1.0-sm7150+}"
EXPECTED_MODULES="${KERNEL_MODULE_COUNT:-893}"

# BUILD_DIR harus benar-benar baru/terisolasi. Jangan hapus artefak lama.
if [ -d "$BUILD_DIR" ] && [ -n "$(find "$BUILD_DIR" -mindepth 1 -print -quit)" ]; then
    fail "BUILD_DIR tidak kosong: $BUILD_DIR (jangan campur output versi lain; pakai direktori baru v7.2)"
fi
mkdir -p "$BUILD_DIR" "$ARTIFACT_DIR/dtbs/qcom" "$ARTIFACT_DIR/modules"

# Config v7.2 dipakai apa adanya, tanpa merge_config/fragment lama.
[ -f "$CONFIG_FILE" ] || fail "config kernel hilang: $CONFIG_FILE"
echo "$KERNEL_BASE_CONFIG_SHA256  $CONFIG_FILE" | sha256sum --check -
cp "$CONFIG_FILE" "$ARTIFACT_DIR/config-used.config"
echo "$KERNEL_BASE_CONFIG_SHA256  $ARTIFACT_DIR/config-used.config" | sha256sum --check -
cp "$CONFIG_FILE" "$BUILD_DIR/.config"

# Patch lokal (mis. fix DTS) - diterapkan ke worktree kernel yang sudah dipin.
PATCH_DIR="$ROOT_DIR/configs/kernel/patches"
if [ -d "$PATCH_DIR" ]; then
    for p in "$PATCH_DIR"/*.patch; do
        [ -f "$p" ] || continue
        echo "== apply patch $(basename "$p") =="
        if git -C "$KERNEL_DIR" apply --reverse --check "$p" >/dev/null 2>&1; then
            echo "  already applied, skip"
        else
            git -C "$KERNEL_DIR" apply --check "$p"
            git -C "$KERNEL_DIR" apply "$p"
        fi
    done
fi

# Compiler v7.2.
# CI/default target memakai LLVM 18.1.3 + suffix -18.
# Lokal diizinkan memakai compiler lain secara eksplisit:
#   LLVM_SUFFIX_OPT="" REQUIRE_LLVM_VERSION="" CLANG_BIN=clang LLD_BIN=ld.lld LLVM_AR_BIN=llvm-ar
LLVM_SUFFIX="${LLVM_SUFFIX_OPT-${KERNEL_COMPILER_SUFFIX:--18}}"
CLANG_BIN="${CLANG_BIN-clang${LLVM_SUFFIX}}"
LLD_BIN="${LLD_BIN-ld.lld${LLVM_SUFFIX}}"
LLVM_AR_BIN="${LLVM_AR_BIN-llvm-ar${LLVM_SUFFIX}}"
REQUIRE_LLVM_VERSION="${REQUIRE_LLVM_VERSION-$KERNEL_COMPILER_VERSION}"
if [ -n "$LLVM_SUFFIX" ]; then LLVM_VALUE="$LLVM_SUFFIX"; else LLVM_VALUE=1; fi

command -v "$CLANG_BIN" >/dev/null || fail "clang tidak ada: $CLANG_BIN"
command -v "$LLD_BIN" >/dev/null || fail "ld.lld tidak ada: $LLD_BIN"
command -v "$LLVM_AR_BIN" >/dev/null || fail "llvm-ar tidak ada: $LLVM_AR_BIN"

{
    "$CLANG_BIN" --version
    "$LLD_BIN" --version
    "$LLVM_AR_BIN" --version
} | tee "$ARTIFACT_DIR/compiler-version.txt"

if [ -n "$REQUIRE_LLVM_VERSION" ]; then
    "$CLANG_BIN" --version | grep -qF "$REQUIRE_LLVM_VERSION" || fail "$CLANG_BIN bukan $REQUIRE_LLVM_VERSION"
    "$LLD_BIN" --version | grep -qF "$REQUIRE_LLVM_VERSION" || fail "$LLD_BIN bukan $REQUIRE_LLVM_VERSION"
    "$LLVM_AR_BIN" --version | grep -qF "$REQUIRE_LLVM_VERSION" || fail "$LLVM_AR_BIN bukan $REQUIRE_LLVM_VERSION"
fi

# Image version check mengikuti compiler actual; kosongkan untuk menonaktifkan check ketat.
EXPECTED_LLVM_VERSION="${EXPECTED_LLVM_VERSION-$REQUIRE_LLVM_VERSION}"

echo "== build kernel v7.2 =="
make -C "$KERNEL_DIR" O="$BUILD_DIR" \
    ARCH=arm64 LLVM="$LLVM_VALUE" LLVM_IAS=1 LLVM_AR="$LLVM_AR_BIN" \
    -j"$JOBS" \
    Image vmlinuz.efi dtbs modules \
    2>&1 | tee "$ARTIFACT_DIR/build.log"

# KVER berasal dari build yang sama, bukan dari CONFIG_LOCALVERSION saja.
KVER=$(make -s -C "$KERNEL_DIR" O="$BUILD_DIR" \
    ARCH=arm64 LLVM="$LLVM_VALUE" LLVM_IAS=1 LLVM_AR="$LLVM_AR_BIN" kernelrelease)
[ "$KVER" = "$EXPECTED_KVER" ] || fail "kernelrelease $KVER != $EXPECTED_KVER"
echo "$KVER" > "$ARTIFACT_DIR/kernelrelease.txt"

# Image harus membawa versi dan compiler final.
[ -s "$IMAGE" ] || fail "Image tidak ada"
[ -s "$EFI" ] || fail "vmlinuz.efi tidak ada"
[ -s "$DTB_SRC" ] || fail "DTB sweet tidak ada"
img_line=$(strings -a "$IMAGE" | grep -m1 -F "Linux version $KVER" || true)
[ -n "$img_line" ] || fail "Image tidak memuat Linux version $KVER"
echo "$img_line" > "$ARTIFACT_DIR/image-version.txt"
if [ -n "$EXPECTED_LLVM_VERSION" ]; then
    echo "$img_line" | grep -qE "clang version ${EXPECTED_LLVM_VERSION}([^0-9.]|$)" || fail "Image tidak memuat clang $EXPECTED_LLVM_VERSION"
    echo "$img_line" | grep -qE "LLD ${EXPECTED_LLVM_VERSION}([^0-9.]|$)|LLD version ${EXPECTED_LLVM_VERSION}([^0-9.]|$)" || fail "Image tidak memuat LLD $EXPECTED_LLVM_VERSION"
fi

# Catat perubahan metadata compiler dari syncconfig secara terpisah.
cp "$BUILD_DIR/.config" "$ARTIFACT_DIR/config-after-build.raw"
diff -u "$ARTIFACT_DIR/config-used.config" "$BUILD_DIR/.config" \
    > "$ARTIFACT_DIR/config-build.diff" || true
python3 - "$ARTIFACT_DIR" <<'PY' | tee "$ARTIFACT_DIR/config-metadata-changes.json"
import json, os, re, sys
art = sys.argv[1]

def parse(path):
    out = {}
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            m = re.match(r"^(CONFIG_[A-Z0-9_]+)=", line)
            if m:
                out[m.group(1)] = line.split("=", 1)[1]
                continue
            m = re.match(r"^# (CONFIG_[A-Z0-9_]+) is not set$", line)
            if m:
                out[m.group(1)] = "n"
    return out

validated = parse(os.path.join(art, "config-used.config"))
after = parse(os.path.join(art, "config-after-build.raw"))
allowed = {
    "CONFIG_CC_VERSION_TEXT", "CONFIG_GCC_VERSION", "CONFIG_CC_IS_GCC",
    "CONFIG_CC_IS_CLANG", "CONFIG_CLANG_VERSION", "CONFIG_AS_IS_GNU",
    "CONFIG_AS_IS_LLVM", "CONFIG_AS_VERSION", "CONFIG_AS_HAS_LSUI",
    "CONFIG_LD_IS_BFD", "CONFIG_LD_VERSION", "CONFIG_LD_IS_LLD",
    "CONFIG_LLD_VERSION", "CONFIG_LD_CAN_USE_KEEP_IN_OVERLAY",
    "CONFIG_PAHOLE_VERSION", "CONFIG_RUSTC_VERSION", "CONFIG_RUST_IS_AVAILABLE",
    "CONFIG_CC_HAS_ASSUME", "CONFIG_CC_HAS_COUNTED_BY",
    "CONFIG_CC_HAS_MULTIDIMENSIONAL_NONSTRING",
    "CONFIG_CC_HAS_SANCOV_STACK_DEPTH_CALLBACK", "CONFIG_ARM64_LSUI",
    "CONFIG_KSTACK_ERASE", "CONFIG_PROPELLER_CLANG",
    "CONFIG_RUSTC_HAS_FILE_AS_C_STR", "CONFIG_RUSTC_HAS_FILE_WITH_NUL",
    "CONFIG_RUSTC_HAS_SPAN_FILE", "CONFIG_RUSTC_HAS_UNNECESSARY_TRANSMUTES",
    "CONFIG_RUSTC_LLVM_MAJOR_VERSION", "CONFIG_RUSTC_LLVM_VERSION",
}
diffs = {}
for key in sorted(set(validated) | set(after)):
    if validated.get(key) != after.get(key):
        diffs[key] = {"validated": validated.get(key), "after_build": after.get(key)}
def _allowed(k):
    if k in allowed:
        return True
    # Audio stack may be normalized by Kconfig (y<->m) depending on deps.
    return k.startswith("CONFIG_SND_SOC_") or k.startswith("CONFIG_SOUNDWIRE") or k == "CONFIG_REGMAP_SOUNDWIRE"
unexpected = {k: v for k, v in diffs.items() if not _allowed(k)}
print(json.dumps({
    "compiler_metadata_changes": diffs,
    "unexpected_changes": unexpected,
}, indent=2))
if unexpected:
    sys.exit(1)
PY

# Modul dari build yang sama. Pakai kmod `depmod`; di Termux tanpa kmod
# pakai fallback text modules.dep/modules.alias lokal.
DEPMOD="${DEPMOD:-}"
if [ -z "$DEPMOD" ]; then
    if command -v depmod >/dev/null 2>&1; then DEPMOD=depmod; else DEPMOD="$ROOT_DIR/scripts/depmod-fallback.py"; fi
fi
make -C "$KERNEL_DIR" O="$BUILD_DIR" \
    ARCH=arm64 LLVM="$LLVM_VALUE" LLVM_IAS=1 LLVM_AR="$LLVM_AR_BIN" \
    INSTALL_MOD_PATH="$ARTIFACT_DIR/modules" DEPMOD="$DEPMOD" \
    modules_install 2>&1 | tee -a "$ARTIFACT_DIR/build.log"

kver_dirs=$(find "$ARTIFACT_DIR/modules/lib/modules" -mindepth 1 -maxdepth 1 -type d -printf '%f\n')
[ "$kver_dirs" = "$KVER" ] || fail "direktori modul $kver_dirs != $KVER"
modroot="$ARTIFACT_DIR/modules/lib/modules/$KVER"
mapfile -t mods < <(find "$modroot/kernel" -type f -name '*.ko.zst' | sort)
if [ "$EXPECTED_MODULES" = "auto" ] || [ -z "$EXPECTED_MODULES" ]; then
    echo "NOTE: jumlah modul aktual ${#mods[@]} (EXPECTED_MODULES=$EXPECTED_MODULES, tidak di-hard-fail)"
else
    [ "${#mods[@]}" -eq "$EXPECTED_MODULES" ] || fail "jumlah modul ${#mods[@]} != $EXPECTED_MODULES"
fi
expected_vermagic="vermagic=$KVER SMP preempt mod_unload aarch64"
for f in "${mods[@]}"; do
    vm=$(zstd -dc --quiet "$f" | strings -a | grep -m1 '^vermagic=' || true)
    [ "$vm" = "$expected_vermagic" ] || fail "vermagic salah pada $f: $vm"
done
dep_count=$(grep -c '\.ko\.zst:' "$modroot/modules.dep" || true)
if [ "$EXPECTED_MODULES" = "auto" ] || [ -z "$EXPECTED_MODULES" ]; then
    [ "$dep_count" -eq "${#mods[@]}" ] || fail "modules.dep mencakup $dep_count modul, tapi modul aktual ${#mods[@]}"
else
    [ "$dep_count" -eq "$EXPECTED_MODULES" ] || fail "modules.dep tidak mencakup $EXPECTED_MODULES modul"
fi
python3 - "$modroot" <<'PY'
import os, sys
m = sys.argv[1]
dep = set()
for line in open(os.path.join(m, "modules.dep"), encoding="utf-8"):
    if ":" in line:
        dep.add(line.split(":", 1)[0].strip())
installed = {
    os.path.relpath(os.path.join(r, f), m)
    for r, _dirs, files in os.walk(os.path.join(m, "kernel"))
    for f in files if f.endswith(".ko.zst")
}
if installed != dep:
    print("modules.dep mismatch", sorted(installed - dep)[:5], sorted(dep - installed)[:5], file=sys.stderr)
    sys.exit(1)
targets = set()
for line in open(os.path.join(m, "modules.alias"), encoding="utf-8"):
    line = line.strip()
    if not line or line.startswith("#"):
        continue
    parts = line.split()
    if len(parts) >= 2:
        targets.add(parts[-1])
known = {os.path.basename(p)[:-len(".ko.zst")].replace("-", "_") for p in installed}
unknown = targets - known
if unknown:
    print("alias target tidak terpasang", sorted(unknown)[:10], file=sys.stderr)
    sys.exit(1)
PY

# Ringkasan hash modul dari build yang sama, dipakai manifest.
(cd "$ARTIFACT_DIR" && find modules -type f -print0 | sort -z | xargs -0 sha256sum) > "$ARTIFACT_DIR/modules.sha256"

# Payload kernel final: gzip deterministik dari Image mentah v7.2.
gzip -9 -n -c "$IMAGE" > "$ARTIFACT_DIR/Image.gz"
img_sha=$(sha256sum "$IMAGE" | awk '{print $1}')
gz_sha=$(sha256sum "$ARTIFACT_DIR/Image.gz" | awk '{print $1}')
round_sha=$(gzip -dc "$ARTIFACT_DIR/Image.gz" | sha256sum | awk '{print $1}')
[ "$round_sha" = "$img_sha" ] || fail "roundtrip Image.gz != Image"

cp "$IMAGE" "$ARTIFACT_DIR/Image"
cp "$EFI" "$ARTIFACT_DIR/vmlinuz.efi"
cp "$DTB_SRC" "$DTB_DST"
cp "$DTB_SRC" "$ARTIFACT_DIR/sm7150-xiaomi-sweet.dtb"

file "$DTB_DST" | grep -q 'Device Tree Blob' || fail "DTB bukan device tree blob"
dtc -I dtb -O dts "$DTB_DST" > "$ARTIFACT_DIR/sweet-dtb.dts" 2>/dev/null
grep -q 'Xiaomi Redmi Note 10 Pro' "$ARTIFACT_DIR/sweet-dtb.dts" || fail "identitas model DTB salah"
grep -q 'xiaomi,sweet' "$ARTIFACT_DIR/sweet-dtb.dts" || fail "compatible DTB bukan sweet"
grep -q 'qcom,sm7150' "$ARTIFACT_DIR/sweet-dtb.dts" || fail "compatible DTB bukan sm7150"
grep -a -q 'qcom/sm7150/xiaomi/sweet/a615_zap.mbn' "$DTB_DST" || fail "prefix firmware DTS v7.2 tidak ada di DTB"

# Kembalikan config pin byte-for-byte setelah build.
cp "$ARTIFACT_DIR/config-used.config" "$BUILD_DIR/.config"
echo "$KERNEL_BASE_CONFIG_SHA256  $BUILD_DIR/.config" | sha256sum --check -

# Manifest mengikat seluruh output ke satu commit/config/build.
python3 - "$ARTIFACT_DIR" "$KERNEL_REPO" "$KERNEL_REF" "$KERNEL_COMMIT" \
    "$KERNEL_BASE_CONFIG_SHA256" "$KVER" "${#mods[@]}" "$expected_vermagic" \
    "$img_sha" "$gz_sha" "$round_sha" <<'PY'
import hashlib, json, os, sys
art, repo, ref, commit, cfg, kver, nmod, vermagic, img, gz, roundtrip = sys.argv[1:]

def sha(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()

def size(path):
    return os.path.getsize(path) if os.path.isfile(path) else None

outputs = {
    "Image": os.path.join(art, "Image"),
    "Image.gz": os.path.join(art, "Image.gz"),
    "vmlinuz.efi": os.path.join(art, "vmlinuz.efi"),
    "sm7150-xiaomi-sweet.dtb": os.path.join(art, "sm7150-xiaomi-sweet.dtb"),
}
compiler = []
compiler_path = os.path.join(art, "compiler-version.txt")
if os.path.isfile(compiler_path):
    compiler = [line.strip() for line in open(compiler_path, encoding="utf-8") if line.strip()]

manifest = {
    "kernel_repo": repo,
    "kernel_ref": ref,
    "kernel_commit": commit,
    "config_sha256": cfg,
    "kernel_release": kver,
    "module_count": int(nmod),
    "module_vermagic": vermagic,
    "compiler_version": compiler,
    "hashes": {
        "Image": img,
        "Image.gz": gz,
        "Image.gz_roundtrip": roundtrip,
        "vmlinuz.efi": sha(os.path.join(art, "vmlinuz.efi")),
        "sm7150-xiaomi-sweet.dtb": sha(os.path.join(art, "sm7150-xiaomi-sweet.dtb")),
        "modules.sha256": sha(os.path.join(art, "modules.sha256")),
    },
    "image_gzip_roundtrip": "PASS" if img == roundtrip else "FAIL",
    "outputs": {
        name: {"path": os.path.relpath(path, art), "size": size(path)}
        for name, path in outputs.items()
    },
}
with open(os.path.join(art, "manifest.json"), "w", encoding="utf-8") as f:
    json.dump(manifest, f, indent=2)
    f.write("\n")
print(json.dumps(manifest, indent=2))
PY

# SHA256SUMS harus diverifikasi sebelum artefak dianggap selesai.
(
    cd "$ARTIFACT_DIR"
    find . -type f -not -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum
) > "$ARTIFACT_DIR/SHA256SUMS"
(cd "$ARTIFACT_DIR" && sha256sum -c SHA256SUMS) > "$ARTIFACT_DIR/sha256sums-verify.log"

printf 'kernel build selesai: KVER=%s modul=%s Image.gz=%s\n' \
    "$KVER" "${#mods[@]}" "$gz_sha"
