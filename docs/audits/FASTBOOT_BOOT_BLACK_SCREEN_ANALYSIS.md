# Analisis Layar Hitam setelah `fastboot boot` UT Rebuild Kedua — `sweet`

Tanggal audit: 2026-11-29  
Waktu audit: ~14:41 WIB  
Objek: Xiaomi Redmi Note 10 Pro `sweet`, SM7150  
Repo aktif: `/data/data/com.termux/files/home/ut-sweet-device-push`  
Artefak yang diuji pengguna: `boot.img` rebuild kedua, SHA-256 `a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf`

> Audit ini **READ-ONLY**. Tidak ada `fastboot`, reboot, flash, `dd`, penulisan partisi/microSD, perubahan konfigurasi, perubahan file sistem, commit, atau push yang dijalankan. Satu-satunya tulisan adalah pembuatan laporan ini.

---

## 0. Definisi klasifikasi

| Klasifikasi | Arti |
|---|---|
| `TERKONFIRMASI` | Didukung langsung oleh laporan pengguna, nilai sistem yang dibaca, atau berkas log yang benar-benar tersedia. |
| `INDIKASI` | Didukung oleh data tidak langsung atau kondisi yang konsisten, tetapi tidak membuktikan penyebab akhir. |
| `BELUM DIKETAHUI` | Tidak dapat ditentukan dari bukti yang tersedia; ketiadaan log bukan pembuktian bahwa suatu kejadian tidak pernah terjadi. |

Catatan penting: **tidak ada penyebab layar hitam yang ditetapkan hanya dari gejala layar hitam.** Setiap kemungkinan tetap `BELUM DIKETAHUI` sampai ada bukti bootloader/kernel.

---

## 1. Kronologi yang dilaporkan pengguna

| # | Kronologi | Klasifikasi |
|---:|---|---|
| 1 | `fastboot boot boot.img` sudah dijalankan. | `TERKONFIRMASI` |
| 2 | Layar perangkat menjadi hitam setelah perintah tersebut. | `TERKONFIRMASI` |
| 3 | Perangkat tetap terdeteksi sebagai Fastboot. | `TERKONFIRMASI` |
| 4 | `fastboot reboot` dijalankan, lalu perangkat kembali masuk MIUI. | `TERKONFIRMASI` |
| 5 | Waktu persis perintah `fastboot boot` dijalankan tidak terekam dalam log perangkat. | `BELUM DIKETAHUI` |
| 6 | Output host Fastboot (`OKAY`, `FAILED`, `unknown command`, dan sejenisnya) tidak disimpan dalam file yang ditemukan. | `BELUM DIKETAHUI` |

Kronologi di atas adalah laporan pengguna. Audit ini tidak menjalankan ulang perintah apa pun.

---

## 2. Ringkasan eksekutif

| # | Pertanyaan audit | Temuan ringkas | Klasifikasi |
|---:|---|---|---|
| 1 | Adakah log pstore/ramoops dari percobaan UT? | `/sys/fs/pstore` kosong; tidak ada file `pmsg-ramoops-*` maupun file pstore lain. | `TERKONFIRMASI` |
| 2 | Adakah catatan kernel UT 6.13.4 di log MIUI setelah reboot? | Tidak ada. Log kernel hanya memuat `Linux version 4.14.357-SUperRyzeNS`. | `TERKONFIRMASI` |
| 3 | Adakah log bootloader/Fastboot dari sesi ini? | Tidak ditemukan transkrip Fastboot dari sesi ini; berkas `last_log_fastboot.*` bersifat lama. | `TERKONFIRMASI` |
| 4 | Apakah Linux 6.13.4 pernah dieksekusi? | Tidak ada bukti pendukung di data yang tersedia; ketiadaan log bukan pembuktian bahwa kernel tidak pernah start. | `BELUM DIKETAHUI` |
| 5 | Apakah ada bukti kegagalan handoff ABL ke kernel? | Perangkat kembali ke Fastboot, tetapi tidak ada log yang membedakan penolakan ABL, reset, atau kegagalan setelah handoff. | `BELUM DIKETAHUI` |
| 6 | Apakah ada bukti kegagalan display UT? | Hanya ada gejala layar hitam; tidak ada log DRM/framebuffer UT. | `BELUM DIKETAHUI` |
| 7 | Apakah ada bukti kegagalan initramfs UT? | Tidak ada marker `UT-INITRAMFS:` dan tidak ada log kernel 6.13.4; ini tidak membuktikan initramfs gagal. | `BELUM DIKETAHUI` |
| 8 | Apakah partisi berubah akibat percobaan? | Tidak. `boot`, `vbmeta`, dan `dtbo` masih sesuai baseline MIUI. | `TERKONFIRMASI` |
| 9 | Apakah MIUI kembali boot normal? | Ya. Kernel MIUI aktif, cmdline MIUI, `sys.boot_completed=1`. | `TERKONFIRMASI` |
| 10 | Apakah percobaan ini menutup penyebab kegagalan? | Tidak. Penyebab layar hitam tetap terbuka. | `BELUM DIKETAHUI` |

