# Audit Validasi Hardware Jalur UART GENI Early Console `0xa88000` pada `sweet`

Tanggal audit: 2026-11-29  
Waktu audit: ~15:12–15:40 WIB  
Objek: Xiaomi Redmi Note 10 Pro `sweet` (SM7150), Ubuntu Touch kernel `v6.13.4`  
Artefak UT rujukan: `boot.img` SHA-256 `a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf`  
Repo aktif: `/data/data/com.termux/files/home/ut-sweet-device-push`

> Audit ini **READ-ONLY**. Tidak ada `fastboot`, reboot, flash, `dd`, penulisan partisi/microSD, perubahan source, DTS, konfigurasi, boot image, commit, atau push. Satu-satunya berkas yang dibuat adalah laporan ini. Pemeriksaan MIUI dilakukan dengan membaca `/proc`, `/sys`, dan `dmesg` yang sudah ada.

---

## 0. Definisi klasifikasi

| Klasifikasi | Arti |
|---|---|
| `TERKONFIRMASI` | Didukung langsung oleh berkas konfigurasi, biner, DTB/DTS, source kernel yang dirujuk, atau nilai sistem yang benar-benar dibaca. |
| `INDIKASI` | Didukung oleh data tidak langsung yang konsisten, tetapi bukan bukti akhir runtime. |
| `BELUM DIKETAHUI` | Tidak dapat ditentukan dari bukti yang tersedia. |

Batas disiplin: dukungan statik dan binding driver **tidak** disamakan dengan keberhasilan output serial pada boot UT. Tidak ada penyebab layar hitam yang disimpulkan dari gejala layar hitam saja.

---

## 1. Identitas artefak dan sumber rujukan

| Sumber | Keterangan | Klasifikasi |
|---|---|---|
| `dtbs/qcom/sm7150-xiaomi-sweet.dtb` | DTB yang tertanam di `boot.img` rebuild kedua; SHA-256 `d7a8c4bee2addf4a38caa8ecb4aab7c3073773b9b03edc12e4aaddcb82a5899d`. | `TERKONFIRMASI` |
| `Image.gz` | Kernel UT; SHA-256 `0c27c2b296149839348db67516899f27bd0aa68b370094e0e5def1e3f74a966d`. | `TERKONFIRMASI` |
| `manifest.json` | Repo kernel `sm7150-mainline/linux`, ref `v6.13.4`, commit `641573a636580b92a2bb293440d5affb2301e8cb`. | `TERKONFIRMASI` |
| `configs/kernel/sm7150-pmos-6.13.4.config` | Konfigurasi kernel referensi rebuild. | `TERKONFIRMASI` |
| Source kernel upstream commit `641573a...` | Dipakai untuk memeriksa `qcom_geni_serial.c`, `earlycon.c`, `drivers/of/fdt.c`, binding DT, dan DTS. | `TERKONFIRMASI` |
| MIUI aktif | Kernel `4.14.357-SUperRyzeNS`; `/sys/firmware/devicetree/base` dan `dmesg` dibaca langsung. | `TERKONFIRMASI` |
| Source kernel MIUI lokal | `/data/data/com.termux/files/home/ut-sweet-kernel/kernel-sm7150/.../sdmmagpie-qupv3.dtsi`. | `TERKONFIRMASI` |

---

## 2. DTB Ubuntu Touch: node lengkap `serial@a88000`

### 2.1 Node yang terbaca dari DTB terkompilasi

Dekompilasi `sm7150-xiaomi-sweet.dtb` menunjukkan node berikut di dalam `/soc@0/geniqup@ac0000`:

```dts
serial@a88000 {
    compatible = "qcom,geni-debug-uart";
    reg = <0x00 0xa88000 0x00 0x4000>;
    interrupts = <0x00 0x163 0x04>;
    clocks = <0x03 0x51>;
    clock-names = "se";
    power-domains = <0x35 0x00>;
    operating-points-v2 = <0x3c>;
    interconnects = <0x38 0x02 0x07 0x39 0x21 0x07 0x49 0x01 0x07 0x05 0x0c 0x07>;
    interconnect-names = "qup-core", "qup-config";
    pinctrl-0 = <0x64>;
    pinctrl-names = "default";
    status = "okay";
};
```

