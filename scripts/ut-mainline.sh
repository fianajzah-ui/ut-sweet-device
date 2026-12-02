#!/usr/bin/env bash
# ============================================================================
# UT mainline Linux path — Xiaomi Redmi Note 10 Pro "sweet" (SM7150-AC)
# OS akhir: Ubuntu Touch. Arsitektur TIDAK diubah:
#   Xiaomi ABL -> U-Boot Tauchgang (u-boot.bin) -> esp.img (FAT32 + systemd-boot)
#   -> vmlinuz.efi (kernel v7.2) + initramfs -> rootfs Ubuntu Touch (pmOS_root)
# ----------------------------------------------------------------------------
# Batasan keras: TIDAK flash, TIDAK tulis partisi, TIDAK uji device,
# TIDAK Android boot.img langsung dari ABL, TIDAK microSD, TIDAK ubuntu.img,
# TIDAK pmOS userspace/rootfs akhir, TIDAK commit/push, TIDAK klaim PASS tanpa
# bukti nyata + GitHub Actions bersih + inspeksi artifact. Kernel v7.2 + pin tetap.
# Bagian yang tidak dibuktikan upstream -> STOP + blocker (lihat output akhir).
# ============================================================================
set -euo pipefail
source "$(dirname "$0")/env.sh"

echo "### UT mainline Linux path (sweet SM7150-AC, kernel v7.2, Ubuntu Touch) ###"
echo "ARTIFACT_DIR=$ARTIFACT_DIR  (output hanya di work/ + out/; tidak ada flash)"

mkdir -p "$WORK_DIR" "$ARTIFACT_DIR"

# Single UT mainline pipeline (kernel v7.2 -> UT rootfs -> initramfs ->
# U-Boot Tauchgang ter-pin -> systemd-boot ARM64 ter-pin -> ESP FAT32 verified).
"$ROOT_DIR/scripts/build-all.sh"

# Verifikasi artifact (isi ESP, PE/COFF ARM64, DTB, initramfs, rootfs, SHA256SUMS).
"$ROOT_DIR/scripts/verify-artifacts.sh"

echo
echo "### Artifact keluaran (cek nyata, bukan klaim PASS) ###"
for f in u-boot.bin vmlinuz.efi Image.gz initramfs.cpio.gz \
         dtbs/qcom/sm7150-xiaomi-sweet.dtb rootfs-xiaomi-sweet.img \
         systemd-bootaa64.efi esp.img manifest.json SHA256SUMS; do
    if [ -f "$ARTIFACT_DIR/$f" ]; then echo "OK  $f"; else echo "??  $f (belum terbukti ada)"; fi
done

cat <<'NOTE'

### TIDAK diklaim selesai. Blocker yang belum dibuktikan upstream ###
- ABL sweet: metode packaging + kompatibilitas format u-boot.bin belum dibuktikan
  (bukan Android boot.img langsung dari ABL; pmOS referensi saja).
- U-Boot sweet hardware: tidak ada sweet_defconfig; UFS/PHY/PMIC/board sweet belum
  dibuktikan walau .config SM7150+UFS+EFI+BLKMAP+qcom-phone terverifikasi.
- BLKMAP<->ESP<->kernel<->initramfs<->rootfs runtime; lokasi ESP & rootfs pmOS_root
  sweet belum dibuktikan; BLKMAP U-Boot != block device Linux; userdata tidak diubah.
- Full build U-Boot + systemd-boot + ESP + GitHub Actions bersih + inspeksi artifact
  belum dijalankan; tidak ada klaim PASS.
NOTE
