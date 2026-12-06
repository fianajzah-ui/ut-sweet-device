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
→ Ubuntu Touch rootfs (ext4, label UTROOT)
```

`options root=LABEL=UTROOT rootfstype=ext4 rootwait`.
Initramfs mencari root dengan `blkid -s LABEL -o value UTROOT`, memasang di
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
- **`scripts/build-rootfs.sh`** — rootfs Ubuntu Touch ext4 `UTROOT` (`mke2fs -L UTROOT`).
- **`scripts/build-initramfs.sh`** — initramfs busybox, `LABEL_WANTED=UTROOT`.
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
  DTB, initramfs, rootfs `UTROOT` + `/sbin/init`, `SHA256SUMS`, **isi `esp.img`**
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
rootfs `UTROOT`. Lihat `configs/pins.env`.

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
   device Linux; `bootefi bootmgr`; lokasi ESP + `UTROOT` sweet + runtime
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

## MAP-UBOOT-18→21 publication status (read-only unless noted)

**Goal**: **Ubuntu Touch 24.04 LTS Native Mainline** Redmi Note 10 Pro `sweet`/`M2101K6G`, no HALIUM, **no Native LP**. Architecture preserved: **U-Boot Tauchgang `sm7150-mainline/u-boot@f8c04469…@tauchgang` → ESP FAT32 → systemd-boot v255 ARM64 → kernel v7.2 EFI → native initramfs → UTROOT ext4 `LABEL=UTROOT`.** `root=LABEL=UTROOT rootfstype=ext4 rootwait`,`console=null`,`/dev/console`. **No pin change.**

- **Kernel v7.2**: PASS-static/build artifact `vmlinuz.efi`,KVER `7.1.0-sm7150+`,`CONFIG_ARM64=y`,`ARCH_QCOM=y`,sweet DTB `6f7a67ec…`,`CONFIG_SHA c260b3af…`,sha `1fe3d262…`,`SHA256SUMS`,modules893,**runtime UNPROVEN**. Not rebuilt here.
- **U-Boot Tauchgang**: `.github/workflows/build-uboot-sweet.yml` standalone; MAP-UBOOT-01→04; U1 `u-boot-sm7150-xiaomi-sweet.img` Android v0 `ANDROID!`,626688,`e6c05bbd…`,`page4096`,`kaddr0x8000`,`kernel=gzip+sweetDTB`,`ANDROID_BOOT_IMAGE*`; pin `f8c04469…`; `qcom_defconfig+qcom-phone+tauchgang`,`qcom,sm7150-xiaomi-sweet`; **workflow run `47531864082` PASS**; **ABL/AVB runtime UNPROVEN**; `fastboot boot`/`fastboot flash boot sde49` not executed.
- **ESP**: `esp.img` FAT32 **64MiB** `a73d023d…`,`EFI/boot/BOOTAA64.EFI`,`EFI/systemd/systemd-bootaa64.efi`,`loader`,`ubuntu.conf`,kernel+initrd+kernel-DTB,`options root=LABEL=UTROOT rootfstype=ext4 rootwait`; **systemd-boot v255 aa64**; `C12A7328`,`boot sde49`,no GPT inside `esp.img`. **ESP not on device; `C12A7328` runtime UNPROVEN.**
- **native initramfs**: `initramfs.cpio.gz` 2023281 `82f8ed7f…`,busybox,`blkid`,no modules,`LABEL=UTROOT`,ext4,`MAX_RETRY=30`,`switch_root`,`/dev/console`,no `mknod`. **runtime UNPROVEN.**
- **rootfs UTROOT**: `ut-sweet-sweet-utroot.ext4`,**6GiB**,ext4,`LABEL=UTROOT`,UUID `99ed7248…`,`e2fsck clean`,`/sbin/init→../lib/systemd/systemd`,**systemd 255 + `libsystemd-core-255`+`libsystemd-shared-255` + libc + loader + `qcom/sm7150/sweet`,`a615_zap.mbn`**,sha `7ae7fa5e…c0`; `userdata sda34` target planned,not applied. **`SYSTEMD=UNPROVEN`.**
- **OrangeFox installer**: `UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip`,`UT-SWEET-NATIVE-MAINLINE-INSTALLER.sha256`,`payload-manifest.json`,`installer.sh`,`META-INF/com/google/android/update-binary`,`updater-script`,CHECK_ONLY+blocked INSTALL,`scripts/map-uboot-18-dry-run.sh`,`scripts/uboot-verify-sweet.py`,`scripts/gpt-esp-create.py`,`.github/workflows/build-uboot-sweet.yml`. **No `mknod`.**
- **microSD backup-only**: `/mnt/media_rw/6B5B-75B3/UT-SWEET-BACKUP`,microSD exfat `6B5B-75B3`,ZIP+`.sha256`+MAP-UBOOT-18A/20+`payload-manifest`,`cmp`+SHA256+readback+`unzip -t`,`NOT READY — BACKUP ONLY`.
- **Recovery/published docs**: `docs/00-KEBIJAKAN-TIDAK-FLASH.md`,`docs/RECOVERY.md`,`docs/BACKUP-STRATEGY.md`; `fox_sweet`+Linux `fastboot`+MIUI14 sweet `V14.0.2.0.TKFIDXM`,`flash_all.bat`,`crclist`,`sparsecrclist`,`gpt_*`,`rawprogram`,`patch`,`partition.xml`,`AVB0`,`orange`,`unlocked`; no `flash_all_lock.sh`,no `fastboot flashing lock`,no vbmeta change.
- **OrangeFox runtime**: `fox_sweet`,`update-binary` protocol,`updater-script`,`sgdisk`,streaming,`mkfs.fat`,`orange/unlocked/AVB0` recovery runtime **UNPROVEN** (except read-only/offline PASS listed).
- **MAP-UBOOT-18**: first-boot flash path + dry-run `PASS=9 FAIL=1 UNPROVEN=5`. **MAP-UBOOT-18A**: single compressed ZIP PASS static+`unzip -t`+streaming+CHECK ONLY. **MAP-UBOOT-18B**: deployment matrix NOT READY. **MAP-UBOOT-19**: offline `e2fsck`,`resize2fs`,`debugfs`,`readelf`,`/sbin/init`→systemd255,CRC + concrete blockers. **MAP-UBOOT-20**: NOT READY; concrete update-binary/GPT solutions; **MAP-UBOOT-20A**: microSD backup-only verified. **MAP-UBOOT-21**: `scripts/gpt-esp-create.py`; offline synthetic 4K GPT ESP `C12A7328`,`CRC32`,backup/restore PASS; `sde` `[243712,262138]`,ESP `[243712,260095]`,64MiB,last `260095`,`slot`,not real `sde`.

## Overall status
**NOT READY — NO DEVICE INSTALLATION/BOOT TEST.** No `INSTALL`,`fastboot flash/erase`,`fastboot boot`,reboot,GPT write,`mkfs` on device,`mknod`,`fastboot flashing lock`,`flash_all_lock.sh`,no vbmeta change; no claim `SYSTEMD`. `docs/00`.

**Blockers**: `sde` `C12A7328` ESP not created on device + `mkfs.fat`+`EFI` runtime; no `sgdisk` static ARM64 (OFOX `/system/bin/sgdisk` ARM64-PIE; own `gpt-esp-create.py`,not device-run); `update-binary` `OUTFD/ZIP`,`updater-script`,`unzip -p` runtime; full checksummed backup + tested MIUI14/OFOX recovery; `boot sde49` stock backup; **ABL→U-Boot v0 + `ANDROID_BOOT_IMAGE` runtime**; **AVB `orange`+unlocked + `AVB0` + `veritymode` policy for U1+ESP+UTROOT**; `userdata sda34`→ext4 `LABEL=UTROOT`+`/sbin/init`+firmware + `resize2fs`; `root=LABEL=UTROOT`,`/dev/console`,`switch_root`,**kernel EFI→initramfs→UTROOT→systemd255 first-boot**.

## Build via GitHub Actions
`docs/04-BUILD-CI.md`,`.github/workflows/build-mainline.yml`,`build-uboot-sweet.yml`,`build-kernel-v7.2.yml`,`build-systemd-boot.yml`,`build-rootfs-only.yml`. Build read-only/no flash: `mode=build`,`scripts/build-all.sh`,`.github/workflows/build-uboot-sweet.yml`,`scripts/build-kernel.sh`,`scripts/build-initramfs.sh`,`scripts/build-systemd-boot.sh`,`scripts/make-esp.sh`,`scripts/build-rootfs.sh`,`scripts/fetch-firmware.sh`,`configs/pins.env`,`docs/00`. U-Boot standalone **`build-uboot-sweet` `workflow_dispatch`** (not `build-all.sh`) pinned `f8c04469…`,`ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-`,`qcom_defconfig+qcom-phone.config+tauchgang.config`,`CONFIG_DEFAULT_DEVICE_TREE=qcom/sm7150-xiaomi-sweet`,`osm0sis mkbootimg`,`C12A7328`... artifact `u-boot-sm7150-xiaomi-sweet.img`. Kernel/ESP artifacts separate; no device action. `docs/00`.

## Recovery (always required before any device install)
`docs/00` no flashing without explicit new permission; `docs/RECOVERY.md`,`docs/BACKUP-STRATEGY.md`,`docs/00-KEBIJAKAN-TIDAK-FLASH`,`MAP-UBOOT-11→15`,`MAP-UBOOT-20`. OrangeFox `fox_sweet`,`recovery`,**MIUI14 sweet Fastboot ROM + Linux `fastboot`** fallback, full checksummed backup + `sha256`,`crc32`-GPT,`manifest`,readback,`gpt_*`,`rawprogram`,`patch`,`partition.xml`,`AVB0`,`images/*`,`flash_all.bat`(not `flash_all_lock.sh`),protected partitions,tested restore. `boot sde49`,`recovery`,`dtbo`,`vbmeta*`,`abl`,`xbl`,`super`,`metadata`,`userdata`,`cache`,`modem`,... not written here.

**No `Native LP`, no `HALIUM`, no `mknod`, no `mkfs` on device, no `fastboot flash`, no device action.**
