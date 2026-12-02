# Dukungan `fastboot boot` pada bootloader stok Xiaomi `sweet` (SM7150)

Tanggal audit: 2026-11-29  
Objek: Xiaomi Redmi Note 10 Pro `sweet`, SM7150, bootloader stok Xiaomi/ABL  
Repo aktif: `/data/data/com.termux/files/home/ut-sweet-device-push`  
Pertanyaan audit: apakah ABL/Fastboot stok mendukung `fastboot boot` sementara untuk `boot.img` Android v2 mainline Linux 6.13.4 milik proyek ini?

> Audit ini **READ-ONLY**. Tidak ada perintah Fastboot, reboot, flash, `dd`, penulisan partisi, perubahan `vbmeta`/`dtbo`/`super`/`system`/`vendor`/`/data`, perubahan microSD, commit, atau push yang dijalankan. Satu-satunya tulisan adalah pembuatan laporan ini.

---

## 0. Definisi klasifikasi

Setiap temuan di bawah memakai salah satu klasifikasi ini:

| Klasifikasi | Arti |
|---|---|
| `TERKONFIRMASI` | Didukung langsung oleh nilai getvar pengguna, artefak lokal yang dibaca, atau kutipan eksplisit dari sumber yang berhasil dibaca. |
| `INDIKASI` | Didukung oleh sumber kredibel tetapi bersifat generik, kelas perangkat, payload lain, atau tidak membuktikan perilaku unit/image ini secara langsung. |
| `BELUM DIKETAHUI` | Tidak dapat ditentukan dari bukti read-only yang tersedia. |

Kata “dukung” dalam laporan ini berarti **dukungan protokol/implementasi**, bukan jamin bahwa kernel UT akan boot sampai userspace.

---

## 1. Ringkasan eksekutif

| # | Temuan | Klasifikasi |
|---:|---|---|
| 1 | Fastboot yang aktif adalah Fastboot bootloader, bukan `fastbootd` userspace (`is-userspace=no`). | `TERKONFIRMASI` |
| 2 | Protokol Fastboot AOSP mendefinisikan `boot` sebagai boot sementara dari data yang sebelumnya di-`download`, bukan flash ke partisi. | `TERKONFIRMASI` |
| 3 | Referensi EDK2/TianoCore mengimplementasikan `boot` dengan memanggil `BootAndroidBootImg()` terhadap buffer yang sudah diunduh. | `TERKONFIRMASI` |
| 4 | Analisis ABL CAF menunjukkan perintah `boot` memang ada, tetapi di balik `#ifdef ENABLE_BOOT_CMD`. | `TERKONFIRMASI` |
| 5 | Apakah build ABL Xiaomi `sweet` mengompilasi `ENABLE_BOOT_CMD` dan menerima perintah `boot`: tidak ada sumber/binary/getvar command-list yang membuktikannya. | `BELUM DIKETAHUI` |
| 6 | Proyek sweet-specific `ios-sweet` mendokumentasikan jalur “stock Xiaomi bootloader → `fastboot boot` → payload”, dengan pernyataan bahwa tidak ada partisi boot yang ditulis. | `INDIKASI` |
| 7 | Panduan mainlining SM7150 postmarketOS memakai `fastboot boot` langsung saat bring-up, tanpa flash kernel. | `INDIKASI` |
| 8 | Port final postmarketOS SM7150 memakai `ABL → U-Boot → systemd-boot → kernel`; ini adalah keputusan desain, bukan bukti bahwa ABL tidak bisa menjalankan kernel Linux langsung. | `TERKONFIRMASI` |
| 9 | Klaim bahwa U-Boot **wajib** bagi kernel mainline di unit `sweet` ini tidak terbukti dari sumber yang ditelaah. | `BELUM DIKETAHUI` |
| 10 | `kernel=uefi` pada getvar konsisten dengan ABL/UEFI layer pada sumber CAF; bukan informasi bahwa kernel Linux sudah berjalan. | `INDIKASI` |
| 11 | `secure=yes` menurut dokumentasi AOSP berarti bootloader aman yang mensyaratkan tanda tangan sebelum install/boot image; makna gabungannya dengan `unlocked=yes` pada unit ini tidak ditentukan oleh getvar saja. | `BELUM DIKETAHUI` |
| 12 | `unlocked=yes` memberi ruang bagi AVB untuk memperlakukan verification error sebagai non-fatal, tetapi hanya jika bootloader memang memakai flag tersebut; kebijakan ABL Xiaomi sweet tidak diketahui. | `BELUM DIKETAHUI` |
| 13 | `anti=3` teramati. Panduan XiaomiWiki mengaitkan angka ARP dengan perlindungan anti-rollback; efeknya terhadap `fastboot boot` sementara tidak langsung terbukti. | `BELUM DIKETAHUI` |
| 14 | `boot.img` UT benar-benar Android boot image header v2, page size 4096, dan berukuran jauh di bawah `max-download-size` serta kapasitas partisi boot. | `TERKONFIRMASI` |
| 15 | `boot.img` UT tidak memiliki footer/signature AVB dan tidak cocok dengan descriptor `boot` di vbmeta stok; konsekuensi enforcement-nya tidak diketahui. | `BELUM DIKETAHUI` |
| 16 | Partisi `dtbo` stok masih ada dan offline `fdtoverlay` terhadap DTB UT gagal; apakah ABL tetap menerapkan overlay itu saat boot nyata tidak diketahui. | `BELUM DIKETAHUI` |
| 17 | Gejala percobaan pertama “Mi logo muncul, lalu masuk Fastboot” dilaporkan pengguna, tetapi tidak ada log kernel 6.13.4 maupun log bootloader yang menjelaskan penyebabnya. | `BELUM DIKETAHUI` |
| 18 | Satu percobaan `fastboot boot` sementara dengan artifact hash `a566e055…` layak sebagai langkah diagnostik, bukan sebagai bukti bahwa boot akan berhasil. | `INDIKASI` |
| 19 | Flash permanen ke `boot`, `vbmeta`, `dtbo`, `super`, `system`, `vendor`, `/data`, atau microSD tidak diperlukan untuk menguji jalur ini dan tetap dilarang oleh batasan audit. | `TERKONFIRMASI` |

