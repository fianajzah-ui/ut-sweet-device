# AUDIT LANJUTAN READ-ONLY: KOMPATIBILITAS INITRAMFS UBUNTU DENGAN U-BOOT EFI (SWEET)

Tanggal: 2026-11-29  
Repository: `fianajzah-ui/ut-sweet-device`  
Laporan pendahulu: [`docs/audits/UBOOT_EFI_UBUNTU_COMPATIBILITY.md`](UBOOT_EFI_UBUNTU_COMPATIBILITY.md)

## Ruang lingkup, acuan, dan batasan

Audit ini menentukan apakah initramfs dan rootfs Ubuntu UT yang sudah tersedia dapat dipakai melalui jalur:

```text
U-Boot tauchgang → UEFI Boot Manager → Linux v7.2 → initramfs Ubuntu → microSD KUNKUN → ubuntu.img UTROOT
```

Semua pemeriksaan bersifat **READ-ONLY**:

- tidak ada `fastboot`, reboot, flash, `dd`, penulisan partisi/microSD;
- tidak ada build, download asset image, atau pengubahan source, config, DTS, image, initramfs, rootfs, dan artefak UT;
- ekstraksi initramfs hanya dilakukan di direktori temporary terpisah;
- tidak ada boot perangkat yang dijalankan atau dianggap terbukti.

Acuan commit:

| Komponen | Commit/versi | Keterangan |
|---|---|---|
| U-Boot | `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd` | `tauchgang` |
| Linux target | `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` | `v7.2` |
| Kernel UT sekarang | `v6.13.4` | `641573a636580b92a2bb293440d5affb2301e8cb` |
| Initramfs UT | `initramfs.cpio.gz` | lokal, dibaca langsung |
| Rootfs UT | `ubuntu.img` | ext4, label `UTROOT`, lokal, dibaca langsung |

Klasifikasi yang dipakai:

- **TERKONFIRMASI**: dibaca langsung dari artefak atau baris source/config.
- **INDIKASI**: konsisten secara source/static, tetapi bergantung pada asumsi atau runtime yang belum diuji.
- **BELUM DIKETAHUI**: artefak, `.config` final, isi ESP, atau log runtime tidak tersedia.

Ringkasan eksekutif:

1. `boot.img` UT adalah Android boot image **header v2** yang valid; kernel, ramdisk, dan DTB keduanya **terdeklarasi** dengan hash yang cocok.
2. `/init` initramfs bersifat generik: ia hanya membaca `/proc/cmdline`, tidak membaca Android boot header, tidak memuat modul, dan tidak memiliki ketergantungan fungsional pada Android init/binder/ashmem/libhybris.
3. Terdapat ketidaksesuaian nyata untuk target v7.2: initramfs UT tidak membawa modul, sementara fragment `sm7150.config` v7.2 men-set `CONFIG_EXFAT_FS=m`; rootfs juga hanya membawa modul `6.13.4-sm7150+`.
4. U-Boot `tauchgang` **memiliki** dukungan LoadFile2 initrd di source; kegagalan potensial ada pada konfigurasi EFI/ESP/Boot#### yang belum diverifikasi, bukan pada ketiadaan mekanisme.
5. Keputusan akhir: **INITRAMFS NEEDS ADAPTATION**.

---

## A. Pemeriksaan artefak lokal UT

Lokasi artefak:

`/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-rebuild-220d33785f4c33a95974a83f804c92214bd5b051`

### A.1 Hash artefak — TERKONFIRMASI

| File | SHA-256 | Status |
|---|---|---|
| `boot.img` | `a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf` | `TERKONFIRMASI` |
| `Image.gz` | `0c27c2b296149839348db67516899f27bd0aa68b370094e0e5def1e3f74a966d` | `TERKONFIRMASI` |
| `initramfs.cpio.gz` | `75a4631e27813c17d7c992d735268d68ecc5d52e8c940ea625e8d6424a6bc044` | `TERKONFIRMASI` |
| `dtbs/qcom/sm7150-xiaomi-sweet.dtb` | `d7a8c4bee2addf4a38caa8ecb4aab7c3073773b9b03edc12e4aaddcb82a5899d` | `TERKONFIRMASI` |
| `ubuntu.img` | `1aa832018b49d109be412f8135e4f915e5c7cd7af2c9f4996996e9da15f38dd9` | `TERKONFIRMASI` |

Nilai di atas cocok dengan `SHA256SUMS` dan `manifest.json` di direktori artefak.

### A.2 Struktur Android boot image v2 — TERKONFIRMASI

Header diparsing langsung dari 1660 byte pertama `boot.img` memakai format `boot_img_hdr_v2` AOSP.

| Field | Nilai | Status |
|---|---:|---|
| `magic` | `ANDROID!` | `TERKONFIRMASI` |
| `kernel_size` | `14309052` byte | `TERKONFIRMASI` |
| `kernel_addr` | `0x00008000` | `TERKONFIRMASI` |
| `ramdisk_size` | `2018681` byte | `TERKONFIRMASI` |
| `ramdisk_addr` | `0x01000000` | `TERKONFIRMASI` |
| `second_size` / `second_addr` | `0` / `0` | `TERKONFIRMASI` |
| `tags_addr` | `0x00000100` | `TERKONFIRMASI` |
| `page_size` | `4096` | `TERKONFIRMASI` |
| `header_version` | `2` | `TERKONFIRMASI` |
| `header_size` | `1660` | `TERKONFIRMASI` |
| `name` | `sweet` | `TERKONFIRMASI` |
| `recovery_dtbo_size` / `recovery_dtbo_offset` | `0` / `0` | `TERKONFIRMASI` |
| `dtb_size` | `90088` byte | `TERKONFIRMASI` |
| `dtb_addr` | `0x01f00000` | `TERKONFIRMASI` |

Payload dan hash:

| Payload | Offset | Ukuran | SHA-256 | Status |
|---|---:|---:|---|---|
| kernel | `0x1000` | `14309052` | `0c27c2b296149839348db67516899f27bd0aa68b370094e0e5def1e3f74a966d` | `TERKONFIRMASI` |
| ramdisk | `0x00DA7000` | `2018681` | `75a4631e27813c17d7c992d735268d68ecc5d52e8c940ea625e8d6424a6bc044` | `TERKONFIRMASI` |
| DTB | `0x00F94000` | `90088` | `d7a8c4bee2addf4a38caa8ecb4aab7c3073773b9b03edc12e4aaddcb82a5899d` | `TERKONFIRMASI` |

