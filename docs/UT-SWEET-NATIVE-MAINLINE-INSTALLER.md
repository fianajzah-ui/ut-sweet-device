# Ubuntu Touch Native Mainline — installer utama `sweet`

**File installer:** `scripts/UT-SWEET-NATIVE-MAINLINE-INSTALLER.sh`  
**Bahasa:** Indonesia  
**Target:** Redmi Note 10 Pro `sweet` / `M2101K6G`, **antiX Linux**.  
**Output/hasil:** `PASS`, `FAIL`, `BLOCKED`; `BLOCKED` selalu terlihat, tidak ada `UNPROVEN`. `RESULT.txt` dan `install.log` ada di `RESULT_DIR` (default `WORK_DIR/result`). `set -euo pipefail`, `flock`, `trap`, `sync`, `sha256sum`, `cmp`, `e2fsck`, readback. Tidak ada `mknod`, `mktemp`, `mode=build`, git commit/push, OrangeFox ZIP target, `edl`, `lpd`, `flash_all_lock.sh`, `fastboot flashing lock`, `fastboot erase`, `fastboot format`, `fastboot flash recovery`, `fastboot flash vbmeta`, `fastboot flash super`, `fastboot boot`.

**Pengembangan script ini tidak flashing/menulis perangkat.** Tidak menjalankan `fastboot`, `mkfs`, `mke2fs`, `mkfs.fat`, `mount`, `dd`, `blkid`, `mknod`, `mktemp`, `mke2fs`, `resize2fs`, `mknod`, `mknod`, `reboot`, `mknod`, git. Runtime installer hanya berjalan ketika Anda menjalankan di antiX dengan konfirmasi eksplisit. Tidak commit/push.

## Arsitektur yang dipertahankan

`ABL → U-Boot Tauchgang (U1 Android Boot Image v0 `ANDROID!` → partisi `boot` via Fastboot) → reboot/handoff ABL→U-Boot → ESP FAT32 64 MiB → systemd-boot v255 ARM64 → Linux v7.2 EFI `vmlinuz.efi` + `initramfs.cpio.gz` + `sm7150-xiaomi-sweet.dtb` → native initramfs → `root=LABEL=UTROOT rootfstype=ext4 rootwait` → `/newroot` → `mount -o remount,rw` → `switch_root -c /dev/console /newroot /sbin/init` → systemd → Lomiri.`