Interpretasi phandle:

- `0x03` = `clock-controller@100000` dengan `compatible = "qcom,sm7150-gcc"`.
- `0x35` = power domain.
- `0x3c` = `operating-points-v2`.
- `0x64` = `qup-uart8-default-state`.

Pinctrl `0x64` adalah:

```dts
qup-uart8-default-state {
    tx-pins {
        pins = "gpio44";
        function = "qup12";
        drive-strength = <0x02>;
        bias-disable;
    };
    rx-pins {
        pins = "gpio45";
        function = "qup12";
        drive-strength = <0x02>;
        bias-pull-up;
    };
};
```

| Temuan | Klasifikasi |
|---|---|
| Node `serial@a88000` ada di DTB UT. | `TERKONFIRMASI` |
| `compatible = "qcom,geni-debug-uart"`. | `TERKONFIRMASI` |
| `reg` = MMIO base `0x00a88000`, ukuran `0x4000` dengan `#address-cells = 2`, `#size-cells = 2`. | `TERKONFIRMASI` |
| `status = "okay"`. | `TERKONFIRMASI` |
| `interrupts = <GIC_SPI 355 IRQ_TYPE_LEVEL_HIGH>` karena `0x163` = 355 dan `0x04` = IRQ level-high. | `TERKONFIRMASI` |
| `clocks = <&gcc 0x51>` dan `clock-names = "se"`. | `TERKONFIRMASI` |
| Sumber DTS menamai clock ini `GCC_QUPV3_WRAP1_S2_CLK` untuk `uart8`. | `TERKONFIRMASI` |
| `pinctrl-0` mengarah ke `qup-uart8-default-state`: TX `GPIO44`, RX `GPIO45`, fungsi `qup12`. | `TERKONFIRMASI` |
| Node memiliki `power-domains`, `operating-points-v2`, dan interconnect `qup-core`/`qup-config`. | `TERKONFIRMASI` |
| Tidak ada properti `clock-frequency` atau `current-speed` pada node yang dibaca. | `TERKONFIRMASI` |

### 2.2 Hubungan dengan `/chosen/stdout-path` dan alias

```dts
aliases {
    bluetooth0 = "/soc@0/geniqup@8c0000/serial@88c000/bluetooth";
    hsuart0    = "/soc@0/geniqup@8c0000/serial@88c000";
    serial0    = "/soc@0/geniqup@ac0000/serial@a88000";
};

chosen {
    stdout-path = "serial0:115200n8";
    bootargs = "earlycon console=ttyMSM0,115200";
};
```

Sumber DTS `sm7150-xiaomi-common.dtsi` menuliskan hubungan yang sama:

```dts
aliases {
    hsuart0 = &uart3;
    serial0 = &uart8;
};

chosen {
    stdout-path = "serial0:115200n8";
    bootargs = "earlycon console=ttyMSM0,115200";
};
```

| Temuan | Klasifikasi |
|---|---|
| Alias `serial0` merujuk ke `serial@a88000`. | `TERKONFIRMASI` |
| `stdout-path` merujuk ke `serial0`, sehingga target default early console adalah `0xa88000`. | `TERKONFIRMASI` |
| Opsi `115200n8` ditulis pada `stdout-path`. | `TERKONFIRMASI` |
| `chosen/bootargs` memuat `earlycon console=ttyMSM0,115200`. | `TERKONFIRMASI` |
| Alias `hsuart0` merujuk ke `serial@88c000`, bukan ke `serial@a88000`. | `TERKONFIRMASI` |

### 2.3 Kecukupan properti untuk driver QCOM GENI

Binding upstream `Documentation/devicetree/bindings/serial/qcom,serial-geni-qcom.yaml` untuk `qcom,geni-debug-uart` mensyaratkan:

```yaml
required:
  - compatible
  - clocks
  - clock-names
  - interrupts
  - reg
```

Binding juga mendefinisikan `pinctrl-0`, `pinctrl-1`, `pinctrl-names`, `power-domains`, `operating-points-v2`, `interconnects`, dan `interconnect-names` sebagai properti yang dikenal.

