# TERMUX BOOT WRITE READINESS — First Boot via Termux (root)

Tanggal: 2026-11-29  
Perangkat: Xiaomi Redmi Note 10 Pro (`sweet`)  
Repo aktif: `/data/data/com.termux/files/home/ut-sweet-device-push`  
HEAD: `65ba6753b2f0aec6568dcf277734d79a59649230`  
Status: **READY FOR EXPLICIT APPROVAL** — semua pemeriksaan read-only lolos, tetapi **tidak ada penulisan partisi, `dd`, reboot, atau flash yang dijalankan**.

> Catatan repo: `~/ut-sweet-device` tidak tersedia sebagai git repo. Clone aktif yang sinkron dengan `origin/main` dan commit GitHub di atas adalah `~/ut-sweet-device-push`.

Audit ini read-only. Satu-satunya tulisan adalah pembuatan laporan ini. Tidak ada file existing, source, kernel, DTB, DTBO, initramfs, `boot.img`, `ubuntu.img`, atau partisi yang diubah. Tidak ada commit/push.

---

## 1. Ringkasan PASS / WARNING / FAIL / UNKNOWN

| Pemeriksaan | Status | Hasil |
|---|---|---|
| Identitas perangkat `sweet` | **PASS** | `ro.product.device=sweet`, model `M2101K6G`, board `sweet` |
| Resolusi `/dev/block/by-name/boot` | **PASS** | `readlink -f` → `/dev/block/sde49` |
| Target aktual | **PASS** | `/dev/block/sde49`, major:minor `103:34` |
| Ukuran partisi boot | **PASS** | `134.217.728` byte (`262.144` sektor × 512) |
| Artefak `boot.img` UT | **PASS** | Dari rebuild terverifikasi, `16.424.960` byte |
| SHA-256 `boot.img` | **PASS** | `a566e055...30bf`, cocok dengan `SHA256SUMS` dan `manifest.json` |
| `boot.img` < partisi | **PASS** | Sisa ruang `117.792.768` byte |
| Akses root | **PASS** | `uid=0(root)`, konteks `u:r:ksu:s0` |
| Utilitas `dd` | **PASS** | `/system/bin/dd` tersedia, **tidak dijalankan** |
| Backup MIUI | **PASS** | `/sdcard/Download/boot_sweet.img` terbaca, hash cocok dengan partisi saat ini |
| Prosedur OrangeFox | **PASS** | Bukti log historis flash image sukses |
| **FAIL** | **Tidak ada** | — |
| **UNKNOWN** | Tidak ada untuk pemeriksaan ini | Perilaku boot setelah reboot tetap di luar cakupan |

---

## 2. Identitas perangkat

Properti yang terbaca:

```text
ro.product.device            sweet
ro.product.model             M2101K6G
ro.product.board             sweet
ro.product.vendor.device     sweet
ro.boot.device               (kosong)
ro.boot.slot_suffix          (kosong)
ro.build.fingerprint         Redmi/sweet_id/sweet:13/TKQ1.221013.002/V14.0.2.0.TKFIDXM:user/release-keys
```

Kesimpulan: perangkat masih **Redmi Note 10 Pro sweet**, bukan perangkat lain. Status: **PASS**.

Catatan: `ro.boot.slot_suffix` kosong dan tidak ada symlink `boot_a`/`boot_b` yang terlihat. Ini tidak dijadikan asumsi A/B; identitas partisi tetap diambil dari `by-name/boot`.

---

## 3. Identitas partisi boot — resolusi ulang

Perintah read-only yang dipakai (dijalankan dengan root):

```text
readlink -f /dev/block/by-name/boot
blockdev --getsize64 /dev/block/by-name/boot
cat /sys/block/sde/sde49/size
```

Hasil:

```text
/dev/block/by-name/boot -> /dev/block/sde49
resolved                 : /dev/block/sde49
major:minor              : 103:34
mode                     : brw-------
blockdev size            : 134217728 byte
sysfs size               : 262144 sektor × 512 = 134217728 byte
```

Status: **PASS**.

### Aturan wajib saat eksekusi nanti

Jangan menghardcode `/dev/block/sde49`. Gunakan resolusi ulang:

```sh
TARGET=$(su -c 'readlink -f /dev/block/by-name/boot')
```

Jika hasilnya bukan `/dev/block/sde49`, atau ukurannya bukan `134217728`, **berhenti** dan laporkan sebelum menulis apa pun.

---

## 4. Artefak `boot.img` Ubuntu Touch