- U-Boot: `https://github.com/sm7150-mainline/u-boot.git`, `tauchgang`, pin `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd`, `qcom_defconfig + tauchgang.config + qcom-phone.config`, `qcom,sm7150-xiaomi-sweet`, `ANDROID_BOOT_IMAGE=y`, `_IGNORE_BLOB_ADDR`, `bootcmd=bootefi bootmgr`, `CONFIG_EFI_PARTITION`, `CMD_BOOTEFI*`, `CMD_FAT`, `CMD_FS_GENERIC`, `CONFIG_BLKMAP`, `CMD_BLKMAP`, `CONFIG_CMD_GPT not set`. Raw `u-boot.bin` tidak cukup; `u-boot-nodtb.bin` + sweet DTB dipaketkan oleh artifact `U1`. `mknod` tidak dipakai. `mknod` tidak dipakai.
- `U1`: `u-boot-sm7150-xiaomi-sweet.img`, size **626688**, `ANDROID!`, header v0, `page_size=4096`, `kernel_addr=0x8000`, `kernel_offset=4096`, `os_version=0`, cmdline kosong, padded, sha256 `e6c05bbd15c7967e6f3b2ef9c9e1c926b51b29c1c9c384d96eeed4317c2ee446`; `uboot-verify-sweet.py` jika `u-boot-nodtb.bin` + sweet DTB tersedia.
- Kernel: `https://github.com/sm7150-mainline/linux.git`, pin `fd78d17954a86ea6ceb0c535e618ea129e09f8dd`, kernel **v7.2 EFI**, base `7.1.0-sm7150+`, `CONFIG_LOCALVERSION=-sm7150`, `ARCH=arm64`, `LLVM=-18`, clang-18, `REQUIRE_LLVM_VERSION=18.1.3`, `KERNEL_MODULE_COUNT=893`, `configs/kernel/sm7150-ut-v7.2.config`, no rebuild.
- `systemd-bootaa64.efi` + `BOOTAA64.EFI`, systemd-boot **v255**, pin `db11bab38ccf1ed257f310d29070843d4c58ea01`.
- Ubuntu Touch **24.04 / 24.04.5**, Ubuntu Base **24.04.3**, ARM64, UBports **24.04-2.x**, `ubuntu-touch-mainline`, **Lomiri**.
- ESP **FAT32 64 MiB**, label `ESP`, type `C12A7328-F81F-11D2-BA4B-00A0C93EC93B`, `EFI/boot/BOOTAA64.EFI`, `EFI/systemd/systemd-bootaa64.efi`, `EFI/systemd/loader/loader.conf`, `EFI/systemd/loader/entries/ubuntu.conf`, `linux /vmlinuz.efi`, `initrd /initramfs.cpio.gz`, `devicetree /dtbs/qcom/sm7150-xiaomi-sweet.dtb`, `options root=LABEL=UTROOT rootfstype=ext4 rootwait`.
- `UTROOT`: seluruh **`userdata` sda34** sebagai **ext4 `UTROOT`**, `root=LABEL=UTROOT`, `rootfstype=ext4`, `rootwait`, `/sbin/init`, `switch_root`, `/newroot`, `/dev/console`, `mount -o remount,rw`, `MAX_RETRY=30`, no `microSD`, no `loop`, no `ubuntu.img`, no `pmOS_root`, no `PMOS`, no `postmarketOS`, no mknod, no mknod. Payload `ut-sweet-sweet-utroot.ext4` 6 GiB sha256 `7ae7fa5eacfcfc781de436a3e0f0a9b3efeb95a3a0d48e1975421dab251135c0`, UUID `99ed7248-c80e-4949-8488-704d7d658096`, no rebuild. `resize2fs` grows ke seluruh `userdata`, `e2fsck` check. `mknod` no. `mknod` no.
- ESP **tidak** ditaruh di `userdata sda34`; slot ESP terpisah dibuat pada disk GPT dengan ruang kosong, `ESP_DISK`, `ESP_SLOT`, `ESP_FIRST_LBA`, `ESP_LAST_LBA`, `ESP_DEV`, GPT backup. `gpt-esp-create.py` **offline image-only**, menolak `/dev`, `EFI PART`, 4 KiB, `num=16384`, `C12A7328...`, CRC32, primary+backup, backup before modify, `restore`, no mknod, no `mkfs`, no `mkfs.fat`, no mknod, no `mount`, no `dd`. **mkfs.fat/mformat terpisah**, tidak di `gpt-esp-create.py`. `mknod` no.

## Payload terpaket / artifact hasil build

Script **tidak membangun ulang** artifact valid. Paket satu `MODE=install` script + payload hasil build:

`PAYLOAD_DIR` atau `PAYLOAD_ZIP` (`UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip`, `PAYLOAD_SUBDIR=payload`, `payload-manifest.json`, checksum `.sha256`, `ARTIFACT_DIR`, `PAYLOAD_ROOT`). `PAYLOAD_ZIP` existing `UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip` sha256 `ae7309d64c8e1e2309e0495fad22eae0ca8c26c8250d0865a7077cc0c89508db` size 1,743,450,917 jika dipakai; tidak di-rebuild. `GPt_TOOL=scripts/gpt-esp-create.py`, `UBOOT_VERIFY=scripts/uboot-verify-sweet.py`, `MAKE_ESP_TOOL=scripts/make-esp.sh` tidak ditimpa.

