# Audit Kapabilitas Diagnostik: Ramoops dan UART GENI pada Kernel 6.13.4 `sweet`

Tanggal audit: 2026-11-29  
Waktu audit: ~14:52 WIB  
Objek: Xiaomi Redmi Note 10 Pro `sweet` (SM7150), kernel UT `v6.13.4`  
Artefak rujukan: rebuild kedua `boot.img` SHA-256 `a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf`  
Repo aktif: `/data/data/com.termux/files/home/ut-sweet-device-push`

> Audit ini **READ-ONLY**: tidak ada `fastboot`, reboot, flash, `dd`, penulisan partisi/microSD, perubahan konfigurasi/file sistem, commit, atau push. Satu-satunya berkas yang dibuat adalah laporan ini. Dekompilasi DTB dan pembacaan hash/image dilakukan dengan perintah baca saja.

---

## 0. Definisi klasifikasi

| Klasifikasi | Arti |
|---|---|
| `TERKONFIRMASI` | Didukung langsung oleh berkas konfigurasi, biner kernel, DTB, atau nilai sistem yang benar-benar dibaca. |
| `INDIKASI` | Didukung oleh data tidak langsung yang konsisten, tetapi bukan bukti akhir. |
| `BELUM DIKETAHUI` | Tidak dapat ditentukan dari bukti yang tersedia. |

Batas disiplin: dukungan **statik** (config + biner + DT) tidak disamakan dengan keberhasilan **runtime**. Tidak ada penyebab layar hitam yang disimpulkan dari gejala layar hitam saja.

---

## 1. Identitas artefak yang diaudit

Dari `manifest.json` rebuild kedua dan `sha256sum` langsung:

| Artefak | SHA-256 | Ukuran | Klasifikasi |
|---|---|---|---|
| `Image.gz` | `0c27c2b296149839348db67516899f27bd0aa68b370094e0e5def1e3f74a966d` | 14.309.052 byte | `TERKONFIRMASI` |
| `dtbs/qcom/sm7150-xiaomi-sweet.dtb` | `d7a8c4bee2addf4a38caa8ecb4aab7c3073773b9b03edc12e4aaddcb82a5899d` | 90.088 byte | `TERKONFIRMASI` |
| `initramfs.cpio.gz` | `75a4631e27813c17d7c992d735268d68ecc5d52e8c940ea625e8d6424a6bc044` | 2.018.681 byte | `TERKONFIRMASI` |
| `boot.img` | `a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf` | 16.424.960 byte | `TERKONFIRMASI` |

Sumber kernel menurut manifest: `https://github.com/sm7150-mainline/linux.git`, ref `v6.13.4`, commit `641573a636580b92a2bb293440d5affb2301e8cb`. Sumber firmware: `firmware-xiaomi-sweet` commit `cdd8f9cc9fb0d7dab478a2469dc6bf0dbc65155e`. Keduanya `TERKONFIRMASI` sebagai isi manifest, bukan sebagai bukti runtime.

---

## 2. Pertanyaan 1 — Dukungan ramoops untuk `sweet` di kernel 6.13.4

### 2.1 Konfigurasi kernel

Baris yang dibaca dari `configs/kernel/sm7150-pmos-6.13.4.config`:

```text
7684:CONFIG_PSTORE=y
7685:CONFIG_PSTORE_DEFAULT_KMSG_BYTES=10240
7686:CONFIG_PSTORE_COMPRESS=y
7687:CONFIG_PSTORE_CONSOLE=y
7688:CONFIG_PSTORE_PMSG=y
7689:# CONFIG_PSTORE_FTRACE is not set
7690:CONFIG_PSTORE_RAM=y
7691:# CONFIG_PSTORE_BLK is not set
```

Fragment UT `configs/kernel/sm7150-ut.fragment` **tidak** menimpa opsi pstore/ramoops; jadi nilai di atas adalah nilai yang dipakai rebuild kedua.