| Properti wajib binding | Nilai di DTB UT | Klasifikasi |
|---|---|---|
| `compatible` | `qcom,geni-debug-uart` | `TERKONFIRMASI` |
| `clocks` | hadir, satu entri | `TERKONFIRMASI` |
| `clock-names` | `se` | `TERKONFIRMASI` |
| `interrupts` | hadir | `TERKONFIRMASI` |
| `reg` | hadir | `TERKONFIRMASI` |

| Temuan | Klasifikasi |
|---|---|
| Semua properti wajib binding hadir pada `serial@a88000`. | `TERKONFIRMASI` |
| `clock-names = "se"` sesuai dengan nama clock yang diminta driver normal `devm_clk_get(..., "se")`. | `TERKONFIRMASI` |
| Probe driver normal berhasil pada boot UT. | `BELUM DIKETAHUI` |
| Earlycon berhasil inisialisasi pada boot UT. | `BELUM DIKETAHUI` |

Catatan penting: earlycon **tidak** memakai jalur probe normal. Ia hanya memakai node `stdout-path`, menerjemahkan `reg`, memetakan MMIO, lalu memanggil setup driver earlycon. Karena itu, clock/pinctrl/IRQ/interconnect tidak diminta oleh earlycon, tetapi kondisi hardware harus sudah siap dari bootloader. Kesiapan bootloader tersebut `BELUM DIKETAHUI`.

---

## 3. Device Tree stock MIUI dan referensi kernel sweet

### 3.1 Bukti runtime MIUI saat ini

Dari `/sys/firmware/devicetree/base` pada MIUI aktif:

| Properti | `0x88c000` | `0xa88000` | Klasifikasi |
|---|---|---|---|
| Path DT | `soc/qcom,qup_uart@0x88c000` | `soc/qcom,qup_uart@0xa88000` | `TERKONFIRMASI` |
| `compatible` | `qcom,msm-geni-serial-hs` | `qcom,msm-geni-console` | `TERKONFIRMASI` |
| `status` | `ok` | `disabled` | `TERKONFIRMASI` |
| `reg` | `0x0088c000`, size `0x4000` | `0x00a88000`, size `0x4000` | `TERKONFIRMASI` |
| `clock-names` | `se-clk m-ahb s-ahb` | `se-clk m-ahb s-ahb` | `TERKONFIRMASI` |
| `pinctrl-names` | `default sleep` | `default sleep` | `TERKONFIRMASI` |
| `pinctrl-0` | phandle `0x170`, `0x171`, `0x172` | phandle `0x17f` | `TERKONFIRMASI` |
| Alias DT | `hsuart0` | `serial0` | `TERKONFIRMASI` |

Dekode pinctrl runtime MIUI:

- `0x170` = `qupv3_se3_ctsrx`: `function = "qup03"`, pins `GPIO38`, `GPIO41`.
- `0x171` = `qupv3_se3_rts`: `function = "qup03"`, pin `GPIO39`.
- `0x172` = `qupv3_se3_tx`: `function = "qup03"`, pin `GPIO40`.
- `0x17f` = `qupv3_se8_2uart_active`: `function = "qup12"`, pins `GPIO44`, `GPIO45`.

| Temuan | Klasifikasi |
|---|---|
| MIUI mengaktifkan HS UART `0x88c000` dan mematikan debug console `0xa88000`. | `TERKONFIRMASI` |
| MIUI memakai pin `GPIO38/39/40/41` fungsi `qup03` untuk HS UART `0x88c000`. | `TERKONFIRMASI` |
| MIUI menyediakan state pin debug `GPIO44/45` fungsi `qup12`, meskipun node `0xa88000` berstatus disabled. | `TERKONFIRMASI` |
| UT mewarisi pin `GPIO44/45` fungsi `qup12` untuk node `0xa88000`. | `TERKONFIRMASI` |

### 3.2 Source kernel MIUI lokal

`sdmmagpie-qupv3.dtsi` lokal menulis:

