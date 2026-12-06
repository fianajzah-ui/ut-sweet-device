# Ubuntu Touch mainline — Xiaomi Redmi Note 10 Pro (`sweet`)

> **Status:** Native Mainline, **NO HALIUM**; canonical `ext4`+`LABEL=UTROOT`. **Belum ada runtime boot Ubuntu Touch yang diverifikasi.** Lihat [`docs/PROJECT-STATUS.md`](docs/PROJECT-STATUS.md), [`docs/BOOT-ARCHITECTURE.md`](docs/BOOT-ARCHITECTURE.md), [`docs/audit/`](docs/audit/).

Repositori **artifact-only** untuk membangun **Ubuntu Touch** dengan kernel
**mainline v7.2** pada **Xiaomi Redmi Note 10 Pro `sweet`**. Chipset:
**Snapdragon 732G / SM7150-AC**. Repositori ini **hanya menghasilkan artifact
build**; **tidak pernah** menulis ke partisi device, tidak flash, tidak uji
perangkat. pmOS dipakai **hanya** sebagai rujukan arsitektur boot; **tidak**
memasukkan userspace atau rootfs pmOS sebagai hasil akhir.

## Arsitektur boot generasi baru (tidak diubah)

```
Xiaomi ABL
→ U-Boot Tauchgang (u-boot.bin; U-Boot saja, bukan kernel Linux)
→ EFI System Partition (esp.img, FAT32)
→ systemd-boot (systemd-bootaa64.efi, PE/COFF ARM64; EFI/boot/BOOTAA64.EFI)
→ Ubuntu Touch kernel v7.2 (vmlinuz.efi, EFI stub) + sweet DTB + initramfs
→ Ubuntu Touch rootfs (ext4, label pmOS_root)
```

`options root=LABEL=pmOS_root rootfstype=ext4 rootwait`.
Initramfs mencari root dengan `blkid -s LABEL -o value pmOS_root`, memasang di
`/sysroot`, `switch_root /sysroot /sbin/init`. **Tidak** ada Android `boot.img`
langsung dari ABL, **tidak** microSD, **tidak** `ubuntu.img` loop, **tidak**
`LABEL=UTROOT`, **tidak** `ROOTFS_MODE`.

### Jalur UT mainline Linux yang sesuai
Skrip tunggal: **`scripts/ut-mainline.sh`** — orchestrator UT mainline sweet
(kernel v7.2 → rootfs Ubuntu Touch → initramfs → U-Boot Tauchgang ter-pin →
systemd-boot ARM64 ter-pin → `esp.img` FAT32 terverifikasi), **tanpa flash**,
**tanpa klaim PASS**, berhenti di blocker. 

## Komponen build

- **`scripts/build-all.sh`** — satu pipeline; **satu** build U-Boot (tidak
  duplikasi); satu `ARTIFACT_DIR`/`OUT_DIR`.
- **`scripts/build-kernel.sh`** — kernel v7.2 (`ARCH=arm64 LLVM=-18 LLVM_IAS=1`),
  `vmlinuz.efi`, `Image.gz`, DTB sweet, modul, `manifest.json`, `SHA256SUMS`.
- **`scripts/build-rootfs.sh`** — rootfs Ubuntu Touch ext4 `pmOS_root` (`mke2fs -L pmOS_root`).
- **`scripts/build-initramfs.sh`** — initramfs busybox, `LABEL_WANTED=pmOS_root`.
- **`scripts/build-systemd-boot.sh`** — build `systemd-bootaa64.efi` dari
  **systemd ter-pin** (`v255`, `db11bab38ccf1ed257f310d29070843d4c58ea01`) +
  `tools/elf2efi.py`; verifikasi **PE32+ EFI ARM64**. *Tidak membuat binary palsu.*
- **`scripts/make-esp.sh`** — **tidak membuat ESP final sebelum
  `systemd-bootaa64.efi` + `vmlinuz.efi` PE/COFF ARM64 ada**; staging; FAT32
  **mtools** (`mformat -F`, `mmd`, `mcopy`); **baca balik + `cmp` + `mdir` +
  verifikasi semua file**; `EFI/systemd/...`, `EFI/boot/BOOTAA64.EFI`, `loader.conf`,
  `entries/ubuntu.conf`, `vmlinuz.efi`, `initramfs.cpio.gz`, `dtbs/qcom/sm7150-xiaomi-sweet.dtb`.
- **`scripts/efi-verify.sh`** — `verify_pe_coff_arm64` (`file` PE32+,
  `objdump -f` `coff-arm64`+`aarch64`, Magic `020b`; bukan hanya ukuran).
- **`scripts/verify-artifacts.sh`** — verifikasi `u-boot.bin`, `vmlinuz.efi`,
  DTB, initramfs, rootfs `pmOS_root` + `/sbin/init`, `SHA256SUMS`, **isi `esp.img`**
  + `systemd-bootaa64.efi` PE/COFF.
- **U-Boot Tauchgang** — build di `scripts/build-all.sh`; sumber ter-pin
  `sm7150-mainline/u-boot` `tauchgang` `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd`;
  `ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-`.