---

## 3. Kondisi sistem setelah kembali ke MIUI

### 3.1 Identitas kernel aktif

Output read-only:

```text
Linux localhost 4.14.357-SUperRyzeNS #1 SMP PREEMPT Thu Oct 22 19:09:04 WIB 2026 aarch64 Android
```

Dari `dmesg`:

```text
[    0.000000] Booting Linux on physical CPU 0x0
[    0.000000] Linux version 4.14.357-SUperRyzeNS ...
[    0.000000] Machine: Qualcomm Technologies, Inc. SDMMAGPIE PM6150 SWEET
```

Hitungan pada buffer log kernel saat ini:

```text
grep -c 'Booting Linux'                    = 1
grep -c 'Linux version 4.14.357-SUperRyzeNS' = 1
grep -c 'Linux version 6.13'               = 0
grep -c 'UT-INITRAMFS'                     = 0
```

| Temuan | Klasifikasi |
|---|---|
| Kernel yang aktif setelah reboot adalah MIUI kernel 4.14.357-SUperRyzeNS. | `TERKONFIRMASI` |
| Buffer `dmesg` saat ini hanya berisi satu boot Linux, yaitu boot MIUI. | `TERKONFIRMASI` |
| Tidak ada string `Linux version 6.13`, `6.13.4-sm7150`, atau `UT-INITRAMFS` di `dmesg`. | `TERKONFIRMASI` |
| Kernel UT 6.13.4 tidak pernah dieksekusi. | `BELUM DIKETAHUI` |

### 3.2 Cmdline MIUI

`/proc/cmdline` setelah reboot:

```text
quiet cgroup_disable=pressure ramoops_memreserve=4M ... androidboot.hardware=qcom ...
androidboot.verifiedbootstate=orange ... androidboot.vbmeta.device_state=unlocked ...
androidboot.vbmeta.size=7488 androidboot.vbmeta.digest=c44f0d0407bf9cc00cdab18a6284f5bfafd88b536ff5472a4c7bd06761134018
androidboot.veritymode=enforcing ... androidboot.dtbo_idx=0 androidboot.dtb_idx=0 ...
```

Cmdline UT yang diharapkan tidak muncul:

```text
console=tty0 rw init=/init root=/dev/ram0 rootwait loop.max_part=0 utroot=...
```

| Temuan | Klasifikasi |
|---|---|
| Cmdline aktif adalah cmdline MIUI, bukan cmdline UT. | `TERKONFIRMASI` |
| Perangkat kembali memakai boot image MIUI/baseline. | `TERKONFIRMASI` |
| Cmdline UT tidak pernah diserahkan ke kernel mana pun. | `BELUM DIKETAHUI` |

### 3.3 Properti boot MIUI

Properti yang dibaca:

```text
ro.boot.verifiedbootstate=orange
ro.boot.flash.locked=0
ro.boot.vbmeta.device_state=unlocked
ro.boot.vbmeta.digest=c44f0d0407bf9cc00cdab18a6284f5bfafd88b536ff5472a4c7bd06761134018
ro.boot.vbmeta.size=7488
ro.boot.veritymode=enforcing
ro.boot.secureboot=1
ro.boot.dtbo_idx=0
ro.boot.dtb_idx=0
sys.boot_completed=1
```