**Jawaban langsung:** dukungan `fastboot boot` **terkonfirmasi pada level protokol dan referensi implementasi**, serta **terindikasi kuat untuk kelas perangkat Xiaomi/SM7150**, tetapi **belum dikonfirmasi secara spesifik** untuk build ABL `sweet` ini menerima `boot.img` Linux UT. Oleh karena itu, satu percobaan sementara adalah keputusan diagnostik yang beralasan; klaim “pasti boot” tidak dapat dibuat sebelum ada log kernel atau perilaku Fastboot aktual.

---

## 2. Ruang lingkup dan bukti yang dipakai

### 2.1 Data perangkat/getvar pengguna

```text
product=sweet
unlocked=yes
secure=yes
is-userspace=no
kernel=uefi
variant=SM7 UFS
anti=3
max-download-size=805306368   # 768 MiB
```

Klasifikasi nilai-nilai ini: `TERKONFIRMASI`.

### 2.2 Artefak lokal

Source-of-truth rebuild:

```text
/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-rebuild-220d33785f4c33a95974a83f804c92214bd5b051/
```

| Item | Nilai | Klasifikasi |
|---|---|---|
| `boot.img` SHA-256 | `a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf` | `TERKONFIRMASI` |
| `boot.img` size | `16,424,960` byte | `TERKONFIRMASI` |
| `Image.gz` SHA-256 | `0c27c2b296149839348db67516899f27bd0aa68b370094e0e5def1e3f74a966d` | `TERKONFIRMASI` |
| initramfs SHA-256 | `75a4631e27813c17d7c992d735268d68ecc5d52e8c940ea625e8d6424a6bc044` | `TERKONFIRMASI` |
| DTB SHA-256 | `d7a8c4bee2addf4a38caa8ecb4aab7c3073773b9b03edc12e4aaddcb82a5899d` | `TERKONFIRMASI` |
| MIUI boot backup SHA-256 | `11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5` | `TERKONFIRMASI` |
| Boot partition capacity | `134,217,728` byte / 128 MiB | `TERKONFIRMASI` |
| `max-download-size` | `805,306,368` byte / 768 MiB | `TERKONFIRMASI` |

