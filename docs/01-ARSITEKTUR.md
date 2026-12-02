# Arsitektur UT 24.04 mainline untuk sweet

Arsitektur ini mengikuti desain postmarketOS "sweet" dengan keputusan desain yang telah ditetapkan:

## 1. Alur boot aktif

```
UEFI/BIOS (ABL)
  → Android boot image v2 (partisi `boot`)
    → payload: U-Boot binary (gzip) + DTB sweet
  → U-Boot starts, FDT prepared from ABL handoff
  → bootcmd=bootefi bootmgr → UEFI boot manager
  → UEFI boot manager → loads EFI application dari ESP FAT32
  → (EFI application identity konfirmasi; bootedap bootmanager bisa systemd-boot, aplikasi kustom, atau vmlinuz.efi langsung)
  → Kernel EFI + initramfs + DTB dimuat dari entry bootloader
  → Kernel 6.13.4 (vmlinuz.efi atau Image.gz dengan EFI stub)
  → initramfs UT (/init, utroot, losetup, switch_root)
  → switch_root /newroot /sbin.init → systemd UT userspace
```

**Catatan**: Jalan langsung ABL → kernel Linux tidak diperkenalkan sebagai alternative dalam arsitektur ini.

## 2. Partisi dan penyimpanan

| Partisi | Fungsi | Catatan |
|---|---|---|
| `boot` | Android boot image v2 | Berisi U-Boot binary + DTB sweet; flashed via fastboot ke partisi `boot` |
| `userdata` | Ext4 root filesystem | **Rootfs direktif** — di-flash sebagai image ext4 ke partisi userdata; tidak `ubuntu.img` dengan loop mount |
| ESP (jika ada) | FAT32 | Identitas dan partisi ESP **UNVERIFIED**; harus diverifikasi melalui `pmaports-src` atau `blkid`; jangan diasumsikan `cache` adalah ESP |

**Label root filesystem**: `UTROOT` (sebagai konvensi identifikasi partisi; desain tidak memaksa UTROOT sebagai microSD target).

**Batasan**: Jangan microSD root filesystem, jangan `ubuntu.img` loop mount, jangan systemd-boot/EFI ESP sebagai wajib tanpa bukti.

## 3. Root filesystem discovery (aktif)

- Initramfs menemukan rootfs melalui `blkid -s LABEL -o value UTROOT` (stat -L major/minor matching)
- Bukan parsiran nama file `ubuntu.img` atau loop mount
- Fallback hanya jika label tidak ditemukan di partisi utama

## 4. Firmware installation directory

- `FIRMWARE_INSTALL_DIR="qcom/sm7150/sweet"` — sudah sesuai dengan nama firmware-name di DTS sweet v7.2
- Firmware diambil dari: `https://github.com/sm7150-mainline/firmware-xiaomi-sweet.git` ref `cdd8f9cc9fb0d7dab478a2469dc6bf0dbc65155e`
- Isi firmware: `adsp.mbn`, `cdsp.mbn`, `ipa_fws.mbn`, `modem.mbn`, `venus.mbn`, `a615_zap.mbn`

## 5. EFI / systemd-boot

- **Catatan**: Keberadaan EFI application (systemd-boot, vmlinuz.efi, atau lainnya) di ESP **UNVERIFIED**
- `bootefi bootmgr` adalah entry point UEFI boot manager; tidak secara otomatis membuktikan sistem bootloader terinstal
- Jika systemd-boot diinstal, entry boot bisa ditemukan di `loader/entries/*.conf`
- Jika tidak, kernel EFI langsung bisa dimuat oleh bootmanager

## 6. Build output (aktif)

- `boot.img`: Android boot image v2 dengan kernel UT, initramfs, dan DTB sweet, menggunakan offset pmOS sweet
- `rootfs-xiaomi-sweet.img`: image ext4 direktif untuk partisi userdata, label `UTROOT`
- Manifest dan SHA256SUMS mencakup kedua image dan artefak pendukung

## 6. Sw Build (GitHub Actions)

- Semua build dijalankan di Termux (orchestrasi only)
- Tidak ada perintah fastboot yang dieksekusi
- Tidak ada akses perangkat
- Tidak ada modifikasi partisi

## 7. Keputusan desain yang sudah ditetapkan

1. Jangan gunakan root filesystem microSD
2. Jangan gunakan UTROOT sebagai desain root filesystem aktif (gunakan sebagai konvensi label partisi; bukan target microSD)
3. Jangan introduksi systemd-boot atau EFI ESP boot path tanpa bukti
4. Jangan introduksi perintah flashing U-Boot ekstra kecuali workflow pmOS sweet membuktikan diperlukan
5. Ikuti paket device postmarketOS "sweet": Android boot image v2 (partisi `boot`); ext4 rootfs image (partisi `userdata`)
6. Tetap gunakan kernel v7.2 source commit, config, dan toolchain Clang/LLVM 18.1.3
7. Semua build harus menjalankan di GitHub Actions. Termux hanya orkestrasi.
8. Jangan flash atau modifikasi perangkat fisik.