| Temuan | Klasifikasi |
|---|---|
| Status AVB/verified boot yang terlihat setelah reboot sama dengan baseline MIUI sebelumnya. | `TERKONFIRMASI` |
| Properti-properti ini membuktikan AVB menyebabkan layar hitam. | `BELUM DIKETAHUI` |
| Properti-properti ini membuktikan DTBO diterapkan ke DTB UT. | `BELUM DIKETAHUI` |

---

## 4. Bukti pstore / ramoops

### 4.1 Isi `/sys/fs/pstore`

```text
$ ls -la /sys/fs/pstore
total 0
dr-xr-x--- 2 system log 0 1970-01-07 00:30 .
drwxr-xr-x 11 root root 0 1970-01-07 00:30 ..
```

```text
$ find /sys/fs/pstore -type f -print
(tidak ada output)
$ find /sys/fs/pstore -type f | wc -l
0
```

Tidak ditemukan `console-ramoops-*`, `pmsg-ramoops-*`, `dmesg-ramoops-*`, atau file pstore lain.

| Temuan | Klasifikasi |
|---|---|
| `/sys/fs/pstore` kosong pada saat audit. | `TERKONFIRMASI` |
| Tidak ada catatan crash/panic/kernel UT yang tersedia melalui pstore. | `TERKONFIRMASI` |
| Tidak adanya file pstore membuktikan kernel UT tidak pernah boot. | `BELUM DIKETAHUI` |

### 4.2 Konfigurasi ramoops pada boot MIUI saat ini

Dari `dmesg` boot MIUI:

```text
[    0.000000] ramoops: msm_reserve_ramoops_memory addr=b0000000,size=400000
[    0.000000] ramoops: msm_reserve_ramoops_memory record_size=0,ftrace_size=0
[    0.134956] ramoops: msm_register_ramoops_device
[    0.137147] console [pstore0] enabled
[    0.137220] pstore: Registered ramoops as persistent store backend
[    0.137229] ramoops: attached 0x400000@0xb0000000, ecc: 0/0
[    0.143665] ramoops b0000000.ramoops: failed to request dump mem region (0x200000@0xb0000000): -12
[    0.143688] ramoops: probe of b0000000.ramoops failed with error -12
```

Cmdline MIUI juga memuat `ramoops_memreserve=4M`.

| Temuan | Klasifikasi |
|---|---|
| Boot MIUI saat ini mendaftarkan backend pstore/ramoops. | `TERKONFIRMASI` |
| Probe ramoops tambahan gagal dengan error `-12` pada boot MIUI saat ini. | `TERKONFIRMASI` |
| Kegagalan probe ini menjelaskan hilangnya semua catatan UT. | `BELUM DIKETAHUI` |
| Kegagalan probe ini terjadi juga saat percobaan `fastboot boot`. | `BELUM DIKETAHUI` |

### 4.3 Bootstat

Ditemukan marker timestamp:

```text
/data/misc/bootstat/last_boot_time_utc   mtime 2026-11-29 14:00
/data/misc/bootstat/factory_reset_current_time mtime 2026-11-29 14:00
/data/misc/bootstat/boottime.bootloader.total  ukuran 0 byte
```

`sys.kernel.firstboot` = `1795935607304` ms → `Sun Nov 29 14:00:07 WIB 2026`.

| Temuan | Klasifikasi |
|---|---|
| Boot MIUI saat ini dimulai sekitar 14:00:07 WIB. | `TERKONFIRMASI` |
| File bootstat berisi marker kosong, bukan transkrip bootloader. | `TERKONFIRMASI` |
| Bootstat merekam percobaan `fastboot boot` sebelum boot MIUI ini. | `BELUM DIKETAHUI` |

---

## 5. Log kernel MIUI setelah reboot

### 5.1 Baris awal dan informasi boot

```text
[    0.000000] Booting Linux on physical CPU 0x0
[    0.000000] Linux version 4.14.357-SUperRyzeNS ...
[    0.241482] qcom,qpnp-power-on ... Power-on reason: Triggered from Hard Reset and 'cold' boot
[    0.241503] PMIC@SID0: Power-off reason: Triggered from PS_HOLD (PS_HOLD/MSM Controlled Shutdown)
```