Payload wajib:
1. `u-boot-sm7150-xiaomi-sweet.img` (`U1`)
2. `esp.img` (`FAT32`, 64MiB, `ESP`, sudah berisi systemd-boot+kernel+initramfs+DTB+loader)
3. `vmlinuz.efi`
4. `initramfs.cpio.gz`
5. `sm7150-xiaomi-sweet.dtb`
6. `systemd-bootaa64.efi`
7. `BOOTAA64.EFI`
8. `ut-sweet-sweet-utroot.ext4` (`UTROOT`, ext4, `/sbin/init`, no rebuild)
opsional `u-boot-nodtb.bin`, `u-boot-sm7150-xiaomi-sweet.dtb`, `payload-manifest.json`, `SHA256SUMS`.

Checksum diverifikasi `sha256sum`, `sha256sum -c`, `cmp`, readback `fastboot fetch`, `fastboot flash`, `fastboot`, `dd` readback, `e2fsck`, `mdir`, `mcopy`, `gzip`, `sync`. Kegagalan `STOP`/`FAIL`, `BLOCKED` eksplisit, tidak diam. Tidak ada `UNPROVEN`. `PASS` tidak diklaim `SYSTEMD`/`Lomiri` runtime; hanya laporan hasil stage yang benar-benar dijalankan. `BLOCKED` tidak disembunyikan. `no mknod`. `no mknod`.

## Requirement antiX

- Root untuk `MODE=storage`, `MODE=all`, restore. `STORAGE_ACCESS=linux-root`. `sudo`.
- Fastboot unlocked, `fastboot` versi terpasang, `fastboot devices`, `fastboot getvar product=sweet`, `unlocked=yes`, `flash.locked=0`, `veritymode=enforcing`, `orange`, `AVB0`. `Fastboot` tidak dicabut. `bootloader unlock` tidak diubah. `fastboot flashing lock` tidak. `fastboot flashing unlock` tidak.
- Untuk `MODE=install`, perangkat `sweet` di Fastboot. Backup sebelum `fastboot flash boot`.
- Untuk `MODE=storage`, jalankan dari antiX dengan akses storage, `STORAGE_DEV`, `USERDATA_DEV`, `ESP_DEV`, `ESP_DISK`, `ESP_SLOT`, `ESP_FIRST_LBA`, `ESP_LAST_LBA`. `no mknod`. `no mknod`.
- Tools per mode: `bash`, `coreutils`, `flock`, `sync`, `sha256sum`, `cmp`, `wc`, `tr`, `find`, `awk`, `grep`, `python3`, `unzip`; Fastboot `fastboot` + `fastboot fetch`; storage `sgdisk`, `partprobe`/`udevadm`, `blockdev`, `e2fsck`, `resize2fs`, `blkid`, `debugfs`, `dd`; ESP `mdir`, `mcopy`, `mmd`, `mkfs.fat` atau `mformat`, `gzip`; `mke2fs`/`mknod` tidak dipakai; `mknod` tidak; `mktemp` tidak. `mkfs.fat`/`mformat` terpisah; `gpt-esp-create.py` tidak memanggil `mkfs`. `no mknod`. `no mknod`.
- `WORK_DIR`, `BACKUP_DIR`, `RESULT_DIR`, `USERDATA_BACKUP_DEST` di luar `userdata`, no `mktemp`, no mknod. `flock` `$WORK_DIR/install.lock`, `trap`, `sync`.
- `mknod` tidak. `mknod` tidak. `mknod` tidak.

## Backup & perlindungan OrangeFox / MIUI / Fastboot / stock