## Konfigurasi U-Boot sweet (SM7150-AC)
`qcom_defconfig` → `cat configs/tauchgang.config` → `cat board/qualcomm/qcom-phone.config`
→ set `CONFIG_DEFAULT_DEVICE_TREE="qcom/sm7150-xiaomi-sweet"` → `olddefconfig`
→ verifikasi `.config`. Dibuktikan `CONFIG_ARCH_SNAPDRAGON`, `CONFIG_CLK_QCOM_SM7150`,
`CONFIG_PINCTRL_QCOM_SM7150`, `CONFIG_UFS`, `CONFIG_QCOM_UFS`, `CONFIG_PHY_QCOM_QMP_UFS`,
`CONFIG_MMC_SDHCI_MSM`, `CONFIG_FIT`, `CONFIG_BOOTSTD_FULL`, `CONFIG_BLKMAP`,
`CONFIG_CMD_BLKMAP`, `CONFIG_EFI_LOADER`, `CONFIG_CMD_BOOTMENU`,
`CONFIG_ENV_DEFAULT_ENV_TEXT_FILE="board/qualcomm/qcom-phone.env"`. DTS
`dts/upstream/.../sm7150-xiaomi-sweet.dts` compile→DTB. **Bukan** `mocha_defconfig`
(Tegra124!), **bukan** `sm7150_sweet_defconfig`, **bukan** membuat defconfig sendiri.

**Tidak** diklaim `qcom_defconfig` otomatis cocok `sweet` hanya karena SM7150;
dukungan SM7150 **family** ≠ board sweet terbukti. `qcom-phone.env` `preboot`
`blkmap` + `bootcmd=bootefi bootmgr` adalah mekanisme U-Boot (lihat blocker).

## Artifact keluaran (`out/` = `ARTIFACT_DIR`)
`u-boot.bin`, `vmlinuz.efi`, `Image.gz`, `initramfs.cpio.gz`,
`dtbs/qcom/sm7150-xiaomi-sweet.dtb`, `rootfs-xiaomi-sweet.img`, `systemd-bootaa64.efi`,
`esp.img`, `manifest.json`, `kernel-manifest.json`, `SHA256SUMS`.
(SHA256SUMS di-regenerate setelah semua artifact.)

## Pin (jangan diubah)
Kernel v7.2 `sm7150-mainline/linux` `fd78d17954a86ea6ceb0c535e618ea129e09f8dd`;
config `configs/kernel/sm7150-ut-v7.2.config`
SHA256 `c260b3af022f0a6e851bb6706574a82d4eaf482fec3b9277b4d91ca91c2f2527`;
**LLVM/Clang 18.1.3** (`-18`), `7.1.0-sm7150+`, `KERNEL_MODULE_COUNT=893`;
U-Boot pin `f8c04469…`; systemd-boot pin `db11bab…`; firmware pin `cdd8f9cc…`;
rootfs `pmOS_root`. Lihat `configs/pins.env`.

## Cara build (tanpa flash)
- **GitHub Actions**: `.github/workflows/build-mainline.yml`, `mode=build`,
  Ubuntu 24.04 x86_64, deps + `gcc-aarch64-linux-gnu mtools dosfstools`, binfmt
  qemu-aarch64; artifact `ut-sweet-24.04-mainline-<sha>`. (**Belum** dijalankan
  penuh di sini; tidak klaim PASS.)
- **Lokal**: `FETCH_KERNEL=1 ./scripts/ut-mainline.sh` (atau `scripts/build-all.sh`
  + `scripts/verify-artifacts.sh`). Output hanya `work/` + `out/`.

## Status jujur + blocker (tidak diklaim selesai)
Implementasi rapih & konsisten secara internal; sintaks + YAML + verifikasi
read-only upstream terbukti (`.config`, `elf2efi.py`→PE32+ARM64, DTS→DTB).
**TIDAK** klaim PASS / artifact penuh / device boot. Blocker yang **belum
dibuktikan upstream** (tidak ditebak):
1. **ABL sweet**: metode packaging + kompatibilitas format `u-boot.bin` (bukan
   Android boot.img); sebelum dibuktikan, tidak diklaim ABL memuatnya.
2. **Hardware U-Boot sweet**: tidak ada `sweet_defconfig`; UFS/PHY/PMIC/board
   sweet belum dibuktikan walau `.config` SM7150+UFS+EFI+BLKMAP+phone terverifikasi.
3. **BLKMAP↔ESP↔kernel↔initramfs↔rootfs**: `qcom-phone.env` `blkmap` membuat
   `blkmap0` **internal U-Boot** memetakan `userdata`; **tidak** otomatis block
   device Linux; `bootefi bootmgr`; lokasi ESP + `pmOS_root` sweet + runtime
   pasca-`bootefi` belum dibuktikan; `userdata`/partisi **tidak** diubah.
4. **Full build**: U-Boot + systemd-boot + `esp.img` + GitHub Actions bersih +
   inspeksi artifact hasil belum dijalankan.
5. pmaports sumber (`nura/pmaports`) tidak punya `device-xiaomi-sweet`/`u-boot`/
   `tauchgang`; hanya `firmware-xiaomi-sweet`.