| Temuan | Klasifikasi |
|---|---|
| Boot MIUI saat ini dicatat sebagai hard reset/cold boot oleh PMIC. | `TERKONFIRMASI` |
| Power-off reason sebelumnya adalah PS_HOLD/MSM controlled shutdown. | `TERKONFIRMASI` |
| Hard reset ini berasal dari watchdog UT. | `BELUM DIKETAHUI` |
| Hard reset ini berasal dari `fastboot reboot`. | `BELUM DIKETAHUI` |

Catatan: `fastboot reboot` memang dapat menghasilkan reset/cold boot, tetapi data ini tidak cukup untuk membedakan source reset tersebut dari reset lain.

### 5.2 Tidak ada jejak UT di `dmesg`

Pencarian pada buffer kernel saat ini:

```text
UT-INITRAMFS                 -> 0
Linux version 6.13           -> 0
6.13.4-sm7150                -> 0
Linux version 4.14.357       -> 1
Booting Linux                -> 1
```

Juga tidak ada baris seperti:

```text
Linux version 6.13.4-sm7150+
UT-INITRAMFS: coba ...
UT-INITRAMFS: tidak menemukan rootfs...
```

| Temuan | Klasifikasi |
|---|---|
| Tidak ada entri runtime UT di buffer kernel MIUI saat ini. | `TERKONFIRMASI` |
| Kernel UT gagal sebelum mencetak banner. | `BELUM DIKETAHUI` |
| Kernel UT berjalan tetapi lognya hilang karena reset/pstore kosong. | `BELUM DIKETAHUI` |

### 5.3 Display pada boot MIUI

Contoh baris DRM/panel MIUI:

```text
[    0.381502] msm-dsi-panel: [xiaomi k6 38 0c 0a fhd dsc video dsi panel] fallback to default te-pin-select
[    0.383798] msm_drm ae00000.qcom,mdss_mdp: bound soc:qcom,dsi-display (ops ...)
[    0.391754] [drm] Initialized msm_drm 1.2.0 20130625 for ae00000.qcom,mdss_mdp on minor 0
```

| Temuan | Klasifikasi |
|---|---|
| Stack display MIUI berinisialisasi setelah reboot. | `TERKONFIRMASI` |
| Baris-baris ini membuktikan panel sweet rusak. | `BELUM DIKETAHUI` |
| Baris-baris ini membuktikan display UT gagal/berhasil. | `BELUM DIKETAHUI` |

Ini hanya berlaku untuk kernel MIUI 4.14.357, bukan untuk kernel UT 6.13.4.

---

## 6. Log bootloader / Fastboot yang tersimpan

### 6.1 Inventaris berkas log

Berkas yang ditemukan dan relevan:

```text
2026-11-28 16:26:53  168400  /data/data/com.termux/files/home/ut-sweet-build/last_log_fastboot.txt
2026-11-28 16:26:53   32561  /data/data/com.termux/files/home/ut-sweet-build/last_log_fastboot.gz
```

Isi `last_log_fastboot.txt` adalah log OrangeFox lama, antara lain:

```text
Image to flash: '/sdcard/Download/boot_sweet.img'
Reading '/sdcard/Download/boot_sweet.img', writing '/dev/block/sde49'
[IMAGE FLASH COMPLETED]
operation_end - status=0
Rebooting...
```

File ini bertanggal 2026-11-28 dan tidak berisi sesi `fastboot boot` rebuild kedua.

| Temuan | Klasifikasi |
|---|---|
| `last_log_fastboot.txt` dan `.gz` adalah log lama OrangeFox, bukan log sesi ini. | `TERKONFIRMASI` |
| Tidak ada transkrip Fastboot dari sesi `fastboot boot` rebuild kedua di lokasi yang diperiksa. | `TERKONFIRMASI` |
| Perintah `boot` mendapat `OKAY` dari bootloader. | `BELUM DIKETAHUI` |
| Perintah `boot` mendapat `FAILED`, `not allowed`, atau `unknown command`. | `BELUM DIKETAHUI` |

### 6.2 Riwayat shell Termux

`/data/data/com.termux/files/home/.bash_history` terakhir ditulis 2026-11-29 12:49:33 WIB. Baris Fastboot terakhir:

```text
438-adb reboot bootloader
439-fastboot getvar product
440-fastboot getvar current-slot
```

Tidak ada entri:

```text
fastboot boot boot.img
fastboot reboot
```

| Temuan | Klasifikasi |
|---|---|
| Riwayat shell Termux tidak merekam `fastboot boot boot.img` rebuild kedua. | `TERKONFIRMASI` |
| Perintah dijalankan dari host lain, misalnya Windows. | `INDIKASI` |
| Output perintah tersedia di host tersebut. | `BELUM DIKETAHUI` |

### 6.3 Output OpenCode tersimpan

Pencarian pada file output shell/tool OpenCode menemukan:

- berkas dari 13:06 dan 13:10 yang berisi hasil pencarian dokumentasi lama;
- berkas dari 14:40 yang merupakan output audit ini sendiri;
- satu tool-output lama berisi catatan riset Bergamota/XNU, bukan percobaan UT `sweet`.

Tidak ada berkas yang berisi transkrip sesi Fastboot dengan `download ... OKAY`, `boot ... OKAY`, `FAILED`, atau `UT-INITRAMFS` dari percobaan ini.

| Temuan | Klasifikasi |
|---|---|
| Tidak ada transkrip sesi Fastboot rebuild kedua di output OpenCode yang tersimpan. | `TERKONFIRMASI` |
| Catatan Bergamota tersebut berkaitan dengan percobaan UT ini. | `BELUM DIKETAHUI` |

### 6.4 Direktori transfer Windows

`/storage/emulated/0/Download/UT-SWEET-WINDOWS` hanya berisi artefak dan dokumentasi. Satu-satunya berkas teks yang relevan:

```text
2026-11-29 12:33:56  1157  checksums/SHA256SUMS.txt
```

Tidak ada `*.log` transkrip Fastboot di direktori tersebut.

| Temuan | Klasifikasi |
|---|---|
| Tidak ada log Fastboot di paket transfer Windows yang tersedia. | `TERKONFIRMASI` |
| Log host Windows disimpan di lokasi lain. | `BELUM DIKETAHUI` |

---

## 7. Integritas partisi setelah percobaan

Hash yang dibaca read-only setelah perangkat kembali ke MIUI:

```text
11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5  /dev/block/by-name/boot
caabeb056f26dc5d31efda3adfe24595279f3586614dd8d7bda247a0d4d14eae  /dev/block/by-name/vbmeta
f46c9e6bbb153139aac85ce7d40203383e356f5da68e71da92b0023e38002822  /dev/block/by-name/dtbo
```

Perbandingan:

```text
11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5  /storage/emulated/0/Download/boot_sweet.img
a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf  /storage/emulated/0/Download/UT-SWEET-WINDOWS/images/boot.img
```

| Temuan | Klasifikasi |
|---|---|
| Partisi `boot` saat ini identik dengan backup MIUI `boot_sweet.img`. | `TERKONFIRMASI` |
| Partisi `boot` tidak berisi `boot.img` UT rebuild kedua. | `TERKONFIRMASI` |
| `vbmeta` dan `dtbo` masih sesuai baseline sebelumnya. | `TERKONFIRMASI` |
| File `boot.img` UT di microSD masih berhash `a566e055…`. | `TERKONFIRMASI` |
| Klaim bahwa percobaan `fastboot boot` menulis partisi `boot` tidak didukung hash aktual yang terbaca. | `TERKONFIRMASI` |

Kesimpulan yang aman: setelah `fastboot reboot`, perangkat berada pada boot image MIUI, bukan UT.

---

## 8. Apakah Linux 6.13.4 pernah dieksekusi?

| Bukti yang dicari | Hasil | Klasifikasi |
|---|---|---|
| Banner `Linux version 6.13.4-sm7150+` di `dmesg` | Tidak ada di buffer saat ini | `TERKONFIRMASI` |
| Marker `UT-INITRAMFS:` di `dmesg` | Tidak ada di buffer saat ini | `TERKONFIRMASI` |
| File pstore/ramoops berisi log UT | Tidak ada file di storage saat ini | `TERKONFIRMASI` |
| Log serial bootloader/kernel | Tidak tersedia | `BELUM DIKETAHUI` |
| Transkrip host Fastboot | Tidak tersedia | `BELUM DIKETAHUI` |
| Kernel UT sempat start lalu lognya hilang karena reset | Tidak dapat dibedakan | `BELUM DIKETAHUI` |

