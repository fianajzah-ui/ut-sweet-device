# Manifest Migrasi UT Sweet → Windows 8 64-bit

Tanggal: 2026-11-29  
Sifat: **persiapan READ-ONLY**. Tidak ada flash, reboot, fastboot, penulisan partisi, penghapusan/pemindahan file sumber, commit, atau push. Hash di bawah dihitung langsung dari file sumber. Struktur folder tujuan dibuat kosong di `/storage/emulated/0/Download/UT-SWEET-WINDOWS/`.

## 1. Ringkasan

| Item | Nilai |
|---|---|
| Jumlah file terpilih | 10 |
| Total ukuran transfer | **150.820.520 byte** (143,83 MiB) |
| Image UT | 1 file, 16.424.960 byte |
| Backup MIUI | 1 file, 134.217.728 byte |
| Dokumentasi | 8 file, 177.832 byte |
| Rootfs `ubuntu.img` | **TIDAK disertakan** |
| Source kernel / toolchain | **TIDAK disertakan** |

## 2. Manifest file

| No | Nama file | Lokasi sumber lengkap | Ukuran (byte) | SHA-256 | Kegunaan | Tujuan relatif |
|---:|---|---|---:|---|---|---|
| 1 | `boot.img` | `/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-rebuild-220d33785f4c33a95974a83f804c92214bd5b051/boot.img` | 16.424.960 | `a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf` | Boot image UT hasil build final; kernel 6.13.4 + initramfs + DTB sweet. Cocok dengan `manifest.json`. | `images/boot.img` |
| 2 | `boot_sweet.img` | `/storage/emulated/0/Download/boot_sweet.img` | 134.217.728 | `11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5` | Backup partisi boot MIUI utuh untuk rollback (jangan dipakai dalam persiapan ini). | `backup/boot_sweet.img` |
| 3 | `STANDALONE_LINUX_ARCHITECTURE.md` | `/data/data/com.termux/files/home/ut-sweet-device-push/docs/architecture/STANDALONE_LINUX_ARCHITECTURE.md` | 24.704 | `19f61a61f4bb958f6bafe6f62d28d1901847173bb84b3161dc267580e4f0ce5c` | Arah arsitektur Linux mandiri, boot chain, roadmap, dan rekomendasi teknis. | `documentation/STANDALONE_LINUX_ARCHITECTURE.md` |
| 4 | `AVB_BOOT_AUDIT.md` | `/data/data/com.termux/files/home/ut-sweet-device-push/docs/audits/AVB_BOOT_AUDIT.md` | 24.481 | `e67942b95c02b51da32a60f5c9d70c35222b1f44c2d8d24ac1006dd3835cec8e` | Audit awal format boot image, header v2, AVB, dan DTB/DTBO. | `documentation/AVB_BOOT_AUDIT.md` |
| 5 | `AVB_DTBO_FOLLOWUP.md` | `/data/data/com.termux/files/home/ut-sweet-device-push/docs/audits/AVB_DTBO_FOLLOWUP.md` | 29.127 | `41ed33118c0af54e353fba35441fda5a89fac3166715be013cd51ec560c993d1` | Tindak lanjut AVB, footer, kebijakan bootloader, dan ketidakpastian DTBO. | `documentation/AVB_DTBO_FOLLOWUP.md` |
| 6 | `DTBO_COMPATIBILITY_COMPLETION.md` | `/data/data/com.termux/files/home/ut-sweet-device-push/docs/audits/DTBO_COMPATIBILITY_COMPLETION.md` | 39.959 | `4514113a7196d8ee122e1477be0b784b931eb8a06947275ffdddeb695ecc2207` | Analisis 137 label fixup DTBO terhadap DTB UT. | `documentation/DTBO_COMPATIBILITY_COMPLETION.md` |
| 7 | `DTBO_FDTOOLVERLAY_CLARIFICATION.md` | `/data/data/com.termux/files/home/ut-sweet-device-push/docs/audits/DTBO_FDTOOLVERLAY_CLARIFICATION.md` | 13.043 | `99423723542952ff8abed97b6a36652c6ccf0c6147c65402b28d8b5f75661707` | Klarifikasi bahwa kegagalan `fdtoverlay` bukan terbukti karena `/__symbols__`. | `documentation/DTBO_FDTOOLVERLAY_CLARIFICATION.md` |
| 8 | `FINAL_BOOT_READINESS.md` | `/data/data/com.termux/files/home/ut-sweet-device-push/docs/audits/FINAL_BOOT_READINESS.md` | 20.013 | `91b2ef755d63a801c829642bf90c7cb8728d29e11ea279c1f818a91eeeea15f0` | Kesiapan akhir sebelum reboot: rootfs, initramfs, loop mount, dan risiko. | `documentation/FINAL_BOOT_READINESS.md` |
| 9 | `TERMUX_BOOT_WRITE_READINESS.md` | `/data/data/com.termux/files/home/ut-sweet-device-push/docs/audits/TERMUX_BOOT_WRITE_READINESS.md` | 11.036 | `bde1258f2ded5e1bccdeb7dfd720ca4612173eaef26cfef37b5387513a9f2bbe` | Prosedur dan gate penulisan `boot.img` dari Termux. | `documentation/TERMUX_BOOT_WRITE_READINESS.md` |
| 10 | `AVB_FOOTER_TERMUX_WRITE.md` | `/data/data/com.termux/files/home/ut-sweet-device-push/docs/audits/AVB_FOOTER_TERMUX_WRITE.md` | 15.469 | `9dd4ff3a4f127e98a3c93ca602cbfb3bf52bba742ae73066a0d35929f417aa82` | Penjelasan footer AVB usang dan risiko kebijakan bootloader. | `documentation/AVB_FOOTER_TERMUX_WRITE.md` |