Kandidat yang ditemukan:

| Path | Ukuran | Keputusan |
|---|---:|---|
| `/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-rebuild-220d33785f4c33a95974a83f804c92214bd5b051/boot.img` | `16.424.960` | **Dipilih** |
| `/data/data/com.termux/files/usr/tmp/opencode/release-220d337/boot.img` | `16.424.960` | Salinan identik |
| `/data/data/com.termux/files/usr/tmp/opencode/release-verify-remote/boot.img` | `16.424.960` | Salinan identik |
| `/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-46167353390/ut-sweet-24.04-mainline-.../boot.img` | `15.413.248` | Tidak dipakai |

Hash artefak terpilih:

```text
size  : 16424960 byte
sha256: a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf
```

Hash yang sama juga terbaca pada dua salinan `release-*` berukuran `16.424.960` byte. Kandidat `15.413.248` byte memiliki hash berbeda:

```text
bfd43293e7cb3f3e41515efc2efe8ee69962e14f113fe51f4d541e01a62fbe92
```

dan tidak dipakai.

Verifikasi manifest:

```text
"boot.img": {
  "sha256": "a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf",
  "size": 16424960
}
```

`sha256sum --check SHA256SUMS` di direktori artefak menghasilkan:

```text
boot.img: OK
Image.gz: OK
initramfs.cpio.gz: OK
dtbs/qcom/sm7150-xiaomi-sweet.dtb: OK
ubuntu.img: OK
manifest.json: OK
```

Status: **PASS**.

---

## 5. Kecukupan ukuran partisi

```text
Ukuran partisi boot : 134217728 byte
Ukuran boot.img UT  :  16424960 byte
Sisa                : 117792768 byte (≈ 112,32 MiB)
```

Status: **PASS** — `boot.img` jauh lebih kecil dari partisi.

---

## 6. Root dan utilitas

```text
su path      : /data/data/com.termux/files/usr/bin/su
root identity: uid=0(root) gid=0(root) groups=0(root) context=u:r:ksu:s0
dd path      : /system/bin/dd
```

`dd` **tersedia tetapi tidak dijalankan** pada audit ini. Pemeriksaan hanya memakai `command -v`, `stat`, `sha256sum`, `blockdev`, `getprop`, `readlink`, dan `su -c id`.

Status: **PASS**.

---

## 7. Backup boot MIUI

File backup:

```text
/sdcard/Download/boot_sweet.img
size   : 134217728 byte
mode   : -rw-rw----
sha256 : 11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5
md5    : dbfee80cbd3cb1edb060c21020482262
```

Hash partisi boot saat ini, dibaca read-only memakai `sha256sum /dev/block/by-name/boot` (**tanpa `dd`**):

```text
11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5  /dev/block/by-name/boot
```

Keduanya identik. MD5 juga sesuai dengan inventory di `docs/00-KEBIJAKAN-TIDAK-FLASH.md`.

Status: **PASS** — backup valid, terbaca, dan masih cocok dengan boot yang terpasang saat ini.

---

## 8. Prosedur pemulihan melalui OrangeFox

Bukti historis dari `/data/data/com.termux/files/home/ut-sweet-build/last_log5.txt`:

```text
Image to flash: '/sdcard/Download/boot_sweet.img'
Reading '/sdcard/Download/boot_sweet.img', writing '/dev/block/sde49'
[IMAGE FLASH COMPLETED]
operation_end - status=0
```

Prosedur yang disarankan (belum dijalankan):

1. Masuk ke **OrangeFox recovery**.
2. Buka **File Manager**.
3. Arahkan ke `/sdcard/Download/`.
4. Pilih `boot_sweet.img`.
5. Pilih **Flash Image**.
6. Target: partisi `boot`.
   - Di log lama target tampil sebagai `/dev/block/sde49`.
   - Saat pemulihan, **tetap verifikasi dulu** bahwa `/dev/block/by-name/boot` menunjuk ke target yang sama; jangan hanya mengandalkan angka `sde49`.
7. Konfirmasi flash, tunggu `IMAGE FLASH COMPLETED`.
8. Reboot ke MIUI.
9. Verifikasi ulang hash boot:

```sh
su -c 'sha256sum /dev/block/by-name/boot'
```

Hash yang diharapkan:

```text
11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5
```

10. Jangan menyentuh `vbmeta`, `dtbo`, `super`, `system`, `vendor`, atau partisi lain saat recovery.