**Kesimpulan klasifikasi untuk pertanyaan ini:** `BELUM DIKETAHUI`.

Yang benar-benar dapat dikatakan: **tidak ada bukti runtime** bahwa Linux 6.13.4 pernah sampai ke console. Tidak ada pula bukti yang membuktikan bahwa kernel itu tidak pernah dieksekusi sama sekali.

---

## 9. Apakah ada bukti kegagalan handoff ABL ke kernel?

Fakta:

- pengguna melaporkan perangkat tetap terdeteksi Fastboot setelah layar hitam;
- setelah `fastboot reboot`, MIUI boot dengan PMIC reason hard reset/cold boot;
- tidak ada log ABL, tidak ada transkrip Fastboot, tidak ada log kernel UT.

| Penjelasan yang mungkin | Bukti pendukung | Klasifikasi |
|---|---|---|
| ABL menolak `boot.img` sehingga tidak ada handoff ke kernel. | Perangkat tetap Fastboot; tidak ada banner kernel. | `BELUM DIKETAHUI` |
| AVB menyebabkan bootloader kembali ke Fastboot. | `boot.img` UT tanpa footer AVB sudah diketahui dari audit sebelumnya. | `BELUM DIKETAHUI` |
| DTBO/header DTB menyebabkan kegagalan sebelum console. | Risiko sudah diketahui, tetapi tidak ada log pembeda. | `BELUM DIKETAHUI` |
| Kernel sempat dijalankan ABL, lalu reset/watchdog sebelum mencetak log. | PMIC mencatat hard reset/cold boot. | `BELUM DIKETAHUI` |
| Perangkat memang tidak pernah keluar dari Fastboot setelah perintah `boot`. | Laporan pengguna “tetap terdeteksi Fastboot”. | `TERKONFIRMASI` |
| Handoff ABL → kernel gagal. | Tidak ada bukti langsung. | `BELUM DIKETAHUI` |

Layar hitam plus status Fastboot **kompatibel** dengan beberapa penjelasan di atas, tetapi tidak memilih salah satu secara definitif.

---

## 10. Apakah ada bukti kegagalan display?

| Temuan | Klasifikasi |
|---|---|
| Layar menjadi hitam setelah `fastboot boot`. | `TERKONFIRMASI` |
| Tidak ada log DRM/framebuffer dari kernel 6.13.4. | `TERKONFIRMASI` |
| Tidak ada log `simple-framebuffer`, `CONFIG_DRM_MSM`, atau panel sweet dari UT di data yang tersedia. | `TERKONFIRMASI` |
| Driver display UT gagal probe. | `BELUM DIKETAHUI` |
| Panel tidak menyala karena DTB/DTBO salah. | `BELUM DIKETAHUI` |
| Console `tty0` tidak aktif sehingga tidak ada tulisan walau kernel hidup. | `BELUM DIKETAHUI` |
| Layar hitam disebabkan murni oleh display, bukan tahap bootloader. | `BELUM DIKETAHUI` |

Log `msm_drm` yang terlihat setelah reboot adalah log kernel MIUI 4.14.357, sehingga tidak dapat dipakai sebagai bukti untuk kernel UT.

---

## 11. Apakah ada bukti kegagalan initramfs?

Skrip initramfs UT diketahui akan mencetak marker seperti:

```text
UT-INITRAMFS: ...
```

Pencarian pada semua sumber runtime yang tersedia:

```text
dmesg MIUI saat ini      : 0 marker
pstore/ramoops           : tidak ada file
logcat -d -b all         : 0 marker
transkrip Fastboot       : tidak tersedia
```

| Temuan | Klasifikasi |
|---|---|
| Tidak ada marker `UT-INITRAMFS:` di log runtime yang tersedia. | `TERKONFIRMASI` |
| Tidak ada log kernel 6.13.4 yang mendahului marker tersebut. | `TERKONFIRMASI` |
| Initramfs gagal menemukan rootfs. | `BELUM DIKETAHUI` |
| `blkid`/`losetup`/`switch_root` gagal saat boot UT. | `BELUM DIKETAHUI` |
| Initramfs tidak pernah dieksekusi karena kernel tidak sampai ke userspace. | `BELUM DIKETAHUI` |

