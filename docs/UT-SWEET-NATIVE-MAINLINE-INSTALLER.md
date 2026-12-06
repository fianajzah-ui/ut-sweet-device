# Installer dua skrip — sweet UT Native Mainline

Installer dipisah menjadi **tepat dua skrip**. Tidak ada installer monolitik atau perintah U-Boot tersembunyi.

## Skrip

1. `scripts/01-INSTALL-UBOOT-ANTIX.sh`
   - dijalankan di **antiX Linux** dengan Fastboot dan perangkat `sweet`/`M2101K6G` di mode Fastboot;
   - memvalidasi payload U-Boot **U1** `u-boot-sm7150-xiaomi-sweet.img`;
   - membuktikan bootloader **unlocked** dan tidak mengunci/mengubah unlock state;
   - membackup `boot` stock;
   - satu-satunya tulis perangkat: `fastboot flash boot U1`;
   - readback `fastboot fetch boot`, `cmp`, SHA-256, dan `sync`.
2. `scripts/02-INSTALL-UT-SWEET-TARGET.sh`
   - dijalankan **terpisah** di **Linux ARM64 target**, bukan antiX host dan bukan U-Boot;
   - mewajibkan root, `STORAGE_ACCESS=linux-root`, Linux ARM64, dan **UFS nyata** dari sysfs;
   - backup GPT + full `userdata`, konfirmasi destruktif;
   - membuat ESP FAT32 **64MiB** pada slot GPT kosong yang sudah dipetakan;
   - memasang `esp.img`, readback `cmp` + SHA-256;
   - menulis ext4 `UTROOT` ke `userdata`, `e2fsck`, `resize2fs`, verifikasi `/sbin/init`.

**U-Boot U1 bukan Linux.** Jangan memasukkan perintah stage 2 ke shell U-Boot. Pinned U-Boot `CONFIG_CMD_GPT not set`; tidak ada perintah U-Boot `gpt`, `mkfs`, `mformat`, `dd`, `blkid`, `resize2fs`, `mknod`, atau `switch_root` yang diasumsikan. Stage 2 memerlukan mekanisme terpisah yang sudah tersedia untuk boot Linux ARM64 target dengan akses UFS nyata; mekanisme itu **tidak disediakan dan tidak diverifikasi** oleh dua skrip ini. Karena itu hasilnya hanya `STAGE1_PASS` / `STAGE2_STORAGE_PASS`, bukan klaim seluruh instalasi siap boot. `NOT_READY_TO_BOOT=YES`, `BOOT_READY=UNVERIFIED`, dan `INSTALLER_TARGET_BOOT_MECHANISM=UNVERIFIED` tetap dicetak. Tidak ada klaim runtime systemd/Lomiri.

## Payload checksum

- U1: `ANDROID!`, Android Boot Image v0, size **626688**, page 4096, `kernel_addr=0x8000`, kernel offset 4096, no ramdisk/second, empty cmdline, SHA-256 `e6c05bbd15c7967e6f3b2ef9c9e1c926b51b29c1c9c384d96eeed4317c2ee446`.
- Optional official deeper check `UBOOT_VERIFY=scripts/uboot-verify-sweet.py U_BOOT_NODTB=... SWEET_DTB=...`.
- `esp.img`: FAT32 64MiB, label `ESP`, `BOOTAA64.EFI`, `systemd-bootaa64.efi`, loader, `vmlinuz.efi`, `initramfs.cpio.gz`, sweet DTB; readback checksum; optional `ESP_IMG_SHA256`.
- `ut-sweet-sweet-utroot.ext4`: ext4 `UTROOT`, `/sbin/init`, size check, SHA-256 `7ae7fa5eacfcfc781de436a3e0f0a9b3efeb95a3a0d48e1975421dab251135c0`; size minimum 6442450944; verifikasi `e2fsck`.
- Backup stock boot + userdata SHA-256; backup GPT `sgdisk --backup`; `cmp` readback; `sync`; no `mknod`/`mktemp`.

## Stage 1 — antiX

```sh
CONFIRM=YES-FLASH-UT-SWEET \
PAYLOAD_DIR=/path/to/payload \
BACKUP_DIR=/path/to/stage1-backup \
RESULT_DIR=/path/to/stage1-result \
scripts/01-INSTALL-UBOOT-ANTIX.sh
```

