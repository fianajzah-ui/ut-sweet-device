# KEPUTUSAN MIGRASI: UBUNTU ROOTFS LANGSUNG DI PARTISI EXT4 (SWEET)

- Tanggal: 2026-11-29
- Repository: `fianajzah-ui/ut-sweet-device`
- Branch: `main`
- Target: Xiaomi Redmi Note 10 Pro `sweet` / SM7150

Dokumen referensi yang dibaca sebelum menyusun keputusan ini:

- [`UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md`](UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md)
- [`UBOOT_EFI_UBUNTU_COMPATIBILITY.md`](UBOOT_EFI_UBUNTU_COMPATIBILITY.md)
- [`PMOS_SWEET_BASELINE_MIGRATION.md`](PMOS_SWEET_BASELINE_MIGRATION.md)

## Ruang lingkup dan klasifikasi

Dokumen ini **hanya menetapkan desain**. Tidak ada partisi yang dibuat atau diformat, tidak ada rootfs yang dipindahkan, tidak ada initramfs yang diubah, tidak ada kernel/image yang dibangun, dan tidak ada tindakan pada perangkat. Laporan audit lama **tidak diubah**; kesimpulannya tetap berlaku apa adanya.

| Klasifikasi | Arti di dokumen ini |
|---|---|
| `TERKONFIRMASI` | Tertulis langsung di artefak atau dokumen referensi yang dibaca. |
| `INDIKASI` | Konsisten dengan source/config yang dibaca, tetapi bukan bukti biner akhir atau runtime. |
| `USULAN DESAIN` | Keputusan arsitektur untuk tahap berikutnya; belum diimplementasikan. |
| `BELUM DIKETAHUI` | Tidak tersedia bukti di dokumen referensi maupun artefak yang diperiksa. |

Batasan klaim:

- rootfs **belum** dipindahkan ke partisi ext4;
- initramfs UT **belum** mendukung mount langsung ke partisi root;
- U-Boot dan kernel `v7.2` **belum** terbukti boot di sweet;
- ukuran partisi **belum ditentukan**, sehingga tidak ada angka ukuran yang diandaikan di dokumen ini.

---

## 1. Keputusan migrasi rootfs langsung ke ext4

# **Keputusan: root filesystem Ubuntu ditempatkan langsung pada partisi ext4, bukan di dalam `ubuntu.img` lewat loop device.**

Status: `USULAN DESAIN` — ini adalah arsitektur target, bukan hasil yang sudah ada.

Alasan yang bersumber dari audit lama:

1. Initramfs UT sekarang terbukti melakukan `losetup /ubuntu.img`, mount loop ke `/newroot`, lalu `switch_root /newroot /sbin/init` — `TERKONFIRMASI` di [`UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md`](UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md).
2. Initramfs UT tidak membawa modul apa pun, sedangkan fragment kernel `v7.2` men-set `CONFIG_EXFAT_FS=m`; konfigurasi UT `6.13.4` mengatasi ini dengan `=y` — `TERKONFIRMASI` pada level source/artefak, `.config` final `BELUM DIKETAHUI`.
3. Rootfs `ubuntu.img` hanya memuat `/usr/lib/modules/6.13.4-sm7150+`, yang tidak otomatis cocok dengan kernel `v7.2` — `TERKONFIRMASI`.
4. Laporan initramfs lama sudah menyimpulkan `INITRAMFS NEEDS ADAPTATION`; laporan U-Boot lama menyimpulkan `NEEDS MORE SOURCE EVIDENCE`. Kedua kesimpulan itu **tidak diubah** oleh dokumen ini.

`ubuntu.img` lama tetap dipertahankan sebagai **artefak historis/cadangan**. Ia tidak dihapus, tidak ditimpa, dan tidak lagi menjadi jalur boot utama dalam desain baru — `USULAN DESAIN` untuk jalur utama; `TERKONFIRMASI` bahwa artefak lama ada.

---

## 2. Rancangan partisi

| Partisi | Label usulan | Filesystem | Fungsi | Status |
|---|---|---|---|---|
| ESP | `UTESP` | FAT32 | EFI boot files, kernel, DTB, initramfs, dan konfigurasi boot | `USULAN DESAIN` |
| Ubuntu Root | `UTROOT` | ext4 | Root filesystem Ubuntu secara langsung | `USULAN DESAIN` |

Catatan:

- Ukuran kedua partisi **belum ditentukan**; tidak ada ukuran yang diasumsikan di sini — `BELUM DIKETAHUI`.
- Nama `UTESP` dan `UTROOT` di atas adalah label yang **di usulkan** untuk desain ini. Label `UTROOT` memang sudah terkonfirmasi sebagai label pada `ubuntu.img` lama, tetapi penggunaan kembali label itu pada partisi baru tetap merupakan keputusan desain, bukan fakta partisi saat ini.
- Dokumen baseline pmOS mencatat bahwa jalur generik `device-qcom-sm7150` memakai `cache` sebagai boot partition/ESP dan `userdata` sebagai rootfs — `TERKONFIRMASI` untuk pmOS. Pemetaan partisi fisik sweet untuk desain UT ini **tidak diambil alih** dari situ dan tetap `BELUM DIKETAHUI`.
- Label `KUNKUN` tidak dipakai dalam desain ini. Audit initramfs membuktikan bahwa string `KUNKUN` tidak ada di artefak lama — `TERKONFIRMASI`; itu adalah konteks kandidat pembawa lama, bukan identitas partisi yang ditetapkan di sini.

---

## 3. Diagram alur boot yang dituju

```text
XBL / ABL
  → U-Boot tauchgang
      → bootefi bootmgr
          → BootOrder / Boot#### pada ESP FAT32 (UTESP)
             (ubootefi.var; fallback /EFI/BOOT/BOOTAA64.EFI)
          → kernel PE/EFI v7.2 (mis. vmlinuz.efi)
          → initrd UEFI via LoadFile2 / FilePathList[]
          → DTB sweet via UEFI configuration table (atau fdtfile / dtb=)
              → kernel v7.2
                  → /init dari initramfs
                      → identifikasi partisi root oleh LABEL=UTROOT atau UUID
                      → mount partisi ext4 langsung ke /newroot
                      → switch_root /newroot /sbin/init
                          → systemd Ubuntu
```

Status per tahap:

| Tahap | Status |
|---|---|
| Keberadaan U-Boot `tauchgang` dan `bootcmd=bootefi bootmgr` | `TERKONFIRMASI` pada source/env yang dibaca di laporan lama |
| Rantai runtime XBL/ABL → U-Boot sweet | `INDIKASI`; runtime belum diamati |
| `BootOrder`/`Boot####`, `ubootefi.var`, `BOOTAA64.EFI` | `BELUM DIKETAHUI` untuk isi ESP perangkat |
| LoadFile2 initrd dan DTB handoff | `TERKONFIRMASI` pada source; konfigurasi biner/ESP `BELUM DIKETAHUI` |
| Initramfs mount ext4 langsung | `USULAN DESAIN`; artefak lama masih memakai loop |
| Boot sampai userspace | `BELUM DIKETAHUI`; tidak ada log runtime |

---

## 4. Perbedaan alur initramfs lama dan baru

| Aspek | Alur lama (artefak UT sekarang) | Alur baru (desain) | Status |
|---|---|---|---|
| Sumber rootfs | File `/ubuntu.img` pada partisi pembawa | Partisi ext4 itu sendiri | `TERKONFIRMASI` lama / `USULAN DESAIN` baru |
| Penemuan root | `utroot=LABEL=UTROOT:/ubuntu.img` + fallback `/dev/mmcblk0p1`, `/dev/mmcblk1p1`, `/dev/sda1`, `/dev/block/mmcblk0p1` | `LABEL=UTROOT` atau UUID partisi root | `TERKONFIRMASI` lama / `USULAN DESAIN` baru |
| Mount carrier | Carrier di-mount ke `/run/utroot`, lalu `/ubuntu.img` dibuka | Tidak ada carrier/image antara; partisi root langsung di-mount | `TERKONFIRMASI` lama / `USULAN DESAIN` baru |
| Loop device | `losetup -f`, `losetup $LOOP_DEV /ubuntu.img`, mount loop ke `/newroot` | Tidak dipakai pada jalur boot utama | `TERKONFIRMASI` lama / `USULAN DESAIN` baru |
| Handoff ke systemd | `switch_root /newroot /sbin/init` | Tetap `switch_root /newroot /sbin/init` | `TERKONFIRMASI` lama / dipertahankan sebagai desain |
| Penantian perangkat | Retry 20 × `sleep 1` | Perlu tetap ada penantian/probe sampai partisi root tersedia | `TERKONFIRMASI` lama / `USULAN DESAIN` baru |
| Paket initrd UEFI | Masih harus lewat LoadFile2/`Boot####` atau argumen `bootefi` | Tidak berubah karena perubahan ini | `TERKONFIRMASI` pada source; ESP `BELUM DIKETAHUI` |