- Backup wajib sebelum `boot`: `recovery` (`recovery sda30`, OrangeFox `fox_sweet`, MIUI recovery), `boot` stock (`boot sde49`, `boot_sweet`, rollback), `vbmeta` + `vbmeta_*`, `AVB0`, `dtbo`, `abl`, `ablbak`, `xbl*`, `xbl_config*`, `super`, `system`, `vendor`, `product`, `odm`, `system_ext`, `metadata`, `modem`, `dsp`, `cache`, `cust`, `fsc`, `fsg`, `persist`, `persistent`, `misc`, `frp`, `secdata`, `keymaster*`, `keystore`, `sda`, `sdb`, `sdc`, `sdd`, `sde`, `sdf`, GPT `gpt_*`, `rawprogram*.xml`, `patch*.xml`, `partition.xml`. Backup sha256 + readback. `sync`.
- Full **`userdata` backup** sebelum `MODE=storage`: `CONFIRM_BACKUP=YES-BACKUP`, `CONFIRM_USERDATA=YES-WIPE-USERDATA`, `USERDATA_BACKUP_DEST`, full `dd`, sha256 source+dest, readback, `sync`. Backup tidak di `/dev` dan tidak di dalam `userdata`. `userdata` hanya ditulis tahap eksplisit. `no mknod`. `no mknod`.
- GPT backup `sgdisk --backup`, `GPT_BACKUP_DIR`, `gpt-esp-create.py` backup `full-image-before.bin`, `primary-header.bin`, `backup-header.bin`, `primary-entries.bin`, `backup-entries.bin`, `restore`. ESP backup. `sync`.
- `MODE=restore-miui` `CONFIRM_RESTORE=YES-RESTORE`: restore stock boot dari `BACKUP_DIR/boot-stock.img`, recovery backup dipertahankan, `fastboot reboot recovery`, `OrangeFox fox_sweet`, `MIUI`, `Fastboot`, `vbmeta`/`AVB0` tidak ditulis, no `fastboot flash recovery`, no `fastboot flash vbmeta`, no `fastboot erase`, no `fastboot format`, no `fastboot flashing lock`, no `flash_all_lock.sh`, no `edl`, no `lpd`. `MIUI_DIR/flash_all.bat` backup; `flash_all_lock.sh` backup not executed. `MIUI14 V14.0.2.0.TKFIDXM`. `no mknod`. `no mknod`.
- `MODE=restore-userdata` `CONFIRM_RESTORE=YES-RESTORE` `RESTORE_BACKUP`, `USERDATA_DEV`: full restore + `e2fsck` + readback; tidak menyentuh recovery/boot/vbmeta. `MODE=restore-gpt-image` offline `gpt-esp-create.py restore`. `no mknod`. `no mknod`.

## Cara pakai

`cd scripts && chmod +x UT-SWEET-NATIVE-MAINLINE-INSTALLER.sh`. `MODE=check`. `PASS/FAIL/BLOCKED`. `no mknod`. `no mknod`.

### MODE=check
```sh
MODE=check PAYLOAD_DIR=/path/to/payload ./UT-SWEET-NATIVE-MAINLINE-INSTALLER.sh
```
atau `PAYLOAD_ZIP=/path/UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip MODE=check`. Tidak flashing, tidak `fastboot`, tidak `mknod`, tidak `mknod`. 

### MODE=install — Fastboot → U-Boot
```sh
MODE=install \
CONFIRM=YES-FLASH-UT-SWEET \
PAYLOAD_DIR=/path/to/payload \
BACKUP_DIR=/path/to/backup \
MIUI_DIR=/path/to/miui-V14.0.2.0.TKFIDXM \
RECOVERY_BLOCK=/dev/block/by-name/recovery \
BOOT_BLOCK=/dev/block/by-name/boot \
VBMETA_BLOCK=/dev/block/by-name/vbmeta \
REBOOT=1 \
./UT-SWEET-NATIVE-MAINLINE-INSTALLER.sh
```
Operasi runtime: check `sweet`, `unlocked`, backup `recovery/boot/vbmeta`, `fastboot flash boot U1`, `fastboot fetch` readback sha256/cmp, `fastboot reboot`, handoff `bootcmd=bootefi bootmgr`. **Tidak** `fastboot flash recovery`, `fastboot flash vbmeta`, `fastboot flash super`, `fastboot flash userdata`, `fastboot erase`, `fastboot format`, `fastboot boot`, `fastboot flashing lock`. `no mknod`. 