Perbaikan `blkid` pada rebuild kedua tetap terverifikasi secara statis dari audit sebelumnya, tetapi audit kali ini tidak menemukan bukti runtime bahwa skrip `/init` benar-benar sampai ke pencarian rootfs.

---

## 12. Yang berubah dan yang tidak berubah dari percobaan

| Item | Sebelum | Sesudah | Klasifikasi |
|---|---|---|---|
| Partisi `boot` | `11c19be5…` | `11c19be5…` | `TERKONFIRMASI` |
| Partisi `vbmeta` | `caabeb05…` | `caabeb05…` | `TERKONFIRMASI` |
| Partisi `dtbo` | `f46c9e6b…` | `f46c9e6b…` | `TERKONFIRMASI` |
| Kernel aktif | 4.14.357 MIUI | 4.14.357 MIUI | `TERKONFIRMASI` |
| Cmdline aktif | MIUI | MIUI | `TERKONFIRMASI` |
| File `boot.img` UT | `a566e055…` | `a566e055…` | `TERKONFIRMASI` |
| Log kernel UT | tidak ada | tidak ada | `TERKONFIRMASI` |
| Penyebab layar hitam | terbuka | terbuka | `BELUM DIKETAHUI` |

---

## 13. Kesimpulan akhir

| Pertanyaan yang diminta | Klasifikasi akhir | Penjelasan singkat |
|---|---|---|
| Log pstore/ramoops, jika ada | `TERKONFIRMASI` | Tidak ada file pstore; ramoops probe gagal pada boot MIUI saat ini. |
| Kernel log MIUI setelah reboot | `TERKONFIRMASI` | Hanya kernel 4.14.357-SUperRyzeNS dengan cmdline MIUI. |
| File log bootloader/Fastboot tersimpan | `TERKONFIRMASI` | Tidak ada transkrip sesi ini; berkas lama bukan dari percobaan rebuild kedua. |
| Bukti Linux 6.13.4 pernah dieksekusi | `BELUM DIKETAHUI` | Tidak ada banner/marker, tetapi tidak ada pula log yang menutup kemungkinan start lalu reset. |
| Bukti kegagalan handoff ABL ke kernel | `BELUM DIKETAHUI` | Status Fastboot dan hard reset tidak membedakan penolakan ABL, AVB, DTBO, atau reset setelah start. |
| Bukti kegagalan display | `BELUM DIKETAHUI` | Layar hitam saja tidak cukup; tidak ada log DRM/framebuffer UT. |
| Bukti kegagalan initramfs | `BELUM DIKETAHUI` | Marker `UT-INITRAMFS:` tidak ditemukan, tetapi kernel UT juga tidak terlihat di log. |
| Partisi berubah akibat percobaan | `TERKONFIRMASI` | Tidak ada perubahan; `boot`, `vbmeta`, `dtbo` masih baseline. |

**Kesimpulan satu kalimat:** percobaan `fastboot boot` rebuild kedua tidak meninggalkan jejak runtime yang dapat dibaca, perangkat kembali bersih ke MIUI, dan penyebab layar hitam tetap `BELUM DIKETAHUI` — bukan terbukti AVB, bukan terbukti DTBO, bukan terbukti display, dan bukan terbukti initramfs.

---

## 14. Apa yang masih dibutuhkan untuk mengubah `BELUM DIKETAHUI`

Tanpa menjalankan tindakan apa pun dalam audit ini, data yang diperlukan pada sesi berikutnya adalah:

1. transkrip host dari perintah `fastboot` (`download` dan `boot`), termasuk `OKAY`/`FAILED`;
2. log serial/bootloader bila tersedia;
3. file pstore/ramoops yang benar-benar terisi dari boot UT;
4. banner kernel 6.13.4 atau marker `UT-INITRAMFS:` dari console/framebuffer.

Selama keempatnya tidak ada, klasifikasi untuk sebab akar tetap `BELUM DIKETAHUI`.

---

## 15. Penutup

Tidak ada `fastboot`, reboot, flash, `dd`, penulisan partisi/microSD, perubahan konfigurasi, perubahan file sistem, commit, atau push yang dijalankan. Satu-satunya berkas yang dibuat adalah laporan ini.