Klasifikasi “image muat”: `TERKONFIRMASI` secara aritmetik; `BELUM DIKETAHUI` sebagai jaminan bahwa bootloader akan menerimanya.

### 2.3 Dokumen internal yang dipakai ulang

- `docs/audits/SECOND_BOOT_ATTEMPT_READINESS.md`
- `docs/audits/FINAL_BOOT_READINESS.md`
- `docs/audits/AVB_BOOT_AUDIT.md`
- `docs/audits/AVB_DTBO_FOLLOWUP.md`
- `docs/audits/DTBO_COMPATIBILITY_COMPLETION.md`
- `docs/architecture/STANDALONE_LINUX_ARCHITECTURE.md`
- `scripts/make_bootimg.py`
- `configs/boot/cmdline.txt`

### 2.4 Sumber eksternal

- AOSP Fastboot protocol README: <https://android.googlesource.com/platform/system/core/+/refs/heads/main/fastboot/README.md>
- AOSP Android boot image header: <https://source.android.com/docs/core/architecture/bootloader/boot-image-header>
- AOSP fastbootd: <https://source.android.com/docs/core/architecture/bootloader/fastbootd>
- TianoCore EDK2 `AndroidFastbootApp.c`: <https://raw.githubusercontent.com/tianocore/edk2/master/EmbeddedPkg/Application/AndroidFastboot/AndroidFastbootApp.c>
- Inoki, analisis ABL CAF: <https://blog.inoki.cc/2024/04/20/android-bootloader-analysis-abl-2-en/index.html>
- CAF-derived `FastbootCmds.c` mirror: <https://github.com/miner7222/gbl_root_baldur/blob/main/submodules/uefi/edk2/QcomModulePkg/Library/FastbootLib/FastbootCmds.c>
- AOSP AVB README: <https://android.googlesource.com/platform/external/avb/+/pie-release/README.md>
- XiaomiWiki, Anti-Rollback Protection: <https://github.com/XiaomiWiki/XiaomiWiki.github.io/blob/master/wiki/About_Anti-Rollback_Protection.md>
- `ios-sweet` README: <https://github.com/dipa-studio/ios-sweet/blob/main/README.md>
- Bergamota `NOTES.md`: <https://raw.githubusercontent.com/ry-diffusion/Bergamota/develop/NOTES.md>
- postmarketOS SM7150 mainlining guide, arsip: <https://web.archive.org/web/2025id_/https://wiki.postmarketos.org/wiki/SM7150_Mainlining>
- postmarketOS SM7150 generic migration: <https://postmarketOS.org/edge/2025/03/09/sm7150-generic-migration/>

Catatan: halaman wiki postmarketOS saat ini menampilkan tantangan Anubis ketika diambil ulang. Kutipan mainlining yang dipakai berasal dari hasil pengambilan sebelumnya dan arsip; klasifikasinya tetap `INDIKASI`, bukan `TERKONFIRMASI` untuk unit ini.

---

## 3. Protokol Fastboot: `boot` bukan `flash`

### 3.1 Perintah yang relevan

Dari AOSP Fastboot README:

```text
download:%08x
  Write data to memory which will be later used by "boot", "ramdisk", "flash", etc.

boot
  The previously downloaded data is a boot.img and should be booted according
  to the normal procedure for a boot.img.
```

Artinya, pada level protokol:

| Operasi | Efek yang didefinisikan | Klasifikasi |
|---|---|---|
| `download:` | Menaruh data di memori bootloader untuk dipakai perintah berikutnya. | `TERKONFIRMASI` |
| `boot` | Boot data yang sudah diunduh sebagai `boot.img`, mengikuti prosedur normal `boot.img`. | `TERKONFIRMASI` |
| `flash:<partition>` | Menulis data ke partisi. Ini bukan perintah yang dipakai oleh audit ini. | `TERKONFIRMASI` |
| `boot` pada unit `sweet` tidak menulis partisi `boot`. | Sesuai protokol, tetapi implementasi vendor tidak dapat diaudit langsung. | `INDIKASI` |