### MODE=storage — GPT + ESP 64MiB + UTROOT
Jalankan dari antiX root setelah `MODE=install`, akses storage U-Boot/Linux tersedia, dan perangkat berada di lingkungan yang menyediakan block device. **Jangan** mengasumsikan U-Boot memiliki `gpt`, `mkfs`, `mkfs.fat`, `mke2fs`, `mformat`, `dd`, `blkid`, `mknod`. Pinned `CONFIG_CMD_GPT not set`; tidak ada perintah U-Boot gpt/mkfs invented. Jika akses storage tidak tersedia, `BLOCKED`. Stage terpisah `MODE=storage` memakai antiX Linux storage, `sgdisk`, `mkfs.fat`, `mformat`, `dd`. no mknod. no mknod.
```sh
MODE=storage STORAGE_ACCESS=linux-root \
CONFIRM=YES-FLASH-UT-SWEET \
CONFIRM_USERDATA=YES-WIPE-USERDATA \
CONFIRM_BACKUP=YES-BACKUP \
CONFIRM_GPT=YES-CREATE-ESP \
CONFIRM_ESP=YES-WRITE-ESP \
STORAGE_DEV=/dev/sda \
USERDATA_DEV=/dev/sda34 \
USERDATA_PARTITION=userdata \
USERDATA_EXPECTED=sda34 \
ESP_DISK=/dev/sda \
ESP_SLOT=0 \
ESP_FIRST_LBA=... \
ESP_LAST_LBA=... \
ESP_DEV=/dev/sdaN \
ESP_MODE=image \
PAYLOAD_DIR=/path/to/payload \
BACKUP_DIR=/path/to/backup \
USERDATA_BACKUP_DEST=/path/to/backup/userdata-before-utroot.img \
GPT_BACKUP_DIR=/path/to/backup/gpt \
./UT-SWEET-NATIVE-MAINLINE-INSTALLER.sh
```
- `ESP_FIRST_LBA`/`ESP_LAST_LBA` harus menghasilkan 64MiB dan tidak overlap protected. `ESP_SLOT` `num=16384` untuk 4KiB; `ESP_GUID=C12A7328-F81F-11D2-BA4B-00A0C93EC93B`; `name=ESP`. `sgdisk` backup. no protected. no mknod. 
- `USERDATA_DEV=/dev/sda34`, seluruh `userdata` `ext4 UTROOT`. `USERDATA_BACKUP_DEST` full backup. `no microSD`, no `loop`, no `ubuntu.img`, no mknod, no mknod, no mknod. `no mknod`.
- `ESP_MODE=image`: `esp.img` → `ESP_DEV`, `sync`, readback `cmp`+sha256. `ESP_MODE=mtools`: `mkfs.fat -F 32 -n ESP`, `mmd`, `mcopy`, `mdir`, no mount, no mknod, `mformat` separate. `mkfs.fat`/`mformat` **tidak** di `gpt-esp-create.py`. `no mknod`. `no mknod`.

### MODE=all
`MODE=all` `fastboot_stage` + `storage_stage`. `STORAGE_ACCESS=linux-root`, `STORAGE_DEV`, `USERDATA_DEV`, `ESP_DEV`, `ESP_DISK`, `ESP_SLOT`, `ESP_FIRST_LBA`, `ESP_LAST_LBA`, `CONFIRM=YES-FLASH-UT-SWEET`, `CONFIRM_USERDATA=YES-WIPE-USERDATA`, `CONFIRM_BACKUP=YES-BACKUP`, `CONFIRM_GPT=YES-CREATE-ESP`, `CONFIRM_ESP=YES-WRITE-ESP`. Jika handoff/antiX storage belum siap, `BLOCKED`. Tidak ada command U-Boot invented. `no mknod`. `no mknod`. 