Catatan koreksi: DTB **tidak** sekadar di-append tanpa metadata. Field v2 `dtb_size` dan `dtb_addr` berisi nilai bukan nol seperti pada tabel di atas. Klaim sebaliknya tidak dipakai dalam audit ini.

Cmdline persis di header:

```text
console=tty0 rw init=/init root=/dev/ram0 rootwait loop.max_part=0 utroot=LABEL=UTROOT:/ubuntu.img utroot_fallback=/dev/mmcblk0p1:/ubuntu.img utroot_fstype=auto utroot_opts=rw androidboot.hardware=qcom androidboot.device=sweet
```

Kernel payload hasil dekompresi `Image.gz` diawali `MZ` dan `PE\0\0` dengan machine `0xaa64` — `TERKONFIRMASI` bahwa ini adalah EFI application AArch64. Ini mendukung muatan kernel melalui jalur UEFI, tetapi bukan bukti booting runtime.

### A.3 Isi initramfs — TERKONFIRMASI

Ekstraksi read-only ke temporary directory menghasilkan 28 entri: 12 direktori, 6 file reguler, 10 symlink.

| Entitas | Keterangan | Status |
|---|---|---|
| `/init` | Shell script UT, 4351 byte, SHA-256 `66fcb5f20773bddf16e0d9d8b41f0a5ac3c07a71850804503bd87bd62376e724` | `TERKONFIRMASI` |
| `/bin/busybox` | Applets: `cat`, `echo`, `losetup`, `mkdir`, `mount`, `sh`, `sleep`, `switch_root`, `umount` | `TERKONFIRMASI` |
| `/sbin/blkid` | Biner util-linux, bukan symlink BusyBox | `TERKONFIRMASI` |
| `/lib/aarch64-linux-gnu/libblkid.so.1.1.0` | Dependensi `blkid` | `TERKONFIRMASI` |
| `/lib/aarch64-linux-gnu/libc.so.6` | Dependensi `blkid` | `TERKONFIRMASI` |
| `/lib/ld-linux-aarch64.so.1` | Loader dinamis | `TERKONFIRMASI` |
| `/dev`, `/proc`, `/sys`, `/newroot`, `/run/utroot` | Direktori mount point | `TERKONFIRMASI` |

Alur `/init`:

1. `export PATH=/bin:/sbin:/usr/bin:/usr/sbin`.
2. Mount `devtmpfs` ke `/dev`, `proc` ke `/proc`, `sysfs` ke `/sys`.
3. Parsing **hanya** `/proc/cmdline`: `utroot=`, `utroot_fallback=`, `utroot_opts=`, `utroot_fstype=`.
4. `utroot` wajib ada; bila kosong, script masuk shell.
5. `resolve_dev()`:
   - `LABEL=*` / `UUID=*` dicari dengan parse teks `blkid`;
   - `PARTUUID=*` sengaja gagal;
   - `/dev/...` dipakai langsung lalu dicek dengan `[ -b ... ]`.
6. Kandidat: `utroot`, `utroot_fallback`, `/dev/mmcblk0p1`, `/dev/mmcblk1p1`, `/dev/sda1`, `/dev/block/mmcblk0p1`.
7. Carrier di-mount ke `/run/utroot` memakai `utroot_fstype=auto` dan `utroot_opts=rw`.
8. File `/ubuntu.img` dicek, lalu `losetup -f`, `losetup $LOOP_DEV /ubuntu.img`.
9. Loop device di-mount ke `/newroot`.
10. `cd /newroot`, `umount /run/utroot`, lalu `exec switch_root /newroot /sbin/init`.
11. Retry 20 kali dengan `sleep 1` bila belum berhasil.

Yang **tidak ada** di initramfs — `TERKONFIRMASI`:

- file `.ko`, `modules.dep`, `modprobe`, `insmod`, `depmod`;
- pemanggilan modprobe/insmod/depmod di `/init`;
- script atau biner Android init;
- pemakaian `binder`, `ashmem`, `libhybris`, `/vendor`, `/system`;
- parsing `androidboot.*`;
- ketergantungan fungsional pada `/dev/block` — path itu hanya salah satu kandidat fallback;
- string `KUNKUN`.

Yang ada terkait label — `TERKONFIRMASI`:

- string `UTROOT` hanya berasal dari token cmdline `utroot=LABEL=UTROOT:/ubuntu.img`;
- `blkid` dipanggil **sebelum** loop device dibuat, sehingga label ext4 di dalam `ubuntu.img` belum terlihat pada tahap resolusi;
- kandidat fallback device menjadi jalur praktis bila partisi pembawa tidak berlabel `UTROOT`.

Artinya, pernyataan “initramfs mencari label `KUNKUN`” **tidak terbukti** dari artefak ini — `BELUM DIKETAHUI` untuk asumsi lama tersebut, dan `TERKONFIRMASI` bahwa string `KUNKUN` tidak ada.

### A.4 Dependensi Android-specific dan boot header — TERKONFIRMASI

`/init` tidak membaca Android boot header. Ia hanya bergantung pada:

- `/proc/cmdline` memuat `utroot=...:/ubuntu.img`;
- kernel menyediakan driver storage/filesystem/loop/devtmpfs;
- bootloader menyediakan kernel, initrd, DTB, dan cmdline.

`root=/dev/ram0`, `init=/init`, dan `rootwait` **diabaikan** oleh script. `init=/init` hanya cocok dengan default kernel saat initramfs dipakai; rootfs akhir tetap dipilih lewat `switch_root /newroot /sbin/init`.

Kesimpulan:

| Pertanyaan | Jawaban | Status |
|---|---|---|
| Apakah initramfs bisa dipakai tanpa Android boot header? | Ya secara logika kode: tidak ada pembacaan header. Cmdline `utroot*` dan handoff kernel/initrd/DTB tetap wajib disediakan jalur EFI. | `TERKONFIRMASI` untuk ketergantungan kode; `BELUM DIKETAHUI` untuk boot runtime |
| Apakah ramdisk Android otomatis dipakai `bootefi bootmgr`? | Tidak. Lihat bagian D. | `TERKONFIRMASI` |

---

## B. Pemeriksaan rootfs Ubuntu `ubuntu.img`

### B.1 Metadata filesystem — TERKONFIRMASI