Dokumen AOSP fastbootd menjelaskan bahwa sebagian flashing partisi dinamis terjadi dari userspace. Namun getvar pengguna `is-userspace=no` menandakan sesi Fastboot berada di bootloader, bukan `fastbootd`.

| Temuan | Klasifikasi |
|---|---|
| `is-userspace=no` berarti Fastboot bootloader, bukan Fastboot userspace. | `TERKONFIRMASI` |
| Jalur yang relevan untuk pengujian adalah perintah `boot` pada bootloader, bukan fastbootd. | `TERKONFIRMASI` |

### 3.2 Referensi implementasi EDK2

Pada TianoCore EDK2 `AndroidFastbootApp.c`, fungsi `HandleBoot()` mengirim `OKAY` lalu memanggil:

```c
BootAndroidBootImg (mNumDataBytes, mDataBuffer);
```

Ini menunjukkan implement UEFI referensi untuk perintah `boot`: data di buffer hasil `download` langsung dipakai sebagai Android boot image.

| Temuan | Klasifikasi |
|---|---|
| Referensi EDK2 mengimplementasikan `boot` sebagai boot dari buffer yang sudah diunduh. | `TERKONFIRMASI` |
| Kode EDK2 ini adalah kode ABL Xiaomi yang dipakai di perangkat. | `BELUM DIKETAHUI` |

---

## 4. Bukti ABL/Qualcomm dan sweet-specific

### 4.1 ABL CAF

Analisis Inoki terhadap ABL CAF mengutip:

```c
/* CAUTION(CRITICAL): Enabling this command will allow boot with different bootimage. */
#ifdef ENABLE_BOOT_CMD
  { "boot", CmdBoot },
#endif
```

Ini bukti bahwa perintah `boot` pada ABL CAF memang ada, tetapi keberadaannya bergantung pada compile-time flag.

| Temuan | Klasifikasi |
|---|---|
| ABL CAF memiliki implementasi `CmdBoot` yang memungkinkan boot dengan boot image berbeda. | `TERKONFIRMASI` |
| Build ABL Xiaomi `sweet` mengaktifkan `ENABLE_BOOT_CMD`. | `BELUM DIKETAHUI` |
| Dukungan CAF ini diturunkan ke semua vendor Qualcomm termasuk Xiaomi. | `INDIKASI` |

### 4.2 `kernel=uefi`

Sumber CAF-derived `FastbootCmds.c` memuat pola:

```c
FastbootPublishVar("kernel", "uefi");
```

Nilai getvar `kernel=uefi` pada perangkat konsisten dengan lapisan ABL/UEFI yang diekspos melalui Fastboot. Ini **bukan** nilai kernel Linux yang sedang berjalan.

| Temuan | Klasifikasi |
|---|---|
| Sumber CAF mempublikasikan `kernel=uefi` sebagai variabel Fastboot. | `TERKONFIRMASI` |
| `kernel=uefi` pada unit ini berasal dari implementasi yang sama dengan sumber CAF tersebut. | `INDIKASI` |
| `kernel=uefi` membuktikan kernel Linux 6.13.4 sudah pernah berjalan. | `BELUM DIKETAHUI` |

### 4.3 Bukti sweet langsung: `ios-sweet`

README `ios-sweet` menyatakan:

```text
Stock Xiaomi bootloader → fastboot boot of our shim → XNU. Nothing is flashed to the boot partitions.
```

Ini adalah bukti sweet-specific bahwa bootloader stok Xiaomi dapat menerima booting sementara melalui `fastboot boot` untuk payload tertentu.

| Temuan | Klasifikasi |
|---|---|
| Proyek `ios-sweet` mendokumentasikan jalur `fastboot boot` pada bootloader stok Xiaomi sweet tanpa flash partisi boot. | `TERKONFIRMASI` |
| Payload `ios-sweet` adalah shim/XNU, bukan `boot.img` Linux UT dengan DTB dan initramfs kita. | `TERKONFIRMASI` |
| Karena itu, keberhasilan `ios-sweet` membuktikan bootloader sweet menerima `boot.img` UT kita. | `BELUM DIKETAHUI` |
| Sebagai bukti kelas perangkat bahwa jalur `fastboot boot` tidak asing pada sweet, temuan ini berbobot. | `INDIKASI` |