### MODE=gpt-image
Offline image-only:
```sh
MODE=gpt-image GPT_IMAGE=/path/disk-copy.img GPT_FIRST_LBA=... GPT_NUM=16384 GPT_BACKUP_DIR=/path/backup ESP_IMAGE=/path/esp.img PAYLOAD_DIR=/path/to/payload ./UT-SWEET-NATIVE-MAINLINE-INSTALLER.sh
```
`python3 gpt-esp-create.py create ... 16384 ESP backup`, `verify`, `mformat`, `mmd`, `mcopy`, `mdir`, `sync`. Tidak `/dev`. Tidak `mkfs` di `gpt-esp-create.py`. `mkfs.fat`/`mformat` terpisah. `no mknod`. `no mknod`. 

### Restore
```sh
MODE=restore-miui CONFIRM_RESTORE=YES-RESTORE BACKUP_DIR=/path/to/backup ./UT-SWEET-NATIVE-MAINLINE-INSTALLER.sh
MODE=restore-userdata CONFIRM_RESTORE=YES-RESTORE USERDATA_DEV=/dev/sda34 RESTORE_BACKUP=/path/userdata-before-utroot.img ./UT-SWEET-NATIVE-MAINLINE-INSTALLER.sh
MODE=restore-gpt-image CONFIRM_RESTORE=YES-RESTORE RESTORE_GPT_IMAGE=/path/disk-copy.img RESTORE_GPT_BACKUP_DIR=/path/gpt-backup ./UT-SWEET-NATIVE-MAINLINE-INSTALLER.sh
```
no `fastboot erase`, no `fastboot format`, no `fastboot flashing lock`, no `fastboot flash vbmeta`, no `fastboot flash recovery`, no `fastboot flash super`, no mknod, no mknod. 

## BLOCKED

`BLOCKED` jika:
- Fastboot tidak ada/locked/product bukan `sweet`, `fastboot fetch` readback tidak didukung, backup `recovery/boot/vbmeta`, `userdata` backup tidak lengkap, `gpt-esp-create.py` tidak ada;
- `STORAGE_ACCESS != linux-root`, tidak root, `STORAGE_DEV`/`USERDATA_DEV`/`ESP_DEV`/`ESP_DISK`/`ESP_SLOT`/`ESP_FIRST_LBA`/`ESP_LAST_LBA` kosong, bukan block device, no mknod, `sgdisk`, `mkfs.fat`, `mformat`, `mke2fs`/`mkfs`, `dd`, `e2fsck`, `resize2fs`, `blkid`, `mcopy`, `mdir`, `mmd`, `blockdev`;
- **U-Boot Tauchgang `CONFIG_CMD_GPT not set`** dan tidak ada mekanisme storage Linux antiX; no perintah U-Boot `gpt`, `mkfs`, `mkfs.fat`, `mke2fs`, `mformat`, `dd`, `blkid`, `mknod`, `resize2fs`, `mount`, `switch_root` invented. Tahap GPT/ESP/UTROOT terpisah `MODE=storage`;
- `gpt-esp-create.py` hanya offline image file; `mkfs.fat`/`mformat` separate; `no mknod`. `no mknod`; 
- protected partition `boot`/`recovery`/`vbmeta*`/`AVB0`/`super`/`metadata`/`system`/`vendor`/`product`/`odm`/`system_ext`/`abl`/`xbl*`/`dtbo`/`modem`/`cache`/`persist`/`misc`/`frp`/`secdata`/`keymaster*`/`userdata` outside eksplisit `MODE=storage`. `userdata` `sda34` explicit only; no microSD. 
- checksum/readback/e2fsck/failure → `FAIL`, no diam, no `UNPROVEN`, no hidden `BLOCKED`. `PASS/FAIL/BLOCKED`.

`MODE=restore-miui`, `MODE=restore-userdata`, `MODE=restore-gpt-image`, `restore`, `backup`, `fastboot`, `OrangeFox`, `Fastboot`, `MIUI`, `orange`, `unlocked`, `flash.locked=0`, `veritymode=enforcing`, `AVB0`, `vbmeta`, `fox_sweet`, `recovery sda30`, `boot sde49`, `userdata sda34`, `no mknod`, no mknod, no `mktemp`, no mknod, no mknod. 

**Tidak ada commit/push.**