| Item | Nilai | Status |
|---|---|---|
| Filesystem | ext4, `Linux rev 1.0` | `TERKONFIRMASI` |
| Label | `UTROOT` | `TERKONFIRMASI` |
| UUID | `178b0c54-1c78-40b7-a84f-6481082e32b7` | `TERKONFIRMASI` |
| Ukuran | `1572864` blok × 4096 byte = 6 GiB | `TERKONFIRMASI` |
| State | `clean` | `TERKONFIRMASI` |
| Features | `has_journal ext_attr resize_inode dir_index filetype extent 64bit flex_bg sparse_super large_file huge_file dir_nlink extra_isize metadata_csum` | `TERKONFIRMASI` |

`/sbin/init` adalah symlink ke `../lib/systemd/systemd`, dan targetnya ada — `TERKONFIRMASI`. `/etc/fstab` hanya berisi komentar `# UNCONFIGURED FSTAB FOR BASE SYSTEM` — `TERKONFIRMASI`.

### B.2 Firmware Qualcomm untuk sweet — TERKONFIRMASI

Direktori `/usr/lib/firmware/qcom/sm7150/sweet/` berisi:

| File | Ukuran (byte) |
|---|---:|
| `a615_zap.mbn` | 14272 |
| `adsp.mbn` | 19637192 |
| `adspr.jsn`, `adsps.jsn`, `adspua.jsn` | 403, 405, 555 |
| `cdsp.mbn` | 2922004 |
| `ipa_fws.mbn` | 29120 |
| `modem.mbn` | 62296272 |
| `modem_pr/` | direktori konfigurasi modem |
| `modemr.jsn`, `modemuw.jsn` | 562, 713 |
| `venus.mbn` | 1159200 |
| `wlanmdsp.mbn` | 3812144 |

DTB sweet mereferensikan `qcom/sm7150/sweet/ipa_fws.mbn`, dan file itu hadir — `TERKONFIRMASI`. Juga ada duplikat `/usr/lib/firmware/qcom/a615_zap.mbn`. Tidak ditemukan firmware `a600` untuk sweet; WLAN sweet memakai `wlanmdsp.mbn` dan firmware `ath10k/WCN3990` — `TERKONFIRMASI` untuk inventory yang dibaca.

### B.3 Modul kernel di rootfs — TERKONFIRMASI

Hanya ada satu direktori modul:

```text
/usr/lib/modules/6.13.4-sm7150+
```

Berisi `modules.dep`, `modules.alias`, `modules.builtin`, `modules.order`, 769 file `.ko`, dan symlink `build`. `/etc/modules-load.d/sm7150.conf` memuat:

```text
aw8695-haptics
snd_soc_sm8250
snd_soc_aw88261
nxp-nci
nxp-nci_i2c
```

File `.ko` dan alias yang sesuai ada — `TERKONFIRMASI`. Namun seluruh modul ini terikat kernel `6.13.4-sm7150+`. Jika kernel yang dipakai `v7.2`, `uname -r` dan ` vermagic` modul tidak cocok, sehingga modul tidak dapat dimuat — `TERKONFIRMASI` untuk ketidakcocokan versi; dampak runtime perangkat masih `BELUM DIKETAHUI`.

### B.4 Komponen Android-specific di rootfs — TERKONFIRMASI

Rootfs Ubuntu UT memang mengandung:

- `/usr/lib/aarch64-linux-gnu/android/`: `libcutils`, `liblog`, `libbase`, `libcrypto`, `libssl`, `libziparchive`;
- `libandroid-properties.so.1`;
- `libgbinder.so.1.1.52` dan `/etc/gbinder.conf`;
- `libhybris*` plus `/usr/lib/aarch64-linux-gnu/libhybris/{linker,eglplatform_*,vulkanplatform_*}`;
- `/usr/share/glvnd/egl_vendor.d/10_libhybris.json`;
- `adb` dan stack Waydroid;
- target bind-mount kosong `/etc/deviceinfo/devices/halium.yaml` dan `/etc/ubuntu-touch-session.d/android.conf`.

Tidak ada direktori `/vendor`, `/system`, atau `/android` di image — `TERKONFIRMASI`.

Implikasi: initramfs tidak membutuhkan komponen Android, tetapi userspace UT memiliki stack hybris/gbinder yang bergantung pada dukungan binder kernel. Config UT `6.13.4` memiliki `CONFIG_ANDROID_BINDER_IPC=y` dengan `binder,hwbinder,vndbinder`, tanpa `CONFIG_ASHMEM` — `TERKONFIRMASI`. Status final binder/ashmem v7.2 tetap `BELUM DIKETAHUI`.

### B.5 Kesimpulan rootfs — TERKONFIRMASI

Rootfs dapat dipakai sebagai payload Ubuntu karena sistem file, label, init, dan firmware sweet ada. Namun ia **tidak sepenuhnya versi-agnostik**: modul kernel hanya untuk `6.13.4-sm7150+`. Untuk v7.2, rootfs perlu modul yang sesuai atau driver yang dipakai harus tersedia built-in di kernel.

---

## C. Kernel Linux v7.2

Base URL source:

`https://github.com/sm7150-mainline/linux/blob/fd78d17954a86ea6ceb0c535e618ea129e09f8dd/`

### C.1 Lapisan bukti konfigurasi

| Lapisan | Penjelasan | Status untuk v7.2 |
|---|---|---|
| (a) Sumber | `defconfig`, `sm7150.config`, `efi.config`, Kconfig | `TERKONFIRMASI` |
| (b) Hasil Kconfig/default/select | Nilai yang dihasilkan aturan Kconfig | `TERKONFIRMASI` untuk aturan; `INDIKASI` untuk hasil akhir |
| (c) `.config` final hasil build | File konfigurasi artefak final | `BELUM DIKETAHUI` |

Clone lokal `/data/data/com.termux/files/usr/tmp/opencode/linux-mainline-audit` adalah `v6.13.4`, bukan source `v7.2`, sehingga tidak dipakai sebagai bukti final v7.2.

### C.2 Matriks opsi yang diminta

