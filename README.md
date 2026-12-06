# Ubuntu Touch mainline — Xiaomi Redmi Note 10 Pro (`sweet`)

**Status:** Native Mainline, **NO HALIUM**; canonical `ext4` + `LABEL=UTROOT`.
**Belum ada runtime boot Ubuntu Touch yang diverifikasi.** Detail status &
blocker: [`docs/audit/STATUS.md`](docs/audit/STATUS.md) + [`docs/PROJECT-STATUS.md`](docs/PROJECT-STATUS.md).

Repositori **artifact-only** untuk membangun **Ubuntu Touch** dengan kernel
**mainline v7.2** pada **Xiaomi Redmi Note 10 Pro `sweet`** (Snapdragon 732G /
SM7150-AC). Hanya menghasilkan artifact build; **tidak pernah** menulis ke
partisi device, tidak flash, tidak uji perangkat. pmOS hanya rujukan arsitektur
boot; tidak memasukkan userspace/rootfs pmOS sebagai hasil akhir.

## Arsitektur boot (tidak diubah)

```
Xiaomi ABL
→ U-Boot Tauchgang (u-boot.bin)
→ EFI System Partition (esp.img, FAT32)
→ systemd-boot (ARM64; EFI/boot/BOOTAA64.EFI)
→ Ubuntu Touch kernel v7.2 (vmlinuz.efi) + sweet DTB + initramfs
→ Ubuntu Touch rootfs (ext4, label UTROOT)
```

`options root=LABEL=UTROOT rootfstype=ext4 rootwait`. Initramfs mencari root
via `blkid`, memasang di `/sysroot`, `switch_root /sysroot /sbin/init`.
Lihat [`docs/BOOT-ARCHITECTURE.md`](docs/BOOT-ARCHITECTURE.md).

## Build (tanpa flash)

Orkestrator: **`scripts/ut-mainline.sh`**; satu pipeline `scripts/build-all.sh`.
Komponen: `scripts/build-kernel.sh` (v7.2, LLVM 18), `scripts/build-rootfs.sh`,
`scripts/build-initramfs.sh`, `scripts/build-systemd-boot.sh`,
`scripts/make-esp.sh`, `scripts/efi-verify.sh`, `scripts/verify-artifacts.sh`.
Pin: `configs/pins.env`. Output `work/` + `out/`. Tanpa flash, tanpa klaim
PASS. Via CI `.github/workflows/build-mainline.yml` (`mode=build`) atau lokal
`FETCH_KERNEL=1 ./scripts/ut-mainline.sh`.

## Kebijakan tidak flash

Tidak ada `fastboot`/`edl`/`dd of=/dev/...`/`mke2fs /dev/...`, tidak menulis
partisi apa pun, tidak flash, tidak uji device. Lihat
[`docs/00-KEBIJAKAN-TIDAK-FLASH.md`](docs/00-KEBIJAKAN-TIDAK-FLASH.md).

## Recovery

OrangeFox `fox_sweet` + Linux `fastboot` + MIUI14 sweet fallback; backup
checksummed; tidak flash tanpa izin baru. Lihat [`docs/RECOVERY.md`](docs/RECOVERY.md)
+ [`docs/BACKUP-STRATEGY.md`](docs/BACKUP-STRATEGY.md).

## Dokumentasi

- Laporan audit: [`docs/audit/`](docs/audit/) (`MAP-*.md`, `ESP-*.md`, +
  [`STATUS.md`](docs/audit/STATUS.md)); lainnya [`docs/audits/`](docs/audits/).
- Docs: [`docs/architecture/`](docs/architecture/), [`docs/bootchain/`](docs/bootchain/),
  [`docs/boot/`](docs/boot/), [`docs/dynamic-partitions/`](docs/dynamic-partitions/),
  [`docs/lp-parser/`](docs/lp-parser/), [`docs/initramfs/`](docs/initramfs/),
  [`docs/kernel/`](docs/kernel/), [`docs/migration/`](docs/migration/).
- Native LP parser (C99, no Halium): [`native/lp-parser/`](native/lp-parser/).
- Project: [`docs/PROJECT-OVERVIEW.md`](docs/PROJECT-OVERVIEW.md),
  [`docs/PROJECT-STATUS.md`](docs/PROJECT-STATUS.md), [`docs/04-BUILD-CI.md`](docs/04-BUILD-CI.md),
  [`docs/DEVICE-STORAGE.md`](docs/DEVICE-STORAGE.md), [`docs/ROOTFS-UTROOT.md`](docs/ROOTFS-UTROOT.md).
