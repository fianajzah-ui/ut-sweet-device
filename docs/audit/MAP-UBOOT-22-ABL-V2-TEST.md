# MAP-UBOOT-22 — ABL v2 Acceptance & U-Boot Runtime Test

**Status:** PARTIAL PASS — ABL v2 **PASS**, U-Boot CLI **PASS**, UFS **PASS**, filesystem cache read **PASS**, fastboot gadget **FAIL**, userdata **UNPROVEN**, boot UT **belum diuji**.
**Date:** 2026-12-07
**Device:** Xiaomi Redmi Note 10 Pro (`sweet`, M2101K6G), Qualcomm SM7150, **UBL (bootloader unlocked)**
**Image tested:** `u-boot-sweet-v2.img` (Android boot image **header v2**)
**SHA256 image:** `3852dd362ffbcd45e7e5723d3abcafbae98ffca9dbe4abd383294f688e9af9d0`
**Header info:** v2, `header_size=1660`, `page_size=4096`, `kernel_size=525022`, `ramdisk_size=0`, `dtb_size=93591`, `dtb_addr=0x1f00000`, `os_version=13.0.0`, `os_patch_level=2023-02`, `kernel_addr=0x8000`, `tags_addr=0x100`
**DTB SHA256:** `6f7a67ec7542b04b61663c39f318fe4e2c4990703635d16ffe06eef9e11226cb` (`xiaomi,sweet`, `qcom,sm7150`)

Dokumen ini mencatat hasil uji yang sudah dilakukan di device. **Tidak ada flash/adb/dd yang dijalankan saat pembuatan dokumen ini**; satu-satunya perubahan repo adalah file baru ini.

## 1. Tujuan

Membuktikan apakah ABL sweet menerima U-Boot yang dikemas sebagai Android boot image **header v2** dengan field `dtb` terisi (bukan v0), lalu mencatat kemampuan runtime U-Boot yang dapat diamati: serial gadget, akses UFS, pembacaan filesystem, dan fastboot gadget. Boot Ubuntu Touch **tidak** termasuk dalam uji ini.

## 2. Metode

Uji dilakukan di device sweet (UBL) oleh operator, bukan oleh dokumen ini:

1. Flash image U-Boot v2 ke partisi `boot`.
2. Erase partisi `dtbo`.
3. Reboot.
4. Observasi layar device **dan** serial console USB gadget `/dev/ttyACM0` (115200) dari host Linux.

Tidak ada langkah tulis lain yang dicatat di sini. Semua hasil di bawah adalah observasi, bukan inferensi dari source code.

## 3. Hasil

### 3.1 ABL acceptance — PASS

- ABL menerima `u-boot-sweet-v2.img` (sha256 `3852dd36…`).
- Muncul **logo U-Boot + boot menu** di layar.
- Device **tidak kembali ke fastboot**.
- Detail isi boot menu yang muncul belum tercatat verbatim di laporan ini (belum diambil screenshot/teks serial lengkap).

**Kesimpulan:** ABL sweet menerima boot image **header v2 dengan DTB terpisah**. Ini menjawab keraguan pada MAP-UBOOT-03/MAP-UBOOT-05 bahwa ABL mungkin menolak format v0/DTB-appended.

### 3.2 Serial console gadget USB — PASS

Dari host Linux, USB gadget U-Boot terdeteksi sebagai serial console:

| Properti | Nilai observed |
| --- | --- |
| Device | `/dev/ttyACM0` |
| Manufacturer | `U-Boot` |
| SerialNumber | `50270664` |
| Baud | 115200 |

**Kesimpulan:** konsol serial U-Boot via USB gadget berfungsi; ini jalur observasi utama karena serial USB-TTL fisik belum tersedia.

### 3.3 Storage UFS — PASS

Diperlukan inisialisasi manual sebelum perangkat muncul:

```
ufs init
scsi scan
scsi part 0
```

Hasil yang tercatat:

| Item | Nilai |
| --- | --- |
| Storage | **SKhynix H9HQ15AFAMADAR** |
| Kapasitas | **117.9 GB** |
| Sektor | **30922752 x 4096 B** |
| Partisi (`scsi part 0`) | **34 partisi** |