| Opsi | Bukti source v7.2 | Status source | Status final |
|---|---|---|---|
| `CONFIG_EFI` | `arch/arm64/Kconfig#L2469-L2481`: `default y`, `select EFI_STUB`, `select EFI_GENERIC_STUB` | `TERKONFIRMASI` (b) | `BELUM DIKETAHUI` |
| `CONFIG_EFI_STUB` | `arch/arm64/Kconfig#L2466-L2467`, `#L2478`; symbol masih ada dan dipilih `EFI` | `TERKONFIRMASI` (a/b) | `BELUM DIKETAHUI` |
| `CONFIG_EFI_GENERIC_STUB` | `arch/arm64/configs/efi.config#L2`; `drivers/firmware/efi/Kconfig#L72-L73` | `TERKONFIRMASI` (a) | `BELUM DIKETAHUI` |
| `CONFIG_EFI_ZBOOT` | `arch/arm64/configs/efi.config#L3`; `drivers/firmware/efi/Kconfig#L75-L86`; menghasilkan `vmlinuz.efi` | `TERKONFIRMASI` (a/b) | `BELUM DIKETAHUI` |
| `CONFIG_EFI_ARMSTUB_DTB_LOADER` | `drivers/firmware/efi/Kconfig#L88-L101`, `default y`, bergantung `EFI_GENERIC_STUB` | `TERKONFIRMASI` (a/b) | `BELUM DIKETAHUI` |
| `CONFIG_EXFAT_FS` | `arch/arm64/configs/sm7150.config#L223`: `=m`; tristate di `fs/exfat/Kconfig#L3-L4` | `TERKONFIRMASI` (a) | `BELUM DIKETAHUI` |
| `CONFIG_MMC` | `arch/arm64/configs/defconfig#L1268`: `=y` | `TERKONFIRMASI` (a) | `BELUM DIKETAHUI` |
| `CONFIG_MMC_SDHCI` | `arch/arm64/configs/defconfig#L1271`: `=y` | `TERKONFIRMASI` (a) | `BELUM DIKETAHUI` |
| `CONFIG_MMC_SDHCI_MSM` | `arch/arm64/configs/defconfig#L1284`: `=y` | `TERKONFIRMASI` (a) | `BELUM DIKETAHUI` |
| `CONFIG_BLK_DEV_LOOP` | `arch/arm64/configs/defconfig#L306`: `=y` | `TERKONFIRMASI` (a) | `BELUM DIKETAHUI` |
| `CONFIG_EXT4_FS` | `arch/arm64/configs/defconfig#L1899`: `=y` | `TERKONFIRMASI` (a) | `BELUM DIKETAHUI` |
| `CONFIG_DEVTMPFS` | `arch/arm64/configs/defconfig#L257`: `=y` | `TERKONFIRMASI` (a) | `BELUM DIKETAHUI` |
| `CONFIG_DEVTMPFS_MOUNT` | `arch/arm64/configs/defconfig#L258`: `=y` | `TERKONFIRMASI` (a) | `BELUM DIKETAHUI` |
| `CONFIG_BLK_DEV_INITRD` | `arch/arm64/configs/defconfig#L30`; syarat initramfs | `TERKONFIRMASI` (a) | `BELUM DIKETAHUI` |
| `CONFIG_EFI_LOAD_FILE2_INITRD` | Ini opsi **U-Boot**, bukan kernel; dibahas di bagian D | `TERKONFIRMASI` (U-Boot) | `BELUM DIKETAHUI` |

Catatan tambahan:

- `EFI_STUB` tidak dihapus di v7.2. Yang berubah adalah generic stub dibangun lewat `EFI_GENERIC_STUB`; `EFI_STUB` tetap dipilih oleh `EFI`.
- `sm7150.config#L1247-L1256` menonaktifkan host MMC lain seperti Arasan/Cadence/DW/MTK, tetapi tidak mematikan `MMC`, `MMC_SDHCI`, atau `MMC_SDHCI_MSM`.
- Ada konflik fragment untuk `CONFIG_EFIVAR_FS`: `defconfig#L1915` `=y`, `sm7150.config#L232` `=m`; hasil final bergantung urutan fragment dan `.config` — `INDIKASI`, final `BELUM DIKETAHUI`.
- Untuk perbandingan, config UT `6.13.4` lokal meng-set `CONFIG_EXFAT_FS=y` lewat `configs/kernel/sm7150-ut.fragment#L11`, mengganti nilai base `=m` di `sm7150-pmos-6.13.4.config#L7617`. Inilah alasan initramfs tanpa modul dapat bekerja pada kernel UT sekarang.

### C.3 Penerimaan initrd oleh kernel EFI v7.2 — TERKONFIRMASI

Alur source:

1. Stub membaca command line UEFI melalui `LOADED_IMAGE_PROTOCOL` — `drivers/firmware/efi/libstub/efi-stub.c#L120-L133`.
2. Stub memanggil `efi_load_initrd()` — `efi-stub.c#L172-L173`.
3. `efi_load_initrd()` mencoba LoadFile2 pada device path ber-GUID `LINUX_EFI_INITRD_MEDIA_GUID` — `efi-stub-helper.c#L516-L536`, `#L551-L586`.
4. Bila LoadFile2 tidak ada, fallback ke opsi cmdline `initrd=` — `efi-stub-helper.c#L590-L600`, `#L624-L635`; tetap bersyarat `CONFIG_BLK_DEV_INITRD`.
5. Stub memasang UEFI configuration table initrd — `efi-stub-helper.c#L617`, `#L644-L650`.
6. Kernel membaca tabel itu menjadi `phys_initrd_start` / `phys_initrd_size` — `drivers/firmware/efi/efi.c#L632`, `#L819-L828`.
7. Isi tabel adalah `struct linux_efi_initrd { unsigned long base; unsigned long size; }` — `include/linux/efi.h#L1313-L1316`.

Jadi kernel EFI v7.2 tidak menerima initrd dari kolom `ramdisk_addr` Android boot header. Ia menerima initrd lewat LoadFile2 atau fallback cmdline `initrd=`.

### C.4 Penerimaan DTB oleh kernel EFI v7.2 — TERKONFIRMASI

- `dtb=` diproses hanya bila `CONFIG_EFI_ARMSTUB_DTB_LOADER=y` dan Secure Boot disabled — `drivers/firmware/efi/libstub/fdt.c#L244-L260`.
- Tanpa `dtb=`, stub mencari UEFI configuration table `DEVICE_TREE_GUID` — `fdt.c#L265-L268`.
- Bila tidak ada DTB sama sekali, stub membuat empty DTB — `fdt.c#L271-L272`.
- Kernel dimasuki dengan FDT final — `fdt.c#L350-L360`.