```dts
/*HS UART*/
qupv3_se3_4uart: qcom,qup_uart@0x88c000 {
    compatible = "qcom,msm-geni-serial-hs";
    reg = <0x88c000 0x4000>;
    clock-names = "se-clk", "m-ahb", "s-ahb";
    pinctrl-0 = <&qupv3_se3_ctsrx>, <&qupv3_se3_rts>, <&qupv3_se3_tx>;
    status = "disabled";
};

/* Debug UART Instance for CDP/MTP/RUMI platform */
qupv3_se8_2uart: qcom,qup_uart@0xa88000 {
    compatible = "qcom,msm-geni-console";
    reg = <0xa88000 0x4000>;
    clock-names = "se-clk", "m-ahb", "s-ahb";
    pinctrl-0 = <&qupv3_se8_2uart_active>;
    pinctrl-1 = <&qupv3_se8_2uart_sleep>;
    interrupts = <GIC_SPI 355 0>;
    status = "disabled";
};
```

| Temuan | Klasifikasi |
|---|---|
| Source MIUI lokal secara eksplisit menyebut `0xa88000` sebagai “Debug UART Instance for CDP/MTP/RUMI platform”. | `TERKONFIRMASI` |
| Source MIUI lokal memakai `qcom,msm-geni-console` untuk `0xa88000`, bukan `qcom,msm-geni-serial-hs`. | `TERKONFIRMASI` |
| Status default kedua node di source adalah `disabled`; status final di runtime MIUI adalah `ok` untuk `0x88c000` dan `disabled` untuk `0xa88000`. | `TERKONFIRMASI` |
| `0xa88000` pada MIUI retail pasti tersambung ke header/kabel serial eksternal. | `BELUM DIKETAHUI` |
| `0xa88000` pada UT pasti tersambung ke header/kabel serial eksternal. | `BELUM DIKETAHUI` |

### 3.3 Perbandingan langsung dua jalur

| Aspek | `0x88c000` | `0xa88000` | Klasifikasi |
|---|---|---|---|
| Peran di MIUI | HS UART, `/dev/ttyHS0`, Bluetooth | Debug console, runtime disabled | `TERKONFIRMASI` |
| Compatible MIUI | `qcom,msm-geni-serial-hs` | `qcom,msm-geni-console` | `TERKONFIRMASI` |
| Compatible UT | `qcom,geni-uart` | `qcom,geni-debug-uart` | `TERKONFIRMASI` |
| Alias UT | `hsuart0` | `serial0` | `TERKONFIRMASI` |
| Anak Bluetooth UT | ada pada `serial@88c000` | tidak ada | `TERKONFIRMASI` |
| Status UT | `okay` | `okay` | `TERKONFIRMASI` |
| `dmesg` MIUI | `ttyHS0 at MMIO 0x88c000`, `is_console0` | tidak ada baris aktif untuk `0xa88000` | `TERKONFIRMASI` |
| Nama device UT saat runtime | diharapkan `ttyHS*` | diharapkan `ttyMSM*` | `INDIKASI` |

**Pemisahan identitas:** `/dev/ttyHS0` pada MIUI dan UART debug UT **bukan perangkat yang sama**. `ttyHS0` MIUI berada di `0x88c000`. UART debug UT berada di `0xa88000`. UT juga memiliki node `serial@88c000` tersendiri dengan anak Bluetooth, sehingga jalur HS dan jalur debug tetap terpisah di DTB UT.

---

## 4. Kernel 6.13.4: binding earlycon, alamat MMIO, dan `console=ttyMSM0`

### 4.1 Binding earlycon untuk `qcom,geni-debug-uart`

Source `drivers/tty/serial/qcom_geni_serial.c` commit `641573a...`:

```c
static int __init qcom_geni_serial_earlycon_setup(struct earlycon_device *dev,
                                                  const char *opt)
{
    struct uart_port *uport = &dev->port;
    ...
    if (!uport->membase)
        return -EINVAL;
    ...
    se.base = uport->membase;
    if (geni_se_read_proto(&se) != GENI_SE_UART)
        return -ENXIO;
    ...
    tx_trans_cfg = UART_CTS_MASK;
    bits_per_char = BITS_PER_BYTE;
    ...
    writel(bits_per_char, uport->membase + SE_UART_TX_WORD_LEN);
    ...
    dev->con->write = qcom_geni_serial_earlycon_write;
    dev->con->setup = NULL;
    return 0;
}
OF_EARLYCON_DECLARE(qcom_geni, "qcom,geni-debug-uart",
                    qcom_geni_serial_earlycon_setup);
```

Source `drivers/of/fdt.c` commit yang sama menunjukkan cara earlycon memilih node:

```c
p = fdt_getprop(fdt, offset, "stdout-path", &l);
...
q = strchrnul(p, ':');
if (*q != '\0')
    options = q + 1;
l = q - p;
offset = fdt_path_offset_namelen(fdt, p, l);
...
if (fdt_node_check_compatible(fdt, offset, match->compatible))
    continue;
ret = of_setup_earlycon(match, offset, options);
```

`of_setup_earlycon()` dalam `drivers/tty/serial/earlycon.c` menggunakan:

```c
port->iotype = UPIO_MEM;
addr = of_flat_dt_translate_address(node);
port->mapbase = addr;
port->membase = earlycon_map(port->mapbase, SZ_4K);
```

| Temuan | Klasifikasi |
|---|---|
| Driver mendaftarkan earlycon untuk compatible `qcom,geni-debug-uart`. | `TERKONFIRMASI` |
| `stdout-path = "serial0:115200n8"` akan diterjemahkan ke node `serial@a88000` oleh OF earlycon. | `TERKONFIRMASI` |
| Alamat MMIO earlycon berasal dari `reg` node tersebut, yaitu `0xa88000`, bukan dari `0x88c000`. | `TERKONFIRMASI` |
| Opsi `115200n8` dari `stdout-path` diteruskan sebagai `opt`, tetapi setup qcom geni mengabaikan `opt` dan memakai 8 bit, tanpa paritas, tanpa flow control. | `TERKONFIRMASI` |
| `clock-frequency` bukan properti wajib binding; earlycon core hanya membacanya bila ada. | `TERKONFIRMASI` |
| Earlycon memetakan 4 KiB MMIO dan memeriksa bahwa engine berada dalam mode UART melalui `geni_se_read_proto()`. | `TERKONFIRMASI` |
| Pemeriksaan `GENI_SE_UART` lolos pada boot UT. | `BELUM DIKETAHUI` |
| Earlycon benar-benar menulis karakter ke pin pada boot UT. | `BELUM DIKETAHUI` |

Konsekuensi teknis: bila bootloader meninggalkan GENI SE `0xa88000` dalam mode SPI, clock tidak hidup, atau pinmux tidak sesuai, setup earlycon dapat gagal sebelum pesan pertama keluar. Itu **bukan** kesimpulan bahwa kondisi tersebut terjadi; hanya batas yang belum teruji.

### 4.2 Dukungan console normal dan penomoran `ttyMSM0`

Source yang sama:

```c
static struct console cons_ops = {
    .name = "ttyMSM",
    ...
};

static struct uart_driver qcom_geni_console_driver = {
    .driver_name = "qcom_geni_console",
    .dev_name = "ttyMSM",
    .nr = GENI_UART_CONS_PORTS,
    .cons = &cons_ops,
};

static struct uart_driver qcom_geni_uart_driver = {
    .driver_name = "qcom_geni_uart",
    .dev_name = "ttyHS",
    .nr = GENI_UART_PORTS,
};
```

Konstanta dan tabel pencocokan:

```c
#define GENI_UART_CONS_PORTS 1
#define GENI_UART_PORTS 3

static const struct of_device_id qcom_geni_serial_match_table[] = {
    { .compatible = "qcom,geni-debug-uart", .data = &qcom_geni_console_data },
    { .compatible = "qcom,geni-uart", .data = &qcom_geni_uart_data },
    {}
};
```

| Temuan | Klasifikasi |
|---|---|
| Driver console normal memakai nama `ttyMSM`. | `TERKONFIRMASI` |
| Driver HS UART normal memakai nama `ttyHS`. | `TERKONFIRMASI` |
| `qcom,geni-debug-uart` dipetakan ke driver console; `qcom,geni-uart` dipetakan ke driver HS UART. | `TERKONFIRMASI` |
| Jumlah port console GENI adalah 1, sehingga port debug pertama secara statik sesuai `ttyMSM0`. | `TERKONFIRMASI` |
| DTB UT hanya memiliki satu node `qcom,geni-debug-uart`, yaitu `serial@a88000`. | `TERKONFIRMASI` |
| `console=ttyMSM0` pada boot UT akan merujuk ke `0xa88000`. | `INDIKASI` |
| Node `ttyMSM0` benar-benar muncul dan menjadi console saat boot UT. | `BELUM DIKETAHUI` |
| Nomor `ttyHS` yang dipakai `0x88c000` pada UT. | `BELUM DIKETAHUI` |