### 4.4 Bukti sweet/SM7150 tambahan

Catatan Bergamota menyebut:

```text
send OKAY0.406s, boot OKAY0.134s, total0.546s, exit0
This confirms bootloader acceptance only.
```

Namun log mentah tidak tersedia publik saat dicek, sehingga ini bukan pengganti log bootloader unit kita.

| Temuan | Klasifikasi |
|---|---|
| Catatan Bergamota mengklaim urutan `send`/`boot` mendapat `OKAY` dan hanya membuktikan penerimaan bootloader. | `INDIKASI` |
| Log mentah tersebut dapat diverifikasi independen. | `BELUM DIKETAHUI` |

Panduan postmarketOS SM7150 memuat:

```text
Unless your device is from Samsung, you should be able to just boot the kernel without flashing it: pmbootstrap flasher boot
```

Sementara artikel migrasi generik SM7150 menyatakan chain final:

```text
ABL → U-Boot → systemd-boot → kernel
```

| Temuan | Klasifikasi |
|---|---|
| Alur bring-up SM7150 memakai boot kernel sementara tanpa flash. | `INDIKASI` |
| Port final postmarketOS SM7150 memakai U-Boot sebagai second stage. | `TERKONFIRMASI` |
| U-Boot adalah syarat mutlak agar Linux bisa boot di sweet. | `BELUM DIKETAHUI` |

Kesimpulan bagian ini: U-Boot tidak boleh dianggap mandatory hanya karena pmOS memakainya. Sebaliknya, keberhasilan `ios-sweet` atau panduan pmOS juga tidak boleh diubah menjadi klaim bahwa `boot.img` UT sudah pasti diterima ABL.

---

## 5. Kesesuaian `boot.img` UT dengan format yang diharapkan

### 5.1 Header v2 dan page size

Dokumentasi AOSP menyatakan Android 10 harus memakai boot image header version 2. Header v2 menambah `page_size`, `header_version`, `dtb_size`, dan `dtb_addr`.

Implementasi lokal `scripts/make_bootimg.py`:

```python
HDR_FMT = "<8s10I16s512s32s1024sIQIIQ"
HDR_SIZE = struct.calcsize(HDR_FMT)
# header 1660 byte, lalu di-padding ke page_size
```

Hasil artefak:

```text
magic              = ANDROID!
header version     = 2
header size        = 1660 -> pad 4096
page size          = 4096
kernel addr        = 0x00008000
ramdisk addr       = 0x01000000
tags addr          = 0x00000100
dtb addr           = 0x01f00000
board name         = sweet
recovery dtbo size = 0
os version         = 13.0.0
os patch level     = 2023-02
```

| Temuan | Klasifikasi |
|---|---|
| `boot.img` UT berformat Android boot image v2 dengan page size 4096. | `TERKONFIRMASI` |
| Struktur header dan offset komponen konsisten dengan format AOSP. | `TERKONFIRMASI` |
| ABL sweet menerima format ini untuk image UT. | `BELUM DIKETAHUI` |

### 5.2 Ukuran

```text
boot.img size       = 16,424,960 byte
max-download-size   = 805,306,368 byte
boot partition      = 134,217,728 byte
```

| Temuan | Klasifikasi |
|---|---|
| Image lebih kecil dari batas download Fastboot saat ini. | `TERKONFIRMASI` |
| Image lebih kecil dari kapasitas partisi boot. | `TERKONFIRMASI` |
| Karena muat, bootloader pasti akan menerimanya. | `BELUM DIKETAHUI` |

### 5.3 Cmdline

Isi `configs/boot/cmdline.txt`, identik dengan header `boot.img`:

```text
console=tty0 rw init=/init root=/dev/ram0 rootwait loop.max_part=0 utroot=LABEL=UTROOT:/ubuntu.img utroot_fallback=/dev/mmcblk0p1:/ubuntu.img utroot_fstype=auto utroot_opts=rw androidboot.hardware=qcom androidboot.device=sweet
```