Ini selaras dengan laporan pendahulu: DTB harus sampai melalui UEFI configuration table, `fdtfile`/distro DTB, atau `dtb=`; bukan lewat `dtb_addr` header Android.

---

## D. U-Boot LoadFile2 initrd

Base URL source:

`https://github.com/sm7150-mainline/u-boot/blob/f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd/`

### D.1 Implementasi `efi_load_initrd.c` — TERKONFIRMASI

| Pertanyaan | Temuan | Status |
|---|---|---|
| Nama fungsi | Tidak ada fungsi bernama `efi_load_initrd`; yang ada `static efi_load_file2_initrd()`, API publik `efi_initrd_register()` / `efi_initrd_deregister()` | `TERKONFIRMASI` |
| GUID | `EFI_INITRD_MEDIA_GUID = 5568e427-68fc-4f3d-ac74-ca555231cc68` di `include/efi_load_initrd.h#L16-L19`; nama symbol U-Boot berbeda dari `LINUX_EFI_INITRD_MEDIA_GUID` di kernel, tetapi nilainya yang dipakai antarmuka | `TERKONFIRMASI` |
| Sumber path | `get_initrd_fp()` → `efi_get_dp_from_boot(&efi_lf2_initrd_guid)` dari load option `BootCurrent` — `efi_load_initrd.c#L54-L74` | `TERKONFIRMASI` |
| Bentuk path | Node `VenMedia` ber-GUID initrd di `FilePathList[]`, lalu device path file setelah node itu — `efi_helper.c#L110-L134`, `#L149-L175`, `efi_device_path.c#L1164-L1205` | `TERKONFIRMASI` |
| Tanpa node initrd | `EFI_INVALID_PARAMETER`; `efi_initrd_register()` tetap sukses tetapi protokol tidak dipasang, sehingga boot lanjut tanpa initrd | `TERKONFIRMASI` |
| File tidak ditemukan | `EFI_NOT_FOUND`; bootmgr gagal atau mencoba entri berikutnya | `TERKONFIRMASI` |
| Pembacaan file | two-call `GetFileSize`/`Read`, validasi `boot_policy == false` dan node END — `efi_load_initrd.c#L135-L189` | `TERKONFIRMASI` |
| Boleh di ESP? | Ya. `efi_file_from_path()` memakai `EFI_SIMPLE_FILE_SYSTEM_PROTOCOL` dan `open_volume()`; tidak ada pembatasan khusus ESP, hanya volume FAT yang resolvable dari device path — `efi_file.c#L1164-L1225` | `TERKONFIRMASI` source; isi ESP nyata `BELUM DIKETAHUI` |
| Alternatif memori | Bila initrd didaftarkan dengan memory device path dari argumen `bootefi`, `efi_initrd_from_mem()` memakai `end_address - start_address` — `efi_load_initrd.c#L87-L109`, `#L157-L158` | `TERKONFIRMASI` |

### D.2 Kconfig dan pendaftaran otomatis — TERKONFIRMASI / INDIKASI

| Item | Temuan | Status |
|---|---|---|
| Kconfig | `CONFIG_EFI_LOAD_FILE2_INITRD` adalah `bool`, `default y`, berada di dalam blok `if EFI_LOADER` — `lib/efi_loader/Kconfig#L461-L469`, `#L40`, `#L599` | `TERKONFIRMASI` |
| Prasyarat tidak langsung | `EFI_LOADER` default `y` untuk AArch64 (`SYS_CPU = armv8`) dan `imply FAT`/`FAT_WRITE` — `lib/efi_loader/Kconfig#L3-L33`, `arch/arm/Kconfig#L382-L392` | `TERKONFIRMASI` |
| Objek build | `obj-$(CONFIG_EFI_LOAD_FILE2_INITRD) += efi_load_initrd.o` dan `apps-$(...) += initrddump` — `lib/efi_loader/Makefile#L19`, `#L71` | `TERKONFIRMASI` |
| Fragment target | `qcom_defconfig`, `board/qualcomm/qcom-phone.config`, `configs/tauchgang.config` tidak menulis symbol ini secara eksplisit | `TERKONFIRMASI` |
| Expected final | Karena default `y` di AArch64, symbol ini **expected aktif**, tetapi `.config` final biner U-Boot tidak dibaca | `INDIKASI` / final `BELUM DIKETAHUI` |
| Pendaftaran oleh bootmgr | `efi_bootmgr_load()` menulis `BootCurrent`, lalu `IS_ENABLED(CONFIG_EFI_LOAD_FILE2_INITRD)` → `efi_initrd_register(NULL)` — `efi_bootmgr.c#L709-L721` | `TERKONFIRMASI` |
| Pelepasan | Event `RETURN_TO_EFIBOOTMGR` memicu `efi_initrd_deregister()` — `efi_load_initrd.c#L234-L270`, `efi_helper.c#L705-L714` | `TERKONFIRMASI` |

Jadi jawaban untuk “apakah `bootefi bootmgr` otomatis mendaftarkan LoadFile2?” adalah **ya, bersyarat `CONFIG_EFI_LOAD_FILE2_INITRD`**. Yang belum terbukti adalah apakah biner final memilikinya aktif.

### D.3 Format device path dan contoh source — TERKONFIRMASI

`Boot####` yang benar bukan sekadar nama file initrd. Formatnya:

```text
FilePathList[] =
  <device path kernel/PE EFI>
  VenMedia(EFI_INITRD_MEDIA_GUID) + END
  <device path file initrd>
  [opsional VenMedia(EFI_FDT_GUID) + END + <device path DTB>]
```

Struktur `struct efi_lo_dp_prefix` ada di `include/efi_load_initrd.h#L22-L34`; prefix dibuat di `cmd/efidebug.c#L725-L739` dan digabung via `efi_load_option_dp_join()` di `efi_helper.c#L186-L215`.

Contoh uji nyata di source:

```sh
efidebug boot add -b 0001 Ubuntu host 0:1 vmlinuz.efi \
  -i host 0:1 initramfs.cpio.gz \
  -s 'console=tty0 ... utroot=LABEL=UTROOT:/ubuntu.img'
bootefi bootmgr
```

Bentuk ini bersifat ilustratif; perangkat, partisi, dan nama file aslinya belum diverifikasi.

### D.4 Batas ukuran / alokasi — TERKONFIRMASI