### 4.3 Pembedaan earlycon dan console normal

| Aspek | Earlycon | Console normal |
|---|---|---|
| Sumber | `earlycon` tanpa argumen dari `bootargs` + `stdout-path` DTB | `console=ttyMSM0,115200` |
| Waktu aktif | `early_param`, sebelum driver serial penuh | setelah `uart_register_driver()` dan probe |
| Sumber alamat | `reg` node `stdout-path` | resource MMIO node yang di-probe |
| IRQ/DMA/clock Linux | tidak dipakai earlycon | dipakai driver normal |
| Nama yang terlihat | `bootconsole [qcom_geni0]` atau serupa, bukan `/dev/ttyMSM0` | `console [ttyMSM0]` / `/dev/ttyMSM0` |
| Klasifikasi mekanisme | `TERKONFIRMASI` | `TERKONFIRMASI` |
| Klasifikasi keberhasilan di boot UT | `BELUM DIKETAHUI` | `BELUM DIKETAHUI` |

Konfigurasi kernel mendukung keduanya:

```text
CONFIG_OF_EARLY_FLATTREE=y
CONFIG_SERIAL_EARLYCON=y
CONFIG_SERIAL_QCOM_GENI=y
CONFIG_SERIAL_QCOM_GENI_CONSOLE=y
```

| Temuan | Klasifikasi |
|---|---|
| Infrastruktur earlycon DT aktif. | `TERKONFIRMASI` |
| Driver GENI dan console GENI built-in. | `TERKONFIRMASI` |
| `CONFIG_ACPI` tidak aktif, sehingga `earlycon` tanpa argumen memakai jalur DT `stdout-path` saat diproses. | `TERKONFIRMASI` |
| Urutan akhir antara bootconsole earlycon dan console `ttyMSM0` pada boot UT. | `BELUM DIKETAHUI` |

---

## 5. Boot arguments: tiga lapisan yang berbeda

### 5.1 Apa yang terdapat di artefak

| Lapisan | Nilai yang dibaca | Klasifikasi |
|---|---|---|
| Header `boot.img` v2 | `console=tty0 rw init=/init root=/dev/ram0 rootwait loop.max_part=0 utroot=LABEL=UTROOT:/ubuntu.img utroot_fallback=/dev/mmcblk0p1:/ubuntu.img utroot_fstype=auto utroot_opts=rw androidboot.hardware=qcom androidboot.device=sweet` | `TERKONFIRMASI` |
| DTB `/chosen/bootargs` | `earlycon console=ttyMSM0,115200` | `TERKONFIRMASI` |
| Kernel built-in `CONFIG_CMDLINE` | `""` | `TERKONFIRMASI` |
| `/proc/cmdline` dari boot UT | tidak tersedia | `BELUM DIKETAHUI` |

Header `boot.img` identik dengan `configs/boot/cmdline.txt`. Tidak ada `earlycon` dan tidak ada `ttyMSM0` di header. Sebaliknya, DTB memuat keduanya.

### 5.2 Apa yang dilakukan bootloader secara umum

Dokumentasi kernel v6.13 untuk `earlycon` menyatakan:

> When used with no options, the early console is determined by `stdout-path` property in device tree's chosen node or the ACPI SPCR table if supported by the platform.

Source generik Qualcomm menunjukkan dua perilaku yang berbeda:

1. EDK2/ABL generik `UpdateCmdLine()` menjadikan cmdline header boot image sebagai `CmdLine` awal, lalu menambahkan informasi bootloader, lalu `UpdateDeviceTree()` menulisnya ke `/chosen/bootargs` dengan `fdt_appendprop_string`.
2. LK generik `update_device_tree()` menulis cmdline akhir ke `/chosen/bootargs` dengan `fdt_setprop_string`, sehingga menggantikan nilai lama.