| Temuan | Klasifikasi |
|---|---|
| `CONFIG_PSTORE=y` dan `CONFIG_PSTORE_RAM=y` aktif sebagai built-in. | `TERKONFIRMASI` |
| Frontend `PSTORE_CONSOLE` dan `PSTORE_PMSG` aktif. | `TERKONFIRMASI` |
| `PSTORE_FTRACE` dan `PSTORE_BLK` tidak aktif. | `TERKONFIRMASI` |
| Tidak ada baris dalam fragment UT yang mengubah opsi ramoops; nilai dari konfigurasi referensi tetap dipakai. | `TERKONFIRMASI` |

### 2.2 Bukti di biner kernel

`gzip -dc Image.gz | strings` menghasilkan, antara lain:

```text
fs/pstore/ram.c
fs/pstore/ram_core.c
ramoops_parse_dt
ramoops: using 0x%lx@0x%llx, ecc: %d/%d
ramoops: attached %s 0x%zx@0x%llx: %zu header, %zu data, %zu ecc (%d/%d)
pstore: Registered %s as persistent store backend
pstore: backend (%s) writing error (%d)
```

Tidak ditemukan path sumber atau simbol driver ramoops spesifik Qualcomm (misalnya `qcom_ramoops.c` atau `msm_reserve_ramoops_memory`) dalam biner yang diperiksa.

| Temuan | Klasifikasi |
|---|---|
| Driver pstore/ramoops generik (`fs/pstore/ram.c`, `ram_core.c`) terkompilasi di `Image.gz`. | `TERKONFIRMASI` |
| Dukungan parser Device Tree ramoops (`ramoops_parse_dt`) hadir di biner. | `TERKONFIRMASI` |
| Driver ramoops spesifik Qualcomm/downstream hadir di biner ini. | `BELUM DIKETAHUI`; tidak ditemukan jejaknya pada pemeriksaan string. |
| Frontend pstore akan menulis entri `dmesg-ramoops-*`/`console-ramoops-*`/`pmsg-ramoops-*` saat runtime. | `BELUM DIKETAHUI` |

### 2.3 Bukti di DTB `sweet`

Dekompilasi `sm7150-xiaomi-sweet.dtb` menunjukkan node di dalam `reserved-memory`:

```dts
ramoops@9d800000 {
    compatible = "ramoops";
    reg = <0x00 0x9d800000 0x00 0x400000>;
    record-size = <0x80000>;
    pmsg-size = <0x200000>;
    console-size = <0x100000>;
};
```

Kontekstinya:

```dts
reserved-memory {
    #address-cells = <0x02>;
    #size-cells = <0x02>;
    ranges;
    ...
};
```

Pemeriksaan aritmetika statik: `0x80000 + 0x200000 + 0x100000 = 0x380000`, masih di bawah `reg` size `0x400000`. Node tetangga `dfps-data@9d700000` memakai `0x9d700000..0x9d800000`, sehingga tidak tumpang tindih dengan region ramoops.

String `ramoops@9d800000` juga muncul di `strings boot.img`, sehingga DTB yang tertanam di `boot.img` mengandung node ini — bukan hanya file DTB lepas di direktori artefak.

| Temuan | Klasifikasi |
|---|---|
| DTB UT memiliki node `ramoops@9d800000` dengan `compatible = "ramoops"`. | `TERKONFIRMASI` |
| Ukuran region 4 MiB dengan alamat 64-bit sesuai format `#address-cells = 2`, `#size-cells = 2`. | `TERKONFIRMASI` |
| `record-size`, `pmsg-size`, dan `console-size` valid secara aritmetika terhadap `reg`. | `TERKONFIRMASI` |
| Node ramoops ikut tertanam di `boot.img` rebuild kedua. | `TERKONFIRMASI` |
| Region `0x9d800000` benar-benar dipreservasi bootloader/XBL saat boot UT. | `BELUM DIKETAHUI` |
| Driver `fs/pstore/ram.c` berhasil probe dan mendaftar pada boot UT. | `BELUM DIKETAHUI` |