**Catatan penting:** akses partisi lewat nomor memakai **heksadesimal**. Contoh: partisi nomor 31 desimal diakses sebagai `scsi 0:1f` (0x1f = 31).

**Kesimpulan:** driver UFS/SCSI U-Boot sweet berfungsi dan seluruh tabel partisi terbaca.

### 3.4 Filesystem cache — PASS read-only

| Item | Nilai |
| --- | --- |
| Perintah | `fstype scsi 0:1f` |
| Partisi | nomor 31 desimal (`0x1f`) = **cache** |
| Hasil | **ext4** |
| Isi | `lost+found/`, `recovery/`, `backup_stage/`, `backup/`, `mqsas/`, `qseelog/` |

Isi tersebut bersifat backup/log/recovery, sehingga cache **dinilai aman diformat** jika diperlukan nanti. **Namun belum ada format yang dilakukan**: ini hanya pembacaan read-only.

**Kesimpulan:** interpretasi partisi dan pembacaan ext4 dari U-Boot berfungsi.

### 3.5 userdata — UNPROVEN

| Item | Nilai |
| --- | --- |
| Perintah | `fstype scsi 0:22` |
| Partisi | nomor 34 desimal (`0x22`) = **userdata** |
| Hasil | **tidak mengembalikan output** |

Penyebab belum diketahui (bisa karena filesystem f2fs/terenkripsi, ukuran, atau keterbatasan driver). **userdata belum disentuh** dan **tidak** diklaim terbaca.

### 3.6 fastboot gadget — FAIL

```
=> fastboot usb 0
g_dnl_register: failed!, error: -22
exit not allowed from main input shell
```

`error: -22` adalah `-EINVAL`. Gadget fastboot gagal didaftarkan, sehingga U-Boot tidak bisa melayani `fastboot` dari host. Ini **FAIL**, bukan UNPROVEN: ada pesan error konkret.

## 4. Blocker

1. **fastboot gadget FAIL** (`g_dnl_register: failed!, error: -22`) — jalur fastboot dari U-Boot tidak tersedia.
2. **userdata UNPROVEN** (`fstype scsi 0:22` tanpa output) — belum disentuh, belum dibuktikan bisa dibaca.
3. **fatwrite tidak praktis** untuk menulis isi ESP lewat U-Boot.
4. **Serial USB-TTL belum ada** — observasi hanya lewat USB gadget.

## 5. Kesimpulan

- **ABL v2: PASS** — ABL sweet menerima U-Boot sebagai Android boot image header v2 dengan field DTB.
- **U-Boot CLI: PASS** — konsol serial dan shell U-Boot berfungsi.
- **UFS: PASS** — storage dan seluruh 34 partisi terdeteksi.
- **fastboot gadget: FAIL** — `g_dnl_register` gagal.
- **Boot UT: belum diuji.**

Tidak ada klaim PASS untuk boot Ubuntu Touch, penulisan, atau flashing lebih lanjut.

## 6. Tindakan selanjutnya

1. **Backup data MIUI** (userdata masih berisi data MIUI) sebelum langkah tulis apa pun.
2. **Investigasi fastboot gadget** (`g_dnl_register` `-EINVAL`): cek UDC/controller USB, config gadget, dan urutan `fastboot usb 0`.
3. **Rencana menulis ESP ke cache** melalui Linux (mis. `dd`), bukan lewat U-Boot fatwrite. Rencana ini **belum dieksekusi**.
4. **Siapkan serial USB-TTL** agar konsol tidak bergantung pada gadget USB.

## 7. Referensi

- Image: `u-boot-sweet-v2.img`, sha256 `3852dd362ffbcd45e7e5723d3abcafbae98ffca9dbe4abd383294f688e9af9d0`
- DTB: `sm7150-xiaomi-sweet.dtb`, sha256 `6f7a67ec7542b04b61663c39f318fe4e2c4990703635d16ffe06eef9e11226cb`
- Workflow run: `47718452035` (`repack-uboot-v2`)
- Pull request: #1 (`ci/repack-uboot-v2`)
- Serial console: `/dev/ttyACM0`, 115200, Manufacturer `U-Boot`, SerialNumber `50270664`
- Dokumen terkait: MAP-UBOOT-03, MAP-UBOOT-05, MAP-UBOOT-07, MAP-UBOOT-18