| Temuan | Klasifikasi |
|---|---|
| Cmdline artefak identik dengan konfigurasi repo. | `TERKONFIRMASI` |
| Cmdline ini menggantikan cmdline MIUI dan menghilangkan parameter Qualcomm/MIUI tertentu. | `TERKONFIRMASI` |
| Cmdline akan menghasilkan console/framebuffer/USB yang teramati pada boot pertama. | `BELUM DIKETAHUI` |

---

## 6. AVB, `secure`, unlocked state, dan ARP

### 6.1 `secure=yes` dan `unlocked=yes`

Dokumentasi Fastboot AOSP mendefinisikan:

```text
secure
  If the value is "yes", this is a secure bootloader requiring a signature
  before it will install or boot images.
```

Pada unit ini dua getvar hadir bersamaan:

```text
unlocked=yes
secure=yes
```

| Temuan | Klasifikasi |
|---|---|
| Definisi AOSP untuk `secure=yes` adalah bootloader yang mensyaratkan tanda tangan sebelum install/boot. | `TERKONFIRMASI` |
| Nilai `unlocked=yes` dan `secure=yes` keduanya benar-benar dilaporkan perangkat. | `TERKONFIRMASI` |
| kombinasi keduanya berarti bootloader akan menolak semua boot image unsigned di unit ini. | `BELUM DIKETAHUI` |
| Kombinasi keduanya berarti AVB pasti dilewati. | `BELUM DIKETAHUI` |

Yang dapat dikatakan hanya: getvar tidak cukup untuk menurunkan kebijakan verifikasi boot. Jangan mengubah `vbmeta` hanya karena `secure=yes`.

### 6.2 Kebijakan AVB saat unlocked

AOSP AVB README menjelaskan bahwa pada keadaan `UNLOCKED`, bootloader dapat memanggil `avb_slot_verify()` dengan:

```text
AVB_SLOT_VERIFY_FLAGS_ALLOW_VERIFICATION_ERROR
```

sehingga verification error dapat bersifat non-fatal. Ini adalah pedoman umum, bukan bukti implementasi Xiaomi.

| Temuan | Klasifikasi |
|---|---|
| AOSP AVB memperbolehkan error verification non-fatal pada keadaan unlocked bila flag tersebut dipakai bootloader. | `TERKONFIRMASI` |
| ABL sweet memakai flag tersebut untuk partisi `boot`. | `BELUM DIKETAHUI` |
| ABL sweet menolak `boot.img` tanpa footer AVB. | `BELUM DIKETAHUI` |

### 6.3 Kondisi AVB lokal

Dari audit AVB/DTBO sebelumnya:

- vbmeta utama berisi descriptor hash untuk `boot` dan `dtbo`.
- `boot.img` UT tidak memiliki footer/signature AVB.
- Digest descriptor `boot` tidak cocok jika dihitung ulang terhadap image stok yang tersedia.
- `verifiedbootstate=orange`, `flash.locked=0`, `veritymode=enforcing`, dan `vbmeta Flags=0` berada pada lapisan berbeda dan tidak membuktikan AVB aktif atau nonaktif untuk boot berikutnya.

| Temuan | Klasifikasi |
|---|---|
| `boot.img` UT tidak membawa footer/signature AVB. | `TERKONFIRMASI` |
| Descriptor `boot` di vbmeta stok tidak cocok dengan `boot.img` UT. | `TERKONFIRMASI` |
| Ketidakcocokan itu membuat ABL menolak boot. | `BELUM DIKETAHUI` |
| Menimpa `vbmeta` diperlukan untuk percobaan `fastboot boot`. | `BELUM DIKETAHUI` |

Kesimpulan: AVB adalah risiko nyata yang belum terukur, tetapi bukan alasan untuk menulis `vbmeta`.

### 6.4 ARP / `anti=3`

XiaomiWiki menyatakan bahwa apabila `getvar anti` menghasilkan angka, Anti-Rollback Protection aktif, dan custom ROM umumnya tidak terpengaruh selama tidak melakukan flash downgrade yang melanggar ARP.

| Temuan | Klasifikasi |
|---|---|
| Perangkat melaporkan `anti=3`. | `TERKONFIRMASI` |
| Panduan XiaomiWiki mengaitkan angka `anti` dengan ARP aktif. | `INDIKASI` |
| `anti=3` secara langsung memblokir `fastboot boot` sementara. | `BELUM DIKETAHUI` |
| `anti=3` berbahaya bagi flash permanen/rollback versi. | `INDIKASI` |