### 2.4 Perbandingan dengan jalur downstream MIUI

Dari `dmesg` MIUI aktif (4.14.357-SUperRyzeNS):

```text
ramoops: msm_reserve_ramoops_memory addr=b0000000,size=400000
OF: reserved mem: initialized node ramoops@b0000000, compatible id removed-dma-pool
ramoops: attached 0x400000@0xb0000000, ecc: 0/0
ramoops b0000000.ramoops: failed to request dump mem region (0x200000@0xb0000000): -12
ramoops: probe of b0000000.ramoops failed with error -12
```

Cmdline MIUI memuat `ramoops_memreserve=4M`.

| Aspek | MIUI 4.14 downstream | UT 6.13.4 mainline | Klasifikasi |
|---|---|---|---|
| Alamat region | `0xb0000000` | `0x9d800000` | `TERKONFIRMASI` |
| Mekanisme reservasi | `msm_reserve_ramoops_memory`, `removed-dma-pool` | node DT `compatible = "ramoops"` | `TERKONFIRMASI` |
| Ukuran region | `0x400000` | `0x400000` | `TERKONFIRMASI` |
| Probe ramoops downstream dengan error `-12` pada boot MIUI saat ini | Ya | Tidak dapat disimpulkan | `TERKONFIRMASI` |
| Kegagalan `-12` MIUI juga terjadi pada boot UT | — | — | `BELUM DIKETAHUI` |

Ini menjawab inti pertanyaan: kernel 6.13.4 **tidak memakai** jalur ramoops Qualcomm-downstream, melainkan jalur **generic DT ramoops** yang dideklarasikan oleh DTB sweet itu sendiri. Keduanya bukan konfigurasi yang identik, tetapi keduanya sama-sama menyediakan "ramoops 4 MiB untuk sweet".

### 2.5 Batas waktu ramoops

`pstore` baru mendaftar sebagai backend setelah inisialisasi driver yang relatif akhir di boot; ia tidak merekam pesan CPU paling awal. Pencatatan paling awal membutuhkan `earlycon` (lihat bagian 3), bukan ramoops.

| Temuan | Klasifikasi |
|---|---|
| Ramoops dapat merekam panic/oops/kernel log setelah backend terdaftar. | `INDIKASI` |
| Ramoops dapat merekam pesan sebelum backend terdaftar. | `BELUM DIKETAHUI`; secara arsitektural tidak diandalkan. |
| Ramoops dapat merekam kegagalan sebelum kernel mencapai tahap driver. | `BELUM DIKETAHUI`; tidak ada bukti kasus ini berhasil. |

### 2.6 Kesimpulan pertanyaan 1

| Pernyataan | Klasifikasi |
|---|---|
| Kernel 6.13.4 memiliki dukungan pstore/ramoops generik yang terkompilasi. | `TERKONFIRMASI` |
| DTB sweet mendeklarasikan region ramoops 4 MiB yang valid secara statik. | `TERKONFIRMASI` |
| Desain ini adalah adaptasi sweet untuk jalur mainline, bukan copy dari driver `msm_reserve_ramoops_memory` MIUI. | `INDIKASI` |
| Ramoops akan menghasilkan file log yang bisa dibaca setelah reboot. | `BELUM DIKETAHUI` |
| Ramoops menerima log dari kegagalan paling awal (sebelum driver pstore aktif). | `BELUM DIKETAHUI` |
| Ramoops menjelaskan mengapa tidak ada log dari percobaan `fastboot boot` sebelumnya. | `BELUM DIKETAHUI` |

---

## 3. Pertanyaan 2 — Output diagnostik via UART GENI `/dev/ttyHS0` (MIUI)

### 3.1 Identitas `/dev/ttyHS0` pada MIUI saat ini

Perintah baca root (tanpa tulis):

```text
crw-rw---- 1 bluetooth net_bt 511, 0 ... /dev/ttyHS0
```