Konsekuensi penting: skrip `/init` yang sekarang **tidak bisa** dipakai apa adanya untuk desain baru, karena ia secara eksplisit mencari `/ubuntu.img` dan membuat loop device — `TERKONFIRMASI`. Penyesuaian initramfs untuk mount langsung **belum dibuat** — `USULAN DESAIN`.

---

## 5. Penghapusan `losetup`, loop mount, dan `/ubuntu.img` dari jalur utama

Dalam desain baru:

1. `losetup` tidak lagi menjadi bagian dari jalur boot utama — `USULAN DESAIN`.
2. Loop mount `/ubuntu.img` ke `/newroot` dihapus dari jalur boot utama — `USULAN DESAIN`.
3. Pencarian `/ubuntu.img` pada partisi pembawa dihapus dari jalur boot utama — `USULAN DESAIN`.
4. `CONFIG_BLK_DEV_LOOP` bukan lagi prasyarat jalur root utama. Nilai source `v7.2` adalah `=y` ([`defconfig#L306`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/configs/defconfig#L306)) — `TERKONFIRMASI` untuk source; status final `BELUM DIKETAHUI`. Opsi ini boleh tetap aktif di konfigurasi, tetapi tidak lagi menentukan keberhasilan mount root.
5. `CONFIG_EXFAT_FS` bukan lagi prasyarat jalur root utama, karena tidak ada lagi image container berbasis exFAT yang harus dibaca sebelum rootfs. Nilai source `v7.2` adalah `=m` ([`sm7150.config#L223`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/configs/sm7150.config#L223)) — `TERKONFIRMASI` untuk source; status final `BELUM DIKETAHUI`.
6. `ubuntu.img` lama tetap disimpan sebagai cadangan dan artefak historis; penghapusannya **tidak** menjadi bagian dari tugas ini — `TERKONFIRMASI` bahwa artefak ada; `USULAN DESAIN` bahwa ia tidak dipakai saat boot.

Jika suatu fallback darurat masih memakai `ubuntu.img`, maka jalur itu adalah jalur cadangan dan harus dinilai terpisah; ia bukan lagi jalur root utama yang didefinisikan dokumen ini — `USULAN DESAIN`.

---

## 6. Identifikasi partisi root: label atau UUID

Keputusan: partisi root diidentifikasi oleh **`LABEL=UTROOT`** atau **UUID partisi**, bukan asumsi nomor `/dev/mmcblk0pN` — `USULAN DESAIN`.

Bukti dan batasan:

- Initramfs lama memiliki daftar device hardcoded `/dev/mmcblk0p1`, `/dev/mmcblk1p1`, `/dev/sda1`, `/dev/block/mmcblk0p1` — `TERKONFIRMASI` di laporan initramfs. Pola itu tidak dijadikan dasar desain baru.
- Nomor device MMC bergantung pada urutan probe dan konfigurasi; dokumen referensi tidak membuktikan partisi root selalu berada di `mmcblk0pN` — `BELUM DIKETAHUI`.
- Initramfs lama memiliki `blkid`, tetapi tidak ada bukti bahwa ia memiliki `findfs` atau skrip resolusi UUID siap pakai — `TERKONFIRMASI` untuk `blkid`; kelengkapan tooling desain baru `BELUM DIKETAHUI`.
- UUID `178b0c54-1c78-40b7-a84f-6481082e32b7` adalah UUID dari filesystem di dalam `ubuntu.img` lama — `TERKONFIRMASI`. UUID itu **tidak boleh** dianggap sebagai UUID partisi ext4 baru; nilai UUID partisi baru `BELUM DIKETAHUI`.
- Bila label `UTROOT` tetap dipakai pada partisi baru, pastikan tidak ada filesystem lain dengan label sama yang simultan terlihat saat resolusi, agar `blkid`/`findfs` tidak ambigu — `USULAN DESAIN` / risiko.

---

## 7. Kebutuhan kernel `v7.2`

Semua baris di bawah adalah kebutuhan desain. Bukti source `v7.2` bersifat `TERKONFIRMASI` pada level defconfig; nilai `.config` final artefak tetap `BELUM DIKETAHUI`.

| Opsi | Alasan dalam desain ini | Bukti source `v7.2` | Status final |
|---|---|---|---|
| `CONFIG_BLK_DEV_INITRD` | Kernel harus menerima initramfs yang dikirim UEFI | `defconfig#L30` | `BELUM DIKETAHUI` |
| `CONFIG_DEVTMPFS` | `/dev` dipakai untuk resolusi dan mount partisi | `defconfig#L257` | `BELUM DIKETAHUI` |
| `CONFIG_DEVTMPFS_MOUNT` | Mendukung ketersediaan `/dev` early (pendamping `DEVTMPFS`) | `defconfig#L258` | `BELUM DIKETAHUI` |
| `CONFIG_MMC` | Pembaca microSD | `defconfig#L1268` | `BELUM DIKETAHUI` |
| `CONFIG_MMC_SDHCI` | Controller SDHCI | `defconfig#L1271` | `BELUM DIKETAHUI` |
| `CONFIG_MMC_SDHCI_MSM` | Controller SDHCI Qualcomm SM7150 | `defconfig#L1284` | `BELUM DIKETAHUI` |
| `CONFIG_EXT4_FS` | Filesystem root yang dituju | `defconfig#L1899` | `BELUM DIKETAHUI` |
| `CONFIG_VFAT_FS` | Diperlukan **bila** ESP FAT32 harus dibaca dari sisi kernel/initramfs; bukan syarat bila ESP sepenuhnya dibaca U-Boot | `defconfig#L1911` | `BELUM DIKETAHUI` |

Tidak lagi menjadi prasyarat jalur root utama:

- `CONFIG_BLK_DEV_LOOP` ([`defconfig#L306`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/configs/defconfig#L306)) — `TERKONFIRMASI` untuk source.
- `CONFIG_EXFAT_FS` ([`sm7150.config#L223`](https://github.com/sm7150-mainline/linux/blob/v7.2/arch/arm64/configs/sm7150.config#L223)) — `TERKONFIRMASI` untuk source.

Verifikasi `.config` final kernel `v7.2` tetap wajib sebelum tahap perangkat, termasuk opsi EFI yang dibahas laporan lama (`EFI`, `EFI_STUB`, `EFI_GENERIC_STUB`, `EFI_ZBOOT`, `EFI_ARMSTUB_DTB_LOADER`) — `BELUM DIKETAHUI`. Konflik fragment untuk `CONFIG_EFIVAR_FS` (`=y` di defconfig versus `=m` di `sm7150.config`) juga masih bergantung pada hasil akhir konfigurasi — `INDIKASI`.

---

## 8. Masalah modul rootfs `6.13.4`

- Rootfs `ubuntu.img` hanya memuat `/usr/lib/modules/6.13.4-sm7150+` — `TERKONFIRMASI` di laporan initramfs.
- `/etc/modules-load.d/sm7150.conf` memuat `aw8695-haptics`, `snd_soc_sm8250`, `snd_soc_aw88261`, `nxp-nci`, `nxp-nci_i2c`, dan file `.ko`-nya ada untuk `6.13.4-sm7150+` — `TERKONFIRMASI`.
- Modul tersebut tidak otomatis cocok dengan kernel `v7.2`: `uname -r` dan `vermagic` harus sesuai. Status ketidakcocokan versi adalah `TERKONFIRMASI`; dampak runtime terhadap perangkat `BELUM DIKETAHUI`.
- Memindahkan rootfs ke partisi ext4 **tidak** menyelesaikan masalah versi modul. Perlu modul yang dibangun untuk kernel `v7.2`, atau driver yang bersangkutan tersedia built-in — `USULAN DESAIN`; belum dilakukan.

---

## 9. U-Boot EFI, LoadFile2, DTB, dan `Boot####`

Ringkasan yang diambil dari [`UBOOT_EFI_UBUNTU_COMPATIBILITY.md`](UBOOT_EFI_UBUNTU_COMPATIBILITY.md) dan [`UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md`](UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md), tanpa mengubah kesimpulannya:

| Item | Temuan | Status |
|---|---|---|
| U-Boot `bootefi bootmgr` | Mencari `BootNext`/`BootOrder` dan entri `Boot####`, bukan scan ESP otomatis | `TERKONFIRMASI` pada source |
| Penyimpanan variabel EFI | `ubootefi.var` pada ESP bila `CONFIG_EFI_VARIABLE_FILE_STORE` aktif | `TERKONFIRMASI` pada source; biner/ESP `BELUM DIKETAHUI` |
| Fallback EFI | `/EFI/BOOT/BOOTAA64.EFI` | `TERKONFIRMASI` pada source; keberadaan `BELUM DIKETAHUI` |
| LoadFile2 initrd | Source U-Boot memiliki `EFI_INITRD_MEDIA_GUID`, `efi_initrd_register()`, dan pendaftaran otomatis dari bootmgr bila `CONFIG_EFI_LOAD_FILE2_INITRD` aktif | `TERKONFIRMASI` pada source; `.config` final `BELUM DIKETAHUI` |
| Path initrd | Harus berada di `FilePathList[]` entri `Boot####` sebagai node `VenMedia` + device path file, atau diberikan lewat argumen `bootefi` | `TERKONFIRMASI` pada source; ESP nyata `BELUM DIKETAHUI` |
| DTB handoff | Kernel menerima DTB lewat UEFI configuration table, `fdtfile`/distro, atau `dtb=`; U-Boot memprioritaskan FDT internal bila valid, FDT ABL sebagai fallback | `TERKONFIRMASI` pada source; pilihan runtime `BELUM DIKETAHUI` |
| Rantai ABL → U-Boot | Sesuai source/env, tetapi tidak ada bukti runtime pada unit ini | `INDIKASI` |
| Kesimpulan laporan U-Boot | `NEEDS MORE SOURCE EVIDENCE` | `TERKONFIRMASI` sebagai isi laporan lama; tidak diubah |
| Kesimpulan laporan initramfs | `INITRAMFS NEEDS ADAPTATION` | `TERKONFIRMASI` sebagai isi laporan lama; tidak diubah |

Desain rootfs ext4 langsung **tidak** menghapus kewajiban verifikasi ini. Initramfs tetap harus sampai ke kernel sebagai initrd UEFI, dan DTB sweet tetap harus sampai ke kernel dengan jalur yang benar — `USULAN DESAIN` untuk ketergantungan; status bukti seperti tabel di atas.

---

## 10. Risiko migrasi dan integritas data

Semua poin di bawah adalah risiko yang harus ditangani pada tahap implementasi; **tidak ada satu pun yang sudah dijalankan** di dokumen ini — `USULAN DESAIN`.

| Risiko | Penjelasan | Status |
|---|---|---|
| Backup | Sebelum ada pemindahan data, cadangan `ubuntu.img` dan data pengguna harus tersedia dan terverifikasi. Artefak lama tetap dipertahankan. | `USULAN DESAIN` |
| Ownership | Rootfs Ubuntu memiliki uid/gid sistem; penyalinan tanpa preservasi owner/group akan merusak service. | `USULAN DESAIN` |
| Permission | Mode file/direktori, setuid/setgid, dan sticky bit harus dipertahankan. | `USULAN DESAIN` |
| Symlink | Symlink relatif/absolut harus disalin sebagai symlink, bukan diikuti atau diubah menjadi salinan file. Contoh yang sudah diketahui: `/sbin/init → ../lib/systemd/systemd`. | `TERKONFIRMASI` untuk contoh; `USULAN DESAIN` untuk perlakuan |
| xattrs | Atribut extended (mis. `security.*`, `system.*`) dapat hilang bila memakai metode salin yang tidak mem-preserve. | `USULAN DESAIN` |
| ACL | ACL yang tidak tersalin dapat mengubah akses service. | `USULAN DESAIN` |
| Hardlink, device node, timestamps | Perlu dipertahankan bila metode transfer mendukungnya; evaluasi terpisah untuk node khusus. | `USULAN DESAIN` |
| Metadata filesystem ext4 | Label/UUID, fitur ext4, dan state filesystem harus diverifikasi setelah partisi terbentuk; jangan menyalin UUID `ubuntu.img` lama sebagai UUID partisi baru. | `USULAN DESAIN` |
| Duplikasi label `UTROOT` | Bila label lama dan baru sama-sama terlihat, resolusi `LABEL=UTROOT` bisa ambigu. | `USULAN DESAIN` |
| Ukuran partisi | Belum ditentukan; jangan mengklaim cukup atau tidak cukup sebelum ada angka dan pengukuran. | `BELUM DIKETAHUI` |
| Modul kernel | Rootfs tetap membawa modul `6.13.4-sm7150+`; pemindahan tidak menyelesaikan ketidakcocokan dengan `v7.2`. | `TERKONFIRMASI` |
| Initramfs | Skrip lama masih mencari `/ubuntu.img`; hook/initramfs baru belum ada. | `TERKONFIRMASI` lama / `USULAN DESAIN` baru |
| Boot runtime | Tidak ada bukti boot sukses; jangan menyimpulkan root cause layar hitam dari desain ini. | `BELUM DIKETAHUI` |

Metode transfer yang mempertahankan metadata (misalnya arsip dengan opsi preservasi atribut) hanya akan menjadi **rencana** pada tahap berikutnya; tidak ada perintah transfer yang dijalankan di sini — `USULAN DESAIN`.

---

## 11. Tahapan implementasi berikutnya dan status bukti komponen

| # | Tahap | Komponen | Status bukti sekarang | Gate sebelum lanjut |
|---|---|---|---|---|
| 1 | Verifikasi konfigurasi final | Kernel `v7.2` `.config` | `BELUM DIKETAHUI` | `INITRD`, `DEVTMPFS`, `MMC*`, `EXT4_FS`, dan `VFAT_FS` (bila perlu) terbaca dari artefak final |
| 2 | Verifikasi konfigurasi/biner | U-Boot `tauchgang` | `INDIKASI` source; final `BELUM DIKETAHUI` | `EFI_LOADER`, `CMD_BOOTEFI*`, `FAT`, `EFI_VARIABLE_FILE_STORE`, `EFI_LOAD_FILE2_INITRD` terverifikasi |
| 3 | Verifikasi isi ESP | `UTESP`, FAT32, `BootOrder`/`Boot####`, `ubootefi.var`, `BOOTAA64.EFI` | `BELUM DIKETAHUI` | Path kernel, initrd, dan DTB dapat dibuka dari entri boot |
| 4 | Adaptasi initramfs | Mount ext4 langsung, resolusi `LABEL`/UUID, tanpa loop | `USULAN DESAIN`; artefak lama `TERKONFIRMASI` masih loop | Skrip baru dibuat dan diuji secara statis terlebih dahulu |
| 5 | Kesesuaian modul | Modul rootfs untuk kernel `v7.2` | `TERKONFIRMASI` hanya ada `6.13.4-sm7150+` | Modul `v7.2` tersedia atau driver penting built-in |
| 6 | Persiapan partisi dan transfer data | Partisi ext4 `UTROOT`, preservasi metadata | `USULAN DESAIN`; belum ada partisi dibuat | Ukuran ditentukan, backup terverifikasi, metadata terpreservasi |
| 7 | Validasi bertahap | U-Boot → EFI → kernel → initramfs → rootfs | `BELUM DIKETAHUI` | Gunakan diagnostik yang tersedia; tidak ada asumsi boot sukses |
| 8 | Retensi artefak | `ubuntu.img` lama | `TERKONFIRMASI` artefak ada | Disimpan sebagai historis/cadangan, tidak dihapus dalam desain ini |

Tahap 1–6 adalah prasyarat dokumen/tahap persiapan. Tahap 7 berada di luar tugas dokumentasi ini dan tidak dijalankan.

---

## 12. Ringkasan status dan referensi silang

| Dokumen | Kesimpulan yang dipakai | Perubahan pada dokumen itu |
|---|---|---|
| [`UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md`](UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md) | `INITRAMFS NEEDS ADAPTATION`; initramfs lama memakai loop `/ubuntu.img`, tanpa modul, tanpa string `KUNKUN` | Tidak diubah |
| [`UBOOT_EFI_UBUNTU_COMPATIBILITY.md`](UBOOT_EFI_UBUNTU_COMPATIBILITY.md) | `NEEDS MORE SOURCE EVIDENCE`; LoadFile2 ada di source, ESP/config final belum dibaca | Tidak diubah |
| [`PMOS_SWEET_BASELINE_MIGRATION.md`](PMOS_SWEET_BASELINE_MIGRATION.md) | Baseline `v6.13.4` selaras dengan UT; U-Boot sweet adalah opsi dengan pin jelas, bukan bukti runtime | Tidak diubah |
| Dokumen ini | `USULAN DESAIN`: rootfs langsung di ext4 `UTROOT`, ESP FAT32 `UTESP` | Dibuat baru |

Pernyataan akhir: dokumen ini hanya menetapkan arsitektur dan status buktinya. Tidak ada build, flash, fastboot boot, reboot, `dd`, format partisi, penulisan microSD, perubahan source/DTS/defconfig/`.config`, perubahan initramfs, perubahan `ubuntu.img`/rootfs, penghapusan artefak, atau tindakan pada perangkat yang dilakukan.
