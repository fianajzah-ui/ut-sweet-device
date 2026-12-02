# Strategi image rootfs

## Keputusan: `ubuntu.img` dengan label `UTROOT` (OBsolete untuk desain aktif)
- **Desain ini telah digantikan oleh arsitektur rootfs langsung di partisi userdata** (ext4 image yang dibangun oleh `scripts/build-rootfs.sh` dengan `mke2fs -d`, tanpa loop mount).
- Dokumentasi UBports menyatakan:

- Tanpa `systempart=` di cmdline, rootfs harus bernama **`ubuntu.img`** dan
  diletakkan sebagai file di data partition. Jika bernama `rootfs.img`, device
  tidak boot dengan benar.
- Dengan `systempart=`, system image ditulis ke partisi system.

Kita memilih yang pertama tetapi dengan **pembawa filesystem terpisah**, bukan
`/data` Android:

```
<filesystem pembawa, label UTROOT>/
  ubuntu.img            <- ext4 image, root='/', label internal UTROOT
```

- **Catatan**: Desain ini disimpan hanya sebagai referensi historis. Implementasi aktif menggunakan partisi ext4 langsung di partisi userdata tanpa `ubuntu.img` atau loop mount.

## Alasan:

1. Tidak menyentuh `system/vendor/product/odm/system_ext`.
2. Tidak menyentuh `super`, `dtbo`, atau `vbmeta`.
3. Tidak bergantung pada FBE/FTE Android 13 di `/data`.
4. Tetap sesuai konvensi UBports `ubuntu.img` (sebagai referensi historis saja).

## Kenapa tidak `systempart`

`systempart` mengarah ke image/partisi system. Di sweet, partisi system berada
di `super` (`/dev/sda25`, dynamic partitions). Mengubahnya berarti:

- berisiko merusak Android 13 yang harus tetap utuh,
- berpotensi mengubah `vbmeta`/`dtbo`,
- keluar dari batas “jangan flash dulu”.

Jadi `systempart` tidak dipakai.

## Kenapa tidak `/data/ubuntu.img` (untuk saat ini)

- **Catatan obsolete**: Pendekatan ini merujuk pada desain lama yang menggunakan `ubuntu.img` dengan loop mount. Desain aktif menggunakan partisi ext4 langsung di partisi userdata.
- Saat Android aktif, `/data` adalah `/dev/block/dm-41` (F2FS + `inlinecrypt`).
- Mainline initramfs kita belum memiliki dekripsi FBE Android. Meletakkan image di
  `/data` akan membuat initramfs gagal membaca file sebelum dekripsi tersedia.
- Jika nanti mau mencoba jalur `/data`, itu perlu pekerjaan tambahan:
  - dukungan `fscrypt`/metadata encryption di initramfs, atau
  - mem-boot Android sekali untuk menyiapkan image lalu mempertahankan keyring,
    yang tidak cocok dengan target mainline murni.

## Pembawa yang disarankan (aktif)

1. **Partisi userdata** (ext4 image direktif): diformat ext4 dengan label `UTROOT`,
   berisi rootfs yang dibangun oleh `scripts/build-rootfs.sh` dengan `mke2fs -d`
   (tanpa loop mount), di-flash ke partisi userdata.
   - **Catatan**: Label `UTROOT` digunakan sebagai konvensi identifikasi partisi;
     desain ini tidak memaksa UTROOT sebagai microSD target (lihat keputusan No. 2).
2. **Catatan**: Label `UTROOT` digunakan sebagai konvensi identifikasi partisi;
   desain ini tidak memaksa UTROOT sebagai microSD target (lihat keputusan No. 2).
3. Alternatif: partisi userdata lain atau partisi kosong yang tidak dipakai
   Android — tetap tidak menyentuh partisi Android.

Karena label dipakai di cmdline (`LABEL=UTROOT`), initramfs memanggil
`blkid` BusyBox tanpa opsi util-linux (`-L/-U/-p` tidak didukung) lalu
mencocokkan teks `LABEL="UTROOT"`. Jika labeling belum terlihat saat boot,
initramfs otomatis mencoba fallback berikut (tanpa mengubah cmdline):

```
utroot_fallback=/dev/mmcblk0p1:/ubuntu.img
/dev/mmcblk1p1:/ubuntu.img
/dev/sda1:/ubuntu.img
/dev/block/mmcblk0p1:/ubuntu.img
```

- **Catatan obsolete**: Fallback ini merujuk pada desain lama yang menggunakan `ubuntu.img` dengan loop mount. Desain aktif tidak menggunakan `ubuntu.img` atau loop mount; rootfs dipasang langsung dari partisi ext4 di userdata.

Retry dilakukan sampai 20 detik karena `rootwait` tidak menunggu device
pembawa saat `root=/dev/ram0`.

## Pembuatan image (aktif)

`scripts/build-rootfs.sh` sengaja memakai:

```
mke2fs -t ext4 -L UTROOT -d <staging-rootfs> ubuntu.img
```

- **Catatan obsolete**: Pembuatan ini merujuk pada desain lama. Desain aktif tetap menggunakan `mke2fs -d` tanpa loop mount, namun file `ubuntu.img` tetap dihasilkan sebagai artefak bawaan dari script lama; fokus seharusnya pada gambar partisi ext4 yang dipasang langsung.

Ukuran default: 6144 MiB. Bila staging rootfs lebih besar, naikkan
`IMAGE_SIZE_MB`.

## Isi rootfs (aktif)

- Ubuntu Base `24.04.3` arm64.
- Apt kanal UBports `24.04-2.x` dengan pin prioritas 2001.
- `ubuntu-touch-mainline` + `ubuntu-touch-core-mainline` (bukan `android9plus`).
- `gpsd`, `nfcd`, `sensorfw-qt5`, `hfd-service`, `upower`, Mesa, WiFi tools.
- `linux-firmware` noble (ath10k WCN3990 + microcode a630) dan firmware sweet
  mainline yang checksum-nya diverifikasi.
- Overlay device-specific: sensorfw, repowerd, gpsd, location service, UCM audio.
- Modul kernel dari build yang sama persis.
- Firmware sweet di `/lib/firmware`.
- Runtime deviceinfo YAML di `/etc/deviceinfo/devices/sweet.yaml`.
- User `phablet` UID 32011 dan grup Android-compatible.

## Tidak dimasukkan (aktif)

- `libhybris`, `libgbinder`, `lxc`, `pulseaudio-modules-droid-*`,
  `ofono-binder-plugin`, `nfcd-binder-plugin` — itu tumpulkan Halium.
- Android `system/vendor/product` apa pun.
- `dtbo`, `vbmeta`, atau `super` image.