Sysfs:

```text
/sys/class/tty/ttyHS0 -> ../../devices/platform/soc/88c000.qcom,qup_uart/tty/ttyHS0
modalias: of:Nqcom,qup_uartT<NULL>Cqcom,msm-geni-serial-hs
MAJOR=511
MINOR=0
DEVNAME=ttyHS0
```

`dmesg` MIUI:

```text
msm_geni_serial 88c000.qcom,qup_uart: Serial port0 added.FifoSize 64 is_console0
88c000.qcom,qup_uart: ttyHS0 at MMIO 0x88c000 (irq = 118, base_baud = 0) is a MSM
msm_geni_serial_init: Driver initialized
```

Tidak ada `/dev/ttyMSM0` pada MIUI.

| Temuan | Klasifikasi |
|---|---|
| `/dev/ttyHS0` pada MIUI adalah port UART GENI di alamat MMIO `0x88c000`. | `TERKONFIRMASI` |
| Node tersebut dimiliki grup `bluetooth` dan dipakai jalur Bluetooth. | `TERKONFIRMASI` |
| `ttyHS0` adalah satu-satunya node tty serial fisik yang terlihat. | `TERKONFIRMASI` |
| Pin UART `0x88c000` tersedia secara fisik untuk kabel serial eksternal. | `BELUM DIKETAHUI` |

### 3.2 Dukungan driver UART GENI di kernel 6.13.4

Konfigurasi:

```text
2984:CONFIG_SERIAL_EARLYCON=y
3024:CONFIG_SERIAL_QCOM_GENI=y
3025:CONFIG_SERIAL_QCOM_GENI_CONSOLE=y
6560:CONFIG_QCOM_GENI_SE=y
1878:CONFIG_QCOM_SCM=y
1906:CONFIG_OF_EARLY_FLATTREE=y
```

String di `Image.gz`:

```text
drivers/tty/serial/qcom_geni_serial.c
qcom_geni
qcom_geni_console
qcom_geni_se
qcom_geni_serial
qcom_geni_serial_%s%d
ttyHS
ttyMSM
uart_parse_earlycon
earlycon: %s%d at MMIO%s %pa (options '%s')
qcom,geni-debug-uart
qcom,geni-uart
```

| Temuan | Klasifikasi |
|---|---|
| Driver `qcom_geni_serial` built-in di kernel 6.13.4. | `TERKONFIRMASI` |
| Dukungan console untuk GENI (`CONFIG_SERIAL_QCOM_GENI_CONSOLE=y`) aktif. | `TERKONFIRMASI` |
| Infrastruktur earlycon generik dan parser earlycon UART hadir. | `TERKONFIRMASI` |
| Biner menyimpan string `ttyMSM` dan `ttyHS`. | `TERKONFIRMASI` |
| Nama node runtime di UT akan menjadi `ttyMSM*` seperti di MIUI `ttyHS0`. | `INDIKASI` |
| Nomor `ttyMSM` yang dipetakan ke `0x88c000`. | `BELUM DIKETAHUI` |

### 3.3 Node UART di DTB sweet

Alias dan `chosen`:

```dts
aliases {
    bluetooth0 = "/soc@0/geniqup@8c0000/serial@88c000/bluetooth";
    hsuart0    = "/soc@0/geniqup@8c0000/serial@88c000";
    serial0    = "/soc@0/geniqup@ac0000/serial@a88000";
};

chosen {
    stdout-path = "serial0:115200n8";
    bootargs = "earlycon console=ttyMSM0,115200";
    framebuffer@9c000000 { compatible = "simple-framebuffer"; ... };
};
```

Node port:

```dts
serial@88c000 {
    compatible = "qcom,geni-uart";
    reg = <0x00 0x88c000 0x00 0x4000>;
    status = "okay";
    bluetooth { compatible = "qcom,wcn3990-bt"; ... };
};

serial@a88000 {
    compatible = "qcom,geni-debug-uart";
    reg = <0x00 0xa88000 0x00 0x4000>;
    status = "okay";
};
```