Karena percobaan yang dibahas tidak menulis partisi, ARP bukan argumen untuk melakukan flash apa pun.

---

## 7. DTBO dan handoff ABL ke kernel

Sweet adalah perangkat A-only. Partisi `dtbo` stok tetap berisi overlay MIUI, sementara DTB UT disematkan di dalam `boot.img`.

Temuan sebelumnya:

```text
dtbo hash          = f46c9e6bbb153139aac85ce7d40203383e356f5da68e71da92b0023e38002822
DTB UT hash        = d7a8c4bee2addf4a38caa8ecb4aab7c3073773b9b03edc12e4aaddcb82a5899d
fdtoverlay         = FDT_ERR_BADOVERLAY
```

| Temuan | Klasifikasi |
|---|---|
| Partisi `dtbo` stok masih ada dan belum diubah. | `TERKONFIRMASI` |
| DTB UT berada di dalam `boot.img` dan berbeda dari DTBO stok. | `TERKONFIRMASI` |
| `fdtoverlay` offline terhadap DTB UT gagal. | `TERKONFIRMASI` |
| ABL sweet menerapkan DTBO stok ke DTB UT saat boot. | `BELUM DIKETAHUI` |
| ABL sweet mengabaikan DTBO karena DTB sudah disematkan di `boot.img`. | `BELUM DIKETAHUI` |
| Kegagalan `fdtoverlay` offline sudah pasti menjadi penyebab kegagalan boot pertama. | `BELUM DIKETAHUI` |

Ini adalah risiko residual tertinggi setelah AVB. Karena batasan audit melarang penulisan `dtbo`, satu-satunya cara yang tersedia untuk membedakan “diabaikan” versus “diterapkan dan merusak DTB” adalah mengamati hasil percobaan boot sementara beserta output Fastboot/log yang tersedia.

---

## 8. Korelasi dengan kegagalan percobaan pertama

Fakta historis dari audit sebelumnya:

1. `boot.img` UT ditulis ke partisi boot, lalu boot partition pernah diverifikasi sama dengan hash `a566e055…`.
2. Pengguna melaporkan logo Mi muncul, lalu perangkat masuk Fastboot.
3. Boot dikembalikan memakai `/sdcard/Download/boot_sweet.img`.
4. Boot aktif saat ini kembali identik dengan backup MIUI `11c19be5…`.
5. `vbmeta` dan `dtbo` tidak berubah.
6. `pstore` hanya memuat kernel lama `4.14.348-openela-SML`; tidak ada log kernel 6.13.4.

| Temuan | Klasifikasi |
|---|---|
| Gejala “Mi logo → Fastboot” terjadi menurut laporan pengguna. | `TERKONFIRMASI` |
| Tidak ada log kernel 6.13.4 yang membuktikan kernel mencapai console. | `TERKONFIRMASI` |
| Penyebab kegagalan adalah AVB. | `BELUM DIKETAHUI` |
| Penyebab kegagalan adalah DTBO. | `BELUM DIKETAHUI` |
| Penyebab kegagalan adalah bug `blkid` di initramfs generasi pertama. | `BELUM DIKETAHUI` |
| Skrip `/init` bila gagal akan `exec /bin/sh`, bukan reboot ke Fastboot. | `TERKONFIRMASI` |
| Perbaikan `blkid` pada rebuild kedua masuk ke initramfs final. | `TERKONFIRMASI` |
| Artifact yang terpasang saat kejadian pertama dapat dipastikan tanpa log flash. | `BELUM DIKETAHUI` |

Karena initramfs failure mode tidak menjelaskan kembali ke Fastboot, gejala itu lebih konsisten dengan kegagalan sebelum userspace, tetapi penyebab akhirnya tetap `BELUM DIKETAHUI`.

---

## 9. Kesimpulan dan keputusan

### 9.1 Apakah bootloader stok mendukung `fastboot boot`?