- Tidak ada konstanta hard-limit initrd di `efi_load_initrd.c`; ukuran berasal dari `efi_file_size()` dan buffer two-call — `#L135-L183`.
- `SIZE_MAX` hanya dipakai sebagai clamp di `efi_file_read_int()` — `efi_file.c#L579-L600`, bukan batas 2 MB.
- `efi_allocate_pages()` hanya menolak overflow dan kegagalan LMB/overlap — `efi_memory.c#L453-L519`.
- `CONFIG_EFI_VAR_BUF_SIZE` default 131072 adalah buffer variabel EFI, bukan initrd — `lib/efi_loader/Kconfig#L220-L223`.

Initramfs UT berukuran `2018681` byte; tidak ada hard-limit source yang melarang ukuran ini — `TERKONFIRMASI`. Ketersediaan memori saat runtime tetap `BELUM DIKETAHUI`.

### D.5 Alternatif tanpa Boot Manager — TERKONFIRMASI

| Jalur | Bukti | Catatan | Status |
|---|---|---|---|
| `bootefi <kernel>[:<size>] <initrd addr>:<size> [<fdt addr>]` | `cmd/bootefi.c#L139-L161`, `#L235`, `#L243-L245`; `efi_bootbin.c#L218-L242`; `efi_helper.c#L636-L652` | Tidak butuh `BootOrder`/`Boot####`; butuh `CONFIG_CMD_BOOTEFI_BINARY` | `TERKONFIRMASI` source; final config `BELUM DIKETAHUI` |
| `bootefi bootmgr` + `efidebug boot add ... -i ... -s ...` | `cmd/efidebug.c#L846-L848`, `#L934-L953`, `#L989-L997` | Cara source-supported menyimpan initrd di `Boot####` | `TERKONFIRMASI` source; isi ESP `BELUM DIKETAHUI` |
| `booti [addr [initrd[:size]] [fdt]]` | `cmd/booti.c#L112-L173` | Menerima argumen initrd lewat `bootm`, bukan LoadFile2; ditujukan untuk `Image` AArch64 datar. Tidak ada bukti untuk `vmlinuz.efi`/PE | `TERKONFIRMASI` untuk raw Image; `BELUM DIKETAHUI` untuk PE |
| `bootm` | `cmd/Kconfig#L284-L289` | Tidak dibuktikan memakai LoadFile2 | `INDIKASI` |
| `bootefi selftest` | `cmd/bootefi.c#L183-L198` | Diagnostik, bukan jalur produksi initrd | `TERKONFIRMASI` |

### D.6 Struktur ESP konseptual — KONSEPTUAL, bukan fakta perangkat

Struktur di bawah **hanya rancangan**. Nama file tidak dianggap benar sebelum diverifikasi dari source/ESP aktual:

```text
EFI/
  BOOT/
    BOOTAA64.EFI              # fallback AArch64 yang dikenal U-Boot
Linux/
  vmlinuz.efi                # nama hasil build bila EFI_ZBOOT=y; path bisa berbeda
  initramfs.cpio.gz          # nama lokal UT; harus masuk Boot#### FilePathList
dtb/
  qcom/sm7150-xiaomi-sweet.dtb  # nama konseptual; fdtfile/distro menentukan path nyata
ubootefi.var                  # hanya bila CONFIG_EFI_VARIABLE_FILE_STORE aktif
```

Yang dibuktikan source: `BOOTAA64.EFI`, `ubootefi.var`, mekanisme `VenMedia` initrd, dan `vmlinuz.efi` bila `EFI_ZBOOT=y`. Yang **tidak** dibuktikan: partisi ESP nyata, format FAT aktual, `BootOrder`, `Boot####`, `fdtfile`, dan path DTB/initrd di perangkat — `BELUM DIKETAHUI`.

---

## E. Rancangan integrasi Ubuntu paling sederhana

Jalur yang paling sederhana dan didukung source:

```text
U-Boot
  └─ bootefi bootmgr
       ├─ Boot#### → vmlinuz.efi + FilePathList(initrd)
       ├─ UEFI configuration table → DTB sweet
       └─ cmdline → utroot=... + fallback
            └─ kernel v7.2 → /init → microSD KUNKUN → losetup /ubuntu.img → /newroot → /sbin/init
```

### E.1 File di ESP versus microSD

| File | Lokasi | Alasan | Status |
|---|---|---|---|
| EFI kernel (`vmlinuz.efi` atau equivalen) | ESP | `bootefi`/bootmgr memuat PE EFI dari volume FAT | `TERKONFIRMASI` mekanisme; nama final `BELUM DIKETAHUI` |
| `initramfs.cpio.gz` | ESP atau volume lain yang resolvable | Harus masuk `Boot####` FilePathList dengan `VenMedia` initrd; boleh di ESP menurut source | `TERKONFIRMASI` mekanisme; path nyata `BELUM DIKETAHUI` |
| DTB sweet | ESP/distro path atau configuration table | Bootloader yang memasang configuration table lebih sederhana daripada `dtb=` | `TERKONFIRMASI` source; path nyata `BELUM DIKETAHUI` |
| `ubootefi.var` | ESP root | Penyimpanan variabel EFI bila file-store aktif | `TERKONFIRMASI` source; keberadaan `BELUM DIKETAHUI` |
| `ubuntu.img` | microSD `KUNKUN` | Initramfs mencari `/ubuntu.img` pada carrier dan memasangnya via loop | `TERKONFIRMASI` dari `/init`; partisi nyata `BELUM DIKETAHUI` |
| Modul kernel `.ko` | rootfs `ubuntu.img` | Saat ini hanya untuk `6.13.4-sm7150+` | `TERKONFIRMASI` |

### E.2 Bagaimana kernel menerima initrd dan DTB

- **Initrd**: lewat LoadFile2 yang didaftarkan U-Boot dari `Boot####` `FilePathList[]`, atau lewat argumen eksplisit `bootefi <kernel> <initrd addr>:<size> [<fdt addr>]`. Android `ramdisk_addr` tidak dipakai.
- **DTB**: lewat UEFI configuration table yang dipasang U-Boot (`EFI_FDT_USE_INTERNAL`, distro FDT, atau load-option FDT). `dtb=` hanya fallback bila `EFI_ARMSTUB_DTB_LOADER=y` dan Secure Boot disabled.
- **Cmdline**: harus memuat `utroot=<dev>:<path>`; `utroot_fallback`, `utroot_fstype`, dan `utroot_opts` opsional tetapi dipakai script.

