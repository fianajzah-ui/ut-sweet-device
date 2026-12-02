# Kebijakan tidak flash

Ini berlaku sampai user memberikan izin eksplisit baru.

## Larangan

- Jangan menulis `boot`, `init_boot`, `vendor_boot`, `dtbo`, `vbmeta`, `super`,
  `system`, `vendor`, `product`, `odm`, `system_ext`, `metadata`, atau `userdata`.
- Jangan menjalankan `fastboot flash`, `edl`, `dd of=/dev/block/...`,
  `mke2fs /dev/block/...`, `mkfs.f2fs /dev/block/...`, atau `lpd load`.
- Jangan menjalankan script lama `ut-sweet-build` yang menimpa boot.
- Jangan memasang kembali/rootfs lama Halium.

## Yang masih diizinkan

- Membaca partisi (`dd if=...`), `getprop`, `df`, `md5sum`, `sha256sum`.
- Membuat dan memodifikasi berkas hanya di:
  - `/data/data/com.termux/files/home/ut-mainline-sweet/`
  - `/storage/emulated/0/Download/` untuk penyimpanan artifact
- Build di GitHub Actions yang hasilnya berupa artifact.

## Inventory aman yang dipertahankan

| Berkas | Fungsi |
|---|---|
| `/storage/emulated/0/Download/boot_sweet.img` | rollback boot stock |
| md5 `dbfee80cbd3cb1edb060c21020482262` | checksum rollback |
| `/data/data/com.termux/files/home/ut-sweet-build/last_log5.txt` | bukti OrangeFox pernah menimpa boot |
| OrangeFox recovery | jalur rollback, jangan dihapus |

## Gate sebelum flash (future)

Semua harus benar sebelum izin flash diminta:

1. `scripts/device-preflight.sh` menunjukkan boot saat ini == backup stock.
2. `SHA256SUMS` artifact lolos.
3. `u-boot.bin` (payload U-Boot Tauchgang) ada dan magic U-Boot valid (0x27051956).
4. `esp.img` (EFI System Partition FAT32) dan `vmlinuz.efi` (ARM64 EFI) terbentuk dengan benar.
5. Rencana pemulihan: OrangeFox + `boot_sweet.img` masih utuh.
6. User mengatakan secara eksplisit: **boleh flash sekarang**.

Tidak ada perintah flash yang dituliskan di repositori ini sampai gate itu lolos.