| Temuan | Klasifikasi |
|---|---|
| `hsuart0` (alias untuk `ttyHS0` di MIUI) merujuk ke `serial@88c000`. | `TERKONFIRMASI` |
| `stdout-path` UT merujuk ke `serial0`, yaitu `serial@a88000` (`qcom,geni-debug-uart`). | `TERKONFIRMASI` |
| `chosen/bootargs` DTB berisi `earlycon console=ttyMSM0,115200`. | `TERKONFIRMASI` |
| Kedua node UART berstatus `okay` di DTB. | `TERKONFIRMASI` |
| Default earlycon UT memakai `0xa88000`, bukan `0x88c000` / `ttyHS0`. | `TERKONFIRMASI` |
| `console=ttyMSM0` merujuk ke port `0x88c000`. | `BELUM DIKETAHUI`; penomoran port belum diamati saat boot UT. |
| Node `0x88c000` akan diserahkan ke driver Bluetooth sehingga tidak bisa dipakai sebagai console. | `INDIKASI` |

### 3.4 Konflik sumber cmdline: header `boot.img` versus DTB `bootargs`

Header `boot.img` v2 (offset cmdline, 512 byte) terbaca:

```text
console=tty0 rw init=/init root=/dev/ram0 rootwait loop.max_part=0 \
utroot=LABEL=UTROOT:/ubuntu.img \
utroot_fallback=/dev/mmcblk0p1:/ubuntu.img \
utroot_fstype=auto utroot_opts=rw \
androidboot.hardware=qcom androidboot.device=sweet
```

Ini identik dengan `configs/boot/cmdline.txt`. Sementara itu DTB memuat `bootargs = "earlycon console=ttyMSM0,115200"`. Pemeriksaan `strings Image.gz` tidak menemukan literal `earlycon console=ttyMSM0,115200`, sehingga string itu berasal dari DTB, bukan dari kernel bawaan. Konfigurasi kernel juga memuat `CONFIG_CMDLINE=""`, sehingga kernel tidak menyuntik cmdline sendiri.

| Temuan | Klasifikasi |
|---|---|
| Header `boot.img` memuat `console=tty0` dan tidak memuat `earlycon` maupun `ttyMSM0`. | `TERKONFIRMASI` |
| DTB memuat `earlycon console=ttyMSM0,115200`. | `TERKONFIRMASI` |
| Kernel tidak memiliki cmdline bawaan (`CONFIG_CMDLINE=""`). | `TERKONFIRMASI` |
| ABL menggabungkan kedua sumber cmdline tersebut. | `BELUM DIKETAHUI` |
| ABL memakai header cmdline sehingga `earlycon` hilang. | `BELUM DIKETAHUI` |
| ABL memakai DTB `bootargs` sehingga `console=tty0` tidak aktif. | `BELUM DIKETAHUI` |
| Keduanya aktif sekaligus (multi-console). | `BELUM DIKETAHUI` |

Ini adalah titik paling kritis untuk pertanyaan pengguna: secara statik **dua set instruksi console bertentangan**, dan tanpa log ABL/kernel tidak ada cara untuk memilih mana yang sampai ke kernel.

### 3.5 Keterbatasan fisik dan catatan sebelumnya

Dokumen `docs/architecture/STANDALONE_LINUX_ARCHITECTURE.md` mencatat:

```text
UART / console | SoC works, sweet terbatas | DTS v7.2 stdout-path dihapus,
console=null | Serial engine debug dalam mode SPI; jangan mengandalkan UART tanpa patch
```

Catatan itu merujuk ke DTS v7.2 (pmOS nightly), sedangkan artefak UT yang diaudit memakai DTB v6.13.4 yang **masih memiliki** `stdout-path` dan `bootargs`. Jadi peringatan tersebut tidak otomatis berlaku byte-per-byte untuk artefak ini, tetapi tetap merupakan catatan bahwa akses UART sweet tidak bisa diasumsikan.

