# AUDIT READ-ONLY: U-BOOT TAUCHGANG → EFI KERNEL → UBUNTU ROOTFS (SWEET)

Tanggal: 2026-11-29

## Ruang lingkup dan batasan

Audit ini hanya membaca metadata GitHub, halaman/raw source, dan konfigurasi sumber. Tidak ada build, download asset image, flash, reboot, fastboot, `dd`, penulisan partisi, commit/push, atau perubahan source/config/DTS/initramfs/rootfs/artefak UT.

Laporan `PMOS_SWEET_BASELINE_MIGRATION.md` kini tersedia di repo. Artefak UT yang sebelumnya hanya menjadi input pengguna telah dibaca langsung di [`UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md`](UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md); laporan ini tetap berdiri sendiri untuk source/config U-Boot dan kernel v7.2.

Commit yang dipakai sebagai acuan:

| Komponen | Commit/version | Bukti |
|---|---|---|
| Linux | `v6.13.4` = `641573a636580b92a2bb293440d5affb2301e8cb` | [ref/tags/v6.13.4](https://api.github.com/repos/sm7150-mainline/linux/git/ref/tags/v6.13.4) |
| Linux | HEAD `v7.2` = `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` | [commit](https://github.com/sm7150-mainline/linux/commit/fd78d17954a86ea6ceb0c535e618ea129e09f8dd) |
| U-Boot | `tauchgang` = `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd` | [commit](https://github.com/sm7150-mainline/u-boot/commit/f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd) |
| U-Boot release | `2025-12-02`, asset `u-boot-sm7150-xiaomi-sweet.img` | [release](https://github.com/sm7150-mainline/u-boot/releases/tag/2025-12-02) |

Ringkasan status: arsitektur tidak bertabrakan (AArch64 di semua sisi), tetapi banyak keputusan bergantung pada `.config` hasil build, isi ESP, dan perilaku runtime yang **tidak dibaca/diuji**. Isi initramfs/rootfs kini telah dibaca di [`UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md`](UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md). Karena itu status akhir ada di bagian keputusan.

---

## TERKONFIRMASI

### A. U-Boot dan EFI Boot Manager

#### A.1 Bagaimana `bootefi bootmgr` mencari EFI System Partition (ESP)

Fakta source code yang terbaca:

1. `bootmgr` tidak mulai dengan “scan semua partisi lalu pilih ESP”. Ia mencari variabel UEFI `BootNext`/`BootOrder` dan entri `Boot####`:

   [`lib/efi_loader/efi_bootmgr.c#L50-L60`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_bootmgr.c#L50-L60)

   ```c
   51:  * bootmgr implements the logic of trying to find a payload to boot
   52:  * based on the BootOrder + BootXXXX variables, and then loading it.
   ```

   [`lib/efi_loader/efi_bootmgr.c#L753-L824`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_bootmgr.c#L753-L824)

   ```c
   754:  * efi_bootmgr_load() - try to load from BootNext or BootOrder
   774:  /* BootNext */
   776:  ret = efi_get_variable_int(u"BootNext", ...
   804:  /* BootOrder */
   805:  bootorder = efi_get_var(u"BootOrder", &efi_global_variable_guid, &size);
   806:  if (!bootorder) {
   807:      log_info("BootOrder not defined\n");
   808:      ret = EFI_NOT_FOUND;
   ```

2. Jika penyimpanan variabel non-volatile memakai file, `BootOrder`/`Boot####` dibaca dari `/ubootefi.var` pada ESP:

   [`lib/efi_loader/efi_var_file.c#L53-L84`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_var_file.c#L53-L84)

   ```c
   56:  * File ubootefi.var is created on the EFI system partion.
   74:  ret = efi_set_blk_dev_to_system_partition();
   84:  r = fs_write(EFI_VAR_FILE_NAME, map_to_sysmem(buf), 0, len, &actlen);
   ```

   [`lib/efi_loader/efi_var_file.c#L143-L174`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_var_file.c#L143-L174)

   ```c
   145:  * File ubootefi.var is read from the EFI system partitions ...
   170:  ret = efi_set_blk_dev_to_system_partition();
   173:  r = fs_read(EFI_VAR_FILE_NAME, map_to_sysmem(buf), 0, EFI_VAR_BUF_SIZE, &len);
   ```

   Pengaktifan mekanisme ini bergantung pada `CONFIG_EFI_VARIABLE_FILE_STORE`; Kconfig-nya dependen pada `FAT_WRITE`:

   [`lib/efi_loader/Kconfig#L113-L124`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/Kconfig#L113-L124)

3. ESP dikenali dari metadata partisi. GPT memakai GUID sistem EFI; MBR memakai flag bootable ESP. U-Boot menyimpan ESP pertama yang ditemukan:

   [`lib/efi_loader/efi_disk.c#L463-L494`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_disk.c#L463-L494)

   ```c
   465:  case PART_TYPE_EFI:
   466:      info->type = PARTITION_TYPE_GPT;
   ...
   476:  case PART_TYPE_DOS:
   477:      info->type = PARTITION_TYPE_MBR;
   ...
   491:  if (part_info->bootable & PART_EFI_SYSTEM_PARTITION) {
   492:      esp_guid = &efi_system_partition_guid;
   493:      info->system = 1;
   ```

   [`lib/efi_loader/efi_disk.c#L568-L578`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_disk.c#L568-L578)

   ```c
   568:  /* Store first EFI system partition */
   569:  if (part && efi_system_partition.uclass_id == UCLASS_INVALID) {
   571:      if (part_info &&
   572:          part_info->bootable & PART_EFI_SYSTEM_PARTITION) {
   572:          efi_system_partition.uclass_id = desc->uclass_id;
   573:          efi_system_partition.devnum = desc->devnum;
   574:          efi_system_partition.part = part;
   ```

**Kesimpulan fakta:** jalur utama `bootefi bootmgr` adalah variabel UEFI, bukan auto-detect ESP sebagai satu-satunya pemicu boot. ESP dipakai sebagai lokasi variabel/file, dan/atau sebagai media tempat file EFI berada.

#### A.2 Partisi, filesystem, dan lokasi file EFI yang dicari

- `bootmgr` memasang `EFI_BLOCK_IO_PROTOCOL`, `EFI_PARTITION_INFO_PROTOCOL`, dan `EFI_SIMPLE_FILE_SYSTEM_PROTOCOL` pada partisi/block device UEFI. Ini terlihat pada pemasangan protocol di [`efi_disk.c#L501-L519`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_disk.c#L501-L519).
- Nama default fallback untuk AArch64 adalah `BOOTAA64.EFI`:

  [`lib/efi_loader/efi_helper.c#L35-L37`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_helper.c#L35-L37) dan [`#L53-L55`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_helper.c#L53-L55)

  ```c
  35:  #elif HOST_ARCH == HOST_ARCH_AARCH64
  36:  #define HOST_BOOTEFI_NAME "BOOTAA64.EFI"
  ...
  53:  #elif defined(CONFIG_ARM64)
  54:  #define BOOTEFI_NAME "BOOTAA64.EFI"
  ```

- Path fallback dibentuk sebagai `/EFI/BOOT/<BOOTAA64.EFI>`:

  [`lib/efi_loader/efi_bootmgr.c#L62-L104`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_bootmgr.c#L62-L104)

  ```c
  82:   * If device_path is a (removable) media or partition which provides
  83:   * simple file system protocol, append a default file name to support
  92:  snprintf(fname, sizeof(fname), "/EFI/BOOT/%s", efi_get_basename());
  ```

- Pencarian fallback mencoba filesystem pada block device tanpa partisi, lalu child partisi:

  [`lib/efi_loader/efi_bootmgr.c#L305-L340`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_bootmgr.c#L305-L340)

  ```c
  309:  * EFI/BOOT/BOOTAA64.EFI if that file exists on the block device @blk.
  321:  /* image that has no partition table but a file system */
  326:  /* try the partitions */
  327:  device_foreach_child(partition, blk) {
  ```

- File dibuka lewat `EFI_SIMPLE_FILE_SYSTEM_PROTOCOL` → `open_volume()` → `root->open()`:

  [`lib/efi_loader/efi_bootmgr.c#L240-L296`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_bootmgr.c#L240-L296)

  ```c
  262:  ret = EFI_CALL(bs->open_protocol(handle, &efi_simple_file_system_protocol_guid,
  268:  ret = EFI_CALL(file_system->open_volume(file_system, &root));
  285:  ret = EFI_CALL(root->open(root, &f, default_file_name,
  ```

**Fakta:** file EFI yang dicari bukan `Image`, `Image.gz`, atau `boot.img`, melainkan PE/EFI application. Entri `Boot####` boleh menunjuk path arbitrary; fallback removable adalah `/EFI/BOOT/BOOTAA64.EFI`.

#### A.3 Fallback jika variabel EFI Boot Manager tidak tersedia

Tidak ada fallback otomatis di dalam `efi_bootmgr_load()` bila `BootOrder` tidak ada:

[`efi_bootmgr.c#L804-L810`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_bootmgr.c#L804-L810)

```c
805: bootorder = efi_get_var(u"BootOrder", &efi_global_variable_guid, &size);
806: if (!bootorder) {
807:     log_info("BootOrder not defined\n");
808:     ret = EFI_NOT_FOUND;
```

Fallback `/EFI/BOOT/BOOTAA64.EFI` hanya dipakai **setelah** ada load option yang device path-nya tidak memuat filename:

[`efi_bootmgr.c#L604-L640`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_bootmgr.c#L604-L640)

```c
609:  * If @file_path contains a file name, load the file.
610:  * If @file_path does not have a file name, search the architecture-specific
611:  * fallback boot file and load it.
630:  if (rem->type == DEVICE_PATH_TYPE_END) {
631:      /* no file name present, try default file */
632:      ret = fill_default_file_path(handle_blkdev->dev, &dp);
```

Ada jalur bantuan di `bootmenu`, tetapi bukan bagian dari `bootefi bootmgr` itu sendiri:

[`cmd/bootmenu.c#L400-L415`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/cmd/bootmenu.c#L400-L415)

```c
400: #if (IS_ENABLED(CONFIG_CMD_BOOTEFI_BOOTMGR)) && (IS_ENABLED(CONFIG_CMD_EFICONFIG))
401:  if (uefi && i < MAX_COUNT - 1) {
408:      efi_ret = efi_bootmgr_update_media_device_boot_option();
412:      ret = prepare_uefi_bootorder_entry(menu, &iter, &i);
```

`efi_bootmgr_update_media_device_boot_option()` membuat entri `Boot####` otomatis untuk media:

[`efi_bootmgr.c#L1141-L1154`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_bootmgr.c#L1141-L1154) dan [`#L1175-L1219`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_bootmgr.c#L1175-L1219).

**Status:** fallback “tanpa variabel sama sekali” **tidak terbukti ada** pada `bootefi bootmgr`. Fallback EFI/BOOT ada, tetapi memerlukan entri/device path yang tepat.

#### A.4 Mekanisme pencarian kernel alternatif di `bootcmd`/`bootmenu`

Environment phone:

[`board/qualcomm/qcom-phone.env#L17-L38`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/board/qualcomm/qcom-phone.env#L17-L38)

```sh
20: bootcmd=bootefi bootmgr; pause; run menucmd
25: menucmd=setenv bootcmd run menucmd; bootmenu -1
27: # Pause is used so the output can be read on the display
28: bootmenu_0=Boot=bootefi bootmgr; pause
29: bootmenu_1=Enable serial console gadget=run serial_gadget
30: bootmenu_2=Enable USB mass storage=...
31: bootmenu_3=Enable fastboot mode=run fastboot
35: bootmenu_7=Dump environment=printenv; pause
38: bootmenu_9=Dump bootargs=fdt print /chosen bootargs; pause
```

`bootmenu` membaca entri statis `bootmenu_N`:

[`cmd/bootmenu.c#L54-L62`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/cmd/bootmenu.c#L54-L62) dan [`#L188-L220`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/cmd/bootmenu.c#L188-L220).

Entri UEFI ditambahkan dari `BootOrder` bila `CONFIG_CMD_BOOTEFI_BOOTMGR` dan `CONFIG_CMD_EFICONFIG` aktif:

[`cmd/bootmenu.c#L273-L350`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/cmd/bootmenu.c#L273-L350)

```c
277:  * This function reads the "BootOrder" UEFI variable
337:  entry->command = strdup("bootefi bootmgr");
```

**Fakta:** tidak ada pencarian `Image`, `vmlinuz.efi`, atau `boot.img` oleh `bootcmd`/`bootmenu`. Alternatifnya adalah variabel UEFI + menu utilitarian (serial gadget, UMS, fastboot, dump env/bootargs).

#### A.5 Environment/konfigurasi khusus sweet

Tidak ada blok `if sweet` di `qcom-phone.env`. Yang spesifik sweet berasal dari:

- build: `CONFIG_DEFAULT_DEVICE_TREE=qcom/${{ matrix.device }}` dengan matrix `sm7150-xiaomi-sweet` — [workflow#L38](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/.github/workflows/build-images.yml#L38).
- DTS root compatible: [`sm7150-xiaomi-sweet.dts#L27-L28`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts#L27-L28)

  ```dts
  27: model = "Xiaomi Redmi Note 10 Pro";
  28: compatible = "xiaomi,sweet", "qcom,sm7150";
  ```

- `configure_env()` mengubah compatible itu menjadi `fdtfile=qcom/sm7150-xiaomi-sweet.dtb` — [`board.c#L381-L487`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/arch/arm/mach-snapdragon/board.c#L381-L487).

#### A.6 `scsi scan` dan `part start scsi 0 userdata userdata_start`

Baris penuh:

[`qcom-phone.env#L11-L12`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/board/qualcomm/qcom-phone.env#L11-L12)

```sh
12: preboot=scsi scan; part start scsi 0 userdata userdata_start; part size scsi 0 userdata userdata_size; blkmap create root; blkmap map root 0 0x${userdata_size} linear scsi 0 0x${userdata_start}
```

Arti dari source:

- `scsi scan` hanya (re-)scan bus SCSI/UFS: [`cmd/scsi.c#L36-L57`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/cmd/scsi.c#L36-L57).
- `part start`/`part size` membaca informasi partisi dan menulis **environment variable**, bukan menulis disk:

  [`cmd/part.c#L132-L163`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/cmd/part.c#L132-L163)

  ```c
  142: part = part_get_info_by_name(desc, argv[2], &info);
  149: snprintf(buf, sizeof(buf), LBAF, info.start);
  152: snprintf(buf, sizeof(buf), LBAF, info.size);
  163: env_set(argv[3], buf);
  ```

- `blkmap create`/`blkmap map` membuat **virtual block device runtime** bernama `root` yang dipetakan ke rentang blok partisi `userdata`:

  [`cmd/blkmap.c#L96-L138`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/cmd/blkmap.c#L96-L138).

**Fakta:** pada level source, baris `preboot` ini tidak menulis partisi. Ia mengubah keadaan runtime U-Boot: daftar device SCSI, env vars `userdata_start`/`userdata_size`, dan blkmap `root`.

---

### B. Konfigurasi U-Boot hasil build

Saya **tidak menemukan dan tidak membaca** `.config` hasil build, termasuk artefak release. Karena itu kolom “final” di bawah tetap **belum terverifikasi** walaupun Kconfig/default mungkin menyalakan fitur.

| Symbol | Buktiteks pada fragment sumber | Status konfigurasi final |
|---|---|---|
| `CONFIG_EFI_LOADER` | Tidak ada di `qcom_defconfig`, `qcom-phone.config`, `tauchgang.config`. Kconfig: `default y if !ARM || SYS_CPU = armv7 || SYS_CPU = armv8` ([Kconfig#L3-L19](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/Kconfig#L3-L19)) | **Belum terverifikasi** |
| `CONFIG_CMD_BOOTEFI` | Tidak ada di fragment. Kconfig: `depends on EFI_LOADER`, `default y` ([cmd/Kconfig#L450-L453](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/cmd/Kconfig#L450-L453)) | **Belum terverifikasi** |
| `CONFIG_CMD_BOOTEFI_BOOTMGR` | Tidak ada di fragment. Kconfig: `default y` ([cmd/Kconfig#L467-L474](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/cmd/Kconfig#L467-L474)) | **Belum terverifikasi** |
| `CONFIG_FS_FAT` | Tidak ada di fragment. Kconfig `FS_FAT` ada ([fs/fat/Kconfig#L1-L7](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/fs/fat/Kconfig#L1-L7)) | **Belum terverifikasi** |
| `CONFIG_FAT` | Tidak ditemukan symbol `config FAT` di `fs/fat/Kconfig` yang dibaca | **Belum terverifikasi / symbol tidak terbukti ada di tree ini** |
| `CONFIG_CMD_FAT` | Tidak ada di fragment. Kconfig: `select FS_FAT` ([cmd/Kconfig#L2890-L2894](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/cmd/Kconfig#L2890-L2894)) | **Belum terverifikasi** |
| `CONFIG_UFS` / `CONFIG_QCOM_UFS` | `CONFIG_UFS=y` dan `CONFIG_QCOM_UFS=y` terbaca di [`configs/qcom_defconfig#L153-L154`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/configs/qcom_defconfig#L153-L154) | Fragment faktual; **final belum terverifikasi** |
| `CONFIG_USB_FUNCTION_ACM` | `CONFIG_USB_FUNCTION_ACM=y` di [`board/qualcomm/qcom-phone.config#L14`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/board/qualcomm/qcom-phone.config#L14) | Fragment faktual; **final belum terverifikasi** |
| `CONFIG_CONSOLE_RECORD` | `CONFIG_CONSOLE_RECORD=y`, `..._INIT_F=y`, `..._OUT_SIZE=0x6000` di [`qcom-phone.config#L19-L21`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/board/qualcomm/qcom-phone.config#L19-L21) | Fragment faktual; **final belum terverifikasi** |
| `CONFIG_EFI_VARIABLE_FILE_STORE` | Tidak ada di fragment. Kconfig default choice = file store, dependen `FAT_WRITE` ([Kconfig#L111-L124](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/Kconfig#L111-L124)) | **Belum terverifikasi** |
| `CONFIG_CMD_EFICONFIG` | Tidak ada di fragment. Kconfig `default y if !HAS_BOARD_SIZE_LIMIT` ([cmd/Kconfig#L2398-L2405](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/cmd/Kconfig#L2398-L2405)) | **Belum terverifikasi** |

Baris pendukung lain yang terbaca langsung:

[`configs/qcom_defconfig#L15-L15`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/configs/qcom_defconfig#L15) `CONFIG_BOOTSTD_FULL=y`; [`#L40`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/configs/qcom_defconfig#L40) `CONFIG_CMD_UFS=y`; [`#L137-L139`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/configs/qcom_defconfig#L137-L139) `CONFIG_SCSI=y`, `CONFIG_MSM_SERIAL=y`, `CONFIG_MSM_GENI_SERIAL=y`; [`#L155-L160`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/configs/qcom_defconfig#L155-L160) `CONFIG_VIDEO=y`, `CONFIG_VIDEO_SIMPLE=y`.

Workflow build yang terbaca:

[`.github/workflows/build-images.yml#L34-L44`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/.github/workflows/build-images.yml#L34-L44)

```yaml
34: make CROSS_COMPILE=aarch64-linux-gnu- O=.output qcom_defconfig qcom-phone.config tauchgang.config
38: make ... CONFIG_DEFAULT_DEVICE_TREE=qcom/${{ matrix.device }}
42: gzip .output/u-boot-nodtb.bin -c > .output/u-boot-nodtb.bin.gz
43: cat .output/u-boot-nodtb.bin.gz .output/dts/upstream/src/arm64/qcom/${{ matrix.device }}.dtb > .output/uboot-dtb
44: ./mkbootimg/mkbootimg --base '0x0' --kernel_offset '0x00008000' --pagesize '4096' --kernel .output/uboot-dtb -o .output/u-boot.img
```

Tidak ada `--header_version` pada perintah `mkbootimg` tersebut. Asset release `u-boot-sm7150-xiaomi-sweet.img` berukuran `626688` byte, tetapi **tidak diunduh/diperiksa isinya**.

---

### C. Kernel Linux v7.2 dan EFI

#### C.1 Apakah kernel v7.2 dapat dijalankan sebagai EFI executable AArch64?

Fakta source:

- `CONFIG_EFI` pada arm64 default `y` dan memilih `EFI_STUB` serta `EFI_GENERIC_STUB`:

  [`arch/arm64/Kconfig#L2466-L2487`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/Kconfig#L2466-L2487)

  ```c
  2466: config EFI_STUB
  2467:     bool
  2469: config EFI
  ...
  2478:     select EFI_STUB
  2479:     select EFI_GENERIC_STUB
  2481:     default y
  2485:     allow the kernel to be booted as an EFI application.
  ```

- `EFI_ZBOOT` menghasilkan image EFI aplikasi yang membawa kernel terkompresi:

  [`drivers/firmware/efi/Kconfig#L72-L86`](https://github.com/sm7150-mainline/linux/blob/v7.2/drivers/firmware/efi/Kconfig#L72-L86)

  ```c
  72: config EFI_GENERIC_STUB
  73:     bool
  75: config EFI_ZBOOT
  81:     Create the bootable image as an EFI application that carries the
  82:     actual kernel image in compressed form ...
  ```

- Fragment EFI:

  [`arch/arm64/configs/efi.config#L1-L5`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/configs/efi.config#L1-L5)

  ```text
  2: CONFIG_EFI_GENERIC_STUB=y
  3: CONFIG_EFI_ZBOOT=y
  4: # Causes issues with u-boot
  5: CONFIG_FB_EFI=n
  ```

**Kesimpulan terbatas:** source mendukung kernel ini dibangun sebagai EFI application AArch64. Ini bukan bukti bahwa biner final sudah dibuat/diuji.

#### C.2 Status konfigurasi final

| Symbol | Bukti langsung | Status final |
|---|---|---|
| `CONFIG_EFI` | `arch/arm64/Kconfig` `default y`, `select EFI_STUB`, `select EFI_GENERIC_STUB`; tidak ada `CONFIG_EFI=y` eksplisit di fragment yang dibaca | **Belum terverifikasi** |
| `CONFIG_EFI_STUB` | Symbol hidden bool, dipilih oleh `CONFIG_EFI`; tidak ada baris `CONFIG_EFI_STUB=y` di fragment yang dibaca | **Belum terverifikasi** |
| `CONFIG_EFI_GENERIC_STUB` | `CONFIG_EFI_GENERIC_STUB=y` di [`efi.config#L2`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/configs/efi.config#L2) | Fragment faktual; **final belum terverifikasi** |
| `CONFIG_EFI_ZBOOT` | `CONFIG_EFI_ZBOOT=y` di [`efi.config#L3`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/configs/efi.config#L3) | Fragment faktual; **final belum terverifikasi** |

Tidak ada `.config` final kernel yang saya baca. Ketiadaan `CONFIG_EFI_STUB=y` pada fragmen **tidak** berarti EFI stub mati, karena EFI stub dipilih oleh `CONFIG_EFI`.

#### C.3 Format kernel yang dihasilkan

[`arch/arm64/Makefile#L162-L177`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/Makefile#L162-L177)

```make
162: libs-$(CONFIG_EFI_STUB) += $(objtree)/drivers/firmware/efi/libstub/lib.a
167: BOOT_TARGETS := Image vmlinuz.efi image.fit
171: ifeq ($(CONFIG_EFI_ZBOOT),)
172: KBUILD_IMAGE := $(boot)/Image.gz
173: else
174: KBUILD_IMAGE := $(boot)/vmlinuz.efi
175: endif
177: all: $(notdir $(KBUILD_IMAGE))
```

**Fakta source:** bila `CONFIG_EFI_ZBOOT=y`, default `KBUILD_IMAGE` adalah `arch/arm64/boot/vmlinuz.efi`, bukan `Image.gz.efi`. Target `Image` dan `image.fit` tetap didefinisikan. File hasil build tidak saya periksa.

#### C.4 Apakah kernel memerlukan DTB eksternal?

EFI stub tidak membawa bukti DTB sweet yang tertanam di kernel image. Logikanya:

[`drivers/firmware/efi/libstub/fdt.c#L244-L283`](https://github.com/sm7150-mainline/linux/blob/v7.2/drivers/firmware/efi/libstub/fdt.c#L244-L283)

```c
249:  if (!IS_ENABLED(CONFIG_EFI_ARMSTUB_DTB_LOADER) ||
250:      efi_get_secureboot() != efi_secureboot_mode_disabled) {
251:      if (strstr(cmdline_ptr, "dtb="))
252:          efi_err("Ignoring DTB from command line.\n");
254:      status = efi_load_dtb(image, &fdt_addr, &fdt_size);
262:  if (fdt_addr) {
263:      efi_info("Using DTB from command line\n");
265:      /* Look for a device tree configuration table entry. */
266:      fdt_addr = (uintptr_t)get_fdt(&fdt_size);
268:      efi_info("Using DTB from configuration table\n");
271:  if (!fdt_addr)
272:      efi_info("Generating empty DTB\n");
282:  status = update_fdt((void *)fdt_addr, fdt_size,
```

Kconfig `dtb=` juga terbaca:

[`drivers/firmware/efi/Kconfig#L88-L101`](https://github.com/sm7150-mainline/linux/blob/v7.2/drivers/firmware/efi/Kconfig#L88-L101)

```c
88: config EFI_ARMSTUB_DTB_LOADER
89:     bool "Enable the DTB loader"
90:     depends on EFI_GENERIC_STUB && !RISCV && !LOONGARCH
91:     default y
93:     Select this config option to add support for the dtb= command
95:     memory from the EFI System Partition by the stub.
```

**Kesimpulan:** kernel tidak harus menerima berkas `.dtb` terpisah jika firmware/U-Boot memasang DTB sebagai UEFI configuration table. Namun untuk sweet, DTB valid tetap harus tersedia; bila tidak ada DTB, stub membuat empty DTB dan itu bukan konfigurasi perangkat yang berguna.

#### C.5 Bagaimana EFI stub menerima DTB dari U-Boot?

Rantai sumber yang terbaca:

1. `bootefi bootmgr` memanggil `efi_bootmgr_run(fdt)` — [`cmd/bootefi.c#L163-L175`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/cmd/bootefi.c#L163-L175):

   ```c
   165: if (argc == fdt_arg + 1)
   166:     fdt_addr = hextoul(argv[fdt_arg], NULL);
   168: if (fdt_addr)
   169:     fdt = map_sysmem(fdt_addr, 0);
   171: fdt = EFI_FDT_USE_INTERNAL;
   174:     !strcmp(argv[1], "bootmgr")) {
   175:     ret = efi_bootmgr_run(fdt);
   ```

   Karena env memakai `bootefi bootmgr` tanpa argumen FDT, nilai awalnya adalah `EFI_FDT_USE_INTERNAL`.

2. `efi_bootmgr_run()` memasang FDT:

   [`efi_bootmgr.c#L1293-L1359`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_bootmgr.c#L1293-L1359)

   ```c
   1298:  * If @fdt is not NULL, it will be passed to the executed binary.
   1325:  if (!IS_ENABLED(CONFIG_GENERATE_ACPI_TABLE)) {
   1326:      ret = load_fdt_from_load_option(&fdt_lo);
   1331:      if (!fdt) {
   1332:          efi_load_distro_fdt(handle, &fdt_distro, &fdt_size);
   1333:          fdt = fdt_distro;
   1341:  ret = efi_install_fdt(fdt);
   1359:  return do_bootefi_exec(handle, load_options);
   ```

3. `efi_install_fdt()` memasangnya sebagai UEFI configuration table:

   [`efi_helper.c#L529-L617`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_helper.c#L529-L617)

   ```c
   545: efi_status_t efi_install_fdt(void *fdt)
   557:  if (fdt == EFI_FDT_USE_INTERNAL) {
   562:      fdt_opt = env_get("fdt_addr");
   565:          fdt_opt = env_get("fdtcontroladdr");
   617:  ret = efi_install_configuration_table(&efi_guid_fdt, fdt);
   ```

4. Kernel EFI stub membaca configuration table itu:

   [`fdt.c#L262-L272`](https://github.com/sm7150-mainline/linux/blob/v7.2/drivers/firmware/efi/libstub/fdt.c#L262-L272)

   ```c
   265:  /* Look for a device tree configuration table entry. */
   266:  fdt_addr = (uintptr_t)get_fdt(&fdt_size);
   268:  efi_info("Using DTB from configuration table\n");
   ```

   dan meneruskannya ke kernel:

   [`fdt.c#L360`](https://github.com/sm7150-mainline/linux/blob/v7.2/drivers/firmware/efi/libstub/fdt.c#L360)

   ```c
   360: efi_enter_kernel(kernel_addr, fdt_addr, fdt_totalsize((void *)fdt_addr));
   ```

#### C.6 Mekanisme pemilihan DTB sweet yang dapat dibuktikan

1. U-Boot membuat `fdtfile` dari compatible:

   [`board.c#L484-L487`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/arch/arm/mach-snapdragon/board.c#L484-L487)

   ```c
   485: snprintf(dt_path, sizeof(dt_path), "qcom/%s-%s.dtb",
   486:          env_get("soc"), env_get("board"));
   487: env_set("fdtfile", dt_path);
   ```

   Untuk `compatible = "xiaomi,sweet", "qcom,sm7150"` ini menghasilkan `qcom/sm7150-xiaomi-sweet.dtb`.

2. `fdtfile` dipakai oleh EFI distro FDT loader dengan prefix yang dicoba berurutan:

   [`efi_fdt.c#L32-L59`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_fdt.c#L32-L59)

   ```c
   41:  prefix = "/dtb";
   44:  prefix = "";
   47:  prefix = "/dtb/current";
   50:  prefix = "/dtbs";
   56:  fdt_fname = env_get("fdtfile");
   58:  snprintf(fname, size, "%s/%s", prefix, fdt_fname);
   ```

   [`efi_fdt.c#L88-L127`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_fdt.c#L88-L127) memuat file itu relatif terhadap device path image yang di-boot.

3. Kernel juga memiliki opsi `dtb=` dari ESP, tetapi hanya bila `EFI_ARMSTUB_DTB_LOADER` aktif **dan** secure boot disabled; lihat C.4 dan [`fdt.c#L244-L260`](https://github.com/sm7150-mainline/linux/blob/v7.2/drivers/firmware/efi/libstub/fdt.c#L244-L260).

---

### D. Handoff DTB U-Boot → kernel

#### D.1 Internal FDT vs external FDT dari ABL

[`arch/arm/mach-snapdragon/board.c#L203-L264`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/arch/arm/mach-snapdragon/board.c#L203-L264)

```c
203: /* We support booting U-Boot with an internal DT when running as a first-stage bootloader
205:  * to improve ABL compatibility. Otherwise, we use the DT provided by ABL.
213: internal_fdt = (struct fdt_header *)*fdtp;
214: external_fdt = (struct fdt_header *)get_prev_bl_fdt_addr();
215: external_valid = external_fdt && !fdt_check_header(external_fdt);
216: internal_valid = !fdt_check_header(internal_fdt);
226: /* Prefer memory information from internal DT if it's present */
252: if (internal_valid) {
253:     debug("Using built in FDT\n");
254:     ret = -EEXIST;
255: } else {
256:     debug("Using external FDT\n");
257:     *fdtp = external_fdt;
258:     ret = 0;
259: }
```

Artinya: DTB internal U-Boot diprioritaskan bila valid. FDT dari ABL dipakai hanya bila internal tidak valid. Pilihan runtime yang sebenarnya belum diuji di perangkat.

#### D.2 Kapan `fdtfile` digunakan?

`fdtfile` tidak dipakai oleh `board_fdt_blob_setup()` untuk memilih FDT kontrol U-Boot. Ia dipakai oleh:

- EFI distro FDT loader: [`efi_fdt.c#L56-L59`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_fdt.c#L56-L59), [`#L111-L127`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_fdt.c#L111-L127).
- `bootefi bootmgr` saat tidak ada FDT dari argumen/load option: [`efi_bootmgr.c#L1325-L1334`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_bootmgr.c#L1325-L1334).

Jadi `fdtfile` berfungsi sebagai nama berkas DTB distro di media boot, bukan pengganti DTB internal U-Boot.

#### D.3 Apakah `bootefi bootmgr` meneruskan FDT aktif kepada kernel?

Ya, secara source. Env memanggil `bootefi bootmgr` tanpa argumen FDT → `EFI_FDT_USE_INTERNAL` ([`cmd/bootefi.c#L165-L175`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/cmd/bootefi.c#L165-L175)). `efi_bootmgr_run()` memasang FDT tersebut/config-table ([`efi_bootmgr.c#L1325-L1341`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_bootmgr.c#L1325-L1341)), lalu kernel stub mengambilnya lewat `get_fdt()` ([`fdt.c#L265-L268`](https://github.com/sm7150-mainline/linux/blob/v7.2/drivers/firmware/efi/libstub/fdt.c#L265-L268)).

#### D.4 Apakah DTB kernel v7.2 harus disediakan terpisah di ESP?

Tidak selalu. DTB kernel bisa berasal dari:

1. FDT internal U-Boot yang dipasang sebagai configuration table;
2. FDT dari `Boot####` load option;
3. DTB distro dari media boot memakai `fdtfile`;
4. `dtb=` dari ESP bila Kconfig/secure-boot mengizinkan.

Bila keempatnya tidak menghasilkan DTB, kernel membuat empty DTB ([`fdt.c#L271-L272`](https://github.com/sm7150-mainline/linux/blob/v7.2/drivers/firmware/efi/libstub/fdt.c#L271-L272)). Jadi yang dibutuhkan adalah “DTB valid yang sampai ke kernel”, bukan selalu berkas terpisah di ESP.

Catatan penting: DTB UT sekarang berada di kolom DTB Android boot header v2. Jalur U-Boot CI tidak memakai `--dtb` dan tidak memakai `--header_version`; ia menggabungkan U-Boot terkompresi + DTB U-Boot ke payload kernel Android boot.img ([`workflow#L42-L44`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/.github/workflows/build-images.yml#L42-L44)). Itu adalah packaging U-Boot, bukan packaging kernel v7.2.

#### D.5 Apakah DTB U-Boot dan DTB kernel harus sama?

Source tidak memaksa keduanya identik. Namun DTS sweet yang saya baca dari kedua repo adalah **byte-identical** saat diambil dari URL berikut (panjang 5383 byte keduanya, perbandingan karakter identik):

- [Linux v7.2 sweet DTS](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dts)
- [U-Boot tauchgang sweet DTS](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts)

Keduanya memuat compatible, console, panel, touchscreen, firmware, reserved-memory, dan regulator yang sama. Risiko mismatch muncul bila runtime memakai FDT dari ABL atau DTB distro lain.

#### D.6 Tabel komponen DTB yang harus konsisten

| Komponen | Bukti baris | Kondisi yang terbaca | Risiko bila beda |
|---|---|---|---|
| Root compatible | [`#L27-L28`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dts#L27-L28) | `xiaomi,sweet`, `qcom,sm7150` | `fdtfile` U-Boot salah; kernel tidak cocok dengan device |
| Chosen/console | [`#L32-L38`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dts#L32-L38) | `/delete-property/ stdout-path;`, `bootargs = "console=null";` | UART tidak dipakai; log hanya lewat vidconsole/console record |
| Panel | [`#L225-L229`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dts#L225-L229) | `compatible = "samsung,ams667yr01";`, supply `vreg_ibb`/`vreg_lab` | Panel hitam/terbalik bila DTB ABL atau lama memakai panel lain |
| Touchscreen Goodix | [`#L187-L195`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dts#L187-L195) | `goodix,gt9896`, `1080x2400`, supply `vreg_l11c_3p3`/`vreg_ts_vddio` | Touch mati walaupun display hidup |
| Firmware path | [`#L138`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dts#L138), [`#L210`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dts#L210), [`#L246-L254`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dts#L246-L254), [`#L284`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dts#L284) | `qcom/sm7150/xiaomi/sweet/*.mbn` | Modem/ADSP/CDSP/VENUS gagal load bila file tidak ada di rootfs |
| Reserved memory | [`#L41`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dts#L41) dan blok berikutnya | node `reserved-memory` ada | reserved region hilang/bertabrakan; bootloader/kernel memory map beda |
| Regulator | [`#L106-L127`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dts#L106-L127) | `ibb`, `lab`, `vreg_ts_vddio` | Panel/touch supply salah |

Catatan EFI: `efi_install_fdt()` melakukan `image_setup_libfdt()` dan `efi_carve_out_dt_rsv()` ([`efi_helper.c#L598-L604`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_helper.c#L598-L604)); EFI stub kernel menghapus memory reserve map entries karena kernel memakai UEFI memory map ([`fdt.c#L70-L76`](https://github.com/sm7150-mainline/linux/blob/v7.2/drivers/firmware/efi/libstub/fdt.c#L70-L76)). Ini perilaku EFI yang diharapkan, tetapi tetap perlu diverifikasi saat runtime.

---

### E. Jalur Ubuntu (konseptual, tanpa mengubah artefak)

Data artefak UT pada bagian E semula berasal dari **input pengguna**. Inspeksi lanjutan kini tersedia di [`UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md`](UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md): header v2 dengan DTB terdeklarasi, initramfs tanpa string `KUNKUN` dan tanpa modul, rootfs ext4 `UTROOT`, firmware sweet lengkap, serta modul kernel hanya untuk `6.13.4-sm7150+`.

| Pertanyaan | Jawaban berdasarkan source/config | Status |
|---|---|---|
| Bisakah kernel v7.2 menjalankan initramfs Ubuntu sekarang? | Arsitektur AArch64 cocok dan `/init` tidak terikat boot header Android. Namun initramfs perlu adaptasi exFAT/modul, dan handoff initrd EFI harus disiapkan. | **INDIKASI + perlu adaptasi; runtime belum terverifikasi** |
| Driver untuk microSD exFAT? | `CONFIG_EXFAT_FS=m` di [`sm7150.config#L223`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/configs/sm7150.config#L223). Initramfs UT tidak membawa modul; config UT 6.13.4 meng-override menjadi `=y`, tetapi v7.2 belum. `CONFIG_VFAT_FS=y` ada di [`defconfig#L1911`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/configs/defconfig#L1911), tetapi itu bukan exFAT. | **TERKONFIRMASI untuk fragment + artefak; final belum terverifikasi** |
| MMC/SDHCI Qualcomm? | `CONFIG_MMC=y` [`defconfig#L1268`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/configs/defconfig#L1268), `CONFIG_MMC_SDHCI=y` [`#L1271`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/configs/defconfig#L1271), `CONFIG_MMC_SDHCI_MSM=y` [`#L1284`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/configs/defconfig#L1284). | **TERKONFIRMASI untuk fragment; final belum terverifikasi** |
| Loop device dan ext4? | `CONFIG_BLK_DEV_LOOP=y` [`defconfig#L306`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/configs/defconfig#L306); `CONFIG_EXT4_FS=y` [`#L1899`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/configs/defconfig#L1899). | **TERKONFIRMASI untuk fragment; final belum terverifikasi** |
| Apakah initramfs perlu penyesuaian untuk menunggu microSD/`KUNKUN`? | Initramfs sudah retry 20×1 detik dan mencoba fallback device, tetapi tidak ada string `KUNKUN`; label `UTROOT` di cmdline juga tidak cocok dengan label di dalam `ubuntu.img` sebelum loop device dibuat. | **TERKONFIRMASI perlu adaptasi identitas carrier** |
| Bagaimana rootfs `ubuntu.img` label `UTROOT` ditemukan? | `/init` mencari `/ubuntu.img` pada carrier yang sudah di-mount, lalu memasangnya via loop ke `/newroot`. Label `UTROOT` pada image tidak dipakai pada tahap resolusi. ext4/loop ada di fragment. | **TERKONFIRMASI untuk logika `/init`; partisi nyata belum diketahui** |
| Ketergantungan Android-specific? | Initramfs tidak memakai binder/ashmem/libhybris. Rootfs Ubuntu UT memuat libhybris/gbinder/Waydroid. Kernel v7.2 `sm7150.config` masih memuat `CONFIG_ASHMEM=y`, `CONFIG_ANDROID=y`, `CONFIG_ANDROID_BINDER_IPC=y` di [`#L252-L254`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/configs/sm7150.config#L252-L254), tetapi final belum diverifikasi. | **TERKONFIRMASI untuk artefak; kebutuhan runtime belum diketahui** |

**Masalah initrd yang penting:** `bootcmd=bootefi bootmgr` tidak memberikan argumen initrd. Untuk UEFI, U-Boot dapat menyediakan initrd lewat LoadFile2, tetapi path-nya harus berada di `FilePathList[]` entri `Boot####`:

[`lib/efi_loader/efi_load_initrd.c#L58-L73`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_load_initrd.c#L58-L73)

```c
59:  * if bootmgr is setup with and initrd, the device path will be
60:  * in the FilePathList[] of our load options in Boot####.
68:  dp = efi_get_dp_from_boot(&efi_lf2_initrd_guid);
```

[`efi_bootmgr.c#L716-L721`](https://github.com/sm7150-mainline/u-boot/blob/tauchgang/lib/efi_loader/efi_bootmgr.c#L716-L721)

```c
716:  /* try to register load file2 for initrd's */
717:  if (IS_ENABLED(CONFIG_EFI_LOAD_FILE2_INITRD)) {
718:      ret = efi_initrd_register(NULL);
```

Mekanisme ini `TERKONFIRMASI` pada source. Kitanya `CONFIG_EFI_LOAD_FILE2_INITRD` ber-`default y` di dalam `EFI_LOADER`, dan AArch64 mengarah ke `EFI_LOADER=y`; namun `.config` final U-Boot tetap belum dibaca, jadi status biner akhir adalah **BELUM DIKETAHUI**. Detail implementasi, format `Boot####`, batas ukuran, dan alternatif `bootefi` ada di [`UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md`](UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md).

---

### F. Perbandingan dengan artefak UT sekarang

| Komponen | UT sekarang (artefak dibaca) | Kandidat U-Boot/v7.2 (fakta source) | Perubahan yang dibutuhkan | Risiko |
|---|---|---|---|---|
| Kernel | Linux 6.13.4; `Image.gz` hasil dekompresi PE/COFF ARM64 | `v7.2`, EFI stub + ZBOOT fragment; default `vmlinuz.efi` bila `EFI_ZBOOT=y` | Kernel harus tersedia sebagai PE/EFI application di ESP | Format kernel final v7.2 belum dibaca; EFI stub belum diuji |
| Boot image | Android header v2 valid; `dtb_size=90088`, `dtb_addr=0x01f00000` | U-Boot `bootefi bootmgr` tidak memakai header Android | Tidak bisa langsung memakai packaging UT lama untuk jalur `bootefi bootmgr` | Header/offset Android tidak relevan pada jalur EFI |
| DTB | DTB sweet di header v2, hash cocok | DTB U-Boot internal digabung ke `uboot-dtb`; kernel menerima DTB via config-table/`fdtfile`/`dtb=` | Pastikan DTB yang sampai ke kernel valid untuk sweet | ABL FDT atau distro DTB bisa berbeda; panel/touch berisiko |
| Panel | DTB 6.13.4 tersedia; isi panel tidak dianalisis di laporan ini | `samsung,ams667yr01` di DTS v7.2 | Cocokkan DTB kernel dengan panel sweet v7.2 | Panel hitam bila memakai DTB lama/ABL |
| Initramfs | Tanpa modul, tanpa string `KUNKUN`, retry 20×1 detik, fallback device | Harus dikirim sebagai initrd UEFI/LoadFile2; `CONFIG_EXFAT_FS=m` di fragment | Pastikan initrd masuk `Boot####` FilePathList/argumen `bootefi`, dan exFAT tersedia sebelum rootfs | Android ramdisk tidak otomatis dipakai; carrier exFAT gagal bila modul tidak ikut |
| Rootfs | `ubuntu.img` ext4 `UTROOT`; modul hanya `6.13.4-sm7150+`; firmware sweet ada | Kernel punya ext4 + loop di defconfig | Sediakan modul v7.2 atau pastikan driver built-in; `/init` memakai `/ubuntu.img`, bukan label image | Modul 6.13.4 tidak cocok untuk v7.2 |
| Console | Tidak dijelaskan | DTS `console=null`, env `stdout=serial,vidconsole`, console record ada di fragment | Logging tidak bergantung pada UART | Jika vidconsole/console record tidak aktif di biner final, diagnosis sulit |
| Status boot | Belum terbukti boot di perangkat | Belum ada runtime test | Validasi bertahap | Tidak boleh dianggap PMOS/UT sudah boot |

---

## INDIKASI

Berikut adalah penafsiran, bukan fakta runtime:

1. **Rantai boot yang paling mungkin** adalah XBL/ABL → image U-Boot sweet → `bootefi bootmgr` → kernel `vmlinuz.efi` → initramfs Ubuntu → rootfs `UTROOT`. Dasarnya: env `bootcmd=bootefi bootmgr`, Kconfig EFI loader/default bootmgr, dan `KBUILD_IMAGE=vmlinuz.efi` saat `EFI_ZBOOT=y`.

2. **FAT/EFI kemungkinan aktif** pada biner U-Boot karena `EFI_LOADER`, `CMD_BOOTEFI`, `CMD_BOOTEFI_BOOTMGR`, `EFI_BOOTMGR`, dan `BOOT_DEFAULTS_CMDS` punya default/select yang mendukungnya. Namun `.config` final tidak dibaca, sehingga semua status akhir tetap belum terverifikasi.

3. **Peluang besar U-Boot memakai DTB internal**: DTS internal sweet valid dan `board_fdt_blob_setup()` memprioritaskan internal dengan `-EEXIST`. FDT ABL hanya dipakai jika internal invalid. Ini masih indikasi source, bukan hasil pengamatan di device.

4. **DTB internal U-Boot dan DTB kernel v7.2 tampaknya sudah selaras** karena kedua file DTS yang dibaca identik. Namun DTB yang benar-benar dikirim ke kernel bisa berasal dari jalur lain (`fdtfile`, `Boot####`, `dtb=`), jadi keselarasan final belum terbukti.

5. **Initramfs Ubuntu lama belum otomatis cocok** dengan jalur EFI. Android boot ramdisk tidak sama dengan UEFI LoadFile2 initrd. Ini kemungkinan menjadi titik kegagalan pertama setelah kernel EFI mau dimuat.

6. **Kernel masih membawa Android binder/ashmem**. Itu tidak serta-merta merusak Ubuntu userspace, tetapi ketergantungan userspace UT terhadapnya belum dibuktikan.

---

## BELUM DIKETAHUI

- Isi `.config` final U-Boot untuk `CONFIG_EFI_LOADER`, `CONFIG_CMD_BOOTEFI`, `CONFIG_CMD_BOOTEFI_BOOTMGR`, `CONFIG_FS_FAT`, `CONFIG_FAT`, `CONFIG_CMD_FAT`, `CONFIG_UFS`, `CONFIG_QCOM_UFS`, `CONFIG_EFI_VARIABLE_FILE_STORE`, `CONFIG_CMD_EFICONFIG`, `CONFIG_EFI_LOAD_FILE2_INITRD`, dan `CONFIG_CONSOLE_RECORD`.
- Isi `.config` final kernel v7.2 dan apakah `CONFIG_EFI`, `CONFIG_EFI_STUB`, `CONFIG_EFI_GENERIC_STUB`, `CONFIG_EFI_ZBOOT`, `CONFIG_EFI_ARMSTUB_DTB_LOADER` benar-benar aktif di artefak akhir.
- File kernel hasil build: apakah benar `vmlinuz.efi`, ukurannya, header PE-nya, dan apakah dapat dimuat U-Boot.
- Isi asset `u-boot-sm7150-xiaomi-sweet.img`; asset tidak diunduh.
- Isi ESP: partisi, FAT, `BOOTAA64.EFI`, `ubootefi.var`, entri `BootOrder`/`Boot####`, DTB di `/dtb/...`, dan path initrd di `FilePathList[]`.
- Konfigurasi final v7.2/U-Boot dan perilaku runtime modul hybris/gbinder serta firmware sweet setelah boot; isi initramfs/rootfs 6.13.4 sudah dibaca di laporan lanjutan.
- Pilihan runtime internal FDT vs external ABL FDT di sweet.
- Apakah `bootefi bootmgr` benar-benar menemukan entri boot dan apakah `efi_install_fdt()` memakai FDT internal/distro/load-option saat runtime.
- Apakah perangkat pernah boot sampai userspace dengan kernel UT 6.13.4 maupun kombinasi U-Boot/v7.2 ini.
- Log GitHub Actions spesifik yang menghasilkan asset release `2025-12-02`.

---

## G. Rencana pengujian bertahap (tidak dijalankan dalam audit ini)

Semua tahap di bawah adalah rencana. Tidak ada flash, reboot, fastboot, `dd`, atau penulisan artefak yang dilakukan atau disarankan untuk langsung dijalankan.

| Tahap | Tujuan | Bukti keberhasilan | Risiko kegagalan | Log tanpa UART sweet |
|---|---|---|---|---|
| 1. Validasi source dan format image | Membaca/membandingkan source, commit, DTS, workflow, dan metadata artefak tanpa mengubah apa pun | Hash/commit cocok; DTS Linux vs U-Boot identik; workflow terbaca; asset metadata tercatat | Sumber bisa berubah setelah tanggal audit; artefak lokal bisa berbeda dari release | Simpan cuplikan URL + nomor baris + checksum lokal di laporan; tidak perlu device |
| 2. Validasi U-Boot | Memastikan konfigurasi/biner U-Boot sweet memiliki EFI loader, UFS, video, console record | `.config` final atau dump `printenv`/`bdinfo` menunjukkan simbol/env yang diharapkan | `.config` final tidak tersedia; console record bisa mati; FDT internal bisa berbeda saat runtime | `printenv`, `bdinfo`, `fdt print /chosen bootargs` lewat vidconsole/menu; `CONFIG_CONSOLE_RECORD`/`fastboot oem console` hanya jika diizinkan dan memang aktif |
| 3. Validasi ESP | Memastikan FAT/ESP memiliki `BOOTAA64.EFI`, `ubootefi.var`, DTB, dan entri initrd | `BootOrder` → `Boot####` → PE EFI valid; path DTB/initrd dapat dibuka | Tidak ada `BootOrder`; fallback `/EFI/BOOT/BOOTAA64.EFI` tidak terpenuhi; path initrd salah | Pesan U-Boot `BootOrder not defined`, `Loading ... failed`, `Can't find initrd specified in Boot####`; dump env via menu |
| 4. Validasi kernel EFI dan DTB | Memastikan `vmlinuz.efi` dimuat dan menerima DTB sweet yang benar | Pesan stub `Using DTB from configuration table`; bootargs `console=null`; panel sesuai `ams667yr01` | Kernel jadi empty DTB; DTB ABL/distro salah; secure boot mengabaikan `dtb=` | Vidconsole + console record; bila kernel hidup, pstore/efivarfs/log userspace menjadi sumber sekunder |
| 5. Validasi initramfs | Memastikan initramfs Ubuntu diterima UEFI dan memiliki driver exFAT/MMC/ext4/loop | LoadFile2 menemukan initrd; initramfs mengenali mmc/exFAT dan label `KUNKUN` | Android ramdisk tidak dikonversi ke initrd UEFI; modul exFAT tidak ikut; label tidak muncul | Error LoadFile2 di U-Boot; debug script initramfs bila tersedia; `dmesg` setelah kernel hidup |
| 6. Validasi Ubuntu rootfs | Memastikan `LABEL=UTROOT` ditemukan dan mount sukses | Root mount ke ext4 `UTROOT`; userspace Ubuntu mulai; firmware sweet termuat | Initramfs tidak punya tools label; rootfs tidak memiliki firmware; binder/ashmem tidak cukup untuk libhybris | `dmesg`, `mount`, `findfs`/`blkid` output di console; log systemd/initramfs bila tersedia |

---

## Keputusan

**NEEDS MORE SOURCE EVIDENCE**

Alasan singkat: arsitektur dan source menunjukkan jalur U-Boot → EFI → kernel v7.2 dimungkinkan, tetapi konfigurasi final, kernel image final, isi ESP, initrd UEFI, dan perilaku runtime tidak terverifikasi. Isi initramfs/rootfs kini dibaca di [`UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md`](UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md) dan menghasilkan keputusan **`INITRAMFS NEEDS ADAPTATION`**, tetapi itu tidak mengubah status laporan ini. Belum dapat dinyatakan siap untuk tahap perangkat, dan tidak ada bukti architecture mismatch yang memblokir secara permanen.