Salinan ringkas daftar hash juga ditulis di:
`/storage/emulated/0/Download/UT-SWEET-WINDOWS/checksums/SHA256SUMS.txt`

## 3. Verifikasi pemilihan `boot.img`

Saya tidak memilih berdasarkan nama. Sumber kebenaran adalah `manifest.json` pada direktori artifact rebuild final, yang menyatakan:

```text
boot.img size   = 16424960
boot.img sha256 = a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf
kernel          = sm7150-mainline/linux @ v6.13.4 / 641573a636580b92a2bb293440d5affb2301e8cb
target          = ubuntu-touch-24.04-mainline
```

Kandidat yang ditemukan:

| Path | Ukuran | SHA-256 | Keputusan |
|---|---:|---|---|
| `/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-rebuild-220d33785f4c33a95974a83f804c92214bd5b051/boot.img` | 16.424.960 | `a566e055…` | **DIPILIH**. Hash + ukuran persis sesuai `manifest.json`; ini direktori artifact rebuild final. |
| `/data/data/com.termux/files/usr/tmp/opencode/release-220d337/boot.img` | 16.424.960 | `a566e055…` | Salinan rilis identik. Tidak dipilih karena bukan source-of-truth rebuild. |
| `/data/data/com.termux/files/usr/tmp/opencode/release-verify-remote/boot.img` | 16.424.960 | `a566e055…` | Salinan verifikasi identik. Tidak dipilih karena bukan source-of-truth rebuild. |
| `/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-46167353390/ut-sweet-24.04-mainline-220d33785f4c33a95974a83f804c92214bd5b051/boot.img` | 15.413.248 | `bfd43293e7cb3f3e41515efc2efe8ee69962e14f113fe51f4d541e01a62fbe92` | Ditolak: ukuran dan hash berbeda dari manifest final. |
| `/data/data/com.termux/files/home/ut-sweet-device-push/work/dryrun/boot.img` | 16.384 | `aabbec7ed42910c081910ce2581a251873a3c30865cdc6034da9f655b2302944` | Ditolak: placeholder dry-run. |
| `/data/data/com.termux/files/usr/tmp/opencode/mockart/boot.img` | 20.480 | `4c56be250b04d87292c26db516a68360e6c7ba0fe9bab896454f348b818a2fd4` | Ditolak: artifact mock. |
| `/data/data/com.termux/files/usr/tmp/opencode/boot-new.img` | 16.384 | `a193c3fb05bfd1bfeda177f3356a33bcd372bdcee98314039223bcfac45b9294` | Ditolak: bukan artifact final; nama saja tidak cukup. |
| `/data/data/com.termux/files/usr/tmp/opencode/audit-stage3/part/boot-current.img` | 134.217.728 | `11c19be5…` | Ditolak: dump partisi boot MIUI saat audit, bukan UT. |
| `/storage/emulated/0/Download/boot_sweet.img` | 134.217.728 | `11c19be5…` | Ini backup MIUI, masuk kategori `backup/`, bukan `images/`. |

## 4. File yang tidak ditemukan

Tidak ditemukan file mentah berikut di perangkat maupun repo aktif:

- log kernel UT 6.13.4 dari percobaan boot sebelumnya;
- log bootloader / `fastboot getvar all`;
- file log error Fastboot yang merekam kejadian “logo Mi → Fastboot” secara independen;
- source atau binary bootloader `sweet`.

`/sys/fs/pstore/pmsg-ramoops-0` hanya berisi log kernel lama `4.14.348-openela-SML`, sehingga **tidak** dapat dipakai sebagai bukti kernel UT pernah berjalan.

## 5. Struktur folder tujuan yang disiapkan

```text
/storage/emulated/0/Download/UT-SWEET-WINDOWS/
├── images/
├── backup/
├── documentation/
└── checksums/
    └── SHA256SUMS.txt
```

Folder `images/`, `backup/`, dan `documentation/` sengaja dikosongkan dalam audit ini. File sumber tidak disalin, dipindah, atau dihapus.

## 6. Status tindakan

- Dihitung: ukuran dan SHA-256 semua file terpilih.
- Dibuat: struktur folder tujuan dan `checksums/SHA256SUMS.txt`.
- Dibuat: manifest ini dan `WINDOWS_TRANSFER_GUIDE.md`.
- Tidak dilakukan: flash, reboot, fastboot, `dd`, penulisan partisi, pemindahan/penghapusan file sumber, commit, push, unduhan tambahan, perubahan konfigurasi.

Dokumen ini dibuat tanpa commit atau push.
