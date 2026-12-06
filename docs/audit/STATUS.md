# Status & blocker — Ubuntu Touch mainline `sweet`

> Ringkasan status jujur. Dipindahkan dari README.md (tidak ada klaim
> PASS/device boot). Detail per-laporan di folder ini (`MAP-*`, `ESP-*`).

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

## Native mainline — NO HALIUM

Status **PARTIALLY INTEGRATED**; **belum ada runtime boot Ubuntu Touch yang
berhasil diverifikasi**; Device Mapper executor **not implemented**;
UTROOT/rootfs **not created & unverified**. `MAP-09 PASS 160/160 synthetic
ASan/UBSan`; `MAP-10 PARTIALLY INTEGRATED`. `boot-current` AVB `boot` mismatch
**BLOCKED**; no AVB change. No Halium. No firmware images committed.

## Overall status

**NOT READY — NO DEVICE INSTALLATION/BOOT TEST.** No `INSTALL`, `fastboot
flash/erase`, `fastboot boot`, reboot, GPT write, `mkfs` on device, `mknod`,
`fastboot flashing lock`, `flash_all_lock.sh`, no vbmeta change; no claim
`SYSTEMD`. `docs/00`.

### Blockers

- `sde` `C12A7328` ESP not created on device + `mkfs.fat` + `EFI` runtime.
- No `sgdisk` static ARM64 (OFOX `/system/bin/sgdisk` ARM64-PIE; own
  `gpt-esp-create.py`, not device-run).
- `update-binary` `OUTFD/ZIP`, `updater-script`, `unzip -p` runtime.
- Full checksummed backup + tested MIUI14/OFOX recovery.
- `boot sde49` stock backup.
- **ABL→U-Boot v0 + `ANDROID_BOOT_IMAGE` runtime**.
- **AVB `orange`+unlocked + `AVB0` + `veritymode` policy for U1+ESP+UTROOT**.
- `userdata sda34`→ext4 `LABEL=UTROOT` + `/sbin/init` + firmware + `resize2fs`.
- `root=LABEL=UTROOT`, `/dev/console`, `switch_root`,
  **kernel EFI→initramfs→UTROOT→systemd255 first-boot**.

## MAP-UBOOT-18→21 publication status (read-only unless noted)

Ringkasan (detail di `MAP-UBOOT-*.md` di folder ini):

- **Kernel v7.2**: PASS-static/build artifact, runtime UNPROVEN. Not rebuilt.
- **U-Boot Tauchgang**: standalone workflow; workflow run `47531864082` PASS;
  **ABL/AVB runtime UNPROVEN**; `fastboot boot`/`fastboot flash` not executed.
- **ESP**: `esp.img` FAT32 64MiB; systemd-boot v255 aa64; **ESP not on device;
  `C12A7328` runtime UNPROVEN**.
- **native initramfs**: `LABEL=UTROOT`, `switch_root`; **runtime UNPROVEN**.
- **rootfs UTROOT**: 6GiB ext4 `LABEL=UTROOT`, `e2fsck clean`, systemd 255;
  `userdata sda34` planned, not applied. **`SYSTEMD=UNPROVEN`**.
- **OrangeFox installer**: `UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip`;
  CHECK_ONLY + blocked INSTALL; no `mknod`.
- **microSD backup-only**: `NOT READY — BACKUP ONLY`.
- **OrangeFox runtime**: UNPROVEN (except read-only/offline PASS listed).
- **MAP-UBOOT-18**: dry-run `PASS=9 FAIL=1 UNPROVEN=5`. **MAP-UBOOT-18A**:
  CHECK ONLY. **MAP-UBOOT-18B**: NOT READY. **MAP-UBOOT-19**: concrete
  blockers. **MAP-UBOOT-20**: NOT READY. **MAP-UBOOT-20A**: verified backup.
  **MAP-UBOOT-21**: offline synthetic 4K GPT ESP PASS.
