# MAP-KERNEL-24 — Kernel v7.2 RNDIS Debug Build

**Status:** Kernel v7.2 + RNDIS PASS (Build sukses, ZIP update siap)

## Tujuan

Menambahkan driver USB Networking (RNDIS) ke kernel v7.2 untuk akses SSH tanpa UART, serta mendokumentasikan proses build.

## Riwayat Kegagalan & Perbaikan

- **Run 1:** Gagal karena hash config berubah (RNDIS dimodifikasi). Diperbaiki.
- **Run 2:** Gagal karena config RNDIS tidak masuk allowlist verifikasi. Diperbaiki.
- **Run 3:** Gagal karena jumlah modul (893) tidak cocok dengan hasil build baru. Diperbaiki.
- **Run 4:** SUKSES.

## Konfigurasi Kernel Penting

- `CONFIG_USB_CONFIGFS_RNDIS=y`
- `CONFIG_USB_F_RNDIS=y`
- `CONFIG_USB_ETH=y`
- `CONFIG_TOUCHSCREEN_GOODIX_GTX8=y`
- `CONFIG_TOUCHSCREEN_GOODIX` (driver lama) tidak diaktifkan; hanya driver `gtx8` yang aktif.

Semua konfigurasi RNDIS di atas built-in (`=y`, bukan `=m`).

## Hasil

- Artifact `ut-sweet-kernel-v7.2-48009982072.zip` (2GB) berhasil dibuat.
- Build run GitHub Actions: https://github.com/fianajzah-ui/ut-sweet-device/actions/runs/48009982072
- ZIP update `ut-kernel-rndis-update.zip` (15MB) siap di-flash.

## Tindakan Selanjutnya

Tahap berikutnya adalah uji SSH setelah flash.
