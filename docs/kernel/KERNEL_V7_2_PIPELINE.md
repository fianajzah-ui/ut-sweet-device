# Pipeline Kernel v7.2 — Kontrak Implementasi

Dokumen ini mencatat migrasi pipeline kernel dari `v6.13.4` ke `v7.2` sesuai TAHAP 4C.3/4D.1.

## Sumber final

| Item | Nilai |
|---|---|
| Repository | `sm7150-mainline/linux` |
| Commit | `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` |
| Config | `configs/kernel/sm7150-ut-v7.2.config` |
| Config SHA-256 | `c260b3af022f0a6e851bb6706574a82d4eaf482fec3b9277b4d91ca91c2f2527` |
| Compiler | clang/LLD/LLVM 18.1.3 (`LLVM=-18 LLVM_IAS=1`) |
| Kernel release | `7.1.0-sm7150+` |
| Jumlah modul | `893` (`.ko.zst`) |

## Perubahan perilaku

1. `KERNEL_REF` dan `KERNEL_COMMIT` keduanya memin commit `fd78...`; tidak ada branch mengambang.
2. Config v7.2 dipakai apa adanya. `merge_config.sh` dan fragment `sm7150-ut.fragment` tidak digunakan.
3. `BUILD_DIR` terpisah (`work/build-v7.2`) dan harus kosong sebelum build. Output v6.13.4 tidak dipakai sebagai fallback.
4. Semua perintah `make` memakai `make -C "$KERNEL_DIR" O="$BUILD_DIR" ARCH=arm64 LLVM=-18 LLVM_IAS=1 ...`.
5. Target build: `Image`, `vmlinuz.efi`, `dtbs`, `modules`.
6. `modules_install` menulis ke `artifacts/modules` dari build yang sama.
7. `Image.gz` dibuat dengan `gzip -9 -n` dari `Image` dan diverifikasi dengan roundtrip dekompresi.
8. `vmlinuz.efi` adalah artefak EFI terpisah; bukan payload `boot.img` otomatis.
9. Metadata compiler yang ditulis ulang oleh `syncconfig` dicatat di `config-build.diff` dan `config-metadata-changes.json`; config pin dikembalikan byte-for-byte setelah build.
10. Manifest mengikat commit, config hash, compiler, KVER, hash `Image`/`Image.gz`/EFI/DTB, dan hash metadata modul.

## Validasi fail-closed

Workflow/script gagal bila:

- HEAD kernel bukan `fd78...` atau worktree tidak bersih;
- Makefile bukan `VERSION=7`, `PATCHLEVEL=1`, `SUBLEVEL=0`;
- SHA config pin tidak cocok;
- compiler bukan 18.1.3;
- `kernelrelease` bukan `7.1.0-sm7150+`;
- string `Image` tidak memuat versi/compiler final;
- DTB bukan `Xiaomi Redmi Note 10 Pro` / `xiaomi,sweet` atau tidak memuat prefix firmware v7.2;
- roundtrip `Image.gz` tidak sama dengan `Image`;
- jumlah modul bukan 893, vermagic tidak seragam, atau `modules.dep`/`modules.alias` tidak konsisten;
- `SHA256SUMS` tidak lolos verifikasi.

Validasi ini membuktikan konsistensi artefak kernel. Tidak membuktikan rootfs/CPIO/boot siap.