| Temuan | Klasifikasi |
|---|---|
| Documentation kernel menyatakan `earlycon` tanpa opsi memakai `stdout-path` DT. | `TERKONFIRMASI` |
| Source ABL EDK2 generik mengambil cmdline dari header boot image sebagai dasar. | `TERKONFIRMASI` |
| Source ABL EDK2 generik menambahkan cmdline akhir ke `/chosen/bootargs` dengan `fdt_appendprop_string`. | `TERKONFIRMASI` |
| Source LK generik menimpa `/chosen/bootargs` dengan `fdt_setprop_string`. | `TERKONFIRMASI` |
| Sumber bootloader generik tersebut adalah sumber `sweet` yang terverifikasi. | `BELUM DIKETAHUI` |
| Bootloader `sweet` melakukan append, overwrite, atau mewariskan DTB `bootargs` apa adanya saat `fastboot boot` UT. | `BELUM DIKETAHUI` |
| Kernel UT akhirnya menerima `earlycon`, `console=ttyMSM0`, `console=tty0`, kombinasi, atau tidak ada sama sekali. | `BELUM DIKETAHUI` |

### 5.3 Bukti runtime MIUI yang tersedia

Pada boot MIUI saat ini:

- `/sys/firmware/devicetree/base/chosen/bootargs` berisi cmdline yang sudah dimodifikasi bootloader.
- `/proc/cmdline` berisi tiga parameter awal tambahan: `quiet cgroup_disable=pressure ramoops_memreserve=4M`, yang tidak ada di FDT `bootargs` yang terbaca.
- `dmesg` MIUI mencatat `88c000.qcom,qup_uart: ttyHS0 at MMIO 0x88c000 ... is a MSM`.
- Tidak ada `/dev/ttyMSM0` pada MIUI.

| Temuan | Klasifikasi |
|---|---|
| Cmdline final kernel MIUI tidak identik byte-per-byte dengan FDT `bootargs` MIUI saat ini. | `TERKONFIRMASI` |
| Perilaku ini membuktikan bahwa lapisan bootloader/kernel dapat menghasilkan cmdline akhir yang berbeda dari DTB statik. | `TERKONFIRMASI` |
| Mekanisme tepat yang menambahkan tiga parameter tersebut. | `BELUM DIKETAHUI` |
| Perilaku MIUI ini berlaku identik untuk `fastboot boot` UT. | `BELUM DIKETAHUI` |

---

## 6. Kesimpulan

### 6.1 Apakah `0xa88000` benar-benar jalur debug UART yang valid?

| Pertanyaan | Jawaban | Klasifikasi |
|---|---|---|
| Valid sebagai node DT UART GENI debug. | Ya: `qcom,geni-debug-uart`, `status = "okay"`, alamat `0xa88000`, properti wajib lengkap. | `TERKONFIRMASI` |
| Sesuai dengan earlycon binding kernel 6.13.4. | Ya: compatible dan `stdout-path` cocok dengan `OF_EARLYCON_DECLARE`. | `TERKONFIRMASI` |
| Bukan perangkat yang sama dengan `/dev/ttyHS0` MIUI. | Ya: `ttyHS0` MIUI ada di `0x88c000`; debug UT ada di `0xa88000`. | `TERKONFIRMASI` |
| Benar-benar jalur debug pada desain platform. | Ya menurut label source MIUI dan compatible UT; MIUI retail sendiri menonaktifkannya. | `TERKONFIRMASI` |
| Pin `GPIO44/45` tersedia secara fisik untuk kabel serial pada `sweet`. | Tidak dapat dipastikan dari bukti yang ada. | `BELUM DIKETAHUI` |
| Earlycon `0xa88000` menghasilkan output saat boot UT. | Tidak dapat dipastikan; belum ada tangkapan serial. | `BELUM DIKETAHUI` |

### 6.2 Apakah `console=ttyMSM0` sesuai driver dan nomor port?

| Pertanyaan | Jawaban | Klasifikasi |
|---|---|---|
| Nama `ttyMSM` dipakai driver console GENI. | Ya. | `TERKONFIRMASI` |
| `qcom,geni-debug-uart` dipetakan ke driver console, bukan HS UART. | Ya. | `TERKONFIRMASI` |
| Jumlah port console GENI = 1. | Ya. | `TERKONFIRMASI` |
| `ttyMSM0` secara statik sesuai `serial@a88000`. | Ya sebagai pemetaan yang diharapkan. | `INDIKASI` |
| `ttyMSM0` benar-benar muncul saat boot UT. | Belum ada bukti. | `BELUM DIKETAHUI` |