`U1=/path/u-boot-sm7150-xiaomi-sweet.img` bisa digunakan langsung. `BOOT_PARTITION=boot` tidak boleh diubah. Optional read-only stock backup `BOOT_BLOCK=/dev/...`; jika tidak ada, `fastboot fetch boot`. Backup stock `boot-stock.img`. **Fastboot harus support fetch/readback; jika tidak, berhenti.** Tidak ada `fastboot reboot`, unlock/lock, erase/format, `fastboot boot`, `fastboot flash recovery|vbmeta|super|userdata`, EDL/LPD, `flash_all_lock.sh`, `mknod`, atau `mktemp`.

Jika stage 1 berhasil, boot secara terpisah ke Linux ARM64 target dengan akses UFS; script ini tidak mengasumsikan handoff ke U-Boot shell maupun boot Linux.

## Stage 2 — Linux ARM64 target, UFS nyata

Prasyarat: root; `STORAGE_ACCESS=linux-root`; `uname -s=Linux`; `uname -m=aarch64|arm64`; block devices read/write; `userdata` tidak mounted; UFS aktif `/sys/class/ufs_hba`; sysfs membuktikan UFS; no loop/dm/RAM/NVMe/microSD; tools `sgdisk blockdev lsblk dd sync sha256sum cmp e2fsck resize2fs blkid debugfs mdir findmnt flock`. `ESP_DISK=UFS_DEV`. `ESP_DEV` harus path partisi nomor `ESP_SLOT` pada disk yang sama; `ESP_SLOT` kosong, tidak digunakan, tidak overlap, tidak mengambil slot userdata. LBA harus tepat 64MiB dan sector 512/4096. Backup di `BACKUP_DIR`, bukan `/dev`, proc/sys, atau userdata.

```sh
STORAGE_ACCESS=linux-root \
CONFIRM=YES-FLASH-UT-SWEET \
CONFIRM_USERDATA=YES-WIPE-USERDATA \
CONFIRM_GPT=YES-CREATE-ESP \
CONFIRM_ESP=YES-WRITE-ESP \
CONFIRM_BACKUP=YES-BACKUP \
UFS_DEV=/dev/sda \
ESP_DISK=/dev/sda \
USERDATA_DEV=/dev/sda34 \
PARTITION_NAME=userdata \
ESP_SLOT=N \
ESP_FIRST_LBA=FIRST_LBA \
ESP_LAST_LBA=LAST_LBA \
ESP_DEV=/dev/sdaN \
PAYLOAD_DIR=/path/to/payload \
BACKUP_DIR=/path/to/external-backup \
RESULT_DIR=/path/to/result \
scripts/02-INSTALL-UT-SWEET-TARGET.sh
```

Semua konfirmasi wajib; tanpa konfirmasi tidak ada tulis GPT/ESP/userdata. Backup `gpt-before-esp.sgdisk.bin`, `gpt-before-esp.txt`, `userdata-before-utroot.img`, checksum, dan `esp-input.img`. Restore backup tidak otomatis; lakukan terpisah hanya setelah memverifikasi backup dan melepas target.

## Proteksi partisi

Hanya stage 1 menulis `boot`; hanya stage 2 menambah slot ESP baru + menulis `userdata`. **Tidak** menulis recovery, dtbo, vbmeta*, AVB0, super, system, vendor, product, odm, system_ext, metadata, abl*, xbl*, boot-other-names, GPT lain, modem, cache, persist*, misc, frp, secdata, keymaster*, keystore*, dsp, microSD, loop, device-mapper. Tidak ada `mknod`, `mktemp`, `mke2fs`, `fastboot flashing lock`, `fastboot erase`, `fastboot format`, `fastboot flash recovery`, `fastboot flash vbmeta`, `fastboot flash super`, `fastboot boot`, `edl`, `lpd`, `mode=build`. `sgdisk` hanya membuat satu slot ESP kosong; partisi lama tidak dihapus/digeser. `esp.img` hanya ditulis ke `ESP_DEV`, root payload hanya ke `USERDATA_DEV`. `root=LABEL=UTROOT rootfstype=ext4 rootwait`, `/sbin/init`, `switch_root`, `/newroot`, `/dev/console` tetap kontrak, namun kesiapan boot runtime belum dibuktikan.

## Validasi sintaks (tanpa flashing)

```sh
bash -n scripts/01-INSTALL-UBOOT-ANTIX.sh
bash -n scripts/02-INSTALL-UT-SWEET-TARGET.sh
```
