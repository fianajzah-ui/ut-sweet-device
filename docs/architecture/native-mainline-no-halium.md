# Arsitektur Native Mainline — NO HALIUM

Proyek Ubuntu Touch **native mainline** untuk Redmi Note 10 Pro (`sweet`, M2101K6G, SM7150). **NO HALIUM**: tidak ada Halium initramfs, Halium root discovery, Android container wajib, `BOOT=halium`, `parse-android-dynparts`, `ci-rd.cpio` sebagai fondasi/fallback/final, atau `rd-prebuilt`. Tidak ada microSD, tidak ada asumsi `userdata` rootfs, tidak ada asumsi A/B.

Target bootchain:

`ABL → Android boot.img → Mainline Kernel v7.2 → Native Ubuntu Touch Initramfs → Dynamic Partition Discovery → LP Parser → Device Mapper → UTROOT → switch_root → Ubuntu Touch`

Status pada penggunaan saat ini **PARTIALLY INTEGRATED** (MAP-10); **belum ada runtime boot Ubuntu Touch yang terverifikasi**.

## Kernel
- Kernel mainline **v7.2**, commit `fd78d17954a86ea6ceb0c535e618ea129e09f8dd`, `7.1.0-sm7150+`, LLVM **18.1.3**, config SHA256 `c260b3af022f0a6e851bb6706574a82d4eaf482fec3b9277b4d91ca91c2f2527`, `DEVICE_DTB=qcom/sm7150-xiaomi-sweet`. **Tidak diubah; tidak ada pin perubahan.** `CONFIG_BLK_DEV_INITRD`,`CONFIG_DEVTMPFS`,`CONFIG_DEVTMPFS_MOUNT`,`CONFIG_EXT4_FS`,`CONFIG_BLK_DEV_DM`,`CONFIG_BLK_DEV_DM_BUILTIN`,`dm-linear.o`,no `CONFIG_DM_VERITY`,no `CONFIG_BLK_DEV_LOOP`,`CONFIG_SCSI_UFSHCD`,`CONFIG_SCSI_UFS_QCOM`.

Lihat `docs/bootchain/`, `docs/dynamic-partitions/`, `docs/lp-parser/`, `docs/initramfs/`, `docs/audit/`.