Pencarian di repo tidak menemukan dokumentasi test point, pinout, pogo, atau adapter UART untuk `sweet`.

| Temuan | Klasifikasi |
|---|---|
| Catatan "sweet terbatas" pada UART ada di dokumentasi arsitektur. | `TERKONFIRMASI` |
| Catatan itu ditulis untuk DTS v7.2, bukan DTB v6.13.4 artefak ini. | `TERKONFIRMASI` |
| Tidak ditemukan dokumentasi test point/pinout UART sweet dalam pencarian repo yang dilakukan. | `TERKONFIRMASI` |
| Pin UART sweet dapat diakses dengan kabel USB-UART tanpa modifikasi hardware. | `BELUM DIKETAHUI` |
| Adapter/kabel USB-UART tersedia di sisi pengguna. | `BELUM DIKETAHUI` |

### 3.6 Apakah pesan bisa muncul "sejak tahap paling awal" dan saat layar mati

Mekanisme yang tersedia:

| Mekanisme | Sumber | Kapan aktif | Klasifikasi |
|---|---|---|---|
| `earlycon` | `chosen/bootargs` + `stdout-path` DTB | Sebelum driver serial penuh, paling awal di kernel | `INDIKASI` |
| `console=ttyMSM0,115200` | `chosen/bootargs` DTB | Setelah driver `qcom_geni_serial` probe | `INDIKASI` |
| `console=tty0` | header `boot.img` | Setelah console framebuffer/VT siap | `TERKONFIRMASI` |
| `pstore/ramoops` | node DT + `CONFIG_PSTORE_RAM` | Setelah backend pstore terdaftar, dibaca boot berikutnya | `INDIKASI` |

DTB juga memiliki `framebuffer@9c000000` bertipe `simple-framebuffer` 1080×2400 `a8r8g8b8`, sehingga ada jalur console tanpa UART yang tidak bergantung pada panel DSI yang rumit — tetapi ini tetap membutuhkan kernel benar-benar boot.

| Pertanyaan | Klasifikasi | Catatan |
|---|---|---|
| Kernel memiliki kode untuk mengirim log ke serial sejak awal. | `TERKONFIRMASI` | `CONFIG_SERIAL_EARLYCON=y`, driver built-in, `earlycon` di `bootargs`. |
| Log earlycon benar-benar mencapai kabel/host saat `fastboot boot`. | `BELUM DIKETAHUI` | Tidak ada transkrip serial, tidak ada bukti kernel start. |
| Output tersedia walau layar mati. | `INDIKASI` | Serial tidak bergantung panel; tetapi tidak ada bukti runtime. |
| Jalur yang dipakai adalah `/dev/ttyHS0` (`0x88c000`). | `BELUM DIKETAHUI` | Default DTB justru menunjuk `0xa88000`. |
| Perubahan cmdline/DTB diperlukan untuk memaksa `0x88c000`. | `INDIKASI` | Belum diuji; audit ini tidak mengubah apa pun. |

---

## 4. Ringkasan jawaban

### Pertanyaan 1: ramoops Qualcomm untuk sweet

| Aspek | Klasifikasi |
|---|---|
| `CONFIG_PSTORE_RAM` + driver generik terkompilasi di 6.13.4. | `TERKONFIRMASI` |
| DTB sweet punya node `ramoops@9d800000` 4 MiB yang valid. | `TERKONFIRMASI` |
| Ini adalah jalur DT generik, bukan driver downstream `msm_reserve_ramoops_memory`. | `INDIKASI` |
| Ramoops menolong mendiagnosis kegagalan sebelum backend pstore terdaftar. | `BELUM DIKETAHUI` |

Jawaban singkat: **statik siap, runtime belum terbukti.** Dukungan yang ada adalah dukungan **pstore/ramoops generik melalui Device Tree**, bukan driver Qualcomm-downstream seperti di MIUI.