### 6.3 Apakah `0xa88000` layak dijadikan jalur observasi boot berikutnya?

| Aspek penilaian | Klasifikasi |
|---|---|
| Kesiapan struktural DTB + binding driver + `stdout-path`. | `TERKONFIRMASI` |
| Jalur ini lebih tepat daripada `/dev/ttyHS0` untuk early console UT. | `TERKONFIRMASI` |
| Rekomendasi menjadikannya kandidat utama observasi jika ada penerima serial yang benar. | `INDIKASI` |
| Jaminan bahwa output serial akan muncul. | `BELUM DIKETAHUI` |

**Putusan audit:** `0xa88000` **layak sebagai kandidat utama jalur observasi early console**, bukan karena sudah terbukti berhasil, tetapi karena DTB, alias, `stdout-path`, binding driver, dan struktur driver semuanya menunjuk ke jalur itu. `/dev/ttyHS0` (`0x88c000`) tidak boleh disamakan dengan jalur ini dan bukan target default earlycon UT.

Risiko terbesar bukan pada binding driver, melainkan pada dua hal yang belum terbukti: apakah cmdline `earlycon` sampai ke kernel, dan apakah pin/clock UART memang siap dipakai sejak tahap paling awal.

### 6.4 Hubungan dengan audit layar hitam sebelumnya

| Temuan lama | Status setelah audit ini | Klasifikasi |
|---|---|---|
| Tidak ada log kernel 6.13.4 dari percobaan sebelumnya. | Tetap berlaku. | `TERKONFIRMASI` |
| `/sys/fs/pstore` kosong setelah percobaan sebelumnya. | Tetap berlaku. | `TERKONFIRMASI` |
| Penyebab layar hitam. | Masih terbuka; audit ini tidak menambahkan bukti sebab-akibat. | `BELUM DIKETAHUI` |

Keberadaan jalur earlycon yang valid **tidak** membuktikan kernel 6.13.4 pernah start. Sebaliknya, ketiadaan log juga tidak dapat dipakai sebagai bukti bahwa kernel tidak start sebelum ada penerima serial dan `/proc/cmdline` UT.

---

## 7. Bukti tambahan yang dibutuhkan

Tanpa melakukan tindakan apa pun dalam audit ini, data berikut yang akan mengubah klasifikasi `BELUM DIKETAHUI`:

| Bukti | Pertanyaan yang dijawab | Klasifikasi saat ini |
|---|---|---|
| `/proc/cmdline` dari boot UT | Apakah `earlycon`, `console=ttyMSM0`, dan/atau `console=tty0` sampai ke kernel. | `BELUM DIKETAHUI` |
| Tangkapan serial 115200 pada pin `GPIO44`/`GPIO45` | Apakah earlycon/console `0xa88000` benar-benar mengeluarkan log. | `BELUM DIKETAHUI` |
| `dmesg` UT dengan baris `qcom_geni`, `ttyMSM`, atau `bootconsole` | Apakah probe normal dan earlycon berhasil. | `BELUM DIKETAHUI` |
| Skema/test point `sweet` atau bukti fisik akses `GPIO44`/`GPIO45` | Apakah jalur ini dapat disambung tanpa modifikasi hardware. | `BELUM DIKETAHUI` |
| Log host Fastboot dari percobaan `fastboot boot` | Apakah image diterima bootloader. | `BELUM DIKETAHUI` |
| Source/bootloader `sweet` yang terverifikasi | Apakah ABL meng-append atau menimpa DTB `bootargs`. | `BELUM DIKETAHUI` |

---

## 8. Penutup

Tidak ada `fastboot`, reboot, flash, `dd`, penulisan partisi/microSD, perubahan source, DTS, konfigurasi, boot image, commit, atau push yang dijalankan. Satu-satunya berkas yang dibuat adalah laporan ini. Tidak ada rekomendasi yang dijalankan untuk mengubah `boot.img`, cmdline, DTB, `vbmeta`, atau `dtbo`.

Ringkasan satu kalimat: **jalur `0xa88000` valid secara DT dan driver untuk early console 6.13.4, tetapi keberhasilan output serialnya masih `BELUM DIKETAHUI` sampai ada `/proc/cmdline` UT dan tangkapan serial nyata.**