### E.3 Bagaimana initramfs menunggu microSD

Script sudah melakukan retry 20 × 1 detik dan mencoba fallback `/dev/mmcblk0p1`, `/dev/mmcblk1p1`, `/dev/sda1`, `/dev/block/mmcblk0p1`. Namun:

- tidak ada string `KUNKUN`;
- label `UTROOT` di cmdline tidak cocok dengan label di dalam `ubuntu.img` karena `blkid` dipanggil sebelum loop device dibuat;
- `utroot_fstype=auto` akan berhasil hanya bila kernel memiliki driver carrier (exFAT) tersedia.

Dengan demikian, penantian microSD secara umum sudah ada, tetapi **identifikasi carrier berlabel `KUNKUN` belum ada**.

### E.4 Bagaimana rootfs ditemukan dan di-mount

1. Carrier di-mount ke `/run/utroot`.
2. `/ubuntu.img` dibuka sebagai loop device.
3. Loop device di-mount ke `/newroot` tanpa `-t`; kernel mendeteksi ext4.
4. `switch_root /newroot /sbin/init` memulai systemd.

Label `UTROOT` pada `ubuntu.img` sendiri tidak dipakai oleh `/init` untuk memilih rootfs; yang dipakai adalah path `/ubuntu.img` dari cmdline.

### E.5 Apakah initramfs lama bisa dipakai langsung?

**Tidak langsung untuk target v7.2.** Yang perlu diadaptasi:

1. **exFAT carrier**: v7.2 `sm7150.config` men-set `CONFIG_EXFAT_FS=m`, sedangkan initramfs tidak membawa modul. Perlu `CONFIG_EXFAT_FS=y` pada konfigurasi final v7.2, atau tambahkan modul exFAT ke initramfs, atau ganti carrier ke FAT32/VFAT yang `=y`.
2. **Identitas carrier**: jika microSD memang berlabel `KUNKUN`, cmdline/initramfs harus memakai label itu secara eksplisit atau mengandalkan fallback device yang sudah ada.
3. **Modul rootfs**: `/usr/lib/modules/6.13.4-sm7150+` tidak cocok untuk v7.2. Perlu modul v7.2 atau driver built-in yang memadai.
4. **UEFI initrd packaging**: initramfs harus didaftarkan ke LoadFile2/Boot#### atau diberikan lewat argumen `bootefi`; ramdisk di `boot.img` tidak otomatis dipakai.
5. **Final config verifikasi**: `.config` v7.2 dan `.config` U-Boot belum tersedia; semua klaim “final aktif” masih `BELUM DIKETAHUI`.

Tidak ada perubahan artefak yang dilakukan dalam audit ini; ini hanya rancangan.

---

## F. Matriks kompatibilitas

| Komponen | Artefak UT sekarang | Kebutuhan EFI | Cocok/tidak | Bukti | Tindakan | Status |
|---|---|---|---|---|---|---|
| Arsitektur kernel | Kernel AArch64 `Image.gz` → PE/COFF ARM64 | PE EFI AArch64 untuk `bootefi` | Cocok secara format | `MZ`, `PE\0\0`, machine `0xaa64` pada payload hasil dekompresi | Verifikasi file kernel EFI final di ESP | `TERKONFIRMASI` |
| Header boot | Android header v2, `page_size=4096`, `dtb_size=90088`, `dtb_addr=0x01f00000` | Tidak dipakai oleh UEFI bootmgr | Tidak dipakai, bukan blocker | Parsing header langsung | Jangan mengandalkan `ramdisk_addr`/`dtb_addr` untuk EFI | `TERKONFIRMASI` |
| Cmdline | `utroot=LABEL=UTROOT:/ubuntu.img` + fallback | Harus masuk UEFI load options/cmdline | Cocok bila dipindahkan utuh | Header cmdline dan `/init` parsing | Pastikan cmdline kernel EFI memuat token `utroot*` | `TERKONFIRMASI` |
| Ramdisk initramfs | `initramfs.cpio.gz`, 2018681 byte, tanpa modul | Harus lewat LoadFile2/Boot#### atau argumen `bootefi` | Perlu adaptasi packaging | `efi_bootmgr.c#L716-L721`; `efi_load_initrd.c#L54-L74` | Daftarkan initrd di `Boot####` / `bootefi <kernel> <initrd>:<size>` | `TERKONFIRMASI` mekanisme; ESP `BELUM DIKETAHUI` |
| `/init` | Hanya baca `/proc/cmdline`, `switch_root /sbin/init` | Tidak butuh Android header | Cocok | `/init` baris 103-150 | Tidak perlu ubah logika init hanya karena EFI | `TERKONFIRMASI` |
| Modul initramfs | Tidak ada `.ko`, `modprobe`, `modules.dep` | exFAT/MMC/ext4/loop harus tersedia sebelum rootfs | Tidak cocok untuk v7.2 bila `EXFAT_FS=m` | `sm7150.config#L223`; inventaris initramfs | Set `CONFIG_EXFAT_FS=y` atau tambahkan modul/initramfs; alternatif VFAT | `TERKONFIRMASI` untuk ketidaksesuaian; final `BELUM DIKETAHUI` |
| Label `KUNKUN` | Tidak ada string `KUNKUN` di initramfs | Label carrier harus dikenal | Tidak terbukti | `grep` pada initramfs; `/init` fallback list | Tambahkan label `KUNKUN` ke cmdline/script atau pakai fallback device | `TERKONFIRMASI` untuk ketiadaan; label partisi `BELUM DIKETAHUI` |
| Label `UTROOT` | Ada di `ubuntu.img`; dipakai sebagai token cmdline | Carrier vs image harus dibedakan | Berisiko | `blkid` dipanggil sebelum loop | Pastikan carrier berlabel `UTROOT` atau pakai `KUNKUN`/fallback eksplisit | `TERKONFIRMASI` untuk logika; partisi `BELUM DIKETAHUI` |
| DTB | DTB sweet di header v2, hash cocok | Harus jadi UEFI configuration table / distro DTB / `dtb=` | Perlu adaptasi jalur | `fdt.c#L244-L272`; `efi_helper.c#L529-L617` | Pastikan U-Boot memasang DTB sweet ke configuration table | `TERKONFIRMASI` source; runtime `BELUM DIKETAHUI` |
| U-Boot LoadFile2 | Source mendukung `CONFIG_EFI_LOAD_FILE2_INITRD` default `y` | Aktif di biner final | Expected cocok | `lib/efi_loader/Kconfig#L461-L469`; `efi_bootmgr.c#L716-L721` | Verifikasi `.config`/dump U-Boot | `INDIKASI`; final `BELUM DIKETAHUI` |
| ESP | Belum dibaca | FAT/ESP dengan BootOrder, Boot####, BOOTAA64.EFI, ubootefi.var | Belum diverifikasi | Source U-Boot; tidak ada dump ESP | Audit ESP sebelum boot | `BELUM DIKETAHUI` |
| ext4 rootfs | `UTROOT`, UUID `178b...`, clean | ext4 + loop di kernel | Cocok | `dumpe2fs`; `defconfig#L1899`, `#L306` | Tidak ada perubahan rootfs untuk mount dasar | `TERKONFIRMASI` source; final config `BELUM DIKETAHUI` |
| Firmware sweet | `qcom/sm7150/sweet/*` lengkap | Firmware tersedia di rootfs | Cocok | `debugfs ls` | Tidak ada tindakan untuk firmware dasar | `TERKONFIRMASI` |
| Modul rootfs | Hanya `6.13.4-sm7150+` | Modul sesuai `uname -r` v7.2 | Tidak cocok | `debugfs ls /usr/lib/modules` | Sediakan modul v7.2 atau pastikan driver built-in | `TERKONFIRMASI` |
| Android userspace | libhybris/gbinder/Waydroid ada | Binder kernel yang kompatibel | Belum terverifikasi untuk v7.2 | Rootfs inventory; config v6.13.4 binder=y | Verifikasi binder/ashmem final v7.2 | `INDIKASI` / `BELUM DIKETAHUI` |
| Boot perangkat | Tidak ada log runtime | Harus diuji | Belum dibuktikan | Tidak ada boot di audit ini | Jangan klaim boot sukses | `BELUM DIKETAHUI` |