### Pertanyaan 2: UART GENI `/dev/ttyHS0`

| Aspek | Klasifikasi |
|---|---|
| Driver GENI + console + earlycon built-in di 6.13.4. | `TERKONFIRMASI` |
| `/dev/ttyHS0` MIUI = UART GENI `0x88c000` (Bluetooth). | `TERKONFIRMASI` |
| DTB UT mengarahkan earlycon/stdout ke `0xa88000`, bukan ke `0x88c000`. | `TERKONFIRMASI` |
| Kedua sumber cmdline dengan nilai console berbeda hadir di artefak: header `console=tty0` dan DTB `earlycon console=ttyMSM0`. | `TERKONFIRMASI` |
| Hasil penggabungan kedua sumber cmdline oleh ABL. | `BELUM DIKETAHUI` |
| Nama node UT akan `ttyMSM*`, bukan `ttyHS0`. | `INDIKASI` |
| Akses fisik pin UART sweet / kabel USB-UART. | `BELUM DIKETAHUI` |
| Serial early log benar-benar keluar saat boot UT. | `BELUM DIKETAHUI` |

Jawaban singkat: **kernel-side siap, tetapi jalur default bukan `/dev/ttyHS0` dan tidak ada bukti output serial pernah keluar.** Jika yang dimaksud adalah "pesan paling awal walau layar mati", mekanismenya adalah `earlycon` pada `0xa88000` sesuai `stdout-path`, bukan `ttyHS0`.

---

## 5. Hubungan dengan audit layar hitam sebelumnya

Temuan ini **tidak mengubah** klasifikasi audit `FASTBOOT_BOOT_BLACK_SCREEN_ANALYSIS.md`:

| Fakta lama | Status setelah audit ini | Klasifikasi |
|---|---|---|
| `/sys/fs/pstore` kosong setelah percobaan | Tetap berlaku; tidak ada bukti ramoops UT pernah menulis | `TERKONFIRMASI` |
| Tidak ada banner kernel 6.13.4 | Tetap berlaku | `TERKONFIRMASI` |
| Penyebab layar hitam | Tetap terbuka | `BELUM DIKETAHUI` |

Kesimpulan penting: ketiadaan log **tidak** bisa dijadikan bukti bahwa kernel tidak pernah start. Sebaliknya, keberadaan `earlycon` di DTB dan driver di kernel **juga bukan** bukti bahwa kernel start — karena cmdline bisa hilang dan tidak ada penerima serial yang terdokumentasi.

---

## 6. Bukti yang dibutuhkan untuk mengubah `BELUM DIKETAHUI`

Tanpa menjalankan tindakan apa pun dalam audit ini, data berikut yang akan mengubah klasifikasi:

1. Transkrip host Fastboot yang menunjukkan apakah perintah `boot` menerima image (`OKAY`/`FAILED`).
2. Log serial dari penerima USB-UART yang terhubung ke pin yang benar, dengan baud 115200.
3. `/proc/cmdline` dari boot UT, untuk mengetahui apakah `earlycon` dan `console=ttyMSM0` benar-benar sampai ke kernel.
4. Isi `/sys/fs/pstore` setelah boot UT yang gagal, jika backend sempat terdaftar.
5. Dokumentasi pinout/test point `sweet` atau bukti fisik bahwa `0xa88000` / `0x88c000` tersedia externally.

Selama kelima hal itu tidak ada, klasifikasi root cause tetap `BELUM DIKETAHUI`.

---

## 7. Penutup

Tidak ada `fastboot`, reboot, flash, `dd`, penulisan partisi/microSD, perubahan konfigurasi, perubahan file sistem, commit, atau push yang dijalankan. Satu-satunya berkas yang dibuat adalah laporan ini. Tidak ada rekomendasi perubahan `boot.img`, cmdline, DTB, `vbmeta`, atau `dtbo` yang dijalankan dalam audit ini.