Status: **PASS** sebagai prosedur berbasis bukti historis. Kemampuan OrangeFox untuk boot saat ini tetap **UNKNOWN** sampai diuji dengan reboot, yang tidak dilakukan pada audit ini.

---

## 9. Checklist verifikasi SEBELUM penulisan

Semua butuh izin eksplisit terpisah sebelum eksekusi. Ini daftar gate; tidak ada yang dijalankan lagi setelah laporan ini.

```sh
# 1. Identitas perangkat
getprop ro.product.device          # harus: sweet
getprop ro.product.model           # harus: M2101K6G

# 2. Resolusi target — WAJIB, jangan hardcode
su -c 'readlink -f /dev/block/by-name/boot'
# harus: /dev/block/sde49 (atau nilai aktual yang terverifikasi)

# 3. Ukuran partisi
su -c 'blockdev --getsize64 /dev/block/by-name/boot'
# harus: 134217728

# 4. Artefak UT
stat -c %s <boot.img>
# harus: 16424960
sha256sum <boot.img>
# harus: a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf

# 5. Backup MIUI
stat -c %s /sdcard/Download/boot_sweet.img
# harus: 134217728
sha256sum /sdcard/Download/boot_sweet.img
# harus: 11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5

# 6. Boot partition saat ini masih MIUI
su -c 'sha256sum /dev/block/by-name/boot'
# harus sama dengan backup

# 7. Root + utilitas
su -c id
su -c 'command -v dd'

# 8. Pastikan tidak ada perubahan repo yang tidak disengaja
git status --short --branch
```

Gate tambahan:

- User harus mengatakan secara eksplisit: **boleh menulis boot.img sekarang**.
- OrangeFox dan `/sdcard/Download/boot_sweet.img` harus tetap tersedia.
- Tidak ada perubahan pada `vbmeta`, `dtbo`, atau partisi lain.
- Jika salah satu gate gagal: **berhenti**, jangan menulis.

---

## 10. Checklist verifikasi SESUDAH penulisan, sebelum reboot

Ini juga belum dijalankan.

```sh
# 1. Hash partisi boot harus sama dengan boot.img UT
su -c 'sha256sum /dev/block/by-name/boot'
# expected: a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf

# 2. Ukuran partisi tidak berubah
su -c 'blockdev --getsize64 /dev/block/by-name/boot'
# expected: 134217728

# 3. Target masih resolusi yang sama
su -c 'readlink -f /dev/block/by-name/boot'
# expected: sama dengan nilai sebelum penulisan

# 4. Backup MIUI tidak berubah
sha256sum /sdcard/Download/boot_sweet.img
# expected: 11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5
```

Direkomendasikan pula (jika diizinkan) mencatat hash `vbmeta` dan `dtbo` sebelum dan sesudah untuk membuktikan tidak ada partisi lain yang tersentuh.

Setelah verifikasi ini lolos, **tunggu izin terpisah untuk reboot**. Audit ini tidak reboot.

---

## 11. Verifikasi setelah reboot — untuk percobaan pertama

Lakukan hanya setelah izin reboot diberikan:

- serial log bootloader/kernel, jika tersedia;
- `fastboot getvar all`, jika diizinkan;
- apakah ADB muncul;
- `/proc/cmdline`;
- `/proc/device-tree/model`;
- pesan `UT-INITRAMFS: coba ...`;
- apakah rootfs `LABEL=UTROOT` gagal lalu fallback `/dev/mmcblk0p1` berhasil;
- apakah Lomiri/systemd mulai.

Jika gagal boot, jangan mengubah `vbmeta`/`dtbo`. Gunakan prosedur OrangeFox pada bagian 8.

---

## 12. Kesimpulan

```text
Device identity:       PASS
by-name/boot target:   PASS (/dev/block/sde49 saat audit)
Partition size:        PASS (134217728 byte)
UT boot.img:           PASS (16424960 byte, hash cocok)
Fit to partition:      PASS
Root + dd availability: PASS (dd tidak dijalankan)
MIUI backup:           PASS (hash = boot partition saat ini)
OrangeFox recovery:    PASS (bukti historis)
FAIL:                  tidak ada
Overall:               READY FOR EXPLICIT APPROVAL
```

Belum ada penulisan ke `/dev/block/by-name/boot`, belum ada `dd`, belum ada reboot, belum ada flash, dan belum ada commit/push. Saya berhenti di sini dan menunggu **persetujuan eksplisit** sebelum menulis `boot.img` Ubuntu Touch ke partisi boot.