## Kebijakan tidak flash
Tidak ada `fastboot`/`edl`/`lpd`/`dd of=/dev/...`/`mke2fs /dev/...`. Tidak
menulis partisi `boot`,`init_boot`,`vendor_boot`,`dtbo`,`vbmeta`,`super`,
`system`,`vendor`,`product`,`odm`,`userdata`,... Tidak ada penulisan partisi,
tidak flash, tidak uji device. Lihat `docs/00-KEBIJAKAN-TIDAK-FLASH.md`.

## Native mainline — NO HALIUM (MAP-01 … MAP-10 published)

Proyek ini menggunakan **native Ubuntu Touch mainline kernel v7.2** tanpa **Halium**. Target bootchain `ABL → Android boot.img → Kernel v7.2 → Native Ubuntu Touch Initramfs → Dynamic Partition Discovery → LP Parser → Device Mapper → UTROOT → switch_root → Ubuntu Touch`. Status **PARTIALLY INTEGRATED**; **belum ada runtime boot Ubuntu Touch yang berhasil diverifikasi**; Device Mapper executor **not implemented**; UTROOT/rootfs **not created & unverified**. Kernel v7.2 + pins **tidak diubah** (`fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,`BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`). **no Halium.**

- Source native LP parser: [`native/lp-parser/`](native/lp-parser/) (C99; own SHA-256; no `liblp`/`libdevmapper`/`dmsetup`/Android/Halium; no DM executor; **MAP-09 `PASS` 160/160 synthetic, ASan/UBSan**; **MAP-10 `PARTIALLY INTEGRATED`**).
- Docs: [`docs/architecture/`](docs/architecture/), [`docs/bootchain/`](docs/bootchain/), [`docs/dynamic-partitions/`](docs/dynamic-partitions/), [`docs/lp-parser/`](docs/lp-parser/), [`docs/initramfs/`](docs/initramfs/), **[`docs/audit/`](docs/audit/)** (MAP-01…MAP-10 reports).
- Stock sweet: `qcom,sdmmagpie`; LP **sweet super verified** `system/vendor/product/odm/system_ext/mi_ext` + `qti_dynamic_partitions`; no A/B; no `userdata`-root; no microSD. `boot-current` AVB `boot` mismatch **BLOCKED**; stock zip `boot.img` `boot`-digest verified; no AVB change. No Halium. No firmware images committed.

## Backup & recovery (MAP-UBOOT-11…15; see docs)

**Pertahankan arsitektur**: U-Boot Tauchgang `sm7150-mainline/u-boot@f8c04469…` → **ESP FAT32** (`EFI/boot/BOOTAA64.EFI`,systemd-boot v255) → kernel **v7.2 EFI** → **native initramfs** → **UTROOT** ext4 `LABEL=UTROOT`; `root=LABEL=UTROOT rootfstype=ext4 rootwait`. Tidak mengubah pin/desain boot. (Catatan historis di atas yang menyebut `Android boot.img→kernel`/`u-boot.bin` tanpa ESP **tidak dihapus**, tetapi jalur recovery MAP-UBOOT mengacu laporan MAP-UBOOT terbaru + `docs/RECOVERY.md`.)

- **Recovery**: OrangeFox `fox_sweet` sudah **terpasang & digunakan normal** + **Linux `fastboot` + sweet MIUI14 `V14.0.2.0.TKFIDXM`** fallback; **tidak** klaim restore/backup teruji; `docs/RECOVERY.md`,`docs/BACKUP-STRATEGY.md`.
- **Backup prioritas**: **GPT seluruh LUN** + `boot`,`recovery`,`dtbo`,`vbmeta*`,`abl/xbl*`,firmware kritis + `super`,`metadata`,`modem`,`userdata`,...; **bukan** penuh-`userdata`. `super`+firmware besar: computer + ROM stock cocok.
- **Media**: microSD 16GB bisa dibaca Android+OrangeFox → **kandidat**, verifikasi ruang kosong/filesystem/`sha256`/large-file; + computer + ROM.
- **Checksum**: `SHA256`,`CRC32`-GPT,manifest,readback `cmp`,`e2fsck -n`,`blkid`; `crclist`,`sparsecrclist`,`gpt_*`. **PASS/FAIL/UNPROVEN**; no `flash_all_lock.sh`; `docs/00`.
- **No full `userdata` backup mandatory.** `userdata`→ext4 `UTROOT` **desain**; **tidak** menghapus/memformat sekarang; **no Native LP**; `super` not UTROOT.
- **ROM stock ≠ snapshot aktual.**
- Docs `docs/00-KEBIJAKAN-TIDAK-FLASH.md`,`docs/RECOVERY.md`,`docs/BACKUP-STRATEGY.md`,`docs/DEVICE-STORAGE.md`,`docs/ROOTFS-UTROOT.md`.

(Perubahan ini **dokumentasi saja**: tidak membuat backup, tidak menulis partisi, tidak format/flash/reboot, tidak mengubah source/build/pin, tidak commit/push.)