| Lapisan pertanyaan | Jawaban | Klasifikasi |
|---|---|---|
| Protokol Fastboot memiliki perintah `boot` untuk boot sementara. | Ya. | `TERKONFIRMASI` |
| Referensi UEFI/EDK2 mengimplementasikan `boot` dari buffer hasil download. | Ya. | `TERKONFIRMASI` |
| ABL CAF memiliki perintah `boot`, tetapi bergantung pada compile flag. | Ya. | `TERKONFIRMASI` |
| Build ABL Xiaomi sweet mengaktifkan perintah itu. | Tidak bisa dipastikan dari bukti yang ada. | `BELUM DIKETAHUI` |
| Ada bukti sweet-specific bahwa bootloader stok menjalankan payload lewat `fastboot boot`. | Ya, dari proyek `ios-sweet`, tetapi payloadnya bukan Linux UT. | `INDIKASI` |
| `boot.img` Linux UT akan diterima dan dieksekusi sampai kernel 6.13.4. | Belum terbukti. | `BELUM DIKETAHUI` |

### 9.2 Rekomendasi audit

Rekomendasi: **satu sesi diagnostik `fastboot boot` sementara** dengan artifact:

```text
/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-rebuild-220d33785f4c33a95974a83f804c92214bd5b051/boot.img
SHA-256: a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf
```

Klasifikasi rekomendasi: `INDIKASI`.

Alasannya:

1. `fastboot boot` sesuai protokol tidak menulis partisi; rollback alami adalah reboot ke MIUI.
2. SATU percobaan akan mengubah sebagian ketidakpastian menjadi bukti: apakah perintah dikenal, apakah image diterima, apakah kernel banner muncul, dan apakah framebuffer/console hidup.
3. Rebuild kedua memperbaiki cacat `blkid` nyata tanpa mengubah kernel, DTB, cmdline, alamat, atau struktur boot image.
4. Tidak ada blocker struktural baru pada `boot.img`; ukuran dan format sesuai.
5. Risiko AVB/DTBO tetap ada, tetapi justru itulah yang perlu diukur, bukan diasumsikan.

### 9.3 Batasan tegas jika percobaan dilakukan di masa depan

Perintah yang **boleh** dipertimbangkan hanya diagnostik sementara:

```text
fastboot getvar all
fastboot boot <boot.img dengan hash a566e055…>
```

Perintah/perubahan yang **tidak boleh** dilakukan:

```text
fastboot flash ...
fastboot erase ...
fastboot format ...
fastboot flashing unlock/critical ...
fastboot --disable-verification ...
dd ke /dev/block/by-name/...
```

Partisi yang tidak boleh disentuh: `boot`, `vbmeta`, `vbmeta_system`, `vbmeta_vendor`, `dtbo`, `super`, `system`, `vendor`, `odm`, `product`, `/data`, dan microSD.

Hentikan percobaan dan jangan mengambil keputusan baru bila muncul:

- `unknown command`
- `not allowed`
- `FAILED`
- indikasi kegagalan verifikasi AVB
- layar kembali ke Mi logo/Fastboot tanpa banner kernel 6.13.4

Jika kernel benar-benar hidup, bukti minimum yang dikumpulkan adalah `/proc/version`, `/proc/cmdline`, `/proc/device-tree/model`, `findmnt /`, dan pesan `UT-INITRAMFS:` bila console tersedia.

---

## 10. Penutup

Klasifikasi akhir untuk pertanyaan utama:

| Pertanyaan | Klasifikasi akhir |
|---|---|
| Apakah `fastboot boot` adalah metode yang benar untuk menguji tanpa flash? | `TERKONFIRMASI` |
| Apakah ABL sweet secara empiris pernah menerima payload lewat `fastboot boot`? | `INDIKASI` |
| Apakah ABL sweet unit ini akan menerima `boot.img` UT Linux 6.13.4? | `BELUM DIKETAHUI` |
| Apakah percobaan sementara satu kali lebih rasional daripada flash permanen? | `INDIKASI` |
| Apakah flash `vbmeta`/`dtbo`/partisi lain diperlukan atau diizinkan untuk percobaan ini? Tidak. | `TERKONFIRMASI` |

Laporan ini tidak menjalankan Fastboot, tidak menyentuh perangkat, dan tidak mengubah file selain laporan ini. Tidak ada commit atau push yang dilakukan.
