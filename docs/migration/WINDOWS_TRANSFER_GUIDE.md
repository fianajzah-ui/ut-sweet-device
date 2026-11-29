# Panduan Transfer UT Sweet ke Windows 8 64-bit

Tanggal: 2026-11-29  
Status: **panduan saja**. Tidak ada transfer file aktual, tidak ada fastboot, tidak ada reboot, tidak ada flash. File sumber tetap di perangkat.

 Target: PC Windows 8 64-bit, Intel Atom, RAM 2 GB.

---

## 1. Prinsip

- Metode paling sederhana: **USB MTP (Media Transfer Protocol)** lewat Windows Explorer.
- Tidak perlu ADB, tidak perlu root, tidak perlu Fastboot untuk memindahkan file.
- Fastboot hanya disebut sebagai software yang harus tersedia **kelak**, bukan untuk dijalankan sekarang.
- Jangan sertakan:
  - `ubuntu.img` (rootfs ~6 GiB),
  - source kernel,
  - toolchain,
  - partisi atau dump partisi lain.

---

## 2. Struktur folder tujuan

Struktur sudah disiapkan di penyimpanan bersama perangkat:

```text
/storage/emulated/0/Download/UT-SWEET-WINDOWS/
├── images/          <- boot.img UT
├── backup/          <- boot_sweet.img MIUI
├── documentation/   <- 8 file audit/arsitektur
└── checksums/
    └── SHA256SUMS.txt
```

Di Windows, salin seluruh folder `UT-SWEET-WINDOWS` ke lokasi yang diinginkan, misalnya `Documents\UT-SWEET-WINDOWS`.

---

## 3. Masalah penting: sumber ada di storage privat Termux

`boot.img` UT berada di:

```text
/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-rebuild-220d33785f4c33a95974a83f804c92214bd5b051/boot.img
```

Path `/data/data/com.termux/...` **tidak terlihat lewat MTP** dari Windows. Dokumentasi berada di repo Termux dan juga tidak otomatis terlihat lewat MTP.

Karena itu, sebelum transfer MTP, perlu ada **langkah penempatan sementara** (belum dijalankan dalam audit ini dan memerlukan izin terpisah):

- salin (**bukan pindah**, bukan hapus) file terpilih dari sumber ke folder `UT-SWEET-WINDOWS/` di `/storage/emulated/0/Download/`;
- biarkan file sumber tetap utuh;
- setelah itu Windows dapat melihat folder tersebut lewat MTP.

Daftar tujuan relatif ada di `MIGRATION_MANIFEST.md` dan di `checksums/SHA256SUMS.txt`.

---

## 4. Langkah transfer paling sederhana

1. Di perangkat, pastikan folder `UT-SWEET-WINDOWS` berada di `/storage/emulated/0/Download/` dan berisi file sesuai manifest.
2. Hubungkan perangkat ke PC Windows 8 dengan kabel USB.
3. Di perangkat, pilih mode **File Transfer / MTP** saat diminta.
4. Di Windows, buka **File Explorer** → **This PC** → perangkat Android → **Internal shared storage** → `Download` → `UT-SWEET-WINDOWS`.
5. Salin folder tersebut ke Windows. Tidak perlu ADB atau Fastboot.

Jika Windows tidak menampilkan perangkat, itu masalah driver USB, bukan masalah file. Lihat bagian software minimum.

---

## 5. Software minimum di Windows 8 64-bit

| Kebutuhan | Rekomendasi minimum | Catatan |
|---|---|---|
| Transfer file | Windows Explorer bawaan + MTP | Tidak perlu install aplikasi tambahan |
| USB | Driver USB Android/Xiaomi yang kompatibel Windows 8 64-bit | Jangan diasumsikan sudah terpasang. Alternatif umum: driver WinUSB via utility pihak ketiga, tetapi itu bukan bagian dari audit ini |
| Verifikasi hash | `certutil.exe` bawaan Windows 8 | Tidak perlu 7-Zip atau hash tool tambahan |
| Fastboot (kelak) | Android SDK Platform Tools 64-bit | Install hanya saat akan dipakai; **jangan jalankan sekarang** |
| Teks | Notepad bawaan | Cukup untuk membaca manifest |

Tidak ada unduhan yang dilakukan dalam persiapan ini. Jika Platform Tools terbaru menolak Windows 8, pilih rilis Platform Tools lama yang masih mendukung Windows 8 64-bit.

---

## 6. Verifikasi hash di Windows

Dari Command Prompt di folder `UT-SWEET-WINDOWS`:

```cmd
certutil -hashfile images\boot.img SHA256
certutil -hashfile backup\boot_sweet.img SHA256
certutil -hashfile documentation\STANDALONE_LINUX_ARCHITECTURE.md SHA256
```

Bandingkan dengan `checksums\SHA256SUMS.txt` atau `docs/migration/MIGRATION_MANIFEST.md`.

Nilai yang harus cocok:

```text
images\boot.img
a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf

backup\boot_sweet.img
11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5
```

Jika ada yang tidak cocok, **jangan lanjut** dan jangan mencoba flash.

---

## 7. Batasan selama persiapan

Dilarang keras dan tidak dilakukan:

- `fastboot flash`, `fastboot boot`, atau perintah fastboot apa pun;
- reboot perangkat;
- `dd` ke block device;
- menulis `boot`, `vbmeta`, `dtbo`, `super`, `system`, `vendor`, atau partisi lain;
- menghapus atau memindahkan file sumber;
- mengunduh file tambahan;
- mengubah konfigurasi proyek;
- commit atau push Git.

---

## 8. Ringkasan ukuran

| Kategori | Jumlah file | Ukuran |
|---|---:|---:|
| Image UT | 1 | 16.424.960 byte |
| Backup MIUI | 1 | 134.217.728 byte |
| Dokumentasi | 8 | 177.832 byte |
| **Total** | **10** | **150.820.520 byte** |

Rootfs `ubuntu.img` sengaja tidak termasuk, sehingga total transfer jauh lebih kecil.

---

## 9. Status panduan

Panduan ini hanya menyiapkan informasi dan struktur. Tidak ada file yang dipindahkan dalam audit ini. Manifest lengkap ada di `docs/migration/MIGRATION_MANIFEST.md`.

Dokumen ini dibuat tanpa commit atau push.