---

## G. Keputusan akhir

# **INITRAMFS NEEDS ADAPTATION**

Alasan:

1. **Initramfs secara struktural tidak terikat Android boot header.** `/init` hanya memakai `/proc/cmdline`, devtmpfs, mount, losetup, dan switch_root. Ini `TERKONFIRMASI`.
2. **Rootfs Ubuntu UT layak sebagai payload dasar.** ext4 `UTROOT`, systemd `/sbin/init`, firmware sweet, dan struktur modul ada — `TERKONFIRMASI`.
3. **Target v7.2 memperkenalkan ketidaksesuaian nyata.** `CONFIG_EXFAT_FS=m` pada fragment v7.2 sementara initramfs tidak membawa modul; configurasi UT 6.13.4 mengatasi ini dengan `=y`, tetapi v7.2 belum — `TERKONFIRMASI` untuk source, `BELUM DIKETAHUI` untuk `.config` final.
4. **Modul rootfs terikat 6.13.4.** `/usr/lib/modules/6.13.4-sm7150+` tidak dapat melayani kernel v7.2 — `TERKONFIRMASI`.
5. **Initrd harus dikirim lewat jalur UEFI.** U-Boot source mendukung LoadFile2 dan bootmgr mendaftarkannya secara otomatis bila `CONFIG_EFI_LOAD_FILE2_INITRD` aktif, tetapi ramdisk Android boot image tidak otomatis dipakai — `TERKONFIRMASI` source; konfigurasi final dan ESP `BELUM DIKETAHUI`.

Keputusan ini **bukan** `BLOCKED BY MISSING UEFI INITRD SUPPORT`, karena dukungan LoadFile2 ada di source U-Boot. Keputusan ini juga **bukan** klaim `INITRAMFS COMPATIBLE`, karena ada adapted work yang dibuktikan oleh artefak dan fragment v7.2. `NEEDS MORE EVIDENCE` tetap berlaku secara parsial untuk `.config` final, isi ESP, dan runtime, tetapi tidak mengubah kesimpulan bahwa initramfs/rootfs perlu adaptasi sebelum dipakai pada jalur v7.2.

Gate sebelum perangkat:

1. Verifikasi `.config` final kernel v7.2, terutama `EXFAT_FS`, `BLK_DEV_INITRD`, `DEVTMPFS[_MOUNT]`, `BLK_DEV_LOOP`, `EXT4_FS`, `MMC*`.
2. Verifikasi `.config`/dump U-Boot untuk `EFI_LOADER`, `CMD_BOOTEFI`, `CMD_BOOTEFI_BOOTMGR`, `EFI_LOAD_FILE2_INITRD`, `EFI_VARIABLE_FILE_STORE`, FAT, dan console record.
3. Verifikasi ESP: `BootOrder`, `Boot####`, file path kernel/initrd/DTB, `BOOTAA64.EFI`, dan `ubootefi.var`.
4. Pastikan cmdline UEFI memuat `utroot*` UT dan label carrier yang benar (`KUNKUN` atau fallback eksplisit).
5. Sediakan modul rootfs untuk v7.2 atau pastikan driver yang diperlukan built-in.
6. Baru setelah itu lakukan validasi runtime dengan diagnostik yang tersedia; jangan asumsikan `KUNKUN` alias `0xa88000` atau menyimpulkan root cause layar hitam dari gejala.

---

## Referensi

- Laporan pendahulu: [`docs/audits/UBOOT_EFI_UBUNTU_COMPATIBILITY.md`](UBOOT_EFI_UBUNTU_COMPATIBILITY.md)
- Baseline migrasi pmOS: [`docs/audits/PMOS_SWEET_BASELINE_MIGRATION.md`](PMOS_SWEET_BASELINE_MIGRATION.md)
- Audit bootchain U-Boot: [`docs/audits/PMOS_UBOOT_BOOTCHAIN_AUDIT.md`](PMOS_UBOOT_BOOTCHAIN_AUDIT.md)
- Kernel v7.2: `https://github.com/sm7150-mainline/linux/tree/fd78d17954a86ea6ceb0c535e618ea129e09f8dd`
- U-Boot tauchgang: `https://github.com/sm7150-mainline/u-boot/tree/f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd`
- Artefak UT: `/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-rebuild-220d33785f4c33a95974a83f804c92214bd5b051`
